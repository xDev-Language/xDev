/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-internal.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <xdev/dbstruct.ch>
#include <xdev/rddsys.ch>
#include <xdev/fileio.ch>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static DBF_SESSION *currentSession;
static char           defaultDriver[DBF_MAX_DRIVER_NAME + 1] = "DBFNTX";
static int            lastNetError;

const char *dbfDefaultDriver( void )
{
   return defaultDriver;
}

int dbfNetError( void )
{
   return lastNetError;
}

void dbfNetErrorSet( int netError )
{
   lastNetError = netError;
}

void dbfTextDrop( DBF_TEXT *text )
{
   dbfTextClear( text );
}

void dbfSchemaDrop( DBF_SCHEMA **schema )
{
   dbfSchemaDestroy( *schema );
}

DBF_SESSION *dbfRuntimeSession( void )
{
   if( currentSession == NULL )
      currentSession = dbfSessionCreate();
   return currentSession;
}

DBF dbfCurrent( void )
{
   return dbfSessionCurrent( dbfRuntimeSession() );
}

DBF dbfCursorArea( CALL_CTX *ctx, const char *operation )
{
   DBF area = dbfCurrent();
   if( area != NULL )
   {
      DBF_STATUS status = dbfAreaPrepare( area );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return NULL;
      }
   }
   return area;
}

DBF dbfRequireArea( CALL_CTX *ctx, const char *operation )
{
   DBF area = dbfCurrent();

   if( area == NULL )
      dbfRaise( ctx, DBF_AREA_NOT_FOUND, operation );
   return area;
}

int dbfInteger( const ITEM *item, int64_t *value )
{
   if( item != NULL )
   {
      if( item->type == IT_INTEGER )
      {
         *value = item->u.integer;
         return 1;
      }
      if( item->type == IT_DOUBLE && isfinite( item->u.dbl ) && item->u.dbl >= -0x1p63 && item->u.dbl < 0x1p63 )
      {
         *value = ( int64_t )item->u.dbl;
         return 1;
      }
   }
   return 0;
}

// DB_SETHEADER_* mode; YYEAR and EOL conflict with the xDev 7 header and are rejected
int dbfSetHeaderMode( const ITEM *item, int64_t *mode )
{
   return dbfInteger( item, mode ) && ( *mode & ~( int64_t )DB_SETHEADER_MASK ) == 0 &&
          ( *mode & ( DB_SETHEADER_YYEAR | DB_SETHEADER_EOL ) ) == 0;
}

int dbfString( const ITEM *item )
{
   return item != NULL && item->type == IT_STRING && memchr( item->u.string.data, '\0', item->u.string.len ) == NULL;
}

int dbfOptional( CALL_CTX *ctx, int argument )
{
   return pcount( ctx ) < argument || ARG_ISNIL( ctx, argument );
}

void dbfSetRelation( CALL_CTX *ctx, int scoped, const char *operation )
{
   DBF             parent = dbfRequireArea( ctx, operation );
   DBF             child;
   DBF_RELATION *relation;
   DBF_STATUS      status;
   int64_t         number = 0;

   if( parent == NULL )
      return;
   if( !dbfString( paritem( ctx, 1 ) ) )
      dbfInteger( paritem( ctx, 1 ), &number );
   child = IIF( ARG_ISCHAR( ctx, 1 ), dbfSessionAlias( parent->session, parc( ctx, 1 ) ),
                IIF( number == 0, parent, dbfSessionArea( parent->session, ( uint32_t )number ) ) );
   if( child == NULL )
   {
      dbfRaise( ctx, DBF_AREA_NOT_FOUND, operation );
      return;
   }
   status = dbfAreaSetRelation( parent, child, paritem( ctx, 2 ), paritem( ctx, 3 ) );
   if( status == DBF_OK )
   {
      for( relation = parent->relations; relation->next != NULL; relation = relation->next )
      {
      }
      relation->scoped = scoped || parl( ctx, 4 );
   }
   dbfRaise( ctx, status, operation );
   ret( ctx );
}

static const char *baseName( const char *path )
{
   const char *name = path;

   for( ; *path != '\0'; ++path )
   {
      if( *path == '/' || *path == '\\' || *path == ':' )
         name = path + 1;
   }
   return name;
}

