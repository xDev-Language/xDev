/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-api.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <xdev/dbstruct.ch>
#include <xdev/rddsys.ch>
#include <stdio.h>
#include <string.h>

// Fill arrays with the structure of the current database file
// AFields( [aFieldNames], [aTypes], [aWidths], [aDecimals] ) --> nFields
FUNC( AFIELDS )
{
   DBF    area;
   size_t i, count;
   int    argument, supplied = 0;

   area = dbfCurrent();
   if( area == NULL )
   {
      retni( ctx, 0 );
      return;
   }

   count = area->schema->count;
   for( argument = 1; argument <= 4; ++argument )
   {
      const ITEM *array = param( ctx, argument, IT_ARRAY );
      if( array != NULL )
      {
         size_t length = ( size_t )ArrayLen( array );
         supplied = 1;
         if( length < count )
            count = length;
      }
   }

   if( !supplied )
      count = 0;

   for( argument = 1; argument <= 4; ++argument )
   {
      ITEM *array = ( ITEM * )param( ctx, argument, IT_ARRAY );
      size_t  available = IIF( array != NULL, count, 0 );
      for( i = 0; i < available; ++i )
      {
         const DBF_FIELD *field = &area->schema->fields[i];
         char               type = ( char )field->type;
         switch( argument )
         {
            case 1: ArraySetC( array, i + 1, field->name ); break;
            case 2: ArraySetCL( array, i + 1, &type, 1 ); break;
            case 3: ArraySetNI( array, i + 1, field->length ); break;
            case 4: ArraySetNI( array, i + 1, field->decimals ); break;
         }
      }
   }

   retns( ctx, ( ptrdiff_t )count );
}

// Return a specified work area alias
// Alias( [nWorkArea] ) --> cAlias
FUNC( ALIAS )
{
   int64_t number;
   DBF     area;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ), "ALIAS" );
   area = dbfNamedArea( ctx, 1, 1 );
   retc( ctx, IIF( area != NULL, area->alias, "" ) );
}

// Export the contents of a BLOB pointer to a file
// BLOBDIRECTEXPORT( nPointer, cTargetFile, [nMode] ) --> lSuccess
FUNC( BLOBDIRECTEXPORT )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBDIRECTEXPORT" );
}

// Retrieve data from a BLOB file without referencing a field
// BLOBDIRECTGET( nPointer, [nStart], [nCount] ) --> expBLOB
FUNC( BLOBDIRECTGET )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBDIRECTGET" );
}

// Import a file into a BLOB file and return pointer to the data
// BLOBDIRECTIMPORT( nOldPointer, cSourceFile ) --> nNewPointer
FUNC( BLOBDIRECTIMPORT )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBDIRECTIMPORT" );
}

// Put data in a BLOB file without referencing a specific field
// BLOBDIRECTPUT( nOldPointer, uBLOB ) --> nNewPointer
FUNC( BLOBDIRECTPUT )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBDIRECTPUT" );
}

// Copy the contents of a memo field number to a BLOB file
// BLOBEXPORT( nFieldPos, cTargetFile, [nMode] ) --> lSuccess
FUNC( BLOBEXPORT )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBEXPORT" );
}

// Get the contents of a BLOB, identified by memo field number
// BLOBGET( nFieldPos, [nStart], [nCount] ) --> uBLOB
FUNC( BLOBGET )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBGET" );
}

// Read the contents of a BLOB file into a memo field
// BLOBIMPORT( nFieldPos, cSourceFile ) --> lSuccess
FUNC( BLOBIMPORT )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBIMPORT" );
}

// Delete the root area of a BLOB file
// BlobRootDelete( ) --> lSuccess
FUNC( BLOBROOTDELETE )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBROOTDELETE" );
}

// Retrieve the data from the root area of a BLOB file
// BLOBROOTGET( ) --> uBLOB
FUNC( BLOBROOTGET )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBROOTGET" );
}

// Obtain a lock on the root area of a BLOB file
// BLOBROOTLOCK( ) --> lSuccess
FUNC( BLOBROOTLOCK )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBROOTLOCK" );
}

// Store data in the root area of a BLOB file
// BLOBROOTPUT( uBLOB ) --> lSuccess
FUNC( BLOBROOTPUT )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBROOTPUT" );
}

// Release the lock on a BLOB file's root area
// BLOBROOTUNLOCK( ) --> NIL
FUNC( BLOBROOTUNLOCK )
{
   errorRaiseNamed( ctx->result, 1900, "BLOBROOTUNLOCK" );
}

// Determine when beginning of file is encountered
// Bof( ) --> lBoundary
FUNC( BOF )
{
   DBF area = dbfCursorArea( ctx, "BOF" );
   retl( ctx, area == NULL || area->state.bof );
}

// Append a new record to the database open in the current work area
// dbAppend( [lReleaseRecLocks] ) --> NIL
FUNC( DBAPPEND )
{
   DBF          area;
   DBF_STATUS   status;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DBAPPEND" );
   area = dbfRequireArea( ctx, "DBAPPEND" );
   if( area == NULL )
      return;
   dbfNetErrorSet( 0 );
   if( area->readOnly )
   {
      dbfRaise( ctx, DBF_READ_ONLY, "DBAPPEND" );
      return;
   }
   status = IIF( parldef( ctx, 1, 1 ), dbfAreaUnlock( area, 0 ), DBF_OK );
   if( status == DBF_OK )
      status = dbfAreaAppend( area );
   if( dbfContention( status ) )
      dbfNetErrorSet( 1 );
   else if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBAPPEND" );
      return;
   }

   retl( ctx, status == DBF_OK );
}

// Append records from a database file to the current work area
// DbAppendFrom( cFile, [aFields], [bFor], [bWhile], [nNext], [nRecord], [lRest], [cRDD] ) --> lSuccess
FUNC( DBAPPENDFROM )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBAPPENDFROM" );
   ARGCHECK( ctx, dbfNameList( ctx, 2 ), "DBAPPENDFROM" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 3 ), "DBAPPENDFROM" );
   ARGCHECK( ctx, dbfOptional( ctx, 8 ) || dbfString( paritem( ctx, 8 ) ), "DBAPPENDFROM" );
   dbfBulkAppendFrom( ctx );
}

// Return the average of an expression over the records in a scope
// DbAverage( bExpression, [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> nAverage
FUNC( DBAVERAGE )
{
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ), "DBAVERAGE" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 2 ), "DBAVERAGE" );
   dbfBulkTally( ctx, 2 );
}

// Clear a filter condition
// dbClearFilter( ) --> NIL
FUNC( DBCLEARFILTER )
{
   DBF area = dbfRequireArea( ctx, "DBCLEARFILTER" );
   if( area == NULL )
      return;
   dbfAreaClearFilter( area );

   ret( ctx );
}

// Close all indexes for the current work area
// dbClearIndex( ) --> NIL
FUNC( DBCLEARINDEX )
{
   dbfClearIndexes( ctx, "DBCLEARINDEX" );
}

// Clear active relations
// dbClearRelation( ) --> NIL
FUNC( DBCLEARRELATION )
{
   DBF area = dbfCurrent();
   if( area != NULL )
      dbfRaise( ctx, dbfAreaClearRelations( area ), "DBCLEARRELATION" );

   ret( ctx );
}

// Close all occupied work areas
// dbCloseAll( ) --> NIL
FUNC( DBCLOSEALL )
{
   dbfRaise( ctx, dbfCloseAreas( 1 ), "DBCLOSEALL" );
   dbfSessionSelect( dbfRuntimeSession(), 1 );

   ret( ctx );
}

// Close a work area
// dbCloseArea( ) --> NIL
FUNC( DBCLOSEAREA )
{
   DBF area = dbfCurrent();

   if( area != NULL )
      dbfRaise( ctx, dbfAreaClose( area ), "DBCLOSEAREA" );
   ret( ctx );
}

// Flush pending updates
// dbCommit( ) --> NIL
FUNC( DBCOMMIT )
{
   DBF area = dbfRequireArea( ctx, "DBCOMMIT" );

   if( area == NULL )
      return;
   dbfRaise( ctx, dbfAreaCommit( area ), "DBCOMMIT" );

   ret( ctx );
}

// Flush pending updates in all work areas
// dbCommitAll( ) --> NIL
FUNC( DBCOMMITALL )
{
   DBF_STATUS   status = DBF_OK, next;
   DBF          area;

   for( area = dbfRuntimeSession()->areas; area != NULL; area = area->next )
   {
      next = dbfAreaCommit( area );
      if( status == DBF_OK )
         status = next;
   }

   dbfRaise( ctx, status, "DBCOMMITALL" );

   ret( ctx );
}

