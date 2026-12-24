/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Backend
 * File......: interface.cpp
 *
 */

/*
 * The class description of a library, one line per entry:
 *
 *    XDEVCLS 1
 *    C name parents
 *    M kind name scope type typeName params...
 *    F kind name procedure result resultTypeName [param type typeName]...
 *
 * An empty name is written as -.
 */

#include "internal.h"
#include "interface.hpp"

#include <cctype>
#include <filesystem>
#include <sstream>
#include <unordered_set>

#include <llvm/Object/Archive.h>
#include <llvm/Object/ObjectFile.h>
#include <llvm/Support/MemoryBuffer.h>

namespace fs = std::filesystem;

/* The classes read so far; a class found in two libraries is taken from the first one */
struct CLASS_IMPORT
{
   PROGRAM &program;
   std::unordered_set<std::string> known;
};

/* One description: the class being read; skip is set for a class known already */
struct CLASS_READER
{
   CLASS_IMPORT &classes;
   CLASS_DECL *current = nullptr;
   bool skip = false;
};

static const char interfaceHeader[] = "XDEVCLS 1";

static std::string upperName( const std::string &value )
{
   std::string key = value;

   for( char &ch : key )
      ch = ( char )std::toupper( ( unsigned char )ch );

   return key;
}

static std::string encodeField( const std::string &value )
{
   return IIF( value.empty(), std::string( "-" ), value );
}

static std::string decodeField( const std::string &field )
{
   return IIF( field == "-", std::string(), field );
}

static bool readTypeName( const std::string &name, DECL_TYPE &type )
{
   for( int i = 0; i <= ( int )DECL_TYPE::HASH; ++i )
   {
      if( name == declTypeName( ( DECL_TYPE )i ) )
      {
         type = ( DECL_TYPE )i;
         return true;
      }
   }

   return false;
}

/* ---------------------------------------------------------------------------------------------
   Writing
   --------------------------------------------------------------------------------------------- */

static void writeMember( std::ostringstream &out, const CLASS_MEMBER &member )
{
   out << "M " << member.kind << ' ' << member.name << ' ' << member.scope;
   out << ' ' << declTypeName( member.type ) << ' ' << encodeField( member.typeName );

   for( const std::string &param : member.params )
      out << ' ' << param;

   out << '\n';
}

static void writeParam( std::ostringstream &out, const FUNCTION &function, const std::string &param )
{
   const std::string key = upperName( param );
   const auto type = function.paramTypes.find( key );
   const auto typeName = function.paramTypeNames.find( key );
   DECL_TYPE declared = DECL_TYPE::ANY;
   std::string name;

   if( type != function.paramTypes.end() )
      declared = type->second;

   if( typeName != function.paramTypeNames.end() )
      name = typeName->second;

   out << ' ' << param << ' ' << declTypeName( declared ) << ' ' << encodeField( name );
}

static void writeMethod( std::ostringstream &out, const FUNCTION &function )
{
   const char *result = "-";

   if( function.resultType )
      result = declTypeName( *function.resultType );

   out << "F " << function.methodKind << ' ' << function.methodName << ' ' << IIF( function.isProcedure, 1, 0 );
   out << ' ' << result << ' ' << encodeField( function.resultTypeName );

   for( const std::string &param : function.params )
      writeParam( out, function, param );

   out << '\n';
}

/* The class line, the members and the method bodies of the class */
static void writeClass( std::ostringstream &out, const PROGRAM &program, const CLASS_DECL &cls )
{
   std::string parents;

   for( const std::string &parent : cls.parents )
   {
      if( !parents.empty() )
         parents += ',';

      parents += parent;
   }

   out << "C " << cls.name << ' ' << encodeField( parents ) << '\n';

   for( const CLASS_MEMBER &member : cls.members )
      writeMember( out, member );

   for( const FUNCTION &function : program.functions )
   {
      if( function.className != cls.name || function.methodName.empty() )
         continue;

      if( function.isDataInitializer || function.isClassDataInitializer )
         continue;

      writeMethod( out, function );
   }
}

std::string classInterfaceWrite( const PROGRAM &program )
{
   std::ostringstream out;

   if( program.classes.empty() )
      return {};

   out << interfaceHeader << '\n';

   for( const CLASS_DECL &cls : program.classes )
      writeClass( out, program, cls );

   return out.str();
}

/* ---------------------------------------------------------------------------------------------
   Reading
   --------------------------------------------------------------------------------------------- */

/* C name parents; a class read from another library already is skipped with its lines */
static bool readClass( std::istringstream &fields, CLASS_READER &reader )
{
   std::string name;
   std::string parents;
   std::istringstream list;

   if( !( fields >> name >> parents ) )
      return false;

   reader.skip = !reader.classes.known.insert( name ).second;
   if( reader.skip )
      return true;

   reader.classes.program.importedClasses.emplace_back();
   reader.current = &reader.classes.program.importedClasses.back();
   reader.current->name = name;

   list.str( decodeField( parents ) );
   for( std::string parent; std::getline( list, parent, ',' ); )
      reader.current->parents.push_back( parent );

   return true;
}