char *dbfTableName( const char *name )
{
   const char *base = baseName( name );
   size_t      length = strlen( name );
   int         extension = strchr( base, '.' ) != NULL;
   char       *resolved = ( char * )xgrab( length + IIF( extension, 1, 5 ) );
   char       *path;

   memcpy( resolved, name, length );
   memcpy( resolved + length, IIF( extension, "", ".dbf" ), IIF( extension, 1, 5 ) );
   path = fileDefName( resolved );
   xfree( resolved );
   return path;
}

char *dbfOpenPath( const char *name )
{
   DBF_TEXT   initial __attribute__( ( cleanup( dbfTextDrop ) ) ) = { dbfTableName( name ), 0 };
   int        isFile, isDirectory;

   if( strpbrk( name, "/\\:" ) == NULL && ( !fsExists( initial.data, &isFile, &isDirectory ) || !isFile ) )
   {
      const char *search = setPath( NULL );
      while( *search != '\0' )
      {
         size_t      length = strcspn( search, ";," );
         DBF_TEXT    candidate __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
         const char *base = baseName( initial.data );
         int         slash = length != 0 && strchr( "/\\:", search[length - 1] ) == NULL;

         candidate.data = ( char * )xgrab( length + slash + strlen( base ) + 1 );
         memcpy( candidate.data, search, length );
         if( slash )
            candidate.data[length] = '/';
         strcpy( candidate.data + length + slash, base );
         if( fsExists( candidate.data, &isFile, &isDirectory ) && isFile )
         {
            char *found = candidate.data;
            candidate.data = NULL;
            return found;
         }
         search += length;
         if( *search != '\0' )
            ++search;
      }
   }
   {
      char *resolved = initial.data;
      initial.data = NULL;
      return resolved;
   }
}

char *dbfAliasName( const char *path )
{
   const char *base = baseName( path );
   const char *extension = strrchr( base, '.' );
   size_t      length = IIF( extension != NULL, ( size_t )( extension - base ), strlen( base ) );
   char       *alias;
   size_t      i;

   if( length == 0 )
      return xstrdup( "DBF" );
   alias = ( char * )xgrab( length + 1 );
   for( i = 0; i < length; ++i )
   {
      unsigned char character = ( unsigned char )base[i];
      if( character >= 'a' && character <= 'z' )
         character = ( unsigned char )( character - 'a' + 'A' );
      alias[i] = IIF( character == '_' || ( character >= 'A' && character <= 'Z' ) ||
                         ( i != 0 && character >= '0' && character <= '9' ),
                      ( char )character, '_' );
   }
   alias[length] = '\0';
   return alias;
}

DBF_STATUS dbfSchema( const ITEM *structure, DBF_SCHEMA **schema )
{
   DBF_TEXT          specifications __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_FIELD_SPEC *fields;
   int64_t           count = ArrayLen( structure );
   size_t            i;

   if( count <= 0 || count > ( UINT16_MAX - 34 ) / 32 )
      return DBF_INVALID_SCHEMA;
   specifications.data = ( char * )xgrab( ( size_t )count * sizeof( DBF_FIELD_SPEC ) );
   fields = ( DBF_FIELD_SPEC * )specifications.data;
   for( i = 0; i < ( size_t )count; ++i )
   {
      const ITEM *row = ArrayGetItemPtr( structure, i + 1 );
      const ITEM *name, *type;
      int64_t       length, decimals;

      if( !IS_ARRAY( row ) || ArrayLen( row ) < DBS_ALEN )
         return DBF_INVALID_SCHEMA;
      name = ArrayGetItemPtr( row, DBS_NAME );
      type = ArrayGetItemPtr( row, DBS_TYPE );
      if( !dbfString( name ) || !dbfString( type ) || type->u.string.len != 1 ||
          !dbfInteger( ArrayGetItemPtr( row, DBS_LEN ), &length ) ||
          !dbfInteger( ArrayGetItemPtr( row, DBS_DEC ), &decimals ) || decimals < 0 || decimals > UINT8_MAX )
         return DBF_INVALID_SCHEMA;
      fields[i].name = name->u.string.data;
      fields[i].type = ( DBF_FIELD_TYPE )type->u.string.data[0];
      if( fields[i].type >= 'a' && fields[i].type <= 'z' )
         fields[i].type = ( DBF_FIELD_TYPE )( fields[i].type - 'a' + 'A' );
      if( fields[i].type == DBF_LOGICAL )
         fields[i].length = 1;
      else
      {
         if( length <= 0 || length > UINT16_MAX )
            return DBF_INVALID_SCHEMA;
         fields[i].length = ( uint16_t )length;
      }
      fields[i].decimals = ( uint8_t )decimals;
   }
   return dbfSchemaCreate( fields, ( size_t )count, schema );
}

