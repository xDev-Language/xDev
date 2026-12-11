/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev RDD
 * File......: dbf-internal.h
 *
 */

#ifndef XDEV_DBF_INTERNAL_H
#define XDEV_DBF_INTERNAL_H

#include "dbf-core.h"

typedef struct DBF_DRIVER_ENTRY    DBF_DRIVER_ENTRY;
typedef struct DBF_RELATION        DBF_RELATION;
typedef struct DBF_MEMO_FILE       DBF_MEMO_FILE;
typedef struct DBF_MEMO_PACK       DBF_MEMO_PACK;
typedef struct DBF_ORDER           DBF_ORDER;
typedef struct DBF_INDEX_BAG       DBF_INDEX_BAG;

/* Milliseconds an internal lock (table header, index, memo) waits for another process */
enum
{
   DBF_LOCK_WAIT = 10000
};

typedef struct
{
   void *storage;
   int   held;
} DBF_FILE_GUARD;

typedef struct
{
   DBF               area;
   DBF_FILE_GUARD    file;
   DBF_INDEX_BAG **bags;
   size_t            count;
} DBF_INDEX_LOCK;

typedef struct
{
   ITEM     whileBlock;
   ITEM     evalBlock;
   uint64_t start;
   uint64_t next;
   uint64_t record;
   uint64_t step;
   int      scoped;
   int      rest;
   int      current;
   int      useFilter;
   int      custom;
   int      compound;
   int      temporary;
   int      exclusive;
} DBF_INDEX_BUILD;

typedef struct
{
   const char              *path;
   const char              *name;
   const char              *expression;
   const ITEM              *block;
   const char              *condition;
   const ITEM              *forBlock;
   int                      unique;
   int                      descending;
   int                      additive;
   int                      existing;
   const DBF_INDEX_BUILD *build;
} DBF_INDEX_OPTIONS;

struct DBF_RELATION
{
   DBF_RELATION *next;
   DBF             parent;
   DBF             child;
   ITEM            block;
   ITEM            text;
   uint64_t        identity;
   int             scoped;
};

struct DBF_SCHEMA
{
   size_t      count;
   size_t      recordLength;
   DBF_FIELD   fields[];
};

struct DBF_DRIVER_ENTRY
{
   DBF_DRIVER_ENTRY *next;
   DBF_DRIVER          operations;
   int                 lockScheme;
   int                 lockRetry;
   int                 setHeader;
   char                name[DBF_MAX_DRIVER_NAME + 1];
};

struct DBF_SESSION
{
   DBF_DRIVER_ENTRY *drivers;
   DBF                 areas;
   uint32_t            current;
   uint64_t            nextIdentity;
};

struct _DBF
{
   DBF                 next;
   DBF_SESSION        *session;
   DBF_DRIVER_ENTRY   *driver;
   DBF_SCHEMA         *schema;
   DBF_STATE           state;
   char               *alias;
   char               *record;
   char               *scratch; /* record read before it replaces record, so a failed read leaves record intact */
   void               *storage;
   uint32_t            number;
   uint64_t            identity;
   ITEM                filter;
   ITEM                filterText;
   ITEM                locateFor;
   DBF_RELATION       *relations;
   DBF_RELATION       *pendingRelation;
   int                 filterBusy;
   int                 relationBusy;
   int                 readOnly;
   int                 shared;
   int                 lockScheme;
   int                 indexLockDepth;
   int                 driverStarted;
   DBF_ORDER          *indexes;
   DBF_ORDER          *order;
   ITEM                indexCondition;
   ITEM                indexConditionText;
   int                 indexDescending;
   int                 indexAdditive;
   DBF_INDEX_BUILD     indexBuild;
   int                 indexBusy;
   int                 indexNewRecord;
   int                 structuralIndex;
   DBF_ORDER          *indexBuilding;
   uint64_t            indexKeysIncluded;
   uint64_t            indexEvalStep;
   int                 indexReindex;
};

extern const DBF_DRIVER   dbfFileDriver;
DBF_STATUS                dbfFileIndexFlag( DBF area, int present );
DBF_STATUS                dbfFileLockScheme( DBF area, int scheme );
DBF_STATUS                dbfFileLockTest( DBF area, uint64_t record, int *locked );
DBF_STATUS                dbfFileSetHeader( DBF area, int mode, int *previous );
DBF_STATUS                dbfFileEnter( DBF area, DBF_FILE_GUARD *guard );
int                       dbfLockWait( const ITEM *file, int64_t offset, int64_t length, int type, int wait );
void                      dbfFileLeave( DBF_FILE_GUARD *guard );
DBF_STATUS                dbfMemoOpen( const char *path, int kind, int blockHeaders, int shared, int readOnly,
                                       DBF_MEMO_FILE **result );