// Resume a pending LOCATE
// DbContinue( ) --> NIL
FUNC( DBCONTINUE )
{
   dbfLocate( ctx, 1 );
}

// Copy records of the current work area to a new database file
// DbCopy( cFile, [aFields], [bFor], [bWhile], [nNext], [nRecord], [lRest], [cRDD] ) --> lSuccess
FUNC( DBCOPY )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBCOPY" );
   ARGCHECK( ctx, dbfNameList( ctx, 2 ), "DBCOPY" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 3 ), "DBCOPY" );
   ARGCHECK( ctx, dbfOptional( ctx, 8 ) || dbfString( paritem( ctx, 8 ) ), "DBCOPY" );

   dbfBulkCopy( ctx );
}

// Create an empty database file with the structure of the current work area
// DbCopyStruct( cFile, [aFields] ) --> lSuccess
FUNC( DBCOPYSTRUCT )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBCOPYSTRUCT" );
   ARGCHECK( ctx, dbfNameList( ctx, 2 ), "DBCOPYSTRUCT" );

   dbfBulkCopyStruct( ctx );
}

// Copy the structure of the current work area to an extended structure file
// DbCopyXStruct( cFile ) --> lSuccess
FUNC( DBCOPYXSTRUCT )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBCOPYXSTRUCT" );

   dbfBulkCopyXStruct( ctx );
}

// Return the number of records in a scope
// DbCount( [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> nCount
FUNC( DBCOUNT )
{
   ARGCHECK( ctx, dbfScopeArgs( ctx, 1 ), "DBCOUNT" );
   dbfBulkTally( ctx, 0 );
}

// Create a database file from a database structure array
// dbCreate( cDatabase, aStruct, [cDriver], [lNewArea], [cAlias], [xDelimiter], [nConnection] ) --> NIL
FUNC( DBCREATE )
{
   int64_t connection = 0;

   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBCREATE" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 2 ), "DBCREATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || dbfString( paritem( ctx, 3 ) ), "DBCREATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "DBCREATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 5 ) || dbfString( paritem( ctx, 5 ) ), "DBCREATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 6 ), "DBCREATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 7 ) || ( dbfInteger( paritem( ctx, 7 ), &connection ) && connection == 0 ),
             "DBCREATE" );

   dbfCreateTable( ctx, parc( ctx, 1 ), paritem( ctx, 2 ), parc( ctx, 3 ),
                   IIF( ARG_ISLOG( ctx, 4 ), parl( ctx, 4 ), -1 ), parc( ctx, 5 ), "DBCREATE" );
}

// Create a database file from an extended structure file
// DbCreateFrom( cFile, cFrom, [cRDD], [lNew], [cAlias] ) --> lSuccess
FUNC( DBCREATEFROM )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBCREATEFROM" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ) && parclen( ctx, 2 ) != 0, "DBCREATEFROM" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || dbfString( paritem( ctx, 3 ) ), "DBCREATEFROM" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "DBCREATEFROM" );
   ARGCHECK( ctx, dbfOptional( ctx, 5 ) || dbfString( paritem( ctx, 5 ) ), "DBCREATEFROM" );

   dbfBulkCreateFrom( ctx );
}

// Create an index file
// dbCreateIndex( cIndexName, cKeyExpr, bKeyExpr, [lUnique] ) --> NIL
FUNC( DBCREATEINDEX )
{
   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "DBCREATEINDEX" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ), "DBCREATEINDEX" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 3 ), "DBCREATEINDEX" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "DBCREATEINDEX" );

   dbfCreateIndex( ctx, 0, "DBCREATEINDEX" );
}

// Mark a record for deletion
// dbDelete( ) --> NIL
FUNC( DBDELETE )
{
   dbfDeleted( ctx, 1, "DBDELETE" );
}

// Export records to, or import them from, a delimited text file
// DbDelim( lExport, cFile, [cDelimiter], [aFields], [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> lSuccess
FUNC( DBDELIM )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "DBDELIM" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ) && parclen( ctx, 2 ) != 0, "DBDELIM" );
   ARGCHECK( ctx,
             dbfOptional( ctx, 3 ) || dbfString( paritem( ctx, 3 ) ) ||
                  ( ARG_ISARRAY( ctx, 3 ) && ArrayLen( paritem( ctx, 3 ) ) >= 2 ),
             "DBDELIM" );
   ARGCHECK( ctx, dbfNameList( ctx, 4 ), "DBDELIM" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 5 ), "DBDELIM" );

   dbfBulkText( ctx, 0 );
}

// Evaluate a code block for each record matching a scope and condition
// dbEval( bBlock, [bForCondition], [bWhileCondition], [nNextRecords], [nRecord], [lRest] ) --> NIL
FUNC( DBEVAL )
{
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ), "DBEVAL" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 2 ), "DBEVAL" );

   dbfBulkEval( ctx );
}

// Return the alias of the current work area
// Dbf( ) --> cAlias
FUNC_ALIAS( DBF, XDEV_DBF_ALIAS )
{
   DBF area = dbfCurrent();

   retc( ctx, IIF( area != NULL, area->alias, "" ) );
}

// Export the current work area to CSV: UTF-8 with BOM, ";" separator, header row with field names
// DbExportCsv( cFile, [aFields], [bFor] ) --> nRecords
FUNC( DBEXPORTCSV )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBEXPORTCSV" );
   ARGCHECK( ctx, dbfNameList( ctx, 2 ), "DBEXPORTCSV" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || ARG_ISBLOCK( ctx, 3 ), "DBEXPORTCSV" );

   dbfBulkExportCsv( ctx );
}

// Initialize the database runtime for the DBFCDX driver entry point
// dbfCdx( ) --> NIL
FUNC( DBFCDX )
{
   dbfRuntimeSession();

   ret( ctx );
}

// Initialize the database runtime for the DBFDBT driver entry point
// dbfDbt( ) --> NIL
FUNC( DBFDBT )
{
   dbfRuntimeSession();

   ret( ctx );
}

// Initialize the database runtime for the DBFFPT driver entry point
// dbfFpt( ) --> NIL
FUNC( DBFFPT )
{
   dbfRuntimeSession();

   ret( ctx );
}

// Return and optionally change information about a field
// dbFieldInfo( nInfoType, nFieldPos, [expNewSetting] ) --> uCurrentSetting
FUNC( DBFIELDINFO )
{
   int64_t selector, ordinal;
   DBF     area;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &selector ) && selector >= INT32_MIN && selector <= INT32_MAX,
             "DBFIELDINFO" );
   ARGCHECK( ctx, dbfInteger( paritem( ctx, 2 ), &ordinal ) && ordinal > 0 && ordinal <= UINT16_MAX,
             "DBFIELDINFO" );

   area = dbfRequireArea( ctx, "DBFIELDINFO" );
   if( area == NULL )
      return;

   if( !dbfOptional( ctx, 3 ) )
   {
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "DBFIELDINFO" );
      return;
   }

   dbfRaise( ctx, dbfFieldInfo( area, ( size_t )ordinal, ( int )selector, ctx->result ), "DBFIELDINFO" );
}

// Insert the contents of a field into a file
// dbFileGet( nFieldPos, cTargetFile, nMode ) --> lSuccess
FUNC( DBFILEGET )
{
   int64_t ordinal, mode = 0;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &ordinal ) && ordinal > 0 && ordinal <= UINT16_MAX,
             "DBFILEGET" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ) && parclen( ctx, 2 ) != 0, "DBFILEGET" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || dbfInteger( paritem( ctx, 3 ), &mode ), "DBFILEGET" );

   if( mode < 0 || mode > 1 )
   {
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "DBFILEGET" );
      return;
   }

   dbfFieldFile( ctx, 0, ordinal, mode, "DBFILEGET" );
}

// Insert the contents of a file into a field
// dbFilePut( nFieldPos, cSourceFile ) --> lSuccess
FUNC( DBFILEPUT )
{
   int64_t ordinal, mode = 0;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &ordinal ) && ordinal > 0 && ordinal <= UINT16_MAX,
             "DBFILEPUT" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ) && parclen( ctx, 2 ) != 0, "DBFILEPUT" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || dbfInteger( paritem( ctx, 3 ), &mode ), "DBFILEPUT" );

   if( mode != 0 )
   {
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "DBFILEPUT" );
      return;
   }

   dbfFieldFile( ctx, 1, ordinal, mode, "DBFILEPUT" );
}

// Return the current filter expression as a character string
// dbFilter( ) --> cFilter
FUNC( DBFILTER )
{
   DBF area = dbfCurrent();

   if( area == NULL )
      retc( ctx, "" );
   else
      dbfRaise( ctx, dbfAreaFilterText( area, ctx->result ), "DBFILTER" );
}

