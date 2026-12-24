/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-core.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <string.h>

typedef struct
{
   DBF      area;
   uint32_t selected;
} DBF_OPEN_GUARD;

static const char *const statusNames[] = { "Success",
                                             "Invalid argument",
                                             "Invalid DBF schema",
                                             "Duplicate name",
                                             "Invalid UTF-8 text",
                                             "Text exceeds storage limits",
                                             "Work area not found",
                                             "Work area is already in use",
                                             "DBF driver not registered",
                                             "Unsupported driver ABI",
                                             "Invalid work area state",
                                             "Table is read only",
                                             "No current record",
                                             "Invalid record",
                                             "File operation failed",
                                             "Unsupported DBF operation",
                                             "Unsupported DBF format",
                                             "Corrupt DBF file",
                                             "Cannot open DBF file",
                                             "Cannot create DBF file",
                                             "Cannot read DBF file",
                                             "Cannot write DBF file",
                                             "Cannot close DBF file",
                                             "Cannot acquire or release DBF lock",
                                             "Record must be locked before modification",
                                             "Operation requires exclusive access",
                                             "Value does not fit the DBF field",
                                             "Invalid DBF field value",
                                             "DBF file requires recovery after an incomplete write",
                                             "Opening an index requires compiled key and FOR blocks",
                                             "Invalid NTX key value",
                                             "Index order not found",
                                             "Index has text keys in the order of bytes; open the table exclusively to build it again" };

static unsigned char nameUpper( unsigned char value )
{
   return IIF( value >= 'a' && value <= 'z', ( unsigned char )( value - 'a' + 'A' ), value );
}

static size_t checkedNameLength( const char *name )
{
   size_t length = strlen( name );

   while( length != 0 && name[length - 1] == ' ' )
      --length;
   return length;
}

static int nameValid( const char *name, size_t length )
{
   size_t i;

   if( length == 0 )
      return 0;

   for( i = 0; i < length; ++i )
   {
      unsigned char value = nameUpper( ( unsigned char )name[i] );

      if( value != '_' && !( value >= 'A' && value <= 'Z' ) && !( i != 0 && value >= '0' && value <= '9' ) )
         return 0;
   }

   return 1;
}

static int nameEqual( const char *left, const char *right )
{
   size_t length = checkedNameLength( left );
   size_t i;

   if( length != checkedNameLength( right ) )
      return 0;

   for( i = 0; i < length; ++i )
   {
      if( nameUpper( ( unsigned char )left[i] ) != nameUpper( ( unsigned char )right[i] ) )
         return 0;
   }

   return 1;
}

static void nameCopy( char *destination, const char *source, size_t length )
{
   size_t i;

   for( i = 0; i < length; ++i )
      destination[i] = ( char )nameUpper( ( unsigned char )source[i] );

   destination[length] = '\0';
}

static void schemaDrop( DBF_SCHEMA **schema )
{
   dbfSchemaDestroy( *schema );
}

static void recordDrop( DBF_TEXT *record )
{
   dbfTextClear( record );
}

const char *dbfStatusName( DBF_STATUS status )
{
   if( ( unsigned int )status >= sizeof( statusNames ) / sizeof( statusNames[0] ) )
      return "Unknown DBF error";

   return statusNames[status];
}

void dbfRaise( CALL_CTX *ctx, DBF_STATUS status, const char *operation )
{
   ERROR_DEF definition;

   if( status == DBF_OK )
      return;

   definition.severity = 2;

   switch( status )
   {
      case DBF_INVALID_ARGUMENT:
      case DBF_INVALID_SCHEMA: definition.genCode = 1; break;
      case DBF_DUPLICATE_NAME:
      case DBF_AREA_IN_USE: definition.genCode = 16; break;
      case DBF_AREA_NOT_FOUND: definition.genCode = 35; break;
      case DBF_INVALID_TEXT:
      case DBF_INVALID_FIELD_VALUE:
      case DBF_INVALID_INDEX_KEY: definition.genCode = 33; break;
      case DBF_TEXT_OVERFLOW: definition.genCode = 31; break;
      case DBF_FIELD_OVERFLOW: definition.genCode = 34; break;
      case DBF_READ_ONLY: definition.genCode = 39; break;
      case DBF_INVALID_RECORD:
      case DBF_CORRUPT_FILE:
      case DBF_RECOVERY_REQUIRED: definition.genCode = 32; break;
      case DBF_DRIVER_NOT_FOUND:
      case DBF_UNSUPPORTED_DRIVER_ABI:
      case DBF_UNSUPPORTED_OPERATION:
      case DBF_UNSUPPORTED_FORMAT:
      case DBF_INDEX_EXPRESSION_REQUIRED:
      case DBF_INDEX_COLLATION:
      case DBF_ORDER_NOT_FOUND: definition.genCode = 30; break;
      case DBF_OPEN_ERROR: definition.genCode = 21; break;
      case DBF_CREATE_ERROR: definition.genCode = 20; break;
      case DBF_READ_ERROR: definition.genCode = 23; break;
      case DBF_WRITE_ERROR: definition.genCode = 24; break;
      case DBF_CLOSE_ERROR: definition.genCode = 22; break;
      case DBF_LOCK_FAILED: definition.genCode = 41; break;
      case DBF_RECORD_UNLOCKED: definition.genCode = 38; break;
      case DBF_SHARED_OPERATION: definition.genCode = 37; break;
      default: definition.genCode = 0; break;
   }

   definition.subCode = 6000 + ( int )status;
   definition.canSubstitute = 0;
   definition.subSystem = "XDEVDBF";
   definition.description = dbfStatusName( status );
   definition.operation = operation;

   errorRaiseDefinition( ctx->result, &definition, NULL, NULL );
}

