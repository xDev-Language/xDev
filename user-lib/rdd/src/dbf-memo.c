/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-memo.c
 *
 */

#include "dbf-internal.h"

#include <xdev/dbinfo.ch>
#include <xdev/fileio.ch>
#include <string.h>

struct DBF_MEMO_FILE
{
   ITEM          file;
   uint32_t      blockSize;
   uint32_t      firstBlock;
   int           kind;
   int           version;
   int           blockHeaders;
   unsigned char name[8];
   int           shared;
   int           readOnly;
   int           closed;
   int           poisoned;
};

typedef struct
{
   DBF_MEMO_FILE *memo;
   int              held;
   int              type;
} DBF_MEMO_LOCK;

typedef struct DBF_MEMO_MOVE
{
   struct DBF_MEMO_MOVE *next;
   uint32_t                 block;
   uint32_t                 length;
   uint32_t                 type;
   uint32_t                 destination;
   uint32_t                 payloadLength;
} DBF_MEMO_MOVE;

struct DBF_MEMO_PACK
{
   DBF_MEMO_FILE *source;
   DBF_MEMO_FILE *target;
   DBF_MEMO_MOVE   *moves[1021];
   char            *path;
   int64_t          sourceSize;
   uint32_t         nextBlock;
   int              sealed;
   int              keep;
};

static uint32_t readNumber( const unsigned char *data, int bigEndian )
{
   if( bigEndian )
      return ( ( uint32_t )data[0] << 24 ) | ( ( uint32_t )data[1] << 16 ) | ( ( uint32_t )data[2] << 8 ) | data[3];
   return data[0] | ( ( uint32_t )data[1] << 8 ) | ( ( uint32_t )data[2] << 16 ) | ( ( uint32_t )data[3] << 24 );
}

static void store( unsigned char *data, uint32_t value, int bigEndian )
{
   unsigned int i;
   for( i = 0; i < 4; ++i )
      data[bigEndian ? 3 - i : i] = ( unsigned char )( value >> ( i * 8 ) );
}

static DBF_STATUS memoFileRead( DBF_MEMO_FILE *memo, void *buffer, size_t length, int64_t offset )
{
   size_t done = 0;
   while( done < length )
   {
      int64_t bytes = fileReadAt( &memo->file, ( char * )buffer + done, length - done, offset + ( int64_t )done );
      if( bytes <= 0 || ( uint64_t )bytes > length - done )
         return DBF_READ_ERROR;
      done += ( size_t )bytes;
   }
   return DBF_OK;
}

static DBF_STATUS memoFileWrite( DBF_MEMO_FILE *memo, const void *buffer, size_t length, int64_t offset )
{
   size_t done = 0;
   while( done < length )
   {
      int64_t bytes =
         fileWriteAt( &memo->file, ( const char * )buffer + done, length - done, offset + ( int64_t )done );
      if( bytes <= 0 || ( uint64_t )bytes > length - done )
         return DBF_WRITE_ERROR;
      done += ( size_t )bytes;
   }
   return DBF_OK;
}

static DBF_STATUS ready( const DBF_MEMO_FILE *memo )
{
   if( memo == NULL || memo->closed )
      return DBF_INVALID_STATE;
   return memo->poisoned ? DBF_RECOVERY_REQUIRED : DBF_OK;
}

static void lockDrop( DBF_MEMO_LOCK *lock )
{
   if( lock->held )
   {
      int error = fsError();
      if( !fileLock( &lock->memo->file, 0, 1, lock->type, 1 ) )
         lock->memo->poisoned = 1;
      else
         lock->held = 0;
      fsSetError( error );
   }
}

static DBF_STATUS enter( DBF_MEMO_FILE *memo, DBF_MEMO_LOCK *lock, int write )
{
   DBF_STATUS status = ready( memo );
   if( status != DBF_OK )
      return status;
   if( write && memo->readOnly )
      return DBF_READ_ONLY;
   lock->memo = memo;
   lock->type = write ? FLX_EXCLUSIVE : FLX_SHARED;
   if( memo->shared )
   {
      if( !dbfLockWait( &memo->file, 0, 1, lock->type, DBF_LOCK_WAIT ) )
         return DBF_LOCK_FAILED;
      lock->held = 1;
   }
   return DBF_OK;
}

static DBF_STATUS leave( DBF_MEMO_LOCK *lock, DBF_STATUS status )
{
   if( lock->held )
   {
      int error = fsError();
      lockDrop( lock );
      if( lock->held && status == DBF_OK )
         return DBF_LOCK_FAILED;
      if( status != DBF_OK )
         fsSetError( error );
   }
   return status;
}

static void textDrop( DBF_TEXT *text )
{
   dbfTextClear( text );
}

static void memoDrop( DBF_MEMO_FILE **memo )
{
   dbfMemoDispose( *memo );
}

static DBF_MEMO_FILE *new( void *handle, int kind, int shared, int readOnly )
{
   DBF_MEMO_FILE *memo = ( DBF_MEMO_FILE * )xgrab( sizeof( *memo ) );
   memset( memo, 0, sizeof( *memo ) );
   ItemPutPtrGC( &memo->file, handle );
   gcLock( handle );
   memo->kind = kind;
   memo->version = kind == DB_MEMO_SMT ? DB_MEMOVER_SIX : DB_MEMOVER_STD;
   memo->shared = shared;
   memo->readOnly = readOnly;
   return memo;
}

static uint32_t memoHeaderLength( const DBF_MEMO_FILE *memo )
{
   /* The DBT header occupies exactly block 0 */
   return memo->version == DB_MEMOVER_FLEX ? 1024 : ( memo->blockHeaders ? memo->blockSize : 512 );
}