// Initialize the database runtime for the DBFNTX driver entry point
// dbfNtx( ) --> NIL
FUNC( DBFNTX )
{
   dbfRuntimeSession();

   ret( ctx );
}

// Initialize the database runtime for the DBFSMT driver entry point
// dbfSmt( ) --> NIL
FUNC( DBFSMT )
{
   dbfRuntimeSession();

   ret( ctx );
}

// Move to the last logical record
// dbGoBottom( ) --> NIL
FUNC( DBGOBOTTOM )
{
   DBF area = dbfRequireArea( ctx, "DBGOBOTTOM" );

   if( area == NULL )
      return;
   dbfRaise( ctx, dbfAreaGoBottom( area, setDeleted ), "DBGOBOTTOM" );

   ret( ctx );
}

// Position record pointer to a specific identity
// dbGoTo( xIdentity ) --> NIL
FUNC( DBGOTO )
{
   int64_t record;
   DBF     area;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &record ), "DBGOTO" );
   area = dbfRequireArea( ctx, "DBGOTO" );
   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaGoTo( area, IIF( record > 0, ( uint64_t )record, 0 ) ), "DBGOTO" );

   ret( ctx );
}

// Move to the first logical record
// dbGoTop( ) --> NIL
FUNC( DBGOTOP )
{
   DBF area = dbfRequireArea( ctx, "DBGOTOP" );

   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaGoTop( area, setDeleted ), "DBGOTOP" );
   ret( ctx );
}

// Import CSV into the current work area; columns are matched to fields by header names
// DbImportCsv( cFile ) --> nRecords
FUNC( DBIMPORTCSV )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBIMPORTCSV" );

   dbfBulkImportCsv( ctx );
}

// Return and optionally change information about a database file opened in a work area
// dbInfo( nInfoType, [expNewSetting] ) --> uCurrentSetting
FUNC( DBINFO )
{
   int64_t selector;
   DBF     area;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &selector ) && selector >= INT32_MIN && selector <= INT32_MAX,
             "DBINFO" );
   area = dbfRequireArea( ctx, "DBINFO" );

   if( area == NULL )
      return;

   if( selector == DBI_SCOPEDRELATION )
   {
      DBF_RELATION *relation = area->relations;
      int64_t         ordinal = 0;
      ARGCHECK( ctx, dbfOptional( ctx, 2 ) || dbfInteger( paritem( ctx, 2 ), &ordinal ), "DBINFO" );
      while( relation != NULL && ordinal > 1 )
      {
         --ordinal;
         relation = relation->next;
      }
      retl( ctx, ordinal == 1 && relation != NULL && relation->scoped );
      return;
   }

   if( selector == DBI_SETHEADER )
   {
      int64_t      mode = -1;
      int          previous;
      DBF_STATUS   status;
      ARGCHECK( ctx, dbfOptional( ctx, 2 ) || dbfSetHeaderMode( paritem( ctx, 2 ), &mode ), "DBINFO" );
      status = dbfFileSetHeader( area, ( int )mode, &previous );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBINFO" );
         return;
      }
      retni( ctx, previous );
      return;
   }

   if( selector == DBI_LOCKTEST )
   {
      int64_t      record = 0;
      int          locked;
      DBF_STATUS   status;
      ARGCHECK( ctx, dbfOptional( ctx, 2 ) || ( dbfInteger( paritem( ctx, 2 ), &record ) && record > 0 ),
                "DBINFO" );
      status = dbfFileLockTest( area, ( uint64_t )record, &locked );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBINFO" );
         return;
      }
      retni( ctx, locked );
      return;
   }

   if( !dbfOptional( ctx, 2 ) )
   {
      if( selector == DBI_LOCKSCHEME )
      {
         int64_t      scheme;
         DBF_STATUS   status;
         ARGCHECK( ctx,
                   dbfInteger( paritem( ctx, 2 ), &scheme ) && scheme >= DB_DBFLOCK_CLIPPER &&
                        scheme <= DB_DBFLOCK_CLIPPER2,
                   "DBINFO" );
         status = dbfAreaInfo( area, DBI_LOCKSCHEME, ctx->result );
         if( status == DBF_OK )
            status = dbfFileLockScheme( area, ( int )scheme );
         dbfRaise( ctx, status, "DBINFO" );
         return;
      }
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "DBINFO" );
      return;
   }

   dbfRaise( ctx, dbfAreaInfo( area, ( int )selector, ctx->result ), "DBINFO" );
}

// Create a new database file by merging records from two work areas
// DbJoin( cAlias, cFile, [aFields], [bFor] ) --> lSuccess
FUNC( DBJOIN )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBJOIN" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ) && parclen( ctx, 2 ) != 0, "DBJOIN" );
   ARGCHECK( ctx, dbfNameList( ctx, 3 ), "DBJOIN" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || ARG_ISBLOCK( ctx, 4 ), "DBJOIN" );

   dbfBulkJoin( ctx );
}

// Search sequentially for a record matching a condition
// DbLocate( [bForCondition], [bWhileCondition], [nNextRecords], [nRecord], [lRest] ) --> NIL
FUNC( DBLOCATE )
{
   int64_t number;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ARG_ISBLOCK( ctx, 1 ), "DBLOCATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 2 ) || ARG_ISBLOCK( ctx, 2 ), "DBLOCATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || dbfInteger( paritem( ctx, 3 ), &number ), "DBLOCATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || dbfInteger( paritem( ctx, 4 ), &number ), "DBLOCATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "DBLOCATE" );

   dbfLocate( ctx, 0 );
}

// Return and optionally change information about orders and index files
// dbOrderInfo( nInfoType, [cIndexFile], [cOrder | nPosition], [expNewSetting] ) --> uCurrentSetting
FUNC( DBORDERINFO )
{
   int64_t      info, number;
   DBF          area;
   DBF_STATUS   status;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &info ) && info >= INT32_MIN && info <= INT32_MAX,
             "DBORDERINFO" );
   ARGCHECK_OPT( ctx, 2,
                 ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ) ||
                      dbfInteger( paritem( ctx, 2 ), &number ),
                 "DBORDERINFO" );
   ARGCHECK_OPT( ctx, 3,
                 ARG_ISNIL( ctx, 3 ) || dbfString( paritem( ctx, 3 ) ) ||
                      dbfInteger( paritem( ctx, 3 ), &number ),
                 "DBORDERINFO" );

   area = dbfRequireArea( ctx, "DBORDERINFO" );
   if( area == NULL )
      return;

   status = dbfAreaPrepare( area );
   if( status == DBF_OK )
      status = dbfOrderInfo( area, paritem( ctx, 3 ), paritem( ctx, 2 ), ( int )info, paritem( ctx, 4 ),
                             ctx->result );

   dbfRaise( ctx, status, "DBORDERINFO" );
}

// Remove records marked for deletion from the current database file
// dbPack( ) --> NIL
FUNC( DBPACK )
{
   dbfReorganize( ctx, 1, "DBPACK" );
}

// Reinstate a record marked for deletion
// dbRecall( ) --> NIL
FUNC( DBRECALL )
{
   dbfDeleted( ctx, 0, "DBRECALL" );
}

// Return and optionally change information about a record
// dbRecordInfo( nInfoType, [nRecord], [expNewSetting] ) --> uCurrentSetting
FUNC( DBRECORDINFO )
{
   int64_t selector, record = 0;
   DBF     area;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &selector ) && selector >= INT32_MIN && selector <= INT32_MAX,
             "DBRECORDINFO" );
   ARGCHECK( ctx, dbfOptional( ctx, 2 ) || ( dbfInteger( paritem( ctx, 2 ), &record ) && record >= 0 ),
             "DBRECORDINFO" );
   area = dbfRequireArea( ctx, "DBRECORDINFO" );

   if( area == NULL )
      return;

   if( !dbfOptional( ctx, 3 ) )
   {
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "DBRECORDINFO" );
      return;
   }

   dbfRaise( ctx, dbfRecordInfo( area, ( uint64_t )record, ( int )selector, ctx->result ), "DBRECORDINFO" );
}

// Recreate all active indexes for the current work area
// dbReindex( ) --> NIL
FUNC( DBREINDEX )
{
   dbfRebuildIndexes( ctx, "DBREINDEX" );
}

// Return the linking expression of a specified relation
// dbRelation( nRelation ) --> cLinkExp
FUNC( DBRELATION )
{
   DBF     area = dbfCurrent();
   int64_t ordinal = 1;

   dbfInteger( paritem( ctx, 1 ), &ordinal );

   if( ordinal == 0 )
      ordinal = 1;
   if( area == NULL || ordinal < 0 )
      retc( ctx, "" );
   else
      dbfRaise( ctx, dbfAreaRelationInfo( area, ( size_t )ordinal, NULL, ctx->result ), "DBRELATION" );
}

