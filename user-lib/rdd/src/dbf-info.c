/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-info.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <xdev/dbstruct.ch>
#include <stdio.h>
#include <string.h>

typedef struct
{
   DBF          area;
   uint64_t     record;
   DBF_STATUS   status;
} DBF_INFO_GUARD;

static void restoreRecord( DBF_INFO_GUARD *guard )
{
   if( guard->record != 0 )
   {
      int          error = fsError();
      uint64_t     record = guard->record;
      DBF_STATUS   status;
      guard->record = 0;
      status = dbfAreaGoTo( guard->area, record );
      if( guard->status == DBF_OK )
         guard->status = status;
      else
         fsSetError( error );
   }
}

static void textDrop( DBF_TEXT *text )
{
   dbfTextClear( text );
}

static void setString( ITEM *result, const char *text, size_t length )
{
   ItemPutStringBuffer( result, xstrndup( text, length ), length );
}

DBF_STATUS dbfDriverInfo( const DBF_DRIVER_ENTRY *driver, int selector, ITEM *result )
{
   ITEM   value = ITEM_NIL_INIT;
   int    ntx = strcmp( driver->name, "DBFNTX" ) == 0;
   int    cdx = strcmp( driver->name, "DBFCDX" ) == 0;
   if( driver->operations.create != dbfFileDriver.create )
      return DBF_UNSUPPORTED_OPERATION;
   switch( selector )
   {
      case RDDI_ISDBF:
      case RDDI_CANPUTREC:
      case RDDI_LOCAL:
         value.type = IT_LOGICAL;
         value.u.logical = 1;
         break;
      case RDDI_REMOTE:
      case RDDI_RECORDMAP:
      case RDDI_ENCRYPTION:
      case RDDI_OPTIMIZE:
      case RDDI_FORCEOPT:
      case RDDI_MULTIKEY:
      case RDDI_BLOB_SUPPORT:
      case RDDI_AUTOSHARE:
      case RDDI_STRICTREAD:
      case RDDI_AUTOLOCK:
      case RDDI_DIRTYREAD:
         value.type = IT_LOGICAL;
         value.u.logical = 0;
         break;
      case RDDI_LARGEFILE:
         value.type = IT_LOGICAL;
         value.u.logical = driver->lockScheme == DB_DBFLOCK_HB64;
         break;
      case RDDI_MULTITAG:
         value.type = IT_LOGICAL;
         value.u.logical = ntx || cdx;
         break;
      case RDDI_STRUCTORD:
      case RDDI_AUTOOPEN:
         value.type = IT_LOGICAL;
         value.u.logical = cdx;
         break;
      case RDDI_SORTRECNO:
         value.type = IT_LOGICAL;
         value.u.logical = ntx || cdx;
         break;
      case RDDI_TABLEEXT: setString( result, ".dbf", 4 ); return DBF_OK;
      case RDDI_MEMOEXT:
         /* New xDev 7 tables always get a DBT memo with 64-byte blocks, whatever the driver */
         setString( result, ".dbt", 4 );
         return DBF_OK;
      case RDDI_ORDBAGEXT:
      case RDDI_ORDEREXT:
      case RDDI_ORDSTRUCTEXT:
      {
         const char *extension = IIF( cdx, ".cdx", IIF( ntx, ".ntx", "" ) );
         setString( result, extension, strlen( extension ) );
         return DBF_OK;
      }
      case RDDI_TABLETYPE:
         value.type = IT_INTEGER;
         value.u.integer = DB_DBF_STD;
         break;
      case RDDI_MEMOTYPE:
         value.type = IT_INTEGER;
         value.u.integer = DB_MEMO_DBT;
         break;
      case RDDI_MEMOBLOCKSIZE:
         value.type = IT_INTEGER;
         value.u.integer = 64;
         break;
      case RDDI_MEMOVERSION:
         value.type = IT_INTEGER;
         value.u.integer = DB_MEMOVER_STD;
         break;
      case RDDI_MEMOREADLOCK:
         value.type = IT_LOGICAL;
         value.u.logical = 1;
         break;
      case RDDI_CONNECTION:
         /* Only the local connection 0 exists */
         value.type = IT_INTEGER;
         value.u.integer = 0;
         break;
      case RDDI_SETHEADER:
         value.type = IT_INTEGER;
         value.u.integer = driver->setHeader;
         break;
      case RDDI_MEMOREUSE:
         value.type = IT_LOGICAL;
         value.u.logical = 1;
         break;
      case RDDI_MEMOGCTYPE:
         value.type = IT_INTEGER;
         value.u.integer = 0;
         break;
      case RDDI_LOCKRETRY:
         value.type = IT_INTEGER;
         value.u.integer = driver->lockRetry;
         break;
      case RDDI_AUTOORDER:
         value.type = IT_INTEGER;
         value.u.integer = 0;
         break;
      case RDDI_INDEXPAGESIZE:
         value.type = IT_INTEGER;
         value.u.integer = IIF( cdx, 512, IIF( ntx, 1024, 0 ) );
         break;
      default: return DBF_UNSUPPORTED_OPERATION;
   }
   ItemCopy( result, &value );
   return DBF_OK;
}

