/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-bulk.c
 *
 */

/*
 * Bulk operations: DbEval(), COUNT, SUM, AVERAGE, COPY, APPEND FROM, SORT, JOIN, TOTAL, UPDATE,
 * SDF, DELIMITED and CSV. Records are read and written directly, without temporary files,
 * except the staging table of a text import.
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <xdev/dbstruct.ch>
#include <xdev/fileio.ch>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Records chosen by FOR, WHILE, NEXT, RECORD and REST, as in DbEval(); the blocks are held copies */
typedef struct
{
   ITEM          forItem;
   ITEM          whileItem;
   const ITEM *forBlock;
   const ITEM *whileBlock;
   int64_t       next;
   int64_t       record;
   int           hasNext;
   int           hasRecord;
   int           rest;
} DBF_SCOPE;

/* A field of a bulk operation: its work area and its definition */
typedef struct
{
   uint32_t         number;
   uint64_t         identity;
   size_t           ordinal;
   DBF_FIELD_SPEC   spec;
} DBF_COLUMN;

typedef struct
{
   DBF_COLUMN *items;
   size_t        count;
} DBF_COLUMNS;

typedef struct
{
   uint64_t *items;
   size_t    count;
   size_t    capacity;
} DBF_RECORDS;

/* Key values of records for SORT and UPDATE: width keys for every record */
typedef struct
{
   ITEM     *keys;
   uint64_t *records;
   size_t    width;
   size_t    count;
   size_t    capacity;
} DBF_ENTRIES;

typedef struct
{
   size_t ordinal;
   int    descending;
   int    caseless;
} DBF_SORT_KEY;

typedef struct
{
   const DBF_ENTRIES    *entries;
   const DBF_SORT_KEY   *keys;
   size_t                count;
} DBF_SORT;

/* Cargo of keysVisit(): the key block of UPDATE or the sort keys of SORT */
typedef struct
{
   DBF_ENTRIES          *entries;
   const ITEM           *block;
   const DBF_SORT_KEY   *keys;
   size_t                keyCount;
   const char           *operation;
} DBF_KEYS;

/* A table opened by a bulk operation: it is closed and the selection is restored on every exit */
typedef struct
{
   DBF_SESSION *session;
   uint32_t       selected;
   uint32_t       number;
   uint64_t       identity;
} DBF_OPENED;

typedef struct
{
   char *path;
} DBF_TEMPORARY;

typedef struct
{
   char  *data;
   size_t length;
   size_t capacity;
} DBF_BUFFER;

typedef struct
{
   ITEM         file;
   DBF_BUFFER   buffer;
   int64_t      offset;
} DBF_WRITER;

typedef struct
{
   ITEM          file;
   unsigned char data[32768];
   size_t        position;
   size_t        length;
   int64_t       offset;
   int           ended;
} DBF_READER;

typedef struct
{
   const ITEM *block;
   ITEM          sum;
   uint64_t      count;
   const char   *operation;
} DBF_TALLY;

/* State of DbTotal(): the open group and the key of the previous record */
typedef struct
{
   DBF_SESSION         *session;
   const DBF_COLUMNS   *columns;
   const DBF_OPENED    *output;
   const ITEM          *key;
   const ITEM          *forBlock;
   size_t              *sums;
   size_t               sumCount;
   ITEM                 previous;
   ITEM                *group;
   size_t               groupCount;
   int                  hasPrevious;
   int                  hasGroup;
   int                  deleted;
} DBF_TOTAL;

typedef void ( *DBF_VISIT )( CALL_CTX *ctx, DBF area, void *cargo );

static const char *const tallyNames[] = { "DBCOUNT", "DBSUM", "DBAVERAGE" };

/* Structure of the table made by DbCopyXStruct() and read by DbCreateFrom() */
static const DBF_FIELD_SPEC extended[] = { { "FIELD_NAME", DBF_CHARACTER, 32, 0 },
                                               { "FIELD_TYPE", DBF_CHARACTER, 1, 0 },
                                               { "FIELD_LEN", DBF_NUMERIC, 3, 0 },
                                               { "FIELD_DEC", DBF_NUMERIC, 3, 0 } };

/* ---------------------------------------------------------------------------------------------
   Helpers
   --------------------------------------------------------------------------------------------- */

static void fail( CALL_CTX *ctx, const char *description, const char *operation )
{
   ERROR_DEF error = { 2, 13, 6100, 0, "XDEVDBF", description, operation };
   errorRaiseDefinition( ctx->result, &error, NULL, NULL );
}

static DBF findArea( const DBF_SESSION *session, uint32_t number, uint64_t identity )
{
   DBF area = dbfSessionArea( session, number );
   return IIF( area != NULL && area->identity == identity, area, NULL );
}

static int goTo( CALL_CTX *ctx, const DBF_SESSION *session, uint32_t number, uint64_t identity, uint64_t record,
                 const char *operation )
{
   DBF          area = findArea( session, number, identity );
   DBF_STATUS   status = IIF( area == NULL, DBF_INVALID_STATE, dbfAreaGoTo( area, record ) );

   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

static const char *driverArg( CALL_CTX *ctx, int argument )
{
   return IIF( parclen( ctx, argument ) != 0, parc( ctx, argument ), dbfDefaultDriver() );
}

static int upperByte( int character )
{
   return IIF( character >= 'a' && character <= 'z', character - 'a' + 'A', character );
}

/* Upper-case copy of a name without the surrounding spaces */
static char *copyName( const char *text, size_t length )
{
   char  *name;
   size_t i;

   while( length != 0 && *text == ' ' )
   {
      ++text;
      --length;
   }
   while( length != 0 && text[length - 1] == ' ' )
      --length;
   name = ( char * )xgrab( length + 1 );
   for( i = 0; i < length; ++i )
      name[i] = ( char )upperByte( ( unsigned char )text[i] );
   name[length] = '\0';
   return name;
}

static void trim( const char **text, size_t *length )
{
   while( *length != 0 && **text == ' ' )
   {
      ++*text;
      --*length;
   }
   while( *length != 0 && ( *text )[*length - 1] == ' ' )
      --*length;
}

/* The name with the extension added when its last part has no dot */
static char *fileName( const char *name, const char *extension )
{
   const char *base = name, *position;
   size_t      length = strlen( name );
   char       *result = ( char * )xgrab( length + strlen( extension ) + 1 );

   for( position = name; *position != '\0'; ++position )
   {
      if( *position == '/' || *position == '\\' || *position == ':' )
         base = position + 1;
   }
   memcpy( result, name, length + 1 );
   if( strchr( base, '.' ) == NULL )
      strcat( result, extension );
   return result;
}

static void bufferDrop( DBF_BUFFER *buffer )
{
   if( buffer->data != NULL )
      xfree( buffer->data );
}

/* Appends bytes; the buffer always holds a terminating zero */
static void bufferPut( DBF_BUFFER *buffer, const char *data, size_t length )
{
   if( buffer->length + length + 1 > buffer->capacity )
   {
      size_t capacity = IIF( buffer->capacity == 0, 256, buffer->capacity );
      while( capacity < buffer->length + length + 1 )
         capacity *= 2;
      buffer->data = ( char * )xrealloc( buffer->data, capacity );
      buffer->capacity = capacity;
   }
   if( length != 0 )
      memcpy( buffer->data + buffer->length, data, length );
   buffer->length += length;
   buffer->data[buffer->length] = '\0';
}

static void bufferClear( DBF_BUFFER *buffer )
{
   buffer->length = 0;
   bufferPut( buffer, "", 0 );
}

static void recordsDrop( DBF_RECORDS *records )
{
   if( records->items != NULL )
      xfree( records->items );
}

static void recordsAdd( DBF_RECORDS *records, uint64_t record )
{
   if( records->count == records->capacity )
   {
      records->capacity = IIF( records->capacity == 0, 256, records->capacity * 2 );
      records->items = ( uint64_t * )xrealloc( records->items, records->capacity * sizeof( *records->items ) );
   }
   records->items[records->count++] = record;
}

static int recordOrder( const void *left, const void *right )
{
   uint64_t a = *( const uint64_t * )left, b = *( const uint64_t * )right;
   return ( a > b ) - ( a < b );
}

static void entriesDrop( DBF_ENTRIES *entries )
{
   size_t i;

   for( i = 0; i < entries->count * entries->width; ++i )
      ItemClear( &entries->keys[i] );
   if( entries->keys != NULL )
      xfree( entries->keys );
   if( entries->records != NULL )
      xfree( entries->records );
}

/* Adds a record and returns its width key slots, set to NIL */
static ITEM *entriesAdd( DBF_ENTRIES *entries, uint64_t record )
{
   if( entries->count == entries->capacity )
   {
      size_t capacity = IIF( entries->capacity == 0, 256, entries->capacity * 2 );
      entries->keys = ( ITEM * )xrealloc( entries->keys, capacity * entries->width * sizeof( ITEM ) );
      entries->records = ( uint64_t * )xrealloc( entries->records, capacity * sizeof( uint64_t ) );
      memset( entries->keys + entries->capacity * entries->width, 0,
              ( capacity - entries->capacity ) * entries->width * sizeof( ITEM ) );
      entries->capacity = capacity;
   }
   entries->records[entries->count] = record;
   return &entries->keys[entries->count++ * entries->width];
}

/* Kind of a key value: 1 text, 2 number, 3 date, 4 logical, 5 NIL, 0 any other */
static int keyKind( const ITEM *item )
{
   if( item->type == IT_STRING )
      return 1;
   if( IS_NUMERIC( item ) )
      return 2;
   if( item->type == IT_DATE )
      return 3;
   if( item->type == IT_LOGICAL )
      return 4;
   return IIF( item->type == IT_NIL, 5, 0 );
}

/* Order of two values of the same kind: text by the collation of the indexes, numbers, dates,
   .F. before .T., NIL equal. Returns 0 when the values cannot be compared */
static int compare( const ITEM *left, const ITEM *right, int *order )
{
   int kind = keyKind( left );

   *order = 0;
   if( kind == 0 || kind != keyKind( right ) )
      return 0;
   switch( kind )
   {
      case 1:
         *order = dbfTextCompare( left->u.string.data, left->u.string.len, right->u.string.data, right->u.string.len );
         break;
      case 2:
         if( left->type == IT_INTEGER && right->type == IT_INTEGER )
            *order = ( left->u.integer > right->u.integer ) - ( left->u.integer < right->u.integer );
         else
         {
            double a = ItemGetND( left ), b = ItemGetND( right );
            *order = ( a > b ) - ( a < b );
         }
         break;
      case 3: *order = ( left->u.integer > right->u.integer ) - ( left->u.integer < right->u.integer ); break;
      case 4: *order = ( left->u.logical != 0 ) - ( right->u.logical != 0 ); break;
   }
   return 1;
}

static int compareKeys( CALL_CTX *ctx, const ITEM *left, const ITEM *right, int *order, const char *operation )
{
   if( !compare( left, right, order ) )
   {
      dbfRaise( ctx, DBF_INVALID_FIELD_VALUE, operation );
      return 0;
   }
   return 1;
}

/* Adds a number to a sum: integers while they fit, otherwise a double */
static int add( ITEM *sum, const ITEM *value )
{
   int64_t result;

   if( !IS_NUMERIC( sum ) || !IS_NUMERIC( value ) )
      return 0;
   if( sum->type == IT_INTEGER && value->type == IT_INTEGER &&
       !__builtin_add_overflow( sum->u.integer, value->u.integer, &result ) )
      sum->u.integer = result;
   else
      ItemPutND( sum, ItemGetND( sum ) + ItemGetND( value ) );
   return 1;
}

/* Upper case of the ASCII letters of a text value */
static void upper( ITEM *item )
{
   size_t length = item->u.string.len, i;
   char  *text = ( char * )xgrab( length + 1 );

   for( i = 0; i < length; ++i )
      text[i] = ( char )upperByte( ( unsigned char )item->u.string.data[i] );
   text[length] = '\0';
   ItemClear( item );
   ItemPutStringBuffer( item, text, length );
}

/* ---------------------------------------------------------------------------------------------
   Scope
   --------------------------------------------------------------------------------------------- */

static void scopeDrop( DBF_SCOPE *scope )
{
   ItemClear( &scope->forItem );
   ItemClear( &scope->whileItem );
}

/* A copy of a block argument, so a block that changes the argument cannot free it */
static const ITEM *hold( CALL_CTX *ctx, int argument, ITEM *held )
{
   if( !ARG_ISBLOCK( ctx, argument ) )
      return NULL;
   ItemCopy( held, paritem( ctx, argument ) );
   return held;
}

/* FOR, WHILE, NEXT, RECORD and REST from five arguments starting at first */
static void scopeRead( CALL_CTX *ctx, int first, DBF_SCOPE *scope )
{
   scopeDrop( scope );
   memset( scope, 0, sizeof( *scope ) );
   scope->forBlock = hold( ctx, first, &scope->forItem );
   scope->whileBlock = hold( ctx, first + 1, &scope->whileItem );
   scope->hasNext = !dbfOptional( ctx, first + 2 );
   scope->hasRecord = !dbfOptional( ctx, first + 3 );
   if( scope->hasNext )
      dbfInteger( paritem( ctx, first + 2 ), &scope->next );
   if( scope->hasRecord )
      dbfInteger( paritem( ctx, first + 3 ), &scope->record );
   scope->rest = parl( ctx, first + 4 );
}

/* Visits the records of the scope like DbEval(); the area is looked up again after every block,
   because a block may close it. Returns 1 when the area is still open */
static int scan( CALL_CTX *ctx, DBF area, const DBF_SCOPE *scope, DBF_VISIT visit, void *cargo,
                 const char *operation )
{
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const DBF_SESSION *session = area->session;
   uint32_t             number = area->number;
   uint64_t             identity = area->identity;
   int64_t              remaining = scope->next;
   DBF_STATUS           status;

   if( scope->hasRecord )
      status = dbfAreaGoTo( area, IIF( scope->record > 0, ( uint64_t )scope->record, 0 ) );
   else if( scope->hasNext && remaining <= 0 )
      return 1;
   else if( !scope->hasNext && scope->whileBlock == NULL && !scope->rest )
      status = dbfAreaGoTop( area, setDeleted );
   else
      status = dbfAreaPrepare( area );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   while( !area->state.eof )
   {
      if( scope->whileBlock != NULL )
      {
         area = dbfEvalAreaBlock( ctx, number, identity, scope->whileBlock, &value );
         if( area == NULL )
            return 0;
         if( value.type != IT_LOGICAL || !value.u.logical )
            break;
      }
      if( scope->forBlock != NULL )
      {
         area = dbfEvalAreaBlock( ctx, number, identity, scope->forBlock, &value );
         if( area == NULL )
            return 0;
      }
      if( scope->forBlock == NULL || ( value.type == IT_LOGICAL && value.u.logical ) )
      {
         visit( ctx, area, cargo );
         area = findArea( session, number, identity );
         if( area == NULL )
         {
            dbfRaise( ctx, DBF_INVALID_STATE, operation );
            return 0;
         }
      }
      if( scope->hasRecord || ( scope->hasNext && --remaining == 0 ) )
         break;
      status = dbfAreaSkip( area, 1, setDeleted );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return 0;
      }
   }
   return 1;
}

