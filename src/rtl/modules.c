/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: modules.c
 *
 */

#include "internal.h"
#include "classes.h"
#include "platform.h"
#include "version.h"

#if OS_WINDOWS
#include <windows.h>
#endif

/* One compiled module: its four lifecycle callbacks, the DLL of ModuleLoad() it came from (NULL for the
   modules of the program) and how far it got (0 registered, 1 statics set, 2 INIT done, 3 EXIT done) */
typedef struct MODULE_NODE
{
   FUNCPTR statics;
   FUNCPTR init;
   FUNCPTR exit;
   FUNCPTR clear;
   struct MODULE_NODE *next;
   struct MODULE_NODE *previous;
   void *owner;
   int state;
} MODULE_NODE;

/* moduleVersion() of a DLL module of xdev --shared */
typedef int32_t ( *MODULE_VERSION )( void );

/* The modules in the order of registration, the phase of the program: 0 registering, 1 running, 2 EXIT done, 3 cleared */
static MODULE_NODE *modules;
static MODULE_NODE *lastModule;
static int modulePhase;
static int moduleCallback;
static ITEM commandArguments = ITEM_NIL_INIT;

/* The DLLs of ModuleLoad(), the handle is the position from 1, a freed DLL leaves NULL and its handle is not reused */
static void **libraries;
static size_t libraryCount;

static void callbackRestore( int *previous )
{
   moduleCallback = *previous;
}

static void moduleFree( MODULE_NODE **node )
{
   xfree( *node );
}

/* ---------------------------------------------------------------------------------------------
   Command line arguments
   --------------------------------------------------------------------------------------------- */

/* The arguments of the program, element 1 is the program itself */
void commandArgsInit( int32_t argc, const char *const *argv )
{
   int32_t index;

   ItemClear( &commandArguments );
   ArrayNew( &commandArguments, IIF( argc > 0, argc, 0 ) );
   for( index = 0; index < argc; ++index )
      ArraySetC( &commandArguments, ( size_t )index + 1, argv[index] );
}

/* The number of arguments without the program */
void commandArgCount( CALL_CTX *ctx )
{
   int64_t count = ArrayLen( &commandArguments );

   retnint( ctx, IIF( count > 0, count - 1, 0 ) );
}

/* Argument position, 0 is the program, a position out of range gives "" */
void commandArgValue( CALL_CTX *ctx, int64_t position )
{
   int64_t count = ArrayLen( &commandArguments );

   if( position >= 0 && position < count )
      retc( ctx, ArrayGetCPtr( &commandArguments, ( size_t )position + 1 ) );
   else
      retc( ctx, "" );
}

/* ---------------------------------------------------------------------------------------------
   Module lifecycle
   --------------------------------------------------------------------------------------------- */

/* A global constructor of every module registers its callbacks: before main(), or inside the LoadLibrary() of
   ModuleLoad(), which starts the module after LoadLibrary() returns */
void moduleRegister( FUNCPTR statics, FUNCPTR init, FUNCPTR exit, FUNCPTR clear )
{
   MODULE_NODE *node;

   if( modulePhase > 1 )
      return;

   node = ( MODULE_NODE * )xgrab( sizeof( *node ) );
   *node = ( MODULE_NODE ){ statics, init, exit, clear, NULL, lastModule, NULL, 0 };
   if( lastModule != NULL )
      lastModule->next = node;
   else
      modules = node;

   lastModule = node;
}

/* The statics of all modules first, then the INIT procedures, both in the order of registration */
void modulesInit( int32_t argc, const ARG *args )
{
   MODULE_NODE *node;

   if( modulePhase != 0 )
      return;

   modulePhase = 1;
   int previous __attribute__( ( cleanup( callbackRestore ) ) ) = moduleCallback;
   moduleCallback = 1;

   for( node = modules; node != NULL; node = node->next )
   {
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      CALL_CTX call = { NULL, 0, &result, NULL, NULL };

      node->state = 1;
      node->statics( &call );
   }

   for( node = modules; node != NULL; node = node->next )
   {
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      CALL_CTX call = { args, argc, &result, NULL, NULL };

      node->state = 2;
      node->init( &call );
   }
}

/* The EXIT procedures of the modules whose INIT ran, in the reverse order, not from inside a callback */
void modulesExit( void )
{
   MODULE_NODE *node;

   if( modulePhase != 1 || moduleCallback )
      return;

   modulePhase = 2;
   int previous __attribute__( ( cleanup( callbackRestore ) ) ) = moduleCallback;
   moduleCallback = 1;

   for( node = lastModule; node != NULL; node = node->previous )
   {
      if( node->state == 2 )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         CALL_CTX call = { NULL, 0, &result, NULL, NULL };

         node->state = 3;
         callCleanup( node->exit, &call );
      }
   }
}