int dbfContention( DBF_STATUS status )
{
   return status == DBF_LOCK_FAILED || ( ( status == DBF_OPEN_ERROR || status == DBF_CREATE_ERROR ) &&
                                         ( fsError() == 32 || fsError() == 33 ) );
}

DBF_STATUS dbfCloseAreas( int continueAfterError )
{
   DBF_SESSION *session = dbfRuntimeSession();
   DBF_STATUS     first = DBF_OK;
   uint32_t       after = 0;

   for( ;; )
   {
      DBF          area = session->areas;
      uint32_t     number;
      DBF_STATUS   status;
      while( area != NULL && area->number <= after )
         area = area->next;
      if( area == NULL )
         break;
      number = area->number;
      status = dbfAreaClose( area );
      if( status != DBF_OK )
      {
         if( !continueAfterError )
            return status;
         if( first == DBF_OK )
            first = status;
         after = number;
      }
   }
   return first;
}

static FUNC( statics )
{
   dbfRuntimeSession();
}

static FUNC( init )
{
}

static FUNC( sessionExit )
{
   dbfRaise( ctx, dbfCloseAreas( 1 ), "DBCLOSEALL" );
}

static FUNC( clear )
{
   dbfSessionDiscard( currentSession );
   currentSession = NULL;
   lastNetError = 0;
   strcpy( defaultDriver, "DBFNTX" );
}

static void sessionRegister( void ) __attribute__( ( constructor ) );

static void sessionRegister( void )
{
   moduleRegister( statics, init, sessionExit, clear );
}

void dbfDeleted( CALL_CTX *ctx, int deleted, const char *operation )
{
   DBF area = dbfRequireArea( ctx, operation );

   if( area == NULL )
      return;
   {
      DBF_STATUS status = dbfAreaPrepare( area );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return;
      }
   }
   if( !area->state.eof )
      dbfRaise( ctx, dbfAreaDelete( area, deleted ), operation );
   ret( ctx );
}

void dbfRecordCount( CALL_CTX *ctx, const char *operation )
{
   DBF      area = dbfCurrent();
   uint64_t count = 0;

   if( area != NULL )
      dbfRaise( ctx, dbfAreaRecordCount( area, &count ), operation );
   retnint( ctx, ( int64_t )count );
}

void dbfPutFieldValue( CALL_CTX *ctx, DBF area, size_t ordinal, const ITEM *value, const char *operation )
{
   ITEM         assigned __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status;

   ItemCopy( &assigned, value );
   status = IIF( area->state.eof, DBF_OK, dbfFieldPutValue( area, ordinal, &assigned ) );
   if( status == DBF_INVALID_FIELD_VALUE || status == DBF_FIELD_OVERFLOW )
   {
      const DBF_FIELD *field = dbfSchemaField( area->schema, ordinal );
      ERROR_DEF          error = { 2,
                                   IIF( status == DBF_FIELD_OVERFLOW, 34, 33 ),
                                   IIF( status == DBF_FIELD_OVERFLOW, 1021, 1020 ),
                                   0,
                                   area->driver->name,
                                   dbfStatusName( status ),
                                   field->name };
      errorRaiseDefaultDefinition( ctx->result, &error, &assigned, NULL );
   }
   else if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   ItemReturn( ctx, &assigned );
}

static void boxDrop( BOX **box )
{
   if( *box != NULL )
      boxRelease( *box );
}

static void selectionRestore( uint32_t *number )
{
   if( currentSession != NULL )
      currentSession->current = *number;
}

static DBF syntaxArea( CALL_CTX *ctx, const ITEM *selector )
{
   DBF_SESSION *session = dbfRuntimeSession();
   DBF            area;
   int64_t        number;

   if( selector == NULL || selector->type == IT_NIL )
      return dbfRequireArea( ctx, "FIELD" );
   if( dbfString( selector ) )
   {
      area = dbfSessionAlias( session, selector->u.string.data );
      if( area == NULL )
      {
         ERROR_DEF error = { 2, 15, 1002, 0, "BASE", "Alias does not exist", selector->u.string.data };
         errorRaiseDefinition( ctx->result, &error, selector, NULL );
      }
      return area;
   }
   if( !dbfInteger( selector, &number ) || number <= 0 || number > DBF_MAX_AREA )
   {
      dbfRaise( ctx, DBF_INVALID_ARGUMENT, "ALIAS" );
      return NULL;
   }
   area = dbfSessionArea( session, ( uint32_t )number );
   if( area == NULL )
      dbfRaise( ctx, DBF_AREA_NOT_FOUND, "ALIAS" );
   return area;
}

