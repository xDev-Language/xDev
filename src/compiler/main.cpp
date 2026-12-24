/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Compiler
 * File......: main.cpp
 *
 */

#include "internal.h"
#include "platform.h"
#include "version.h"

#include "lexer.h"
#include "parser.hpp"
#include "semantic.hpp"
#include "preprocessor.hpp"
#include "llvm.hpp"
#include "dll.hpp"
#include "interface.hpp"

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <llvm/ADT/SmallString.h>
#include <llvm/Object/Archive.h>
#include <llvm/Object/ArchiveWriter.h>
#include <llvm/Object/Binary.h>
#include <llvm/Object/ObjectFile.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/MemoryBuffer.h>

#if OS_WINDOWS
#include <windows.h>
#include <lld/Common/Driver.h>
LLD_HAS_DRIVER( mingw )
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

using STRINGS = std::vector<std::string>;
using PATHS = std::vector<fs::path>;

/* Temporary files of one build, removed with their folder at the end */
struct TEMP_FILES
{
   fs::path directory;
   PATHS files;

   bool create( std::string &error )
   {
      llvm::SmallString<256> path;
      std::error_code code;
      const fs::path root = fs::temp_directory_path( code );

      if( code )
      {
         error = code.message();
         return false;
      }

      if( auto created = llvm::sys::fs::createUniqueDirectory( ( root / "xdev" ).string(), path ) )
      {
         error = created.message();
         return false;
      }

      directory = path.str().str();

      return true;
   }

   fs::path object( size_t index )
   {
      files.push_back( directory / ( "module" + std::to_string( index ) + ".o" ) );

      return files.back();
   }

   ~TEMP_FILES()
   {
      std::error_code error;

      for( const fs::path &file : files )
         fs::remove( file, error );

      if( !directory.empty() )
         fs::remove( directory, error );
   }
};

/* The command line of one build */
struct OPTIONS
{
   STRINGS inputs;
   STRINGS objects;
   STRINGS libraries;
   STRINGS includePaths;
   STRINGS definitions;
   STRINGS libraryPaths;
   STRINGS images;
   STRINGS icons;
   STRINGS manifests;
   STRINGS interfaces; /* files that may hold class descriptions */
   bool dumpAst = false;
   bool compileOnly = false;
   bool preprocessOnly = false;
   bool syntaxOnly = false;
   bool unusedWarnings = true; /* -Wno-unused: no warnings about unused variables */
   bool assembly = false;
   bool emitLLVM = false;
   bool windowsSubsystem = false;
   bool sharedLibrary = false;  /* --shared: a DLL module */
   bool dynamicRuntime = false; /* --dynamic: a program with libxdev.dll */
   bool archiveOutput = false;
   bool printIr = false;
   std::string outputPath;
   std::string irPath;
   std::string binPath;
   std::string objPath;
   std::string ppoPath;
   fs::path binary;
   fs::path archive;
};

/* One compilation of a PRG file */
struct COMPILE
{
   std::string input;
   std::string object;
   bool libraryModule = false;
   bool sharedModule = false;
   bool dumpAst = false;
   bool printIr = false;
   bool preprocessOnly = false;
   std::string irPath;
   std::string ppoPath;
};

/* What the linker gets */
struct LINK
{
   std::string object;
   std::string libDir;
   std::string binary;
   STRINGS libraries;
   STRINGS libraryPaths;
   std::string manifest; /* the manifest of the program joined with the built-in one */
   bool windowsSubsystem = false;
   bool sharedLibrary = false;
   bool dynamicRuntime = false;
};

/* One rule of a .rmk file; state: 0 waiting, 1 being built, 2 built */
struct RMK_RULE
{
   std::string target;
   STRINGS sources;
   STRINGS options;
   int line = 0;
   int state = 0;
};

/* A .rmk file being built */
struct RMK
{
   const char *argv0;
   std::string makefile;
   std::vector<RMK_RULE> rules;
};

static int compilerDriver( int argc, char **argv );

/* ---------------------------------------------------------------------------------------------
   Output paths
   --------------------------------------------------------------------------------------------- */

/* <prefix>/lib next to bin/xdev */
static fs::path runtimeLibDir( const char *argv0 )
{
#if OS_WINDOWS
   std::vector<char> buffer( MAX_PATH );
   DWORD length = GetModuleFileNameA( NULL, buffer.data(), ( DWORD )buffer.size() );

   if( length > 0 && length < buffer.size() )
      return fs::path( std::string( buffer.data(), length ) ).parent_path().parent_path() / "lib";
#endif

   const std::string executable = llvm::sys::fs::getMainExecutable( argv0, ( void * )&runtimeLibDir );

   return fs::path( executable ).parent_path().parent_path() / "lib";
}

/* A path without extension gets .exe, or .dll for a module of --shared */
static fs::path binaryPath( const std::string &requestedPath, bool sharedLibrary )
{
   fs::path path( requestedPath );

#if OS_WINDOWS
   if( !path.has_extension() )
      path += IIF( sharedLibrary, ".dll", ".exe" );
#else
   UNUSED( sharedLibrary );
#endif

   return path;
}

static fs::path userLibDir( const char *argv0 )
{
   return runtimeLibDir( argv0 ) / "xdev";
}

/* On Windows the extension is compared without regard to case */
static bool hasExtension( const std::string &path, const char *expected )
{
   std::string extension = fs::path( path ).extension().string();

#if OS_WINDOWS
   for( char &ch : extension )
      ch = ( char )std::tolower( ( unsigned char )ch );
#endif

   return extension == expected;
}

/* ---------------------------------------------------------------------------------------------
   Program icon
   --------------------------------------------------------------------------------------------- */

/* Little-endian numbers of an .ico file */
static unsigned iconWord( const std::string &data, size_t at )
{
   const unsigned low = ( unsigned char )data[at];
   const unsigned high = ( unsigned char )data[at + 1];

   return low | ( high << 8 );
}

static unsigned dword( const std::string &data, size_t at )
{
   return iconWord( data, at ) | ( iconWord( data, at + 2 ) << 16 );
}

static void put16( std::string &to, unsigned value )
{
   to += ( char )( value & 0xFF );
   to += ( char )( ( value >> 8 ) & 0xFF );
}

static void put32( std::string &to, unsigned value )
{
   put16( to, value & 0xFFFF );
   put16( to, value >> 16 );
}

/* ICONDIR: reserved 0, type 1, the image count, then 16 bytes per image */
static bool isIcon( const std::string &data )
{
   if( data.size() < 6 || iconWord( data, 0 ) != 0 || iconWord( data, 2 ) != 1 )
      return false;

   return iconWord( data, 4 ) != 0 && data.size() >= 6 + 16 * ( size_t )iconWord( data, 4 );
}

/* One entry of a .res file: a 32-byte header, the bytes, then padding to 4 bytes */
static void resourceEntry( std::string &out, unsigned type, unsigned name, unsigned flags, const std::string &bytes )
{
   put32( out, ( unsigned )bytes.size() );
   put32( out, 32 );
   put16( out, 0xFFFF );
   put16( out, type );
   put16( out, 0xFFFF );
   put16( out, name );
   put32( out, 0 );
   put16( out, flags );
   put16( out, 0 );
   put32( out, 0 );
   put32( out, 0 );
   out += bytes;

   while( out.size() % 4 != 0 )
      out += '\0';
}

/*
 * The .ico images become the resources RT_ICON 1..n and RT_GROUP_ICON 1 of a .res file linked by LLD.
 * Windows shows the icon in Explorer; GUI programs also use it in their windows and on the taskbar.
 */
