/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-file.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <xdev/fileio.ch>
#include "platform.h"
#include <string.h>

/* Platforms where tables can be created and opened. Linux support is planned for the near future:
   once file locking and the file API are checked there, this becomes ( OS_WINDOWS || OS_LINUX ) */
#define DBF_PLATFORM OS_WINDOWS

typedef struct DBF_RECORD_LOCK
{
   struct DBF_RECORD_LOCK *next;
   uint64_t                   record;
} DBF_RECORD_LOCK;

typedef struct
{
   ITEM               file;
   DBF_MEMO_FILE     *memo;
   DBF_RECORD_LOCK   *locks;
   char              *path;
   char              *temporary;
   unsigned char      header[32];
   uint16_t           headerLength;
   uint16_t           recordLength;
   uint32_t           recordCount;
   int                shared;
   int                readOnly;
   int                closed;
   int                poisoned;
   int                fileLocked;
   int                keepTemporary;
   int                lockScheme;
   int                lockRetry;
   int                setHeader;
   int                headerPending;
   int                lockDirection;
   int                outerHeader;
   int64_t            lockBase;
   int64_t            lockLength;
} DBF_FILE;

typedef struct
{
   DBF_FILE *file;
   int         held;
} DBF_HEADER_LOCK;

static void lockParameters( DBF_FILE *file )
{
   file->lockDirection = 1;
   switch( file->lockScheme )
   {
      case DB_DBFLOCK_CLIPPER:
      case DB_DBFLOCK_COMIX:
         file->lockBase = INT64_C( 1000000000 );
         file->lockLength = INT64_C( 1000000000 );
         break;
      case DB_DBFLOCK_CLIPPER2:
      case DB_DBFLOCK_HB32:
         file->lockBase = INT64_C( 4000000000 );
         file->lockLength = INT64_C( 294967295 );
         break;
      case DB_DBFLOCK_HB64:
         file->lockBase = INT64_C( 0x7F00000000000000 );
         file->lockLength = INT64_C( 0xFFFFFFFE );
         break;
      case DB_DBFLOCK_VFP:
         if( file->header[28] & 1 )
         {
            file->lockBase = INT64_C( 0x7FFFFFFE );
            file->lockLength = INT64_C( 0x07FFFFFF );
            file->lockDirection = -1;
         }
         else
         {
            file->lockBase = INT64_C( 0x40000000 );
            file->lockLength = INT64_C( 0x3FFFFFFD );
            file->lockDirection = 2;
         }
         break;
   }
}

static int64_t fileLockOffset( const DBF_FILE *file )
{
   return file->lockBase + IIF( file->lockDirection < 0, -file->lockLength, 1 );
}

/* Lock retried every 10 ms for up to wait milliseconds. Record and file locks wait RDDI_LOCKRETRY;
   the short internal locks of the table header, index and memo wait DBF_LOCK_WAIT */
int dbfLockWait( const ITEM *file, int64_t offset, int64_t length, int type, int wait )
{
   int waited = 0;
   while( !fileLock( file, offset, length, type | FLX_NO_WAIT, 0 ) )
   {
      if( waited >= wait )
         return 0;
      sysSleep( 0.01 );
      waited += 10;
   }
   return 1;
}

static int64_t dataLimit( const DBF_FILE *file )
{
   return IIF( file->lockDirection == 2, file->lockLength,
               IIF( file->lockDirection < 0, file->lockBase - file->lockLength, file->lockBase ) );
}

static uint16_t get16( const unsigned char *data )
{
   return ( uint16_t )( data[0] | ( ( uint16_t )data[1] << 8 ) );
}

static void put16( unsigned char *data, uint16_t value )
{
   data[0] = ( unsigned char )value;
   data[1] = ( unsigned char )( value >> 8 );
}

static void put32( unsigned char *data, uint32_t value )
{
   data[0] = ( unsigned char )value;
   data[1] = ( unsigned char )( value >> 8 );
   data[2] = ( unsigned char )( value >> 16 );
   data[3] = ( unsigned char )( value >> 24 );
}

static void headerDate( unsigned char *header )
{
   int year, month, day;

   dateToday( &year, &month, &day );
   header[1] = ( unsigned char )( year - 1900 );
   header[2] = ( unsigned char )month;
   header[3] = ( unsigned char )day;
}

static DBF_STATUS readAt( DBF_FILE *file, void *buffer, size_t length, int64_t offset )
{
   size_t done = 0;

   while( done < length )
   {
      int64_t bytes = fileReadAt( &file->file, ( char * )buffer + done, length - done, offset + ( int64_t )done );
      if( bytes <= 0 || ( uint64_t )bytes > length - done )
         return DBF_READ_ERROR;
      done += ( size_t )bytes;
   }
   return DBF_OK;
}

static DBF_STATUS writeAt( DBF_FILE *file, const void *buffer, size_t length, int64_t offset )
{
   size_t done = 0;

   while( done < length )
   {
      int64_t bytes =
         fileWriteAt( &file->file, ( const char * )buffer + done, length - done, offset + ( int64_t )done );
      if( bytes <= 0 || ( uint64_t )bytes > length - done )
         return DBF_WRITE_ERROR;
      done += ( size_t )bytes;
   }
   return DBF_OK;
}

static int64_t recordOffset( const DBF_FILE *file, uint64_t record )
{
   return file->headerLength + ( int64_t )( record - 1 ) * file->recordLength;
}

static int64_t recordLockOffset( const DBF_FILE *file, uint64_t record )
{
   if( file->lockDirection == 2 )
      return file->lockBase + recordOffset( file, record );
   return file->lockBase + IIF( file->lockDirection < 0, -( int64_t )record, ( int64_t )record );
}

static DBF_STATUS ready( const DBF_FILE *file )
{
   if( file == NULL || file->closed )
      return DBF_INVALID_STATE;
   return file->poisoned ? DBF_RECOVERY_REQUIRED : DBF_OK;
}

static void headerDrop( DBF_HEADER_LOCK *lock )
{
   if( lock->held )
   {
      int error = fsError();
      if( !fileLock( &lock->file->file, lock->file->lockBase, 1, FLX_EXCLUSIVE, 1 ) )
         lock->file->poisoned = 1;
      fsSetError( error );
   }
}