static size_t syntaxField( CALL_CTX *ctx, DBF area, const char *name )
{
   size_t       ordinal;
   DBF_STATUS   status = dbfAreaPrepare( area );

   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, name );
      return 0;
   }
   ordinal = dbfSchemaFindField( area->schema, name );
   if( ordinal == 0 )
   {
      ERROR_DEF error = { 2, 14, 1003, 0, "BASE", "Field does not exist", name };
      errorRaiseDefinition( ctx->result, &error, NULL, NULL );
   }
   return ordinal;
}

uint32_t dbfAliasEnter( CALL_CTX *ctx, const ITEM *selector )
{
   uint32_t previous = dbfSessionSelected( dbfRuntimeSession() );
   DBF      area = syntaxArea( ctx, selector );

   if( area != NULL )
      area->session->current = area->number;
   return previous;
}

void dbfAliasLeave( uint32_t previous )
{
   selectionRestore( &previous );
}

void dbfFieldRead( CALL_CTX *ctx, ITEM *result, const ITEM *selector, const char *name )
{
   CALL_CTX   call = *ctx;
   DBF        area;
   size_t     ordinal;

   call.result = result;
   area = syntaxArea( &call, selector );
   if( area == NULL )
      return;
   ordinal = syntaxField( &call, area, name );
   if( ordinal != 0 )
      dbfRaise( &call, dbfFieldGetValue( area, ordinal, result ), name );
}

static void fieldReference( CALL_CTX *ctx, ITEM *const *env )
{
   const ITEM *name = boxItem( ( BOX * )env[0] );
   uint32_t      number = ( uint32_t )boxItem( ( BOX * )env[1] )->u.integer;
   uint64_t      identity = ( uint64_t )boxItem( ( BOX * )env[2] )->u.integer;
   uint32_t      previous __attribute__( ( cleanup( selectionRestore ) ) ) = currentSession->current;
   DBF           area = dbfSessionArea( currentSession, number );
   size_t        ordinal;

   if( area == NULL || area->identity != identity )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, name->u.string.data );
      return;
   }
   currentSession->current = number;
   ordinal = syntaxField( ctx, area, name->u.string.data );
   if( ordinal == 0 )
      return;
   if( pcount( ctx ) == 0 )
      dbfRaise( ctx, dbfFieldGetValue( area, ordinal, ctx->result ), name->u.string.data );
   else
      dbfPutFieldValue( ctx, area, ordinal, paritem( ctx, 1 ), name->u.string.data );
}

void dbfFieldReference( CALL_CTX *ctx, ITEM *result, const ITEM *selector, const char *name )
{
   CALL_CTX call = *ctx;
   BOX       *field __attribute__( ( cleanup( boxDrop ) ) ) = NULL;
   BOX       *number __attribute__( ( cleanup( boxDrop ) ) ) = NULL;
   BOX       *identity __attribute__( ( cleanup( boxDrop ) ) ) = NULL;
   DBF        area;
   size_t     ordinal;

   call.result = result;
   area = syntaxArea( &call, selector );
   if( area == NULL )
      return;
   ordinal = syntaxField( &call, area, name );
   if( ordinal == 0 )
      return;
   field = boxNew();
   number = boxNew();
   identity = boxNew();
   name = area->schema->fields[ordinal - 1].name;
   ItemPutStringBuffer( &field->item, xstrdup( name ), strlen( name ) );
   number->item = ( ITEM ){ IT_INTEGER, { .integer = area->number } };
   identity->item = ( ITEM ){ IT_INTEGER, { .integer = ( int64_t )area->identity } };
   {
      ITEM *env[] = { ( ITEM * )field, ( ITEM * )number, ( ITEM * )identity };
      ItemBlockInto( &call, result, fieldReference, env, 3 );
   }
}