static void recordVisit( CALL_CTX *ctx, DBF area, void *cargo )
{
   UNUSED( ctx );
   recordsAdd( ( DBF_RECORDS * )cargo, area->state.record );
}

static void evalVisit( CALL_CTX *ctx, DBF area, void *cargo )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   dbfEvalAreaBlock( ctx, area->number, area->identity, ( const ITEM * )cargo, &value );
}

static void tallyDrop( DBF_TALLY *tally )
{
   ItemClear( &tally->sum );
}

static void tallyVisit( CALL_CTX *ctx, DBF area, void *cargo )
{
   DBF_TALLY *tally = ( DBF_TALLY * )cargo;
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( tally->block != NULL )
   {
      if( dbfEvalAreaBlock( ctx, area->number, area->identity, tally->block, &value ) == NULL )
         return;
      if( !add( &tally->sum, &value ) )
      {
         dbfRaise( ctx, DBF_INVALID_ARGUMENT, tally->operation );
         return;
      }
   }
   ++tally->count;
}

static void keysVisit( CALL_CTX *ctx, DBF area, void *cargo )
{
   DBF_KEYS    *keys = ( DBF_KEYS * )cargo;
   ITEM        *slots = entriesAdd( keys->entries, area->state.record );
   DBF_STATUS   status;
   size_t       i;

   if( keys->block != NULL )
   {
      dbfEvalAreaBlock( ctx, area->number, area->identity, keys->block, slots );
      return;
   }
   for( i = 0; i < keys->keyCount; ++i )
   {
      status = dbfFieldGetValue( area, keys->keys[i].ordinal, &slots[i] );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, keys->operation );
         return;
      }
      if( keys->keys[i].caseless && slots[i].type == IT_STRING )
         upper( &slots[i] );
   }
}

/* ---------------------------------------------------------------------------------------------
   Fields
   --------------------------------------------------------------------------------------------- */

static void columnsDrop( DBF_COLUMNS *columns )
{
   if( columns->items != NULL )
      xfree( columns->items );
}

static int isMemo( const DBF_FIELD *field )
{
   return field->type == DBF_MEMO || field->type == DBF_PICTURE;
}

static void columnAdd( DBF_COLUMNS *columns, DBF area, size_t ordinal )
{
   const DBF_FIELD   *field = &area->schema->fields[ordinal - 1];
   DBF_COLUMN        *column = &columns->items[columns->count++];

   column->number = area->number;
   column->identity = area->identity;
   column->ordinal = ordinal;
   column->spec.name = field->name;
   column->spec.type = field->type;
   /* New xDev 7 tables use a 10-digit memo pointer; a 4-byte FPT pointer does not fit */
   column->spec.length = ( uint16_t )IIF( isMemo( field ) && field->length == 4, 10, field->length );
   column->spec.decimals = field->decimals;
}

/* Fields of the operation: the names given (also ALIAS->FIELD) or every field of the area;
   skipMemo leaves out M and P fields */
static int selectColumns( CALL_CTX *ctx, DBF area, const ITEM *names, int skipMemo, DBF_COLUMNS *columns,
                          const char *operation )
{
   size_t count = IIF( names != NULL && names->type == IT_ARRAY, ( size_t )ArrayLen( names ), 0 ), i;
   int    all = count == 0;

   if( all )
      count = area->schema->count;
   columns->items = ( DBF_COLUMN * )xgrab( ( count + 1 ) * sizeof( *columns->items ) );
   columns->count = 0;
   for( i = 0; i < count; ++i )
   {
      DBF    source = area;
      size_t ordinal = i + 1;

      if( !all )
      {
         const ITEM *item = ArrayGetItemPtr( names, i + 1 );
         DBF_TEXT      name __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
         char         *field, *arrow;

         if( !dbfString( item ) )
         {
            dbfRaise( ctx, DBF_INVALID_ARGUMENT, operation );
            return 0;
         }
         name.data = copyName( item->u.string.data, item->u.string.len );
         field = name.data;
         arrow = strstr( name.data, "->" );
         if( arrow != NULL )
         {
            *arrow = '\0';
            field = arrow + 2;
            source = dbfSessionAlias( area->session, name.data );
            if( source == NULL )
            {
               fail( ctx, "Unknown field work area", name.data );
               return 0;
            }
         }
         ordinal = dbfSchemaFindField( source->schema, field );
         if( ordinal == 0 )
         {
            fail( ctx, "Unknown field", field );
            return 0;
         }
      }
      if( !skipMemo || !isMemo( &source->schema->fields[ordinal - 1] ) )
         columnAdd( columns, source, ordinal );
   }
   return 1;
}