static DBF_STATUS headerEnter( DBF_FILE *file, DBF_HEADER_LOCK *lock )
{
   DBF_STATUS status = ready( file );

   if( status != DBF_OK )
      return status;
   lock->file = file;
   if( file->shared && !file->outerHeader )
   {
      if( !dbfLockWait( &file->file, file->lockBase, 1, FLX_EXCLUSIVE, DBF_LOCK_WAIT ) )
         return DBF_LOCK_FAILED;
      lock->held = 1;
   }
   return DBF_OK;
}

static DBF_STATUS headerLeave( DBF_HEADER_LOCK *lock, DBF_STATUS status )
{
   if( lock->held )
   {
      int error = fsError();
      if( !fileLock( &lock->file->file, lock->file->lockBase, 1, FLX_EXCLUSIVE, 1 ) )
      {
         lock->file->poisoned = 1;
         if( status == DBF_OK )
            return DBF_LOCK_FAILED;
      }
      else
         lock->held = 0;
      if( status != DBF_OK )
         fsSetError( error );
   }
   return status;
}

static int xdev7( unsigned char version )
{
   /* xDev 7: 0x04 without memo, 0x8C with a DBT memo */
   return version == 0x04 || version == 0x8C;
}

static DBF_STATUS headerValidate( const unsigned char *header )
{
   if( ( header[0] != 0x03 && header[0] != 0x83 && header[0] != 0xF5 && header[0] != 0xE5 && !xdev7( header[0] ) ) ||
       header[15] != 0 || ( header[28] & ~1 ) != 0 )
      return DBF_UNSUPPORTED_FORMAT;
   if( get16( header + 8 ) < ( xdev7( header[0] ) ? 117 : 65 ) || get16( header + 10 ) < 2 )
      return DBF_CORRUPT_FILE;
   return DBF_OK;
}

static DBF_STATUS refresh( DBF_FILE *file, int complete )
{
   unsigned char header[32];
   int64_t       size, payload, records, remainder;
   unsigned char end;
   DBF_STATUS    status = readAt( file, header, sizeof( header ), 0 );

   if( status != DBF_OK )
      return status;
   status = headerValidate( header );
   if( status != DBF_OK )
      return status;
   if( get16( header + 8 ) != file->headerLength || get16( header + 10 ) != file->recordLength ||
       header[29] != file->header[29] || header[0] != file->header[0] )
      return DBF_CORRUPT_FILE;
   if( file->shared && file->lockScheme == DB_DBFLOCK_VFP && header[28] != file->header[28] )
      return DBF_INVALID_STATE;
   size = fileSize( &file->file, 0 );
   if( size < 0 )
      return DBF_READ_ERROR;
   if( size < file->headerLength )
      return DBF_CORRUPT_FILE;
   if( size >= dataLimit( file ) )
      return DBF_UNSUPPORTED_FORMAT;
   payload = size - file->headerLength;
   records = payload / file->recordLength;
   remainder = payload % file->recordLength;
   if( records > UINT32_MAX )
      return DBF_CORRUPT_FILE;
   if( complete && remainder > 1 )
      return DBF_CORRUPT_FILE;
   if( complete && remainder == 1 )
   {
      status = readAt( file, &end, 1, size - 1 );
      if( status != DBF_OK )
         return status;
      if( end != 0x1A )
         return DBF_CORRUPT_FILE;
   }
   memcpy( file->header, header, sizeof( header ) );
   file->recordCount = ( uint32_t )records;
   return DBF_OK;
}

static void bufferDrop( DBF_TEXT *buffer )
{
   dbfTextClear( buffer );
}

static void fileDrop( DBF_FILE **owned )
{
   DBF_FILE *file = *owned;
   int         error = fsError();

   if( file != NULL )
   {
      dbfMemoDispose( file->memo );
      if( file->file.type != IT_NIL )
      {
         if( !file->closed )
            fileClose( &file->file );
         gcUnlock( file->file.u.pointer );
         ItemClear( &file->file );
      }
      while( file->locks != NULL )
      {
         DBF_RECORD_LOCK *entry = file->locks;
         file->locks = entry->next;
         xfree( entry );
      }
      if( file->path != NULL )
         xfree( file->path );
      if( file->temporary != NULL )
      {
         if( !file->keepTemporary )
            fsDelete( file->temporary );
         xfree( file->temporary );
      }
      xfree( file );
      *owned = NULL;
   }
   fsSetError( error );
}

static DBF_FILE *fileNew( void *handle, int shared, int readOnly, int scheme )
{
   DBF_FILE *file = ( DBF_FILE * )xgrab( sizeof( *file ) );

   memset( file, 0, sizeof( *file ) );
   ItemPutPtrGC( &file->file, handle );
   gcLock( handle );
   file->shared = shared;
   file->readOnly = readOnly;
   file->lockScheme = scheme;
   lockParameters( file );
   return file;
}

/* The memo type comes from the version byte of the table, whatever driver opens it */
static int headerMemo( unsigned char version )
{
   return version == 0x83 || version == 0x8C
             ? DB_MEMO_DBT
             : ( version == 0xF5 ? DB_MEMO_FPT : ( version == 0xE5 ? DB_MEMO_SMT : DB_MEMO_NONE ) );
}

static DBF_STATUS makeMemoPath( const char *path, int kind, DBF_TEXT *result )
{
   const char *base = path, *position, *extension;
   const char *suffix = kind == DB_MEMO_DBT ? ".dbt" : ( kind == DB_MEMO_FPT ? ".fpt" : ".smt" );
   size_t      length;
   for( position = path; *position; ++position )
      if( *position == '/' || *position == '\\' || *position == ':' )
         base = position + 1;
   extension = strrchr( base, '.' );
   length = extension != NULL ? ( size_t )( extension - path ) : strlen( path );
   result->data = ( char * )xgrab( length + 5 );
   memcpy( result->data, path, length );
   memcpy( result->data + length, suffix, 5 );
   result->length = length + 4;
   return xstricmp( result->data, path ) == 0 ? DBF_INVALID_ARGUMENT : DBF_OK;
}