DBF_STATUS dbfSchemaCreate( const DBF_FIELD_SPEC *fields, size_t count, DBF_SCHEMA **schema )
{
   DBF_SCHEMA *created __attribute__( ( cleanup( schemaDrop ) ) ) = NULL;
   size_t        length = 1;
   size_t        i, j;

   if( count == 0 || count > ( UINT16_MAX - 34 ) / 32 )
      return DBF_INVALID_SCHEMA;

   created = ( DBF_SCHEMA * )xgrab( sizeof( *created ) + count * sizeof( DBF_FIELD ) );
   created->count = count;

   for( i = 0; i < count; ++i )
   {
      const DBF_FIELD_SPEC   *source = &fields[i];
      DBF_FIELD              *field = &created->fields[i];
      size_t                  nameLength;
      size_t                  fieldLength = IIF( source->type == DBF_LOGICAL, 1, source->length );

      if( source->name == NULL )
         return DBF_INVALID_SCHEMA;

      nameLength = checkedNameLength( source->name );

      if( nameLength > DBF_MAX_FIELD_NAME || !nameValid( source->name, nameLength ) || fieldLength == 0 )
         return DBF_INVALID_SCHEMA;

      switch( source->type )
      {
         case DBF_CHARACTER:
            if( source->length > 254 || source->decimals != 0 )
               return DBF_INVALID_SCHEMA;
            break;
         case DBF_NUMERIC:
            if( source->length > 20 || ( source->decimals != 0 && source->decimals + 2 > source->length ) )
               return DBF_INVALID_SCHEMA;
            break;
         case DBF_DATE:
            if( source->length != 8 || source->decimals != 0 )
               return DBF_INVALID_SCHEMA;
            break;
         case DBF_LOGICAL:
            if( source->decimals != 0 )
               return DBF_INVALID_SCHEMA;
            break;
         case DBF_MEMO:
         case DBF_PICTURE:
            if( ( source->length != 4 && source->length != 10 ) || source->decimals != 0 )
               return DBF_INVALID_SCHEMA;
            break;
         default: return DBF_INVALID_SCHEMA;
      }

      if( length + fieldLength > UINT16_MAX )
         return DBF_INVALID_SCHEMA;

      memset( field, 0, sizeof( *field ) );
      nameCopy( field->name, source->name, nameLength );
      field->type = source->type;
      field->length = ( uint16_t )fieldLength;
      field->decimals = source->decimals;
      field->offset = ( uint32_t )length;
      length += field->length;

      for( j = 0; j < i; ++j )
      {
         if( nameEqual( created->fields[j].name, field->name ) )
            return DBF_DUPLICATE_NAME;
      }
   }

   created->recordLength = length;
   *schema = created;
   created = NULL;

   return DBF_OK;
}

void dbfSchemaDestroy( DBF_SCHEMA *schema )
{
   xfree( schema );
}

size_t dbfSchemaFieldCount( const DBF_SCHEMA *schema )
{
   return schema->count;
}

size_t dbfSchemaRecordLength( const DBF_SCHEMA *schema )
{
   return schema->recordLength;
}

const DBF_FIELD *dbfSchemaField( const DBF_SCHEMA *schema, size_t ordinal )
{
   return IIF( ordinal != 0 && ordinal <= schema->count, &schema->fields[ordinal - 1], NULL );
}