// Lock the record at the current or specified identity
// dbRLock( [xIdentity] ) --> lSuccess
FUNC( DBRLOCK )
{
   int64_t record = 0;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ( dbfInteger( paritem( ctx, 1 ), &record ) && record > 0 ),
             "DBRLOCK" );

   dbfLock( ctx, "DBRLOCK", 0, dbfOptional( ctx, 1 ) );
}

// Return an array of the current lock list
// dbRLockList( ) --> aRecordLocks
FUNC( DBRLOCKLIST )
{
   DBF area = dbfRequireArea( ctx, "DBRLOCKLIST" );

   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaInfo( area, DBI_GETLOCKARRAY, ctx->result ), "DBRLOCKLIST" );
}

// Return the target work area number of a relation
// dbRSelect( nRelation ) --> nWorkArea
FUNC( DBRSELECT )
{
   DBF      area = dbfCurrent();
   int64_t  ordinal = 1;
   uint32_t child = 0;

   dbfInteger( paritem( ctx, 1 ), &ordinal );

   if( ordinal == 0 )
      ordinal = 1;
   if( area != NULL && ordinal > 0 )
      dbfRaise( ctx, dbfAreaRelationInfo( area, ( size_t )ordinal, &child, NULL ), "DBRSELECT" );

   retnint( ctx, child );
}

// Release all or specified record locks
// dbRUnlock( [xIdentity] ) --> NIL
FUNC( DBRUNLOCK )
{
   int64_t record = 0;
   DBF     area;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ( dbfInteger( paritem( ctx, 1 ), &record ) && record > 0 ),
             "DBRUNLOCK" );
   area = dbfRequireArea( ctx, "DBRUNLOCK" );
   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaUnlock( area, ( uint64_t )record ), "DBRUNLOCK" );

   ret( ctx );
}

// Export records to, or import them from, a fixed-width text file
// DbSDF( lExport, cFile, [aFields], [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> lSuccess
FUNC( DBSDF )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "DBSDF" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 2 ) ) && parclen( ctx, 2 ) != 0, "DBSDF" );
   ARGCHECK( ctx, dbfNameList( ctx, 3 ), "DBSDF" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 4 ), "DBSDF" );

   dbfBulkText( ctx, 1 );
}

// Move to the record having the specified key value
// dbSeek( expKey, [lSoftSeek], [lLast] ) --> lFound
FUNC( DBSEEK )
{
   DBF area;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DBSEEK" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "DBSEEK" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "DBSEEK" );

   area = dbfRequireArea( ctx, "DBSEEK" );
   if( area == NULL )
      return;

   dbfRaise( ctx,
             dbfOrderSeek( area, paritem( ctx, 1 ),
                           IIF( dbfOptional( ctx, 2 ), setSoftSeek, parl( ctx, 2 ) ), parl( ctx, 3 ),
                           setDeleted ),
             "DBSEEK" );

   retl( ctx, area->state.found );
}

// Change the current work area
// dbSelectArea( nArea | cAlias ) --> NIL
FUNC( DBSELECTAREA )
{
   int64_t        number = 0;
   DBF_SESSION *session = dbfRuntimeSession();

   ARGCHECK( ctx,
             dbfOptional( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ) ||
                  ( dbfInteger( paritem( ctx, 1 ), &number ) && number >= 0 && number <= DBF_MAX_AREA ),
             "DBSELECTAREA" );

   if( dbfString( paritem( ctx, 1 ) ) )
   {
      const char *text = parc( ctx, 1 );
      size_t      digits = strspn( text, "0123456789" ), i;

      /* A work area number written as text, as SELECT 2 gives it */
      if( digits != 0 && digits <= 9 && text[digits] == '\0' )
      {
         number = 0;
         for( i = 0; i < digits; ++i )
            number = number * 10 + ( text[i] - '0' );
      }
      else
      {
         DBF area = dbfSessionAlias( session, text );
         if( area == NULL )
         {
            ERROR_DEF error = { 2, 15, 1002, 0, "BASE", "Alias does not exist", text };
            errorRaiseDefinition( ctx->result, &error, paritem( ctx, 1 ), NULL );
            return;
         }
         number = area->number;
      }
   }

   dbfRaise( ctx, dbfSessionSelect( session, ( uint32_t )number ), "DBSELECTAREA" );

   ret( ctx );
}

// Return the default database driver and optionally set a new driver
// dbSetDriver( [cDriver] ) --> cCurrentDriver
FUNC( DBSETDRIVER )
{
   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "DBSETDRIVER" );

   dbfDefault( ctx, "DBSETDRIVER" );
}

// Set a filter condition
// dbSetFilter( bCondition, [cCondition] ) --> NIL
FUNC( DBSETFILTER )
{
   DBF area;

   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ), "DBSETFILTER" );
   ARGCHECK( ctx, dbfOptional( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "DBSETFILTER" );

   area = dbfRequireArea( ctx, "DBSETFILTER" );
   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaSetFilter( area, paritem( ctx, 1 ), param( ctx, 2, IT_STRING ) ), "DBSETFILTER" );

   ret( ctx );
}

// Empty orders from an order bag into the order list
// dbSetIndex( cOrderBagName ) --> NIL
FUNC( DBSETINDEX )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBSETINDEX" );

   dbfExistingIndex( ctx, 2, "DBSETINDEX" );
}

// Set the controlling order
// dbSetOrder( nOrderNum ) --> NIL
FUNC( DBSETORDER )
{
   DBF    area;
   ITEM   previous __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DBSETORDER" );

   area = dbfRequireArea( ctx, "DBSETORDER" );
   if( area != NULL )
      dbfRaise( ctx, dbfOrderFocus( area, paritem( ctx, 1 ), NULL, &previous ), "DBSETORDER" );

   ret( ctx );
}

// Relate two work areas
// dbSetRelation( nArea | cAlias, bExpr, cExpr ) --> NIL
FUNC( DBSETRELATION )
{
   int64_t number;

   ARGCHECK( ctx,
             dbfString( paritem( ctx, 1 ) ) ||
                  ( dbfInteger( paritem( ctx, 1 ), &number ) && number >= 0 && number <= DBF_MAX_AREA ),
             "DBSETRELATION" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 2 ), "DBSETRELATION" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "DBSETRELATION" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "DBSETRELATION" );
   dbfSetRelation( ctx, 0, "DBSETRELATION" );
}

// Move relative to the current record
// dbSkip( [nRecords] ) --> NIL
FUNC( DBSKIP )
{
   int64_t records = 1;
   DBF     area;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &records ), "DBSKIP" );

   area = dbfRequireArea( ctx, "DBSKIP" );
   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaSkip( area, records, setDeleted ), "DBSKIP" );

   ret( ctx );
}

// Move relative to the current record and return the number of records skipped
// dbSkipper( [nRecords] ) --> nSkipped
FUNC( DBSKIPPER )
{
   int64_t      request = 1, done = 0;
   DBF_STATUS   status = DBF_OK;
   DBF          area;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &request ), "DBSKIPPER" );

   area = dbfCursorArea( ctx, "DBSKIPPER" );
   if( area == NULL )
   {
      retnint( ctx, 0 );
      return;
   }

   if( request == 0 || ( request > 0 && area->state.eof ) )
   {
      dbfRaise( ctx, dbfAreaSkip( area, 0, setDeleted ), "DBSKIPPER" );
      retnint( ctx, 0 );
      return;
   }

   while( status == DBF_OK && done < request )
   {
      status = dbfAreaSkip( area, 1, setDeleted );
      if( status == DBF_OK && area->state.eof )
      {
         status = dbfAreaSkip( area, -1, setDeleted );
         break;
      }
      if( status == DBF_OK )
         ++done;
   }

   while( status == DBF_OK && done > request )
   {
      status = dbfAreaSkip( area, -1, setDeleted );
      if( status != DBF_OK || area->state.bof )
         break;
      --done;
   }

   dbfRaise( ctx, status, "DBSKIPPER" );

   retnint( ctx, done );
}

// Copy records of the current work area, sorted, to a new database file
// DbSort( cFile, aFields, [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> lSuccess
FUNC( DBSORT )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBSORT" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 2 ) && ArrayLen( paritem( ctx, 2 ) ) > 0, "DBSORT" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 3 ), "DBSORT" );

   dbfBulkSort( ctx );
}