static DBF_STATUS create( const DBF_CREATE_OPTIONS *options, const DBF_SCHEMA *schema )
{
   DBF_FILE *file __attribute__( ( cleanup( fileDrop ) ) ) = NULL;
   DBF_TEXT    buffer __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   DBF_TEXT    memoPath __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   /* New files are always xDev 7: 68-byte header, 48-byte descriptors, DBT memo */
   size_t       headerLength = 69 + schema->count * 48;
   size_t       i;
   DBF_STATUS   status;
   void        *handle;
   int          kind = DB_MEMO_DBT, hasMemo = 0;

#if !DBF_PLATFORM
   return DBF_UNSUPPORTED_OPERATION;
#endif
   if( headerLength > UINT16_MAX )
      return DBF_INVALID_SCHEMA;
   for( i = 0; i < schema->count; ++i )
   {
      const DBF_FIELD *field = &schema->fields[i];
      if( field->type == DBF_MEMO || field->type == DBF_PICTURE )
      {
         if( field->length != 10 )
            return DBF_UNSUPPORTED_FORMAT;
         hasMemo = 1;
      }
   }
   if( hasMemo )
   {
      status = makeMemoPath( options->path, kind, &memoPath );
      if( status != DBF_OK )
         return status;
   }
   buffer.data = ( char * )xgrab( headerLength + 1 );
   memset( buffer.data, 0, headerLength + 1 );
   buffer.data[0] = ( char )( hasMemo ? 0x8C : 0x04 );
   headerDate( ( unsigned char * )buffer.data );
   put16( ( unsigned char * )buffer.data + 8, ( uint16_t )headerLength );
   put16( ( unsigned char * )buffer.data + 10, ( uint16_t )schema->recordLength );
   buffer.data[29] = 0; /* xDev 7 stores UTF-8 exclusively */
   for( i = 0; i < schema->count; ++i )
   {
      const DBF_FIELD   *field = &schema->fields[i];
      unsigned char     *descriptor = ( unsigned char * )buffer.data + 68 + i * 48;

      memcpy( descriptor, field->name, strlen( field->name ) );
      /* Binary memo (P) is stored with the xDev 7 type B */
      descriptor[32] = ( unsigned char )IIF( field->type == DBF_PICTURE, 'B', field->type );
      descriptor[33] = ( unsigned char )field->length;
      descriptor[34] = field->decimals;
   }
   buffer.data[68 + schema->count * 48] = 0x0D;
   buffer.data[headerLength] = 0x1A;
   handle = fileCreate( options->path, FC_NORMAL );
   if( handle == NULL )
      return DBF_CREATE_ERROR;
   file = fileNew( handle, 0, 0, DB_DBFLOCK_CLIPPER );
   status = writeAt( file, buffer.data, headerLength + 1, 0 );
   if( status == DBF_OK && !fileCommit( &file->file ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK && hasMemo )
      status = dbfMemoCreate( memoPath.data, kind, 1, &file->memo );
   if( status != DBF_OK )
   {
      file->poisoned = 1;
      return status;
   }
   file->closed = 1;
   status = dbfMemoClose( file->memo );
   if( !fileClose( &file->file ) )
      status = DBF_CLOSE_ERROR;
   return status;
}

static DBF_STATUS tableOpen( DBF area, const DBF_OPEN_OPTIONS *options )
{
   DBF_TEXT          buffer __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   DBF_TEXT          specifications __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   DBF_TEXT          names __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   DBF_TEXT          memoPath __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   DBF_HEADER_LOCK   guard __attribute__( ( cleanup( headerDrop ) ) ) = { NULL, 0 };
   DBF_FILE         *file;
   DBF_FIELD_SPEC   *fields;
   DBF_STATUS        status;
   size_t count = 0, capacity, position, i, start, descriptorSize, nameBytes, nameSize, typeOffset, lengthOffset;
   void  *handle;
   int    kind;

#if !DBF_PLATFORM
   return DBF_UNSUPPORTED_OPERATION;
#endif
   handle = fileOpen( options->path, ( options->readOnly ? FO_READ : FO_READWRITE ) |
                                          ( options->shared ? FO_DENYNONE : FO_EXCLUSIVE ) );
   if( handle == NULL )
      return DBF_OPEN_ERROR;
   file = fileNew( handle, options->shared != 0, options->readOnly != 0, area->lockScheme );
   file->lockRetry = area->driver->lockRetry;
   file->setHeader = area->driver->setHeader;
   dbfAreaSetStorage( area, file );
   file->path = fileDefName( options->path );
   status = readAt( file, file->header, sizeof( file->header ), 0 );
   if( status != DBF_OK )
      return status;
   lockParameters( file );
   status = headerEnter( file, &guard );
   if( status != DBF_OK )
      return status;
   status = readAt( file, file->header, sizeof( file->header ), 0 );
   if( status != DBF_OK )
      return status;
   status = headerValidate( file->header );
   if( status != DBF_OK )
      return status;
   area->structuralIndex = strcmp( options->driver, "DBFCDX" ) == 0 && ( file->header[28] & 1 );
   if( area->structuralIndex && options->indexBindings == NULL )
      return DBF_INDEX_EXPRESSION_REQUIRED;
   kind = headerMemo( file->header[0] );
   if( file->header[29] != 0 )
      return DBF_UNSUPPORTED_FORMAT;
   file->headerLength = get16( file->header + 8 );
   file->recordLength = get16( file->header + 10 );
   status = refresh( file, 1 );
   if( status != DBF_OK )
      return status;
   /* Descriptor layout depends on the version: classic 32 bytes from 32, xDev 7 48 bytes from 68 */
   if( xdev7( file->header[0] ) )
   {
      start = 68;
      descriptorSize = 48;
      nameBytes = nameSize = 32;
      typeOffset = 32;
      lengthOffset = 33;
   }
   else
   {
      start = 32;
      descriptorSize = 32;
      nameBytes = 11;
      nameSize = 10;
      typeOffset = 11;
      lengthOffset = 16;
   }
   buffer.length = file->headerLength - start;
   buffer.data = ( char * )xgrab( buffer.length );
   status = readAt( file, buffer.data, buffer.length, start );
   if( status != DBF_OK )
      return status;
   capacity = ( buffer.length - 1 ) / descriptorSize;
   specifications.data = ( char * )xgrab( capacity * sizeof( DBF_FIELD_SPEC ) );
   names.data = ( char * )xgrab( capacity * ( DBF_MAX_FIELD_NAME + 1 ) );
   fields = ( DBF_FIELD_SPEC * )specifications.data;
   position = 0;
   while( position < buffer.length && ( unsigned char )buffer.data[position] != 0x0D )
   {
      unsigned char *descriptor = ( unsigned char * )buffer.data + position;
      char          *name = names.data + count * ( DBF_MAX_FIELD_NAME + 1 );
      size_t         nameLength = 0;

      if( count >= capacity || buffer.length - position < descriptorSize + 1 )
         return DBF_CORRUPT_FILE;
      while( nameLength < nameBytes && descriptor[nameLength] != 0 )
         ++nameLength;
      if( nameLength == 0 || nameLength > nameSize )
         return DBF_CORRUPT_FILE;
      if( descriptorSize == 32 && descriptor[18] != 0 )
         return DBF_UNSUPPORTED_FORMAT;
      memcpy( name, descriptor, nameLength );
      name[nameLength] = '\0';
      fields[count].name = name;
      fields[count].type = ( DBF_FIELD_TYPE )descriptor[typeOffset];
      if( descriptorSize == 48 && fields[count].type == DBF_PICTURE )
         return DBF_UNSUPPORTED_FORMAT;
      if( descriptorSize == 48 && descriptor[typeOffset] == 'B' )
         fields[count].type = DBF_PICTURE;
      if( fields[count].type != DBF_CHARACTER && fields[count].type != DBF_NUMERIC &&
          fields[count].type != DBF_DATE && fields[count].type != DBF_LOGICAL && fields[count].type != DBF_MEMO &&
          fields[count].type != DBF_PICTURE )
         return DBF_UNSUPPORTED_FORMAT;
      fields[count].length = descriptor[lengthOffset];
      fields[count].decimals = descriptor[lengthOffset + 1];
      if( fields[count].type == DBF_MEMO || fields[count].type == DBF_PICTURE )
      {
         if( kind == DB_MEMO_NONE ||
             ( kind != DB_MEMO_FPT &&
               ( fields[count].length != 10 || ( fields[count].type == DBF_PICTURE && descriptorSize == 32 ) ) ) )
            return DBF_UNSUPPORTED_FORMAT;
      }
      ++count;
      position += descriptorSize;
   }
   if( position >= buffer.length || count == 0 )
      return DBF_CORRUPT_FILE;
   for( i = position + 1; i < buffer.length; ++i )
   {
      if( buffer.data[i] != 0 )
         return DBF_UNSUPPORTED_FORMAT;
   }
   status = dbfAreaDefine( area, fields, count, file->recordCount );
   if( status != DBF_OK )
      return status == DBF_INVALID_SCHEMA ? DBF_UNSUPPORTED_FORMAT : status;
   if( area->schema->recordLength != file->recordLength )
      return DBF_CORRUPT_FILE;
   if( kind != DB_MEMO_NONE )
   {
      status = makeMemoPath( options->path, kind, &memoPath );
      if( status == DBF_OK )
         status = dbfMemoOpen( memoPath.data, kind, xdev7( file->header[0] ), options->shared, options->readOnly,
                               &file->memo );
      if( status != DBF_OK )
         return status;
   }
   return headerLeave( &guard, DBF_OK );
}

DBF_STATUS dbfFileIndexFlag( DBF area, int present )
{
   DBF_FILE         *file = ( DBF_FILE * )area->storage;
   DBF_HEADER_LOCK   guard __attribute__( ( cleanup( headerDrop ) ) ) = { NULL, 0 };
   DBF_STATUS        status;
   if( file->shared && ( file->header[28] & 1 ) != ( present != 0 ) )
      return DBF_SHARED_OPERATION;
   status = headerEnter( file, &guard );
   if( status == DBF_OK )
   {
      file->header[28] = ( unsigned char )present;
      status = writeAt( file, file->header + 28, 1, 28 );
      if( status == DBF_OK && !fileCommit( &file->file ) )
         status = DBF_WRITE_ERROR;
      status = headerLeave( &guard, status );
      if( status == DBF_OK )
         lockParameters( file );
   }
   return status;
}

DBF_STATUS dbfFileLockScheme( DBF area, int scheme )
{
   DBF_FILE *file = ( DBF_FILE * )area->storage;
   if( scheme < DB_DBFLOCK_CLIPPER || scheme > DB_DBFLOCK_CLIPPER2 )
      return DBF_INVALID_ARGUMENT;
   if( file->locks != NULL || file->fileLocked || area->indexes != NULL || file->outerHeader )
      return DBF_INVALID_STATE;
   file->lockScheme = area->lockScheme = scheme;
   lockParameters( file );
   return DBF_OK;
}

DBF_STATUS dbfFileEnter( DBF area, DBF_FILE_GUARD *guard )
{
   DBF_FILE *file;
   if( area->driver->operations.write != dbfFileDriver.write )
      return DBF_OK;
   file = ( DBF_FILE * )area->storage;
   guard->storage = file;
   if( file->shared && !file->outerHeader )
   {
      if( !dbfLockWait( &file->file, file->lockBase, 1, FLX_EXCLUSIVE, DBF_LOCK_WAIT ) )
         return DBF_LOCK_FAILED;
      file->outerHeader = guard->held = 1;
   }
   return DBF_OK;
}

void dbfFileLeave( DBF_FILE_GUARD *guard )
{
   if( guard->held )
   {
      DBF_FILE *file = ( DBF_FILE * )guard->storage;
      int         error = fsError();
      if( !fileLock( &file->file, file->lockBase, 1, FLX_EXCLUSIVE, 1 ) )
         file->poisoned = 1;
      file->outerHeader = guard->held = 0;
      fsSetError( error );
   }
}

static DBF_STATUS headerFlush( DBF_FILE *file );

static DBF_STATUS tableClose( DBF area )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = DBF_OK, memoStatus;

   if( file == NULL || file->closed )
      return DBF_INVALID_STATE;
   // A header left pending by DB_SETHEADER_* is always written on close
   if( file->headerPending )
   {
      status = headerFlush( file );
      if( status == DBF_OK && !fileCommit( &file->file ) )
         status = DBF_WRITE_ERROR;
   }
   file->closed = 1;
   memoStatus = dbfMemoClose( file->memo );
   if( status == DBF_OK )
      status = memoStatus;
   if( !fileClose( &file->file ) )
      status = DBF_CLOSE_ERROR;
   return status;
}