static int columnValue( CALL_CTX *ctx, const DBF_SESSION *session, const DBF_COLUMN *column, ITEM *value,
                        const char *operation )
{
   DBF          area = findArea( session, column->number, column->identity );
   DBF_STATUS   status;

   ItemClear( value );
   status = IIF( area == NULL, DBF_INVALID_STATE, dbfFieldGetValue( area, column->ordinal, value ) );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

/* Appends a record like DbAppend(): a shared table releases its record locks first */
static int appendRecord( CALL_CTX *ctx, DBF target, const char *operation )
{
   DBF_STATUS status = IIF( target->shared, dbfAreaUnlock( target, 0 ), DBF_OK );

   if( status == DBF_OK )
      status = dbfAreaAppend( target );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

static int put( CALL_CTX *ctx, DBF target, size_t ordinal, const ITEM *value, const char *operation )
{
   DBF_STATUS status = dbfFieldPutValue( target, ordinal, value );

   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

static int delete( CALL_CTX *ctx, DBF target, int deleted, const char *operation )
{
   DBF_STATUS status = IIF( deleted, dbfAreaDelete( target, 1 ), DBF_OK );

   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

/* Appends a record to target with the values of the columns and the deleted mark */
static int copyRow( CALL_CTX *ctx, const DBF_COLUMNS *columns, DBF target, int deleted, const char *operation )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t i;

   if( !appendRecord( ctx, target, operation ) )
      return 0;
   for( i = 0; i < columns->count; ++i )
   {
      if( !columnValue( ctx, target->session, &columns->items[i], &value, operation ) ||
          !put( ctx, target, i + 1, &value, operation ) )
         return 0;
   }
   return delete( ctx, target, deleted, operation );
}

/* ---------------------------------------------------------------------------------------------
   Tables opened by an operation
   --------------------------------------------------------------------------------------------- */

static DBF_OPENED noOpened( void )
{
   DBF_SESSION *session = dbfRuntimeSession();
   DBF_OPENED     opened = { session, dbfSessionSelected( session ), 0, 0 };

   return opened;
}

static void openedDrop( DBF_OPENED *opened )
{
   if( opened->number != 0 )
   {
      DBF area = findArea( opened->session, opened->number, opened->identity );
      if( area != NULL && dbfAreaClose( area ) == DBF_INVALID_STATE )
         dbfAreaDiscard( area );
      opened->number = 0;
   }
   opened->session->current = opened->selected;
}

/* The alias from the file name when it is free, otherwise XDEV_BULK_n */
static void makeAlias( DBF_SESSION *session, const char *path, char *alias, size_t size )
{
   DBF_TEXT     derived __attribute__( ( cleanup( dbfTextDrop ) ) ) = { dbfAliasName( path ), 0 };
   unsigned int i;

   if( strlen( derived.data ) < size && dbfSessionAlias( session, derived.data ) == NULL )
   {
      strcpy( alias, derived.data );
      return;
   }
   for( i = 1;; ++i )
   {
      snprintf( alias, size, "XDEV_BULK_%u", i );
      if( dbfSessionAlias( session, alias ) == NULL )
         return;
   }
}

/* Opens a table in a free work area: a source shared and read-only, an output exclusive.
   The selected work area does not change */
static DBF openArea( CALL_CTX *ctx, DBF_OPENED *opened, const char *path, const char *driver, int source,
                     const char *operation )
{
   DBF_OPEN_OPTIONS   options;
   char               alias[64];
   DBF                area = NULL;
   DBF_STATUS         status = dbfTextValidateUTF8( path, strlen( path ) );

   if( status == DBF_OK )
   {
      makeAlias( opened->session, path, alias, sizeof( alias ) );
      memset( &options, 0, sizeof( options ) );
      options.path = path;
      options.alias = alias;
      options.driver = driver;
      options.readOnly = source;
      options.shared = source;
      status = dbfAreaOpen( opened->session, &options, &area );
      opened->session->current = opened->selected;
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return NULL;
   }
   opened->number = area->number;
   opened->identity = area->identity;
   return area;
}

/* Creates a table with the columns and opens it as the output of the operation */
static DBF create( CALL_CTX *ctx, DBF_OPENED *opened, const char *name, const DBF_COLUMNS *columns,
                   const char *driver, const char *operation )
{
   DBF_SCHEMA          *schema __attribute__( ( cleanup( dbfSchemaDrop ) ) ) = NULL;
   DBF_TEXT             specifications __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_TEXT             path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_CREATE_OPTIONS   options;
   DBF_FIELD_SPEC      *fields;
   DBF_STATUS           status = dbfTextValidateUTF8( name, strlen( name ) );
   size_t               i;

   if( status == DBF_OK )
   {
      specifications.data = ( char * )xgrab( ( columns->count + 1 ) * sizeof( DBF_FIELD_SPEC ) );
      fields = ( DBF_FIELD_SPEC * )specifications.data;
      for( i = 0; i < columns->count; ++i )
         fields[i] = columns->items[i].spec;
      status = dbfSchemaCreate( fields, columns->count, &schema );
   }
   if( status == DBF_OK )
   {
      path.data = dbfTableName( name );
      options.path = path.data;
      options.driver = driver;
      status = dbfTableCreate( opened->session, &options, schema );
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return NULL;
   }
   return openArea( ctx, opened, path.data, driver, 0, operation );
}

/* Closes the table; closing writes it to disk */
static int closeOpened( CALL_CTX *ctx, DBF_OPENED *opened, const char *operation )
{
   DBF          area = findArea( opened->session, opened->number, opened->identity );
   DBF_STATUS   status = IIF( area == NULL, DBF_INVALID_STATE, dbfAreaClose( area ) );

   opened->number = 0;
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

static void temporaryDrop( DBF_TEMPORARY *temporary )
{
   if( temporary->path != NULL )
   {
      int error = fsError();
      fsDelete( temporary->path );
      xfree( temporary->path );
      fsSetError( error );
   }
}

/* Name of a temporary table; the file is removed by temporaryDrop() */
static int makeTemporary( CALL_CTX *ctx, DBF_TEMPORARY *temporary, const char *operation )
{
   ITEM         file __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   void        *handle = fileTemp( &temporary->path, "", "xdev-dbf-bulk-", ".dbf", FC_NORMAL );
   DBF_STATUS status = DBF_OK;

   if( handle == NULL )
      status = DBF_CREATE_ERROR;
   else
   {
      ItemPutPtrGC( &file, handle );
      if( !fileClose( &file ) )
         status = DBF_CLOSE_ERROR;
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

/* Writes the records, in their order, to a new table with the columns; the record pointer returns */
static int copyTo( CALL_CTX *ctx, DBF area, const DBF_COLUMNS *columns, const DBF_RECORDS *records,
                   uint64_t position, const char *name, const char *driver, const char *operation )
{
   DBF_OPENED           output __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   const DBF_SESSION *session = area->session;
   uint32_t             number = area->number;
   uint64_t             identity = area->identity;
   DBF                  target;
   size_t               i;

   if( create( ctx, &output, name, columns, driver, operation ) == NULL )
      return 0;
   for( i = 0; i < records->count; ++i )
   {
      if( !goTo( ctx, session, number, identity, records->items[i], operation ) )
         return 0;
      area = findArea( session, number, identity );
      target = findArea( session, output.number, output.identity );
      if( target == NULL )
      {
         dbfRaise( ctx, DBF_INVALID_STATE, operation );
         return 0;
      }
      if( !copyRow( ctx, columns, target, area->state.deleted, operation ) )
         return 0;
   }
   if( !closeOpened( ctx, &output, operation ) )
      return 0;
   return goTo( ctx, session, number, identity, position, operation );
}

/* Appends the records of the scope of source to target; fields are matched by name */
static int appendFrom( CALL_CTX *ctx, DBF target, DBF source, const ITEM *names, const DBF_SCOPE *scope,
                       const char *operation )
{
   DBF_COLUMNS          columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_RECORDS          records __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   DBF_TEXT             pairs __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const DBF_SESSION *session = target->session;
   uint32_t             targetNumber = target->number, sourceNumber = source->number;
   uint64_t             targetIdentity = target->identity, sourceIdentity = source->identity;
   size_t              *ordinals, count = 0, i, j;
   DBF_STATUS           status;

   if( !selectColumns( ctx, target, names, 0, &columns, operation ) )
      return 0;
   pairs.data = ( char * )xgrab( ( columns.count * 2 + 1 ) * sizeof( size_t ) );
   ordinals = ( size_t * )pairs.data;
   for( i = 0; i < columns.count; ++i )
   {
      size_t found = IIF( columns.items[i].number == targetNumber,
                          dbfSchemaFindField( source->schema, columns.items[i].spec.name ), 0 );
      if( found != 0 )
      {
         ordinals[count * 2] = found;
         ordinals[count * 2 + 1] = columns.items[i].ordinal;
         ++count;
      }
   }
   if( count == 0 )
   {
      fail( ctx, "APPEND FROM has no matching fields", operation );
      return 0;
   }
   if( !scan( ctx, source, scope, recordVisit, &records, operation ) )
      return 0;
   for( i = 0; i < records.count; ++i )
   {
      if( !goTo( ctx, session, sourceNumber, sourceIdentity, records.items[i], operation ) )
         return 0;
      source = findArea( session, sourceNumber, sourceIdentity );
      target = findArea( session, targetNumber, targetIdentity );
      if( target == NULL )
      {
         dbfRaise( ctx, DBF_INVALID_STATE, operation );
         return 0;
      }
      if( !appendRecord( ctx, target, operation ) )
         return 0;
      for( j = 0; j < count; ++j )
      {
         ItemClear( &value );
         status = dbfFieldGetValue( source, ordinals[j * 2], &value );
         if( status != DBF_OK )
         {
            dbfRaise( ctx, status, operation );
            return 0;
         }
         if( !put( ctx, target, ordinals[j * 2 + 1], &value, operation ) )
            return 0;
      }
      if( !delete( ctx, target, source->state.deleted, operation ) )
         return 0;
   }
   target = findArea( session, targetNumber, targetIdentity );
   status = IIF( target == NULL, DBF_INVALID_STATE, dbfAreaCommit( target ) );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Text files
   --------------------------------------------------------------------------------------------- */

static void writerDrop( DBF_WRITER *writer )
{
   if( writer->file.type != IT_NIL )
   {
      int error = fsError();
      fileClose( &writer->file );
      gcUnlock( writer->file.u.pointer );
      ItemClear( &writer->file );
      fsSetError( error );
   }
   bufferDrop( &writer->buffer );
}

static int writerOpen( CALL_CTX *ctx, DBF_WRITER *writer, const char *path, const char *operation )
{
   void        *handle = NULL;
   DBF_STATUS status = dbfTextValidateUTF8( path, strlen( path ) );

   if( status == DBF_OK )
   {
      handle = fileCreate( path, FC_NORMAL );
      if( handle == NULL )
         status = DBF_CREATE_ERROR;
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   ItemPutPtrGC( &writer->file, handle );
   gcLock( handle );
   return 1;
}

static DBF_STATUS writerFlush( DBF_WRITER *writer )
{
   size_t done = 0;

   while( done < writer->buffer.length )
   {
      int64_t bytes =
         fileWriteAt( &writer->file, writer->buffer.data + done, writer->buffer.length - done, writer->offset );
      if( bytes <= 0 )
         return DBF_WRITE_ERROR;
      done += ( size_t )bytes;
      writer->offset += bytes;
   }
   writer->buffer.length = 0;
   return DBF_OK;
}

static int writerPut( CALL_CTX *ctx, DBF_WRITER *writer, const DBF_BUFFER *line, const char *operation )
{
   DBF_STATUS status = DBF_OK;

   bufferPut( &writer->buffer, line->data, line->length );
   if( writer->buffer.length >= 65536 )
      status = writerFlush( writer );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

static int writerClose( CALL_CTX *ctx, DBF_WRITER *writer, const char *operation )
{
   DBF_STATUS   status = writerFlush( writer );
   int          closed = fileClose( &writer->file );

   gcUnlock( writer->file.u.pointer );
   ItemClear( &writer->file );
   if( status == DBF_OK && !closed )
      status = DBF_CLOSE_ERROR;
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   return 1;
}

static void readerDrop( DBF_READER *reader )
{
   if( reader->file.type != IT_NIL )
   {
      int error = fsError();
      fileClose( &reader->file );
      gcUnlock( reader->file.u.pointer );
      ItemClear( &reader->file );
      fsSetError( error );
   }
}

static int readerOpen( CALL_CTX *ctx, DBF_READER *reader, const char *path, const char *operation )
{
   void        *handle = NULL;
   DBF_STATUS status = dbfTextValidateUTF8( path, strlen( path ) );

   if( status == DBF_OK )
   {
      handle = fileOpen( path, FO_READ | FO_DENYNONE );
      if( handle == NULL )
         status = DBF_OPEN_ERROR;
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, operation );
      return 0;
   }
   ItemPutPtrGC( &reader->file, handle );
   gcLock( handle );
   return 1;
}

/* Next byte of the file, or -1 at its end */
static DBF_STATUS readByte( DBF_READER *reader, int *byte )
{
   if( reader->position == reader->length )
   {
      int64_t bytes =
         IIF( reader->ended, 0, fileReadAt( &reader->file, reader->data, sizeof( reader->data ), reader->offset ) );
      if( bytes < 0 )
         return DBF_READ_ERROR;
      reader->position = 0;
      reader->length = ( size_t )bytes;
      reader->offset += bytes;
      if( bytes == 0 )
      {
         *byte = -1;
         return DBF_OK;
      }
   }
   *byte = reader->data[reader->position++];
   return DBF_OK;
}

static void readerSeek( DBF_READER *reader, int64_t offset )
{
   reader->offset = offset;
   reader->position = reader->length = 0;
   reader->ended = 0;
}

/* A text line without its line end; the byte 0x1A ends the file. found is 0 at the end of the file */
static DBF_STATUS readLine( DBF_READER *reader, DBF_BUFFER *line, int *found )
{
   DBF_STATUS   status;
   int          byte;
   char         character;

   bufferClear( line );
   *found = 0;
   for( ;; )
   {
      status = readByte( reader, &byte );
      if( status != DBF_OK )
         return status;
      if( byte < 0 )
         break;
      if( byte == 0x1A )
      {
         reader->ended = 1;
         reader->position = reader->length;
         break;
      }
      *found = 1;
      if( byte == '\n' )
         break;
      character = ( char )byte;
      bufferPut( line, &character, 1 );
   }
   if( line->length != 0 && line->data[line->length - 1] == '\r' )
      line->data[--line->length] = '\0';
   return DBF_OK;
}

/* A CSV row (RFC 4180): a quoted field may hold the separator, doubled quotes and line breaks.
   The fields are in data, each ending at the offset in ends; found is 0 at the end of the file */
static DBF_STATUS csvRow( DBF_READER *reader, int separator, DBF_BUFFER *data, DBF_RECORDS *ends, int *found )
{
   DBF_STATUS   status;
   int          state = 0, byte, append, end, finished = 0;
   char         character;

   bufferClear( data );
   ends->count = 0;
   *found = 0;
   while( !finished )
   {
      status = readByte( reader, &byte );
      if( status != DBF_OK )
         return status;
      if( byte < 0 )
      {
         if( !*found )
            return DBF_OK;
         if( state == 2 )
            return DBF_CORRUPT_FILE;
         break;
      }
      *found = 1;
      append = end = 0;
      /* States: 0 field start, 1 plain field, 2 inside quotes, 3 quote inside quotes */
      if( state == 3 )
      {
         if( byte == '"' )
         {
            state = 2;
            append = 1;
         }
         else
            state = 1;
      }
      if( !append )
      {
         if( state == 2 )
         {
            if( byte == '"' )
               state = 3;
            else
               append = 1;
         }
         else if( state == 0 && byte == '"' )
            state = 2;
         else if( byte == separator )
            end = 1;
         else if( byte == '\n' )
            end = finished = 1;
         else if( byte != '\r' )
         {
            state = 1;
            append = 1;
         }
      }
      if( append )
      {
         character = ( char )byte;
         bufferPut( data, &character, 1 );
      }
      if( end )
      {
         recordsAdd( ends, data->length );
         state = 0;
      }
   }
   if( !finished )
      recordsAdd( ends, data->length );
   return DBF_OK;
}

static void dateText( const ITEM *value, char *text )
{
   int year, month, day;

   if( value->u.integer == 0 )
   {
      memcpy( text, "        ", 9 );
      return;
   }
   dateDecode( ( long )value->u.integer, &year, &month, &day );
   snprintf( text, 9, "%04d%02d%02d", year, month, day );
}

/* N value as the text of its field, right aligned to the field length */
static DBF_STATUS numberText( const DBF_COLUMN *column, const ITEM *value, char *text, size_t *length )
{
   DBF_FIELD    field;
   DBF_STATUS   status;

   memset( &field, 0, sizeof( field ) );
   field.type = DBF_NUMERIC;
   field.length = column->spec.length;
   field.decimals = column->spec.decimals;
   status = dbfFormatNumeric( &field, value, text );
   *length = field.length;
   return status;
}

/* Text of a field for SDF: C padded to its length, N as stored, D as YYYYMMDD, L as T or F */
static int textValue( CALL_CTX *ctx, const DBF_COLUMN *column, const ITEM *value, DBF_BUFFER *text,
                      const char *operation )
{
   char         buffer[256];
   size_t       length;
   DBF_STATUS   status;

   bufferClear( text );
   switch( column->spec.type )
   {
      case DBF_CHARACTER:
         bufferPut( text, value->u.string.data, value->u.string.len );
         while( text->length < column->spec.length )
            bufferPut( text, " ", 1 );
         break;
      case DBF_NUMERIC:
         status = numberText( column, value, buffer, &length );
         if( status != DBF_OK )
         {
            dbfRaise( ctx, status, operation );
            return 0;
         }
         bufferPut( text, buffer, length );
         break;
      case DBF_DATE:
         dateText( value, buffer );
         bufferPut( text, buffer, 8 );
         break;
      default: bufferPut( text, IIF( value->u.logical, "T", "F" ), 1 ); break;
   }
   return 1;
}

/* One field of a DELIMITED line: C in quotes without trailing spaces, other types without spaces */
static void delimitedField( DBF_BUFFER *line, const DBF_COLUMN *column, const DBF_BUFFER *text, int quote,
                            int separator, int first )
{
   const char *data = text->data;
   size_t      length = text->length;
   int         quoted = column->spec.type == DBF_CHARACTER && quote != 0;
   char        mark;

   if( !first && separator != 0 )
   {
      mark = ( char )separator;
      bufferPut( line, &mark, 1 );
   }
   if( column->spec.type == DBF_CHARACTER )
   {
      while( length != 0 && data[length - 1] == ' ' )
         --length;
   }
   else
      trim( &data, &length );
   mark = ( char )quote;
   if( quoted )
      bufferPut( line, &mark, 1 );
   bufferPut( line, data, length );
   if( quoted )
      bufferPut( line, &mark, 1 );
}

/* Next field of a text line: SDF takes the field width in bytes; DELIMITED skips leading spaces,
   reads a quoted or a plain value up to the separator and cuts it to the field width */
static void textField( const DBF_BUFFER *line, size_t *offset, size_t width, int sdf, int quote, int separator,
                       const char **text, size_t *length )
{
   size_t position = *offset, start;
   int    stop = separator;

   if( sdf )
   {
      start = IIF( position < line->length, position, line->length );
      *text = line->data + start;
      *length = IIF( position + width < line->length, position + width, line->length ) - start;
      *offset = position + width;
      return;
   }
   while( position < line->length && line->data[position] == ' ' )
      ++position;
   if( quote != 0 && position < line->length && ( unsigned char )line->data[position] == quote )
   {
      stop = quote;
      ++position;
   }
   start = position;
   while( position < line->length && ( unsigned char )line->data[position] != stop )
      ++position;
   *text = line->data + start;
   *length = IIF( position - start < width, position - start, width );
   while( position < line->length && ( unsigned char )line->data[position] != separator )
      ++position;
   *offset = position + 1;
}

/* Number of a text like Val(): an integer when the text has no decimal point */
static void parseNumber( const char *text, size_t length, ITEM *value )
{
   char   buffer[64], *end;
   double number;

   if( length >= sizeof( buffer ) )
      length = sizeof( buffer ) - 1;
   memcpy( buffer, text, length );
   buffer[length] = '\0';
   number = strtod( buffer, &end );
   ItemClear( value );
   if( end != buffer && memchr( buffer, '.', ( size_t )( end - buffer ) ) == NULL && number >= -9.0e15 &&
       number <= 9.0e15 )
      ItemPutNInt( value, ( int64_t )number );
   else
      ItemPutND( value, IIF( end == buffer, 0.0, number ) );
}

/* Date from YYYYMMDD; any other text gives an empty date and 0 */
static int parseDate( const char *text, size_t length, ITEM *value )
{
   int    parts[3] = { 0, 0, 0 }, year, month, day;
   long   julian;
   size_t i;

   ItemClear( value );
   value->type = IT_DATE;
   value->u.integer = 0;
   if( length != 8 )
      return 0;
   for( i = 0; i < 8; ++i )
   {
      size_t part = IIF( i < 4, 0, IIF( i < 6, 1, 2 ) );
      if( text[i] < '0' || text[i] > '9' )
         return 0;
      parts[part] = parts[part] * 10 + text[i] - '0';
   }
   if( parts[0] < 1 || parts[1] < 1 || parts[1] > 12 || parts[2] < 1 || parts[2] > 31 )
      return 0;
   julian = dateEncode( parts[0], parts[1], parts[2] );
   dateDecode( julian, &year, &month, &day );
   if( year != parts[0] || month != parts[1] || day != parts[2] )
      return 0;
   value->u.integer = julian;
   return 1;
}

/* Value of a field from the text of SDF or DELIMITED */
static void parse( const DBF_COLUMN *column, const char *text, size_t length, ITEM *value )
{
   ItemClear( value );
   switch( column->spec.type )
   {
      case DBF_NUMERIC: parseNumber( text, length, value ); break;
      case DBF_DATE: parseDate( text, length, value ); break;
      case DBF_LOGICAL:
         ItemPutL( value, length != 0 && ( upperByte( ( unsigned char )text[0] ) == 'T' ||
                                           upperByte( ( unsigned char )text[0] ) == 'Y' ) );
         break;
      default: ItemPutCL( value, text, length ); break;
   }
}

/* Value of a field from the text of a CSV field: N with a decimal comma, D as YYYY-MM-DD */
static int csvParse( CALL_CTX *ctx, const DBF_COLUMN *column, const char *text, size_t length, ITEM *value )
{
   char   buffer[64];
   size_t used = 0, i;

   ItemClear( value );
   if( column->spec.type != DBF_NUMERIC && column->spec.type != DBF_DATE && column->spec.type != DBF_LOGICAL )
   {
      ItemPutCL( value, text, length );
      return 1;
   }
   trim( &text, &length );
   for( i = 0; i < length && used < sizeof( buffer ) - 1; ++i )
   {
      if( column->spec.type == DBF_DATE && text[i] == '-' )
         continue;
      buffer[used++] = IIF( column->spec.type == DBF_NUMERIC && text[i] == ',', '.', text[i] );
   }
   buffer[used] = '\0';
   if( column->spec.type == DBF_NUMERIC )
      parseNumber( buffer, used, value );
   else if( column->spec.type == DBF_DATE )
   {
      if( !parseDate( buffer, used, value ) && used != 0 )
      {
         fail( ctx, "Invalid CSV date in field", column->spec.name );
         return 0;
      }
   }
   else
      ItemPutL( value, used != 0 && ( upperByte( ( unsigned char )buffer[0] ) == 'T' ||
                                      upperByte( ( unsigned char )buffer[0] ) == 'Y' ) );
   return 1;
}

/* Text of a value for CSV: text in quotes, N with a decimal comma, D as YYYY-MM-DD, L as T or F */
static int csvValue( CALL_CTX *ctx, const DBF_COLUMN *column, const ITEM *value, DBF_BUFFER *line,
                     const char *operation )
{
   char         text[64];
   const char  *data;
   size_t       length, i;
   DBF_STATUS   status;

   if( value->type == IT_STRING )
   {
      length = value->u.string.len;
      if( column->spec.type == DBF_CHARACTER )
      {
         while( length != 0 && value->u.string.data[length - 1] == ' ' )
            --length;
      }
      bufferPut( line, "\"", 1 );
      for( i = 0; i < length; ++i )
      {
         if( value->u.string.data[i] == '"' )
            bufferPut( line, "\"", 1 );
         bufferPut( line, value->u.string.data + i, 1 );
      }
      bufferPut( line, "\"", 1 );
   }
   else if( IS_NUMERIC( value ) )
   {
      if( column->spec.type == DBF_NUMERIC )
      {
         status = numberText( column, value, text, &length );
         if( status != DBF_OK )
         {
            dbfRaise( ctx, status, operation );
            return 0;
         }
      }
      else if( value->type == IT_INTEGER )
         length = ( size_t )snprintf( text, sizeof( text ), "%lld", ( long long )value->u.integer );
      else
         length = ( size_t )snprintf( text, sizeof( text ), "%.15g", ItemGetND( value ) );
      data = text;
      trim( &data, &length );
      for( i = 0; i < length; ++i )
         bufferPut( line, IIF( data[i] == '.', ",", data + i ), 1 );
   }
   else if( value->type == IT_DATE )
   {
      if( value->u.integer != 0 )
      {
         dateText( value, text );
         bufferPut( line, text, 4 );
         bufferPut( line, "-", 1 );
         bufferPut( line, text + 4, 2 );
         bufferPut( line, "-", 1 );
         bufferPut( line, text + 6, 2 );
      }
   }
   else if( value->type == IT_LOGICAL )
      bufferPut( line, IIF( value->u.logical, "T", "F" ), 1 );
   else if( value->type != IT_NIL )
   {
      fail( ctx, "CSV export does not support the value of field", column->spec.name );
      return 0;
   }
   return 1;
}

/* Quote and separator of DELIMITED: NIL, { cQuote, cSeparator }, "BLANK", "PIPE", "TAB" or a quote */
static void parseDelimiter( const ITEM *delimiter, int *quote, int *separator )
{
   const ITEM *item;

   if( delimiter == NULL || delimiter->type == IT_NIL )
      return;
   if( delimiter->type == IT_ARRAY )
   {
      item = ArrayGetItemPtr( delimiter, 1 );
      *quote = IIF( item->type == IT_STRING && item->u.string.len != 0, ( unsigned char )item->u.string.data[0], 0 );
      item = ArrayGetItemPtr( delimiter, 2 );
      *separator =
         IIF( item->type == IT_STRING && item->u.string.len != 0, ( unsigned char )item->u.string.data[0], 0 );
      return;
   }
   if( xstricmp( delimiter->u.string.data, "BLANK" ) == 0 )
   {
      *quote = 0;
      *separator = ' ';
   }
   else if( xstricmp( delimiter->u.string.data, "PIPE" ) == 0 )
   {
      *quote = 0;
      *separator = '|';
   }
   else if( xstricmp( delimiter->u.string.data, "TAB" ) == 0 )
   {
      *quote = 0;
      *separator = '\t';
   }
   else
      *quote = IIF( delimiter->u.string.len != 0, ( unsigned char )delimiter->u.string.data[0], 0 );
}

static int textExport( CALL_CTX *ctx, DBF area, const DBF_COLUMNS *columns, const DBF_SCOPE *scope,
                       const char *path, int sdf, int quote, int separator, const char *operation )
{
   DBF_WRITER           writer __attribute__( ( cleanup( writerDrop ) ) ) = { ITEM_NIL_INIT, { NULL, 0, 0 }, 0 };
   DBF_RECORDS          records __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   DBF_BUFFER           text __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0, 0 };
   DBF_BUFFER           line __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const DBF_SESSION *session = area->session;
   uint32_t             number = area->number;
   uint64_t             identity = area->identity, position = area->state.record;
   size_t               i, j;

   if( !scan( ctx, area, scope, recordVisit, &records, operation ) ||
       !writerOpen( ctx, &writer, path, operation ) )
      return 0;
   for( i = 0; i < records.count; ++i )
   {
      if( !goTo( ctx, session, number, identity, records.items[i], operation ) )
         return 0;
      bufferClear( &line );
      for( j = 0; j < columns->count; ++j )
      {
         if( !columnValue( ctx, session, &columns->items[j], &value, operation ) ||
             !textValue( ctx, &columns->items[j], &value, &text, operation ) )
            return 0;
         if( sdf )
            bufferPut( &line, text.data, text.length );
         else
            delimitedField( &line, &columns->items[j], &text, quote, separator, j == 0 );
      }
      bufferPut( &line, "\r\n", 2 );
      if( !writerPut( ctx, &writer, &line, operation ) )
         return 0;
   }
   if( !writerClose( ctx, &writer, operation ) )
      return 0;
   return goTo( ctx, session, number, identity, position, operation );
}

/* Lines go to a temporary table first; APPEND FROM then applies the fields and the scope */
static int textImport( CALL_CTX *ctx, DBF area, const DBF_COLUMNS *columns, const ITEM *names,
                       const DBF_SCOPE *scope, const char *path, int sdf, int quote, int separator,
                       const char *operation )
{
   DBF_TEMPORARY        temporary __attribute__( ( cleanup( temporaryDrop ) ) ) = { NULL };
   DBF_OPENED           staged __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   DBF_READER           reader __attribute__( ( cleanup( readerDrop ) ) ) = { .file = ITEM_NIL_INIT };
   DBF_BUFFER           line __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const DBF_SESSION *session = area->session;
   uint32_t             number = area->number;
   uint64_t             identity = area->identity;
   DBF                  table;
   const char          *text;
   size_t               offset, length, j;
   int                  found;
   DBF_STATUS           status;

   if( !readerOpen( ctx, &reader, path, operation ) || !makeTemporary( ctx, &temporary, operation ) ||
       create( ctx, &staged, temporary.path, columns, dbfDefaultDriver(), operation ) == NULL )
      return 0;
   for( ;; )
   {
      status = readLine( &reader, &line, &found );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return 0;
      }
      if( !found )
         break;
      table = findArea( session, staged.number, staged.identity );
      if( table == NULL )
      {
         dbfRaise( ctx, DBF_INVALID_STATE, operation );
         return 0;
      }
      if( !appendRecord( ctx, table, operation ) )
         return 0;
      offset = 0;
      for( j = 0; j < columns->count; ++j )
      {
         textField( &line, &offset, columns->items[j].spec.length, sdf, quote, separator, &text, &length );
         parse( &columns->items[j], text, length, &value );
         if( !put( ctx, table, j + 1, &value, operation ) )
            return 0;
      }
   }
   area = findArea( session, number, identity );
   table = findArea( session, staged.number, staged.identity );
   if( area == NULL || table == NULL )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, operation );
      return 0;
   }
   if( !appendFrom( ctx, area, table, names, scope, operation ) )
      return 0;
   return closeOpened( ctx, &staged, operation );
}

/* ---------------------------------------------------------------------------------------------
   Other helpers of the operations
   --------------------------------------------------------------------------------------------- */

static int sortOrder( const DBF_SORT *sort, size_t left, size_t right )
{
   const DBF_ENTRIES *entries = sort->entries;
   size_t               i;
   int                  order;

   for( i = 0; i < sort->count; ++i )
   {
      compare( &entries->keys[left * entries->width + i], &entries->keys[right * entries->width + i], &order );
      if( sort->keys[i].descending )
         order = -order;
      if( order != 0 )
         return order;
   }
   return ( entries->records[left] > entries->records[right] ) - ( entries->records[left] < entries->records[right] );
}

/* Stable merge sort of entry positions */
static void mergeSort( const DBF_SORT *sort, size_t *items, size_t *scratch, size_t count )
{
   size_t middle, left = 0, right, output = 0;

   if( count < 2 )
      return;
   middle = count / 2;
   mergeSort( sort, items, scratch, middle );
   mergeSort( sort, items + middle, scratch, count - middle );
   right = middle;
   while( left < middle || right < count )
   {
      if( right == count || ( left < middle && sortOrder( sort, items[left], items[right] ) <= 0 ) )
         scratch[output++] = items[left++];
      else
         scratch[output++] = items[right++];
   }
   memcpy( items, scratch, count * sizeof( *items ) );
}

/* JOIN order: the fields of the master area first, then within an area by field position */
static int joinBefore( const DBF_COLUMN *left, const DBF_COLUMN *right, uint32_t master )
{
   return ( left->number == master && right->number != master ) ||
          ( left->number == right->number && left->ordinal < right->ordinal );
}

static void totalDrop( DBF_TOTAL *total )
{
   size_t i;

   ItemClear( &total->previous );
   if( total->group != NULL )
   {
      for( i = 0; i < total->groupCount; ++i )
         ItemClear( &total->group[i] );
      xfree( total->group );
   }
   if( total->sums != NULL )
      xfree( total->sums );
}

static int totalFlush( CALL_CTX *ctx, DBF_TOTAL *total )
{
   DBF    target;
   size_t i;

   if( !total->hasGroup )
      return 1;
   target = findArea( total->session, total->output->number, total->output->identity );
   if( target == NULL )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, "DBTOTAL" );
      return 0;
   }
   if( !appendRecord( ctx, target, "DBTOTAL" ) )
      return 0;
   for( i = 0; i < total->groupCount; ++i )
   {
      if( !put( ctx, target, i + 1, &total->group[i], "DBTOTAL" ) )
         return 0;
      ItemClear( &total->group[i] );
   }
   total->hasGroup = 0;
   return delete( ctx, target, total->deleted, "DBTOTAL" );
}

static void totalVisit( CALL_CTX *ctx, DBF area, void *cargo )
{
   DBF_TOTAL *total = ( DBF_TOTAL * )cargo;
   ITEM         key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   uint32_t     number = area->number;
   uint64_t     identity = area->identity;
   DBF_STATUS   status;
   int          order, included = 1;
   size_t       i, column;

   if( total->key != NULL )
   {
      if( dbfEvalAreaBlock( ctx, number, identity, total->key, &key ) == NULL )
         return;
   }
   else
   {
      status = dbfOrderInfo( area, NULL, NULL, DBOI_KEYVAL, NULL, &key );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBTOTAL" );
         return;
      }
   }
   if( total->forBlock != NULL )
   {
      if( dbfEvalAreaBlock( ctx, number, identity, total->forBlock, &value ) == NULL )
         return;
      included = value.type == IT_LOGICAL && value.u.logical;
   }
   if( total->hasPrevious )
   {
      if( !compareKeys( ctx, &total->previous, &key, &order, "DBTOTAL" ) )
         return;
      if( order != 0 && !totalFlush( ctx, total ) )
         return;
   }
   ItemCopy( &total->previous, &key );
   total->hasPrevious = 1;
   if( !included )
      return;
   area = findArea( total->session, number, identity );
   if( area == NULL )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, "DBTOTAL" );
      return;
   }
   if( !total->hasGroup )
   {
      for( i = 0; i < total->groupCount; ++i )
      {
         if( !columnValue( ctx, total->session, &total->columns->items[i], &total->group[i], "DBTOTAL" ) )
            return;
      }
      total->deleted = area->state.deleted;
      total->hasGroup = 1;
      return;
   }
   for( i = 0; i < total->sumCount; ++i )
   {
      column = total->sums[i];
      if( !columnValue( ctx, total->session, &total->columns->items[column], &value, "DBTOTAL" ) )
         return;
      if( !add( &total->group[column], &value ) )
      {
         dbfRaise( ctx, DBF_INVALID_FIELD_VALUE, "DBTOTAL" );
         return;
      }
   }
}

