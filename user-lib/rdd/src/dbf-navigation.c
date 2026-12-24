/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-navigation.c
 *
 */

#include "dbf-internal.h"

static DBF_STATUS boundary( DBF area, int bottom, int skipDeleted )
{
   uint64_t     count, record;
   DBF_STATUS   status;

   if( area->order != NULL && area->pendingRelation != NULL && area->pendingRelation->scoped )
   {
      status = dbfAreaPrepare( area );
      if( status != DBF_OK )
         return status;
   }
   if( area->order != NULL )
      return dbfOrderBoundary( area, bottom, skipDeleted );
   status = dbfAreaRecordCount( area, &count );
   if( status != DBF_OK )
      return status;
   record = IIF( bottom, count, 1 );
   while( record != 0 && record <= count )
   {
      int accepted;
      status = dbfAreaGoTo( area, record );
      if( status != DBF_OK )
         return status;
      status = dbfAreaAccept( area, skipDeleted, &accepted );
      if( status != DBF_OK )
         return status;
      if( accepted )
         return DBF_OK;
      if( bottom )
         --record;
      else
         ++record;
   }
   return dbfAreaGoTo( area, 0 );
}

DBF_STATUS dbfAreaGoTop( DBF area, int skipDeleted )
{
   return boundary( area, 0, skipDeleted );
}

DBF_STATUS dbfAreaGoBottom( DBF area, int skipDeleted )
{
   return boundary( area, 1, skipDeleted );
}

DBF_STATUS dbfAreaSkip( DBF area, int64_t records, int skipDeleted )
{
   uint64_t     count, remaining, record;
   int          forward = records > 0;
   int          wasBof, wasEof;
   DBF_STATUS   status;

   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
      return status;
   wasBof = area->state.bof;
   wasEof = area->state.eof;
   status = dbfAreaRecordCount( area, &count );
   if( status != DBF_OK )
      return status;
   if( records == 0 )
   {
      status = dbfAreaGoTo( area, IIF( wasEof, count + 1, area->state.record ) );
      if( status == DBF_OK )
      {
         area->state.bof = wasBof;
         area->state.eof = wasEof;
      }
      return status;
   }
   if( area->order != NULL )
      return dbfOrderSkip( area, records, skipDeleted );
   if( count == 0 )
   {
      status = dbfAreaGoTo( area, 0 );
      if( status == DBF_OK )
      {
         if( forward )
            area->state.bof = 0;
         else
            area->state.eof = 0;
      }
      return status;
   }
   if( forward && wasEof )
   {
      area->state.bof = 0;
      return DBF_OK;
   }
   record = IIF( wasEof, count + 1, area->state.record );
   remaining = IIF( forward, ( uint64_t )records, ( uint64_t )( -( records + 1 ) ) + 1 );
   while( remaining != 0 )
   {
      int accepted;
      if( forward )
         ++record;
      else if( record != 0 )
         --record;
      if( record == 0 )
      {
         status = dbfAreaGoTop( area, skipDeleted );
         if( status == DBF_OK )
         {
            area->state.bof = 1;
            area->state.eof = 0;
         }
         return status;
      }
      if( record > count )
      {
         status = dbfAreaGoTo( area, count + 1 );
         if( status == DBF_OK )
            area->state.bof = 0;
         return status;
      }
      status = dbfAreaGoTo( area, record );
      if( status != DBF_OK )
         return status;
      status = dbfAreaAccept( area, skipDeleted, &accepted );
      if( status != DBF_OK )
         return status;
      if( accepted )
         --remaining;
   }
   return DBF_OK;
}