size_t dbfSchemaFindField( const DBF_SCHEMA *schema, const char *name )
{
   size_t i;

   if( name != NULL )
   {
      for( i = 0; i < schema->count; ++i )
      {
         if( nameEqual( schema->fields[i].name, name ) )
            return i + 1;
      }
   }

   return 0;
}

DBF_DRIVER_ENTRY *dbfDriverFind( const DBF_SESSION *session, const char *name )
{
   DBF_DRIVER_ENTRY *driver;

   for( driver = session->drivers; driver != NULL; driver = driver->next )
   {
      if( nameEqual( driver->name, name ) )
         return driver;
   }

   return NULL;
}

static uint32_t freeAreaNumber( const DBF_SESSION *session )
{
   DBF      area;
   uint32_t number = 1;

   for( area = session->areas; area != NULL && area->number == number; area = area->next )
      ++number;

   return IIF( number <= DBF_MAX_AREA, number, 0 );
}

DBF_SESSION *dbfSessionCreate( void )
{
   DBF_SESSION *session = ( DBF_SESSION * )xgrab( sizeof( *session ) );

   memset( session, 0, sizeof( *session ) );
   session->current = 1;

   dbfDriverRegister( session, &dbfFileDriver );
   {
      DBF_DRIVER driver = dbfFileDriver;
      driver.name = "DBFDBT";
      dbfDriverRegister( session, &driver );
      driver.name = "DBFFPT";
      dbfDriverRegister( session, &driver );
      driver.name = "DBFSMT";
      dbfDriverRegister( session, &driver );
      driver.name = "DBFNTX";
      dbfDriverRegister( session, &driver );
      driver.name = "DBFCDX";
      dbfDriverRegister( session, &driver );
   }

   return session;
}

DBF_STATUS dbfDriverRegister( DBF_SESSION *session, const DBF_DRIVER *driver )
{
   DBF_DRIVER_ENTRY *entry;
   size_t              length;

   if( driver->abi != DBF_DRIVER_ABI )
      return DBF_UNSUPPORTED_DRIVER_ABI;

   length = checkedNameLength( driver->name );
   if( length > DBF_MAX_DRIVER_NAME || !nameValid( driver->name, length ) )
      return DBF_INVALID_ARGUMENT;

   if( dbfDriverFind( session, driver->name ) != NULL )
      return DBF_DUPLICATE_NAME;

   entry = ( DBF_DRIVER_ENTRY * )xgrab( sizeof( *entry ) );
   entry->operations = *driver;
   /* HB64 locks lie beyond any data offset, so the table size is not limited by the lock area */
   entry->lockScheme = DB_DBFLOCK_HB64;
   entry->lockRetry = 0;
   entry->setHeader = DB_SETHEADER_FULL;
   nameCopy( entry->name, driver->name, length );
   entry->operations.name = entry->name;
   entry->next = session->drivers;
   session->drivers = entry;

   return DBF_OK;
}

DBF dbfSessionArea( const DBF_SESSION *session, uint32_t number )
{
   DBF area;

   for( area = session->areas; area != NULL && area->number <= number; area = area->next )
   {
      if( area->number == number )
         return area;
   }

   return NULL;
}

DBF dbfSessionAlias( const DBF_SESSION *session, const char *alias )
{
   DBF area;

   if( alias != NULL )
   {
      for( area = session->areas; area != NULL; area = area->next )
      {
         if( nameEqual( area->alias, alias ) )
            return area;
      }
   }

   return NULL;
}

DBF dbfSessionCurrent( const DBF_SESSION *session )
{
   return dbfSessionArea( session, session->current );
}

uint32_t dbfSessionSelected( const DBF_SESSION *session )
{
   return session->current;
}

DBF_STATUS dbfSessionSelect( DBF_SESSION *session, uint32_t number )
{
   if( number > DBF_MAX_AREA )
      return DBF_INVALID_ARGUMENT;

   if( number == 0 )
   {
      number = freeAreaNumber( session );
      if( number == 0 )
         return DBF_AREA_IN_USE;
   }

   session->current = number;

   return DBF_OK;
}

static void driverDispose( void *cargo )
{
   DBF area = ( DBF )cargo;

   area->driver->operations.dispose( area );
}

static void areaDestroy( DBF area )
{
   dbfOrderDispose( area );
   dbfAreaDetachRelations( area );
   dbfAreaClearFilter( area );
   ItemClear( &area->locateFor );

   if( area->driverStarted )
      gcCleanup( driverDispose, area );

   dbfSchemaDestroy( area->schema );
   xfree( area->record );
   xfree( area->scratch );
   xfree( area->alias );
   xfree( area );
}