/* One row of DbCreateFrom(): { name, type, length, decimals }; a C length above 255 keeps its
   high byte in the decimals */
static int extendedRow( CALL_CTX *ctx, DBF source, const size_t *ordinals, ITEM *row, const char *operation )
{
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t      numbers[2] = { 0, 0 };
   const char  *text;
   size_t       length;
   char         type = ' ';
   DBF_STATUS   status;
   int          i;

   ArrayNew( row, DBS_ALEN );
   for( i = 0; i < 4; ++i )
   {
      ItemClear( &value );
      status = dbfFieldGetValue( source, ordinals[i], &value );
      if( status == DBF_OK && ( i < 2 ? value.type != IT_STRING : !IS_NUMERIC( &value ) ) )
         status = DBF_INVALID_FIELD_VALUE;
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, operation );
         return 0;
      }
      if( i < 2 )
      {
         text = value.u.string.data;
         length = value.u.string.len;
         trim( &text, &length );
         if( i == 0 )
            ArraySetCL( row, DBS_NAME, text, length );
         else
            type = IIF( length != 0, text[0], ' ' );
      }
      else
         numbers[i - 2] = ItemGetNInt( &value );
   }
   if( upperByte( ( unsigned char )type ) == 'C' )
   {
      numbers[0] += numbers[1] * 256;
      numbers[1] = 0;
   }
   ArraySetCL( row, DBS_TYPE, &type, 1 );
   ArraySetNInt( row, DBS_LEN, numbers[0] );
   ArraySetNInt( row, DBS_DEC, numbers[1] );
   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Operations called by dbf-api.c
   --------------------------------------------------------------------------------------------- */