static bool writeIconResource( const std::string &icon, const std::string &resource, std::string &error )
{
   std::ifstream file( icon, std::ios::binary );
   const std::string data( ( std::istreambuf_iterator<char>( file ) ), std::istreambuf_iterator<char>() );
   std::string output;
   std::string group;
   unsigned count;
   std::ofstream out;

   if( !isIcon( data ) )
   {
      error = "file is not an .ico icon: " + icon;
      return false;
   }

   count = iconWord( data, 4 );
   resourceEntry( output, 0, 0, 0, std::string() );
   put16( group, 0 );
   put16( group, 1 );
   put16( group, count );

   for( unsigned i = 0; i < count; ++i )
   {
      const size_t at = 6 + 16 * ( size_t )i;
      const size_t size = dword( data, at + 8 );
      const size_t offset = dword( data, at + 12 );

      if( offset > data.size() || size > data.size() - offset )
      {
         error = "damaged .ico icon: " + icon;
         return false;
      }

      resourceEntry( output, 3, i + 1, 0x1010, data.substr( offset, size ) );
      group += data.substr( at, 12 );
      put16( group, i + 1 );
   }

   resourceEntry( output, 14, 1, 0x1030, group );

   out.open( resource, std::ios::binary );
   out.write( output.data(), ( std::streamsize )output.size() );

   if( !out )
   {
      error = "cannot write icon resources: " + resource;
      return false;
   }

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Libraries
   --------------------------------------------------------------------------------------------- */

/* A static library of the objects; a repeated file name gets the prefix memberN- */
static bool writeArchiveFile( const std::string &archivePath, const STRINGS &objectPaths, std::string &error )
{
   const auto mode = llvm::SymtabWritingMode::NormalSymtab;
   const auto kind = llvm::object::Archive::K_GNU;
   std::vector<llvm::NewArchiveMember> members;
   STRINGS memberNames;

   /* MemberName points into memberNames, which may not grow */
   members.reserve( objectPaths.size() );
   memberNames.reserve( objectPaths.size() );

   for( size_t i = 0; i < objectPaths.size(); ++i )
   {
      const std::string &path = objectPaths[i];
      auto member = llvm::NewArchiveMember::getFile( path, true );
      std::string memberName = fs::path( path ).filename().string();

      if( !member )
      {
         error = "cannot add object to archive: " + path + ": " + llvm::toString( member.takeError() );
         return false;
      }

      if( std::find( memberNames.begin(), memberNames.end(), memberName ) != memberNames.end() )
         memberName = "member" + std::to_string( i ) + "-" + memberName;

      memberNames.push_back( std::move( memberName ) );
      member->MemberName = memberNames.back();
      members.push_back( std::move( *member ) );
   }

   if( llvm::Error written = llvm::writeArchive( archivePath, members, mode, kind, true, false ) )
   {
      error = "cannot create archive: " + archivePath + ": " + llvm::toString( std::move( written ) );
      return false;
   }

   return true;
}

/* An import library of a DLL: name.dll.a */
static bool isImportLibraryFile( const fs::path &path )
{
   return hasExtension( path.string(), ".a" ) && hasExtension( path.stem().string(), ".dll" );
}

/* The import library libname.dll.a of make dynamic when it lies next to libname.a, otherwise the library itself */
static std::string importLibrary( const std::string &library )
{
   const fs::path imported = fs::path( library ).replace_extension( ".dll.a" );
   std::error_code code;

   if( fs::is_regular_file( imported, code ) )
      return imported.string();

   return library;
}

/* The static .a files of <prefix>/lib/xdev, sorted; a missing folder means none */
static bool readUserLibraries( const char *argv0, STRINGS &libraries, std::string &error )
{
   const fs::path directory = userLibDir( argv0 );
   std::error_code code;

   if( !fs::exists( directory, code ) )
   {
      if( code )
      {
         error = "cannot check the user library folder: " + code.message();
         return false;
      }

      return true;
   }

   for( fs::directory_iterator entry( directory, code ), end; entry != end && !code; entry.increment( code ) )
   {
      const fs::path &path = entry->path();

      if( entry->is_regular_file( code ) && !code && hasExtension( path.string(), ".a" ) && !isImportLibraryFile( path ) )
         libraries.push_back( path.string() );
   }

   if( code )
   {
      error = "cannot read the user library folder: " + code.message();
      return false;
   }

   std::sort( libraries.begin(), libraries.end() );

   return true;
}

/* A global function defined here, not only referenced; broken symbols are skipped */
static bool definedFunction( const llvm::object::SymbolRef &symbol, std::string &name )
{
   const uint32_t external = llvm::object::SymbolRef::SF_Undefined | llvm::object::SymbolRef::SF_Weak;
   auto flags = symbol.getFlags();
   auto type = symbol.getType();
   auto symbolName = symbol.getName();

   if( !flags || !type || !symbolName )
   {
      if( !flags )
         llvm::consumeError( flags.takeError() );

      if( !type )
         llvm::consumeError( type.takeError() );

      if( !symbolName )
         llvm::consumeError( symbolName.takeError() );

      return false;
   }

   if( ( *flags & llvm::object::SymbolRef::SF_Global ) == 0 || ( *flags & external ) != 0 )
      return false;

   if( *type != llvm::object::SymbolRef::ST_Function || symbolName->empty() )
      return false;

   name = symbolName->str();

   return true;
}

/* The functions an installed library defines */
static bool libraryFunctions( const std::string &library, std::set<std::string> &functions, std::string &error )
{
   auto buffer = llvm::MemoryBuffer::getFile( library );

   if( !buffer )
   {
      error = "cannot read user library '" + library + "': " + buffer.getError().message();
      return false;
   }

   auto archive = llvm::object::Archive::create( ( *buffer )->getMemBufferRef() );
   if( !archive )
   {
      error = "invalid user library '" + library + "': " + llvm::toString( archive.takeError() );
      return false;
   }

   llvm::Error childError = llvm::Error::success();

   for( const auto &child : ( *archive )->children( childError ) )
   {
      auto binary = child.getAsBinary();
      std::string name;

      if( !binary )
      {
         llvm::consumeError( binary.takeError() );
         continue;
      }

      const auto *object = llvm::dyn_cast<llvm::object::ObjectFile>( binary->get() );
      if( !object )
         continue;

      for( const auto &symbol : object->symbols() )
      {
         if( definedFunction( symbol, name ) )
            functions.insert( name );
      }
   }

   if( childError )
   {
      error = "cannot read the contents of user library '" + library + "': ";
      error += llvm::toString( std::move( childError ) );
      return false;
   }

   return true;
}

/* The same function in two installed libraries is an error */
static bool checkUserLibraryConflicts( const STRINGS &libraries, std::string &error )
{
   std::map<std::string, std::string> owners;

   for( const std::string &library : libraries )
   {
      std::set<std::string> functions;

      if( !libraryFunctions( library, functions, error ) )
         return false;

      for( const std::string &function : functions )
      {
         const auto found = owners.find( function );

         if( found != owners.end() )
         {
            error = "linker error: function '" + function + "' is defined in both user libraries:\n  ";
            error += found->second + "\n  " + library;
            return false;
         }

         owners.emplace( function, library );
      }
   }

   return true;
}

/* xdev install --list */
static int listLibraries( const char *argv0 )
{
   STRINGS libraries;
   std::string error;

   if( !readUserLibraries( argv0, libraries, error ) )
   {
      std::cerr << error << "\n";
      return 2;
   }

   for( const std::string &library : libraries )
      std::cout << fs::path( library ).filename().string() << "\n";

   return 0;
}

/* xdev install file.a: the library is copied to <prefix>/lib/xdev */
static int installLibrary( const char *argv0, const char *file )
{
   const fs::path directory = userLibDir( argv0 );
   const fs::path source = file;
   const fs::path target = directory / source.filename();
   std::error_code code;

   if( !fs::is_regular_file( source, code ) || code )
   {
      std::cerr << "library not found: " << source.string() << "\n";
      return 2;
   }

   fs::create_directories( directory, code );
   if( code )
   {
      std::cerr << "cannot create the user library folder: " << code.message() << "\n";
      return 2;
   }

   if( !fs::equivalent( source, target, code ) )
   {
      code.clear();
      fs::copy_file( source, target, fs::copy_options::overwrite_existing, code );

      if( code )
      {
         std::cerr << "cannot install library: " << code.message() << "\n";
         return 2;
      }
   }

   std::cout << "Installed '" << target.string() << "'.\n";

   return 0;
}

/* xdev uninstall name: name, name.a or libname.a in <prefix>/lib/xdev, with its import library name.dll.a */
static int uninstallLibrary( const char *argv0, const char *library )
{
   const fs::path directory = userLibDir( argv0 );
   fs::path name = library;
   fs::path target;
   fs::path imported;
   std::error_code code;

   if( name.empty() || name.has_parent_path() || name.has_root_path() )
   {
      std::cerr << "library name cannot contain a path\n";
      return 2;
   }

   if( !name.has_extension() )
   {
      const fs::path exact = directory / ( name.string() + ".a" );

      if( fs::is_regular_file( exact, code ) && !code )
         name += ".a";
      else
         name = "lib" + name.string() + ".a";
   }

   if( !hasExtension( name.string(), ".a" ) )
   {
      std::cerr << "library name must be an .a file\n";
      return 2;
   }

   target = directory / name;
   if( !fs::remove( target, code ) )
   {
      if( code )
         std::cerr << "cannot remove library: " << code.message() << "\n";
      else
         std::cerr << "library is not installed: " << target.string() << "\n";

      return 2;
   }

   std::cout << "Uninstalled '" << target.string() << "'.\n";

   /* The import library of make dynamic goes with the library */
   imported = fs::path( target ).replace_extension( ".dll.a" );
   if( fs::remove( imported, code ) )
      std::cout << "Uninstalled '" << imported.string() << "'.\n";
   else if( code )
   {
      std::cerr << "cannot remove import library: " << code.message() << "\n";
      return 2;
   }

   return 0;
}

/* xdev install and xdev uninstall; -1 for any other command */
static int manageUserLibraries( int argc, char **argv )
{
   const std::string command = argv[1];

   if( command == "install" && argc == 3 && std::string( argv[2] ) == "--list" )
      return listLibraries( argv[0] );

   if( command == "install" )
   {
      if( argc != 3 || !hasExtension( argv[2], ".a" ) )
      {
         std::cerr << "usage: xdev install <file.a>\n";
         return 2;
      }

      return installLibrary( argv[0], argv[2] );
   }

   if( command == "uninstall" )
   {
      if( argc != 3 )
      {
         std::cerr << "usage: xdev uninstall <name>\n";
         return 2;
      }

      return uninstallLibrary( argv[0], argv[2] );
   }

   return -1;
}

/* ---------------------------------------------------------------------------------------------
   Linking
   --------------------------------------------------------------------------------------------- */

#if OS_WINDOWS
static bool runLld( const std::vector<const char *> &args, const lld::DriverDef &driver, std::string &error )
{
   const std::vector<lld::DriverDef> drivers{ driver };
   std::string outText;
   std::string errText;
   llvm::raw_string_ostream outStream( outText );
   llvm::raw_string_ostream errStream( errText );
   const lld::Result result = lld::lldMain( args, outStream, errStream, drivers );

   if( result.retCode != 0 )
   {
      error = "LLD did not create the program: " + errText;
      return false;
   }

   return true;
}

/* The manifest of every program: Common Controls 6 and the active code page UTF-8 */
static const char manifestText[] =
   "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
   "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" manifestVersion=\"1.0\">\n"
   "  <dependency>\n"
   "    <dependentAssembly>\n"
   "      <assemblyIdentity type=\"win32\" name=\"Microsoft.Windows.Common-Controls\" version=\"6.0.0.0\"\n"
   "                        processorArchitecture=\"*\" publicKeyToken=\"6595b64144ccf1df\" language=\"*\"/>\n"
   "    </dependentAssembly>\n"
   "  </dependency>\n"
   "  <application xmlns=\"urn:schemas-microsoft-com:asm.v3\">\n"
   "    <windowsSettings>\n"
   "      <activeCodePage xmlns=\"http://schemas.microsoft.com/SMI/2019/WindowsSettings\">"
   "UTF-8</activeCodePage>\n"
   "    </windowsSettings>\n"
   "  </application>\n"
   "</assembly>\n";

/* The Windows libraries linked after the group */
static const char *windowsLibraries[] = {
   "-ladvapi32", "-ldinput8", "-lgdi32", "-limm32", "-lole32", "-loleaut32", "-lsetupapi",
   "-lshell32", "-luser32", "-luuid", "-lversion", "-lwinmm", "-lkernel32"
};

static bool writeManifest( const fs::path &path, std::string &error )
{
   std::ofstream file( path, std::ios::binary );

   file.write( manifestText, sizeof( manifestText ) - 1 );
   file.close();

   if( !file )
   {
      error = "cannot write the UTF-8 manifest: " + path.string();
      return false;
   }

   return true;
}

/* The MinGW runtime; builtins is the compiler-rt library */
static void addMingwRuntime( std::vector<const char *> &args, const char *builtins )
{
   args.push_back( "-lmingw32" );
   args.push_back( builtins );
   args.push_back( "-lunwind" );
   args.push_back( "-lmoldname" );
   args.push_back( "-lmingwex" );
   args.push_back( "-lmsvcrt" );
}

/* The folder of the C compiler: the folder of xDev when its lib holds the start files (a release, make install),
   otherwise the parent of the bin folder of clang.exe found on PATH */
static bool findCompilerDir( const std::string &libDir, fs::path &directory, std::string &error )
{
   std::vector<char> buffer( MAX_PATH );
   std::error_code code;
   DWORD length;

   if( fs::is_regular_file( fs::path( libDir ) / "crt2.o", code ) )
   {
      directory = fs::path( libDir ).parent_path();
      return true;
   }

   length = SearchPathA( NULL, "clang.exe", NULL, ( DWORD )buffer.size(), buffer.data(), NULL );

   if( length == 0 || length >= buffer.size() )
   {
      error = "clang.exe not found in PATH; add the bin folder of the MSYS2 clang64 environment to PATH";
      return false;
   }

   directory = fs::path( std::string( buffer.data(), length ) ).parent_path().parent_path();
   return true;
}

/* compiler-rt is in lib/clang/<version>/lib/windows; the version is the one folder in lib/clang */
static bool builtinsLibrary( const fs::path &compilerDir, std::string &builtins, std::string &error )
{
   const fs::path clangDir = compilerDir / "lib" / "clang";
   std::error_code code;

   for( const fs::directory_entry &entry : fs::directory_iterator( clangDir, code ) )
   {
      const fs::path path = entry.path() / "lib" / "windows" / "libclang_rt.builtins-x86_64.a";

      if( fs::is_regular_file( path ) )
      {
         builtins = path.string();
         return true;
      }
   }

   error = "libclang_rt.builtins-x86_64.a is missing in " + clangDir.string();
   return false;
}

/* LLD MinGW with the start files and libraries of the C compiler. A program gets the UTF-8 manifest; a module
   of --shared gets the DLL start file, exports only its public functions and writes its import library.
   --shared and --dynamic link libxdev.dll through libxdev.dll.a instead of libxdev.a. --gc-sections leaves out
   every function the program does not reach from main, the constructors, the exports and the REQUEST anchors */
static bool linkExecutable( const LINK &link, TEMP_FILES &temporary, std::string &error )
{
   const fs::path manifestPath = temporary.directory / "utf8.manifest";
   const std::string manifestInput = "--Xlink=/manifestinput:" + manifestPath.string();
   const std::string programManifest = "--Xlink=/manifestinput:" + link.manifest;
   const std::string libDirFlag = "-L" + link.libDir;
   const char *runtimeName = IIF( link.dynamicRuntime, "libxdev.dll.a", "libxdev.a" );
   const std::string runtimeLib = ( fs::path( link.libDir ) / runtimeName ).string();
   const std::string importLib = link.binary + ".a";
   fs::path compilerDir;
   std::string crt2;
   std::string crtBegin;
   std::string crtEnd;
   std::string builtins;
   std::string compilerLibFlag;
   STRINGS searchPaths;
   std::vector<const char *> args;
   std::error_code code;

   if( link.dynamicRuntime && !fs::is_regular_file( runtimeLib, code ) )
   {
      error = "missing " + runtimeLib + "; build xDev with make dynamic";
      return false;
   }

   if( !findCompilerDir( link.libDir, compilerDir, error ) || !builtinsLibrary( compilerDir, builtins, error ) )
      return false;

   crt2 = ( compilerDir / "lib" / IIF( link.sharedLibrary, "dllcrt2.o", "crt2.o" ) ).string();
   crtBegin = ( compilerDir / "lib" / "crtbegin.o" ).string();
   crtEnd = ( compilerDir / "lib" / "crtend.o" ).string();
   compilerLibFlag = "-L" + ( compilerDir / "lib" ).string();

   for( const std::string &path : link.libraryPaths )
      searchPaths.push_back( "-L" + path );

   searchPaths.push_back( "-L." );

   args = { "ld.lld", "-m", "i386pep", "-Bdynamic", "--gc-sections", "-o", link.binary.c_str(), crt2.c_str(),
            crtBegin.c_str() };

   if( link.sharedLibrary )
   {
      args.push_back( "--shared" );
      args.push_back( "--exclude-all-symbols" );
      args.push_back( "--out-implib" );
      args.push_back( importLib.c_str() );
   }
   else
   {
      temporary.files.push_back( manifestPath );

      if( !writeManifest( manifestPath, error ) )
         return false;

      args.push_back( "--Xlink=/manifest:embed" );
      args.push_back( manifestInput.c_str() );
      if( !link.manifest.empty() )
         args.push_back( programManifest.c_str() );
      args.push_back( "--subsystem" );
      args.push_back( IIF( link.windowsSubsystem, "windows", "console" ) );
   }

   for( const std::string &path : searchPaths )
      args.push_back( path.c_str() );

   args.push_back( libDirFlag.c_str() );
   args.push_back( compilerLibFlag.c_str() );
   args.push_back( link.object.c_str() );
   args.push_back( "--start-group" );

   for( const std::string &library : link.libraries )
      args.push_back( library.c_str() );

   args.push_back( runtimeLib.c_str() );
   args.push_back( "-lc++" );
   args.push_back( "-lc++abi" );
   args.push_back( "--end-group" );
   args.push_back( "-lm" );
   addMingwRuntime( args, builtins.c_str() );

   for( const char *library : windowsLibraries )
      args.push_back( library );

   addMingwRuntime( args, builtins.c_str() );
   args.push_back( "-lkernel32" );
   args.push_back( crtEnd.c_str() );

   return runLld( args, { lld::MinGW, &lld::mingw::link }, error );
}
#else
/* Linux: clang++ from PATH links the program; --gc-sections leaves out the functions the program does not reach */
static bool linkExecutable( const LINK &link, TEMP_FILES &, std::string &error )
{
   const std::string libDirFlag = "-L" + link.libDir;
   const std::string runtimeLib = ( fs::path( link.libDir ) / "libxdev.a" ).string();
   STRINGS searchPaths;
   std::vector<char *> args;
   pid_t pid;
   int status;

   args.push_back( const_cast<char *>( "clang++" ) );
   args.push_back( const_cast<char *>( "-Wl,--gc-sections" ) );
   args.push_back( const_cast<char *>( link.object.c_str() ) );

   for( const std::string &path : link.libraryPaths )
      searchPaths.push_back( "-L" + path );

   for( const std::string &path : searchPaths )
      args.push_back( const_cast<char *>( path.c_str() ) );

   args.push_back( const_cast<char *>( "-L." ) );
   args.push_back( const_cast<char *>( libDirFlag.c_str() ) );
   args.push_back( const_cast<char *>( "-Wl,--start-group" ) );

   for( const std::string &library : link.libraries )
      args.push_back( const_cast<char *>( library.c_str() ) );

   args.push_back( const_cast<char *>( runtimeLib.c_str() ) );
   args.push_back( const_cast<char *>( "-Wl,--end-group" ) );
   args.push_back( const_cast<char *>( "-lm" ) );
   args.push_back( const_cast<char *>( "-o" ) );
   args.push_back( const_cast<char *>( link.binary.c_str() ) );
   args.push_back( NULL );

   pid = fork();

   if( pid < 0 )
   {
      error = "cannot run clang++";
      return false;
   }

   if( pid == 0 )
   {
      execvp( args[0], args.data() );
      _exit( 127 );
   }

   if( waitpid( pid, &status, 0 ) < 0 || !WIFEXITED( status ) || WEXITSTATUS( status ) != 0 )
   {
      error = "clang++ did not create the program";
      return false;
   }

   return true;
}
#endif

/* ---------------------------------------------------------------------------------------------
   Standard include directory
   --------------------------------------------------------------------------------------------- */

/* <prefix>/include/xdev, next to bin/xdev */
static void addStandardIncludePath( const char *argv0, STRINGS &includePaths )
{
#if OS_WINDOWS
   std::wstring modulePath( MAX_PATH, L'\0' );
   DWORD length = 0;
   fs::path include;
   std::error_code code;

   UNUSED( argv0 );

   for( ;; )
   {
      length = GetModuleFileNameW( nullptr, &modulePath[0], ( DWORD )modulePath.size() );

      if( length == 0 )
         return;

      if( length < modulePath.size() )
         break;

      modulePath.resize( modulePath.size() * 2 );
   }

   modulePath.resize( length );
   include = ( fs::path( modulePath ).parent_path() / ".." / "include" / "xdev" ).lexically_normal();
#else
   const fs::path include = runtimeLibDir( argv0 ).parent_path() / "include" / "xdev";
   std::error_code code;
#endif

   if( fs::is_directory( include, code ) && !code )
      includePaths.push_back( include.string() );
}

/* ---------------------------------------------------------------------------------------------
   Compilation
   --------------------------------------------------------------------------------------------- */

/* The .ppo file may not replace the source or a header */
static bool writePpo( const std::string &path, const PREPROCESSED &source, std::string &error )
{
   std::error_code code;
   std::ofstream output;

   if( fs::exists( path, code ) )
   {
      for( const std::string &file : source.files )
      {
         if( fs::equivalent( path, file, code ) )
         {
            error = ".ppo file cannot replace a source or header: " + file;
            return false;
         }

         if( code )
            break;
      }
   }

   if( code )
   {
      error = code.message();
      return false;
   }

   output.open( path, std::ios::binary | std::ios::trunc );
   output << source.text;
   output.close();

   if( !output )
   {
      error = "cannot write: " + path;
      return false;
   }

   return true;
}

/* #stdout messages go to stdout, warnings to stderr; -E -o file writes the .ppo file */
static bool preprocessJob( const COMPILE &job, const OPTIONS &options, PREPROCESSED &source, std::string &error )
{
   const bool processed = preprocess( job.input, options.includePaths, options.definitions, source, error );

   for( const std::string &message : source.messages )
      std::cout << message << '\n';

   for( const std::string &warning : source.warnings )
      std::cerr << warning << '\n';

   if( !processed )
      return false;

   if( job.ppoPath.empty() )
      return true;

   return writePpo( job.ppoPath, source, error );
}

/* Every error of the parser as file:line:column: error: message */
static bool parseTokens( const TOKLIST &tokens, const PREPROCESSED &source, PROGRAM &program, std::string &error )
{
   PARSER parser( tokens );
   std::vector<std::string> errors;

   for( const CLASS_DECL &cls : program.importedClasses )
      parser.addClassType( cls.name );

   if( parser.parse( program, error ) )
      return true;

   for( const DIAGNOSTIC &diagnostic : parser.diagnostics() )
      errors.push_back( source.location( diagnostic.line, diagnostic.column ) + ": error: " + diagnostic.message );

   error = joinLines( errors );

   return false;
}

/* LLVM IR, then the object file */
static bool generateObject( const COMPILE &job, const PROGRAM &program, const PREPROCESSED &source, std::string &error )
{
   LLVM backend;
   const LOCATION location = [&]( int line ) { return source.location( line ); };
   const SOURCE_LINE sourceLine = [&]( int line ) { return source.sourceLine( line ); };

   if( !backend.generate( program, error, job.libraryModule, location, sourceLine, job.sharedModule ) )
      return false;

   if( job.printIr )
      std::cout << backend.ir();

   if( !job.irPath.empty() && !backend.writeIR( job.irPath, error ) )
      return false;

   return job.object.empty() || backend.writeObject( job.object, error );
}

/* Preprocessor, lexer, parser, semantic analysis, then LLVM; -E, -fsyntax-only and -ast-dump stop earlier */
static bool compileSource( const COMPILE &job, const OPTIONS &options, std::string &error )
{
   PREPROCESSED source;
   PROGRAM program;
   TOKLIST tokens;
   STRINGS warnings;
   bool parsed;
   const LOCATION location = [&]( int line ) { return source.location( line ); };

   if( !preprocessJob( job, options, source, error ) )
      return false;

   if( job.preprocessOnly )
   {
      if( job.ppoPath.empty() )
         std::cout << source.text;

      return true;
   }

   tokens = lex( source.text.c_str() );
   if( tokens.error != nullptr )
   {
      error = source.location( tokens.errorLine, tokens.errorColumn ) + ": error: " + tokens.error;
      toklistFree( &tokens );
      return false;
   }

   if( !classInterfaceRead( options.interfaces, program, error ) )
   {
      toklistFree( &tokens );
      error = "class description error: " + error;
      return false;
   }

   parsed = parseTokens( tokens, source, program, error );
   toklistFree( &tokens );

   if( !parsed )
      return false;

   if( !analyzeProgram( program, error, location,IIF( options.unusedWarnings, &warnings, nullptr ) ) )
      return false;

   for( const std::string &warning : warnings )
      std::cerr << warning << '\n';

   if( job.dumpAst )
      astDump( program );

   if( job.object.empty() && !job.printIr && job.irPath.empty() )
      return true;

   return generateObject( job, program, source, error );
}

/* A module of a program or of a library: an object file, no other output */
static COMPILE makeModuleJob( const std::string &input, const std::string &object )
{
   COMPILE job;

   job.input = input;
   job.object = object;
   job.libraryModule = true;

   return job;
}

/* ---------------------------------------------------------------------------------------------
   Help
   --------------------------------------------------------------------------------------------- */

/* xDev options follow C compiler conventions; only implemented options are listed */
static const char helpText[] =
   "\nUsage:    xdev [options] file.prg [module.prg | file.o | library.a ...]\n"
   "          xdev [options] (file.prg | file.o) [...] -o library.a\n"
   "          xdev --shared [options] module.prg [other.prg ...] [-o module.dll]\n"
   "          xdev -each [options] *.prg\n"
   "          xdev file.rmk\n"
   "          xdev install <library.a>\n"
   "          xdev install --list\n"
   "          xdev uninstall <name>\n"
   "\nPliki:\n"
   "  file.prg                First source file; contains Main and gives the output its name\n"
   "  module.prg              Another source file of the program\n"
   "  file.o, library.a       Object file or static library to link\n"
   "  icon.ico                Icon of a Windows program; at most one\n"
   "  file.manifest           Windows manifest joined with the program manifest; at most one\n"
   "  image.png, image.bmp    Picture built into the program under its own name\n"
   "  file.rmk                Build file: lines \"target: files [options]\", e.g. -Wno-unused;\n"
   "                          a target is built when it is missing or older than one of the files\n"
   "\nOpcje:\n"
   "  -h, --help              Show help\n"
   "  --version               Show version information\n"
   "  -o <file>               Set the output file; .a creates a static library\n"
   "  -c                      Create an object file without linking\n"
   "  -each                   Build every file.prg as a separate program\n"
   "  -E                      Run only the preprocessor; output to stdout or to -o <file>\n"
   "  -fsyntax-only           Check the syntax without writing any output\n"
   "  -Wno-unused             Do not warn about unused variables and parameters\n"
   "  -S -emit-llvm           Write LLVM IR to file.ll or -o <file>\n"
   "  -Xclang -ast-dump       Show the syntax tree without linking\n"
   "  -I <folder>             Add a folder of header files\n"
   "  -D <name>[=<value>]     Define a preprocessor macro\n"
   "  -L <folder>             Add a folder to search for libraries\n"
   "  -l <name>               Link the library of this name\n"
   "  --windows               Create a Windows GUI program without a console\n"
   "  --shared                Create a DLL module without Main\n"
   "  --dynamic               Link with the shared runtime libxdev.dll (xDev built with make dynamic)\n"
   "  --                      End of options\n"
   "\nWynik:\n"
   "  program                 file.exe on Windows, file on other systems\n"
   "  -c                      file.o\n"
   "  --shared                module.dll and the import library module.dll.a\n"
   "  -o library.a            Static library of .prg and .o files\n"
   "\nInne:\n"
   "  <prefix>/lib/xdev       Installed libraries are linked automatically\n"
   "  Unused( variable, ... ) In the code: variables unused on purpose, without a warning\n";

static void printVersion( std::ostream &output = std::cout )
{
   output << "xDev compiler " VER_NUMBER " (r" XDEV_REVISION ")\n";
   output << "Copyright (c) 2025-2026, " VER_URL "\n";
}

static void printHelp()
{
   printVersion();
   std::cout << helpText;
}

/* The version once per run, also when -each or a .rmk file starts several builds; a blank line follows */
static void banner()
{
   static bool shown = false;

   if( shown )
      return;

   printVersion( std::cerr );
   std::cerr << "\n";
   shown = true;
}

/* ---------------------------------------------------------------------------------------------
   Make file .rmk
   --------------------------------------------------------------------------------------------- */

/*
 * An .rmk file contains only "target: files" dependencies; xdev supplies the build commands.
 * An .o target uses one PRG; executables and .a libraries use PRGs, objects and libraries.
 * Headers are dependencies only. Words starting with "-" are joined xdev options (--windows, -Iinclude, -DNAME).
 * Targets are built when missing or older than an input, the .rmk file, the runtime or an automatically linked
 * user library.
 */

/* Runs the driver again in this process with a new command line */
static int runDriver( STRINGS args )
{
   std::vector<char *> argv;

   for( std::string &arg : args )
      argv.push_back( arg.data() );

   argv.push_back( nullptr );

   return compilerDriver( ( int )args.size(), argv.data() );
}

/* A name relative to the folder of the .rmk file */
static std::string rmkPath( const fs::path &base, const std::string &name )
{
   if( fs::path( name ).is_relative() && !base.empty() )
      return ( base / name ).string();

   return name;
}

/* The colon of "target: files"; a colon followed by a non-space (C:\path) belongs to a name */
static size_t rmkColon( const std::string &text )
{
   size_t colon = text.find( ':' );

   while( colon != std::string::npos && colon + 1 < text.size() && !std::isspace( ( unsigned char )text[colon + 1] ) )
      colon = text.find( ':', colon + 1 );

   return colon;
}

/* "target: files options"; the error message, or nullptr */
static const char *rmkRule( const std::string &text, const fs::path &base, RMK_RULE &rule )
{
   const size_t colon = rmkColon( text );
   std::istringstream left;
   std::istringstream right;
   std::string word;
   std::string extra;

   if( text[0] == ' ' || text[0] == '\t' )
      return "commands are not supported, xdev compiles and links by itself";

   if( colon != std::string::npos )
      left.str( text.substr( 0, colon ) );

   if( !( left >> rule.target ) || ( left >> extra ) || rule.target[0] == '.' )
      return "expected \"target: files\"";

   right.str( text.substr( colon + 1 ) );

   while( right >> word )
   {
      if( word[0] == '-' )
         rule.options.push_back( word );
      else
         rule.sources.push_back( rmkPath( base, word ) );
   }

   rule.target = rmkPath( base, rule.target );

   return nullptr;
}

/* // starts a comment, \ at the end of a line continues it */
static bool rmkRead( const fs::path &path, std::vector<RMK_RULE> &rules, std::string &error )
{
   std::ifstream input( path );
   std::string text;
   std::string line;
   int number = 0;
   int start = 0;

   if( !input )
   {
      error = "cannot open: " + path.string();
      return false;
   }

   while( std::getline( input, line ) )
   {
      const size_t comment = line.find( "//" );
      RMK_RULE rule;
      const char *message;
      bool more;

      ++number;

      if( comment != std::string::npos )
         line.erase( comment );

      while( !line.empty() && std::isspace( ( unsigned char )line.back() ) )
         line.pop_back();

      if( text.empty() )
         start = number;

      more = !line.empty() && line.back() == '\\';
      if( more )
         line.pop_back();

      text += line;

      if( more )
      {
         text += ' ';
         continue;
      }

      if( text.find_first_not_of( " \t" ) == std::string::npos )
      {
         text.clear();
         continue;
      }

      message = rmkRule( text, path.parent_path(), rule );
      text.clear();

      if( message )
      {
         error = path.string() + ":" + std::to_string( start ) + ": " + message;
         return false;
      }

      rule.line = start;
      rules.push_back( rule );
   }

   if( rules.empty() )
   {
      error = path.string() + ": no targets";
      return false;
   }

   return true;
}

static bool rmkBuild( RMK &make, size_t index, std::string &error );

/* The rules whose target is this source are built first */
static bool rmkDependencies( RMK &make, const std::string &source, std::string &error )
{
   const fs::path wanted = fs::path( source ).lexically_normal();

   for( size_t i = 0; i < make.rules.size(); ++i )
   {
      if( fs::path( make.rules[i].target ).lexically_normal() == wanted && !rmkBuild( make, i, error ) )
         return false;
   }

   return true;
}

/* Files passed to xdev besides the PRG files */
static bool isLinkInput( const std::string &source )
{
   if( hasExtension( source, ".o" ) || hasExtension( source, ".a" ) )
      return true;

   if( hasExtension( source, ".manifest" ) )
      return true;

   return hasExtension( source, ".png" ) || hasExtension( source, ".bmp" ) || hasExtension( source, ".ico" );
}

/* A program is built again when the runtime or an installed library is newer */
static bool newerLibraries( const char *argv0, fs::file_time_type built, bool &outdated, std::string &error )
{
   const fs::path runtime = runtimeLibDir( argv0 ) / "libxdev.a";
   STRINGS userLibraries;
   std::error_code code;

   if( fs::is_regular_file( runtime, code ) && fs::last_write_time( runtime, code ) > built )
      outdated = true;

   if( !readUserLibraries( argv0, userLibraries, error ) )
      return false;

   for( const std::string &library : userLibraries )
   {
      if( fs::is_regular_file( library, code ) && fs::last_write_time( library, code ) > built )
         outdated = true;
   }

   return true;
}

/* xdev [-c] files options -o target */
static bool rmkRun( const char *argv0, const RMK_RULE &rule, STRINGS args )
{
   if( hasExtension( rule.target, ".o" ) )
      args.insert( args.begin(), "-c" );

   args.insert( args.end(), rule.options.begin(), rule.options.end() );
   args.push_back( "-o" );
   args.push_back( rule.target );
   args.insert( args.begin(), argv0 );

   return runDriver( args ) == 0;
}

/* The sources first, then the target when it is missing or older than a source */
static bool rmkBuild( RMK &make, size_t index, std::string &error )
{
   RMK_RULE &rule = make.rules[index];
   const std::string where = make.makefile + ":" + std::to_string( rule.line ) + ": ";
   const bool object = hasExtension( rule.target, ".o" );
   std::error_code code;
   fs::file_time_type built;
   bool outdated;
   STRINGS args;
   size_t programs = 0;

   if( rule.state == 2 )
      return true;

   if( rule.state == 1 )
   {
      error = where + "circular dependency: " + rule.target;
      return false;
   }

   rule.state = 1;
   outdated = !fs::exists( rule.target, code );

   if( !outdated )
      built = fs::last_write_time( rule.target, code );

   if( !outdated && fs::last_write_time( make.makefile, code ) > built )
      outdated = true;

   for( const std::string &source : rule.sources )
   {
      if( !rmkDependencies( make, source, error ) )
         return false;

      if( !fs::exists( source, code ) )
      {
         error = where + "missing file: " + source;
         return false;
      }

      if( !outdated && fs::last_write_time( source, code ) > built )
         outdated = true;

      /* The PRG files come first, in their order; the first one names the program */
      if( hasExtension( source, ".prg" ) )
      {
         args.insert( args.begin() + ( long )programs, source );
         ++programs;
      }
      else if( isLinkInput( source ) )
         args.push_back( source );
   }

   if( !outdated && !object && !newerLibraries( make.argv0, built, outdated, error ) )
      return false;

   if( programs == 0 || ( object && args.size() != 1 ) )
   {
      if( object )
         error = where + ".o target requires one PRG file: " + rule.target;
      else
         error = where + "target requires at least one PRG file: " + rule.target;

      return false;
   }

   if( !outdated )
      std::cerr << "'" << rule.target << "' is up to date.\n";
   else if( !rmkRun( make.argv0, rule, args ) )
   {
      error = where + "not built: " + rule.target;
      return false;
   }

   rule.state = 2;

   return true;
}

static int runMake( const char *argv0, const std::string &makefile )
{
   RMK make{ argv0, makefile, {} };
   std::string error;

   if( !rmkRead( makefile, make.rules, error ) )
   {
      std::cerr << error << "\n";
      return 2;
   }

   for( size_t i = 0; i < make.rules.size(); ++i )
   {
      if( !rmkBuild( make, i, error ) )
      {
         std::cerr << error << "\n";
         return 1;
      }
   }

   return 0;
}

/* ---------------------------------------------------------------------------------------------
   -each
   --------------------------------------------------------------------------------------------- */

/* Options whose value is the next word */
static bool takesValue( const std::string &arg )
{
   return arg == "-L" || arg == "-l" || arg == "-D" || arg == "-I" || arg == "-Xclang";
}

/* xdev -each a.prg b.prg ...: every PRG becomes a separate program with the same options */
static int runEach( int argc, char **argv )
{
   STRINGS options;
   STRINGS programs;
   STRINGS failed;

   for( int i = 1; i < argc; ++i )
   {
      const std::string arg = argv[i];

      if( arg == "-each" )
         continue;

      if( arg.compare( 0, 2, "-o" ) == 0 )
      {
         std::cerr << "-each does not accept -o; every program is named after its PRG file\n";
         return 2;
      }

      if( hasExtension( arg, ".prg" ) )
      {
         programs.push_back( arg );
         continue;
      }

      options.push_back( arg );

      if( takesValue( arg ) && i + 1 < argc )
         options.emplace_back( argv[++i] );
   }

   if( programs.empty() )
   {
      std::cerr << "-each requires PRG files\n";
      return 2;
   }

   for( const std::string &program : programs )
   {
      STRINGS args = { argv[0], program };

      args.insert( args.end(), options.begin(), options.end() );

      if( runDriver( args ) != 0 )
         failed.push_back( program );
   }

   for( const std::string &program : failed )
      std::cerr << "not built: " << program << "\n";

   return IIF( failed.empty(), 0, 1 );
}

/* ---------------------------------------------------------------------------------------------
   Command line
   --------------------------------------------------------------------------------------------- */

/* The message on stderr; exit code 2 */
static int usageError( const std::string &message )
{
   std::cerr << message << "\n";

   return 2;
}

static bool reject( const std::string &message )
{
   std::cerr << message << "\n";

   return false;
}

/* Several PRG files only when a program is built */
static bool rejectModes()
{
   return reject( "incompatible options; one PRG file is required, several only when a program is built; use --help" );
}

/* Options without a value */
static bool readFlag( const std::string &arg, OPTIONS &options )
{
   if( arg == "-c" )
      options.compileOnly = true;
   else if( arg == "-E" )
      options.preprocessOnly = true;
   else if( arg == "-fsyntax-only" )
      options.syntaxOnly = true;
   else if( arg == "-Wno-unused" )
      options.unusedWarnings = false;
   else if( arg == "-S" )
      options.assembly = true;
   else if( arg == "-emit-llvm" )
      options.emitLLVM = true;
   else if( arg == "--windows" )
      options.windowsSubsystem = true;
   else if( arg == "--shared" )
      options.sharedLibrary = true;
   else if( arg == "--dynamic" )
      options.dynamicRuntime = true;
   else
      return false;

   return true;
}

/* -o file, -L folder, -l name, -D name[=value] and -I folder, also written together: -Iinclude */
static void addOptionValue( char option, const std::string &value, OPTIONS &options )
{
   switch( option )
   {
   case 'o': options.outputPath = value; break;
   case 'L': options.libraryPaths.push_back( value ); break;
   case 'l': options.libraries.push_back( "-l" + value ); break;
   case 'D': options.definitions.push_back( value ); break;
   case 'I': options.includePaths.push_back( value ); break;
   }
}

/* What a separate value of -o, -L, -l, -D and -I must be */
static const char *valueMissing( char option )
{
   switch( option )
   {
   case 'D': return " requires a name or NAME=value";
   case 'I': return " requires a folder";
   default:  return " requires an argument";
   }
}

/* The next word as the value of an option; nullptr when it is missing or empty */
static const char *nextValue( int argc, char **argv, int &i )
{
   if( ++i == argc || !*argv[i] )
      return nullptr;

   return argv[i];
}

/* One option starting with -; -1 when the build goes on, otherwise the exit code */
static int readOption( const std::string &arg, int argc, char **argv, int &i, OPTIONS &options )
{
   const bool valueOption = std::string( "oLlDI" ).find( arg[1] ) != std::string::npos;
   const char *value;

   if( readFlag( arg, options ) )
      return -1;

   if( valueOption && arg.size() > 2 )
   {
      addOptionValue( arg[1], arg.substr( 2 ), options );
      return -1;
   }

   if( valueOption )
   {
      value = nextValue( argc, argv, i );
      if( !value )
         return usageError( arg + valueMissing( arg[1] ) );

      addOptionValue( arg[1], value, options );
      return -1;
   }

   if( arg == "-Xclang" )
   {
      if( ++i == argc || std::string( argv[i] ) != "-ast-dump" )
         return usageError( "supported command: -Xclang -ast-dump" );

      options.dumpAst = true;
      return -1;
   }

   if( arg == "--help" || arg == "-h" )
   {
      printHelp();
      return 0;
   }

   if( arg == "--version" )
   {
      printVersion();
      return 0;
   }

   return usageError( "unknown option: " + arg );
}

/* -1 when the build goes on, otherwise the exit code; after -- every word is an input */
static int readOptions( int argc, char **argv, OPTIONS &options )
{
   bool endOptions = false;

   for( int i = 1; i < argc; ++i )
   {
      const std::string arg = argv[i];
      int result;

      if( endOptions || arg.empty() || arg[0] != '-' )
      {
         options.inputs.push_back( arg );
         continue;
      }

      if( arg == "--" )
      {
         endOptions = true;
         continue;
      }

      result = readOption( arg, argc, argv, i, options );
      if( result >= 0 )
         return result;
   }

   return -1;
}

/* Objects, libraries, pictures and the icon leave the list of PRG inputs */
static void sortInputs( OPTIONS &options )
{
   STRINGS sources;

   for( const std::string &input : options.inputs )
   {
      /* hasExtension() ignores the case on Windows, like the rest of the command line */
      if( options.archiveOutput && ( hasExtension( input, ".o" ) || hasExtension( input, ".obj" ) ) )
         options.objects.push_back( input );
      else if( hasExtension( input, ".a" ) || hasExtension( input, ".o" ) || hasExtension( input, ".obj" ) || hasExtension( input, ".lib" ) )
         options.libraries.push_back( input );
      else if( hasExtension( input, ".png" ) || hasExtension( input, ".bmp" ) )
         options.images.push_back( input );
      else if( hasExtension( input, ".ico" ) )
         options.icons.push_back( input );
      else if( hasExtension( input, ".manifest" ) )
         options.manifests.push_back( input );
      else
         sources.push_back( input );
   }

   options.inputs = sources;
}

/* -c, -E, -fsyntax-only or -ast-dump, and -emit-llvm are one mode each */
static int countModes( const OPTIONS &options )
{
   int modes = 0;

   if( options.compileOnly )
      ++modes;

   if( options.preprocessOnly )
      ++modes;

   if( options.syntaxOnly || options.dumpAst )
      ++modes;

   if( options.emitLLVM )
      ++modes;

   return modes;
}

/* A mode that writes no program */
static bool noProgram( const OPTIONS &options )
{
   if( options.compileOnly || options.preprocessOnly || options.syntaxOnly )
      return true;

   return options.dumpAst || options.emitLLVM;
}

/* -o library.a: PRG files and objects, no other mode and no libraries */
static bool checkArchive( const OPTIONS &options, int modes )
{
   const bool empty = options.inputs.empty() && options.objects.empty();

   if( modes != 0 || empty || !options.libraries.empty() || !options.libraryPaths.empty() )
      return reject( "incompatible options for an .a archive; at least one PRG file or object is required; use --help" );

   for( const std::string &input : options.inputs )
   {
      if( !hasExtension( input, ".prg" ) )
      {
         std::cerr << ".a archive accepts PRG files and .o objects: " << input << "\n";
         return false;
      }
   }

   return true;
}

/* Options that do not go together */
static bool checkOptions( const OPTIONS &options )
{
   const bool media = !options.images.empty() || !options.icons.empty() || !options.manifests.empty();
   const bool runtimeDll = options.sharedLibrary || options.dynamicRuntime;
   const int modes = countModes( options );

#if !OS_WINDOWS
   if( options.windowsSubsystem )
      return reject( "--windows is available only on Windows" );

   if( runtimeDll )
      return reject( "--shared and --dynamic are for now available only on Windows" );
#endif

   if( options.windowsSubsystem && ( options.archiveOutput || options.assembly || noProgram( options ) ) )
      return reject( "--windows can be used only when a program is linked" );

   if( runtimeDll && ( options.archiveOutput || options.assembly || noProgram( options ) ) )
      return reject( "--shared and --dynamic can be used only when linking" );

   if( options.sharedLibrary && options.dynamicRuntime )
      return reject( "--dynamic applies to a program; a --shared module always uses libxdev.dll" );

   if( options.sharedLibrary && options.windowsSubsystem )
      return reject( "--windows applies to a program, not to a --shared module" );

   if( options.icons.size() > 1 )
      return reject( "a program has only one .ico icon" );

   if( options.manifests.size() > 1 )
      return reject( "a program has only one .manifest file" );

   if( media && ( options.archiveOutput || options.sharedLibrary || noProgram( options ) ) )
      return reject( ".png and .bmp pictures, an .ico icon and a .manifest file can be put only into a program" );

   if( options.assembly != options.emitLLVM )
      return reject( "writing LLVM IR requires -S -emit-llvm; writing assembly is not supported" );

   if( options.archiveOutput )
      return checkArchive( options, modes );

   /* Several PRG files only when a program is built */
   if( options.inputs.empty() || modes > 1 || ( modes != 0 && options.inputs.size() > 1 ) )
      return rejectModes();

   if( modes != 0 && ( !options.libraries.empty() || !options.libraryPaths.empty() ) )
      return rejectModes();

   if( ( options.syntaxOnly || options.dumpAst ) && !options.outputPath.empty() )
      return rejectModes();

   return true;
}

/* -o, or the name of the first PRG file with the extension */
static std::string defaultOutput( const OPTIONS &options, const char *extension )
{
   if( !options.outputPath.empty() )
      return options.outputPath;

   return fs::path( options.inputs[0] ).filename().replace_extension( extension ).string();
}

static void outputPaths( OPTIONS &options )
{
   if( options.compileOnly )
      options.objPath = defaultOutput( options, ".o" );
   else if( options.preprocessOnly )
      options.ppoPath = IIF( options.outputPath == "-", std::string(), options.outputPath );
   else if( options.emitLLVM )
      options.irPath = defaultOutput( options, ".ll" );
   else if( options.sharedLibrary )
      options.binPath = defaultOutput( options, ".dll" );
   else if( !options.archiveOutput && !options.syntaxOnly && !options.dumpAst )
      options.binPath = defaultOutput( options, IIF( OS_WINDOWS, ".exe", "" ) );

   /* -S -emit-llvm -o - prints the IR */
   options.printIr = options.emitLLVM && options.irPath == "-";
   if( options.printIr )
      options.irPath.clear();

   if( !options.binPath.empty() )
      options.binary = binaryPath( options.binPath, options.sharedLibrary );

   if( options.archiveOutput )
      options.archive = options.outputPath;
}

/* Two paths name the same file; on Windows without regard to case */
static bool samePath( const fs::path &a, const fs::path &b, std::error_code &code )
{
   std::string left;
   std::string right;

   if( code )
      return false;

   left = fs::weakly_canonical( a, code ).string();
   if( code )
      return false;

   right = fs::weakly_canonical( b, code ).string();
   if( code )
      return false;

#if OS_WINDOWS
   for( char &c : left )
      c = ( char )std::tolower( ( unsigned char )c );

   for( char &c : right )
      c = ( char )std::tolower( ( unsigned char )c );
#endif

   return left == right;
}

/* Output i may not replace an input or an earlier output */
static bool checkOutput( const OPTIONS &options, const PATHS &outputs, size_t i, std::error_code &code )
{
   const fs::path &output = outputs[i];

   for( const std::string &input : options.inputs )
   {
      if( samePath( output, input, code ) )
         return reject( "output file cannot replace the source" );
   }

   for( const std::string &library : options.libraries )
   {
      if( library.compare( 0, 2, "-l" ) != 0 && samePath( output, library, code ) )
         return reject( "output file cannot replace an input library" );
   }

   for( const std::string &object : options.objects )
   {
      if( samePath( output, object, code ) )
         return reject( "output file cannot replace an input object" );
   }

   for( size_t j = 0; j < i; ++j )
   {
      if( !outputs[j].empty() && samePath( output, outputs[j], code ) )
         return reject( "output files must have different paths" );
   }

   return true;
}

static bool checkOutputs( const OPTIONS &options )
{
   PATHS outputs = { options.binary, options.archive, options.objPath };
   std::error_code code;

   outputs.push_back( options.irPath );
   outputs.push_back( options.ppoPath );

   for( size_t i = 0; i < outputs.size(); ++i )
   {
      if( !outputs[i].empty() && !checkOutput( options, outputs, i, code ) )
         return false;
   }

   if( code )
      return reject( code.message() );

   return true;
}

/* A running program cannot be replaced; the linker would stop the process without a message */
static bool checkBinary( const fs::path &binary )
{
   std::error_code code;
   std::fstream test;

   if( binary.empty() || !fs::exists( binary, code ) )
      return true;

   test.open( binary, std::ios::in | std::ios::out | std::ios::binary );
   if( !test )
   {
      std::cerr << "cannot write '" << binary.string();
      std::cerr << "': the program is running or the file is locked\n";
      return false;
   }

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Build
   --------------------------------------------------------------------------------------------- */

/* -lname: libname.a in the first folder that has it; empty when none does */
static std::string findLibrary( const std::string &library, const STRINGS &folders )
{
   for( const std::string &path : folders )
   {
      const fs::path candidate = fs::path( path ) / ( "lib" + library.substr( 2 ) + ".a" );
      std::error_code code;

      if( fs::is_regular_file( candidate, code ) )
         return candidate.string();
   }

   return std::string();
}

/* Libraries given as files, and every -lname found as libname.a */
static void addLibraryInputs( const STRINGS &libraries, const STRINGS &search, STRINGS &inputs )
{
   for( const std::string &library : libraries )
   {
      std::string found;

      if( library.compare( 0, 2, "-l" ) != 0 )
      {
         inputs.push_back( library );
         continue;
      }

      found = findLibrary( library, search );
      if( !found.empty() )
         inputs.push_back( found );
   }
}

/* Files that may hold class descriptions: objects, libraries, installed libraries and the runtime */
static bool loadInterfaces( const char *argv0, OPTIONS &options, std::string &error )
{
   STRINGS search = options.libraryPaths;
   STRINGS userLibraries;

   search.push_back( "." );
   options.interfaces = options.objects;
   addLibraryInputs( options.libraries, search, options.interfaces );

   if( !readUserLibraries( argv0, userLibraries, error ) )
      return false;

   options.interfaces.insert( options.interfaces.end(), userLibraries.begin(), userLibraries.end() );
   options.interfaces.push_back( ( runtimeLibDir( argv0 ) / "libxdev.a" ).string() );

   return true;
}

/* -o library.a: every PRG becomes an object of the archive; a PRG sees the classes of the ones before */
static int buildArchive( OPTIONS &options, TEMP_FILES &temporary )
{
   std::string error;

   for( size_t i = 0; i < options.inputs.size(); ++i )
   {
      std::string object;

      std::cerr << "Compiling '" << options.inputs[i] << "'...\n";
      object = temporary.object( i ).string();

      if( !compileSource( makeModuleJob( options.inputs[i], object ), options, error ) )
      {
         std::cerr << error << "\nCompilation failed.\n";
         return 1;
      }

      options.objects.push_back( object );
      options.interfaces.insert( options.interfaces.begin(), object );
   }

   std::cerr << "Creating static library '" << options.archive.string() << "'... " << std::flush;

   if( !writeArchiveFile( options.archive.string(), options.objects, error ) )
   {
      std::cerr << "Failed.\n" << error << "\nCreating the archive failed.\n";
      return 2;
   }

   std::cerr << "Done.\n";

   return 0;
}

static int linkFailed( const std::string &error )
{
   std::cerr << "Failed.\n" << error << "\nLinking failed.\n";

   return 2;
}

/* The pictures go into the program as the table resources, the icon as a Windows resource */
static bool addResources( const OPTIONS &options, LINK &link, TEMP_FILES &temporary, std::string &error )
{
   if( !options.images.empty() )
   {
      const fs::path resources = temporary.directory / "resources.o";

      temporary.files.push_back( resources );

      if( !llvmResources( options.images, resources.string(), error ) )
         return false;

      link.libraries.insert( link.libraries.begin(), resources.string() );
   }

#if OS_WINDOWS
   if( !options.icons.empty() )
   {
      const fs::path icon = temporary.directory / "icon.res";

      temporary.files.push_back( icon );

      if( !writeIconResource( options.icons[0], icon.string(), error ) )
         return false;

      link.libraries.insert( link.libraries.begin(), icon.string() );
   }
#endif

   return true;
}

/* Folders searched for DLLs and -l libraries */
static void addImportSearch( const char *argv0, const OPTIONS &options, STRINGS &search )
{
   std::error_code code;
   const fs::path currentPath = fs::current_path( code );

   if( !code )
      search.push_back( currentPath.string() );

   search.push_back( fs::path( options.inputs[0] ).parent_path().string() );
   search.push_back( runtimeLibDir( argv0 ).string() );
   search.push_back( userLibDir( argv0 ).string() );
}

/* link.libraries holds the modules of the program; resources, libraries and DLL imports are added */
static int linkProgram( const char *argv0, const OPTIONS &options, LINK &link, TEMP_FILES &temporary )
{
   const char *action = IIF( options.sharedLibrary, "Creating DLL module '", "Creating program '" );
   STRINGS importInputs = { link.object };
   STRINGS importSearch = options.libraryPaths;
   STRINGS imports;
   STRINGS userLibraries;
   std::string error;
   bool imported;

   std::cerr << action << options.binary.string() << "'... " << std::flush;

   link.libDir = runtimeLibDir( argv0 ).string();
   link.binary = options.binary.string();
   link.libraryPaths = options.libraryPaths;
   link.windowsSubsystem = options.windowsSubsystem;
   link.manifest = IIF( options.manifests.empty(), std::string(), options.manifests[0] );
   link.sharedLibrary = options.sharedLibrary;
   link.dynamicRuntime = options.dynamicRuntime || options.sharedLibrary;
   importInputs.insert( importInputs.end(), link.libraries.begin(), link.libraries.end() );

   if( !addResources( options, link, temporary, error ) )
      return linkFailed( error );

   link.libraries.insert( link.libraries.end(), options.libraries.begin(), options.libraries.end() );

   if( !readUserLibraries( argv0, userLibraries, error ) || !checkUserLibraryConflicts( userLibraries, error ) )
      return linkFailed( error );

   addImportSearch( argv0, options, importSearch );
   importInputs.push_back( ( runtimeLibDir( argv0 ) / "libxdev.a" ).string() );

   /* --shared and --dynamic link a library built also as a DLL through its import library */
   for( const std::string &library : userLibraries )
   {
      importInputs.push_back( library );
      link.libraries.push_back( IIF( link.dynamicRuntime, importLibrary( library ), library ) );
   }

   addLibraryInputs( options.libraries, importSearch, importInputs );

   imported = dllImports( importInputs, importSearch, temporary.directory.string(), imports, error );

   for( const std::string &path : imports )
   {
#if OS_WINDOWS
      temporary.files.emplace_back( path );
#endif
      link.libraries.push_back( path );
   }

   if( !imported || !linkExecutable( link, temporary, error ) )
      return linkFailed( error );

   std::cerr << "Done.\n";

   return 0;
}

static void reportOutput( const OPTIONS &options )
{
   if( !options.objPath.empty() )
      std::cerr << "Object file written to '" << options.objPath << "'... Done.\n";
   else if( !options.irPath.empty() )
      std::cerr << "LLVM IR written to '" << options.irPath << "'... Done.\n";
   else if( !options.ppoPath.empty() )
      std::cerr << "Preprocessor output written to '" << options.ppoPath << "'... Done.\n";
   else
      std::cerr << "Done.\n";
}

/* The other PRG files of a program are compiled first, so the first file sees their classes */
static int buildProgram( const char *argv0, OPTIONS &options, TEMP_FILES &temporary )
{
   const char *action = IIF( options.preprocessOnly, "Preprocessing '", "Compiling '" );
   STRINGS modules;
   COMPILE job;
   LINK link;
   std::string error;

   for( size_t i = 1; i < options.inputs.size(); ++i )
   {
      std::string module;
      COMPILE moduleJob;

      std::cerr << "Compiling '" << options.inputs[i] << "'...\n";
      module = temporary.object( i ).string();
      moduleJob = makeModuleJob( options.inputs[i], module );
      moduleJob.sharedModule = options.sharedLibrary;

      if( !compileSource( moduleJob, options, error ) )
      {
         std::cerr << error << "\nCompilation failed.\n";
         return 1;
      }

      modules.push_back( module );
      options.interfaces.insert( options.interfaces.begin(), module );
   }

   std::cerr << action << options.inputs[0] << "'...\n";

   job.input = options.inputs[0];
   job.object = IIF( options.binPath.empty(), options.objPath, temporary.object( 0 ).string() );
   job.libraryModule = !options.objPath.empty() || options.sharedLibrary;
   job.sharedModule = options.sharedLibrary;
   job.dumpAst = options.dumpAst;
   job.printIr = options.printIr;
   job.irPath = options.irPath;
   job.preprocessOnly = options.preprocessOnly;
   job.ppoPath = options.ppoPath;

   if( !compileSource( job, options, error ) )
   {
      std::cerr << error << "\nCompilation failed.\n";
      return 1;
   }

   if( options.binPath.empty() )
   {
      reportOutput( options );
      return 0;
   }

   link.object = job.object;
   link.libraries = modules;

   return linkProgram( argv0, options, link, temporary );
}

static int buildAll( const char *argv0, OPTIONS &options )
{
   std::string error;
   TEMP_FILES temporary;

   if( !options.binPath.empty() || ( options.archiveOutput && !options.inputs.empty() ) )
   {
      if( !temporary.create( error ) )
         return usageError( error );
   }

   banner();

   if( !loadInterfaces( argv0, options, error ) )
   {
      std::cerr << error << "\nCompilation failed.\n";
      return 2;
   }

   if( options.archiveOutput )
      return buildArchive( options, temporary );

   return buildProgram( argv0, options, temporary );
}

static int compilerDriver( int argc, char **argv )
{
   OPTIONS options;
   int result;

   if( argc == 1 )
   {
      printHelp();
      return 0;
   }

   if( std::string( argv[1] ) == "install" || std::string( argv[1] ) == "uninstall" )
      return manageUserLibraries( argc, argv );

   if( argc == 2 && hasExtension( argv[1], ".rmk" ) )
      return runMake( argv[0], argv[1] );

   for( int i = 1; i < argc; ++i )
   {
      if( std::string( argv[i] ) == "-each" )
         return runEach( argc, argv );
   }

   result = readOptions( argc, argv, options );
   if( result >= 0 )
      return result;

   addStandardIncludePath( argv[0], options.includePaths );
   options.archiveOutput = !options.outputPath.empty() && hasExtension( options.outputPath, ".a" );
   sortInputs( options );

   if( !checkOptions( options ) )
      return 2;

   outputPaths( options );

   if( !checkOutputs( options ) || !checkBinary( options.binary ) )
      return 2;

   return buildAll( argv[0], options );
}

/* MinGW expands wildcards such as *.prg in the command line */
#if defined( __MINGW32__ )
extern "C" int _dowildcard = -1;
#endif

int main( int argc, char **argv )
{
   try
   {
      return compilerDriver( argc, argv );
   }
   catch( const std::out_of_range & )
   {
      std::cerr << "internal compiler error: missing metadata entry or index out of range\n";
   }
   catch( const std::exception &error )
   {
      std::cerr << "compiler error: " << error.what() << '\n';
   }

   return 1;
}