static void dispose( DBF area )
{
   DBF_FILE *file = ( DBF_FILE * )dbfAreaStorage( area );

   dbfAreaSetStorage( area, NULL );
   fileDrop( &file );
}

static DBF_STATUS tableSync( DBF area )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );

   if( status != DBF_OK || file->readOnly )
      return status;
   if( file->setHeader & DB_SETHEADER_COMMIT )
   {
      status = headerFlush( file );
      if( status != DBF_OK )
         return status;
   }
   status = dbfMemoSync( file->memo );
   if( status != DBF_OK )
   {
      file->poisoned = 1;
      return status;
   }
   if( !fileCommit( &file->file ) )
   {
      file->poisoned = 1;
      return DBF_WRITE_ERROR;
   }
   return DBF_OK;
}

static DBF_STATUS tableCount( DBF area, uint64_t *count )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );

   /* An exclusive table changes only through this process, so its record count is already known */
   if( status == DBF_OK && file->shared )
      status = refresh( file, file->outerHeader );
   if( status == DBF_OK )
      *count = file->recordCount;
   return status;
}

static DBF_RECORD_LOCK *findLock( DBF_FILE *file, uint64_t record )
{
   DBF_RECORD_LOCK *entry;

   for( entry = file->locks; entry != NULL; entry = entry->next )
   {
      if( entry->record == record )
         return entry;
   }
   return NULL;
}