void dbfBulkAppendFrom( CALL_CTX *ctx )
{
   DBF_OPENED   input __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   DBF_TEXT     path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_SCOPE    scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   DBF          target = dbfRequireArea( ctx, "DBAPPENDFROM" ), source;

   if( target == NULL )
      return;
   scopeRead( ctx, 3, &scope );
   path.data = dbfOpenPath( parc( ctx, 1 ) );
   source = openArea( ctx, &input, path.data, IIF( parclen( ctx, 8 ) != 0, parc( ctx, 8 ), target->driver->name ), 1,
                      "DBAPPENDFROM" );
   if( source == NULL || !appendFrom( ctx, target, source, paritem( ctx, 2 ), &scope, "DBAPPENDFROM" ) ||
       !closeOpened( ctx, &input, "DBAPPENDFROM" ) )
      return;
   retl( ctx, 1 );
}

void dbfBulkCopy( CALL_CTX *ctx )
{
   DBF_COLUMNS columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_RECORDS   records __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   DBF_SCOPE     scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   DBF           area = dbfRequireArea( ctx, "DBCOPY" );
   uint64_t      position;

   if( area == NULL || !selectColumns( ctx, area, paritem( ctx, 2 ), 0, &columns, "DBCOPY" ) )
      return;
   scopeRead( ctx, 3, &scope );
   position = area->state.record;
   if( !scan( ctx, area, &scope, recordVisit, &records, "DBCOPY" ) ||
       !copyTo( ctx, area, &columns, &records, position, parc( ctx, 1 ), driverArg( ctx, 8 ), "DBCOPY" ) )
      return;
   retl( ctx, 1 );
}