// Create an array containing the structure of a database file
// dbStruct( ) --> aStruct
FUNC( DBSTRUCT )
{
   DBF    area = dbfCurrent();
   size_t i;

   reta( ctx, IIF( area != NULL, area->schema->count, 0 ) );

   if( area == NULL )
      return;
   for( i = 0; i < area->schema->count; ++i )
   {
      const DBF_FIELD   *field = &area->schema->fields[i];
      ITEM              *row = ArrayGetItemPtr( ctx->result, i + 1 );
      char               type = ( char )field->type;

      ArrayNew( row, DBS_ALEN );
      ArraySetC( row, DBS_NAME, field->name );
      ArraySetCL( row, DBS_TYPE, &type, 1 );
      ArraySetNI( row, DBS_LEN, field->length );
      ArraySetNI( row, DBS_DEC, field->decimals );
   }
}

// Return the sum of an expression over the records in a scope
// DbSum( bExpression, [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> nSum
FUNC( DBSUM )
{
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ), "DBSUM" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 2 ), "DBSUM" );

   dbfBulkTally( ctx, 1 );
}

// Summarize numeric fields of records with the same key into a new database file
// DbTotal( cFile, bKey, [aFields], [bFor], [bWhile], [nNext], [nRecord], [lRest] ) --> lSuccess
FUNC( DBTOTAL )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBTOTAL" );
   ARGCHECK( ctx, dbfOptional( ctx, 2 ) || ARG_ISBLOCK( ctx, 2 ), "DBTOTAL" );
   ARGCHECK( ctx, dbfNameList( ctx, 3 ), "DBTOTAL" );
   ARGCHECK( ctx, dbfScopeArgs( ctx, 4 ), "DBTOTAL" );

   dbfBulkTotal( ctx );
}

// Release all locks for the current work area
// dbUnlock( ) --> NIL
FUNC( DBUNLOCK )
{
   DBF area = dbfRequireArea( ctx, "DBUNLOCK" );

   if( area == NULL )
      return;

   dbfRaise( ctx, dbfAreaUnlock( area, 0 ), "DBUNLOCK" );

   ret( ctx );
}

// Release all locks for all work areas
// dbUnlockAll( ) --> NIL
FUNC( DBUNLOCKALL )
{
   DBF_STATUS   status = DBF_OK, next;
   DBF          area;

   for( area = dbfRuntimeSession()->areas; area != NULL; area = area->next )
   {
      next = dbfAreaUnlock( area, 0 );
      if( status == DBF_OK )
         status = next;
   }

   dbfRaise( ctx, status, "DBUNLOCKALL" );

   ret( ctx );
}

// Update records of the current work area from another work area
// DbUpdate( cAlias, bKey, lRandom, bAction ) --> lSuccess
FUNC( DBUPDATE )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "DBUPDATE" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 2 ), "DBUPDATE" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "DBUPDATE" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 4 ), "DBUPDATE" );

   dbfBulkUpdate( ctx );
}

// Use a database file in a work area
// dbUseArea( [lNewArea], [cDriver], cName, [xcAlias], [lShared], [lReadonly], [nConnection], [aIndexBindings] ) --> NIL
FUNC( DBUSEAREA )
{
   DBF_TEXT           path __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_TEXT           alias __attribute__( ( cleanup( dbfTextDrop ) ) ) = { NULL, 0 };
   DBF_OPEN_OPTIONS   options;
   DBF_STATUS         status;
   DBF                previous, opened;
   int64_t            connection = 0;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DBUSEAREA" );
   ARGCHECK( ctx, dbfOptional( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "DBUSEAREA" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 3 ) ) && parclen( ctx, 3 ) != 0, "DBUSEAREA" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || dbfString( paritem( ctx, 4 ) ), "DBUSEAREA" );
   ARGCHECK( ctx, dbfOptional( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "DBUSEAREA" );
   ARGCHECK( ctx, dbfOptional( ctx, 6 ) || ARG_ISLOG( ctx, 6 ), "DBUSEAREA" );
   ARGCHECK( ctx, dbfOptional( ctx, 7 ) || ( dbfInteger( paritem( ctx, 7 ), &connection ) && connection == 0 ),
             "DBUSEAREA" );
   ARGCHECK( ctx, dbfOptional( ctx, 8 ) || ARG_ISARRAY( ctx, 8 ), "DBUSEAREA" );

   status = dbfTextValidateUTF8( parc( ctx, 3 ), parclen( ctx, 3 ) );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBUSEAREA" );
      return;
   }

   memset( &options, 0, sizeof( options ) );

   options.driver = IIF( parclen( ctx, 2 ) != 0, parc( ctx, 2 ), dbfDefaultDriver() );
   if( dbfDriverFind( dbfRuntimeSession(), options.driver ) == NULL )
   {
      dbfRaise( ctx, DBF_DRIVER_NOT_FOUND, "DBUSEAREA" );
      return;
   }

   path.data = dbfOpenPath( parc( ctx, 3 ) );
   alias.data = IIF( parclen( ctx, 4 ) != 0, xstrdup( parc( ctx, 4 ) ), dbfAliasName( path.data ) );
   options.path = path.data;
   options.alias = alias.data;
   options.area = IIF( parl( ctx, 1 ), 0, dbfSessionSelected( dbfRuntimeSession() ) );
   options.readOnly = parl( ctx, 6 );
   options.shared = parldef( ctx, 5, !setExclusive );
   options.indexBindings = IIF( dbfOptional( ctx, 8 ), NULL, paritem( ctx, 8 ) );

   dbfNetErrorSet( 0 );

   previous = IIF( options.area != 0, dbfSessionArea( dbfRuntimeSession(), options.area ), NULL );
   if( previous != NULL )
   {
      status = dbfAreaClose( previous );
      if( status != DBF_OK )
      {
         dbfRaise( ctx, status, "DBUSEAREA" );
         return;
      }
   }

   status = dbfAreaOpen( dbfRuntimeSession(), &options, &opened );
   if( status == DBF_OK && setDeleted && opened->state.deleted )
   {
      status = dbfAreaGoTop( opened, 1 );
      if( status != DBF_OK )
         dbfAreaDiscard( opened );
   }
   if( dbfContention( status ) )
      dbfNetErrorSet( 1 );
   else if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "DBUSEAREA" );
      return;
   }
   retl( ctx, status == DBF_OK );
}

// Remove all records from the current database file
// dbZap( ) --> NIL
FUNC( DBZAP )
{
   dbfReorganize( ctx, 0, "DBZAP" );
}

// Return the deleted status of the current record
// Deleted( ) --> lDeleted
FUNC( DELETED )
{
   DBF area = dbfCursorArea( ctx, "DELETED" );

   retl( ctx, area != NULL && area->state.deleted );
}

// Determine when end of file is encountered
// Eof( ) --> lBoundary
FUNC_ALIAS( EOF, XDEV_DBF_EOF )
{
   DBF area = dbfCursorArea( ctx, "EOF" );

   retl( ctx, area == NULL || area->state.eof );
}

// Return the number of fields in the current .dbf file
// FCount( ) --> nFields
FUNC( FCOUNT )
{
   DBF area = dbfCurrent();
   retnint( ctx, IIF( area != NULL, ( int64_t )area->schema->count, 0 ) );
}

// Return a set-get code block for a given field
// FieldBlock( cFieldName ) --> bFieldBlock
FUNC( FIELDBLOCK )
{
   dbfMakeFieldBlock( ctx, 0 );
}

// Retrieve the value of a field using the ordinal position of the field in the database structure
// FieldGet( nField ) --> ValueField
FUNC( FIELDGET )
{
   int64_t ordinal = 0;
   DBF     area;

   dbfInteger( paritem( ctx, 1 ), &ordinal );
   if( ordinal <= 0 )
   {
      ret( ctx );
      return;
   }

   area = dbfCursorArea( ctx, "FIELDGET" );
   if( area == NULL || ( uint64_t )ordinal > area->schema->count )
   {
      ret( ctx );
      return;
   }

   dbfRaise( ctx, dbfFieldGetValue( area, ( size_t )ordinal, ctx->result ), "FIELDGET" );
}

// Return a field name from the current database (.dbf) file
// FieldName( nPosition ) --> cFieldName
FUNC( FIELDNAME )
{
   int64_t            ordinal = 0;
   DBF                area;
   const DBF_FIELD *field;

   dbfInteger( paritem( ctx, 1 ), &ordinal );

   area = dbfCurrent();
   field = IIF( area != NULL && ordinal > 0 && ( uint64_t )ordinal <= area->schema->count,
                dbfSchemaField( area->schema, ( size_t )ordinal ), NULL );

   retc( ctx, IIF( field != NULL, field->name, "" ) );
}

// Return the position of a field in a work area
// FieldPos( cFieldName ) --> nFieldPos
FUNC( FIELDPOS )
{
   DBF area;

   area = dbfCurrent();

   retns( ctx, IIF( area != NULL && dbfString( paritem( ctx, 1 ) ),
                    ( ptrdiff_t )dbfSchemaFindField( area->schema, parc( ctx, 1 ) ), 0 ) );
}

