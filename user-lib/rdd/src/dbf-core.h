/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-core.h
 *
 */

/*
 * Types of the DBF engine and its API: schema, session, work areas and the driver ABI
 */

#ifndef XDEV_DBF_CORE_H
#define XDEV_DBF_CORE_H

#include "xdev.h"

#ifdef __cplusplus
extern "C"
{
#endif

   typedef struct _DBF          *DBF;
   typedef struct DBF_SESSION    DBF_SESSION;
   typedef struct DBF_SCHEMA     DBF_SCHEMA;

   typedef enum
   {
      DBF_OK,
      DBF_INVALID_ARGUMENT,
      DBF_INVALID_SCHEMA,
      DBF_DUPLICATE_NAME,
      DBF_INVALID_TEXT,
      DBF_TEXT_OVERFLOW,
      DBF_AREA_NOT_FOUND,
      DBF_AREA_IN_USE,
      DBF_DRIVER_NOT_FOUND,
      DBF_UNSUPPORTED_DRIVER_ABI,
      DBF_INVALID_STATE,
      DBF_READ_ONLY,
      DBF_NO_RECORD,
      DBF_INVALID_RECORD,
      DBF_IO_ERROR,
      DBF_UNSUPPORTED_OPERATION,
      DBF_UNSUPPORTED_FORMAT,
      DBF_CORRUPT_FILE,
      DBF_OPEN_ERROR,
      DBF_CREATE_ERROR,
      DBF_READ_ERROR,
      DBF_WRITE_ERROR,
      DBF_CLOSE_ERROR,
      DBF_LOCK_FAILED,
      DBF_RECORD_UNLOCKED,
      DBF_SHARED_OPERATION,
      DBF_FIELD_OVERFLOW,
      DBF_INVALID_FIELD_VALUE,
      DBF_RECOVERY_REQUIRED,
      DBF_INDEX_EXPRESSION_REQUIRED,
      DBF_INVALID_INDEX_KEY,
      DBF_ORDER_NOT_FOUND,
      DBF_INDEX_COLLATION
   } DBF_STATUS;

   typedef enum
   {
      DBF_CHARACTER = 'C',
      DBF_NUMERIC = 'N',
      DBF_DATE = 'D',
      DBF_LOGICAL = 'L',
      DBF_MEMO = 'M',
      DBF_PICTURE = 'P'
   } DBF_FIELD_TYPE;

   enum
   {
      DBF_DRIVER_ABI = 8,
      DBF_MAX_AREA = 65535,
      DBF_MAX_FIELD_NAME = 32,
      DBF_MAX_DRIVER_NAME = 31
   };

   typedef struct
   {
      char  *data;
      size_t length;
   } DBF_TEXT;

   typedef struct
   {
      const char      *name;
      DBF_FIELD_TYPE   type;
      uint16_t         length;
      uint8_t          decimals;
   } DBF_FIELD_SPEC;

   typedef struct
   {
      char             name[DBF_MAX_FIELD_NAME + 1];
      DBF_FIELD_TYPE   type;
      uint16_t         length;
      uint8_t          decimals;
      uint32_t         offset;
   } DBF_FIELD;

   typedef struct
   {
      uint64_t record;
      uint64_t recordCount;
      int      bof;
      int      eof;
      int      found;
      int      deleted;
      int      dirty;
   } DBF_STATE;

   typedef struct
   {
      const char   *path;
      const char   *alias;
      const char   *driver;
      uint32_t      area;
      int           readOnly;
      int           shared;
      const ITEM *indexBindings;
   } DBF_OPEN_OPTIONS;

   typedef struct
   {
      const char *path;
      const char *driver;
   } DBF_CREATE_OPTIONS;

   typedef struct
   {
      uint32_t    abi;
      const char *name;
      DBF_STATUS ( *open )( DBF area, const DBF_OPEN_OPTIONS *options );
      DBF_STATUS ( *close )( DBF area );
      void ( *dispose )( DBF area );
      DBF_STATUS ( *sync )( DBF area );
      DBF_STATUS ( *read )( DBF area, uint64_t record, char *buffer, size_t length );
      DBF_STATUS ( *write )( DBF area, uint64_t record, const char *buffer, size_t length );
      DBF_STATUS ( *append )( DBF area, const char *buffer, size_t length, uint64_t *record );
      DBF_STATUS ( *create )( const DBF_CREATE_OPTIONS *options, const DBF_SCHEMA *schema );
      DBF_STATUS ( *recordCount )( DBF area, uint64_t *count );
      DBF_STATUS ( *checkWrite )( DBF area, uint64_t record );
      DBF_STATUS ( *lock )( DBF area, uint64_t record );
      DBF_STATUS ( *unlock )( DBF area, uint64_t record );
      DBF_STATUS ( *isLocked )( DBF area, uint64_t record, int *locked );
      DBF_STATUS ( *pack )( DBF area );
      DBF_STATUS ( *zap )( DBF area );
      DBF_STATUS ( *info )( DBF area, int selector, ITEM *result );
      DBF_STATUS ( *memoRead )( DBF area, const DBF_FIELD *field, const char *record, DBF_TEXT *result,
                                int *binary );
      DBF_STATUS ( *memoWrite )( DBF area, const DBF_FIELD *field, const char *data, size_t length, char *pointer );
      DBF_STATUS ( *memoExport )( DBF area, const DBF_FIELD *field, const ITEM *target );
      DBF_STATUS ( *memoImport )( DBF area, const DBF_FIELD *field, const ITEM *source, uint64_t length,
                                  char *pointer );
      DBF_STATUS ( *memoValueRead )( DBF area, const DBF_FIELD *field, ITEM *result );
      DBF_STATUS ( *memoValueWrite )( DBF area, const DBF_FIELD *field, const ITEM *value, char *pointer );
   } DBF_DRIVER;

   const char *dbfStatusName( DBF_STATUS status );
   void        dbfRaise( CALL_CTX *ctx, DBF_STATUS status, const char *operation );

   void         dbfTextClear( DBF_TEXT *text );
   size_t       dbfTextFit( const char *text, size_t length, size_t limit );
   DBF_STATUS   dbfTextCopy( const char *text, size_t length, DBF_TEXT *result );
   DBF_STATUS dbfTextValidateUTF8( const char *text, size_t length );

   DBF_STATUS         dbfSchemaCreate( const DBF_FIELD_SPEC *fields, size_t count, DBF_SCHEMA **schema );
   void               dbfSchemaDestroy( DBF_SCHEMA *schema );
   size_t             dbfSchemaFieldCount( const DBF_SCHEMA *schema );
   size_t             dbfSchemaRecordLength( const DBF_SCHEMA *schema );
   const DBF_FIELD *dbfSchemaField( const DBF_SCHEMA *schema, size_t ordinal );
   size_t             dbfSchemaFindField( const DBF_SCHEMA *schema, const char *name );

   DBF_SESSION *dbfSessionCreate( void );
   DBF_SESSION *dbfRuntimeSession( void );
   DBF_STATUS     dbfSessionClose( DBF_SESSION *session );
   void           dbfSessionDiscard( DBF_SESSION *session );
   DBF_STATUS     dbfDriverRegister( DBF_SESSION *session, const DBF_DRIVER *driver );
   DBF            dbfSessionArea( const DBF_SESSION *session, uint32_t number );
   DBF            dbfSessionAlias( const DBF_SESSION *session, const char *alias );
   DBF            dbfSessionCurrent( const DBF_SESSION *session );
   uint32_t       dbfSessionSelected( const DBF_SESSION *session );
   DBF_STATUS     dbfSessionSelect( DBF_SESSION *session, uint32_t number );

   DBF_STATUS dbfAreaOpen( DBF_SESSION *session, const DBF_OPEN_OPTIONS *options, DBF *result );
   DBF_STATUS dbfTableCreate( DBF_SESSION *session, const DBF_CREATE_OPTIONS *options,
                              const DBF_SCHEMA *schema );
   DBF_STATUS   dbfAreaClose( DBF area );
   void         dbfAreaDiscard( DBF area );
   DBF_STATUS   dbfAreaFlush( DBF area );
   DBF_STATUS dbfAreaCommit( DBF area );
   DBF_STATUS dbfAreaGoTo( DBF area, uint64_t record );
   DBF_STATUS dbfAreaGoTop( DBF area, int skipDeleted );
   DBF_STATUS dbfAreaGoBottom( DBF area, int skipDeleted );
   DBF_STATUS dbfAreaSkip( DBF area, int64_t records, int skipDeleted );
   DBF_STATUS dbfAreaPrepare( DBF area );
   DBF_STATUS   dbfAreaSetFilter( DBF area, const ITEM *block, const ITEM *text );
   void         dbfAreaClearFilter( DBF area );
   DBF_STATUS   dbfAreaFilterText( DBF area, ITEM *result );
   DBF_STATUS dbfAreaSetRelation( DBF parent, DBF child, const ITEM *block, const ITEM *text );
   DBF_STATUS dbfAreaClearRelations( DBF area );
   DBF_STATUS dbfAreaRelationInfo( DBF area, size_t ordinal, uint32_t *child, ITEM *text );
   DBF_STATUS dbfAreaAppend( DBF area );
   DBF_STATUS dbfAreaDelete( DBF area, int deleted );
   DBF_STATUS dbfAreaRecordCount( DBF area, uint64_t *count );
   DBF_STATUS dbfAreaLock( DBF area, uint64_t record );
   DBF_STATUS dbfAreaUnlock( DBF area, uint64_t record );
   DBF_STATUS dbfAreaIsLocked( DBF area, uint64_t record, int *locked );
   DBF_STATUS dbfAreaPack( DBF area );
   DBF_STATUS dbfAreaPackMemo( DBF area );
   DBF_STATUS dbfAreaZap( DBF area );
   DBF_STATUS dbfAreaInfo( DBF area, int selector, ITEM *result );
   DBF_STATUS dbfFieldInfo( DBF area, size_t ordinal, int selector, ITEM *result );
   DBF_STATUS   dbfRecordInfo( DBF area, uint64_t record, int selector, ITEM *result );
   uint32_t     dbfAreaNumber( DBF area );
   const char  *dbfAreaAlias( DBF area );

   const DBF_STATE    *dbfAreaState( DBF area );
   const DBF_SCHEMA   *dbfAreaSchema( DBF area );
   DBF_STATUS          dbfAreaDefine( DBF area, const DBF_FIELD_SPEC *fields, size_t count, uint64_t recordCount );
   void               *dbfAreaStorage( DBF area );
   void                dbfAreaSetStorage( DBF area, void *storage );

   DBF_STATUS dbfFieldGetText( DBF area, size_t ordinal, DBF_TEXT *result );
   DBF_STATUS dbfFieldPutText( DBF area, size_t ordinal, const char *text, size_t length );
   DBF_STATUS dbfFieldGetValue( DBF area, size_t ordinal, ITEM *result );
   DBF_STATUS dbfFieldPutValue( DBF area, size_t ordinal, const ITEM *value );
   DBF_STATUS dbfFieldFileGet( DBF area, size_t ordinal, const char *path, int append );
   DBF_STATUS   dbfFieldFilePut( DBF area, size_t ordinal, const char *path );
   void         dbfFieldRead( CALL_CTX *ctx, ITEM *result, const ITEM *selector, const char *name );
   void         dbfFieldReference( CALL_CTX *ctx, ITEM *result, const ITEM *selector, const char *name );
   uint32_t     dbfAliasEnter( CALL_CTX *ctx, const ITEM *selector );
   void         dbfAliasLeave( uint32_t previous );

#ifdef __cplusplus
}
#endif

#endif /* XDEV_DBF_CORE_H */