/* EXIT if it did not run yet, then the statics of every started module are cleared and the module released, in the reverse order */
void modulesClear( void )
{
   MODULE_NODE *node;

   if( modulePhase == 3 || moduleCallback )
      return;

   modulesExit();
   modulePhase = 3;

   while( ( node = lastModule ) != NULL )
   {
      MODULE_NODE *owned __attribute__( ( cleanup( moduleFree ) ) ) = node;

      lastModule = node->previous;
      if( node->state != 0 )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         CALL_CTX call = { NULL, 0, &result, NULL, NULL };

         callCleanup( node->clear, &call );
      }
   }

   modules = NULL;
   modulePhase = 0;
   ItemClear( &commandArguments );
   xfree( libraries );
   libraries = NULL;
   libraryCount = 0;
}

/* ---------------------------------------------------------------------------------------------
   Modules loaded while the program runs: ModuleLoad(), ModuleCall(), ModuleUnload()
   --------------------------------------------------------------------------------------------- */

#if OS_WINDOWS
/* A runtime error of the module functions */
static void moduleFail( CALL_CTX *ctx, int genCode, int subCode, const char *description, const char *operation )
{
   ERROR_DEF error = { 2, genCode, subCode, 0, "BASE", description, operation };

   errorRaiseDefinition( ctx->result, &error, NULL, NULL );
}

/* A UTF-8 path as a wide string, allocated by xgrab() */
static wchar_t *wideName( const char *path )
{
   int size = MultiByteToWideChar( CP_UTF8, 0, path, -1, NULL, 0 );
   wchar_t *name = ( wchar_t * )xgrabArray( ( size_t )size, sizeof( wchar_t ) );

   MultiByteToWideChar( CP_UTF8, 0, path, -1, name, size );

   return name;
}

/* The bytes of a loaded DLL, from its PE header */
static size_t librarySize( HMODULE library )
{
   const IMAGE_DOS_HEADER *dos = ( const IMAGE_DOS_HEADER * )library;
   const IMAGE_NT_HEADERS *headers = ( const IMAGE_NT_HEADERS * )( ( const char * )library + dos->e_lfanew );

   return headers->OptionalHeader.SizeOfImage;
}

/* The handle of a DLL already in the table, 0 when it is not there */
static int64_t libraryHandle( HMODULE library )
{
   size_t i;

   for( i = 0; i < libraryCount; ++i )
   {
      if( libraries[i] == ( void * )library )
         return ( int64_t )i + 1;
   }

   return 0;
}

/* The DLL of a handle, NULL when the handle was never given or the DLL is freed */
static HMODULE moduleLibrary( int64_t handle )
{
   if( handle < 1 || ( uint64_t )handle > libraryCount )
      return NULL;

   return ( HMODULE )libraries[handle - 1];
}

/* A new handle at the end of the table */
static int64_t libraryAdd( HMODULE library )
{
   libraries = ( void ** )xreallocArray( libraries, libraryCount + 1, sizeof( void * ) );
   libraries[libraryCount++] = ( void * )library;

   return ( int64_t )libraryCount;
}

/* Take a node out of the list of modules */
static void moduleUnlink( MODULE_NODE *node )
{
   if( node->previous != NULL )
      node->previous->next = node->next;
   else
      modules = node->next;

   if( node->next != NULL )
      node->next->previous = node->previous;
   else
      lastModule = node->previous;
}

/* The modules registered after mark come from a DLL that is not kept: they go without running */
static void modulesDiscard( MODULE_NODE *mark )
{
   MODULE_NODE *node;

   while( ( node = lastModule ) != mark )
   {
      moduleUnlink( node );
      xfree( node );
   }
}

/* The modules registered after mark belong to library: their statics are set, then their INIT procedures run */
static void modulesStart( MODULE_NODE *mark, HMODULE library )
{
   MODULE_NODE *first = IIF( mark != NULL, mark->next, modules );
   MODULE_NODE *node;

   int previous __attribute__( ( cleanup( callbackRestore ) ) ) = moduleCallback;
   moduleCallback = 1;

   for( node = first; node != NULL; node = node->next )
      node->owner = ( void * )library;

   for( node = first; node != NULL; node = node->next )
   {
      if( node->owner == ( void * )library && node->state == 0 )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         CALL_CTX call = { NULL, 0, &result, NULL, NULL };

         node->state = 1;
         node->statics( &call );
      }
   }

   for( node = first; node != NULL; node = node->next )
   {
      if( node->owner == ( void * )library && node->state == 1 )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         CALL_CTX call = { NULL, 0, &result, NULL, NULL };

         node->state = 2;
         node->init( &call );
      }
   }
}