void dbfBulkCopyStruct( CALL_CTX *ctx )
{
   DBF_OPENED    output __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   DBF_COLUMNS   columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF           area = dbfRequireArea( ctx, "DBCOPYSTRUCT" );

   if( area == NULL || !selectColumns( ctx, area, paritem( ctx, 2 ), 0, &columns, "DBCOPYSTRUCT" ) ||
       create( ctx, &output, parc( ctx, 1 ), &columns, dbfDefaultDriver(), "DBCOPYSTRUCT" ) == NULL ||
       !closeOpened( ctx, &output, "DBCOPYSTRUCT" ) )
      return;
   retl( ctx, 1 );
}

void dbfBulkCopyXStruct( CALL_CTX *ctx )
{
   DBF_OPENED         output __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   ITEM               value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_COLUMN         items[4];
   DBF_COLUMNS        columns = { items, 4 };
   DBF                area = dbfRequireArea( ctx, "DBCOPYXSTRUCT" ), target;
   const DBF_FIELD *field;
   char               type;
   size_t             i;

   if( area == NULL )
      return;
   memset( items, 0, sizeof( items ) );
   for( i = 0; i < 4; ++i )
      items[i].spec = extended[i];
   target = create( ctx, &output, parc( ctx, 1 ), &columns, dbfDefaultDriver(), "DBCOPYXSTRUCT" );
   if( target == NULL )
      return;
   for( i = 0; i < area->schema->count; ++i )
   {
      field = &area->schema->fields[i];
      type = ( char )field->type;
      if( !appendRecord( ctx, target, "DBCOPYXSTRUCT" ) )
         return;
      ItemClear( &value );
      ItemPutCL( &value, field->name, strlen( field->name ) );
      if( !put( ctx, target, 1, &value, "DBCOPYXSTRUCT" ) )
         return;
      ItemClear( &value );
      ItemPutCL( &value, &type, 1 );
      if( !put( ctx, target, 2, &value, "DBCOPYXSTRUCT" ) )
         return;
      ItemClear( &value );
      ItemPutNInt( &value, field->length );
      if( !put( ctx, target, 3, &value, "DBCOPYXSTRUCT" ) )
         return;
      ItemPutNInt( &value, field->decimals );
      if( !put( ctx, target, 4, &value, "DBCOPYXSTRUCT" ) )
         return;
   }
   if( !closeOpened( ctx, &output, "DBCOPYXSTRUCT" ) )
      return;
   retl( ctx, 1 );
}

void dbfBulkCreateFrom( CALL_CTX *ctx )
{
   DBF_OPENED    input __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   DBF_TEXT      path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_RECORDS   records __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   ITEM          structure __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_SCOPE     scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   size_t        ordinals[4], i;
   DBF           source;

   path.data = dbfOpenPath( parc( ctx, 2 ) );
   source = openArea( ctx, &input, path.data, driverArg( ctx, 3 ), 1, "DBCREATEFROM" );
   if( source == NULL )
      return;
   for( i = 0; i < 4; ++i )
   {
      ordinals[i] = dbfSchemaFindField( source->schema, extended[i].name );
      if( ordinals[i] == 0 )
      {
         fail( ctx, "Invalid extended structure table", "DBCREATEFROM" );
         return;
      }
   }
   memset( &scope, 0, sizeof( scope ) );
   if( !scan( ctx, source, &scope, recordVisit, &records, "DBCREATEFROM" ) )
      return;
   ArrayNew( &structure, ( int64_t )records.count );
   for( i = 0; i < records.count; ++i )
   {
      if( !goTo( ctx, input.session, input.number, input.identity, records.items[i], "DBCREATEFROM" ) ||
          !extendedRow( ctx, findArea( input.session, input.number, input.identity ), ordinals,
                        ArrayGetItemPtr( &structure, i + 1 ), "DBCREATEFROM" ) )
         return;
   }
   if( !closeOpened( ctx, &input, "DBCREATEFROM" ) )
      return;
   dbfCreateTable( ctx, parc( ctx, 1 ), &structure, parc( ctx, 3 ), parl( ctx, 4 ), parc( ctx, 5 ),
                   "DBCREATEFROM" );
}

void dbfBulkEval( CALL_CTX *ctx )
{
   DBF_SCOPE   scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   ITEM        action __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF         area = dbfRequireArea( ctx, "DBEVAL" );

   if( area == NULL )
      return;
   hold( ctx, 1, &action );
   scopeRead( ctx, 2, &scope );
   if( !scan( ctx, area, &scope, evalVisit, &action, "DBEVAL" ) )
      return;
   ret( ctx );
}

void dbfBulkExportCsv( CALL_CTX *ctx )
{
   DBF_WRITER           writer __attribute__( ( cleanup( writerDrop ) ) ) = { ITEM_NIL_INIT, { NULL, 0, 0 }, 0 };
   DBF_COLUMNS          columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_TEXT             path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_BUFFER           line __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM                 held __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM          *forBlock = hold( ctx, 3, &held );
   DBF                  area = dbfRequireArea( ctx, "DBEXPORTCSV" );
   const DBF_SESSION *session;
   uint32_t             number;
   uint64_t             identity, position, count = 0;
   DBF_STATUS           status;
   size_t               i;

   if( area == NULL || !selectColumns( ctx, area, paritem( ctx, 2 ), 0, &columns, "DBEXPORTCSV" ) )
      return;
   session = area->session;
   number = area->number;
   identity = area->identity;
   position = area->state.record;
   path.data = fileName( parc( ctx, 1 ), ".csv" );
   if( !writerOpen( ctx, &writer, path.data, "DBEXPORTCSV" ) )
      return;
   /* UTF-8 byte order mark, then the field names separated by ";" */
   bufferClear( &line );
   bufferPut( &line, "\xEF\xBB\xBF", 3 );
   for( i = 0; i < columns.count; ++i )
   {
      if( i != 0 )
         bufferPut( &line, ";", 1 );
      bufferPut( &line, columns.items[i].spec.name, strlen( columns.items[i].spec.name ) );
   }
   bufferPut( &line, "\r\n", 2 );
   if( !writerPut( ctx, &writer, &line, "DBEXPORTCSV" ) )
      return;
   status = dbfAreaGoTop( area, setDeleted );
   while( status == DBF_OK && !area->state.eof )
   {
      if( forBlock != NULL )
      {
         area = dbfEvalAreaBlock( ctx, number, identity, forBlock, &value );
         if( area == NULL )
            return;
      }
      if( forBlock == NULL || ( value.type == IT_LOGICAL && value.u.logical ) )
      {
         bufferClear( &line );
         for( i = 0; i < columns.count; ++i )
         {
            if( i != 0 )
               bufferPut( &line, ";", 1 );
            if( !columnValue( ctx, session, &columns.items[i], &value, "DBEXPORTCSV" ) ||
                !csvValue( ctx, &columns.items[i], &value, &line, "DBEXPORTCSV" ) )
               return;
         }
         bufferPut( &line, "\r\n", 2 );
         if( !writerPut( ctx, &writer, &line, "DBEXPORTCSV" ) )
            return;
         ++count;
      }
      area = findArea( session, number, identity );
      status = IIF( area == NULL, DBF_INVALID_STATE, dbfAreaSkip( area, 1, setDeleted ) );
   }
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBEXPORTCSV" );
      return;
   }
   if( !writerClose( ctx, &writer, "DBEXPORTCSV" ) ||
       !goTo( ctx, session, number, identity, position, "DBEXPORTCSV" ) )
      return;
   retnint( ctx, ( int64_t )count );
}