static void areaDrop( DBF_OPEN_GUARD *guard )
{
   DBF area = guard->area;

   if( area != NULL )
   {
      DBF *position;
      for( position = &area->session->areas; *position != NULL && *position != area; position = &( *position )->next )
      {
      }

      if( *position == area )
         *position = area->next;

      area->session->current = guard->selected;
      areaDestroy( area );
   }
}

static void blankRecord( const DBF_SCHEMA *schema, char *record )
{
   size_t i;

   memset( record, ' ', schema->recordLength );
   for( i = 0; i < schema->count; ++i )
   {
      const DBF_FIELD *field = &schema->fields[i];
      if( ( field->type == DBF_MEMO || field->type == DBF_PICTURE ) && field->length == 4 )
         memset( record + field->offset, 0, 4 );
   }
}

DBF_STATUS dbfAreaDefine( DBF area, const DBF_FIELD_SPEC *fields, size_t count, uint64_t recordCount )
{
   DBF_SCHEMA *schema __attribute__( ( cleanup( schemaDrop ) ) ) = NULL;
   DBF_STATUS    status;

   status = dbfSchemaCreate( fields, count, &schema );
   if( status != DBF_OK )
      return status;

   area->record = ( char * )xgrab( schema->recordLength );
   area->scratch = ( char * )xgrab( schema->recordLength );
   blankRecord( schema, area->record );
   area->schema = schema;
   schema = NULL;
   area->state.recordCount = recordCount;
   area->state.record = recordCount + 1;
   area->state.bof = 1;
   area->state.eof = 1;

   return DBF_OK;
}

DBF_STATUS dbfAreaOpen( DBF_SESSION *session, const DBF_OPEN_OPTIONS *options, DBF *result )
{
   DBF_OPEN_GUARD      guard __attribute__( ( cleanup( areaDrop ) ) ) = { NULL, session->current };
   DBF                 created;
   DBF_DRIVER_ENTRY *driver;
   DBF_OPEN_OPTIONS    resolved;
   DBF_STATUS          status;
   DBF                *position;
   size_t              aliasLength;

   aliasLength = checkedNameLength( options->alias );
   if( !nameValid( options->alias, aliasLength ) )
      return DBF_INVALID_ARGUMENT;

   if( dbfSessionAlias( session, options->alias ) != NULL )
      return DBF_DUPLICATE_NAME;

   resolved = *options;
   if( resolved.driver == NULL )
      resolved.driver = "DBFNTX";

   driver = dbfDriverFind( session, resolved.driver );
   if( driver == NULL )
      return DBF_DRIVER_NOT_FOUND;

   resolved.driver = driver->name;
   if( resolved.area == 0 )
      resolved.area = freeAreaNumber( session );
   if( resolved.area == 0 || dbfSessionArea( session, resolved.area ) != NULL )
      return DBF_AREA_IN_USE;
   if( session->nextIdentity == UINT64_MAX )
      return DBF_INVALID_STATE;

   created = ( DBF )xgrab( sizeof( *created ) );
   memset( created, 0, sizeof( *created ) );
   created->session = session;
   created->driver = driver;
   guard.area = created;
   created->number = resolved.area;
   created->identity = ++session->nextIdentity;
   created->readOnly = resolved.readOnly != 0;
   created->shared = resolved.shared != 0;
   created->lockScheme = driver->lockScheme;
   created->alias = ( char * )xgrab( aliasLength + 1 );
   nameCopy( created->alias, options->alias, aliasLength );
   resolved.alias = created->alias;
   created->driverStarted = 1;

   status = driver->operations.open( created, &resolved );
   if( status != DBF_OK )
      return status;
   if( created->schema == NULL )
      return DBF_INVALID_STATE;
   status = dbfAreaGoTo( created, 1 );
   if( status != DBF_OK )
      return status;

   for( position = &session->areas; *position != NULL && ( *position )->number < created->number;
        position = &( *position )->next )
   {
   }
   created->next = *position;
   *position = created;
   session->current = created->number;
   if( created->structuralIndex )
   {
      status = dbfOrderOpen( created, "", resolved.indexBindings );
      if( status == DBF_OK )
      {
         created->order = NULL;
         status = dbfAreaGoTop( created, 0 );
      }
      if( status != DBF_OK )
         return status;
   }
   else if( resolved.indexBindings != NULL )
      return DBF_INVALID_ARGUMENT;

   *result = created;
   guard.area = NULL;

   return DBF_OK;
}