DBF_STATUS dbfAreaInfo( DBF area, int selector, ITEM *result )
{
   ITEM value = ITEM_NIL_INIT;

   if( selector == DBI_BOF || selector == DBI_EOF || selector == DBI_FOUND || selector == DBI_POSITIONED )
   {
      DBF_STATUS status = dbfAreaPrepare( area );
      if( status != DBF_OK )
         return status;
   }
   switch( selector )
   {
      case DBI_MEMOPACK:
      {
         DBF_STATUS status = dbfAreaPackMemo( area );
         if( status == DBF_OK )
            ItemClear( result );
         return status;
      }
      case DBI_ISDBF:
      case DBI_CANPUTREC:
         value.type = IT_LOGICAL;
         value.u.logical = 1;
         break;
      case DBI_GETRECSIZE:
         value.type = IT_INTEGER;
         value.u.integer = ( int64_t )area->schema->recordLength;
         break;
      case DBI_TRANSREC:
      case DBI_DIRTYREAD:
      case DBI_RM_SUPPORTED:
         value.type = IT_LOGICAL;
         value.u.logical = 0;
         break;
      case DBI_CHILDCOUNT:
      {
         const DBF_RELATION *relation;
         value.type = IT_INTEGER;
         value.u.integer = 0;
         for( relation = area->relations; relation != NULL; relation = relation->next )
            ++value.u.integer;
         break;
      }
      case DBI_DBFILTER: return dbfAreaFilterText( area, result );
      case DBI_FCOUNT:
         value.type = IT_INTEGER;
         value.u.integer = ( int64_t )area->schema->count;
         break;
      case DBI_BOF:
         value.type = IT_LOGICAL;
         value.u.logical = area->state.bof;
         break;
      case DBI_EOF:
         value.type = IT_LOGICAL;
         value.u.logical = area->state.eof;
         break;
      case DBI_FOUND:
         value.type = IT_LOGICAL;
         value.u.logical = area->state.found;
         break;
      case DBI_POSITIONED:
         value.type = IT_LOGICAL;
         value.u.logical = !area->state.eof;
         break;
      case DBI_ISREADONLY:
         value.type = IT_LOGICAL;
         value.u.logical = area->readOnly;
         break;
      case DBI_SHARED:
         value.type = IT_LOGICAL;
         value.u.logical = area->shared;
         break;
      case DBI_ALIAS: setString( result, area->alias, strlen( area->alias ) ); return DBF_OK;
      case DBI_RDD_VERSION:
      {
         char text[DBF_MAX_DRIVER_NAME + 16];
         int  length = snprintf( text, sizeof( text ), "xDev RDD (%s)", area->driver->name );
         setString( result, text, ( size_t )length );
         return DBF_OK;
      }
      default:
         if( area->driver->operations.info == NULL )
            return DBF_UNSUPPORTED_OPERATION;
         return area->driver->operations.info( area, selector, result );
   }
   ItemCopy( result, &value );
   return DBF_OK;
}

DBF_STATUS dbfFieldInfo( DBF area, size_t ordinal, int selector, ITEM *result )
{
   const DBF_FIELD *field = dbfSchemaField( area->schema, ordinal );
   ITEM               value = ITEM_NIL_INIT;

   if( field == NULL )
      return DBF_INVALID_ARGUMENT;
   switch( selector )
   {
      case DBS_NAME: setString( result, field->name, strlen( field->name ) ); return DBF_OK;
      case DBS_TYPE:
      {
         char type = ( char )field->type;
         setString( result, &type, 1 );
         return DBF_OK;
      }
      case DBS_LEN:
         value.type = IT_INTEGER;
         value.u.integer = field->length;
         break;
      case DBS_DEC:
         value.type = IT_INTEGER;
         value.u.integer = field->decimals;
         break;
      case DBS_ISNULL:
         value.type = IT_LOGICAL;
         value.u.logical = 0;
         break;
      default: return DBF_UNSUPPORTED_OPERATION;
   }
   ItemCopy( result, &value );
   return DBF_OK;
}