// Set the value of a field variable using the ordinal position of the field in the database structure
// FieldPut( nField, expAssign ) --> ValueAssigned
FUNC( FIELDPUT )
{
   int64_t ordinal = 0;
   DBF     area;

   dbfInteger( paritem( ctx, 1 ), &ordinal );

   if( ordinal <= 0 || dbfOptional( ctx, 2 ) )
   {
      ret( ctx );
      return;
   }

   area = dbfCursorArea( ctx, "FIELDPUT" );
   if( area == NULL || ( uint64_t )ordinal > area->schema->count )
   {
      ret( ctx );
      return;
   }

   dbfPutFieldValue( ctx, area, ( size_t )ordinal, paritem( ctx, 2 ), "FIELDPUT" );
}

// Return a set-get code block for a field in a given work area
// FieldWBlock( cFieldName, nWorkArea ) --> bFieldWBlock
FUNC( FIELDWBLOCK )
{
   dbfMakeFieldBlock( ctx, 1 );
}

// Return a field value as XML Schema text without XML escaping
// FieldXml( cFieldName | nFieldPos ) --> cValue
FUNC( FIELDXML )
{
   ITEM               value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF                area = dbfRequireArea( ctx, "FIELDXML" );
   const DBF_FIELD   *field;
   const char        *data;
   char               text[64];
   int64_t            ordinal = 0;
   size_t             start = 0, length;
   int                year, month, day;
   DBF_STATUS         status;

   if( area == NULL )
      return;

   if( dbfString( paritem( ctx, 1 ) ) )
      ordinal = ( int64_t )dbfSchemaFindField( area->schema, parc( ctx, 1 ) );
   else
      dbfInteger( paritem( ctx, 1 ), &ordinal );

   if( ordinal <= 0 || ( uint64_t )ordinal > area->schema->count )
   {
      dbfRaise( ctx, DBF_INVALID_ARGUMENT, "FIELDXML" );
      return;
   }

   status = dbfFieldGetValue( area, ( size_t )ordinal, &value );
   if( status != DBF_OK )
   {
      dbfRaise( ctx, status, "FIELDXML" );
      return;
   }

   field = &area->schema->fields[ordinal - 1];
   data = area->record + field->offset;

   switch( field->type )
   {
      case DBF_CHARACTER:
         length = ItemGetCLen( &value );
         while( length != 0 && ItemGetCPtr( &value )[length - 1] == ' ' )
            --length;
         retclen( ctx, ItemGetCPtr( &value ), length );
         return;
      case DBF_NUMERIC:
         length = field->length;
         while( start < length && data[start] == ' ' )
            ++start;
         while( length > start && data[length - 1] == ' ' )
            --length;
         if( dbfDecimalText( data + start, length - start, field->decimals ) )
         {
            retclen( ctx, data + start, length - start );
            return;
         }
         if( field->decimals == 0 && ( value.type & IT_INTEGRAL ) != 0 )
            snprintf( text, sizeof( text ), "%lld", ( long long )ItemGetNInt( &value ) );
         else
            snprintf( text, sizeof( text ), "%.*f", ( int )field->decimals, ItemGetND( &value ) );
         retc( ctx, text );
         return;
      case DBF_DATE:
         if( value.u.integer == 0 )
         {
            retc( ctx, "" );
            return;
         }
         dateDecode( ( long )value.u.integer, &year, &month, &day );
         snprintf( text, sizeof( text ), "%04d-%02d-%02d", year, month, day );
         retc( ctx, text );
         return;
      case DBF_LOGICAL: retc( ctx, ItemGetL( &value ) ? "true" : "false" ); return;
      default:
         if( value.type != IT_STRING )
         {
            dbfRaise( ctx, DBF_INVALID_FIELD_VALUE, "FIELDXML" );
            return;
         }
         ItemReturn( ctx, &value );
         return;
   }
}

// Lock an open and shared database file
// FLock( ) --> lSuccess
FUNC( FLOCK )
{
   dbfLock( ctx, "FLOCK", 1, 0 );
}

// Determine if the previous search operation succeeded
// Found( ) --> lSuccess
FUNC( FOUND )
{
   DBF area = dbfCursorArea( ctx, "FOUND" );

   retl( ctx, area != NULL && area->state.found );
}

// Return the current database file header length
// Header( ) --> nBytes
FUNC( HEADER )
{
   DBF area = dbfCurrent();
   retnint( ctx, 0 );

   if( area != NULL )
      dbfRaise( ctx, dbfAreaInfo( area, DBI_GETHEADERSIZE, ctx->result ), "HEADER" );
}

// Return the default index extension based on the database driver currently linked
// IndexExt( ) --> cExtension
FUNC( INDEXEXT )
{
   dbfOrderExtension( ctx, "INDEXEXT" );
}

// Return the key expression of a specified index
// IndexKey( nOrder ) --> cKeyExp
FUNC( INDEXKEY )
{
   if( dbfCurrent() == NULL )
      retc( ctx, "" );
   else
   {
      int64_t number;

      ARGCHECK_OPT( ctx, 1,
                    ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                         dbfString( paritem( ctx, 1 ) ),
                    "INDEXKEY" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "INDEXKEY" );

      dbfOrderInfoApi( ctx, DBOI_EXPRESSION, NULL, "INDEXKEY" );
   }
}

// Return the order position of the controlling index
// IndexOrd( ) --> nOrder
FUNC( INDEXORD )
{
   if( dbfCurrent() == NULL )
      retni( ctx, 0 );
   else
   {
      ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "INDEXORD" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "INDEXORD" );
      dbfOrderInfoApi( ctx, DBOI_NUMBER, NULL, "INDEXORD" );
   }
}

// Determine the number of records in the current .dbf file
// LastRec( ) --> nRecords
FUNC( LASTREC )
{
   dbfRecordCount( ctx, "LASTREC" );
}

// Return the last modification date of a database (.dbf) file
// LUpdate( ) --> dModification
FUNC( LUPDATE )
{
   DBF area = dbfCurrent();

   retdl( ctx, 0 );

   if( area != NULL )
      dbfRaise( ctx, dbfAreaInfo( area, DBI_LASTUPDATE, ctx->result ), "LUPDATE" );
}

// Set an RDD inheritance chain for the DBFMEMO database driver
// MEMOSETSUPER( [cSuperRDD] ) --> cOldSuperName
FUNC( MEMOSETSUPER )
{
   errorRaiseNamed( ctx->result, 1900, "MEMOSETSUPER" );
}

// Determine if a network command has failed
// NetErr( [lNewError] ) --> lError
FUNC( NETERR )
{
   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "NETERR" );

   retl( ctx, dbfNetError() );

   if( ARG_ISLOG( ctx, 1 ) )
      dbfNetErrorSet( parl( ctx, 1 ) );
}

// Return the default order bag RDD extension
// ordBagExt( ) --> cBagExt
FUNC( ORDBAGEXT )
{
   dbfOrderExtension( ctx, "ORDBAGEXT" );
}

// Return the order bag name of a specific order
// ordBagName( nOrder | cOrderName ) --> cOrderBagName
FUNC( ORDBAGNAME )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDBAGNAME" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDBAGNAME" );

   dbfOrderInfoApi( ctx, DBOI_BAGNAME, NULL, "ORDBAGNAME" );
}