static DBF_STATUS checkWrite( DBF area, uint64_t record )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );

   if( status != DBF_OK )
      return status;
   if( file->readOnly )
      return DBF_READ_ONLY;
   if( file->shared && !file->fileLocked && findLock( file, record ) == NULL )
      return DBF_RECORD_UNLOCKED;
   return DBF_OK;
}

static DBF_STATUS tableRead( DBF area, uint64_t record, char *buffer, size_t length )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );

   if( status != DBF_OK )
      return status;
   if( record == 0 || record > file->recordCount || length != file->recordLength )
      return DBF_INVALID_RECORD;
   return readAt( file, buffer, length, recordOffset( file, record ) );
}

// Byte 14 (incomplete transaction) is always cleared; a flag left by an older version must not block the table
static DBF_STATUS publish( DBF_FILE *file, uint32_t count )
{
   unsigned char header[32];
   DBF_STATUS    status;

   memcpy( header, file->header, sizeof( header ) );
   headerDate( header );
   put32( header + 4, count );
   header[14] = 0;
   status = writeAt( file, header, sizeof( header ), 0 );
   if( status == DBF_OK )
   {
      memcpy( file->header, header, sizeof( header ) );
      file->recordCount = count;
   }
   return status;
}

// Writes a header left pending by DB_SETHEADER_*, with the record count taken again from the file size
static DBF_STATUS headerFlush( DBF_FILE *file )
{
   DBF_HEADER_LOCK   guard __attribute__( ( cleanup( headerDrop ) ) ) = { NULL, 0 };
   DBF_STATUS        status;

   if( !file->headerPending || file->readOnly || file->poisoned )
      return DBF_OK;
   status = headerEnter( file, &guard );
   if( status == DBF_OK )
      status = refresh( file, 1 );
   if( status == DBF_OK )
      status = publish( file, file->recordCount );
   if( status == DBF_OK )
      file->headerPending = 0;
   return headerLeave( &guard, status );
}

// DB_SETHEADER_*: WRITE writes the header at once; otherwise it waits for DbCommit() (COMMIT) or close
static DBF_STATUS headerChanged( DBF_FILE *file, uint32_t count )
{
   if( file->setHeader & DB_SETHEADER_WRITE )
      return publish( file, count );
   file->recordCount = count;
   file->headerPending = 1;
   return DBF_OK;
}

static DBF_STATUS tableWrite( DBF area, uint64_t record, const char *buffer, size_t length )
{
   DBF_FILE         *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_HEADER_LOCK   guard __attribute__( ( cleanup( headerDrop ) ) ) = { NULL, 0 };
   DBF_STATUS        status = checkWrite( area, record );

   if( status != DBF_OK )
      return status;
   if( length != file->recordLength || ( buffer[0] != ' ' && buffer[0] != '*' ) )
      return DBF_INVALID_RECORD;
   status = headerEnter( file, &guard );
   if( status == DBF_OK && file->shared )
      status = refresh( file, 1 );
   if( status != DBF_OK )
      return headerLeave( &guard, status );
   if( record == 0 || record > file->recordCount )
      return headerLeave( &guard, DBF_INVALID_RECORD );
   // No forced write to disk here: other processes see the data at once, durability comes from DbCommit()
   status = writeAt( file, buffer, length, recordOffset( file, record ) );
   if( status == DBF_OK && ( file->setHeader & DB_SETHEADER_REPLACE ) )
      status = headerChanged( file, file->recordCount );
   if( status != DBF_OK )
      file->poisoned = 1;
   return headerLeave( &guard, status );
}

static DBF_STATUS lockRecord( DBF_FILE *file, uint64_t record )
{
   DBF_RECORD_LOCK *entry;

   if( !file->shared || file->fileLocked || findLock( file, record ) != NULL )
      return DBF_OK;
   entry = ( DBF_RECORD_LOCK * )xgrab( sizeof( *entry ) );
   if( !dbfLockWait( &file->file, recordLockOffset( file, record ), 1, FLX_EXCLUSIVE, file->lockRetry ) )
   {
      xfree( entry );
      return DBF_LOCK_FAILED;
   }
   entry->record = record;
   entry->next = NULL;
   {
      DBF_RECORD_LOCK **position = &file->locks;
      while( *position != NULL )
         position = &( *position )->next;
      *position = entry;
   }
   return DBF_OK;
}

// DBI_SETHEADER: returns the current header mode and sets a new one (a negative mode keeps it)
DBF_STATUS dbfFileSetHeader( DBF area, int mode, int *previous )
{
   DBF_FILE    *file;
   DBF_STATUS status;

   if( area->driver->operations.write != dbfFileDriver.write )
      return DBF_UNSUPPORTED_OPERATION;
   file = ( DBF_FILE * )area->storage;
   status = ready( file );
   if( status != DBF_OK )
      return status;
   *previous = file->setHeader;
   if( mode >= 0 )
      file->setHeader = mode;
   return DBF_OK;
}