/* The EXIT procedures of the modules of library in the reverse order, then their statics are cleared and they go */
static void modulesStop( HMODULE library )
{
   MODULE_NODE *node;
   MODULE_NODE *previousNode;

   int previous __attribute__( ( cleanup( callbackRestore ) ) ) = moduleCallback;
   moduleCallback = 1;

   for( node = lastModule; node != NULL; node = node->previous )
   {
      if( node->owner == ( void * )library && node->state == 2 )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         CALL_CTX call = { NULL, 0, &result, NULL, NULL };

         node->state = 3;
         callCleanup( node->exit, &call );
      }
   }

   for( node = lastModule; node != NULL; node = previousNode )
   {
      previousNode = node->previous;
      if( node->owner != ( void * )library )
         continue;

      if( node->state != 0 )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         CALL_CTX call = { NULL, 0, &result, NULL, NULL };

         callCleanup( node->clear, &call );
      }

      moduleUnlink( node );
      xfree( node );
   }
}
#endif

/* ModuleLoad( cFile ): the DLL of xdev --shared is loaded, its statics are set and its INIT procedures run, a DLL
   loaded before gives its handle again */
void moduleLoad( CALL_CTX *ctx )
{
#if OS_WINDOWS
   const char *path = parc( ctx, 1 );
   MODULE_NODE *mark = lastModule;
   wchar_t *name = wideName( path );
   HMODULE library = LoadLibraryW( name );
   MODULE_VERSION version;
   const char *description = NULL;
   int subCode = 0;
   int64_t handle;

   xfree( name );

   if( library == NULL )
   {
      modulesDiscard( mark );
      moduleFail( ctx, 21, 1950, "Module cannot be loaded", path );
      return;
   }

   handle = libraryHandle( library );
   if( handle != 0 )
   {
      FreeLibrary( library );
      retnint( ctx, handle );
      return;
   }

   version = ( MODULE_VERSION )( void ( * )( void ) )GetProcAddress( library, "moduleVersion" );
   if( version == NULL )
   {
      description = "File is not an xDev module";
      subCode = 1951;
   }
   else if( version() != VER_MODULE )
   {
      description = "Module was built for another runtime version";
      subCode = 1952;
   }

   if( description != NULL )
   {
      modulesDiscard( mark );
      FreeLibrary( library );
      moduleFail( ctx, 30, subCode, description, path );
      return;
   }

   handle = libraryAdd( library );
   modulesStart( mark, library );
   retnint( ctx, handle );
#else
   errorRaiseNamed( ctx->result, 1900, "MODULELOAD" );
#endif
}

/* ModuleCall( nHandle, cFunction, ... ): a public function of a loaded module gets the arguments after cFunction */
void moduleCall( CALL_CTX *ctx )
{
#if OS_WINDOWS
   HMODULE library = moduleLibrary( parnint( ctx, 1 ) );
   const char *name = parc( ctx, 2 );
   CALL_CTX call = { ctx->args + 2, ctx->argc - 2, ctx->result, NULL, NULL };
   FUNCPTR function;
   char *symbol;

   if( library == NULL )
   {
      moduleFail( ctx, 1, 1953, "Module is not loaded", "MODULECALL" );
      return;
   }

   symbol = xstrupr( xstrdup( name ) );
   function = ( FUNCPTR )( void ( * )( void ) )GetProcAddress( library, symbol );
   xfree( symbol );

   if( function == NULL )
   {
      moduleFail( ctx, 12, 1954, "Function does not exist in the module", name );
      return;
   }

   function( &call );
#else
   errorRaiseNamed( ctx->result, 1900, "MODULECALL" );
#endif
}

/* ModuleUnload( nHandle ): the EXIT procedures of the module run, its statics are cleared and the DLL is freed
   .F. when the handle is not loaded, the program is ending or a class of the module is registered */
void moduleUnload( CALL_CTX *ctx )
{
#if OS_WINDOWS
   const int64_t handle = parnint( ctx, 1 );
   HMODULE library = moduleLibrary( handle );

   if( library == NULL || modulePhase != 1 || clsUsesCode( library, librarySize( library ) ) )
   {
      retl( ctx, 0 );
      return;
   }

   modulesStop( library );
   libraries[handle - 1] = NULL;
   FreeLibrary( library );
   retl( ctx, 1 );
#else
   errorRaiseNamed( ctx->result, 1900, "MODULEUNLOAD" );
#endif
}