// Set the condition and scope for an order
// ordCondSet( [cForCondition], [bForCondition], [lAll], [bWhileCondition], [bEval], [nInterval], [nStart], [nNext], [nRecord], [lRest], [lDescend], [lCompound], [lAdditive], [lCurrent], [lCustom], [lNoOptimize], [cWhileCondition], [lTemporary], [lUseFilter], [lExclusive] ) --> lSuccess
FUNC( ORDCONDSET )
{
   DBF area = dbfCurrent();
   int argument;

   if( area == NULL )
   {
      retl( ctx, 0 );
      return;
   }

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "ORDCONDSET" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISBLOCK( ctx, 2 ), "ORDCONDSET" );

   if( area->indexBusy )
   {
      dbfRaise( ctx, DBF_INVALID_STATE, "ORDCONDSET" );
      return;
   }

   for( argument = 3; argument <= pcount( ctx ); ++argument )
   {
      int     logical = argument == 3 || ( argument >= 10 && argument <= 16 ) || ( argument >= 18 && argument <= 20 );
      int     numeric = argument >= 6 && argument <= 9;
      int64_t number;
      if( dbfOptional( ctx, argument ) )
         continue;
      if( logical )
      {
         ARGCHECK( ctx, ARG_ISLOG( ctx, argument ), "ORDCONDSET" );
      }
      else if( numeric )
      {
         ARGCHECK( ctx, dbfInteger( paritem( ctx, argument ), &number ) && number >= 0, "ORDCONDSET" );
      }
      else if( argument == 4 || argument == 5 )
      {
         ARGCHECK( ctx, ARG_ISBLOCK( ctx, argument ), "ORDCONDSET" );
      }
      else if( argument == 17 )
      {
         ARGCHECK( ctx, dbfString( paritem( ctx, argument ) ), "ORDCONDSET" );
      }
      else
      {
         dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "ORDCONDSET" );
         return;
      }
   }

   if( !dbfOptional( ctx, 17 ) && parclen( ctx, 17 ) != 0 && !ARG_ISBLOCK( ctx, 4 ) )
   {
      dbfRaise( ctx, DBF_INVALID_ARGUMENT, "ORDCONDSET" );
      return;
   }

   if( !dbfOptional( ctx, 1 ) && parclen( ctx, 1 ) != 0 && !ARG_ISBLOCK( ctx, 2 ) )
   {
      dbfRaise( ctx, DBF_INVALID_ARGUMENT, "ORDCONDSET" );
      return;
   }

   ItemClear( &area->indexCondition );
   ItemClear( &area->indexConditionText );

   if( !dbfOptional( ctx, 2 ) )
      ItemCopy( &area->indexCondition, paritem( ctx, 2 ) );

   if( !dbfOptional( ctx, 1 ) )
      ItemCopy( &area->indexConditionText, paritem( ctx, 1 ) );

   dbfBuildDrop( &area->indexBuild );

   if( ARG_ISBLOCK( ctx, 4 ) )
      ItemCopy( &area->indexBuild.whileBlock, paritem( ctx, 4 ) );

   if( ARG_ISBLOCK( ctx, 5 ) )
      ItemCopy( &area->indexBuild.evalBlock, paritem( ctx, 5 ) );

   area->indexBuild.step = ( uint64_t )parnint( ctx, 6 );
   area->indexBuild.start = ( uint64_t )parnint( ctx, 7 );
   area->indexBuild.next = ( uint64_t )parnint( ctx, 8 );
   area->indexBuild.record = ( uint64_t )parnint( ctx, 9 );
   area->indexBuild.rest = parl( ctx, 10 ) || ARG_ISBLOCK( ctx, 4 );
   area->indexBuild.current = parl( ctx, 14 );
   area->indexBuild.custom = parl( ctx, 15 );
   area->indexBuild.compound = parl( ctx, 12 );
   area->indexBuild.temporary = parl( ctx, 18 );
   area->indexBuild.useFilter =
      parl( ctx, 19 ) && !area->indexBuild.rest && area->indexBuild.next == 0 && area->indexBuild.record == 0;
   area->indexBuild.exclusive = parl( ctx, 20 );
   area->indexBuild.scoped = ( !dbfOptional( ctx, 3 ) && !parl( ctx, 3 ) ) || area->indexBuild.rest ||
                             area->indexBuild.next != 0 || area->indexBuild.record != 0 || area->indexBuild.current ||
                             area->indexBuild.useFilter;
   area->indexDescending = parl( ctx, 11 );
   area->indexAdditive = parl( ctx, 13 );

   retl( ctx, 1 );
}

// Create an order in an order bag
// ordCreate( cOrderBagName, [cOrderName], cExpKey, bExpKey, [lUnique] ) --> NIL
FUNC( ORDCREATE )
{
   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "ORDCREATE" );
   ARGCHECK( ctx, dbfString( paritem( ctx, 3 ) ), "ORDCREATE" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 4 ), "ORDCREATE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "ORDCREATE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDCREATE" );

   dbfCreateIndex( ctx, 1, "ORDCREATE" );
}

// Return and optionally change the descending flag of an order
// ordDescend( [cOrder | nPosition], [cIndexFile], [lNewDescend] ) --> lCurrentDescend
FUNC( ORDDESCEND )
{
   int64_t number;
   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDDESCEND" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDDESCEND" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "ORDDESCEND" );

   dbfOrderInfoApi( ctx, DBOI_ISDESC, paritem( ctx, 3 ), "ORDDESCEND" );
}

// Remove a specified order from an order bag
// ordDestroy( cOrderName, [cOrderBagName] ) --> NIL
FUNC( ORDDESTROY )
{
   DBF          area = dbfCurrent();
   DBF_STATUS   status;

   if( area == NULL )
   {
      retl( ctx, 0 );
      return;
   }

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "ORDDESTROY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDDESTROY" );

   status = dbfOrderDestroy( area, paritem( ctx, 1 ), IIF( dbfOptional( ctx, 2 ), NULL, parc( ctx, 2 ) ) );

   dbfRaise( ctx, status, "ORDDESTROY" );

   retl( ctx, status == DBF_OK );
}

// Return the FOR expression of an order
// ordFor( cOrderName | nOrder, [cOrderBagName] ) --> cForExp
FUNC( ORDFOR )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDFOR" );

   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDFOR" );

   dbfOrderInfoApi( ctx, DBOI_CONDITION, NULL, "ORDFOR" );
}

// Return the status of the unique flag for a given order
// ordIsUnique( [cOrder | nPosition], [cIndexFile] ) --> lUnique
FUNC( ORDISUNIQUE )
{
   int64_t number;
   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDISUNIQUE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDISUNIQUE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "ORDISUNIQUE" );

   dbfOrderInfoApi( ctx, DBOI_UNIQUE, paritem( ctx, 3 ), "ORDISUNIQUE" );
}

// Return the key expression of an order
// ordKey( cOrderName | nOrder, [cOrderBagName] ) --> cExpKey
FUNC( ORDKEY )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDKEY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDKEY" );

   dbfOrderInfoApi( ctx, DBOI_EXPRESSION, NULL, "ORDKEY" );
}

// Add a key to a custom built order
// ordKeyAdd( [cOrder | nPosition], [cIndexFile],[expKeyValue] ) --> lSuccess
FUNC( ORDKEYADD )
{
   errorRaiseNamed( ctx->result, 1900, "ORDKEYADD" );
}

// Return the number of keys in an order
// ordKeyCount( [cOrder | nPosition], [cIndexFile] ) --> nKeys
FUNC( ORDKEYCOUNT )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDKEYCOUNT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDKEYCOUNT" );

   dbfOrderInfoApi( ctx, DBOI_KEYCOUNT, NULL, "ORDKEYCOUNT" );
}

// Delete a key from a custom built order
// ordKeyDel( [cOrder | nPosition], [cIndexFile], [expKeyValue] ) --> lSuccess
FUNC( ORDKEYDEL )
{
   errorRaiseNamed( ctx->result, 1900, "ORDKEYDEL" );
}

// Move to a record specified by its logical record number
// ordKeyGoto( nKeyNo ) --> lSuccess
FUNC( ORDKEYGOTO )
{
   errorRaiseNamed( ctx->result, 1900, "ORDKEYGOTO" );
}

// Get the logical record number of the current record
// ordKeyNo( [cOrder | nPosition], [cIndexFile] ) --> nKeyNo
FUNC( ORDKEYNO )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDKEYNO" );

   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDKEYNO" );

   dbfOrderInfoApi( ctx, DBOI_POSITION, NULL, "ORDKEYNO" );
}

// Get the key value of the current record from the controlling order
// ordKeyVal( ) --> uKeyValue
FUNC( ORDKEYVAL )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1,
                 ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ) ||
                      dbfString( paritem( ctx, 1 ) ),
                 "ORDKEYVAL" );

   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDKEYVAL" );

   dbfOrderInfoApi( ctx, DBOI_KEYVAL, NULL, "ORDKEYVAL" );
}

// Add orders to the order list
// ordListAdd( cOrderBagName, [cOrderName] ) --> NIL
FUNC( ORDLISTADD )
{
   ARGCHECK( ctx, dbfString( paritem( ctx, 1 ) ) && parclen( ctx, 1 ) != 0, "ORDLISTADD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDLISTADD" );

   dbfExistingIndex( ctx, 3, "ORDLISTADD" );
}

// Clear the current order list
// ordListClear( ) --> NIL
FUNC( ORDLISTCLEAR )
{
   dbfClearIndexes( ctx, "ORDLISTCLEAR" );
}

// Rebuild all orders in the order list of the current work area
// ordListRebuild( ) --> NIL
FUNC( ORDLISTREBUILD )
{
   dbfRebuildIndexes( ctx, "ORDLISTREBUILD" );
}

// Return the name of an order in the order list
// ordName( nOrder, [cOrderBagName] ) --> cOrderName
FUNC( ORDNAME )
{
   int64_t number;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &number ), "ORDNAME" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDNAME" );

   dbfOrderInfoApi( ctx, DBOI_NAME, NULL, "ORDNAME" );
}