static bool readMember( std::istringstream &fields, CLASS_READER &reader )
{
   CLASS_MEMBER member;
   std::string type;
   std::string typeName;

   if( reader.skip )
      return true;

   if( reader.current == nullptr )
      return false;

   if( !( fields >> member.kind >> member.name >> member.scope >> type >> typeName ) || !readTypeName( type, member.type ) )
      return false;

   member.typeName = decodeField( typeName );

   for( std::string param; fields >> param; )
      member.params.push_back( param );

   reader.current->members.push_back( std::move( member ) );

   return true;
}

static bool readParams( std::istringstream &fields, FUNCTION &function )
{
   for( std::string param, type, typeName; fields >> param >> type >> typeName; )
   {
      DECL_TYPE declared;

      if( !readTypeName( type, declared ) )
         return false;

      function.params.push_back( param );

      if( declared != DECL_TYPE::ANY )
         function.paramTypes.emplace( upperName( param ), declared );

      if( typeName != "-" )
         function.paramTypeNames.emplace( upperName( param ), typeName );
   }

   return true;
}

/* A method body becomes the function __XDEV_CLASS_KIND_NAME */
static bool readMethod( std::istringstream &fields, CLASS_READER &reader )
{
   FUNCTION function;
   int procedure;
   std::string result;
   std::string resultTypeName;

   if( reader.skip )
      return true;

   if( reader.current == nullptr )
      return false;

   if( !( fields >> function.methodKind >> function.methodName >> procedure >> result >> resultTypeName ) )
      return false;

   function.className = reader.current->name;
   function.name = "__XDEV_" + function.className + "_" + function.methodKind + "_" + function.methodName;
   function.isProcedure = procedure != 0;
   function.resultTypeName = decodeField( resultTypeName );

   if( result != "-" )
   {
      DECL_TYPE type;

      if( !readTypeName( result, type ) )
         return false;

      function.resultType = type;
   }

   if( !readParams( fields, function ) )
      return false;

   reader.classes.program.importedMethods.push_back( std::move( function ) );

   return true;
}

/* false for a line that cannot be read */
static bool readLine( const std::string &line, CLASS_READER &reader )
{
   std::istringstream fields( line );
   std::string tag;

   fields >> tag;

   if( tag == "C" )
      return readClass( fields, reader );

   if( tag == "M" )
      return readMember( fields, reader );

   if( tag == "F" )
      return readMethod( fields, reader );

   return tag.empty();
}

/* The text of one .xdevcls section */
static bool parseInterface( llvm::StringRef text, const std::string &source, CLASS_IMPORT &classes, std::string &error )
{
   std::istringstream in( text.str() );
   CLASS_READER reader{ classes };
   std::string line;

   if( !std::getline( in, line ) )
   {
      error = source + ": damaged class description";
      return false;
   }

   if( line != interfaceHeader )
   {
      error = source + ": unsupported class description version (" + line + "); rebuild the library";
      return false;
   }

   while( std::getline( in, line ) )
   {
      if( !readLine( line, reader ) )
      {
         error = source + ": damaged class description";
         return false;
      }
   }

   return true;
}

static bool collect( llvm::MemoryBufferRef buffer, CLASS_IMPORT &classes, std::string &error );

static bool collectArchive( llvm::object::Archive &archive, CLASS_IMPORT &classes, std::string &error )
{
   auto archiveError = llvm::Error::success();

   for( const auto &child : archive.children( archiveError ) )
   {
      auto member = child.getMemoryBufferRef();

      if( !member )
      {
         llvm::consumeError( std::move( archiveError ) );
         error = llvm::toString( member.takeError() );
         return false;
      }

      if( !collect( *member, classes, error ) )
      {
         llvm::consumeError( std::move( archiveError ) );
         return false;
      }
   }

   if( archiveError )
   {
      error = llvm::toString( std::move( archiveError ) );
      return false;
   }

   return true;
}

/* The classes of an object file, or of every object in an archive */
static bool collect( llvm::MemoryBufferRef buffer, CLASS_IMPORT &classes, std::string &error )
{
   const std::string source = buffer.getBufferIdentifier().str();
   auto binary = llvm::object::createBinary( buffer );
   llvm::object::ObjectFile *object;

   if( !binary )
   {
      error = source + ": " + llvm::toString( binary.takeError() );
      return false;
   }

   if( auto *archive = llvm::dyn_cast<llvm::object::Archive>( binary->get() ) )
      return collectArchive( *archive, classes, error );

   object = llvm::dyn_cast<llvm::object::ObjectFile>( binary->get() );
   if( !object )
      return true;

   for( const auto &section : object->sections() )
   {
      auto name = section.getName();

      if( !name )
      {
         error = llvm::toString( name.takeError() );
         return false;
      }

      if( *name != ".xdevcls" )
         continue;

      auto contents = section.getContents();
      if( !contents )
      {
         error = llvm::toString( contents.takeError() );
         return false;
      }

      if( !parseInterface( *contents, source, classes, error ) )
         return false;
   }

   return true;
}

bool classInterfaceRead( const std::vector<std::string> &inputs, PROGRAM &program, std::string &error )
{
   CLASS_IMPORT classes{ program, {} };

   for( const std::string &input : inputs )
   {
      std::error_code code;

      if( !fs::is_regular_file( input, code ) )
         continue;

      auto buffer = llvm::MemoryBuffer::getFile( input );
      if( !buffer )
      {
         error = input + ": " + buffer.getError().message();
         return false;
      }

      if( !collect( ( *buffer )->getMemBufferRef(), classes, error ) )
         return false;
   }

   return true;
}