static void fieldBlock( CALL_CTX *ctx, ITEM *const *env )
{
   DBF_SESSION   *session = dbfRuntimeSession();
   const ITEM    *name = boxItem( ( BOX * )env[0] );
   uint32_t       number = ( uint32_t )boxItem( ( BOX * )env[1] )->u.integer;
   uint32_t       previous __attribute__( ( cleanup( selectionRestore ) ) ) = session->current;
   DBF            area;
   size_t         ordinal;
   DBF_STATUS     status;

   if( number != 0 )
      session->current = number;
   area = dbfRequireArea( ctx, IIF( number != 0, "FIELDWBLOCK", "FIELDBLOCK" ) );
   if( area == NULL )
      return;
   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, IIF( number != 0, "FIELDWBLOCK", "FIELDBLOCK" ) );
      return;
   }
   ordinal = dbfSchemaFindField( area->schema, name->u.string.data );
   if( ordinal == 0 )
   {
      ERROR_DEF error = {
         2, 14, 6000 + DBF_INVALID_ARGUMENT, 0, "XDEVDBF", "Field not found", name->u.string.data
      };
      errorRaiseDefinition( ctx->result, &error, name, NULL );
      return;
   }
   if( dbfOptional( ctx, 1 ) )
      status = dbfFieldGetValue( area, ordinal, ctx->result );
   else
   {
      dbfPutFieldValue( ctx, area, ordinal, paritem( ctx, 1 ), IIF( number != 0, "FIELDWBLOCK", "FIELDBLOCK" ) );
      return;
   }
   dbfRaise( ctx, status, IIF( number != 0, "FIELDWBLOCK", "FIELDBLOCK" ) );
}

void dbfMakeFieldBlock( CALL_CTX *ctx, int fixedArea )
{
   DBF_SESSION   *session = dbfRuntimeSession();
   BOX           *field __attribute__( ( cleanup( boxDrop ) ) ) = NULL;
   BOX           *workArea __attribute__( ( cleanup( boxDrop ) ) ) = NULL;
   int64_t        number = 0;
   const char    *text;
   size_t         length;
   char           name[DBF_MAX_FIELD_NAME + 1];
   DBF            area;

   ret( ctx );
   if( !dbfString( paritem( ctx, 1 ) ) ||
       ( fixedArea && ( !dbfInteger( paritem( ctx, 2 ), &number ) || number <= 0 || number > DBF_MAX_AREA ) ) )
      return;
   text = parc( ctx, 1 );
   length = parclen( ctx, 1 );
   while( length != 0 && strchr( " \t\r\n\f\v", *text ) != NULL )
   {
      ++text;
      --length;
   }
   while( length != 0 && strchr( " \t\r\n\f\v", text[length - 1] ) != NULL )
      --length;
   if( length == 0 || length > DBF_MAX_FIELD_NAME )
      return;
   memcpy( name, text, length );
   name[length] = '\0';
   for( area = session->areas; area != NULL; area = area->next )
   {
      size_t ordinal = dbfSchemaFindField( area->schema, name );
      if( ordinal != 0 )
      {
         strcpy( name, area->schema->fields[ordinal - 1].name );
         break;
      }
   }
   if( area == NULL )
      return;
   field = boxNew();
   workArea = boxNew();
   ItemPutStringBuffer( &field->item, xstrdup( name ), strlen( name ) );
   workArea->item = ( ITEM ){ IT_INTEGER, { .integer = number } };
   {
      ITEM *env[] = { ( ITEM * )field, ( ITEM * )workArea };
      ItemBlockInto( ctx, ctx->result, fieldBlock, env, 2 );
   }
}

DBF dbfEvalAreaBlock( CALL_CTX *ctx, uint32_t number, uint64_t identity, const ITEM *block, ITEM *result )
{
   DBF_SESSION *session = dbfRuntimeSession();
   DBF            area = dbfSessionArea( session, number );
   DBF_STATUS     status;

   if( area == NULL || area->identity != identity )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, "DBEVAL" );
      return NULL;
   }
   status = dbfAreaEvalBlock( ctx, area, block, result );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBEVAL" );
      return NULL;
   }
   return dbfSessionArea( session, number );
}

DBF dbfNamedArea( CALL_CTX *ctx, int argument, int defaultCurrent )
{
   DBF_SESSION *session = dbfRuntimeSession();
   int64_t        number;

   if( dbfOptional( ctx, argument ) )
      return IIF( defaultCurrent, dbfSessionCurrent( session ), NULL );
   if( dbfString( paritem( ctx, argument ) ) )
      return dbfSessionAlias( session, parc( ctx, argument ) );
   if( dbfInteger( paritem( ctx, argument ), &number ) && number >= 0 && number <= DBF_MAX_AREA )
      return IIF( number == 0, dbfSessionCurrent( session ), dbfSessionArea( session, ( uint32_t )number ) );
   return NULL;
}