DBF_STATUS dbfAreaFlush( DBF area )
{
   DBF_STATUS status;

   if( area->indexBusy )
      return DBF_INVALID_STATE;

   if( area->state.dirty )
   {
      DBF_INDEX_LOCK guard __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
      status = dbfOrderLock( area, 1, &guard );
      if( status != DBF_OK )
         return status;

      status = dbfOrderPrepare( area );
      if( status != DBF_OK )
         return status;

      status = area->driver->operations.write( area, area->state.record, area->record, area->schema->recordLength );
      if( status != DBF_OK )
         return status;

      area->state.dirty = 0;
      area->indexNewRecord = 0;
      status = dbfOrderApply( area );

      if( status != DBF_OK )
         return status;
   }
   return DBF_OK;
}

/* Writes the pending record and forces the table, memo and indexes to disk; ordinary writes leave
   durability to the operating system, so this runs only for DbCommit() and on close */
DBF_STATUS dbfAreaCommit( DBF area )
{
   DBF_STATUS status = dbfAreaFlush( area );

   if( status != DBF_OK )
      return status;

   status = area->driver->operations.sync( area );
   if( status != DBF_OK )
      return status;

   return dbfOrderCommit( area );
}

/* The area is always closed and released, also after a failed write; the first error is returned */
DBF_STATUS dbfAreaClose( DBF area )
{
   DBF_SESSION   *session = area->session;
   uint32_t       number = area->number;
   uint64_t       identity = area->identity;
   DBF           *position;
   DBF_STATUS     status, next;

   if( area->indexBusy || area->indexLockDepth != 0 )
      return DBF_INVALID_STATE;

   status = dbfAreaCommit( area );
   next = dbfAreaClearRelations( area );
   if( status == DBF_OK )
      status = next;

   /* A relation block may have closed this area: then it is already closed and released */
   area = dbfSessionArea( session, number );
   if( area == NULL || area->identity != identity )
      return status;
   next = area->driver->operations.close( area );
   if( status == DBF_OK )
      status = next;

   for( position = &session->areas; *position != area; position = &( *position )->next )
   {
   }

   *position = area->next;
   areaDestroy( area );
   return status;
}

void dbfAreaDiscard( DBF area )
{
   DBF *position;

   if( area == NULL )
      return;
   for( position = &area->session->areas; *position != area; position = &( *position )->next )
   {
   }

   *position = area->next;
   areaDestroy( area );
}

DBF_STATUS dbfSessionClose( DBF_SESSION *session )
{
   DBF_DRIVER_ENTRY *driver;
   DBF_STATUS          status = DBF_OK, next;

   while( session->areas != NULL )
   {
      DBF area = session->areas;
      next = dbfAreaClose( area );
      if( status == DBF_OK )
         status = next;
      if( session->areas == area )
         return status;
   }

   while( session->drivers != NULL )
   {
      driver = session->drivers;
      session->drivers = driver->next;
      xfree( driver );
   }
   xfree( session );
   return DBF_OK;
}

DBF_STATUS dbfAreaGoTo( DBF area, uint64_t record )
{
   DBF_STATUS status;

   if( area->indexBusy )
      return DBF_INVALID_STATE;
   if( area->state.dirty )
   {
      status = dbfAreaFlush( area );
      if( status != DBF_OK )
         return status;
   }
   area->pendingRelation = NULL;
   status = dbfAreaRecordCount( area, &area->state.recordCount );
   if( status != DBF_OK )
      return status;
   if( record == 0 || record > area->state.recordCount )
   {
      blankRecord( area->schema, area->record );
      area->state.record = area->state.recordCount + 1;
      area->state.bof = 1;
      area->state.eof = 1;
      area->state.found = 0;
      area->state.deleted = 0;
      dbfOrderCursorClear( area );
      return dbfAreaMarkChildren( area );
   }

   status = area->driver->operations.read( area, record, area->scratch, area->schema->recordLength );
   if( status != DBF_OK )
      return status;
   if( area->scratch[0] != ' ' && area->scratch[0] != '*' )
      return DBF_INVALID_RECORD;
   memcpy( area->record, area->scratch, area->schema->recordLength );
   area->state.record = record;
   area->state.bof = 0;
   area->state.eof = 0;
   area->state.found = 0;
   area->state.deleted = area->record[0] == '*';
   dbfOrderCursorClear( area );
   return dbfAreaMarkChildren( area );
}