DBF_STATUS                dbfMemoCreate( const char *path, int kind, int blockHeaders, DBF_MEMO_FILE **result );
DBF_STATUS                dbfMemoClose( DBF_MEMO_FILE *memo );
void                      dbfMemoDispose( DBF_MEMO_FILE *memo );
DBF_STATUS                dbfMemoSync( DBF_MEMO_FILE *memo );
DBF_STATUS                dbfMemoZap( DBF_MEMO_FILE *memo );
DBF_STATUS                dbfMemoPackBegin( DBF_MEMO_FILE *memo, DBF_MEMO_PACK **result );
DBF_STATUS                dbfMemoPackField( DBF_MEMO_PACK *pack, const DBF_FIELD *field, char *record );
DBF_STATUS                dbfMemoPackSeal( DBF_MEMO_PACK *pack );
DBF_STATUS                dbfMemoPackApply( DBF_MEMO_PACK *pack );
void                      dbfMemoPackKeep( DBF_MEMO_PACK *pack );
void                      dbfMemoPackDispose( DBF_MEMO_PACK *pack );
DBF_STATUS dbfMemoRead( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record, DBF_TEXT *result,
                        int *binary );
DBF_STATUS dbfMemoWrite( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *data, size_t length,
                         char *pointer );
DBF_STATUS dbfMemoExport( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record,
                          const ITEM *target );
DBF_STATUS dbfMemoImport( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const ITEM *source, uint64_t length,
                          char *pointer );
DBF_STATUS dbfMemoReadValue( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record, ITEM *result );
DBF_STATUS dbfMemoWriteValue( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const ITEM *value, char *pointer );
DBF_STATUS dbfSmtEncode( const ITEM *value, DBF_TEXT *result );
DBF_STATUS dbfSmtDecode( const DBF_TEXT *bytes, unsigned int type, ITEM *result );
DBF_STATUS dbfFlexEncode( const ITEM *value, DBF_TEXT *result, uint32_t *type );
DBF_STATUS dbfFlexDecode( const DBF_TEXT *bytes, uint32_t type, ITEM *result );
DBF_STATUS dbfMemoInfo( DBF_MEMO_FILE *memo, int selector, ITEM *result );
DBF_STATUS dbfFieldReadMemo( DBF area, const DBF_FIELD *field, DBF_TEXT *result, int *binary );
DBF_STATUS dbfFieldWriteMemo( DBF area, const DBF_FIELD *field, const char *data, size_t length );
DBF_DRIVER_ENTRY *dbfDriverFind( const DBF_SESSION *session, const char *name );
DBF_STATUS          dbfCheckWrite( DBF area );
DBF_STATUS          dbfFormatNumeric( const DBF_FIELD *field, const ITEM *value, char *output );
DBF_STATUS          dbfAreaEvalBlock( CALL_CTX *ctx, DBF area, const ITEM *block, ITEM *result );
DBF_STATUS dbfAreaEvalBlockArgs( CALL_CTX *ctx, DBF area, const ITEM *block, int32_t argc, const ARG *args,
                                 ITEM *result );
DBF_STATUS dbfAreaAccept( DBF area, int skipDeleted, int *accepted );
DBF_STATUS   dbfAreaMarkChildren( DBF area );
void         dbfAreaDetachRelations( DBF area );
DBF_STATUS   dbfOrderCreate( DBF area, const DBF_INDEX_OPTIONS *options );
DBF_STATUS dbfOrderOpen( DBF area, const char *path, const ITEM *bindings );
DBF_STATUS   dbfOrderClear( DBF area );
void         dbfOrderDispose( DBF area );
DBF_STATUS   dbfOrderRebuild( DBF area );
DBF_STATUS dbfOrderPrepare( DBF area );
DBF_STATUS dbfOrderApply( DBF area );
DBF_STATUS dbfOrderBoundary( DBF area, int bottom, int skipDeleted );
DBF_STATUS dbfOrderSkip( DBF area, int64_t records, int skipDeleted );
DBF_STATUS dbfOrderSeek( DBF area, const ITEM *value, int soft, int last, int skipDeleted );
DBF_STATUS dbfOrderFocus( DBF area, const ITEM *selector, const char *bag, ITEM *previous );
DBF_STATUS dbfOrderDestroy( DBF area, const ITEM *selector, const char *bag );
DBF_STATUS dbfOrderInfo( DBF area, const ITEM *selector, const ITEM *bag, int info, const ITEM *value,
                         ITEM *result );
