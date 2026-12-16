/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-operations.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>

DBF_STATUS dbfTableCreate( DBF_SESSION *session, const DBF_CREATE_OPTIONS *options, const DBF_SCHEMA *schema )
{
   DBF_CREATE_OPTIONS resolved;
   DBF_DRIVER_ENTRY    *driver;

   resolved = *options;
   if( resolved.driver == NULL )
      resolved.driver = "DBFNTX";
   driver = dbfDriverFind( session, resolved.driver );
   if( driver == NULL )
      return DBF_DRIVER_NOT_FOUND;
   if( driver->operations.create == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   resolved.driver = driver->name;
   return driver->operations.create( &resolved, schema );
}

void dbfSessionDiscard( DBF_SESSION *session )
{
   DBF_DRIVER_ENTRY *driver;

   if( session == NULL )
      return;
   while( session->areas != NULL )
      dbfAreaDiscard( session->areas );
   while( session->drivers != NULL )
   {
      driver = session->drivers;
      session->drivers = driver->next;
      xfree( driver );
   }
   xfree( session );
}

DBF_STATUS dbfCheckWrite( DBF area )
{
   if( area->indexBusy )
      return DBF_INVALID_STATE;
   DBF_STATUS status = dbfAreaPrepare( area );
   if( status != DBF_OK )
      return status;
   if( area->readOnly )
      return DBF_READ_ONLY;
   if( area->state.eof )
      return DBF_NO_RECORD;
   return area->driver->operations.checkWrite( area, area->state.record );
}

DBF_STATUS dbfAreaRecordCount( DBF area, uint64_t *count )
{
   uint64_t     refreshed;
   DBF_STATUS   status;

   status = area->driver->operations.recordCount( area, &refreshed );
   if( status == DBF_OK )
   {
      area->state.recordCount = refreshed;
      if( area->state.eof )
         area->state.record = refreshed + 1;
      *count = refreshed;
   }
   return status;
}

DBF_STATUS dbfAreaLock( DBF area, uint64_t record )
{
   DBF_STATUS status = dbfAreaPrepare( area );

   if( status != DBF_OK )
      return status;
   if( area->driver->operations.lock == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   if( area->state.dirty )
   {
      status = dbfAreaFlush( area );
      if( status != DBF_OK )
         return status;
   }
   status = area->driver->operations.lock( area, record );
   if( status == DBF_OK && !area->state.eof && ( record == 0 || record == area->state.record ) )
      status = dbfAreaGoTo( area, area->state.record );
   return status;
}

DBF_STATUS dbfAreaUnlock( DBF area, uint64_t record )
{
   DBF_STATUS status;

   if( area->driver->operations.unlock == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   return area->driver->operations.unlock( area, record );
}

DBF_STATUS dbfAreaIsLocked( DBF area, uint64_t record, int *locked )
{
   if( area->driver->operations.isLocked == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   return area->driver->operations.isLocked( area, record, locked );
}

static DBF_STATUS reorganize( DBF area, int pack )
{
   DBF_STATUS status;
   DBF_STATUS ( *operation )( DBF ) = pack ? area->driver->operations.pack : area->driver->operations.zap;

   if( area->readOnly )
      return DBF_READ_ONLY;
   if( area->shared )
      return DBF_SHARED_OPERATION;
   if( operation == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   status = operation( area );
   if( status != DBF_OK )
      return status;
   if( area->indexes != NULL )
      return dbfOrderRebuild( area );
   return dbfAreaGoTo( area, 1 );
}

DBF_STATUS dbfAreaPack( DBF area )
{
   return reorganize( area, 1 );
}

DBF_STATUS dbfAreaPackMemo( DBF area )
{
   ITEM         result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status;
   if( area->readOnly )
      return DBF_READ_ONLY;
   if( area->shared )
      return DBF_SHARED_OPERATION;
   if( area->driver->operations.info == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   status = dbfAreaPrepare( area );
   if( status == DBF_OK )
      status = dbfAreaFlush( area );
   if( status == DBF_OK )
      status = area->driver->operations.info( area, DBI_MEMOPACK, &result );
   return status;
}

DBF_STATUS dbfAreaZap( DBF area )
{
   return reorganize( area, 0 );
}