void dbfDefault( CALL_CTX *ctx, const char *operation )
{
   DBF_DRIVER_ENTRY *driver;

   if( parclen( ctx, 1 ) != 0 )
   {
      driver = dbfDriverFind( dbfRuntimeSession(), parc( ctx, 1 ) );
      if( driver == NULL )
      {
         dbfRaise( ctx, DBF_DRIVER_NOT_FOUND, operation );
         return;
      }
      retc( ctx, defaultDriver );
      strcpy( defaultDriver, driver->name );
   }
   else
      retc( ctx, defaultDriver );
}

void dbfLock( CALL_CTX *ctx, const char *operation, int fileLock, int release )
{
   int64_t      record = 0;
   DBF          area;
   DBF_STATUS   status;

   if( !fileLock && !dbfOptional( ctx, 1 ) )
      dbfInteger( paritem( ctx, 1 ), &record );
   area = dbfRequireArea( ctx, operation );
   if( area == NULL )
      return;
   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   if( !fileLock && record == 0 )
   {
      if( area->state.eof )
      {
         retl( ctx, 1 );
         return;
      }
      record = ( int64_t )area->state.record;
   }
   status = IIF( release, dbfAreaUnlock( area, 0 ), DBF_OK );
   if( status == DBF_OK )
      status = dbfAreaLock( area, ( uint64_t )record );
   if( status != DBF_OK && status != DBF_LOCK_FAILED )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   retl( ctx, status == DBF_OK );
}

void dbfFieldFile( CALL_CTX *ctx, int import, int64_t ordinal, int64_t mode, const char *operation )
{
   DBF          area;
   DBF_STATUS   status;

   area = dbfRequireArea( ctx, operation );
   if( area == NULL )
      return;
   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   if( ( size_t )ordinal > area->schema->count || ( import && area->state.eof ) )
   {
      retl( ctx, 0 );
      return;
   }
   status = import ? dbfFieldFilePut( area, ( size_t )ordinal, parc( ctx, 2 ) )
                   : dbfFieldFileGet( area, ( size_t )ordinal, parc( ctx, 2 ), mode != 0 );
   if( status != DBF_OK && status != DBF_NO_RECORD )
      dbfRaise( ctx, status, operation );
   retl( ctx, status == DBF_OK );
}

void dbfReorganize( CALL_CTX *ctx, int pack, const char *operation )
{
   DBF area = dbfRequireArea( ctx, operation );

   if( area == NULL )
      return;
   if( !dbfOptional( ctx, 1 ) )
   {
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, operation );
      return;
   }
   dbfRaise( ctx, IIF( pack, dbfAreaPack( area ), dbfAreaZap( area ) ), operation );
   ret( ctx );
}

void dbfOrderInfoApi( CALL_CTX *ctx, int info, const ITEM *value, const char *operation )
{
   DBF          area = dbfRequireArea( ctx, operation );
   DBF_STATUS   status;

   if( area == NULL )
      return;
   status = dbfAreaPrepare( area );
   if( status == DBF_OK )
      status = dbfOrderInfo( area, paritem( ctx, 1 ), paritem( ctx, 2 ), info, value, ctx->result );
   dbfRaise( ctx, status, operation );
}

void dbfOrderExtension( CALL_CTX *ctx, const char *operation )
{
   DBF                       area = dbfCurrent();
   const DBF_DRIVER_ENTRY *driver =
      IIF( area != NULL, area->driver, dbfDriverFind( dbfRuntimeSession(), defaultDriver ) );
   dbfRaise( ctx, dbfDriverInfo( driver, RDDI_ORDBAGEXT, ctx->result ), operation );
}

void dbfBuildDrop( DBF_INDEX_BUILD *build )
{
   ItemClear( &build->whileBlock );
   ItemClear( &build->evalBlock );
   memset( build, 0, sizeof( *build ) );
}