static DBF_STATUS rawMemos( DBF area, int includeRecord, ITEM *result )
{
   DBF_TEXT   combined __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   ITEM       memo __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t     i;
   combined.length = includeRecord ? area->schema->recordLength : 0;
   combined.data = ( char * )xgrab( combined.length + 1 );
   if( combined.length != 0 )
      memcpy( combined.data, area->record, combined.length );
   for( i = 0; i < area->schema->count; ++i )
   {
      const DBF_FIELD *field = &area->schema->fields[i];
      DBF_STATUS         status;
      size_t             length;
      if( field->type != DBF_MEMO && field->type != DBF_PICTURE )
         continue;
      status = dbfFieldGetValue( area, i + 1, &memo );
      if( status != DBF_OK )
         return status;
      if( memo.type != IT_STRING || memo.u.string.len == 0 )
         continue;
      length = memo.u.string.len;
      if( length > PTRDIFF_MAX - 1 || combined.length > PTRDIFF_MAX - 1 - length )
         return DBF_TEXT_OVERFLOW;
      combined.data = ( char * )xrealloc( combined.data, combined.length + length + 1 );
      memcpy( combined.data + combined.length, memo.u.string.data, length );
      combined.length += length;
   }
   combined.data[combined.length] = '\0';
   ItemPutStringBuffer( result, combined.data, combined.length );
   combined.data = NULL;
   return DBF_OK;
}

DBF_STATUS dbfRecordInfo( DBF area, uint64_t record, int selector, ITEM *result )
{
   DBF_INFO_GUARD   guard __attribute__( ( cleanup( restoreRecord ) ) ) = { area, 0, DBF_OK };
   ITEM             value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS       status;
   uint64_t         previous;

   if( selector < DBRI_DELETED || selector > DBRI_RAWDATA )
      return DBF_UNSUPPORTED_OPERATION;
   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
      return status;
   previous = area->state.record;
   if( record == 0 )
      record = previous;
   if( record != previous && ( selector == DBRI_DELETED || selector == DBRI_ENCRYPTED || selector == DBRI_RAWRECORD ||
                               selector == DBRI_RAWMEMOS || selector == DBRI_RAWDATA ) )
   {
      status = dbfAreaGoTo( area, record );
      if( status != DBF_OK )
         return status;
      guard.record = previous;
   }
   switch( selector )
   {
      case DBRI_DELETED:
         value.type = IT_LOGICAL;
         value.u.logical = area->state.deleted;
         break;
      case DBRI_LOCKED:
      {
         ITEM locks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         size_t i, count;
         value.type = IT_LOGICAL;
         value.u.logical = !area->shared;
         if( area->shared )
         {
            guard.status = dbfAreaInfo( area, DBI_GETLOCKARRAY, &locks );
            if( guard.status != DBF_OK )
               break;
            count = ( size_t )ArrayLen( &locks );
            for( i = 1; i <= count; ++i )
            {
               if( ( uint64_t )ArrayGetNInt( &locks, i ) == record )
               {
                  value.u.logical = 1;
                  break;
               }
            }
         }
         break;
      }
      case DBRI_RECSIZE:
         value.type = IT_INTEGER;
         value.u.integer = ( int64_t )area->schema->recordLength;
         break;
      case DBRI_RECNO:
         if( record > INT64_MAX )
            guard.status = DBF_INVALID_RECORD;
         else
         {
            value.type = IT_INTEGER;
            value.u.integer = ( int64_t )record;
         }
         break;
      case DBRI_ENCRYPTED:
         value.type = IT_LOGICAL;
         value.u.logical = 0;
         break;
      case DBRI_UPDATED:
         value.type = IT_LOGICAL;
         value.u.logical = record == area->state.record && area->state.dirty;
         break;
      case DBRI_RAWRECORD: setString( &value, area->record, area->schema->recordLength ); break;
      case DBRI_RAWMEMOS:
      case DBRI_RAWDATA: guard.status = rawMemos( area, selector == DBRI_RAWDATA, &value ); break;
   }
   restoreRecord( &guard );
   if( guard.status == DBF_OK )
      ItemCopy( result, &value );
   return guard.status;
}