void dbfBulkImportCsv( CALL_CTX *ctx )
{
   DBF_READER           reader __attribute__( ( cleanup( readerDrop ) ) ) = { .file = ITEM_NIL_INIT };
   DBF_COLUMNS          columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_TEXT             path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_TEXT             map __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_BUFFER           line __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0, 0 };
   DBF_BUFFER           data __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0, 0 };
   DBF_RECORDS          ends __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF                  area = dbfRequireArea( ctx, "DBIMPORTCSV" ), target;
   const DBF_SESSION   *session;
   const DBF_COLUMN    *column;
   uint32_t             number;
   uint64_t             identity, count = 0;
   unsigned char        mark[3];
   size_t              *fields, header, begin, i, j;
   int                  separator, found, byte = -1;
   int64_t              start;
   DBF_STATUS           status = DBF_OK;

   if( area == NULL || !selectColumns( ctx, area, NULL, 0, &columns, "DBIMPORTCSV" ) )
      return;
   session = area->session;
   number = area->number;
   identity = area->identity;
   path.data = fileName( parc( ctx, 1 ), ".csv" );
   if( !readerOpen( ctx, &reader, path.data, "DBIMPORTCSV" ) )
      return;
   /* A UTF-8 byte order mark is skipped */
   for( i = 0; i < 3 && status == DBF_OK; ++i )
   {
      status = readByte( &reader, &byte );
      mark[i] = ( unsigned char )IIF( byte < 0, 0, byte );
   }
   start = IIF( memcmp( mark, "\xEF\xBB\xBF", 3 ) == 0, 3, 0 );
   readerSeek( &reader, start );
   /* The separator comes from the header: ";", tab or "," */
   if( status == DBF_OK )
      status = readLine( &reader, &line, &found );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBIMPORTCSV" );
      return;
   }
   if( !found )
   {
      fail( ctx, "CSV import file has no header", "DBIMPORTCSV" );
      return;
   }
   separator = IIF( strchr( line.data, ';' ) != NULL, ';', IIF( strchr( line.data, '\t' ) != NULL, '\t', ',' ) );
   readerSeek( &reader, start );
   status = csvRow( &reader, separator, &data, &ends, &found );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBIMPORTCSV" );
      return;
   }
   header = ends.count;
   map.data = ( char * )xgrab( ( header + 1 ) * sizeof( size_t ) );
   fields = ( size_t * )map.data;
   for( i = 0; i < header; ++i )
   {
      DBF_TEXT name __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };

      begin = IIF( i == 0, 0, ( size_t )ends.items[i - 1] );
      name.data = copyName( data.data + begin, ( size_t )ends.items[i] - begin );
      fields[i] = columns.count;
      for( j = 0; j < columns.count; ++j )
      {
         if( strcmp( columns.items[j].spec.name, name.data ) == 0 )
            fields[i] = j;
      }
      if( fields[i] == columns.count )
      {
         fail( ctx, "CSV column has no matching field", name.data );
         return;
      }
   }
   for( ;; )
   {
      status = csvRow( &reader, separator, &data, &ends, &found );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBIMPORTCSV" );
         return;
      }
      if( !found )
         break;
      if( ends.count == 1 && ends.items[0] == 0 )
         continue;
      if( ends.count > header )
      {
         fail( ctx, "CSV row has more columns than the header", "DBIMPORTCSV" );
         return;
      }
      target = findArea( session, number, identity );
      if( target == NULL )
      {
         dbfRaise( ctx, DBF_INVALID_STATE, "DBIMPORTCSV" );
         return;
      }
      if( !appendRecord( ctx, target, "DBIMPORTCSV" ) )
         return;
      for( i = 0; i < ends.count; ++i )
      {
         begin = IIF( i == 0, 0, ( size_t )ends.items[i - 1] );
         column = &columns.items[fields[i]];
         if( !csvParse( ctx, column, data.data + begin, ( size_t )ends.items[i] - begin, &value ) ||
             !put( ctx, target, column->ordinal, &value, "DBIMPORTCSV" ) )
            return;
      }
      ++count;
   }
   retnint( ctx, ( int64_t )count );
}

void dbfBulkJoin( CALL_CTX *ctx )
{
   DBF_OPENED           output __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   DBF_COLUMNS          columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_RECORDS          records __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM                 held __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM          *forBlock = hold( ctx, 4, &held );
   DBF                  master = dbfRequireArea( ctx, "DBJOIN" ), detail, target;
   const DBF_SESSION *session;
   DBF_COLUMN           swap;
   DBF_SCOPE            scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   uint32_t             number, detailNumber;
   uint64_t             identity, detailIdentity, position;
   int                  wasBof, wasEof, matched;
   size_t               i, j;
   DBF_STATUS           status;

   if( master == NULL )
      return;
   session = master->session;
   number = master->number;
   identity = master->identity;
   position = master->state.record;
   wasBof = master->state.bof;
   wasEof = master->state.eof;
   detail = dbfSessionAlias( session, parc( ctx, 1 ) );
   if( detail == NULL )
   {
      fail( ctx, "Unknown JOIN work area", parc( ctx, 1 ) );
      return;
   }
   detailNumber = detail->number;
   detailIdentity = detail->identity;
   if( !selectColumns( ctx, master, paritem( ctx, 3 ), 0, &columns, "DBJOIN" ) )
      return;
   for( i = 1; i < columns.count; ++i )
   {
      for( j = i; j > 0 && joinBefore( &columns.items[j], &columns.items[j - 1], number ); --j )
      {
         swap = columns.items[j];
         columns.items[j] = columns.items[j - 1];
         columns.items[j - 1] = swap;
      }
   }
   memset( &scope, 0, sizeof( scope ) );
   if( !scan( ctx, master, &scope, recordVisit, &records, "DBJOIN" ) ||
       create( ctx, &output, parc( ctx, 2 ), &columns, dbfDefaultDriver(), "DBJOIN" ) == NULL )
      return;
   for( i = 0; i < records.count; ++i )
   {
      if( !goTo( ctx, session, number, identity, records.items[i], "DBJOIN" ) )
         return;
      detail = findArea( session, detailNumber, detailIdentity );
      status = IIF( detail == NULL, DBF_INVALID_STATE, dbfAreaGoTop( detail, setDeleted ) );
      while( status == DBF_OK && !detail->state.eof )
      {
         matched = 1;
         if( forBlock != NULL )
         {
            if( dbfEvalAreaBlock( ctx, number, identity, forBlock, &value ) == NULL )
               return;
            matched = value.type == IT_LOGICAL && value.u.logical;
         }
         if( matched )
         {
            target = findArea( session, output.number, output.identity );
            if( target == NULL )
            {
               dbfRaise( ctx, DBF_INVALID_STATE, "DBJOIN" );
               return;
            }
            if( !copyRow( ctx, &columns, target, 0, "DBJOIN" ) )
               return;
         }
         detail = findArea( session, detailNumber, detailIdentity );
         status = IIF( detail == NULL, DBF_INVALID_STATE, dbfAreaSkip( detail, 1, setDeleted ) );
      }
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBJOIN" );
         return;
      }
   }
   if( !closeOpened( ctx, &output, "DBJOIN" ) || !goTo( ctx, session, number, identity, position, "DBJOIN" ) )
      return;
   if( wasBof && !wasEof )
   {
      master = findArea( session, number, identity );
      status = dbfAreaGoTop( master, setDeleted );
      if( status == DBF_OK )
         status = dbfAreaSkip( master, -1, setDeleted );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBJOIN" );
         return;
      }
   }
   retl( ctx, 1 );
}

void dbfBulkSort( CALL_CTX *ctx )
{
   DBF_COLUMNS     columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_ENTRIES     entries __attribute__( ( cleanup( entriesDrop ) ) ) = { NULL, NULL, 1, 0, 0 };
   DBF_RECORDS     records __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   DBF_TEXT        keyMemory __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_TEXT        orderMemory __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   const ITEM     *names = paritem( ctx, 2 );
   DBF             area = dbfRequireArea( ctx, "DBSORT" );
   DBF_SORT_KEY *keys;
   DBF_SCOPE       scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   DBF_KEYS        collect;
   DBF_SORT        sort;
   size_t          count, i, j, *order;
   uint64_t        position;
   char           *flags;

   if( area == NULL )
      return;
   count = ( size_t )ArrayLen( names );
   keyMemory.data = ( char * )xgrab( ( count + 1 ) * sizeof( DBF_SORT_KEY ) );
   keys = ( DBF_SORT_KEY * )keyMemory.data;
   /* Field names with the flags /D (descending) and /C (case insensitive) */
   for( i = 0; i < count; ++i )
   {
      const ITEM *item = ArrayGetItemPtr( names, i + 1 );
      DBF_TEXT      name __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };

      if( !dbfString( item ) )
      {
         dbfRaise( ctx, DBF_INVALID_ARGUMENT, "DBSORT" );
         return;
      }
      name.data = copyName( item->u.string.data, item->u.string.len );
      flags = strchr( name.data, '/' );
      keys[i].descending = flags != NULL && strchr( flags, 'D' ) != NULL;
      keys[i].caseless = flags != NULL && strchr( flags, 'C' ) != NULL;
      if( flags != NULL )
         *flags = '\0';
      keys[i].ordinal = dbfSchemaFindField( area->schema, name.data );
      if( keys[i].ordinal == 0 )
      {
         fail( ctx, "Unknown SORT field", name.data );
         return;
      }
   }
   if( !selectColumns( ctx, area, NULL, 0, &columns, "DBSORT" ) )
      return;
   scopeRead( ctx, 3, &scope );
   position = area->state.record;
   entries.width = count;
   collect.entries = &entries;
   collect.block = NULL;
   collect.keys = keys;
   collect.keyCount = count;
   collect.operation = "DBSORT";
   if( !scan( ctx, area, &scope, keysVisit, &collect, "DBSORT" ) )
      return;
   /* Every key column must hold values of one kind, so the sort cannot fail */
   for( i = 0; i < count; ++i )
   {
      for( j = 0; j < entries.count; ++j )
      {
         if( keyKind( &entries.keys[j * count + i] ) == 0 ||
             keyKind( &entries.keys[j * count + i] ) != keyKind( &entries.keys[i] ) )
         {
            fail( ctx, "SORT keys of different types", "DBSORT" );
            return;
         }
      }
   }
   orderMemory.data = ( char * )xgrab( ( entries.count * 2 + 1 ) * sizeof( size_t ) );
   order = ( size_t * )orderMemory.data;
   for( i = 0; i < entries.count; ++i )
      order[i] = i;
   sort.entries = &entries;
   sort.keys = keys;
   sort.count = count;
   mergeSort( &sort, order, order + entries.count, entries.count );
   for( i = 0; i < entries.count; ++i )
      recordsAdd( &records, entries.records[order[i]] );
   if( !copyTo( ctx, area, &columns, &records, position, parc( ctx, 1 ), dbfDefaultDriver(), "DBSORT" ) )
      return;
   retl( ctx, 1 );
}