void dbfCreateIndex( CALL_CTX *ctx, int order, const char *operation )
{
   DBF                 area = dbfRequireArea( ctx, operation );
   DBF_INDEX_OPTIONS   options;
   DBF_INDEX_BUILD     build __attribute__( ( cleanup( dbfBuildDrop ) ) ) = { 0 };
   ITEM                condition __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM                text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int                 expression = IIF( order, 3, 2 );

   if( area == NULL )
      return;
   if( area->indexBusy )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, operation );
      return;
   }
   memset( &options, 0, sizeof( options ) );
   options.path = parc( ctx, 1 );
   options.name = IIF( order && !dbfOptional( ctx, 2 ), parc( ctx, 2 ), NULL );
   options.expression = parc( ctx, expression );
   options.block = paritem( ctx, expression + 1 );
   options.unique = IIF( dbfOptional( ctx, expression + 2 ), setUnique, parl( ctx, expression + 2 ) );
   options.descending = area->indexDescending;
   options.additive = area->indexAdditive;
   build = area->indexBuild;
   memset( &area->indexBuild, 0, sizeof( area->indexBuild ) );
   options.build = &build;
   ItemCopy( &condition, &area->indexCondition );
   ItemCopy( &text, &area->indexConditionText );
   ItemClear( &area->indexCondition );
   ItemClear( &area->indexConditionText );
   area->indexDescending = 0;
   area->indexAdditive = 0;
   options.forBlock = &condition;
   options.condition = IIF( text.type == IT_STRING, text.u.string.data, NULL );
   {
      DBF_STATUS status = dbfOrderCreate( area, &options );
      dbfRaise( ctx, status, operation );
   }
   ret( ctx );
}

void dbfClearIndexes( CALL_CTX *ctx, const char *operation )
{
   DBF area = dbfRequireArea( ctx, operation );
   if( area != NULL )
      dbfRaise( ctx, dbfOrderClear( area ), operation );
   ret( ctx );
}

void dbfRebuildIndexes( CALL_CTX *ctx, const char *operation )
{
   DBF area = dbfRequireArea( ctx, operation );
   if( area != NULL )
      dbfRaise( ctx, dbfOrderRebuild( area ), operation );
   ret( ctx );
}

void dbfExistingIndex( CALL_CTX *ctx, int argument, const char *operation )
{
   DBF          area = dbfRequireArea( ctx, operation );
   ITEM         previous __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status;

   if( area == NULL )
      return;
   status =
      dbfOrderOpen( area, parc( ctx, 1 ), IIF( dbfOptional( ctx, argument ), NULL, paritem( ctx, argument ) ) );
   if( status == DBF_OK && argument == 3 && !dbfOptional( ctx, 2 ) )
      status = dbfOrderFocus( area, paritem( ctx, 2 ), NULL, &previous );
   dbfRaise( ctx, status, operation );
   ret( ctx );
}

void dbfLocate( CALL_CTX *ctx, int continuing )
{
   const char  *operation = IIF( continuing, "DBCONTINUE", "DBLOCATE" );
   DBF          area = dbfRequireArea( ctx, operation );
   ITEM         condition __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM         whileCondition __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status = DBF_OK;
   uint32_t     number;
   uint64_t     identity;
   int64_t      remaining = 0, record = 0;
   int          hasNext = 0, hasRecord = 0;
   if( area == NULL )
      return;
   number = area->number;
   identity = area->identity;
   if( continuing )
   {
      if( area->locateFor.type != IT_BLOCK )
      {
         ret( ctx );
         return;
      }
      ItemCopy( &condition, &area->locateFor );
      status = dbfAreaSkip( area, 1, setDeleted );
   }
   else
   {
      hasNext = !dbfOptional( ctx, 3 );
      hasRecord = !dbfOptional( ctx, 4 );
      if( hasNext )
         dbfInteger( paritem( ctx, 3 ), &remaining );
      if( hasRecord )
         dbfInteger( paritem( ctx, 4 ), &record );
      ItemClear( &area->locateFor );
      if( ARG_ISBLOCK( ctx, 1 ) )
         ItemCopy( &area->locateFor, paritem( ctx, 1 ) );
      ItemCopy( &condition, &area->locateFor );
      if( ARG_ISBLOCK( ctx, 2 ) )
         ItemCopy( &whileCondition, paritem( ctx, 2 ) );
      if( hasRecord )
         status = dbfAreaGoTo( area, IIF( record > 0, ( uint64_t )record, 0 ) );
      else if( hasNext && remaining <= 0 )
      {
         ret( ctx );
         return;
      }
      else if( !hasNext && whileCondition.type == IT_NIL && !parl( ctx, 5 ) )
         status = dbfAreaGoTop( area, setDeleted );
      else
         status = dbfAreaPrepare( area );
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   area->state.found = 0;
   while( !area->state.eof )
   {
      if( whileCondition.type == IT_BLOCK )
      {
         area = dbfEvalAreaBlock( ctx, number, identity, &whileCondition, &value );
         if( area == NULL )
            return;
         if( value.type != IT_LOGICAL || !value.u.logical )
            break;
      }
      if( condition.type == IT_BLOCK )
      {
         area = dbfEvalAreaBlock( ctx, number, identity, &condition, &value );
         if( area == NULL )
            return;
      }
      if( condition.type == IT_NIL || ( value.type == IT_LOGICAL && value.u.logical ) )
      {
         area->state.found = 1;
         break;
      }
      if( hasRecord || ( hasNext && --remaining == 0 ) )
         break;
      status = dbfAreaSkip( area, 1, setDeleted );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return;
      }
   }
   ret( ctx );
}