DBF_STATUS dbfDriverInfo( const DBF_DRIVER_ENTRY *driver, int selector, ITEM *result );
DBF_STATUS dbfOrderScope( DBF area, int scope, const ITEM *value, int set, ITEM *result );
DBF_STATUS dbfOrderLock( DBF area, int write, DBF_INDEX_LOCK *guard );
DBF_STATUS   dbfOrderCommit( DBF area );
void         dbfOrderUnlock( DBF_INDEX_LOCK *guard );
void         dbfOrderCursorClear( DBF area );

/* dbf-internal.c: helpers of the functions in dbf-api.c */
const char  *dbfDefaultDriver( void );
int          dbfNetError( void );
void         dbfNetErrorSet( int netError );
char        *dbfAliasName( const char *path );
void         dbfBuildDrop( DBF_INDEX_BUILD *build );
void         dbfClearIndexes( CALL_CTX *ctx, const char *operation );
DBF_STATUS   dbfCloseAreas( int continueAfterError );
int          dbfContention( DBF_STATUS status );
void         dbfCreateIndex( CALL_CTX *ctx, int order, const char *operation );
void         dbfCreateTable( CALL_CTX *ctx, const char *name, const ITEM *structure, const char *driver, int open,
                             const char *alias, const char *operation );
DBF          dbfCurrent( void );
DBF          dbfCursorArea( CALL_CTX *ctx, const char *operation );
int          dbfDecimalText( const char *text, size_t length, unsigned int decimals );
void         dbfDefault( CALL_CTX *ctx, const char *operation );
void         dbfDeleted( CALL_CTX *ctx, int deleted, const char *operation );
DBF   dbfEvalAreaBlock( CALL_CTX *ctx, uint32_t number, uint64_t identity, const ITEM *block, ITEM *result );
void  dbfExistingIndex( CALL_CTX *ctx, int argument, const char *operation );
void  dbfFieldFile( CALL_CTX *ctx, int import, int64_t ordinal, int64_t mode, const char *operation );
int   dbfInteger( const ITEM *item, int64_t *value );
void  dbfLocate( CALL_CTX *ctx, int continuing );
void  dbfLock( CALL_CTX *ctx, const char *operation, int fileLock, int release );
void  dbfMakeFieldBlock( CALL_CTX *ctx, int fixedArea );
DBF   dbfNamedArea( CALL_CTX *ctx, int argument, int defaultCurrent );
int   dbfNameList( CALL_CTX *ctx, int argument );
char *dbfOpenPath( const char *name );
int   dbfOptional( CALL_CTX *ctx, int argument );
void  dbfOrderExtension( CALL_CTX *ctx, const char *operation );
void  dbfOrderInfoApi( CALL_CTX *ctx, int info, const ITEM *value, const char *operation );
void  dbfPutFieldValue( CALL_CTX *ctx, DBF area, size_t ordinal, const ITEM *value, const char *operation );
void  dbfRebuildIndexes( CALL_CTX *ctx, const char *operation );
void  dbfRecordCount( CALL_CTX *ctx, const char *operation );
void  dbfReorganize( CALL_CTX *ctx, int pack, const char *operation );
DBF   dbfRequireArea( CALL_CTX *ctx, const char *operation );
DBF_STATUS   dbfSchema( const ITEM *structure, DBF_SCHEMA **schema );
void         dbfSchemaDrop( DBF_SCHEMA **schema );
int          dbfScopeArgs( CALL_CTX *ctx, int first );
int          dbfSetHeaderMode( const ITEM *item, int64_t *mode );
void         dbfSetRelation( CALL_CTX *ctx, int scoped, const char *operation );
int          dbfString( const ITEM *item );
char        *dbfTableName( const char *name );
void         dbfTextDrop( DBF_TEXT *text );

/* dbf-order.c: order of two UTF-8 texts by the collation of the keys (-1, 0, 1); a text comes before
   its longer copy */
int dbfTextCompare( const char *left, size_t leftLength, const char *right, size_t rightLength );

/* dbf-bulk.c: DbEval() and the bulk operations of dbf-api.c */
void dbfBulkAppendFrom( CALL_CTX *ctx );
void dbfBulkCopy( CALL_CTX *ctx );
void dbfBulkCopyStruct( CALL_CTX *ctx );
void dbfBulkCopyXStruct( CALL_CTX *ctx );
void dbfBulkCreateFrom( CALL_CTX *ctx );
void dbfBulkEval( CALL_CTX *ctx );
void dbfBulkExportCsv( CALL_CTX *ctx );
void dbfBulkImportCsv( CALL_CTX *ctx );
void dbfBulkJoin( CALL_CTX *ctx );
void dbfBulkSort( CALL_CTX *ctx );
void dbfBulkTally( CALL_CTX *ctx, int kind );
void dbfBulkText( CALL_CTX *ctx, int sdf );
void dbfBulkTotal( CALL_CTX *ctx );
void dbfBulkUpdate( CALL_CTX *ctx );

#endif