static DBF_STATUS initialize( DBF_MEMO_FILE *memo )
{
   unsigned char header[1024];
   size_t        headerLength = memoHeaderLength( memo );
   DBF_STATUS    status;
   memset( header, 0, sizeof( header ) );
   memo->firstBlock = ( ( uint32_t )headerLength + memo->blockSize - 1 ) / memo->blockSize;
   store( header, memo->firstBlock, memo->kind == DB_MEMO_FPT );
   store( header + 4, memo->blockSize, memo->kind == DB_MEMO_FPT );
   if( memo->kind == DB_MEMO_SMT )
      memcpy( header + 8, "SIxMemo", 7 );
   else if( memo->blockHeaders )
   {
      memcpy( header + 8, memo->name, sizeof( memo->name ) );
      header[20] = ( unsigned char )memo->blockSize;
      header[21] = ( unsigned char )( memo->blockSize >> 8 );
   }
   else
      memcpy( header + 8, "xDev", 4 );
   if( memo->version == DB_MEMOVER_FLEX )
      memcpy( header + 512, "FlexFile3\003", 11 );
   status = memoFileWrite( memo, header, headerLength < sizeof( header ) ? headerLength : sizeof( header ), 0 );
   if( status == DBF_OK && !fileTrunc( &memo->file, ( int64_t )memo->firstBlock * memo->blockSize ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK && !fileCommit( &memo->file ) )
      status = DBF_WRITE_ERROR;
   if( status != DBF_OK )
      memo->poisoned = 1;
   return status;
}

DBF_STATUS dbfMemoCreate( const char *path, int kind, int blockHeaders, DBF_MEMO_FILE **result )
{
   DBF_MEMO_FILE *memo __attribute__( ( cleanup( memoDrop ) ) ) = NULL;
   DBF_STATUS       status;
   void            *handle;
   handle = fileCreate( path, FC_NORMAL );
   if( handle == NULL )
      return DBF_CREATE_ERROR;
   memo = new( handle, kind, 0, 0 );
   if( kind == DB_MEMO_FPT )
      memo->version = DB_MEMOVER_FLEX;
   memo->blockHeaders = blockHeaders != 0;
   if( memo->blockHeaders )
   {
      /* DBF file name without extension, upper case, at most 8 characters */
      const char *base = path, *position;
      size_t      i;
      for( position = path; *position; ++position )
         if( *position == '/' || *position == '\\' || *position == ':' )
            base = position + 1;
      for( i = 0; i < sizeof( memo->name ) && base[i] != '\0' && base[i] != '.'; ++i )
         memo->name[i] = ( unsigned char )( base[i] >= 'a' && base[i] <= 'z' ? base[i] - 'a' + 'A' : base[i] );
   }
   memo->blockSize = kind == DB_MEMO_FPT || memo->blockHeaders ? 64 : ( kind == DB_MEMO_DBT ? 512 : 32 );
   status = initialize( memo );
   if( status == DBF_OK )
   {
      *result = memo;
      memo = NULL;
   }
   return status;
}

DBF_STATUS dbfMemoOpen( const char *path, int kind, int blockHeaders, int shared, int readOnly,
                        DBF_MEMO_FILE **result )
{
   DBF_MEMO_FILE *memo __attribute__( ( cleanup( memoDrop ) ) ) = NULL;
   DBF_MEMO_LOCK    guard __attribute__( ( cleanup( lockDrop ) ) ) = { NULL, 0, 0 };
   unsigned char    header[512];
   uint32_t         next;
   int64_t          size;
   DBF_STATUS       status;
   void            *handle;
   handle = fileOpen( path, ( readOnly ? FO_READ : FO_READWRITE ) | ( shared ? FO_DENYNONE : FO_EXCLUSIVE ) );
   if( handle == NULL )
      return DBF_OPEN_ERROR;
   memo = new( handle, kind, shared != 0, readOnly != 0 );
   memo->blockHeaders = blockHeaders != 0;
   status = enter( memo, &guard, 0 );
   size = fileSize( &memo->file, 0 );
   if( status == DBF_OK && size < 0 )
      status = DBF_READ_ERROR;
   /* A DBT header may be shorter than 512 bytes when blocks are 64 bytes */
   else if( status == DBF_OK && memo->blockHeaders && size < 64 )
      status = DBF_CORRUPT_FILE;
   if( status == DBF_OK )
      status =
         memoFileRead( memo, header,
                       memo->blockHeaders && size < ( int64_t )sizeof( header ) ? ( size_t )size : sizeof( header ), 0 );
   if( status != DBF_OK )
      return leave( &guard, status );
   if( memo->blockHeaders )
   {
      memo->blockSize = header[20] | ( ( uint32_t )header[21] << 8 );
      memcpy( memo->name, header + 8, sizeof( memo->name ) );
      if( memo->blockSize < 64 )
         return leave( &guard, DBF_UNSUPPORTED_FORMAT );
   }
   else
      memo->blockSize = kind == DB_MEMO_DBT ? 512 : readNumber( header + 4, kind == DB_MEMO_FPT );
   if( memo->blockSize == 0 || memo->blockSize > UINT16_MAX )
      return leave( &guard, DBF_UNSUPPORTED_FORMAT );
   if( kind == DB_MEMO_FPT &&
       ( memcmp( header + 8, "SIxMemo", 7 ) == 0 || memcmp( header + 8, "Made by CLIP", 12 ) == 0 ) )
      return leave( &guard, DBF_UNSUPPORTED_FORMAT );
   memo->firstBlock = ( memoHeaderLength( memo ) + memo->blockSize - 1 ) / memo->blockSize;
   next = readNumber( header, kind == DB_MEMO_FPT );
   if( kind == DB_MEMO_FPT && size >= 524 )
   {
      unsigned char signature[12];
      status = memoFileRead( memo, signature, sizeof( signature ), 512 );
      if( status != DBF_OK )
         return leave( &guard, status );
      if( memcmp( signature, "FlexFile3\003", 10 ) == 0 )
      {
         if( size < 1024 )
            return leave( &guard, DBF_CORRUPT_FILE );
         memo->version = DB_MEMOVER_FLEX;
         memo->firstBlock = ( 1024 + memo->blockSize - 1 ) / memo->blockSize;
      }
   }
   if( size < 0 )
      status = DBF_READ_ERROR;
   else if( next < memo->firstBlock || size < ( int64_t )memoHeaderLength( memo ) ||
            ( uint64_t )size > ( uint64_t )UINT32_MAX * memo->blockSize )
      status = DBF_CORRUPT_FILE;
   status = leave( &guard, status );
   if( status == DBF_OK )
   {
      *result = memo;
      memo = NULL;
   }
   return status;
}

DBF_STATUS dbfMemoClose( DBF_MEMO_FILE *memo )
{
   if( memo == NULL )
      return DBF_OK;
   if( memo->closed )
      return DBF_INVALID_STATE;
   memo->closed = 1;
   return fileClose( &memo->file ) ? DBF_OK : DBF_CLOSE_ERROR;
}

void dbfMemoDispose( DBF_MEMO_FILE *memo )
{
   if( memo != NULL )
   {
      int error = fsError();
      if( !memo->closed )
         fileClose( &memo->file );
      gcUnlock( memo->file.u.pointer );
      ItemClear( &memo->file );
      xfree( memo );
      fsSetError( error );
   }
}

DBF_STATUS dbfMemoSync( DBF_MEMO_FILE *memo )
{
   DBF_STATUS status;
   if( memo == NULL )
      return DBF_OK;
   status = ready( memo );
   if( status == DBF_OK && !memo->readOnly && !fileCommit( &memo->file ) )
   {
      memo->poisoned = 1;
      status = DBF_WRITE_ERROR;
   }
   return status;
}

DBF_STATUS dbfMemoZap( DBF_MEMO_FILE *memo )
{
   DBF_STATUS status;
   if( memo == NULL )
      return DBF_OK;
   status = ready( memo );
   if( status != DBF_OK )
      return status;
   if( memo->readOnly )
      return DBF_READ_ONLY;
   if( memo->shared )
      return DBF_SHARED_OPERATION;
   return initialize( memo );
}

static DBF_STATUS readPointer( const DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record,
                               uint32_t *block, uint32_t *length, uint32_t *type )
{
   const unsigned char *data = ( const unsigned char * )record + field->offset;
   size_t               i;
   uint64_t             number = 0;
   *block = *length = 0;
   *type = 1;
   if( field->length == 4 )
   {
      if( memo->kind != DB_MEMO_FPT )
         return DBF_UNSUPPORTED_FORMAT;
      *block = readNumber( data, 0 );
   }
   else if( field->length == 10 )
   {
      if( memo->kind == DB_MEMO_SMT )
      {
         if( data[0] == ' ' && data[1] == ' ' )
            return DBF_OK;
         *type = data[0] | ( ( uint32_t )data[1] << 8 );
         *length = readNumber( data + 2, 0 );
         *block = readNumber( data + 6, 0 );
         if( *type > 6 )
            return DBF_UNSUPPORTED_FORMAT;
         if( ( *length != 0 && *block == 0 ) || ( *type != 1 && ( *block != 0 || *type > 1 ) && *length == 0 ) )
            return DBF_CORRUPT_FILE;
      }
      else
      {
         if( data[0] == 0 )
         {
            for( i = 1; i < 10; ++i )
               if( data[i] != 0 )
                  return DBF_CORRUPT_FILE;
            return DBF_OK;
         }
         for( i = 0; i < 10; ++i )
         {
            if( data[i] >= '0' && data[i] <= '9' )
               number = number * 10 + data[i] - '0';
            else if( data[i] != ' ' || number != 0 )
               return DBF_CORRUPT_FILE;
         }
         if( number > UINT32_MAX )
            return DBF_CORRUPT_FILE;
         *block = ( uint32_t )number;
      }
   }
   else
      return DBF_UNSUPPORTED_FORMAT;
   if( *block != 0 && *block < memo->firstBlock )
      return DBF_CORRUPT_FILE;
   return DBF_OK;
}

static int fptType( const DBF_MEMO_FILE *memo, uint32_t type )
{
   return type <= 1 || ( memo->version == DB_MEMOVER_FLEX && ( type == 1002 || ( type >= 1006 && type <= 1016 ) ) );
}

static DBF_STATUS blockHeader( DBF_MEMO_FILE *memo, int64_t size, int64_t offset, uint32_t *length )
{
   unsigned char header[8];
   DBF_STATUS    status;
   if( size - offset < 8 )
      return DBF_CORRUPT_FILE;
   status = memoFileRead( memo, header, sizeof( header ), offset );
   if( status != DBF_OK )
      return status;
   /* DBT block: FF FF 08 00 and a length that includes these 8 bytes */
   *length = readNumber( header + 4, 0 );
   if( memcmp( header, "\xFF\xFF\x08\x00", 4 ) != 0 || *length < 8 )
      return DBF_CORRUPT_FILE;
   *length -= 8;
   return DBF_OK;
}

static DBF_STATUS load( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record, DBF_TEXT *result,
                        int *binary, uint32_t *valueType )
{
   DBF_MEMO_LOCK   guard __attribute__( ( cleanup( lockDrop ) ) ) = { NULL, 0, 0 };
   DBF_TEXT        loaded __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   uint32_t        block, length, type;
   int64_t         offset, size;
   int             isBinary = field->type == DBF_PICTURE;
   DBF_STATUS      status = enter( memo, &guard, 0 );
   if( status != DBF_OK )
      return status;
   status = readPointer( memo, field, record, &block, &length, &type );
   if( status != DBF_OK )
      return leave( &guard, status );
   if( memo->kind == DB_MEMO_SMT && type != 1 && block != 0 )
      isBinary = 1;
   size = fileSize( &memo->file, 0 );
   if( size < 0 )
      return leave( &guard, DBF_READ_ERROR );
   if( size < ( int64_t )memoHeaderLength( memo ) )
      return leave( &guard, DBF_CORRUPT_FILE );
   offset = ( int64_t )block * memo->blockSize;
   if( block != 0 && ( offset < ( int64_t )memoHeaderLength( memo ) || offset >= size ) )
      return leave( &guard, DBF_CORRUPT_FILE );
   if( block != 0 && memo->kind == DB_MEMO_FPT )
   {
      unsigned char header[8];
      if( size - offset < 8 )
         return leave( &guard, DBF_CORRUPT_FILE );
      status = memoFileRead( memo, header, sizeof( header ), offset );
      if( status != DBF_OK )
         return leave( &guard, status );
      type = readNumber( header, 1 );
      length = readNumber( header + 4, 1 );
      if( !fptType( memo, type ) )
         return leave( &guard, DBF_UNSUPPORTED_FORMAT );
      isBinary = isBinary || type != 1;
      offset += 8;
   }
   if( block != 0 && memo->blockHeaders )
   {
      status = blockHeader( memo, size, offset, &length );
      if( status != DBF_OK )
         return leave( &guard, status );
      offset += 8;
   }
   if( block != 0 && memo->kind == DB_MEMO_DBT && !memo->blockHeaders )
   {
      unsigned char chunk[512];
      size_t        capacity = 0;
      int           terminated = 0;
      while( offset < size && !terminated )
      {
         size_t available =
            ( uint64_t )( size - offset ) < sizeof( chunk ) ? ( size_t )( size - offset ) : sizeof( chunk );
         size_t used = 0, needed;
         status = memoFileRead( memo, chunk, available, offset );
         if( status != DBF_OK )
            return leave( &guard, status );
         while( used < available && chunk[used] != 0x1A )
            ++used;
         if( loaded.length > INT32_MAX - used )
            return leave( &guard, DBF_TEXT_OVERFLOW );
         needed = loaded.length + used + 1;
         if( needed > capacity )
         {
            capacity = needed > capacity * 2 ? needed : capacity * 2;
            loaded.data = ( char * )xrealloc( loaded.data, capacity );
         }
         memcpy( loaded.data + loaded.length, chunk, used );
         loaded.length += used;
         terminated = used < available;
         offset += ( int64_t )available;
      }
      if( !terminated )
         return leave( &guard, DBF_CORRUPT_FILE );
   }
   else
   {
      if( block == 0 )
         length = 0;
      if( length > INT32_MAX )
         return leave( &guard, DBF_TEXT_OVERFLOW );
      if( ( uint64_t )length > ( uint64_t )( size - offset ) )
         return leave( &guard, DBF_CORRUPT_FILE );
      loaded.data = ( char * )xgrab( ( size_t )length + 1 );
      loaded.length = length;
      status = memoFileRead( memo, loaded.data, length, offset );
      if( status != DBF_OK )
         return leave( &guard, status );
   }
   if( loaded.data == NULL )
      loaded.data = ( char * )xgrab( 1 );
   loaded.data[loaded.length] = '\0';
   status = leave( &guard, DBF_OK );
   if( status == DBF_OK )
   {
      dbfTextClear( result );
      *result = loaded;
      loaded.data = NULL;
      *binary = isBinary;
      if( valueType != NULL )
         *valueType = block == 0 ? 1 : type;
   }
   return status;
}

DBF_STATUS dbfMemoRead( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record, DBF_TEXT *result,
                        int *binary )
{
   return load( memo, field, record, result, binary, NULL );
}

static void encodePointer( const DBF_MEMO_FILE *memo, const DBF_FIELD *field, uint32_t block, uint32_t length,
                           uint32_t type, char *pointer )
{
   unsigned char *data = ( unsigned char * )pointer;
   if( field->length == 4 )
      store( data, block, 0 );
   else if( memo->kind == DB_MEMO_SMT )
   {
      data[0] = ( unsigned char )type;
      data[1] = ( unsigned char )( type >> 8 );
      store( data + 2, length, 0 );
      store( data + 6, block, 0 );
   }
   else
   {
      int position;
      memset( data, ' ', 10 );
      for( position = 9; block != 0 && position >= 0; --position )
      {
         data[position] = ( unsigned char )( '0' + block % 10 );
         block /= 10;
      }
   }
}

void dbfMemoPackDispose( DBF_MEMO_PACK *pack )
{
   if( pack != NULL )
   {
      int    error = fsError();
      size_t i;
      dbfMemoDispose( pack->target );
      if( pack->path != NULL )
      {
         if( !pack->keep )
            fsDelete( pack->path );
         xfree( pack->path );
      }
      for( i = 0; i < sizeof( pack->moves ) / sizeof( pack->moves[0] ); ++i )
      {
         while( pack->moves[i] != NULL )
         {
            DBF_MEMO_MOVE *move = pack->moves[i];
            pack->moves[i] = move->next;
            xfree( move );
         }
      }
      xfree( pack );
      fsSetError( error );
   }
}

static void packDrop( DBF_MEMO_PACK **pack )
{
   dbfMemoPackDispose( *pack );
}

DBF_STATUS dbfMemoPackBegin( DBF_MEMO_FILE *memo, DBF_MEMO_PACK **result )
{
   DBF_MEMO_PACK *pack __attribute__( ( cleanup( packDrop ) ) ) = NULL;
   DBF_STATUS       status = ready( memo );
   void            *handle;
   if( status != DBF_OK )
      return status;
   if( memo->readOnly )
      return DBF_READ_ONLY;
   if( memo->shared )
      return DBF_SHARED_OPERATION;
   pack = ( DBF_MEMO_PACK * )xgrab( sizeof( *pack ) );
   memset( pack, 0, sizeof( *pack ) );
   pack->source = memo;
   pack->sourceSize = fileSize( &memo->file, 0 );
   if( pack->sourceSize < 0 )
      return DBF_READ_ERROR;
   if( pack->sourceSize < ( int64_t )memoHeaderLength( memo ) ||
       ( uint64_t )pack->sourceSize > ( uint64_t )UINT32_MAX * memo->blockSize )
      return DBF_CORRUPT_FILE;
   handle = fileTemp( &pack->path, "", "xdev-memo-pack-", ".tmp", FC_NORMAL );
   if( handle == NULL )
      return DBF_CREATE_ERROR;
   pack->target = new( handle, memo->kind, 0, 0 );
   pack->target->blockSize = memo->blockSize;
   pack->target->version = memo->version;
   pack->target->blockHeaders = memo->blockHeaders;
   memcpy( pack->target->name, memo->name, sizeof( memo->name ) );
   status = initialize( pack->target );
   if( status == DBF_OK && memo->version == DB_MEMOVER_FLEX )
   {
      unsigned char counter[4];
      status = memoFileRead( memo, counter, sizeof( counter ), 532 );
      if( status == DBF_OK )
      {
         store( counter, readNumber( counter, 0 ) + UINT32_C( 1 ), 0 );
         status = memoFileWrite( pack->target, counter, sizeof( counter ), 532 );
      }
   }
   if( status == DBF_OK )
   {
      pack->nextBlock = pack->target->firstBlock;
      *result = pack;
      pack = NULL;
   }
   return status;
}

static DBF_STATUS span( DBF_MEMO_FILE *memo, int64_t size, uint32_t block, uint32_t *length, int64_t *offset,
                        uint32_t *type )
{
   int64_t available;
   *offset = ( int64_t )block * memo->blockSize;
   if( *offset >= size )
      return DBF_CORRUPT_FILE;
   available = size - *offset;
   if( memo->kind == DB_MEMO_FPT )
   {
      unsigned char header[8];
      uint32_t      blockType;
      DBF_STATUS    status;
      if( available < 8 )
         return DBF_CORRUPT_FILE;
      status = memoFileRead( memo, header, sizeof( header ), *offset );
      if( status != DBF_OK )
         return status;
      blockType = readNumber( header, 1 );
      if( !fptType( memo, blockType ) )
         return DBF_UNSUPPORTED_FORMAT;
      *length = readNumber( header + 4, 1 );
      if( type != NULL )
         *type = blockType;
      available -= 8;
   }
   else if( memo->blockHeaders )
   {
      DBF_STATUS status = blockHeader( memo, size, *offset, length );
      if( status != DBF_OK )
         return status;
      available -= 8;
   }
   else if( memo->kind == DB_MEMO_DBT )
   {
      unsigned char buffer[32768];
      uint64_t      scanned = 0;
      while( scanned < ( uint64_t )available )
      {
         uint64_t             remaining = ( uint64_t )available - scanned;
         size_t               bytes = remaining < sizeof( buffer ) ? ( size_t )remaining : sizeof( buffer );
         const unsigned char *end;
         DBF_STATUS           status = memoFileRead( memo, buffer, bytes, *offset + ( int64_t )scanned );
         if( status != DBF_OK )
            return status;
         end = ( const unsigned char * )memchr( buffer, 0x1A, bytes );
         if( end != NULL )
         {
            scanned += ( size_t )( end - buffer );
            if( scanned > UINT32_MAX )
               return DBF_FIELD_OVERFLOW;
            *length = ( uint32_t )scanned;
            return DBF_OK;
         }
         scanned += bytes;
         if( scanned > UINT32_MAX )
            return DBF_FIELD_OVERFLOW;
      }
      return DBF_CORRUPT_FILE;
   }
   return ( uint64_t )*length <= ( uint64_t )available ? DBF_OK : DBF_CORRUPT_FILE;
}

static DBF_STATUS packCopy( DBF_MEMO_FILE *source, DBF_MEMO_FILE *target, int64_t sourceOffset,
                            int64_t targetOffset, uint64_t length )
{
   unsigned char buffer[32768];
   while( length != 0 )
   {
      size_t       bytes = length < sizeof( buffer ) ? ( size_t )length : sizeof( buffer );
      DBF_STATUS   status = memoFileRead( source, buffer, bytes, sourceOffset );
      if( status == DBF_OK )
         status = memoFileWrite( target, buffer, bytes, targetOffset );
      if( status != DBF_OK )
         return status;
      length -= bytes;
      sourceOffset += ( int64_t )bytes;
      targetOffset += ( int64_t )bytes;
   }
   return DBF_OK;
}

DBF_STATUS dbfMemoPackField( DBF_MEMO_PACK *pack, const DBF_FIELD *field, char *record )
{
   DBF_MEMO_MOVE *move;
   uint32_t         block, length, type, payloadLength;
   uint64_t         bytes, blocks, end;
   size_t           bucket;
   int64_t          offset, destination;
   DBF_STATUS       status;
   status = readPointer( pack->source, field, record, &block, &length, &type );
   if( status != DBF_OK || block == 0 )
      return status;
   bucket = ( ( uint64_t )block * 2654435761U + length + type ) % ( sizeof( pack->moves ) / sizeof( pack->moves[0] ) );
   for( move = pack->moves[bucket]; move != NULL; move = move->next )
   {
      if( move->block == block && move->length == length && move->type == type )
      {
         encodePointer( pack->target, field, move->destination, move->payloadLength, move->type,
                        record + field->offset );
         return DBF_OK;
      }
   }
   payloadLength = length;
   status = span( pack->source, pack->sourceSize, block, &payloadLength, &offset, NULL );
   if( status != DBF_OK )
      return status;
   bytes = ( uint64_t )payloadLength + ( pack->source->kind == DB_MEMO_FPT || pack->source->blockHeaders
                                            ? 8
                                            : ( pack->source->kind == DB_MEMO_DBT ? 2 : 0 ) );
   blocks = ( bytes + pack->target->blockSize - 1 ) / pack->target->blockSize;
   end = ( uint64_t )pack->nextBlock + blocks;
   if( end > UINT32_MAX )
      return DBF_FIELD_OVERFLOW;
   destination = ( int64_t )pack->nextBlock * pack->target->blockSize;
   status = packCopy( pack->source, pack->target, offset, destination,
                      ( uint64_t )payloadLength +
                           ( pack->source->kind == DB_MEMO_FPT || pack->source->blockHeaders ? 8 : 0 ) );
   if( status == DBF_OK && pack->source->kind == DB_MEMO_DBT && !pack->source->blockHeaders )
   {
      const unsigned char terminator[2] = { 0x1A, 0x1A };
      status = memoFileWrite( pack->target, terminator, sizeof( terminator ), destination + payloadLength );
   }
   if( status == DBF_OK )
   {
      unsigned char padding[512] = { 0 };
      uint64_t      remaining = blocks * pack->target->blockSize - bytes;
      destination += ( int64_t )bytes;
      while( remaining != 0 && status == DBF_OK )
      {
         size_t used = remaining < sizeof( padding ) ? ( size_t )remaining : sizeof( padding );
         if( pack->target->version == DB_MEMOVER_FLEX && remaining == used )
            padding[used - 1] = 0xAF;
         status = memoFileWrite( pack->target, padding, used, destination );
         destination += ( int64_t )used;
         remaining -= used;
      }
   }
   if( status != DBF_OK )
      return status;
   move = ( DBF_MEMO_MOVE * )xgrab( sizeof( *move ) );
   move->block = block;
   move->length = length;
   move->type = type;
   move->payloadLength = payloadLength;
   move->destination = blocks == 0 ? 0 : pack->nextBlock;
   move->next = pack->moves[bucket];
   pack->moves[bucket] = move;
   pack->nextBlock = ( uint32_t )end;
   encodePointer( pack->target, field, move->destination, payloadLength, type, record + field->offset );
   return DBF_OK;
}

DBF_STATUS dbfMemoPackSeal( DBF_MEMO_PACK *pack )
{
   unsigned char next[4];
   DBF_STATUS    status;
   store( next, pack->nextBlock, pack->target->kind == DB_MEMO_FPT );
   status = memoFileWrite( pack->target, next, sizeof( next ), 0 );
   if( status == DBF_OK && !fileTrunc( &pack->target->file, ( int64_t )pack->nextBlock * pack->target->blockSize ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK )
      status = dbfMemoSync( pack->target );
   if( status == DBF_OK )
      pack->sealed = 1;
   return status;
}

void dbfMemoPackKeep( DBF_MEMO_PACK *pack )
{
   pack->keep = 1;
}

DBF_STATUS dbfMemoPackApply( DBF_MEMO_PACK *pack )
{
   int64_t      size;
   DBF_STATUS   status;
   size = ( int64_t )pack->nextBlock * pack->target->blockSize;
   status = packCopy( pack->target, pack->source, 0, 0, ( uint64_t )size );
   if( status == DBF_OK && !fileTrunc( &pack->source->file, size ) )
      status = DBF_WRITE_ERROR;
   if( status == DBF_OK )
      status = dbfMemoSync( pack->source );
   if( status != DBF_OK )
      pack->source->poisoned = 1;
   return status;
}

typedef DBF_STATUS ( *DBF_MEMO_READER )( const void *source, char *buffer, size_t length, uint64_t offset );

static DBF_STATUS memoryRead( const void *source, char *buffer, size_t length, uint64_t offset )
{
   memcpy( buffer, ( const char * )source + ( size_t )offset, length );
   return DBF_OK;
}

static DBF_STATUS sourceRead( const void *source, char *buffer, size_t length, uint64_t offset )
{
   const ITEM *file = ( const ITEM * )source;
   size_t        done = 0;
   while( done < length )
   {
      int64_t bytes = fileReadAt( file, buffer + done, length - done, ( int64_t )( offset + done ) );
      if( bytes <= 0 || ( uint64_t )bytes > length - done )
         return DBF_READ_ERROR;
      done += ( size_t )bytes;
   }
   return DBF_OK;
}

static DBF_STATUS targetWrite( const ITEM *file, const char *buffer, size_t length, int64_t offset )
{
   size_t done = 0;
   while( done < length )
   {
      int64_t bytes = fileWriteAt( file, buffer + done, length - done, offset + ( int64_t )done );
      if( bytes <= 0 || ( uint64_t )bytes > length - done )
         return DBF_WRITE_ERROR;
      done += ( size_t )bytes;
   }
   return DBF_OK;
}

static DBF_STATUS writeValue( DBF_MEMO_FILE *memo, const DBF_FIELD *field, DBF_MEMO_READER reader,
                              const void *source, uint64_t length, uint32_t type, char *pointer )
{
   DBF_MEMO_LOCK   guard __attribute__( ( cleanup( lockDrop ) ) ) = { NULL, 0, 0 };
   unsigned char   header[8], tail[512], counter[4];
   char            buffer[32768];
   uint64_t        next, blocks, end, physical, done = 0;
   int64_t         size, offset;
   size_t          extra, padding;
   int             reused = 0;
   DBF_STATUS      status;
   status = enter( memo, &guard, 1 );
   if( status != DBF_OK )
      return status;
   if( length > UINT32_MAX - ( memo->blockHeaders ? 8 : 0 ) )
      return leave( &guard, DBF_FIELD_OVERFLOW );
   if( field->length != 10 && ( field->length != 4 || memo->kind != DB_MEMO_FPT ) )
      return leave( &guard, DBF_UNSUPPORTED_FORMAT );
   if( memo->kind != DB_MEMO_FPT && !memo->blockHeaders && field->type == DBF_PICTURE )
      return leave( &guard, DBF_UNSUPPORTED_FORMAT );
   if( memo->kind == DB_MEMO_FPT && !fptType( memo, type ) )
      return leave( &guard, DBF_UNSUPPORTED_FORMAT );
   if( length == 0 && ( memo->kind != DB_MEMO_FPT || type <= 1 ) )
   {
      status = leave( &guard, DBF_OK );
      if( status == DBF_OK )
         encodePointer( memo, field, 0, 0, type, pointer );
      return status;
   }
   status = memoFileRead( memo, header, sizeof( header ), 0 );
   if( status != DBF_OK )
      return leave( &guard, status );
   if( memo->version == DB_MEMOVER_FLEX )
   {
      status = memoFileRead( memo, counter, sizeof( counter ), 532 );
      if( status != DBF_OK )
         return leave( &guard, status );
      store( counter, readNumber( counter, 0 ) + UINT32_C( 1 ), 0 );
   }
   size = fileSize( &memo->file, 0 );
   if( size < 0 )
      return leave( &guard, DBF_READ_ERROR );
   next = readNumber( header, memo->kind == DB_MEMO_FPT );
   if( next < memo->firstBlock || size < ( int64_t )memoHeaderLength( memo ) )
      return leave( &guard, DBF_CORRUPT_FILE );
   physical = ( ( uint64_t )size + memo->blockSize - 1 ) / memo->blockSize;
   if( next < physical )
      next = physical;
   extra = memo->kind == DB_MEMO_FPT || memo->blockHeaders ? 8 : ( memo->kind == DB_MEMO_DBT ? 2 : 0 );
   blocks = ( length + extra + memo->blockSize - 1 ) / memo->blockSize;
   // Exclusive use only: a value that fits in the blocks of the old one is written in their place,
   // so the record pointer stays; a shared reader could otherwise see a half written value
   if( !memo->shared )
   {
      uint32_t oldBlock, oldLength, oldType;
      int64_t  oldOffset;
      if( readPointer( memo, field, pointer - field->offset, &oldBlock, &oldLength, &oldType ) == DBF_OK &&
          oldBlock != 0 && span( memo, size, oldBlock, &oldLength, &oldOffset, NULL ) == DBF_OK &&
          ( ( uint64_t )oldLength + extra + memo->blockSize - 1 ) / memo->blockSize >= blocks )
      {
         next = oldBlock;
         reused = 1;
      }
   }
   end = next + blocks;
   if( end > UINT32_MAX )
      return leave( &guard, DBF_FIELD_OVERFLOW );
   if( !reused )
   {
      store( header, ( uint32_t )end, memo->kind == DB_MEMO_FPT );
      status = memoFileWrite( memo, header, 4, 0 );
   }
   if( status == DBF_OK && memo->version == DB_MEMOVER_FLEX )
      status = memoFileWrite( memo, counter, sizeof( counter ), 532 );
   offset = ( int64_t )next * memo->blockSize;
   if( status == DBF_OK && memo->kind == DB_MEMO_FPT )
   {
      store( header, type, 1 );
      store( header + 4, ( uint32_t )length, 1 );
      status = memoFileWrite( memo, header, sizeof( header ), offset );
      offset += 8;
   }
   else if( status == DBF_OK && memo->blockHeaders )
   {
      memcpy( header, "\xFF\xFF\x08\x00", 4 );
      store( header + 4, ( uint32_t )length + 8, 0 );
      status = memoFileWrite( memo, header, sizeof( header ), offset );
      offset += 8;
   }
   while( status == DBF_OK && done < length )
   {
      size_t chunk = length - done < sizeof( buffer ) ? ( size_t )( length - done ) : sizeof( buffer );
      status = reader( source, buffer, chunk, done );
      if( status == DBF_OK )
         status = memoFileWrite( memo, buffer, chunk, offset + ( int64_t )done );
      done += chunk;
   }
   offset += ( int64_t )length;
   memset( tail, 0, sizeof( tail ) );
   if( status == DBF_OK && memo->kind == DB_MEMO_DBT && !memo->blockHeaders )
   {
      tail[0] = tail[1] = 0x1A;
      status = memoFileWrite( memo, tail, 2, offset );
      tail[0] = tail[1] = 0;
      offset += 2;
   }
   padding = ( size_t )( ( int64_t )end * memo->blockSize - offset );
   while( status == DBF_OK && padding != 0 )
   {
      size_t chunk = padding < sizeof( tail ) ? padding : sizeof( tail );
      if( memo->version == DB_MEMOVER_FLEX && padding == chunk )
         tail[chunk - 1] = 0xAF;
      status = memoFileWrite( memo, tail, chunk, offset );
      offset += ( int64_t )chunk;
      padding -= chunk;
   }
   if( status == DBF_WRITE_ERROR )
      memo->poisoned = 1;
   status = leave( &guard, status );
   if( status == DBF_OK )
      encodePointer( memo, field, ( uint32_t )next, ( uint32_t )length, type, pointer );
   return status;
}

DBF_STATUS dbfMemoWrite( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *data, size_t length,
                         char *pointer )
{
   DBF_STATUS status = ready( memo );
   if( status != DBF_OK )
      return status;
   if( length > INT32_MAX )
      return DBF_TEXT_OVERFLOW;
   if( memo->kind == DB_MEMO_DBT && !memo->blockHeaders && length != 0 && memchr( data, 0x1A, length ) != NULL )
      return DBF_INVALID_FIELD_VALUE;
   return writeValue( memo, field, memoryRead, data, length, field->type == DBF_PICTURE ? 0 : 1, pointer );
}

DBF_STATUS dbfMemoImport( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const ITEM *source, uint64_t length,
                          char *pointer )
{
   char         buffer[32768];
   uint64_t     offset = 0;
   DBF_STATUS   status = ready( memo );
   if( status != DBF_OK )
      return status;
   if( length > UINT32_MAX )
      return DBF_FIELD_OVERFLOW;
   if( memo->kind == DB_MEMO_DBT && !memo->blockHeaders )
   {
      while( offset < length )
      {
         size_t bytes = length - offset < sizeof( buffer ) ? ( size_t )( length - offset ) : sizeof( buffer );
         status = sourceRead( source, buffer, bytes, offset );
         if( status != DBF_OK )
            return status;
         if( memchr( buffer, 0x1A, bytes ) != NULL )
            return DBF_INVALID_FIELD_VALUE;
         offset += bytes;
      }
   }
   return writeValue( memo, field, sourceRead, source, length, field->type == DBF_PICTURE ? 0 : 1, pointer );
}

DBF_STATUS dbfMemoExport( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record,
                          const ITEM *target )
{
   DBF_MEMO_LOCK   guard __attribute__( ( cleanup( lockDrop ) ) ) = { NULL, 0, 0 };
   char            buffer[32768];
   uint32_t        block, length, type;
   uint64_t        done = 0;
   int64_t         offset = 0, size;
   DBF_STATUS      status = enter( memo, &guard, 0 );
   if( status != DBF_OK )
      return status;
   status = readPointer( memo, field, record, &block, &length, &type );
   if( status != DBF_OK )
      return leave( &guard, status );
   if( memo->kind == DB_MEMO_SMT && type != 1 && block != 0 )
      return leave( &guard, DBF_INVALID_FIELD_VALUE );
   size = fileSize( &memo->file, 0 );
   if( size < 0 )
      return leave( &guard, DBF_READ_ERROR );
   if( size < ( int64_t )memoHeaderLength( memo ) )
      return leave( &guard, DBF_CORRUPT_FILE );
   if( block != 0 )
   {
      status = span( memo, size, block, &length, &offset, &type );
      if( status != DBF_OK )
         return leave( &guard, status );
      if( memo->kind == DB_MEMO_FPT )
      {
         if( type > 1 )
            return leave( &guard, DBF_INVALID_FIELD_VALUE );
         offset += 8;
      }
      else if( memo->blockHeaders )
         offset += 8;
   }
   else
      length = 0;
   while( status == DBF_OK && done < length )
   {
      size_t bytes = length - done < sizeof( buffer ) ? ( size_t )( length - done ) : sizeof( buffer );
      status = memoFileRead( memo, buffer, bytes, offset + ( int64_t )done );
      if( status == DBF_OK )
         status = targetWrite( target, buffer, bytes, ( int64_t )done );
      done += bytes;
   }
   if( status == DBF_OK && !fileTrunc( target, length ) )
      status = DBF_WRITE_ERROR;
   return leave( &guard, status );
}

DBF_STATUS dbfMemoReadValue( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const char *record, ITEM *result )
{
   DBF_TEXT     bytes __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   DBF_TEXT     text __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   uint32_t     type;
   int          binary;
   DBF_STATUS   status = load( memo, field, record, &bytes, &binary, &type );
   if( status != DBF_OK )
      return status;
   if( memo->kind == DB_MEMO_SMT && type != 1 )
      return dbfSmtDecode( &bytes, type, result );
   if( memo->kind == DB_MEMO_FPT && type > 1 )
   {
      if( field->type != DBF_MEMO )
         return DBF_INVALID_FIELD_VALUE;
      return dbfFlexDecode( &bytes, type, result );
   }
   if( !binary )
   {
      status = dbfTextCopy( bytes.data, bytes.length, &text );
      if( status != DBF_OK )
         return status;
      ItemPutStringBuffer( result, text.data, text.length );
      text.data = NULL;
   }
   else
   {
      ItemPutStringBuffer( result, bytes.data, bytes.length );
      bytes.data = NULL;
   }
   return DBF_OK;
}

DBF_STATUS dbfMemoWriteValue( DBF_MEMO_FILE *memo, const DBF_FIELD *field, const ITEM *value, char *pointer )
{
   DBF_TEXT     bytes __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   uint32_t     type;
   DBF_STATUS   status = ready( memo );
   if( status != DBF_OK )
      return status;
   if( value->type == IT_STRING )
   {
      if( field->type == DBF_PICTURE )
         return dbfMemoWrite( memo, field, value->u.string.data, value->u.string.len, pointer );
      status = dbfTextCopy( value->u.string.data, value->u.string.len, &bytes );
      if( status != DBF_OK )
         return status;
      return dbfMemoWrite( memo, field, bytes.data, bytes.length, pointer );
   }
   if( field->type != DBF_MEMO )
      return DBF_INVALID_FIELD_VALUE;
   if( memo->kind == DB_MEMO_SMT )
   {
      status = dbfSmtEncode( value, &bytes );
      if( status == DBF_OK )
         type = ( unsigned char )bytes.data[0];
   }
   else if( memo->kind == DB_MEMO_FPT )
   {
      if( memo->version != DB_MEMOVER_FLEX )
         return DBF_UNSUPPORTED_FORMAT;
      status = dbfFlexEncode( value, &bytes, &type );
   }
   else
      return DBF_INVALID_FIELD_VALUE;
   if( status != DBF_OK )
      return status;
   return writeValue( memo, field, memoryRead, bytes.data, bytes.length, type, pointer );
}

DBF_STATUS dbfFieldReadMemo( DBF area, const DBF_FIELD *field, DBF_TEXT *result, int *binary )
{
   DBF_TEXT     bytes __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   DBF_STATUS   status;
   int          raw;
   if( area->driver->operations.memoRead == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   status = area->driver->operations.memoRead( area, field, area->record, &bytes, &raw );
   if( status != DBF_OK )
      return status;
   if( raw )
   {
      dbfTextClear( result );
      *result = bytes;
      bytes.data = NULL;
   }
   else
   {
      status = dbfTextCopy( bytes.data, bytes.length, result );
      if( status != DBF_OK )
         return status;
   }
   *binary = raw;
   return DBF_OK;
}

DBF_STATUS dbfFieldWriteMemo( DBF area, const DBF_FIELD *field, const char *data, size_t length )
{
   DBF_TEXT     encoded __attribute__( ( cleanup( textDrop ) ) ) = { NULL, 0 };
   char         pointer[10];
   DBF_STATUS   status = dbfCheckWrite( area );
   if( status != DBF_OK )
      return status;
   if( area->driver->operations.memoWrite == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   if( field->type != DBF_PICTURE )
   {
      status = dbfTextCopy( data, length, &encoded );
      if( status != DBF_OK )
         return status;
      data = encoded.data;
      length = encoded.length;
   }
   // The buffer starts with the current pointer of the record, so its old value can be reused
   memcpy( pointer, area->record + field->offset, field->length );
   status = area->driver->operations.memoWrite( area, field, data, length, pointer );
   if( status != DBF_OK )
      return status;
   memcpy( area->record + field->offset, pointer, field->length );
   area->state.dirty = 1;
   return DBF_OK;
}

typedef struct
{
   ITEM file;
   char  *temporary;
   int    closed;
} DBF_TRANSFER;

static void transferDrop( DBF_TRANSFER *transfer )
{
   if( transfer->file.type != IT_NIL )
   {
      int error = fsError();
      if( !transfer->closed )
         fileClose( &transfer->file );
      gcUnlock( transfer->file.u.pointer );
      ItemClear( &transfer->file );
      if( transfer->temporary != NULL )
      {
         fsDelete( transfer->temporary );
         xfree( transfer->temporary );
      }
      fsSetError( error );
   }
}

static void transferSet( DBF_TRANSFER *transfer, void *handle )
{
   ItemPutPtrGC( &transfer->file, handle );
   gcLock( handle );
}

static DBF_STATUS transferTemp( DBF_TRANSFER *transfer )
{
   void *handle = fileTemp( &transfer->temporary, "", "xdev-memo-transfer-", ".tmp", FC_NORMAL );
   if( handle == NULL )
      return DBF_CREATE_ERROR;
   transferSet( transfer, handle );
   return DBF_OK;
}

static DBF_STATUS transferCopy( const ITEM *source, const ITEM *target, uint64_t length, int64_t targetOffset )
{
   char     buffer[32768];
   uint64_t offset = 0;
   if( targetOffset < 0 || length > ( uint64_t )INT64_MAX || ( uint64_t )targetOffset > ( uint64_t )INT64_MAX - length )
      return DBF_FIELD_OVERFLOW;
   while( offset < length )
   {
      size_t       bytes = length - offset < sizeof( buffer ) ? ( size_t )( length - offset ) : sizeof( buffer );
      DBF_STATUS   status = sourceRead( source, buffer, bytes, offset );
      if( status == DBF_OK )
         status = targetWrite( target, buffer, bytes, targetOffset + ( int64_t )offset );
      if( status != DBF_OK )
         return status;
      offset += bytes;
   }
   return DBF_OK;
}

DBF_STATUS dbfFieldFileGet( DBF area, size_t ordinal, const char *path, int append )
{
   DBF_TRANSFER       transfer __attribute__( ( cleanup( transferDrop ) ) ) = { ITEM_NIL_INIT, NULL, 0 };
   DBF_TRANSFER       staged __attribute__( ( cleanup( transferDrop ) ) ) = { ITEM_NIL_INIT, NULL, 0 };
   const DBF_FIELD *field;
   DBF_STATUS         status = dbfAreaPrepare( area );
   int64_t            offset = 0, size;
   void              *handle;
   if( status != DBF_OK )
      return status;
   field = dbfSchemaField( area->schema, ordinal );
   if( ( field->type != DBF_MEMO && field->type != DBF_PICTURE ) || area->driver->operations.memoExport == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   status = transferTemp( &staged );
   if( status == DBF_OK )
      status = area->driver->operations.memoExport( area, field, &staged.file );
   if( status != DBF_OK )
      return status;
   if( !fileCommit( &staged.file ) )
      return DBF_WRITE_ERROR;
   size = fileSize( &staged.file, 0 );
   if( size < 0 )
      return DBF_READ_ERROR;
   if( append )
   {
      handle = fileOpen( path, FO_WRITE | FO_EXCLUSIVE );
      if( handle == NULL && fsError() == 2 )
         handle = fileCreate( path, FC_NORMAL );
   }
   else
      handle = fileCreate( path, FC_NORMAL );
   if( handle == NULL )
      return append ? DBF_OPEN_ERROR : DBF_CREATE_ERROR;
   transferSet( &transfer, handle );
   if( append )
   {
      offset = fileSize( &transfer.file, 0 );
      if( offset < 0 )
         return DBF_READ_ERROR;
   }
   status = transferCopy( &staged.file, &transfer.file, ( uint64_t )size, offset );
   if( status != DBF_OK )
      return status;
   if( !fileCommit( &transfer.file ) )
      return DBF_WRITE_ERROR;
   transfer.closed = 1;
   return fileClose( &transfer.file ) ? DBF_OK : DBF_CLOSE_ERROR;
}

DBF_STATUS dbfFieldFilePut( DBF area, size_t ordinal, const char *path )
{
   DBF_TRANSFER       transfer __attribute__( ( cleanup( transferDrop ) ) ) = { ITEM_NIL_INIT, NULL, 0 };
   DBF_TRANSFER       staged __attribute__( ( cleanup( transferDrop ) ) ) = { ITEM_NIL_INIT, NULL, 0 };
   const DBF_FIELD *field;
   DBF_STATUS         status = dbfCheckWrite( area );
   int64_t            size;
   char               pointer[10];
   void              *handle;
   if( status != DBF_OK )
      return status;
   field = dbfSchemaField( area->schema, ordinal );
   if( ( field->type != DBF_MEMO && field->type != DBF_PICTURE ) || area->driver->operations.memoImport == NULL )
      return DBF_UNSUPPORTED_OPERATION;
   handle = fileOpen( path, FO_READ | FO_DENYNONE );
   if( handle == NULL )
      return DBF_OPEN_ERROR;
   transferSet( &transfer, handle );
   size = fileSize( &transfer.file, 0 );
   if( size < 0 )
      return DBF_READ_ERROR;
   if( ( uint64_t )size > UINT32_MAX )
      return DBF_FIELD_OVERFLOW;
   status = transferTemp( &staged );
   if( status == DBF_OK )
      status = transferCopy( &transfer.file, &staged.file, ( uint64_t )size, 0 );
   if( status != DBF_OK )
      return status;
   if( !fileCommit( &staged.file ) )
      return DBF_WRITE_ERROR;
   transfer.closed = 1;
   if( !fileClose( &transfer.file ) )
      return DBF_CLOSE_ERROR;
   memcpy( pointer, area->record + field->offset, field->length );
   status = area->driver->operations.memoImport( area, field, &staged.file, ( uint64_t )size, pointer );
   if( status == DBF_OK )
   {
      memcpy( area->record + field->offset, pointer, field->length );
      area->state.dirty = 1;
   }
   return status;
}

DBF_STATUS dbfMemoInfo( DBF_MEMO_FILE *memo, int selector, ITEM *result )
{
   ITEM         value = ITEM_NIL_INIT;
   DBF_STATUS   status;
   if( memo == NULL )
   {
      if( selector == DBI_MEMOTYPE || selector == DBI_MEMOHANDLE )
      {
         value.type = IT_INTEGER;
         value.u.integer = IIF( selector == DBI_MEMOTYPE, DB_MEMO_NONE, -1 );
         ItemCopy( result, &value );
         return DBF_OK;
      }
      return DBF_UNSUPPORTED_OPERATION;
   }
   status = ready( memo );
   if( status != DBF_OK )
      return status;
   value.type = IT_INTEGER;
   switch( selector )
   {
      case DBI_MEMOTYPE: value.u.integer = memo->kind; break;
      case DBI_MEMOBLOCKSIZE: value.u.integer = memo->blockSize; break;
      case DBI_MEMOHANDLE: value.u.integer = fileHandle( &memo->file ); break;
      case DBI_MEMOVERSION: value.u.integer = memo->version; break;
      case DBI_MEMOEXT:
      {
         const char *extension = memo->kind == DB_MEMO_DBT ? ".dbt" : ( memo->kind == DB_MEMO_FPT ? ".fpt" : ".smt" );
         ItemPutStringBuffer( result, xstrdup( extension ), 4 );
         return DBF_OK;
      }
      default: return DBF_UNSUPPORTED_OPERATION;
   }
   ItemCopy( result, &value );
   return DBF_OK;
}