int dbfDecimalText( const char *text, size_t length, unsigned int decimals )
{
   /* Stored text that already has exactly the field decimals is used as is, without rounding */
   const char *dot = ( const char * )memchr( text, '.', length );
   size_t      i;
   for( i = 0; i < length; ++i )
      if( !( ( text[i] >= '0' && text[i] <= '9' ) || text[i] == '.' || ( i == 0 && text[i] == '-' ) ) )
         return 0;
   if( decimals == 0 )
      return length != 0 && dot == NULL;
   return dot != NULL && ( size_t )( text + length - dot - 1 ) == decimals;
}

// FOR, WHILE, NEXT, RECORD and REST arguments of a scope starting at first
int dbfScopeArgs( CALL_CTX *ctx, int first )
{
   int64_t number;

   return ( dbfOptional( ctx, first ) || ARG_ISBLOCK( ctx, first ) ) &&
          ( dbfOptional( ctx, first + 1 ) || ARG_ISBLOCK( ctx, first + 1 ) ) &&
          ( dbfOptional( ctx, first + 2 ) || dbfInteger( paritem( ctx, first + 2 ), &number ) ) &&
          ( dbfOptional( ctx, first + 3 ) || dbfInteger( paritem( ctx, first + 3 ), &number ) ) &&
          ( dbfOptional( ctx, first + 4 ) || ARG_ISLOG( ctx, first + 4 ) );
}

// An optional list of field names: NIL or an array
int dbfNameList( CALL_CTX *ctx, int argument )
{
   return dbfOptional( ctx, argument ) || ARG_ISARRAY( ctx, argument );
}

/* DbCreate() and DbCreateFrom(): creates the table; open -1 leaves it closed, 0 opens it in the
   current work area and 1 in a new one */
void dbfCreateTable( CALL_CTX *ctx, const char *name, const ITEM *structure, const char *driver, int open,
                     const char *alias, const char *operation )
{
   DBF_SCHEMA          *schema __attribute__( ( cleanup( dbfSchemaDrop ) ) ) = NULL;
   DBF_TEXT             path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_TEXT             resolved __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_SESSION         *session = dbfRuntimeSession();
   DBF_CREATE_OPTIONS   options;
   DBF_STATUS           status = dbfTextValidateUTF8( name, strlen( name ) );

   if( status == DBF_OK )
      status = dbfSchema( structure, &schema );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   options.driver = IIF( driver != NULL && driver[0] != '\0', driver, dbfDefaultDriver() );
   if( dbfDriverFind( session, options.driver ) == NULL )
   {
      dbfRaise( ctx, DBF_DRIVER_NOT_FOUND, operation );
      return;
   }
   path.data = dbfTableName( name );
   options.path = path.data;
   if( open >= 0 )
      resolved.data = IIF( alias != NULL && alias[0] != '\0', xstrdup( alias ), dbfAliasName( path.data ) );
   dbfNetErrorSet( 0 );
   if( open == 0 && dbfCurrent() != NULL )
   {
      status = dbfAreaClose( dbfCurrent() );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return;
      }
   }
   status = dbfTableCreate( session, &options, schema );
   if( status == DBF_OK && open >= 0 )
   {
      DBF_OPEN_OPTIONS openOptions = {
         path.data, resolved.data, options.driver, IIF( open, 0, dbfSessionSelected( session ) ), 0, 0, NULL
      };
      DBF opened;
      status = dbfAreaOpen( session, &openOptions, &opened );
   }
   if( dbfContention( status ) )
      dbfNetErrorSet( 1 );
   else if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return;
   }
   retl( ctx, status == DBF_OK );
}