DBF_STATUS dbfAreaAppend( DBF area )
{
   DBF_STATUS   status;
   uint64_t     record = 0;

   if( area->indexBusy )
      return DBF_INVALID_STATE;
   if( area->readOnly )
      return DBF_READ_ONLY;
   if( area->state.recordCount == UINT64_MAX - 1 )
      return DBF_INVALID_RECORD;
   area->pendingRelation = NULL;
   if( area->state.dirty )
   {
      status = dbfAreaFlush( area );
      if( status != DBF_OK )
         return status;
   }
   blankRecord( area->schema, area->scratch );
   status = area->driver->operations.append( area, area->scratch, area->schema->recordLength, &record );
   if( status != DBF_OK )
      return status;
   if( record <= area->state.recordCount || record == UINT64_MAX )
      return DBF_INVALID_RECORD;

   memcpy( area->record, area->scratch, area->schema->recordLength );
   area->state.recordCount = record;
   area->state.record = record;
   area->state.bof = 0;
   area->state.eof = 0;
   area->state.found = 0;
   area->state.deleted = 0;
   area->state.dirty = area->indexes != NULL;
   area->indexNewRecord = area->indexes != NULL;
   dbfOrderCursorClear( area );
   return dbfAreaMarkChildren( area );
}

DBF_STATUS dbfAreaDelete( DBF area, int deleted )
{
   char         marker;
   DBF_STATUS   status = dbfCheckWrite( area );

   if( status != DBF_OK )
      return status;
   marker = IIF( deleted, '*', ' ' );
   if( area->record[0] != marker )
   {
      area->record[0] = marker;
      area->state.deleted = deleted != 0;
      area->state.dirty = 1;
   }
   return DBF_OK;
}

uint32_t dbfAreaNumber( DBF area )
{
   return area->number;
}

const char *dbfAreaAlias( DBF area )
{
   return area->alias;
}

const DBF_STATE *dbfAreaState( DBF area )
{
   return &area->state;
}

const DBF_SCHEMA *dbfAreaSchema( DBF area )
{
   return area->schema;
}

void *dbfAreaStorage( DBF area )
{
   return area->storage;
}

void dbfAreaSetStorage( DBF area, void *storage )
{
   area->storage = storage;
}

DBF_STATUS dbfFieldGetText( DBF area, size_t ordinal, DBF_TEXT *result )
{
   const DBF_FIELD *field;
   DBF_TEXT           text __attribute__( ( cleanup( recordDrop ) ) ) = { NULL, 0 };
   DBF_STATUS         status = dbfAreaPrepare( area );

   if( status != DBF_OK )
      return status;
   field = dbfSchemaField( area->schema, ordinal );
   if( field == NULL || ( field->type != DBF_CHARACTER && field->type != DBF_MEMO ) )
      return DBF_INVALID_ARGUMENT;
   if( field->type == DBF_MEMO )
   {
      int binary;
      status = dbfFieldReadMemo( area, field, &text, &binary );
      if( status != DBF_OK )
         return status;
      if( binary )
         return DBF_INVALID_FIELD_VALUE;
      dbfTextClear( result );
      *result = text;
      text.data = NULL;
      return DBF_OK;
   }
   return dbfTextCopy( area->record + field->offset, field->length, result );
}

DBF_STATUS dbfFieldPutText( DBF area, size_t ordinal, const char *text, size_t length )
{
   DBF_TEXT           encoded __attribute__( ( cleanup( recordDrop ) ) ) = { NULL, 0 };
   const DBF_FIELD *field;
   DBF_STATUS         status = dbfAreaPrepare( area );
   size_t             stored;
   char              *destination;

   if( status != DBF_OK )
      return status;
   field = dbfSchemaField( area->schema, ordinal );
   if( field == NULL || ( field->type != DBF_CHARACTER && field->type != DBF_MEMO ) )
      return DBF_INVALID_ARGUMENT;
   if( field->type == DBF_MEMO )
      return dbfFieldWriteMemo( area, field, text, length );
   status = dbfCheckWrite( area );
   if( status != DBF_OK )
      return status;
   status = dbfTextCopy( text, length, &encoded );
   if( status != DBF_OK )
      return status;

   stored = dbfTextFit( encoded.data, encoded.length, field->length );
   destination = area->record + field->offset;
   memcpy( destination, encoded.data, stored );
   memset( destination + stored, ' ', field->length - stored );
   area->state.dirty = 1;
   return DBF_OK;
}