// Return the position of an order in the current order list
// ordNumber( cOrderName, [cOrderBagName] ) --> nOrderNo
FUNC( ORDNUMBER )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "ORDNUMBER" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDNUMBER" );

   dbfOrderInfoApi( ctx, DBOI_NUMBER, NULL, "ORDNUMBER" );
}

// Set or clear the boundaries for scoping key values in the controlling order
// ordScope( nScope, [expNewValue] ) --> uCurrentValue
FUNC( ORDSCOPE )
{
   DBF area;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ORDSCOPE" );

   area = dbfRequireArea( ctx, "ORDSCOPE" );
   if( area != NULL )
      dbfRaise( ctx,
                dbfOrderScope( area, parni( ctx, 1 ), paritem( ctx, 2 ), pcount( ctx ) >= 2, ctx->result ),
                "ORDSCOPE" );
}

// Set focus to an order in an order list
// ordSetFocus( [cOrderName | nOrder], [cOrderBagName] ) --> cPrevOrderNameInFocus
FUNC( ORDSETFOCUS )
{
   DBF area;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ),
                 "ORDSETFOCUS" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || dbfString( paritem( ctx, 2 ) ), "ORDSETFOCUS" );

   area = dbfRequireArea( ctx, "ORDSETFOCUS" );
   if( area != NULL )
      dbfRaise( ctx,
                dbfOrderFocus( area, paritem( ctx, 1 ), IIF( dbfOptional( ctx, 2 ), NULL, parc( ctx, 2 ) ),
                               ctx->result ),
                "ORDSETFOCUS" );
}

// Relate two work areas and scope the child order to the parent key
// ordSetRelation( nArea | cAlias, bExpr, [cExpr], [lScoped] ) --> NIL
FUNC( ORDSETRELATION )
{
   int64_t number;

   ARGCHECK( ctx,
             dbfString( paritem( ctx, 1 ) ) ||
                  ( dbfInteger( paritem( ctx, 1 ), &number ) && number >= 0 && number <= DBF_MAX_AREA ),
             "ORDSETRELATION" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 2 ), "ORDSETRELATION" );
   ARGCHECK( ctx, dbfOptional( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "ORDSETRELATION" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "ORDSETRELATION" );

   dbfSetRelation( ctx, 1, "ORDSETRELATION" );
}

// Move record pointer to the next or previous unique key
// ordSkipUnique( [nDirection] ) --> lSuccess
FUNC( ORDSKIPUNIQUE )
{
   errorRaiseNamed( ctx->result, 1900, "ORDSKIPUNIQUE" );
}

// Return or change information about a database driver
// rddInfo( nInfoType, [expNewSetting], [cDriver], [nConnection] ) --> uCurrentSetting
FUNC( RDDINFO )
{
   int64_t             selector, scheme = 0, connection;
   DBF_DRIVER_ENTRY   *driver;
   const char         *name;

   ARGCHECK( ctx, dbfInteger( paritem( ctx, 1 ), &selector ) && selector >= INT32_MIN && selector <= INT32_MAX,
             "RDDINFO" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || dbfString( paritem( ctx, 3 ) ), "RDDINFO" );
   ARGCHECK( ctx, dbfOptional( ctx, 4 ) || ( dbfInteger( paritem( ctx, 4 ), &connection ) && connection == 0 ),
             "RDDINFO" );

   name = IIF( parclen( ctx, 3 ) != 0, parc( ctx, 3 ), dbfDefaultDriver() );
   driver = dbfDriverFind( dbfRuntimeSession(), name );

   if( driver == NULL )
   {
      dbfRaise( ctx, DBF_DRIVER_NOT_FOUND, "RDDINFO" );
      return;
   }

   if( selector == RDDI_LOCKSCHEME )
   {
      ARGCHECK( ctx,
                dbfOptional( ctx, 2 ) || ( dbfInteger( paritem( ctx, 2 ), &scheme ) &&
                                           scheme >= DB_DBFLOCK_CLIPPER && scheme <= DB_DBFLOCK_CLIPPER2 ),
                "RDDINFO" );
      retni( ctx, driver->lockScheme );
      if( !dbfOptional( ctx, 2 ) )
         driver->lockScheme = ( int )scheme;
      return;
   }

   if( selector == RDDI_SETHEADER )
   {
      int64_t mode;
      ARGCHECK( ctx, dbfOptional( ctx, 2 ) || dbfSetHeaderMode( paritem( ctx, 2 ), &mode ), "RDDINFO" );
      retni( ctx, driver->setHeader );
      if( !dbfOptional( ctx, 2 ) )
         driver->setHeader = ( int )mode;
      return;
   }

   if( selector == RDDI_LOCKRETRY )
   {
      int64_t retry;
      ARGCHECK( ctx,
                dbfOptional( ctx, 2 ) ||
                     ( dbfInteger( paritem( ctx, 2 ), &retry ) && retry >= 0 && retry <= INT32_MAX ),
                "RDDINFO" );
      retni( ctx, driver->lockRetry );
      if( !dbfOptional( ctx, 2 ) )
         driver->lockRetry = ( int )retry;
      return;
   }

   if( !dbfOptional( ctx, 2 ) )
   {
      dbfRaise( ctx, DBF_UNSUPPORTED_OPERATION, "RDDINFO" );
      return;
   }

   dbfRaise( ctx, dbfDriverInfo( driver, ( int )selector, ctx->result ), "RDDINFO" );
}

// Return an array of the available Replaceable Database Drivers (RDDs)
// rddList( [nRDDType] ) --> aRDDList
FUNC( RDDLIST )
{
   DBF_DRIVER_ENTRY *driver;
   int64_t             type = 0;
   size_t              count = 0, index = 1;
   DBF_SESSION        *session = dbfRuntimeSession();

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfInteger( paritem( ctx, 1 ), &type ), "RDDLIST" );

   if( type == 0 || type == RDT_FULL )
   {
      for( driver = session->drivers; driver != NULL; driver = driver->next )
         ++count;
   }

   reta( ctx, count );

   if( count != 0 )
   {
      for( driver = session->drivers; driver != NULL; driver = driver->next )
         ArraySetC( ctx->result, index++, driver->name );
   }
}

// Return the name of the RDD active in the current or specified work area
// rddName( ) --> cRDDName
FUNC( RDDNAME )
{
   DBF area = dbfRequireArea( ctx, "RDDNAME" );

   if( area != NULL )
      retc( ctx, area->driver->name );
}

// Set or return the default RDD for the application
// rddSetDefault( [cNewDefaultRDD] ) --> cPreviousDefaultRDD
FUNC( RDDSETDEFAULT )
{
   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || dbfString( paritem( ctx, 1 ) ), "RDDSETDEFAULT" );

   dbfDefault( ctx, "RDDSETDEFAULT" );
}

// Determine the number of records in the current .dbf file
// RecCount( ) --> nRecords
FUNC( RECCOUNT )
{
   dbfRecordCount( ctx, "RECCOUNT" );
}

// Return the identity at the position of the record pointer
// RecNo( ) --> Identity
FUNC( RECNO )
{
   DBF      area = dbfCursorArea( ctx, "RECNO" );
   uint64_t count;

   if( area != NULL && area->state.eof )
      dbfRaise( ctx, dbfAreaRecordCount( area, &count ), "RECNO" );

   retnint( ctx, IIF( area != NULL, ( int64_t )area->state.record, 0 ) );
}

// Determine the record length of a database (.dbf) file
// RecSize( ) --> nBytes
FUNC( RECSIZE )
{
   DBF area = dbfCurrent();

   retnint( ctx, IIF( area != NULL, ( int64_t )area->schema->recordLength, 0 ) );
}

// Lock the current or the given record and release the other record locks of the work area
// RLock( [nRecord] ) --> lSuccess
FUNC( RLOCK )
{
   int64_t record = 0;

   ARGCHECK( ctx, dbfOptional( ctx, 1 ) || ( dbfInteger( paritem( ctx, 1 ), &record ) && record > 0 ),
             "RLOCK" );

   dbfLock( ctx, "RLOCK", 0, 1 );
}

// Determine the work area number of a specified alias
// Select( [cAlias] ) --> nWorkArea
FUNC( SELECT )
{
   DBF_SESSION *session = dbfRuntimeSession();
   DBF            area;

   if( pcount( ctx ) == 0 )
      retnint( ctx, dbfSessionSelected( session ) );
   else if( dbfString( paritem( ctx, 1 ) ) )
   {
      area = dbfSessionAlias( session, parc( ctx, 1 ) );
      retnint( ctx, IIF( area != NULL, area->number, 0 ) );
   }
   else
      retni( ctx, 0 );
}

// Determine whether a database file is in USE
// Used( ) --> lDbfOpen
FUNC( USED )
{
   retl( ctx, dbfCurrent() != NULL );
}