/* DbCount() (kind 0), DbSum() (kind 1) and DbAverage() (kind 2); the average of no records is 0 */
void dbfBulkTally( CALL_CTX *ctx, int kind )
{
   DBF_TALLY tally
      __attribute__( ( cleanup( tallyDrop ) ) ) = { NULL, { IT_INTEGER, { .integer = 0 } }, 0, tallyNames[kind] };
   DBF_SCOPE   scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   DBF         area = dbfRequireArea( ctx, tally.operation );

   if( area == NULL )
      return;
   if( kind != 0 )
      tally.block = paritem( ctx, 1 );
   scopeRead( ctx, IIF( kind == 0, 1, 2 ), &scope );
   if( !scan( ctx, area, &scope, tallyVisit, &tally, tally.operation ) )
      return;
   if( kind == 0 )
      retnint( ctx, ( int64_t )tally.count );
   else if( kind == 1 )
      ItemReturn( ctx, &tally.sum );
   else
      retnd( ctx, IIF( tally.count == 0, 0.0, ItemGetND( &tally.sum ) / ( double )tally.count ) );
}

/* DbSDF() (sdf 1) and DbDelim() (sdf 0): export to or import from a text file */
void dbfBulkText( CALL_CTX *ctx, int sdf )
{
   const char   *operation = IIF( sdf, "DBSDF", "DBDELIM" );
   DBF_COLUMNS   columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_TEXT      path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   const ITEM *names = paritem( ctx, IIF( sdf, 3, 4 ) );
   DBF           area = dbfRequireArea( ctx, operation );
   DBF_SCOPE     scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   int           quote = '"', separator = ',', done;

   if( area == NULL || !selectColumns( ctx, area, names, 1, &columns, operation ) )
      return;
   if( columns.count == 0 )
   {
      fail( ctx, "Text transfer requires non-memo fields", operation );
      return;
   }
   if( !sdf )
      parseDelimiter( paritem( ctx, 3 ), &quote, &separator );
   scopeRead( ctx, IIF( sdf, 4, 5 ), &scope );
   path.data = fileName( parc( ctx, 2 ), ".txt" );
   if( parl( ctx, 1 ) )
      done = textExport( ctx, area, &columns, &scope, path.data, sdf, quote, separator, operation );
   else
      done = textImport( ctx, area, &columns, names, &scope, path.data, sdf, quote, separator, operation );
   if( done )
      retl( ctx, 1 );
}

void dbfBulkTotal( CALL_CTX *ctx )
{
   DBF_OPENED    output __attribute__( ( cleanup( openedDrop ) ) ) = noOpened();
   DBF_COLUMNS   columns __attribute__( ( cleanup( columnsDrop ) ) ) = { NULL, 0 };
   DBF_TOTAL     total __attribute__( ( cleanup( totalDrop ) ) ) = { .session = NULL };
   ITEM          key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM *names = param( ctx, 3, IT_ARRAY );
   DBF           area = dbfRequireArea( ctx, "DBTOTAL" );
   DBF_SCOPE     scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   uint64_t      position;
   size_t        count, i, j;

   if( area == NULL || !selectColumns( ctx, area, NULL, 1, &columns, "DBTOTAL" ) )
      return;
   total.session = area->session;
   total.columns = &columns;
   total.output = &output;
   total.key = hold( ctx, 2, &key );
   total.groupCount = columns.count;
   total.group = ( ITEM * )xgrab( ( columns.count + 1 ) * sizeof( ITEM ) );
   memset( total.group, 0, ( columns.count + 1 ) * sizeof( ITEM ) );
   total.sums = ( size_t * )xgrab( ( columns.count + 1 ) * sizeof( size_t ) );
   /* Numeric fields named in aFields are summed */
   count = IIF( names != NULL, ( size_t )ArrayLen( names ), 0 );
   for( j = 0; j < columns.count; ++j )
   {
      for( i = 0; i < count && columns.items[j].spec.type == DBF_NUMERIC; ++i )
      {
         const ITEM *item = ArrayGetItemPtr( names, i + 1 );
         DBF_TEXT      name __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };

         if( !dbfString( item ) )
         {
            dbfRaise( ctx, DBF_INVALID_ARGUMENT, "DBTOTAL" );
            return;
         }
         name.data = copyName( item->u.string.data, item->u.string.len );
         if( strcmp( columns.items[j].spec.name, name.data ) == 0 )
         {
            total.sums[total.sumCount++] = j;
            break;
         }
      }
   }
   /* FOR chooses the records of a group; every record of the scope can end a group */
   scopeRead( ctx, 4, &scope );
   total.forBlock = scope.forBlock;
   scope.forBlock = NULL;
   position = area->state.record;
   if( create( ctx, &output, parc( ctx, 1 ), &columns, dbfDefaultDriver(), "DBTOTAL" ) == NULL ||
       !scan( ctx, area, &scope, totalVisit, &total, "DBTOTAL" ) || !totalFlush( ctx, &total ) ||
       !closeOpened( ctx, &output, "DBTOTAL" ) ||
       !goTo( ctx, total.session, area->number, area->identity, position, "DBTOTAL" ) )
      return;
   retl( ctx, 1 );
}

void dbfBulkUpdate( CALL_CTX *ctx )
{
   DBF_ENTRIES          master __attribute__( ( cleanup( entriesDrop ) ) ) = { NULL, NULL, 1, 0, 0 };
   DBF_ENTRIES          detail __attribute__( ( cleanup( entriesDrop ) ) ) = { NULL, NULL, 1, 0, 0 };
   DBF_RECORDS          members __attribute__( ( cleanup( recordsDrop ) ) ) = { NULL, 0, 0 };
   ITEM                 value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM                 heldKey __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM                 heldAction __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM          *action = hold( ctx, 4, &heldAction );
   int                  random = parl( ctx, 3 ), order = 0, matched;
   DBF                  area = dbfRequireArea( ctx, "DBUPDATE" ), other;
   const DBF_SESSION *session;
   DBF_SCOPE            scope __attribute__( ( cleanup( scopeDrop ) ) ) = { .forItem = ITEM_NIL_INIT };
   DBF_KEYS             keys;
   uint32_t             number, otherNumber;
   uint64_t             identity, otherIdentity;
   size_t               current = 0, i;
   DBF_STATUS           status;

   if( area == NULL )
      return;
   session = area->session;
   number = area->number;
   identity = area->identity;
   other = dbfSessionAlias( session, parc( ctx, 1 ) );
   if( other == NULL )
   {
      fail( ctx, "Unknown UPDATE work area", parc( ctx, 1 ) );
      return;
   }
   otherNumber = other->number;
   otherIdentity = other->identity;
   if( random && area->order == NULL )
   {
      fail( ctx, "UPDATE RANDOM requires an active order", "DBUPDATE" );
      return;
   }
   /* Keys of both areas are read first; the actions see the records as they were */
   memset( &scope, 0, sizeof( scope ) );
   keys.entries = &master;
   keys.block = hold( ctx, 2, &heldKey );
   keys.keys = NULL;
   keys.keyCount = 0;
   keys.operation = "DBUPDATE";
   if( !scan( ctx, area, &scope, keysVisit, &keys, "DBUPDATE" ) )
      return;
   other = findArea( session, otherNumber, otherIdentity );
   if( other == NULL )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, "DBUPDATE" );
      return;
   }
   keys.entries = &detail;
   if( !scan( ctx, other, &scope, keysVisit, &keys, "DBUPDATE" ) )
      return;
   if( master.count != 0 && !goTo( ctx, session, number, identity, master.records[0], "DBUPDATE" ) )
      return;
   if( random )
   {
      for( i = 0; i < master.count; ++i )
         recordsAdd( &members, master.records[i] );
      if( members.count != 0 )
         qsort( members.items, members.count, sizeof( *members.items ), recordOrder );
   }
   for( i = 0; i < detail.count; ++i )
   {
      if( !goTo( ctx, session, otherNumber, otherIdentity, detail.records[i], "DBUPDATE" ) )
         return;
      area = findArea( session, number, identity );
      if( area == NULL )
      {
         dbfRaise( ctx, DBF_INVALID_STATE, "DBUPDATE" );
         return;
      }
      if( random )
      {
         status = dbfOrderSeek( area, &detail.keys[i], 0, 0, setDeleted );
         if( status != DBF_OK )
         {
            dbfRaise( ctx, status, "DBUPDATE" );
            return;
         }
         matched = area->state.found && members.count != 0 &&
                   bsearch( &area->state.record, members.items, members.count, sizeof( *members.items ),
                            recordOrder ) != NULL;
      }
      else
      {
         /* Both areas are in key order: the master moves forward to the key of the detail record */
         while( current < master.count )
         {
            if( !compareKeys( ctx, &master.keys[current], &detail.keys[i], &order, "DBUPDATE" ) )
               return;
            if( order >= 0 )
               break;
            ++current;
         }
         if( !goTo( ctx, session, number, identity, IIF( current < master.count, master.records[current], 0 ),
                    "DBUPDATE" ) )
            return;
         matched = current < master.count && order == 0;
      }
      if( matched && dbfEvalAreaBlock( ctx, number, identity, action, &value ) == NULL )
         return;
   }
   area = findArea( session, number, identity );
   status = IIF( area == NULL, DBF_INVALID_STATE, dbfAreaCommit( area ) );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBUPDATE" );
      return;
   }
   retl( ctx, 1 );
}