// DBI_LOCKTEST: 1 when another process holds the record lock (record 0: the file lock), else 0
DBF_STATUS dbfFileLockTest( DBF area, uint64_t record, int *locked )
{
   DBF_FILE    *file;
   DBF_STATUS   status;
   int64_t      offset, length;

   *locked = 0;
   if( area->driver->operations.write != dbfFileDriver.write )
      return DBF_UNSUPPORTED_OPERATION;
   file = ( DBF_FILE * )area->storage;
   status = ready( file );
   if( status != DBF_OK || !file->shared || file->fileLocked )
      return status;
   if( record != 0 )
   {
      if( findLock( file, record ) != NULL )
         return DBF_OK;
      offset = recordLockOffset( file, record );
      length = 1;
   }
   else
   {
      offset = fileLockOffset( file );
      length = file->lockLength;
   }
   if( !fileLock( &file->file, offset, length, FLX_EXCLUSIVE | FLX_NO_WAIT, 0 ) )
      *locked = 1;
   else if( !fileLock( &file->file, offset, length, FLX_EXCLUSIVE, 1 ) )
   {
      file->poisoned = 1;
      return DBF_LOCK_FAILED;
   }
   return DBF_OK;
}

static DBF_STATUS append( DBF area, const char *buffer, size_t length, uint64_t *record )
{
   DBF_FILE         *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_HEADER_LOCK   guard __attribute__( ( cleanup( headerDrop ) ) ) = { NULL, 0 };
   DBF_STATUS        status;
   uint64_t          next;
   unsigned char     end = 0x1A;
   int64_t           offset;

   if( file->readOnly )
      return DBF_READ_ONLY;
   if( length != file->recordLength || buffer[0] != ' ' )
      return DBF_INVALID_RECORD;
   status = headerEnter( file, &guard );
   if( status == DBF_OK && file->shared )
      status = refresh( file, 1 );
   if( status != DBF_OK )
      return headerLeave( &guard, status );
   next = ( uint64_t )file->recordCount + 1;
   offset = recordOffset( file, next );
   if( next > UINT32_MAX || offset + file->recordLength + 1 >= dataLimit( file ) ||
       ( file->lockDirection != 2 && next > ( uint64_t )file->lockLength ) )
      return headerLeave( &guard, DBF_FIELD_OVERFLOW );
   status = lockRecord( file, next );
   if( status != DBF_OK )
      return headerLeave( &guard, status );
   status = writeAt( file, buffer, length, offset );
   if( status == DBF_OK )
      status = writeAt( file, &end, 1, offset + file->recordLength );
   if( status == DBF_OK )
      status = headerChanged( file, ( uint32_t )next );
   if( status != DBF_OK )
      file->poisoned = 1;
   status = headerLeave( &guard, status );
   if( status == DBF_OK )
      *record = next;
   return status;
}

static DBF_STATUS unlock( DBF area, uint64_t record )
{
   DBF_FILE           *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_RECORD_LOCK **position = &file->locks;

   while( *position != NULL )
   {
      DBF_RECORD_LOCK *entry = *position;
      if( record == 0 || entry->record == record )
      {
         if( !fileLock( &file->file, recordLockOffset( file, entry->record ), 1, FLX_EXCLUSIVE, 1 ) )
            return DBF_LOCK_FAILED;
         *position = entry->next;
         xfree( entry );
      }
      else
         position = &entry->next;
   }
   if( record == 0 && file->fileLocked )
   {
      if( !fileLock( &file->file, fileLockOffset( file ), file->lockLength, FLX_EXCLUSIVE, 1 ) )
         return DBF_LOCK_FAILED;
      file->fileLocked = 0;
   }
   return DBF_OK;
}

static DBF_STATUS tableLock( DBF area, uint64_t record )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS   status = ready( file );
   uint64_t     count;

   if( status != DBF_OK )
      return status;
   if( record != 0 )
   {
      status = tableCount( area, &count );
      if( status != DBF_OK )
         return status;
      if( record > count )
         return DBF_INVALID_RECORD;
      return lockRecord( file, record );
   }
   if( !file->shared || file->fileLocked )
      return DBF_OK;
   status = unlock( area, 0 );
   if( status != DBF_OK )
      return status;
   if( !dbfLockWait( &file->file, fileLockOffset( file ), file->lockLength, FLX_EXCLUSIVE, file->lockRetry ) )
      return DBF_LOCK_FAILED;
   file->fileLocked = 1;
   return DBF_OK;
}

static DBF_STATUS isLocked( DBF area, uint64_t record, int *locked )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );

   if( status == DBF_OK )
      *locked = record != 0 && record <= file->recordCount &&
                ( !file->shared || file->fileLocked || findLock( file, record ) != NULL );
   return status;
}

static void memoPackDrop( DBF_MEMO_PACK **pack )
{
   dbfMemoPackDispose( *pack );
}

static DBF_STATUS compact( DBF area, int removeDeleted )
{
   DBF_FILE        *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_FILE        *staged __attribute__( ( cleanup( fileDrop ) ) ) = NULL;
   DBF_MEMO_PACK   *memo __attribute__( ( cleanup( memoPackDrop ) ) ) = NULL;
   DBF_TEXT         buffer __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   DBF_TEXT         current __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   char            *path;
   void            *handle;
   uint64_t         source;
   uint32_t         destination = 0;
   unsigned char    end = 0x1A;
   int64_t          size, offset;
   DBF_STATUS       status = ready( file );

   if( status != DBF_OK )
      return status;
   if( file->readOnly )
      return DBF_READ_ONLY;
   if( file->shared )
      return DBF_SHARED_OPERATION;
   status = refresh( file, 1 );
   if( status != DBF_OK || file->memo == NULL )
      return status;
   status = dbfMemoPackBegin( file->memo, &memo );
   if( status != DBF_OK )
      return status;
   handle = fileTemp( &path, "", "xdev-dbf-pack-", ".dbf", FC_NORMAL );
   if( handle == NULL )
      return DBF_CREATE_ERROR;
   staged = fileNew( handle, 0, 0, file->lockScheme );
   staged->temporary = path;
   staged->headerLength = file->headerLength;
   staged->recordLength = file->recordLength;
   buffer.length = file->headerLength > file->recordLength ? file->headerLength : file->recordLength;
   if( buffer.length < 32768 )
      buffer.length = 32768;
   buffer.data = ( char * )xgrab( buffer.length );
   if( !removeDeleted && !area->state.eof )
      current.data = ( char * )xgrab( file->recordLength );
   status = readAt( file, buffer.data, file->headerLength, 0 );
   if( status != DBF_OK )
      return status;
   memcpy( staged->header, buffer.data, sizeof( staged->header ) );
   status = writeAt( staged, buffer.data, file->headerLength, 0 );
   if( status != DBF_OK )
      return status;
   for( source = 1; source <= file->recordCount; ++source )
   {
      size_t i;
      status = readAt( file, buffer.data, file->recordLength, recordOffset( file, source ) );
      if( status != DBF_OK )
         return status;
      if( buffer.data[0] != ' ' && buffer.data[0] != '*' )
         return DBF_INVALID_RECORD;
      if( removeDeleted && buffer.data[0] == '*' )
         continue;
      for( i = 0; i < area->schema->count; ++i )
      {
         const DBF_FIELD *field = &area->schema->fields[i];
         if( field->type == DBF_MEMO || field->type == DBF_PICTURE )
         {
            status = dbfMemoPackField( memo, field, buffer.data );
            if( status != DBF_OK )
               return status;
         }
      }
      ++destination;
      if( current.data != NULL && source == area->state.record )
      {
         memcpy( current.data, buffer.data, file->recordLength );
         current.length = file->recordLength;
      }
      status = writeAt( staged, buffer.data, file->recordLength, recordOffset( staged, destination ) );
      if( status != DBF_OK )
         return status;
   }
   if( current.data != NULL && current.length == 0 )
      return DBF_INVALID_RECORD;
   size = staged->headerLength + ( int64_t )destination * staged->recordLength + 1;
   status = writeAt( staged, &end, 1, size - 1 );
   if( status == DBF_OK )
      status = publish( staged, destination );
   if( status == DBF_OK && !fileCommit( &staged->file ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK )
      status = dbfMemoPackSeal( memo );
   if( status != DBF_OK )
      return status;

   status = dbfMemoPackApply( memo );
   for( offset = 0; status == DBF_OK && offset < size; )
   {
      size_t bytes = ( uint64_t )( size - offset ) < buffer.length ? ( size_t )( size - offset ) : buffer.length;
      status = readAt( staged, buffer.data, bytes, offset );
      if( status == DBF_OK )
         status = writeAt( file, buffer.data, bytes, offset );
      offset += ( int64_t )bytes;
   }
   if( status == DBF_OK && !fileTrunc( &file->file, size ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK && !fileCommit( &file->file ) )
      status = DBF_WRITE_ERROR;
   if( status != DBF_OK )
   {
      staged->keepTemporary = 1;
      dbfMemoPackKeep( memo );
      file->poisoned = 1;
   }
   else
   {
      memcpy( file->header, staged->header, sizeof( file->header ) );
      file->recordCount = destination;
      if( current.length != 0 )
         memcpy( area->record, current.data, current.length );
      if( removeDeleted )
      {
         memset( area->record, ' ', area->schema->recordLength );
         for( source = 0; source < area->schema->count; ++source )
         {
            const DBF_FIELD *field = &area->schema->fields[source];
            if( ( field->type == DBF_MEMO || field->type == DBF_PICTURE ) && field->length == 4 )
               memset( area->record + field->offset, 0, field->length );
         }
         area->state.record = ( uint64_t )destination + 1;
         area->state.recordCount = destination;
         area->state.bof = area->state.eof = 1;
         area->state.found = area->state.deleted = 0;
      }
   }
   return status;
}

static DBF_STATUS reorganize( DBF area, int pack )
{
   DBF_FILE     *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_TEXT      buffer __attribute__( ( cleanup( bufferDrop ) ) ) = { NULL, 0 };
   uint32_t      source, destination = 0;
   unsigned char end = 0x1A;
   int64_t       endOffset;
   DBF_STATUS    status = ready( file );

   if( status != DBF_OK )
      return status;
   if( file->readOnly )
      return DBF_READ_ONLY;
   if( file->shared )
      return DBF_SHARED_OPERATION;
   status = refresh( file, 1 );
   if( status != DBF_OK )
      return status;
   buffer.data = ( char * )xgrab( file->recordLength );
   if( pack )
   {
      for( source = 1; source <= file->recordCount; ++source )
      {
         status = readAt( file, buffer.data, file->recordLength, recordOffset( file, source ) );
         if( status != DBF_OK )
            return status;
         if( buffer.data[0] != ' ' && buffer.data[0] != '*' )
            return DBF_INVALID_RECORD;
      }
   }
   if( pack )
   {
      for( source = 1; source <= file->recordCount; ++source )
      {
         status = readAt( file, buffer.data, file->recordLength, recordOffset( file, source ) );
         if( status != DBF_OK )
            break;
         if( buffer.data[0] != ' ' && buffer.data[0] != '*' )
         {
            status = DBF_INVALID_RECORD;
            break;
         }
         if( buffer.data[0] == ' ' )
         {
            ++destination;
            if( destination != source )
               status = writeAt( file, buffer.data, file->recordLength, recordOffset( file, destination ) );
            if( status != DBF_OK )
               break;
         }
      }
   }
   endOffset = file->headerLength + ( int64_t )destination * file->recordLength;
   if( status == DBF_OK )
      status = writeAt( file, &end, 1, endOffset );
   if( status == DBF_OK && !fileTrunc( &file->file, endOffset + 1 ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK && !fileCommit( &file->file ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK )
      status = publish( file, destination );
   if( status == DBF_OK && !fileCommit( &file->file ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK && !pack )
      status = dbfMemoZap( file->memo );
   if( status != DBF_OK )
      file->poisoned = 1;
   return status;
}

static DBF_STATUS tablePack( DBF area )
{
   DBF_FILE *file = ( DBF_FILE * )dbfAreaStorage( area );
   if( file != NULL && file->memo != NULL )
      return compact( area, 1 );
   return reorganize( area, 1 );
}

static DBF_STATUS zap( DBF area )
{
   return reorganize( area, 0 );
}

static DBF_STATUS info( DBF area, int selector, ITEM *result )
{
   DBF_FILE          *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_RECORD_LOCK   *entry;
   ITEM               value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t             count = 0, index = 1;
   DBF_STATUS         status = ready( file );

   if( status != DBF_OK )
      return status;
   switch( selector )
   {
      case DBI_GETHEADERSIZE:
         value.type = IT_INTEGER;
         value.u.integer = file->headerLength;
         break;
      case DBI_LASTUPDATE:
      {
         uint64_t records;
         int      year, month, day;
         long     julian = 0;
         status = tableCount( area, &records );
         if( status != DBF_OK )
            return status;
         value.type = IT_DATE;
         if( file->header[2] >= 1 && file->header[2] <= 12 && file->header[3] >= 1 && file->header[3] <= 31 )
         {
            julian = dateEncode( file->header[1] + 1900, file->header[2], file->header[3] );
            dateDecode( julian, &year, &month, &day );
            if( year != file->header[1] + 1900 || month != file->header[2] || day != file->header[3] )
               julian = 0;
         }
         value.u.integer = julian;
         break;
      }
      case DBI_FILEHANDLE:
         value.type = IT_INTEGER;
         value.u.integer = fileHandle( &file->file );
         break;
      case DBI_FULLPATH: ItemPutStringBuffer( &value, xstrdup( file->path ), strlen( file->path ) ); break;
      case DBI_TABLEEXT: ItemPutStringBuffer( &value, xstrdup( ".dbf" ), 4 ); break;
      case DBI_MEMOTYPE:
      case DBI_MEMOBLOCKSIZE:
      case DBI_MEMOHANDLE:
      case DBI_MEMOVERSION:
      case DBI_MEMOEXT: return dbfMemoInfo( file->memo, selector, result );
      case DBI_MEMOPACK:
         status = compact( area, 0 );
         if( status != DBF_OK )
            return status;
         break;
      case DBI_TABLETYPE:
         value.type = IT_INTEGER;
         value.u.integer = DB_DBF_STD;
         break;
      case DBI_DB_VERSION:
      {
         const char *format = IIF( xdev7( file->header[0] ), "xDev 7", "DBF" );
         ItemPutStringBuffer( &value, xstrdup( format ), strlen( format ) );
         break;
      }
      case DBI_VALIDBUFFER:
         value.type = IT_LOGICAL;
         value.u.logical = 1;
         break;
      case DBI_ISTEMPORARY:
      case DBI_ISENCRYPTED:
         value.type = IT_LOGICAL;
         value.u.logical = 0;
         break;
      case DBI_ISFLOCK:
         value.type = IT_LOGICAL;
         value.u.logical = file->fileLocked;
         break;
      case DBI_LOCKOFFSET:
         value.type = IT_INTEGER;
         value.u.integer = file->lockBase;
         break;
      case DBI_LOCKSCHEME:
         value.type = IT_INTEGER;
         value.u.integer = file->lockScheme;
         break;
      case DBI_LOCKCOUNT:
      case DBI_GETLOCKARRAY:
         for( entry = file->locks; entry != NULL; entry = entry->next )
            ++count;
         if( selector == DBI_LOCKCOUNT )
         {
            value.type = IT_INTEGER;
            value.u.integer = ( int64_t )count;
         }
         else
         {
            ArrayNew( &value, ( int64_t )count );
            for( entry = file->locks; entry != NULL; entry = entry->next )
               ArraySetNInt( &value, index++, ( int64_t )entry->record );
         }
         break;
      default: return DBF_UNSUPPORTED_OPERATION;
   }
   ItemCopy( result, &value );
   return DBF_OK;
}

static DBF_STATUS memoRead( DBF area, const DBF_FIELD *field, const char *record, DBF_TEXT *result,
                            int *binary )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );
   if( status != DBF_OK )
      return status;
   return dbfMemoRead( file->memo, field, record, result, binary );
}

static DBF_STATUS memoWrite( DBF area, const DBF_FIELD *field, const char *data, size_t length, char *pointer )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = checkWrite( area, area->state.record );
   if( status == DBF_OK )
      status = dbfMemoWrite( file->memo, field, data, length, pointer );
   if( status == DBF_WRITE_ERROR || status == DBF_RECOVERY_REQUIRED )
      file->poisoned = 1;
   return status;
}

static DBF_STATUS memoExport( DBF area, const DBF_FIELD *field, const ITEM *target )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );
   if( status != DBF_OK )
      return status;
   return dbfMemoExport( file->memo, field, area->record, target );
}

static DBF_STATUS memoImport( DBF area, const DBF_FIELD *field, const ITEM *source, uint64_t length,
                              char *pointer )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = checkWrite( area, area->state.record );
   if( status == DBF_OK )
      status = dbfMemoImport( file->memo, field, source, length, pointer );
   if( status == DBF_WRITE_ERROR || status == DBF_RECOVERY_REQUIRED )
      file->poisoned = 1;
   return status;
}

static DBF_STATUS memoValueRead( DBF area, const DBF_FIELD *field, ITEM *result )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = ready( file );
   if( status != DBF_OK )
      return status;
   return dbfMemoReadValue( file->memo, field, area->record, result );
}

static DBF_STATUS memoValueWrite( DBF area, const DBF_FIELD *field, const ITEM *value, char *pointer )
{
   DBF_FILE    *file = ( DBF_FILE * )dbfAreaStorage( area );
   DBF_STATUS status = checkWrite( area, area->state.record );
   if( status == DBF_OK )
      status = dbfMemoWriteValue( file->memo, field, value, pointer );
   if( status == DBF_WRITE_ERROR || status == DBF_RECOVERY_REQUIRED )
      file->poisoned = 1;
   return status;
}

const DBF_DRIVER dbfFileDriver = { .abi = DBF_DRIVER_ABI,
                                       .name = "DBF",
                                       .open = tableOpen,
                                       .close = tableClose,
                                       .dispose = dispose,
                                       .sync = tableSync,
                                       .read = tableRead,
                                       .write = tableWrite,
                                       .append = append,
                                       .create = create,
                                       .recordCount = tableCount,
                                       .checkWrite = checkWrite,
                                       .lock = tableLock,
                                       .unlock = unlock,
                                       .isLocked = isLocked,
                                       .pack = tablePack,
                                       .zap = zap,
                                       .info = info,
                                       .memoRead = memoRead,
                                       .memoWrite = memoWrite,
                                       .memoExport = memoExport,
                                       .memoImport = memoImport,
                                       .memoValueRead = memoValueRead,
                                       .memoValueWrite = memoValueWrite };
