/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-order.c
 *
 */

#include "dbf-order.h"

#include <xdev/dbinfo.ch>
#include <xdev/fileio.ch>
#include <math.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
   DBF         area;
   DBF_STATE   state;
   char       *record;
} DBF_ORDER_GUARD;

typedef struct
{
   DBF_ORDER         *index;
   DBF_INDEX_CURSOR cursor;
} DBF_CURSOR_GUARD;

static void setInteger( ITEM *result, int64_t value )
{
   ItemClear( result );
   result->type = IT_INTEGER;
   result->u.integer = value;
}

static void setText( ITEM *result, const char *value )
{
   ItemPutStringBuffer( result, xstrdup( value ), strlen( value ) );
}

/* The next character of UTF-8 text at *position; a character may end after length, up to limit */
static uint32_t nextChar( const unsigned char *text, size_t *position, size_t limit )
{
   uint32_t code = text[*position];
   int      more = 0;

   ++*position;
   if( code >= 0xF0 )
      more = 3;
   else if( code >= 0xE0 )
      more = 2;
   else if( code >= 0xC0 )
      more = 1;
   code &= ( uint32_t )IIF( more == 3, 0x07, IIF( more == 2, 0x0F, IIF( more == 1, 0x1F, 0xFF ) ) );
   while( more > 0 && *position < limit && ( text[*position] & 0xC0 ) == 0x80 )
   {
      code = code << 6 | ( text[*position] & 0x3F );
      ++*position;
      --more;
   }

   return code;
}

static uint32_t weightOf( uint32_t code )
{
   return IIF( code < 0x10000, dbfCollation[code], 0x10000 + code );
}

/* Text keys in the order of the collation: characters with different weights decide, the bytes
   of equal characters are equal, because no two characters have the same weight */
static int collate( const unsigned char *left, const unsigned char *right, size_t length, size_t limit )
{
   size_t leftPosition = 0, rightPosition = 0;

   while( leftPosition < length && rightPosition < length )
   {
      uint32_t leftWeight = weightOf( nextChar( left, &leftPosition, limit ) );
      uint32_t rightWeight = weightOf( nextChar( right, &rightPosition, limit ) );
      if( leftWeight != rightWeight )
         return IIF( leftWeight < rightWeight, -1, 1 );
   }

   return 0;
}

int dbfTextCompare( const char *left, size_t leftLength, const char *right, size_t rightLength )
{
   const unsigned char *a = ( const unsigned char * )left, *b = ( const unsigned char * )right;
   size_t               leftPosition = 0, rightPosition = 0;

   while( leftPosition < leftLength && rightPosition < rightLength )
   {
      uint32_t leftWeight = weightOf( nextChar( a, &leftPosition, leftLength ) );
      uint32_t rightWeight = weightOf( nextChar( b, &rightPosition, rightLength ) );
      if( leftWeight != rightWeight )
         return IIF( leftWeight < rightWeight, -1, 1 );
   }

   return ( leftPosition < leftLength ) - ( rightPosition < rightLength );
}

int dbfOrderCompare( const DBF_ORDER *index, const DBF_INDEX_KEY *left, const DBF_INDEX_KEY *right,
                     size_t length, int records )
{
   int order = IIF( index->type == 'C' && !index->binary,
                    collate( left->value, right->value, length, IIF( length > index->length, length, index->length ) ),
                    memcmp( left->value, right->value, length ) );
   if( index->descending )
      order = -order;
   if( order == 0 && records )
   {
      order = ( left->record > right->record ) - ( left->record < right->record );
      if( index->bag->cdx && index->descending )
         order = -order;
   }
   return order;
}

static DBF_INDEX_KEY *pageKey( const DBF_ORDER *index, const DBF_ORDER_PAGE *page, int slot )
{
   return ( DBF_INDEX_KEY * )( page->keys + ( size_t )slot * index->stride );
}

static void total( DBF_ORDER_PAGE *page )
{
   int slot;
   page->total = ( uint64_t )page->count;
   for( slot = 0; slot <= page->count; ++slot )
   {
      if( page->children[slot] != NULL )
         page->total += page->children[slot]->total;
   }
}

static DBF_ORDER_PAGE *pageNew( DBF_ORDER *index )
{
   DBF_ORDER_PAGE *page;
   if( index->pageCount == UINT32_MAX / NTX_PAGE_SIZE - 1 )
      return NULL;
   if( index->pageCount == index->pageCapacity )
   {
      size_t capacity = IIF( index->pageCapacity == 0, 16, index->pageCapacity * 2 );
      index->pages = ( DBF_ORDER_PAGE ** )xrealloc( index->pages, capacity * sizeof( *index->pages ) );
      index->pageCapacity = capacity;
   }
   page = ( DBF_ORDER_PAGE * )xgrab( sizeof( *page ) );
   memset( page, 0, sizeof( *page ) );
   page->number = ( uint32_t )++index->pageCount;
   page->children = ( DBF_ORDER_PAGE ** )xgrab( ( index->maximum + 2 ) * sizeof( *page->children ) );
   page->keys = ( unsigned char * )xgrab( ( index->maximum + 1 ) * index->stride );
   index->pages[page->number - 1] = page;
   memset( page->children, 0, ( index->maximum + 2 ) * sizeof( *page->children ) );
   memset( page->keys, 0, ( index->maximum + 1 ) * index->stride );
   page->count = 0;
   page->total = 0;
   index->changed = 1;
   return page;
}

void dbfOrderPagesClear( DBF_ORDER *index )
{
   size_t number;
   for( number = 0; number < index->pageCount; ++number )
   {
      DBF_ORDER_PAGE *page = index->pages[number];
      xfree( page->keys );
      xfree( page->children );
      xfree( page );
   }
   xfree( index->pages );
   index->pages = NULL;
   index->pageCount = index->pageCapacity = 0;
   index->root = NULL;
   index->freePage = 0;
}

static void bagDrop( DBF_INDEX_BAG **pointer )
{
   DBF_INDEX_BAG *bag = *pointer;
   int              remove = bag->temporary && bag->file.type != IT_NIL;
   if( --bag->references != 0 )
      return;
   dbfCdxDiscard( bag );
   if( bag->file.type != IT_NIL )
   {
      fileClose( &bag->file );
      gcUnlock( bag->file.u.pointer );
      ItemClear( &bag->file );
   }
   if( remove )
      fsDelete( bag->path );
   xfree( bag->path );
   xfree( bag );
}

static void indexLockParameters( int scheme, int64_t *offset, int64_t *length )
{
   switch( scheme )
   {
      case DB_DBFLOCK_HB64:
         *offset = INT64_C( 0x7FFFFFFF00000001 );
         *length = INT64_C( 0x10001 );
         break;
      case DB_DBFLOCK_COMIX:
      case DB_DBFLOCK_HB32:
         *offset = INT64_C( 0xFFFEFFFF );
         *length = INT64_C( 0x10001 );
         break;
      case DB_DBFLOCK_VFP:
         *offset = INT64_C( 0x7FFFFFFE );
         *length = 1;
         break;
      default:
         *offset = INT64_C( 1000000000 );
         *length = 1;
         break;
   }
}

static DBF_STATUS bagUnlock( DBF_INDEX_BAG *bag )
{
   if( --bag->lockDepth == 0 )
   {
      int64_t offset, length;
      indexLockParameters( bag->area->lockScheme, &offset, &length );
      if( bag->area->shared && !bag->exclusive &&
          !fileLock( &bag->file, offset, length, IIF( bag->lockMode == 2, FLX_EXCLUSIVE, FLX_SHARED ), 1 ) )
      {
         DBF_ORDER *index;
         for( index = bag->area->indexes; index != NULL; index = index->next )
            if( index->bag == bag )
               index->broken = 1;
         return DBF_LOCK_FAILED;
      }
      bag->lockMode = 0;
   }
   return DBF_OK;
}

void dbfOrderUnlock( DBF_INDEX_LOCK *guard )
{
   int error = fsError();
   while( guard->count != 0 )
   {
      DBF_INDEX_BAG *bag = guard->bags[--guard->count];
      bagUnlock( bag );
   }
   xfree( guard->bags );
   guard->bags = NULL;
   dbfFileLeave( &guard->file );
   if( guard->area != NULL )
   {
      --guard->area->indexLockDepth;
      guard->area = NULL;
   }
   fsSetError( error );
}

static DBF_STATUS lockBags( DBF area, int write, DBF_INDEX_LOCK *guard, const DBF_INDEX_BAG *selected )
{
   DBF_ORDER *index;
   size_t       count = 0, slot, position;
   DBF_STATUS   status;
   if( area->indexes == NULL )
      return DBF_OK;
   if( write )
   {
      status = dbfFileEnter( area, &guard->file );
      if( status != DBF_OK )
         return status;
   }
   guard->area = area;
   ++area->indexLockDepth;
   for( index = area->indexes; index != NULL; index = index->next )
      if( selected == NULL || index->bag == selected )
         ++count;
   guard->bags = ( DBF_INDEX_BAG ** )xgrab( count * sizeof( *guard->bags ) );
   count = 0;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      if( selected != NULL && index->bag != selected )
         continue;
      for( slot = 0; slot < count && guard->bags[slot] != index->bag; ++slot )
      {
      }
      if( slot == count )
      {
         for( position = count; position != 0 && xstricmp( guard->bags[position - 1]->path, index->bag->path ) > 0;
              --position )
            guard->bags[position] = guard->bags[position - 1];
         guard->bags[position] = index->bag;
         ++count;
      }
   }
   for( slot = 0; slot < count; ++slot )
   {
      DBF_INDEX_BAG *bag = guard->bags[slot];
      if( bag->lockDepth != 0 )
      {
         if( write && bag->lockMode != 2 )
            return DBF_LOCK_FAILED;
      }
      else
      {
         int64_t offset, length;
         indexLockParameters( area->lockScheme, &offset, &length );
         if( area->shared && !bag->exclusive &&
             !dbfLockWait( &bag->file, offset, length, IIF( write, FLX_EXCLUSIVE, FLX_SHARED ), DBF_LOCK_WAIT ) )
            return DBF_LOCK_FAILED;
         bag->lockMode = IIF( write, 2, 1 );
      }
      ++bag->lockDepth;
      ++guard->count;
   }
   for( slot = 0; slot < guard->count; ++slot )
   {
      DBF_INDEX_BAG *bag = guard->bags[slot];
      if( bag->initializing )
         continue;
      if( bag->cdx )
      {
         int force = 0;
         for( index = area->indexes; index != NULL; index = index->next )
            if( index->bag == bag && index->cdxHeader == 0 )
               force = 1;
         if( area->shared || force )
         {
            status = dbfCdxLoad( bag, force );
            if( status != DBF_OK )
               return status;
         }
      }
      else
      {
         int force = 0;
         for( index = area->indexes; index != NULL; index = index->next )
            if( index->bag == bag && index->ntxRoot == 0 )
               force = 1;
         if( force || ( area->shared && bag->compound ) )
         {
            status = dbfNtxDirectory( bag, force );
            if( status != DBF_OK )
               return status;
         }
         for( index = area->indexes; index != NULL; index = index->next )
            if( index->bag == bag && ( area->shared || index->ntxRoot == 0 ) )
            {
               status = dbfNtxLoad( index, index->ntxRoot == 0 );
               if( status != DBF_OK )
                  return status;
            }
      }
      if( write && bag->unbound != 0 )
         return DBF_INDEX_EXPRESSION_REQUIRED;
   }
   return DBF_OK;
}

DBF_STATUS dbfOrderLock( DBF area, int write, DBF_INDEX_LOCK *guard )
{
   return lockBags( area, write, guard, NULL );
}

/* Forces every index file of the area to disk once. Index changes reach other processes at
   once; durability comes from DbCommit() and close, the same as for the table */
DBF_STATUS dbfOrderCommit( DBF area )
{
   DBF_ORDER *index, *previous;
   if( area->readOnly )
      return DBF_OK;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      for( previous = area->indexes; previous != index && previous->bag != index->bag; previous = previous->next )
      {
      }
      if( previous == index && index->bag->file.type != IT_NIL && !fileCommit( &index->bag->file ) )
         return DBF_WRITE_ERROR;
   }
   return DBF_OK;
}

static void indexDrop( DBF_ORDER **pointer )
{
   DBF_ORDER *index = *pointer;
   if( index == NULL )
      return;
   dbfNtxDiscard( index );
   bagDrop( &index->bag );
   ItemClear( &index->block );
   ItemClear( &index->forBlock );
   ItemClear( &index->scopes[0] );
   ItemClear( &index->scopes[1] );
   dbfOrderPagesClear( index );
   xfree( index );
}

void dbfOrderCursorClear( DBF area )
{
   DBF_ORDER *index;
   for( index = area->indexes; index != NULL; index = index->next )
      index->cursor.valid = index->cursor.keyValid = 0;
}

static void listDrop( DBF area )
{
   while( area->indexes != NULL )
   {
      DBF_ORDER *index = area->indexes;
      area->indexes = index->next;
      indexDrop( &index );
   }
   area->order = NULL;
}

static const char *baseName( const char *path )
{
   const char *base = path;
   for( ; *path != '\0'; ++path )
   {
      if( *path == '/' || *path == '\\' || *path == ':' )
         base = path + 1;
   }
   return base;
}

static void invalidateRelations( DBF area )
{
   DBF_RELATION *relation;
   for( relation = area->relations; relation != NULL; relation = relation->next )
   {
      relation->child->pendingRelation = relation;
      invalidateRelations( relation->child );
   }
}

static void restore( DBF_ORDER_GUARD *guard )
{
   guard->area->indexBusy = 0;
   if( guard->record != NULL )
   {
      memcpy( guard->area->record, guard->record, guard->area->schema->recordLength );
      guard->area->state = guard->state;
      invalidateRelations( guard->area );
      xfree( guard->record );
   }
}

static void bytesDrop( DBF_TEXT *bytes )
{
   dbfTextClear( bytes );
}

static DBF_STATUS eval( DBF area, const ITEM *block, ITEM *result )
{
   CALL_CTX call = { NULL, 0, result, NULL, NULL };
   return dbfAreaEvalBlock( &call, area, block, result );
}

static DBF_STATUS valueKey( DBF_ORDER *index, const ITEM *value, DBF_INDEX_KEY *key, size_t *length )
{
   size_t position;
   *length = index->length;
   if( index->type == 'C' && value->type == IT_STRING )
   {
      DBF_TEXT     bytes __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
      DBF_STATUS   status = dbfTextCopy( value->u.string.data, value->u.string.len, &bytes );
      if( status != DBF_OK )
         return status;
      *length = dbfTextFit( bytes.data, bytes.length, index->length );
      memcpy( key->value, bytes.data, *length );
      memset( key->value + *length, ' ', index->length - *length );
   }
   else if( index->bag->cdx &&
            ( ( index->type == 'N' && IS_NUMERIC( value ) ) || ( index->type == 'D' && value->type == IT_DATE ) ) )
   {
      double   number = IIF( value->type == IT_DOUBLE, value->u.dbl, ( double )value->u.integer );
      uint64_t bits;
      if( !isfinite( number ) )
         return DBF_INVALID_INDEX_KEY;
      if( number == 0 )
         number = 0;
      memcpy( &bits, &number, sizeof( bits ) );
      bits = IIF( bits >> 63, ~bits, bits ^ ( UINT64_C( 1 ) << 63 ) );
      for( position = 0; position < 8; ++position )
         key->value[position] = ( unsigned char )( bits >> ( 56 - position * 8 ) );
   }
   else if( index->type == 'N' && IS_NUMERIC( value ) )
   {
      char         number[DBF_KEY_SIZE + 1];
      DBF_FIELD    field = { { 0 }, DBF_NUMERIC, index->length, ( uint8_t )index->decimals, 0 };
      DBF_STATUS   status = dbfFormatNumeric( &field, value, number );
      if( status != DBF_OK )
         return DBF_INVALID_INDEX_KEY;
      number[index->length] = '\0';
      position = 0;
      while( number[position] == ' ' )
         number[position++] = '0';
      if( number[position] == '-' )
      {
         number[position] = '0';
         for( position = 0; position < index->length; ++position )
         {
            if( number[position] >= '0' && number[position] <= '9' )
               number[position] = ( char )( 44 - ( number[position] - '0' ) );
         }
      }
      memcpy( key->value, number, index->length );
   }
   else if( index->type == 'D' && value->type == IT_DATE )
   {
      int  year, month, day;
      char date[9];
      dateDecode( value->u.integer, &year, &month, &day );
      if( value->u.integer == 0 )
         memset( key->value, ' ', 8 );
      else
      {
         snprintf( date, sizeof( date ), "%04d%02d%02d", year, month, day );
         memcpy( key->value, date, 8 );
      }
   }
   else if( index->type == 'L' && value->type == IT_LOGICAL )
      key->value[0] = IIF( value->u.logical, 'T', 'F' );
   else
      return DBF_INVALID_INDEX_KEY;
   return DBF_OK;
}

static DBF_STATUS evaluateKey( DBF_ORDER *index, DBF_INDEX_KEY *key, int *included )
{
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status;
   size_t       length;
   *included = 1;
   if( index->forBlock.type != IT_NIL )
   {
      status = eval( index->area, &index->forBlock, &value );
      if( status != DBF_OK )
         return status;
      if( value.type != IT_LOGICAL )
         return DBF_INVALID_INDEX_KEY;
      *included = value.u.logical != 0;
   }
   if( !*included )
      return DBF_OK;
   status = eval( index->area, &index->block, &value );
   if( status != DBF_OK )
      return status;
   key->record = ( uint32_t )index->area->state.record;
   return valueKey( index, &value, key, &length );
}

int dbfOrderKeyAt( const DBF_ORDER *index, uint64_t rank, DBF_INDEX_KEY *key )
{
   DBF_ORDER_PAGE *page = index->root;
   while( page != NULL )
   {
      int slot;
      for( slot = 0; slot <= page->count; ++slot )
      {
         uint64_t count = IIF( page->children[slot] != NULL, page->children[slot]->total, 0 );
         if( rank < count )
            break;
         rank -= count;
         if( slot < page->count )
         {
            if( rank == 0 )
            {
               memcpy( key, pageKey( index, page, slot ), sizeof( uint32_t ) + index->length );
               return 1;
            }
            --rank;
         }
      }
      if( slot > page->count )
         return 0;
      page = page->children[slot];
   }
   return 0;
}

static DBF_STATUS insert( DBF_ORDER *index, DBF_ORDER_PAGE *page, DBF_INDEX_KEY *entry,
                          DBF_ORDER_PAGE **right )
{
   int               slot = 0;
   DBF_INDEX_KEY     promoted;
   DBF_ORDER_PAGE *child = NULL;
   DBF_STATUS        status;
   while( slot < page->count && dbfOrderCompare( index, pageKey( index, page, slot ), entry, index->length,
                                                 index->sortRecords ) < IIF( index->sortRecords, 0, 1 ) )
      ++slot;
   if( page->children[slot] != NULL )
   {
      memcpy( &promoted, entry, sizeof( uint32_t ) + index->length );
      status = insert( index, page->children[slot], &promoted, &child );
      if( status != DBF_OK )
         return status;
      if( child == NULL )
      {
         total( page );
         *right = NULL;
         return DBF_OK;
      }
   }
   else
      memcpy( &promoted, entry, sizeof( uint32_t ) + index->length );
   memmove( pageKey( index, page, slot + 1 ), pageKey( index, page, slot ), ( page->count - slot ) * index->stride );
   memmove( page->children + slot + 2, page->children + slot + 1, ( page->count - slot ) * sizeof( *page->children ) );
   memcpy( pageKey( index, page, slot ), &promoted, sizeof( uint32_t ) + index->length );
   page->children[slot + 1] = child;
   ++page->count;
   *right = NULL;
   if( page->count > index->maximum )
   {
      int               middle = index->maximum / 2;
      DBF_ORDER_PAGE *split = pageNew( index );
      if( split == NULL )
         return DBF_TEXT_OVERFLOW;
      split->count = middle;
      memcpy( split->keys, pageKey( index, page, middle + 1 ), middle * index->stride );
      memcpy( split->children, page->children + middle + 1, ( middle + 1 ) * sizeof( *split->children ) );
      memcpy( entry, pageKey( index, page, middle ), sizeof( uint32_t ) + index->length );
      page->count = middle;
      total( split );
      *right = split;
   }
   total( page );
   return DBF_OK;
}

static DBF_STATUS syncOrder( DBF_ORDER *index )
{
   DBF_STATUS status = IIF( index->bag->cdx, dbfCdxSync( index->bag ), dbfNtxSync( index ) );
   if( status != DBF_OK )
   {
      DBF_ORDER *order;
      for( order = index->area->indexes; order != NULL; order = order->next )
         if( order->bag == index->bag )
            order->broken = 1;
   }
   return status;
}

static void sort( DBF_ORDER *index, unsigned char *keys, unsigned char *scratch, size_t count )
{
   size_t middle, left, right, output;
   if( count < 2 )
      return;
   middle = count / 2;
   sort( index, keys, scratch, middle );
   sort( index, keys + middle * index->stride, scratch, count - middle );
   left = output = 0;
   right = middle;
   while( left < middle || right < count )
   {
      size_t selected;
      if( right == count ||
          ( left < middle &&
            dbfOrderCompare( index, ( DBF_INDEX_KEY * )( keys + left * index->stride ),
                             ( DBF_INDEX_KEY * )( keys + right * index->stride ), index->length, 1 ) <= 0 ) )
         selected = left++;
      else
         selected = right++;
      memcpy( scratch + output++ * index->stride, keys + selected * index->stride, index->stride );
   }
   memcpy( keys, scratch, count * index->stride );
}

static DBF_STATUS boundary( DBF_ORDER *index, int bottom, DBF_INDEX_CURSOR *cursor );
static DBF_STATUS cursorStep( DBF_ORDER *index, DBF_INDEX_CURSOR *cursor, int backwards );
static DBF_STATUS find( DBF_ORDER *index, const DBF_INDEX_KEY *key, size_t length, int records, int strict,
                        int backwards, DBF_INDEX_CURSOR *cursor );
static int          compareScope( const DBF_ORDER *index, const DBF_INDEX_KEY *key );
static DBF_STATUS   currentKey( DBF_ORDER *index, DBF_INDEX_CURSOR *cursor );

static DBF_STATUS buildEval( DBF_ORDER *index, const DBF_INDEX_BUILD *build, uint64_t *step, int *proceed )
{
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status;
   *proceed = 1;
   if( *step >= build->step )
   {
      *step = 0;
      status = eval( index->area, &build->evalBlock, &value );
      if( status != DBF_OK )
         return status;
      if( value.type != IT_LOGICAL )
         return DBF_INVALID_INDEX_KEY;
      *proceed = value.u.logical;
   }
   if( *proceed )
      ++*step;
   return DBF_OK;
}

static void buildingDrop( DBF *area )
{
   ( *area )->indexBuilding = NULL;
   ( *area )->indexKeysIncluded = 0;
   ( *area )->indexEvalStep = 0;
}

static DBF_STATUS buildOrder( DBF_ORDER *index, const DBF_INDEX_BUILD *build )
{
   DBF                area = index->area;
   DBF                building __attribute__( ( cleanup( buildingDrop ) ) ) = area;
   DBF_ORDER_GUARD    guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
   DBF_TEXT           keys __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   DBF_TEXT           scratch __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   DBF_STATUS         status;
   ITEM               evaluated __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_ORDER         *source = NULL;
   DBF_INDEX_CURSOR   cursor = { 0 };
   uint64_t           record, count, remaining = 0, step = 0;
   size_t             keyCount = 0, capacity;
   status = dbfAreaRecordCount( area, &count );
   if( status != DBF_OK )
      return status;
   if( count > UINT32_MAX || count > PTRDIFF_MAX / index->stride )
      return DBF_TEXT_OVERFLOW;
   guard.record = ( char * )xgrab( area->schema->recordLength );
   memcpy( guard.record, area->record, area->schema->recordLength );
   capacity = ( size_t )count;
   keys.data = ( char * )xgrab( IIF( count != 0, ( size_t )count * index->stride, 1 ) );
   step = IIF( build != NULL, build->step, 0 );
   record = 1;
   if( build != NULL && build->scoped )
   {
      source = area->order;
      if( build->record != 0 )
      {
         record = build->record;
         remaining = 1;
      }
      else if( build->rest || build->next != 0 )
      {
         record = IIF( build->start != 0, build->start, guard.state.record );
         remaining = build->next;
      }
      else if( !build->current && !build->useFilter )
         source = NULL;
      if( source != NULL )
      {
         if( record != 1 || build->rest || build->next != 0 || build->record != 0 )
         {
            status = dbfAreaGoTo( area, record );
            if( status == DBF_OK && !area->state.eof )
               status = currentKey( source, &cursor );
            record = IIF( area->state.eof, count + 1, area->state.record );
         }
         else
         {
            status = boundary( source, 0, &cursor );
            record = IIF( cursor.valid, cursor.key.record, count + 1 );
         }
         if( status != DBF_OK )
            return status;
      }
   }
   if( index->custom )
      record = count + 1;
   // Index being built and keys added so far, read by OrdInfo() in the EVAL block
   building->indexBuilding = index;
   building->indexKeysIncluded = 0;
   building->indexEvalStep = IIF( build != NULL, build->step, 0 );
   area->indexBusy = 1;
   while( record != 0 && record <= count )
   {
      int             included = 1;
      DBF_INDEX_KEY   key;
      if( source != NULL && compareScope( source, &cursor.key ) != 0 )
         break;
      status = area->driver->operations.read( area, record, area->record, area->schema->recordLength );
      if( status != DBF_OK )
         return status;
      area->state.record = record;
      area->state.bof = area->state.eof = area->state.found = area->state.dirty = 0;
      area->state.deleted = area->record[0] == '*';
      invalidateRelations( area );
      if( build != NULL && build->useFilter )
      {
         status = dbfAreaAccept( area, setDeleted, &included );
         if( status != DBF_OK )
            return status;
         if( !included )
            goto next_record;
      }
      if( index->bag->cdx && build != NULL && build->evalBlock.type == IT_BLOCK )
      {
         int proceed;
         status = buildEval( index, build, &step, &proceed );
         if( status != DBF_OK )
            return status;
         if( !proceed )
            break;
      }
      if( included && build != NULL && build->whileBlock.type == IT_BLOCK )
      {
         status = eval( area, &build->whileBlock, &evaluated );
         if( status != DBF_OK )
            return status;
         if( evaluated.type != IT_LOGICAL )
            return DBF_INVALID_INDEX_KEY;
         if( !evaluated.u.logical )
            break;
      }
      if( included )
      {
         status = evaluateKey( index, &key, &included );
         if( status != DBF_OK )
            return status;
         if( included )
         {
            if( keyCount == capacity )
            {
               size_t grown = IIF( capacity != 0, capacity * 2, 1 );
               if( grown < capacity || grown > PTRDIFF_MAX / index->stride )
                  return DBF_TEXT_OVERFLOW;
               keys.data = ( char * )xrealloc( keys.data, grown * index->stride );
               capacity = grown;
            }
            memcpy( keys.data + keyCount++ * index->stride, &key, sizeof( uint32_t ) + index->length );
            area->indexKeysIncluded = keyCount;
         }
      }
      if( remaining != 0 && --remaining == 0 )
         break;
      if( !index->bag->cdx && build != NULL && build->evalBlock.type == IT_BLOCK )
      {
         int proceed;
         status = buildEval( index, build, &step, &proceed );
         if( status != DBF_OK )
            return status;
         if( !proceed )
         {
            index->partial = 1;
            break;
         }
      }
   next_record:
      if( source != NULL )
      {
         status = cursorStep( source, &cursor, 0 );
         if( status != DBF_OK )
            return status;
         record = IIF( cursor.valid, cursor.key.record, count + 1 );
      }
      else
         ++record;
   }
   if( index->bag->cdx && !index->custom && count != 0 && build != NULL && build->evalBlock.type == IT_BLOCK &&
       step != 0 )
   {
      if( record == 0 || record > count )
      {
         area->indexBusy = 0;
         status = dbfAreaGoTo( area, 0 );
         area->indexBusy = 1;
         if( status != DBF_OK )
            return status;
      }
      status = eval( area, &build->evalBlock, &evaluated );
      if( status != DBF_OK )
         return status;
      if( evaluated.type != IT_LOGICAL )
         return DBF_INVALID_INDEX_KEY;
   }
   scratch.data = ( char * )xgrab( IIF( keyCount != 0, keyCount * index->stride, 1 ) );
   sort( index, ( unsigned char * )keys.data, ( unsigned char * )scratch.data, keyCount );
   dbfOrderPagesClear( index );
   index->broken = 1;
   index->root = pageNew( index );
   if( index->root == NULL )
      return DBF_TEXT_OVERFLOW;
   for( record = 0; record < keyCount; ++record )
   {
      const DBF_INDEX_KEY *key = ( const DBF_INDEX_KEY * )( keys.data + record * index->stride );
      DBF_INDEX_KEY          entry;
      DBF_ORDER_PAGE        *right;
      if( index->unique && record != 0 &&
          dbfOrderCompare( index, ( const DBF_INDEX_KEY * )( keys.data + ( record - 1 ) * index->stride ), key,
                           index->length, 0 ) == 0 )
         continue;
      memcpy( &entry, key, sizeof( uint32_t ) + index->length );
      status = insert( index, index->root, &entry, &right );
      if( status != DBF_OK )
         return status;
      if( right != NULL )
      {
         DBF_ORDER_PAGE *root = pageNew( index );
         if( root == NULL )
            return DBF_TEXT_OVERFLOW;
         root->count = 1;
         memcpy( pageKey( index, root, 0 ), &entry, sizeof( uint32_t ) + index->length );
         root->children[0] = index->root;
         root->children[1] = right;
         total( root );
         index->root = root;
      }
   }
   index->broken = 0;
   if( index->bag->cdx )
      index->bag->cdxRebuild = 1;
   return DBF_OK;
}

static DBF_STATUS bagPath( DBF area, const char *path, DBF_INDEX_BAG *bag )
{
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_TEXT     bytes __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   const char  *base, *extension;
   size_t       length;
   DBF_STATUS   status;
   if( !bag->cdx && path[0] == '\0' )
      return DBF_INVALID_ARGUMENT;
   if( path[0] == '\0' )
   {
      status = dbfAreaInfo( area, DBI_FULLPATH, &value );
      if( status != DBF_OK )
         return status;
      base = baseName( value.u.string.data );
      extension = strrchr( base, '.' );
      length = IIF( extension != NULL, ( size_t )( extension - value.u.string.data ), value.u.string.len );
      dbfTextClear( &bytes );
      bytes.data = ( char * )xgrab( length + 5 );
      memcpy( bytes.data, value.u.string.data, length );
      strcpy( bytes.data + length, ".cdx" );
      bag->structural = 1;
   }
   else
   {
      base = baseName( path );
      length = strlen( path );
      dbfTextClear( &bytes );
      bytes.data = ( char * )xgrab( length + 5 );
      strcpy( bytes.data, path );
      if( strchr( base, '.' ) == NULL )
         strcat( bytes.data, IIF( bag->cdx, ".cdx", IIF( bag->compound, ".ctx", ".ntx" ) ) );
   }
   bag->path = fileDefName( bytes.data );
   if( bag->cdx && !bag->structural )
   {
      status = dbfAreaInfo( area, DBI_FULLPATH, &value );
      if( status != DBF_OK )
         return status;
      base = baseName( value.u.string.data );
      extension = strrchr( base, '.' );
      length = IIF( extension != NULL, ( size_t )( extension - value.u.string.data ), value.u.string.len );
      dbfTextClear( &bytes );
      bytes.data = ( char * )xgrab( length + 5 );
      memcpy( bytes.data, value.u.string.data, length );
      strcpy( bytes.data + length, ".cdx" );
      bag->structural = xstricmp( bag->path, bytes.data ) == 0;
   }
   return DBF_OK;
}

static DBF_STATUS indexDefine( DBF area, const DBF_INDEX_OPTIONS *options, DBF_ORDER **result )
{
   DBF_ORDER *index __attribute__( ( cleanup( indexDrop ) ) ) = NULL;
   ITEM         value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_TEXT     bytes __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   DBF_STATUS   status;
   const char  *base, *extension;
   size_t       length;
   if( options->expression[0] == '\0' )
      return DBF_INVALID_ARGUMENT;
   index = ( DBF_ORDER * )xgrab( sizeof( *index ) );
   memset( index, 0, sizeof( *index ) );
   index->bag = ( DBF_INDEX_BAG * )xgrab( sizeof( *index->bag ) );
   memset( index->bag, 0, sizeof( *index->bag ) );
   index->bag->area = area;
   index->bag->references = 1;
   index->bag->cdx = strcmp( area->driver->name, "DBFCDX" ) == 0;
   index->bag->largeFile = area->lockScheme == DB_DBFLOCK_HB64;
   if( options->build != NULL )
   {
      index->custom = options->build->custom;
      index->template = index->multiKey = index->custom && index->bag->cdx;
      index->partial = options->build->scoped;
      index->bag->compound = !index->bag->cdx && options->build->compound;
      index->bag->temporary = options->build->temporary;
      index->bag->exclusive = options->build->exclusive || options->build->temporary;
   }
   index->area = area;
   index->opening = options->existing;
   index->sortRecords = 1;
   index->unique = options->unique != 0;
   index->descending = options->descending != 0;
   ItemCopy( &index->block, options->block );
   if( options->forBlock != NULL )
      ItemCopy( &index->forBlock, options->forBlock );
   status = dbfTextCopy( options->expression, strlen( options->expression ), &bytes );
   if( status != DBF_OK )
      return status;
   if( bytes.length >= sizeof( index->expression ) )
      return DBF_TEXT_OVERFLOW;
   memcpy( index->expression, bytes.data, bytes.length );
   if( options->condition != NULL )
   {
      status = dbfTextCopy( options->condition, strlen( options->condition ), &bytes );
      if( status != DBF_OK )
         return status;
      if( bytes.length >= sizeof( index->condition ) )
         return DBF_TEXT_OVERFLOW;
      memcpy( index->condition, bytes.data, bytes.length );
   }
   {
      DBF_ORDER_GUARD guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
      area->indexBusy = 1;
      status = eval( area, &index->block, &value );
   }
   if( status != DBF_OK )
      return status;
   if( value.type == IT_STRING )
   {
      status = dbfTextCopy( value.u.string.data, value.u.string.len, &bytes );
      if( status != DBF_OK )
         return status;
      if( !options->existing &&
          ( bytes.length == 0 || bytes.length > ( size_t )IIF( index->bag->cdx, 240, DBF_KEY_SIZE ) ) )
         return DBF_INVALID_INDEX_KEY;
      index->type = 'C';
      index->length = ( uint16_t )IIF( options->existing, 1, bytes.length );
   }
   else if( IS_NUMERIC( &value ) )
   {
      size_t field = dbfSchemaFindField( area->schema, options->expression );
      index->type = 'N';
      index->length = ( uint16_t )IIF( index->bag->cdx, 8, 20 );
      if( !options->existing && !index->bag->cdx && value.type != IT_INTEGER && setDecimals >= index->length )
         return DBF_INVALID_INDEX_KEY;
      index->decimals =
         ( uint16_t )IIF( options->existing || index->bag->cdx || value.type == IT_INTEGER, 0, setDecimals );
      if( !index->bag->cdx && field != 0 && area->schema->fields[field - 1].type == DBF_NUMERIC )
      {
         index->length = area->schema->fields[field - 1].length;
         index->decimals = area->schema->fields[field - 1].decimals;
      }
      if( index->decimals >= index->length )
         return DBF_INVALID_INDEX_KEY;
   }
   else if( value.type == IT_DATE || value.type == IT_LOGICAL )
   {
      index->type = IIF( value.type == IT_DATE, 'D', 'L' );
      index->length = IIF( index->type == 'D', 8, 1 );
   }
   else
      return DBF_INVALID_INDEX_KEY;
   index->stride = ( sizeof( uint32_t ) + index->length + 3 ) & ~( size_t )3;
   index->maximum = ( NTX_PAGE_SIZE - 2 ) / ( index->length + 10 ) - 1;
   index->maximum &= ( uint16_t )~1;
   status = bagPath( area, options->path, index->bag );
   if( status != DBF_OK )
      return status;
   base = baseName( index->bag->path );
   extension = strrchr( base, '.' );
   length = IIF( extension != NULL, ( size_t )( extension - base ), strlen( base ) );
   if( options->name != NULL && options->name[0] != '\0' )
   {
      base = options->name;
      length = strlen( base );
   }
   if( length == 0 )
      return DBF_INVALID_ARGUMENT;
   status = dbfTextCopy( base, length, &bytes );
   if( status != DBF_OK )
      return status;
   if( options->existing && options->name != NULL && bytes.length > 10 )
      return DBF_INVALID_ARGUMENT;
   length = IIF( bytes.length > 10, 10, bytes.length );
   strncpyUpperTrim( index->diskName, bytes.data, length );
   status = dbfTextCopy( index->diskName, strlen( index->diskName ), &bytes );
   if( status != DBF_OK )
      return status;
   memcpy( index->name, bytes.data, bytes.length );
   if( options->existing && index->forBlock.type == IT_BLOCK )
   {
      DBF_ORDER_GUARD guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
      area->indexBusy = 1;
      status = eval( area, &index->forBlock, &value );
      if( status != DBF_OK )
         return status;
      if( value.type != IT_LOGICAL )
         return DBF_INVALID_INDEX_KEY;
   }
   *result = index;
   index = NULL;
   return DBF_OK;
}

DBF_STATUS dbfOrderCreate( DBF area, const DBF_INDEX_OPTIONS *options )
{
   DBF_ORDER    *index __attribute__( ( cleanup( indexDrop ) ) ) = NULL;
   ITEM          value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_ORDER **position;
   DBF_STATUS    status;
   void         *handle;
   if( area->indexBusy || area->indexLockDepth != 0 )
      return DBF_INVALID_STATE;
   if( strcmp( area->driver->name, "DBFNTX" ) != 0 && strcmp( area->driver->name, "DBFCDX" ) != 0 )
      return DBF_UNSUPPORTED_OPERATION;
   status = dbfAreaPrepare( area );
   if( status == DBF_OK )
      status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   status = indexDefine( area, options, &index );
   if( status != DBF_OK )
      return status;
   if( area->shared && index->bag->structural )
      return DBF_INDEX_EXPRESSION_REQUIRED;
   {
      DBF_INDEX_LOCK guard __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
      DBF_ORDER       *old;
      int              bind = 0, isFile = 0, isDirectory, published = 0;
      int              compound = index->bag->compound;
      for( old = area->indexes; old != NULL; old = old->next )
      {
         if( xstricmp( old->bag->path, index->bag->path ) == 0 )
         {
            if( !old->bag->cdx && ( old->bag->compound || ( options->build != NULL && options->build->compound ) ) )
            {
               DBF_ORDER *tag;
               size_t       count = 0;
               int          replacing = 0;
               for( tag = area->indexes; tag != NULL; tag = tag->next )
                  if( tag->bag == old->bag )
                  {
                     ++count;
                     replacing |= strcmp( tag->diskName, index->diskName ) == 0;
                  }
               if( count == 63 && !replacing )
                  return DBF_TEXT_OVERFLOW;
            }
            bagDrop( &index->bag );
            index->bag = old->bag;
            ++index->bag->references;
            break;
         }
      }
      if( index->bag->file.type == IT_NIL )
      {
         fsExists( index->bag->path, &isFile, &isDirectory );
         bind = area->shared && isFile;
         if( !bind && area->readOnly )
            return DBF_READ_ONLY;
         if( !bind && area->shared )
         {
            status = dbfAreaInfo( area, DBI_ISFLOCK, &value );
            if( status != DBF_OK )
               return status;
            if( !value.u.logical )
               return DBF_SHARED_OPERATION;
         }
         if( !bind && ( index->bag->cdx || index->bag->compound ) && isFile )
            return DBF_INDEX_EXPRESSION_REQUIRED;
         if( !bind )
         {
            status = buildOrder( index, options->build );
            if( status != DBF_OK )
               return status;
         }
         handle = IIF( bind,
                       fileOpen( index->bag->path, IIF( area->readOnly, FO_READ, FO_READWRITE ) |
                                                        IIF( index->bag->exclusive, FO_EXCLUSIVE, FO_DENYNONE ) ),
                       fileCreate( index->bag->path, 0 ) );
         if( handle == NULL )
            return IIF( bind, DBF_OPEN_ERROR, DBF_CREATE_ERROR );
         ItemPutPtrGC( &index->bag->file, handle );
         gcLock( handle );
         index->bag->initializing = !bind;
      }
      else
      {
         bind = area->shared;
         if( !bind )
         {
            DBF_INDEX_LOCK buildLock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
            if( area->readOnly )
               return DBF_READ_ONLY;
            status = dbfOrderLock( area, 1, &buildLock );
            if( status == DBF_OK )
               status = buildOrder( index, options->build );
            if( status != DBF_OK )
               return status;
         }
      }
      for( position = &area->indexes; *position != NULL; position = &( *position )->next )
      {
      }
      *position = index;
      if( !bind )
         index->bag->initializing = 1;
      status = dbfOrderLock( area, !bind, &guard );
      if( status == DBF_OK && !bind )
      {
         DBF_ORDER **replacement = &area->indexes;
         if( compound && !index->bag->compound )
         {
            for( old = area->indexes; old != index; old = old->next )
               if( old->bag == index->bag )
               {
                  index->bag->ntxFreePage = old->freePage;
                  break;
               }
            index->bag->compound = 1;
         }
         while( *replacement != index )
         {
            DBF_ORDER *old = *replacement;
            if( old->bag == index->bag &&
                ( ( !index->bag->cdx && !index->bag->compound ) || strcmp( old->diskName, index->diskName ) == 0 ) )
            {
               *replacement = old->next;
               if( area->order == old )
                  area->order = NULL;
               if( old->bag->compound && old->ntxRoot != 0 )
               {
                  status = dbfNtxRelease( old, old->ntxRoot, 0 );
                  if( index->ntxHeader == 0 )
                     index->ntxHeader = old->ntxHeader;
                  if( status != DBF_OK )
                  {
                     DBF_ORDER *tag;
                     old->next = *replacement;
                     *replacement = old;
                     *position = NULL;
                     index->bag->initializing = 0;
                     for( tag = area->indexes; tag != NULL; tag = tag->next )
                        if( tag->bag == index->bag )
                           tag->broken = 1;
                     return status;
                  }
               }
               indexDrop( &old );
            }
            else
               replacement = &old->next;
         }
         position = replacement;
         published = 1;
         status = syncOrder( index );
      }
      if( status == DBF_OK && index->bag->structural )
         status = dbfFileIndexFlag( area, 1 );
      dbfOrderUnlock( &guard );
      index->bag->initializing = 0;
      if( status != DBF_OK )
      {
         if( published )
         {
            area->order = index;
            index = NULL;
         }
         else
            *position = NULL;
         return status;
      }
      if( area->shared && !bind )
      {
         fileClose( &index->bag->file );
         gcUnlock( index->bag->file.u.pointer );
         ItemClear( &index->bag->file );
         handle =
            fileOpen( index->bag->path, FO_READWRITE | IIF( index->bag->exclusive, FO_EXCLUSIVE, FO_DENYNONE ) );
         if( handle == NULL )
         {
            *position = NULL;
            return DBF_OPEN_ERROR;
         }
         ItemPutPtrGC( &index->bag->file, handle );
         gcLock( handle );
      }
   }
   for( position = &area->indexes; *position != NULL; )
   {
      DBF_ORDER *old = *position;
      if( old != index && ( ( old->bag == index->bag && ( ( !index->bag->cdx && !index->bag->compound ) ||
                                                          strcmp( old->diskName, index->diskName ) == 0 ) ) ||
                            ( !options->additive && old->bag != index->bag ) ) )
      {
         *position = old->next;
         if( area->order == old )
            area->order = NULL;
         indexDrop( &old );
      }
      else
         position = &old->next;
   }
   area->order = index;
   index = NULL;
   return dbfAreaGoTop( area, setDeleted );
}

DBF_STATUS dbfOrderOpen( DBF area, const char *path, const ITEM *bindings )
{
   struct _DBF     staged __attribute__( ( cleanup( listDrop ) ) ) = { 0 };
   DBF_INDEX_BAG   lookup = { 0 };
   DBF_TEXT        resolved __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   DBF_ORDER      *index, **tail, **next = &staged.indexes;
   DBF_STATUS      status;
   int64_t         tag, count;
   void           *handle;
   int             stale = 0;
   if( area->indexBusy || area->indexLockDepth != 0 )
      return DBF_INVALID_STATE;
   if( strcmp( area->driver->name, "DBFNTX" ) != 0 && strcmp( area->driver->name, "DBFCDX" ) != 0 )
      return DBF_UNSUPPORTED_OPERATION;
   status = dbfAreaPrepare( area );
   if( status == DBF_OK )
      status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   lookup.cdx = strcmp( area->driver->name, "DBFCDX" ) == 0;
   status = bagPath( area, path, &lookup );
   resolved.data = lookup.path;
   if( status != DBF_OK )
      return status;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      if( xstricmp( index->bag->path, lookup.path ) == 0 )
      {
         if( bindings != NULL && bindings->type != IT_NIL )
            return DBF_INVALID_STATE;
         if( area->order == NULL )
         {
            area->order = index;
            return dbfAreaGoTop( area, setDeleted );
         }
         return DBF_OK;
      }
   }
   if( bindings == NULL || bindings->type == IT_NIL )
      return DBF_INDEX_EXPRESSION_REQUIRED;
   if( bindings->type != IT_ARRAY || ( count = ArrayLen( bindings ) ) == 0 )
      return DBF_INVALID_ARGUMENT;
   for( tag = 1; tag <= count; ++tag )
   {
      const ITEM *row = ArrayGetItemPtr( bindings, ( size_t )tag );
      const ITEM *item;
      size_t        column;
      if( row->type != IT_ARRAY || ArrayLen( row ) != 5 )
         return DBF_INVALID_ARGUMENT;
      for( column = 1; column <= 5; column += 3 )
      {
         item = ArrayGetItemPtr( row, column );
         if( item->type != IT_NIL &&
             ( item->type != IT_STRING || memchr( item->u.string.data, 0, item->u.string.len ) != NULL ) )
            return DBF_INVALID_ARGUMENT;
      }
      item = ArrayGetItemPtr( row, 2 );
      if( item->type != IT_STRING || item->u.string.len == 0 ||
          memchr( item->u.string.data, 0, item->u.string.len ) != NULL ||
          ArrayGetItemPtr( row, 3 )->type != IT_BLOCK )
         return DBF_INVALID_ARGUMENT;
      item = ArrayGetItemPtr( row, 4 );
      if( ( item->type == IT_STRING && item->u.string.len != 0 ) !=
             ( ArrayGetItemPtr( row, 5 )->type == IT_BLOCK ) ||
          ( ArrayGetItemPtr( row, 5 )->type != IT_NIL && ArrayGetItemPtr( row, 5 )->type != IT_BLOCK ) )
         return DBF_INVALID_ARGUMENT;
   }

   if( !lookup.cdx && count > 63 )
      return DBF_UNSUPPORTED_FORMAT;
   for( tag = 1; tag <= count; ++tag )
   {
      const ITEM         *row = ArrayGetItemPtr( bindings, ( size_t )tag );
      const ITEM         *name = ArrayGetItemPtr( row, 1 );
      const ITEM         *condition = ArrayGetItemPtr( row, 4 );
      DBF_INDEX_OPTIONS options = { 0 };
      DBF_ORDER          *defined __attribute__( ( cleanup( indexDrop ) ) ) = NULL;
      options.path = path;
      options.name = IIF( name->type == IT_STRING, name->u.string.data, NULL );
      options.expression = ArrayGetCPtr( row, 2 );
      options.block = ArrayGetItemPtr( row, 3 );
      options.condition = IIF( condition->type == IT_STRING, condition->u.string.data, NULL );
      options.forBlock = IIF( ArrayGetItemPtr( row, 5 )->type == IT_BLOCK, ArrayGetItemPtr( row, 5 ), NULL );
      options.existing = 1;
      status = indexDefine( area, &options, &defined );
      if( status != DBF_OK )
         return status;
      for( index = staged.indexes; index != NULL; index = index->next )
      {
         if( strcmp( index->diskName, defined->diskName ) == 0 )
            return DBF_DUPLICATE_NAME;
      }
      if( staged.indexes != NULL )
      {
         bagDrop( &defined->bag );
         defined->bag = staged.indexes->bag;
         ++defined->bag->references;
      }
      *next = defined;
      next = &defined->next;
      defined = NULL;
   }
   handle = fileOpen( staged.indexes->bag->path,
                      IIF( area->readOnly, FO_READ, FO_READWRITE ) | IIF( area->shared, FO_DENYNONE, FO_EXCLUSIVE ) );
   if( handle == NULL )
      return DBF_OPEN_ERROR;
   ItemPutPtrGC( &staged.indexes->bag->file, handle );
   gcLock( handle );
   for( tail = &area->indexes; *tail != NULL; tail = &( *tail )->next )
   {
   }
   *tail = staged.indexes;
   {
      DBF_INDEX_LOCK guard __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
      status = dbfOrderLock( area, 0, &guard );
      if( status == DBF_OK && staged.indexes->bag->unbound != 0 )
         status = DBF_INDEX_EXPRESSION_REQUIRED;
      dbfOrderUnlock( &guard );
   }
   *tail = NULL;
   if( status != DBF_OK )
      return status;
   if( lookup.cdx )
   {
      DBF_ORDER *sorted = NULL;
      while( staged.indexes != NULL )
      {
         DBF_ORDER **position = &sorted;
         index = staged.indexes;
         staged.indexes = index->next;
         while( *position != NULL && strcmp( ( *position )->diskName, index->diskName ) < 0 )
            position = &( *position )->next;
         index->next = *position;
         *position = index;
      }
      staged.indexes = sorted;
   }
   for( index = staged.indexes; index != NULL; index = index->next )
   {
      index->opening = 0;
      stale = stale || index->stale;
      index->stale = 0;
   }
   /* An index of text keys in the order of bytes is built again; that needs the table for this
      program alone */
   if( stale && ( area->shared || area->readOnly ) )
      return DBF_INDEX_COLLATION;
   *tail = staged.indexes;
   index = IIF( area->order == NULL, staged.indexes, NULL );
   if( index != NULL )
      area->order = index;
   staged.indexes = NULL;
   if( stale )
      return dbfOrderRebuild( area );
   return IIF( index != NULL, dbfAreaGoTop( area, setDeleted ), DBF_OK );
}

void dbfOrderDispose( DBF area )
{
   listDrop( area );
   ItemClear( &area->indexCondition );
   ItemClear( &area->indexConditionText );
   ItemClear( &area->indexBuild.whileBlock );
   ItemClear( &area->indexBuild.evalBlock );
}

DBF_STATUS dbfOrderClear( DBF area )
{
   DBF_STATUS status;
   if( area->indexBusy || area->indexLockDepth != 0 )
      return DBF_INVALID_STATE;
   status = dbfAreaFlush( area );
   if( status == DBF_OK )
      status = dbfOrderCommit( area );
   if( status == DBF_OK )
      listDrop( area );
   return status;
}

DBF_STATUS dbfOrderRebuild( DBF area )
{
   DBF_INDEX_LOCK lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_ORDER       *index;
   DBF_STATUS       status;
   if( area->indexBusy || area->indexLockDepth != 0 )
      return DBF_INVALID_STATE;
   if( area->shared )
   {
      ITEM locked __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      status = dbfAreaInfo( area, DBI_ISFLOCK, &locked );
      if( status != DBF_OK )
         return status;
      if( !locked.u.logical )
         return DBF_SHARED_OPERATION;
   }
   if( area->readOnly )
      return DBF_READ_ONLY;
   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
      return status;
   if( area->state.dirty )
   {
      status = dbfAreaFlush( area );
      if( status != DBF_OK )
         return status;
   }
   status = dbfOrderLock( area, 1, &lock );
   if( status != DBF_OK )
      return status;
   area->indexReindex = 1;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      index->broken = 1;
      status = buildOrder( index, NULL );
      if( status != DBF_OK )
      {
         area->indexReindex = 0;
         return status;
      }
   }
   area->indexReindex = 0;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      status = syncOrder( index );
      if( status != DBF_OK )
         return status;
   }
   dbfOrderUnlock( &lock );
   return dbfAreaGoTop( area, setDeleted );
}

DBF_STATUS dbfOrderPrepare( DBF area )
{
   DBF_ORDER        *index;
   DBF_STATUS        status;
   DBF_ORDER_GUARD   guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
   if( area->indexes == NULL )
      return DBF_OK;
   if( area->state.record > UINT32_MAX )
      return DBF_TEXT_OVERFLOW;
   guard.record = ( char * )xgrab( area->schema->recordLength );
   memcpy( guard.record, area->record, area->schema->recordLength );
   area->indexBusy = 1;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      if( index->broken )
         return DBF_RECOVERY_REQUIRED;
      if( index->custom )
         continue;
      status = evaluateKey( index, &index->newKey, &index->newIncluded );
      if( status != DBF_OK )
         return status;
   }
   if( area->indexNewRecord )
   {
      for( index = area->indexes; index != NULL; index = index->next )
         index->oldIncluded = 0;
      return DBF_OK;
   }
   status = area->driver->operations.read( area, area->state.record, area->record, area->schema->recordLength );
   if( status != DBF_OK )
      return status;
   area->state.deleted = area->record[0] == '*';
   invalidateRelations( area );
   for( index = area->indexes; index != NULL; index = index->next )
   {
      if( index->custom )
         continue;
      status = evaluateKey( index, &index->oldKey, &index->oldIncluded );
      if( status != DBF_OK )
         return status;
   }
   return DBF_OK;
}

DBF_STATUS dbfOrderApply( DBF area )
{
   DBF_ORDER *index;
   DBF_STATUS first = DBF_OK;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      if( index->custom )
         continue;
      const DBF_INDEX_KEY *removed = IIF( index->oldIncluded, &index->oldKey, NULL );
      const DBF_INDEX_KEY *added = IIF( index->newIncluded, &index->newKey, NULL );
      DBF_STATUS             status =
         IIF( index->bag->cdx, dbfCdxChange( index, removed, added ), dbfNtxChange( index, removed, added ) );
      if( status == DBF_OK && index->bag->compound )
         status = syncOrder( index );
      if( status != DBF_OK )
         index->broken = 1;
      if( first == DBF_OK )
         first = status;
   }
   for( index = area->indexes; index != NULL; index = index->next )
   {
      DBF_STATUS status = syncOrder( index );
      if( first == DBF_OK )
         first = status;
   }
   return first;
}

static DBF_STATUS find( DBF_ORDER *index, const DBF_INDEX_KEY *key, size_t length, int records, int strict,
                        int backwards, DBF_INDEX_CURSOR *cursor )
{
   backwards = backwards != index->reversed;
   return IIF( index->bag->cdx, dbfCdxFind( index, key, length, records, strict, backwards, cursor ),
               dbfNtxFind( index, key, length, records, strict, backwards, cursor ) );
}

static DBF_STATUS cursorStep( DBF_ORDER *index, DBF_INDEX_CURSOR *cursor, int backwards )
{
   DBF_INDEX_KEY   previous = cursor->key;
   int             wasValid = cursor->valid;
   DBF_STATUS      status;
   backwards = backwards != index->reversed;
   do
   {
      status =
         IIF( index->bag->cdx, dbfCdxStep( index, cursor, backwards ), dbfNtxStep( index, cursor, backwards ) );
   } while( status == DBF_OK && cursor->valid && wasValid && index->userUnique &&
            dbfOrderCompare( index, &cursor->key, &previous, index->length, 0 ) == 0 );
   return status;
}

static int compareScope( const DBF_ORDER *index, const DBF_INDEX_KEY *key )
{
   if( index->scopes[0].type != IT_NIL &&
       dbfOrderCompare( index, key, &index->scopeKeys[0], index->scopeLengths[0], 0 ) *
             IIF( index->reversed, -1, 1 ) <
          0 )
      return -1;
   if( index->scopes[1].type != IT_NIL &&
       dbfOrderCompare( index, key, &index->scopeKeys[1], index->scopeLengths[1], 0 ) *
             IIF( index->reversed, -1, 1 ) >
          0 )
      return 1;
   return 0;
}

static DBF_STATUS boundary( DBF_ORDER *index, int bottom, DBF_INDEX_CURSOR *cursor )
{
   const DBF_INDEX_KEY *key = IIF( index->scopes[bottom].type != IT_NIL, &index->scopeKeys[bottom], NULL );
   return find( index, key, index->scopeLengths[bottom], 0, 0, bottom, cursor );
}

static DBF_STATUS currentKey( DBF_ORDER *index, DBF_INDEX_CURSOR *cursor )
{
   DBF             area = index->area;
   DBF_INDEX_KEY   key;
   DBF_STATUS      status;
   if( index->cursor.keyValid && index->cursor.key.record == area->state.record )
   {
      if( index->cursor.valid && index->cursor.version == index->bag->version )
      {
         *cursor = index->cursor;
         return DBF_OK;
      }
      key = index->cursor.key;
      status = find( index, &key, index->length, 1, 0, 0, cursor );
      if( status != DBF_OK )
         return status;
      if( cursor->valid && dbfOrderCompare( index, &cursor->key, &key, index->length, 1 ) == 0 )
      {
         index->cursor = *cursor;
         return DBF_OK;
      }
      if( area->shared )
      {
         status = dbfAreaGoTo( area, area->state.record );
         if( status != DBF_OK )
            return status;
      }
   }
   {
      DBF_ORDER_GUARD   guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
      ITEM              value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      size_t            length;
      area->indexBusy = 1;
      status = eval( area, &index->block, &value );
      if( status == DBF_OK )
         status = valueKey( index, &value, &key, &length );
   }
   if( status != DBF_OK )
      return status;
   key.record = ( uint32_t )area->state.record;
   status = find( index, &key, index->length, 1, 0, 0, cursor );
   if( status != DBF_OK )
      return status;
   if( !cursor->valid || dbfOrderCompare( index, &cursor->key, &key, index->length, 1 ) != 0 )
   {
      if( index->template )
      {
         status = boundary( index, 0, cursor );
         if( status != DBF_OK )
            return status;
         while( cursor->valid && compareScope( index, &cursor->key ) == 0 )
         {
            if( cursor->key.record == area->state.record )
            {
               index->cursor = *cursor;
               return DBF_OK;
            }
            status = IIF( index->bag->cdx, dbfCdxStep( index, cursor, index->reversed ),
                          dbfNtxStep( index, cursor, index->reversed ) );
            if( status != DBF_OK )
               return status;
         }
      }
      cursor->key = key;
      cursor->keyValid = 1;
      cursor->valid = 0;
   }
   index->cursor = *cursor;
   return DBF_OK;
}

static DBF_STATUS cursorPosition( DBF area, DBF_INDEX_CURSOR *cursor, int backwards, int skipDeleted, int *positioned )
{
   DBF_ORDER *index = area->order;
   DBF_STATUS status;
   *positioned = 0;
   while( cursor->valid && compareScope( index, &cursor->key ) == 0 )
   {
      int accepted;
      status = dbfAreaGoTo( area, cursor->key.record );
      if( status != DBF_OK )
         return status;
      {
         DBF_ORDER_GUARD guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
         area->indexBusy = 1;
         status = dbfAreaAccept( area, skipDeleted, &accepted );
      }
      if( status != DBF_OK )
         return status;
      if( accepted )
      {
         index->cursor = *cursor;
         *positioned = 1;
         return DBF_OK;
      }
      status = cursorStep( index, cursor, backwards );
      if( status != DBF_OK )
         return status;
   }
   return DBF_OK;
}

static void cursorRestore( DBF_CURSOR_GUARD *guard )
{
   if( guard->index != NULL )
      guard->index->cursor = guard->cursor;
}

static DBF_STATUS measure( DBF area, DBF_ORDER *index, const DBF_INDEX_KEY *last, int filters, uint64_t *count )
{
   DBF_CURSOR_GUARD   cursorGuard __attribute__( ( cleanup( cursorRestore ) ) ) = { NULL, { 0 } };
   DBF_ORDER_GUARD    guard __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
   DBF_INDEX_CURSOR   cursor = { 0 };
   DBF_STATUS         status;
   uint64_t           records = 0;
   int                matched = last == NULL;
   int                checkFilter = filters && area->filter.type == IT_BLOCK;
   *count = 0;
   if( index != NULL )
      status = boundary( index, 0, &cursor );
   else
   {
      status = dbfAreaRecordCount( area, &records );
      cursor.key.record = 1;
      cursor.valid = records != 0;
   }
   if( status != DBF_OK )
      return status;
   if( checkFilter )
   {
      guard.record = ( char * )xgrab( area->schema->recordLength );
      memcpy( guard.record, area->record, area->schema->recordLength );
      if( area->order != NULL )
      {
         cursorGuard.index = area->order;
         cursorGuard.cursor = area->order->cursor;
      }
   }
   while( cursor.valid && ( index == NULL || compareScope( index, &cursor.key ) == 0 ) )
   {
      int accepted = 1;
      if( checkFilter )
      {
         status = dbfAreaGoTo( area, cursor.key.record );
         if( status == DBF_OK )
         {
            DBF_ORDER_GUARD busy __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
            area->indexBusy = 1;
            status = dbfAreaAccept( area, setDeleted, &accepted );
         }
         if( status != DBF_OK )
            return status;
      }
      if( accepted )
         ++*count;
      if( last != NULL && IIF( index == NULL, cursor.key.record == last->record,
                               dbfOrderCompare( index, &cursor.key, last, index->length, 1 ) == 0 ) )
      {
         matched = 1;
         if( !accepted )
            *count = 0;
         break;
      }
      if( index != NULL )
      {
         status = cursorStep( index, &cursor, 0 );
         if( status != DBF_OK )
            return status;
      }
      else if( cursor.key.record == records )
         cursor.valid = 0;
      else
         ++cursor.key.record;
   }
   if( !matched )
      *count = 0;
   return DBF_OK;
}

/* Results without a filter are kept; a filter may depend on data outside the index */
static int isCacheable( DBF area, int filters )
{
   return !( filters && area->filter.type == IT_BLOCK );
}

/* OrdKeyCount(): kept until the index, its scope, direction or unique setting changes */
static DBF_STATUS countKeys( DBF area, DBF_ORDER *index, int filters, uint64_t *count )
{
   int          cacheable = isCacheable( area, filters );
   DBF_STATUS   status;

   if( cacheable && index->countValid && index->countVersion == index->bag->version &&
       index->countGeneration == index->generation )
   {
      *count = index->countCache;
      return DBF_OK;
   }
   status = measure( area, index, NULL, filters, count );
   if( status == DBF_OK && cacheable )
   {
      index->countCache = *count;
      index->countVersion = index->bag->version;
      index->countGeneration = index->generation;
      index->countValid = 1;
   }
   return status;
}

/* OrdKeyNo(): the last position is kept, and a key near it is counted from there, so moving a few
   records in a browse does not read the whole index; a distant key is counted from the top */
static DBF_STATUS keyNumber( DBF area, DBF_ORDER *index, const DBF_INDEX_KEY *key, int filters,
                             uint64_t *number )
{
   DBF_INDEX_CURSOR   cursor = { 0 };
   int                cacheable = isCacheable( area, filters ), order;
   uint64_t           position, steps;
   DBF_STATUS         status;

   if( cacheable && index->positionValid && index->positionVersion == index->bag->version &&
       index->positionGeneration == index->generation )
   {
      order = dbfOrderCompare( index, key, &index->positionKey, index->length, 1 ) * IIF( index->reversed, -1, 1 );
      if( order == 0 )
      {
         *number = index->positionCache;
         return DBF_OK;
      }
      status = find( index, &index->positionKey, index->length, 1, 0, 0, &cursor );
      if( status != DBF_OK )
         return status;
      if( cursor.valid && dbfOrderCompare( index, &cursor.key, &index->positionKey, index->length, 1 ) == 0 )
      {
         /* Steps in the order of the index: forward when the key comes after the kept one */
         position = index->positionCache;
         for( steps = 0; steps < 4096; ++steps )
         {
            status = cursorStep( index, &cursor, order < 0 );
            if( status != DBF_OK )
               return status;
            if( !cursor.valid || compareScope( index, &cursor.key ) != 0 )
               break;
            position = IIF( order > 0, position + 1, position - 1 );
            if( dbfOrderCompare( index, &cursor.key, key, index->length, 1 ) == 0 )
            {
               *number = position;
               index->positionKey = *key;
               index->positionCache = position;
               return DBF_OK;
            }
         }
      }
   }
   status = measure( area, index, key, filters, number );
   index->positionValid = 0;
   if( status == DBF_OK && cacheable && *number != 0 )
   {
      index->positionKey = *key;
      index->positionCache = *number;
      index->positionVersion = index->bag->version;
      index->positionGeneration = index->generation;
      index->positionValid = 1;
   }
   return status;
}

DBF_STATUS dbfOrderBoundary( DBF area, int bottom, int skipDeleted )
{
   DBF_INDEX_LOCK     lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_ORDER         *index = area->order;
   DBF_INDEX_CURSOR   cursor = { 0 };
   int                positioned, backwards = bottom;
   DBF_STATUS         status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   status = dbfOrderLock( area, 0, &lock );
   if( status != DBF_OK )
      return status;
   if( index->broken )
      return DBF_RECOVERY_REQUIRED;
   status = boundary( index, bottom, &cursor );
   if( status == DBF_OK )
      status = cursorPosition( area, &cursor, backwards, skipDeleted, &positioned );
   if( status != DBF_OK || positioned )
      return status;
   return dbfAreaGoTo( area, 0 );
}

DBF_STATUS dbfOrderSkip( DBF area, int64_t records, int skipDeleted )
{
   DBF_INDEX_LOCK     lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_ORDER         *index = area->order;
   DBF_INDEX_CURSOR   cursor = { 0 };
   uint64_t           remaining;
   int                forward = records > 0, backwards = records < 0;
   int                positioned;
   DBF_STATUS         status;
   if( forward && area->state.eof )
   {
      area->state.bof = 0;
      return DBF_OK;
   }
   status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   status = dbfOrderLock( area, 0, &lock );
   if( status != DBF_OK )
      return status;
   if( index->broken )
      return DBF_RECOVERY_REQUIRED;
   if( area->state.eof )
      status = boundary( index, backwards, &cursor );
   else
   {
      status = currentKey( index, &cursor );
      if( status == DBF_OK )
         status = cursorStep( index, &cursor, backwards );
   }
   if( status != DBF_OK )
      return status;
   if( cursor.valid )
   {
      int scope = compareScope( index, &cursor.key );
      if( ( !backwards && scope < 0 ) || ( backwards && scope > 0 ) )
      {
         status = boundary( index, backwards, &cursor );
         if( status != DBF_OK )
            return status;
      }
   }
   remaining = IIF( forward, ( uint64_t )records, ( uint64_t )( -( records + 1 ) ) + 1 );
   while( remaining != 0 )
   {
      status = cursorPosition( area, &cursor, backwards, skipDeleted, &positioned );
      if( status != DBF_OK )
         return status;
      if( !positioned )
      {
         if( forward )
         {
            status = dbfAreaGoTo( area, 0 );
            if( status == DBF_OK )
               area->state.bof = 0;
         }
         else
         {
            status = dbfOrderBoundary( area, 0, skipDeleted );
            if( status == DBF_OK )
            {
               area->state.bof = 1;
               area->state.eof = 0;
            }
         }
         return status;
      }
      if( --remaining == 0 )
         break;
      status = cursorStep( index, &cursor, backwards );
      if( status != DBF_OK )
         return status;
   }
   return DBF_OK;
}

DBF_STATUS dbfOrderSeek( DBF area, const ITEM *value, int soft, int last, int skipDeleted )
{
   DBF_INDEX_LOCK     lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_ORDER         *index;
   DBF_INDEX_KEY      key;
   DBF_INDEX_CURSOR   cursor = { 0 };
   size_t             length;
   int                positioned, backwards;
   DBF_STATUS         status;
   if( area->pendingRelation != NULL && area->pendingRelation->scoped )
   {
      status = dbfAreaPrepare( area );
      if( status != DBF_OK )
         return status;
   }
   index = area->order;
   if( index == NULL )
      return DBF_ORDER_NOT_FOUND;
   status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   status = dbfOrderLock( area, 0, &lock );
   if( status != DBF_OK )
      return status;
   if( index->broken )
      return DBF_RECOVERY_REQUIRED;
   status = valueKey( index, value, &key, &length );
   if( status != DBF_OK )
      return status;
   backwards = last;
   status = find( index, &key, length, 0, 0, backwards, &cursor );
   if( status != DBF_OK )
      return status;
   if( cursor.valid )
   {
      int scope = compareScope( index, &cursor.key );
      if( ( !backwards && scope < 0 ) || ( backwards && scope > 0 ) )
      {
         status = boundary( index, backwards, &cursor );
         if( status != DBF_OK )
            return status;
      }
   }
   status = cursorPosition( area, &cursor, backwards, skipDeleted, &positioned );
   if( status != DBF_OK )
      return status;
   area->state.found = positioned && dbfOrderCompare( index, &cursor.key, &key, length, 0 ) == 0;
   if( !positioned || ( !area->state.found && !soft ) )
   {
      status = dbfAreaGoTo( area, 0 );
      if( status == DBF_OK && area->state.record != 1 )
         area->state.bof = 0;
   }
   return status;
}

static DBF_ORDER *findOrder( DBF area, const ITEM *selector, const char *bag )
{
   DBF_ORDER *index;
   int64_t      number = 0;
   int          current = selector == NULL || selector->type == IT_NIL ||
                          ( IS_NUMERIC( selector ) &&
                            IIF( selector->type == IT_INTEGER, selector->u.integer == 0, selector->u.dbl == 0 ) );
   if( current && bag == NULL )
      return area->order;
   if( selector != NULL && selector->type == IT_INTEGER )
      number = selector->u.integer;
   else if( selector != NULL && selector->type == IT_DOUBLE && isfinite( selector->u.dbl ) && selector->u.dbl > 0 &&
            selector->u.dbl < 0x1p63 )
      number = ( int64_t )selector->u.dbl;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      if( bag != NULL && xstricmp( bag, index->bag->path ) != 0 )
      {
         const char *base = baseName( index->bag->path );
         const char *extension = strrchr( base, '.' );
         size_t      length = IIF( extension != NULL, ( size_t )( extension - base ), strlen( base ) );
         if( baseName( bag ) != bag ||
             ( xstricmp( bag, base ) != 0 && ( strlen( bag ) != length || xstrnicmp( bag, base, length ) != 0 ) ) )
            continue;
      }
      if( current || ( selector->type == IT_STRING && xstricmp( selector->u.string.data, index->name ) == 0 ) ||
          ( number > 0 && --number == 0 ) )
         return index;
   }
   return NULL;
}

DBF_STATUS dbfOrderFocus( DBF area, const ITEM *selector, const char *bag, ITEM *previous )
{
   DBF_ORDER *index;
   DBF_STATUS status;
   if( area->indexBusy )
      return DBF_INVALID_STATE;
   setText( previous, IIF( area->order != NULL, area->order->name, "" ) );
   if( selector == NULL || selector->type == IT_NIL )
      return DBF_OK;
   index = IIF( IS_NUMERIC( selector ) &&
                   IIF( selector->type == IT_INTEGER, selector->u.integer == 0, selector->u.dbl == 0 ),
                NULL, findOrder( area, selector, bag ) );
   status = dbfAreaFlush( area );
   if( status == DBF_OK )
      area->order = index;
   return status;
}

DBF_STATUS dbfOrderDestroy( DBF area, const ITEM *selector, const char *bag )
{
   DBF_INDEX_LOCK lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_ORDER       *index, **position;
   DBF_TEXT         path __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   DBF_STATUS       status;
   if( area->indexBusy || area->indexLockDepth != 0 )
      return DBF_INVALID_STATE;
   index = findOrder( area, selector, bag );
   if( index == NULL )
      return DBF_OK;
   status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   if( area->readOnly )
      return DBF_READ_ONLY;
   if( area->shared )
   {
      ITEM locked __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      status = dbfAreaInfo( area, DBI_ISFLOCK, &locked );
      if( status != DBF_OK )
         return status;
      if( !locked.u.logical || ( !index->bag->cdx && !index->bag->compound ) || index->bag->references == 1 )
         return DBF_SHARED_OPERATION;
   }
   status = dbfOrderLock( area, 1, &lock );
   if( status != DBF_OK )
      return status;
   for( position = &area->indexes; *position != index; position = &( *position )->next )
   {
   }
   *position = index->next;
   if( area->order == index )
      area->order = NULL;
   if( ( index->bag->cdx || index->bag->compound ) && index->bag->references > 1 )
   {
      DBF_ORDER *remaining;
      for( remaining = area->indexes; remaining->bag != index->bag; remaining = remaining->next )
      {
      }
      if( index->bag->compound )
      {
         status = dbfNtxRelease( index, index->ntxRoot, 0 );
         if( status == DBF_OK )
            status = dbfNtxRelease( index, index->ntxHeader, 0 );
         if( status != DBF_OK )
         {
            DBF_ORDER *tag;
            index->next = *position;
            *position = index;
            for( tag = area->indexes; tag != NULL; tag = tag->next )
               if( tag->bag == index->bag )
                  tag->broken = 1;
            return status;
         }
      }
      indexDrop( &index );
      remaining->changed = 1;
      remaining->bag->cdxRebuild = 1;
      return syncOrder( remaining );
   }
   path.data = xstrdup( index->bag->path );
   if( index->bag->structural )
   {
      status = dbfFileIndexFlag( area, 0 );
      if( status != DBF_OK )
      {
         index->next = *position;
         *position = index;
         return status;
      }
   }
   dbfOrderUnlock( &lock );
   indexDrop( &index );
   if( !fsDelete( path.data ) )
      return DBF_WRITE_ERROR;
   return DBF_OK;
}

static DBF_STATUS scopeValue( DBF_ORDER *index, int scope, const ITEM *value, int set, ITEM *result )
{
   DBF_INDEX_KEY   key = { 0 };
   size_t          length;
   int             current, first = IIF( scope == 2, 0, scope ), last = IIF( scope == 2, 1, scope );
   DBF_STATUS      status;
   if( index == NULL )
   {
      ItemClear( result );
      return DBF_OK;
   }
   if( index->area->indexBusy && set )
      return DBF_INVALID_STATE;
   if( scope != 2 )
      ItemCopy( result, &index->scopes[scope] );
   else
      ItemClear( result );
   if( set )
   {
      ++index->generation;
      if( value == NULL || value->type == IT_NIL )
      {
         for( current = first; current <= last; ++current )
            ItemClear( &index->scopes[current] );
      }
      else
      {
         status = valueKey( index, value, &key, &length );
         if( status != DBF_OK )
            return status;
         for( current = first; current <= last; ++current )
         {
            memcpy( &index->scopeKeys[current], &key, sizeof( uint32_t ) + index->length );
            index->scopeLengths[current] = length;
            ItemCopy( &index->scopes[current], value );
         }
      }
   }
   return DBF_OK;
}

DBF_STATUS dbfOrderScope( DBF area, int scope, const ITEM *value, int set, ITEM *result )
{
   if( scope < 0 || scope > 2 )
      return DBF_INVALID_ARGUMENT;
   return scopeValue( area->order, scope, value, set || scope == 2, result );
}

static int bagNumber( DBF area, const DBF_INDEX_BAG *bag )
{
   DBF_ORDER *index, *previous;
   int          number = 0;
   for( index = area->indexes; index != NULL; index = index->next )
   {
      for( previous = area->indexes; previous != index; previous = previous->next )
      {
         if( previous->bag == index->bag )
            break;
      }
      if( previous != index )
         continue;
      ++number;
      if( index->bag == bag )
         return number;
   }
   return IIF( bag == NULL, number, 0 );
}

static void setLogical( ITEM *result, int value )
{
   ItemClear( result );
   result->type = IT_LOGICAL;
   result->u.logical = value != 0;
}

// Converts a stored index key to the xDev value of the key expression
static DBF_STATUS keyValue( const DBF_ORDER *index, const DBF_INDEX_KEY *key, ITEM *result )
{
   if( index->type == 'C' )
   {
      DBF_TEXT     text __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
      DBF_STATUS   status = dbfTextCopy( ( const char * )key->value, index->length, &text );
      if( status == DBF_OK )
         ItemPutStringBuffer( result, xstrndup( text.data, text.length ), text.length );
      return status;
   }
   else if( index->type == 'L' )
   {
      ItemClear( result );
      result->type = IT_LOGICAL;
      result->u.logical = key->value[0] == 'T';
   }
   else if( index->bag->cdx && ( index->type == 'N' || index->type == 'D' ) )
   {
      uint64_t bits = 0;
      double   number;
      size_t   slot;
      for( slot = 0; slot < 8; ++slot )
         bits = ( bits << 8 ) | key->value[slot];
      bits = IIF( bits >> 63, bits ^ ( UINT64_C( 1 ) << 63 ), ~bits );
      memcpy( &number, &bits, sizeof( number ) );
      ItemClear( result );
      if( index->type == 'D' )
      {
         result->type = IT_DATE;
         result->u.integer = ( int64_t )number;
      }
      else
      {
         result->type = IT_DOUBLE;
         result->u.dbl = number;
      }
   }
   else if( index->type == 'D' )
   {
      int year = ( key->value[0] - '0' ) * 1000 + ( key->value[1] - '0' ) * 100 + ( key->value[2] - '0' ) * 10 +
                 key->value[3] - '0';
      int month = ( key->value[4] - '0' ) * 10 + key->value[5] - '0';
      int day = ( key->value[6] - '0' ) * 10 + key->value[7] - '0';
      ItemClear( result );
      result->type = IT_DATE;
      result->u.integer = IIF( key->value[0] == ' ', 0, dateEncode( year, month, day ) );
   }
   else if( index->type == 'N' )
   {
      char    number[DBF_KEY_SIZE + 1];
      size_t  slot;
      int     negative = key->value[0] == 44;
      int64_t integer;
      memcpy( number, key->value, index->length );
      number[index->length] = '\0';
      if( negative )
      {
         for( slot = 0; slot < index->length; ++slot )
         {
            if( number[slot] != '.' )
               number[slot] = ( char )( '0' + 44 - ( unsigned char )number[slot] );
         }
         number[0] = '-';
      }
      errno = 0;
      integer = strtoll( number, NULL, 10 );
      if( index->decimals == 0 && errno != ERANGE )
         setInteger( result, integer );
      else
      {
         ItemClear( result );
         result->type = IT_DOUBLE;
         result->u.dbl = strtod( number, NULL );
      }
   }
   return DBF_OK;
}

// Pattern with * (any run of characters) and ? (one character), backtracking to the last *
static int wildMatchBytes( const unsigned char *pattern, size_t patternLength, const unsigned char *text, size_t length )
{
   size_t p = 0, t = 0, star = SIZE_MAX, mark = 0;
   while( t < length )
   {
      if( p < patternLength && pattern[p] != '*' && ( pattern[p] == '?' || pattern[p] == text[t] ) )
      {
         ++p;
         ++t;
      }
      else if( p < patternLength && pattern[p] == '*' )
      {
         star = p++;
         mark = t;
      }
      else if( star != SIZE_MAX )
      {
         p = star + 1;
         t = ++mark;
      }
      else
         return 0;
   }
   while( p < patternLength && pattern[p] == '*' )
      ++p;
   return p == patternLength;
}

// DBOI_SKIPUNIQUE, SKIPWILD(BACK), SKIPEVAL(BACK) and FINDREC(CONT): move to the nearest matching key
static DBF_STATUS skipMatch( DBF area, DBF_ORDER *index, int info, const ITEM *value, ITEM *result )
{
   DBF_INDEX_LOCK     lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_TEXT           pattern __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
   DBF_INDEX_CURSOR   cursor = { 0 };
   DBF_INDEX_KEY      start = { 0 };
   uint64_t           record = 0;
   int                backwards = info == DBOI_SKIPWILDBACK || info == DBOI_SKIPEVALBACK;
   int                wild = info == DBOI_SKIPWILD || info == DBOI_SKIPWILDBACK;
   int                evaluate = info == DBOI_SKIPEVAL || info == DBOI_SKIPEVALBACK;
   int                findRecord = info == DBOI_FINDREC || info == DBOI_FINDRECCONT;
   int                hasStart = 0, found = 0;
   DBF_STATUS         status;

   setLogical( result, 0 );
   if( index == NULL )
      return DBF_OK;
   if( info == DBOI_SKIPUNIQUE && value != NULL && IS_NUMERIC( value ) )
      backwards = IIF( value->type == IT_INTEGER, value->u.integer < 0, value->u.dbl < 0 );
   if( wild )
   {
      if( value == NULL || value->type != IT_STRING || index->type != 'C' )
         return DBF_INVALID_ARGUMENT;
      status = dbfTextCopy( value->u.string.data, value->u.string.len, &pattern );
      if( status != DBF_OK )
         return status;
   }
   if( evaluate && ( value == NULL || value->type != IT_BLOCK ) )
      return DBF_INVALID_ARGUMENT;
   if( findRecord )
   {
      if( value == NULL || !IS_NUMERIC( value ) )
         return DBF_INVALID_ARGUMENT;
      record = IIF( value->type == IT_INTEGER, ( uint64_t )value->u.integer, ( uint64_t )value->u.dbl );
   }
   status = dbfAreaFlush( area );
   if( status == DBF_OK )
      status = dbfOrderLock( area, 0, &lock );
   if( status != DBF_OK )
      return status;
   if( index->broken )
      return DBF_RECOVERY_REQUIRED;
   if( info == DBOI_FINDREC )
      status = boundary( index, 0, &cursor );
   else if( area->state.eof )
   {
      if( !backwards )
         return DBF_OK;
      status = boundary( index, 1, &cursor );
   }
   else
   {
      status = currentKey( index, &cursor );
      if( status == DBF_OK )
      {
         start = cursor.key;
         hasStart = cursor.valid;
         status = cursorStep( index, &cursor, backwards );
      }
   }
   if( status != DBF_OK )
      return status;
   if( cursor.valid )
   {
      int scope = compareScope( index, &cursor.key );
      if( ( !backwards && scope < 0 ) || ( backwards && scope > 0 ) )
      {
         status = boundary( index, backwards, &cursor );
         if( status != DBF_OK )
            return status;
      }
   }
   while( cursor.valid && compareScope( index, &cursor.key ) == 0 )
   {
      int matched = 1, accepted = 0;
      if( info == DBOI_SKIPUNIQUE )
         matched = !hasStart || dbfOrderCompare( index, &cursor.key, &start, index->length, 0 ) != 0;
      else if( wild )
      {
         size_t length = index->length;
         while( length != 0 && cursor.key.value[length - 1] == ' ' )
            --length;
         matched = wildMatchBytes( ( const unsigned char * )pattern.data, pattern.length, cursor.key.value, length );
      }
      else if( findRecord )
         matched = cursor.key.record == record;
      if( matched )
      {
         status = dbfAreaGoTo( area, cursor.key.record );
         if( status != DBF_OK )
            return status;
         {
            DBF_ORDER_GUARD busy __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
            area->indexBusy = 1;
            status = dbfAreaAccept( area, setDeleted, &accepted );
            if( status == DBF_OK && accepted && evaluate )
            {
               ITEM       key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
               ITEM       number __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
               ITEM       evaluated __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
               ARG        args[2] = { { &key, 0 }, { &number, 0 } };
               CALL_CTX   call = { NULL, 0, &evaluated, NULL, NULL };
               status = keyValue( index, &cursor.key, &key );
               setInteger( &number, cursor.key.record );
               if( status == DBF_OK )
                  status = dbfAreaEvalBlockArgs( &call, area, value, 2, args, &evaluated );
               accepted = status == DBF_OK && evaluated.type == IT_LOGICAL && evaluated.u.logical;
            }
         }
         if( status != DBF_OK )
            return status;
         if( accepted )
         {
            index->cursor = cursor;
            found = 1;
            break;
         }
      }
      status = cursorStep( index, &cursor, backwards );
      if( status != DBF_OK )
         return status;
   }
   if( !found )
   {
      if( backwards )
      {
         status = dbfOrderBoundary( area, 0, setDeleted );
         if( status == DBF_OK )
         {
            area->state.bof = 1;
            area->state.eof = 0;
         }
      }
      else
         status = dbfAreaGoTo( area, 0 );
      if( status != DBF_OK )
         return status;
   }
   setLogical( result, found );
   return DBF_OK;
}

DBF_STATUS dbfOrderInfo( DBF area, const ITEM *selector, const ITEM *bag, int info, const ITEM *value,
                         ITEM *result )
{
   DBF_INDEX_LOCK lock __attribute__( ( cleanup( dbfOrderUnlock ) ) ) = { 0 };
   DBF_ORDER       *index, *position;
   const char      *bagName = NULL;
   DBF_STATUS       status;
   DBF_INDEX_KEY    present;
   int              number = 0, member;
   int              setting = value != NULL && value->type != IT_NIL;
   int filters = strcmp( area->driver->name, "DBFCDX" ) == 0 && ( info != DBOI_KEYCOUNTRAW && info != DBOI_KEYNORAW );

   if( bag != NULL && bag->type == IT_STRING && bag->u.string.len != 0 )
      bagName = bag->u.string.data;
   else if( bag != NULL && IS_NUMERIC( bag ) )
   {
      int64_t ordinal = IIF( bag->type == IT_INTEGER, bag->u.integer, ( int64_t )bag->u.dbl );
      if( ordinal > 0 )
      {
         for( position = area->indexes; position != NULL; position = position->next )
         {
            if( bagNumber( area, position->bag ) == ordinal )
            {
               bagName = position->bag->path;
               break;
            }
         }
         if( bagName == NULL )
            bagName = "";
      }
   }
   index = findOrder( area, selector, bagName );
   ItemClear( result );

   if( setting && info != DBOI_ISDESC && info != DBOI_UNIQUE && info != DBOI_SCOPETOP && info != DBOI_SCOPEBOTTOM &&
       info != DBOI_SCOPESET && info != DBOI_POSITION && info != DBOI_KEYNORAW && info != DBOI_CUSTOM &&
       info != DBOI_TEMPLATE && info != DBOI_MULTIKEY && info != DBOI_KEYADD && info != DBOI_KEYDELETE &&
       info != DBOI_READLOCK && info != DBOI_WRITELOCK && info != DBOI_SKIPUNIQUE && info != DBOI_SKIPWILD &&
       info != DBOI_SKIPWILDBACK && info != DBOI_SKIPEVAL && info != DBOI_SKIPEVALBACK && info != DBOI_FINDREC &&
       info != DBOI_FINDRECCONT && info != DBOI_RELKEYPOS )
      return DBF_UNSUPPORTED_OPERATION;
   if( setting &&
       ( info == DBOI_ISDESC || info == DBOI_UNIQUE || info == DBOI_CUSTOM || info == DBOI_TEMPLATE ||
         info == DBOI_MULTIKEY || info == DBOI_READLOCK || info == DBOI_WRITELOCK ) &&
       value->type != IT_LOGICAL )
      return DBF_INVALID_ARGUMENT;

   if( area->indexBusy && ( setting || info == DBOI_KEYADD || info == DBOI_KEYDELETE ) )
      return DBF_INVALID_STATE;
   if( setting && ( info == DBOI_POSITION || info == DBOI_KEYNORAW || info == DBOI_RELKEYPOS ) &&
       !IS_NUMERIC( value ) )
      return DBF_INVALID_ARGUMENT;

   switch( info )
   {
      case DBOI_SKIPUNIQUE:
      case DBOI_SKIPWILD:
      case DBOI_SKIPWILDBACK:
      case DBOI_SKIPEVAL:
      case DBOI_SKIPEVALBACK:
      case DBOI_FINDREC:
      case DBOI_FINDRECCONT: return skipMatch( area, index, info, value, result );
      case DBOI_RESETPOS:
         if( index != NULL )
            index->cursor.valid = 0;
         setLogical( result, 1 );
         return DBF_OK;
      case DBOI_RELKEYPOS:
      {
         // Position in the order as a fraction from 0 to 1, e.g. for a browse scroll bar
         ITEM count __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         ITEM position __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         double keys;
         status = dbfOrderInfo( area, selector, bag, DBOI_KEYCOUNT, NULL, &count );
         if( status != DBF_OK )
            return status;
         keys = ( double )ItemGetNInt( &count );
         if( setting )
         {
            ITEM target __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
            double requested = IIF( value->type == IT_DOUBLE, value->u.dbl, ( double )value->u.integer );
            if( !isfinite( requested ) )
               return DBF_INVALID_ARGUMENT;
            requested = IIF( requested < 0, 0, IIF( requested > 1, 1, requested ) );
            setInteger( &target, IIF( keys < 1, 0, ( int64_t )floor( requested * ( keys - 1 ) + 0.5 ) + 1 ) );
            return dbfOrderInfo( area, selector, bag, DBOI_POSITION, &target, result );
         }
         status = dbfOrderInfo( area, selector, bag, DBOI_POSITION, NULL, &position );
         if( status != DBF_OK )
            return status;
         ItemClear( result );
         result->type = IT_DOUBLE;
         if( ItemGetNInt( &position ) == 0 )
            result->u.dbl = IIF( area->state.eof && keys > 0, 1.0, 0.0 );
         else
            result->u.dbl = IIF( keys > 1, ( ( double )ItemGetNInt( &position ) - 1 ) / ( keys - 1 ), 0.0 );
         return DBF_OK;
      }
      case DBOI_I_BAGNAME:
         setText( result, IIF( area->indexBuilding != NULL, area->indexBuilding->bag->path, "" ) );
         return DBF_OK;
      case DBOI_I_TAGNAME:
         setText( result, IIF( area->indexBuilding != NULL, area->indexBuilding->name, "" ) );
         return DBF_OK;
      case DBOI_KEYSINCLUDED: setInteger( result, ( int64_t )area->indexKeysIncluded ); return DBF_OK;
      case DBOI_ISREINDEX: setLogical( result, area->indexReindex && area->indexBuilding != NULL ); return DBF_OK;
      case DBOI_EVALSTEP:
         setInteger( result,
                     ( int64_t )IIF( area->indexBuilding != NULL, area->indexEvalStep, area->indexBuild.step ) );
         return DBF_OK;
      case DBOI_AUTOOPEN: return dbfDriverInfo( area->driver, RDDI_AUTOOPEN, result );
      case DBOI_AUTOORDER: return dbfDriverInfo( area->driver, RDDI_AUTOORDER, result );
      case DBOI_AUTOSHARE: return dbfDriverInfo( area->driver, RDDI_AUTOSHARE, result );
      case DBOI_STRICTREAD: return dbfDriverInfo( area->driver, RDDI_STRICTREAD, result );
      case DBOI_READLOCK:
      case DBOI_WRITELOCK:
      {
         size_t *depth;
         int     write = info == DBOI_WRITELOCK;
         setLogical( result, 0 );
         if( index == NULL )
            return DBF_OK;
         depth = IIF( write, &index->bag->writeLocks, &index->bag->readLocks );
         if( setting && value->u.logical )
         {
            if( write && area->readOnly )
               return DBF_READ_ONLY;
            status = dbfAreaFlush( area );
            if( status != DBF_OK )
               return status;
            status = lockBags( area, write, &lock, index->bag );
            if( status == DBF_LOCK_FAILED )
               return DBF_OK;
            if( status != DBF_OK )
               return status;
            ++*depth;
            ++index->bag->lockDepth;
         }
         else if( setting && *depth != 0 )
         {
            --*depth;
            status = bagUnlock( index->bag );
            if( status != DBF_OK )
               return status;
         }
         setLogical( result, IIF( setting && !index->bag->cdx, 1, *depth != 0 ) );
         return DBF_OK;
      }
      case DBOI_KEYADD:
      case DBOI_KEYDELETE:
      {
         ITEM               evaluated __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         DBF_INDEX_CURSOR   cursor = { 0 };
         DBF_INDEX_KEY      key;
         int                included = 1, exists, adding = info == DBOI_KEYADD;
         size_t             length;
         setLogical( result, 0 );
         if( index == NULL )
            return DBF_OK;
         if( !index->custom )
            return DBF_UNSUPPORTED_OPERATION;
         if( area->readOnly )
            return DBF_READ_ONLY;
         status = dbfAreaFlush( area );
         if( status == DBF_OK )
            status = dbfOrderLock( area, 1, &lock );
         if( status != DBF_OK )
            return status;
         if( area->state.eof )
            return DBF_OK;
         {
            DBF_ORDER_GUARD busy __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
            area->indexBusy = 1;
            if( index->forBlock.type == IT_BLOCK )
            {
               status = eval( area, &index->forBlock, &evaluated );
               if( status != DBF_OK )
                  return status;
               if( evaluated.type != IT_LOGICAL )
                  return DBF_INVALID_INDEX_KEY;
               included = evaluated.u.logical;
            }
            if( !included )
               return DBF_OK;
            if( index->template && setting )
               status = valueKey( index, value, &key, &length );
            else if( adding )
            {
               status = eval( area, &index->block, &evaluated );
               if( status == DBF_OK )
                  status = valueKey( index, &evaluated, &key, &length );
            }
         }
         if( !adding && !( index->template && setting ) )
         {
            status = currentKey( index, &cursor );
            if( status == DBF_OK )
               key = cursor.key;
         }
         if( status != DBF_OK )
            return status;
         if( area->state.record > UINT32_MAX )
            return DBF_TEXT_OVERFLOW;
         key.record = ( uint32_t )area->state.record;
         status = find( index, &key, index->length, IIF( adding, !index->unique, 1 ), 0, 0, &cursor );
         if( status != DBF_OK )
            return status;
         exists = cursor.valid &&
                  dbfOrderCompare( index, &cursor.key, &key, index->length, IIF( adding, !index->unique, 1 ) ) == 0;
         if( IIF( adding, exists && !( index->multiKey && !index->unique ), !exists ) )
            return DBF_OK;
         status = IIF( index->bag->cdx, dbfCdxChange( index, IIF( adding, NULL, &key ), IIF( adding, &key, NULL ) ),
                       dbfNtxChange( index, IIF( adding, NULL, &key ), IIF( adding, &key, NULL ) ) );
         if( status == DBF_OK )
            status = syncOrder( index );
         if( status != DBF_OK )
         {
            index->broken = 1;
            return status;
         }
         setLogical( result, 1 );
         return DBF_OK;
      }
      case DBOI_BAGEXT: return dbfDriverInfo( area->driver, RDDI_ORDBAGEXT, result );
      case DBOI_ORDERCOUNT:
      {
         DBF_ORDER *first = IIF( bagName != NULL, findOrder( area, NULL, bagName ), NULL );
         for( position = area->indexes; position != NULL; position = position->next )
         {
            if( bagName == NULL || ( first != NULL && position->bag == first->bag ) )
               ++number;
         }
         setInteger( result, number );
         return DBF_OK;
      }
      case DBOI_BAGCOUNT: setInteger( result, bagNumber( area, NULL ) ); return DBF_OK;
      case DBOI_BAGNUMBER:
         setInteger( result, IIF( index != NULL, bagNumber( area, index->bag ), 0 ) );
         return DBF_OK;
      case DBOI_BAGORDER:
         if( index != NULL )
         {
            for( position = area->indexes; position->bag != index->bag; position = position->next )
               ++number;
            ++number;
         }
         setInteger( result, number );
         return DBF_OK;
      case DBOI_SCOPETOP:
      case DBOI_SCOPEBOTTOM: return scopeValue( index, info == DBOI_SCOPEBOTTOM, value, value != NULL, result );
      case DBOI_SCOPETOPCLEAR:
      case DBOI_SCOPEBOTTOMCLEAR: return scopeValue( index, info == DBOI_SCOPEBOTTOMCLEAR, NULL, 1, result );
      case DBOI_SCOPESET:
      case DBOI_SCOPECLEAR: return scopeValue( index, 2, value, info == DBOI_SCOPECLEAR || value != NULL, result );
      case DBOI_NAME: setText( result, IIF( index != NULL, index->name, "" ) ); return DBF_OK;
      case DBOI_NUMBER:
         if( index != NULL )
         {
            for( position = area->indexes; position != index; position = position->next )
               ++number;
            ++number;
         }
         setInteger( result, number );
         return DBF_OK;
      case DBOI_EXPRESSION:
      case DBOI_CONDITION:
      {
         DBF_TEXT    text __attribute__( ( cleanup( bytesDrop ) ) ) = { NULL, 0 };
         const char *expression =
            IIF( index == NULL, "", IIF( info == DBOI_EXPRESSION, index->expression, index->condition ) );
         status = dbfTextCopy( expression, strlen( expression ), &text );
         if( status == DBF_OK )
            ItemPutStringBuffer( result, xstrndup( text.data, text.length ), text.length );
         return status;
      }
      case DBOI_BAGNAME:
         if( index != NULL )
         {
            const char *base = baseName( index->bag->path );
            const char *extension = strrchr( base, '.' );
            size_t      length = IIF( extension != NULL, ( size_t )( extension - base ), strlen( base ) );
            ItemPutStringBuffer( result, xstrndup( base, length ), length );
         }
         else
            setText( result, "" );
         return DBF_OK;
      case DBOI_FULLPATH: setText( result, IIF( index != NULL, index->bag->path, "" ) ); return DBF_OK;
      case DBOI_FILEHANDLE:
         setInteger( result, IIF( index != NULL, fileHandle( &index->bag->file ), -1 ) );
         return DBF_OK;
      case DBOI_KEYTYPE:
         ItemPutStringBuffer( result, xstrndup( IIF( index != NULL, &index->type, "" ), IIF( index != NULL, 1, 0 ) ),
                              IIF( index != NULL, 1, 0 ) );
         return DBF_OK;
      case DBOI_KEYSIZE: setInteger( result, IIF( index != NULL, index->length, 0 ) ); return DBF_OK;
      case DBOI_KEYDEC:
         setInteger( result, IIF( index != NULL && !index->bag->cdx, index->decimals, 0 ) );
         return DBF_OK;
      case DBOI_ISCOND: setLogical( result, index != NULL && index->forBlock.type == IT_BLOCK ); return DBF_OK;
      case DBOI_ISDESC:
         setLogical( result, index != NULL && ( index->descending != index->reversed ) );
         if( index != NULL && setting )
         {
            int reversed = value->u.logical != index->descending;
            if( reversed != index->reversed )
            {
               ITEM            scope = index->scopes[0];
               DBF_INDEX_KEY   key = index->scopeKeys[0];
               size_t          length = index->scopeLengths[0];
               index->scopes[0] = index->scopes[1];
               index->scopeKeys[0] = index->scopeKeys[1];
               index->scopeLengths[0] = index->scopeLengths[1];
               index->scopes[1] = scope;
               index->scopeKeys[1] = key;
               index->scopeLengths[1] = length;
               index->reversed = reversed;
               index->cursor.valid = 0;
               ++index->generation;
            }
         }
         return DBF_OK;
      case DBOI_UNIQUE:
         setLogical( result, index != NULL && ( index->unique || index->userUnique ) );
         if( index != NULL && index->bag->cdx && !index->unique && setting )
         {
            index->userUnique = value->u.logical != 0;
            index->cursor.valid = 0;
            ++index->generation;
         }
         return DBF_OK;
      case DBOI_ISMULTITAG:
         setLogical( result, index != NULL && ( index->bag->cdx || index->bag->compound ) );
         return DBF_OK;
      case DBOI_ISSORTRECNO:
         setLogical( result, index != NULL && ( index->bag->cdx || index->sortRecords ) );
         return DBF_OK;
      case DBOI_LARGEFILE: setLogical( result, index != NULL && index->bag->largeFile ); return DBF_OK;
      case DBOI_SHARED:
         setLogical( result, index != NULL && area->shared && !index->bag->exclusive );
         return DBF_OK;
      case DBOI_ISREADONLY: setLogical( result, index != NULL && area->readOnly ); return DBF_OK;
      case DBOI_CUSTOM:
      case DBOI_TEMPLATE:
      case DBOI_MULTIKEY:
      case DBOI_PARTIAL:
         if( index != NULL && setting )
         {
            int changed = 0;
            if( area->readOnly )
               return DBF_READ_ONLY;
            status = dbfAreaFlush( area );
            if( status == DBF_OK )
               status = dbfOrderLock( area, 1, &lock );
            if( status != DBF_OK )
               return status;
            if( info == DBOI_CUSTOM && !index->template && index->custom != ( value->u.logical != 0 ) )
            {
               index->custom = value->u.logical != 0;
               index->partial = 1;
               if( index->bag->cdx && index->custom )
                  index->template = index->multiKey = 1;
               changed = 1;
            }
            else if( info == DBOI_TEMPLATE && index->custom && !index->template && value->u.logical )
            {
               index->template = 1;
               changed = 1;
            }
            else if( info == DBOI_MULTIKEY && index->custom && !index->multiKey && value->u.logical )
            {
               if( !index->bag->cdx )
                  return DBF_UNSUPPORTED_OPERATION;
               index->multiKey = 1;
               changed = 1;
            }
            if( changed )
            {
               index->changed = index->headerChanged = 1;
               status = syncOrder( index );
               if( status != DBF_OK )
                  return status;
            }
         }
         setLogical( result,
                     index != NULL && IIF( info == DBOI_CUSTOM, index->custom,
                                           IIF( info == DBOI_TEMPLATE, index->template,
                                                IIF( info == DBOI_MULTIKEY, index->multiKey, index->partial ) ) ) );
         return DBF_OK;
      case DBOI_CHGONLY: setLogical( result, 0 ); return DBF_OK;
      case DBOI_INDEXTYPE:
         setInteger( result, IIF( index == NULL, DBOI_TYPE_UNDEF,
                                  IIF( index->bag->cdx || index->bag->compound, DBOI_TYPE_COMPOUND,
                                       DBOI_TYPE_NONCOMPACT ) ) );
         return DBF_OK;
      case DBOI_INDEXPAGESIZE:
         setInteger( result, IIF( index == NULL, 0, IIF( index->bag->cdx, 512, NTX_PAGE_SIZE ) ) );
         return DBF_OK;
      case DBOI_OPTLEVEL: setInteger( result, DBOI_OPTIMIZED_NONE ); return DBF_OK;
      case DBOI_LOCKOFFSET:
      case DBOI_HPLOCKING:
      {
         int64_t offset, length;
         indexLockParameters( area->lockScheme, &offset, &length );
         if( info == DBOI_LOCKOFFSET )
            setInteger( result, offset );
         else
            setLogical( result, length > 1 );
         return DBF_OK;
      }
      case DBOI_UPDATECOUNTER:
      case DBOI_KEYCOUNT:
      case DBOI_KEYCOUNTRAW:
      case DBOI_POSITION:
      case DBOI_KEYNORAW:
      case DBOI_KEYVAL: break;
      default: return DBF_UNSUPPORTED_OPERATION;
   }
   if( setting && ( info == DBOI_POSITION || info == DBOI_KEYNORAW ) )
   {
      DBF_INDEX_CURSOR   cursor = { 0 };
      uint64_t           target, ordinal = 0, count = 0;
      double             requested = IIF( value->type == IT_DOUBLE, value->u.dbl, ( double )value->u.integer );
      int                cdx = strcmp( area->driver->name, "DBFCDX" ) == 0;
      if( !isfinite( requested ) || requested < 0 || requested >= 18446744073709551616.0 )
         return DBF_INVALID_ARGUMENT;
      target = ( uint64_t )requested;
      setLogical( result, 0 );
      if( target == 0 )
      {
         if( !cdx && index != NULL )
            return DBF_OK;
         status = dbfAreaGoTo( area, 0 );
         if( status == DBF_OK )
            setLogical( result, 1 );
         return status;
      }
      status = dbfAreaFlush( area );
      if( status == DBF_OK )
         status = dbfOrderLock( area, 0, &lock );
      if( status != DBF_OK )
         return status;
      if( index != NULL )
      {
         if( index->broken )
            return DBF_RECOVERY_REQUIRED;
         status = boundary( index, 0, &cursor );
      }
      else
      {
         status = dbfAreaRecordCount( area, &count );
         cursor.key.record = 1;
         cursor.valid = count != 0;
      }
      if( status != DBF_OK )
         return status;
      while( cursor.valid && ( index == NULL || compareScope( index, &cursor.key ) == 0 ) )
      {
         int accepted = 1;
         if( filters && area->filter.type == IT_BLOCK )
         {
            status = dbfAreaGoTo( area, cursor.key.record );
            if( status == DBF_OK )
            {
               DBF_ORDER_GUARD busy __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
               area->indexBusy = 1;
               status = dbfAreaAccept( area, setDeleted, &accepted );
            }
            if( status != DBF_OK )
               return status;
         }
         if( accepted && ++ordinal == target )
            break;
         if( index != NULL )
            status = cursorStep( index, &cursor, 0 );
         else if( cursor.key.record < count )
            ++cursor.key.record;
         else
            cursor.valid = 0;
         if( status != DBF_OK )
            return status;
      }
      status = dbfAreaGoTo( area, IIF( cursor.valid && ordinal == target, cursor.key.record, 0 ) );
      if( status != DBF_OK )
         return status;
      if( index != NULL && !area->state.eof )
      {
         index->cursor = cursor;
         if( !cdx )
         {
            int accepted;
            {
               DBF_ORDER_GUARD busy __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
               area->indexBusy = 1;
               status = dbfAreaAccept( area, setDeleted, &accepted );
            }
            while( status == DBF_OK && !accepted )
            {
               status = cursorStep( index, &cursor, 0 );
               if( status != DBF_OK || !cursor.valid || compareScope( index, &cursor.key ) != 0 )
                  break;
               status = dbfAreaGoTo( area, cursor.key.record );
               if( status == DBF_OK )
               {
                  DBF_ORDER_GUARD busy __attribute__( ( cleanup( restore ) ) ) = { area, area->state, NULL };
                  area->indexBusy = 1;
                  status = dbfAreaAccept( area, setDeleted, &accepted );
               }
            }
            if( status != DBF_OK )
               return status;
            if( !accepted )
            {
               status = dbfAreaGoTo( area, 0 );
               if( status != DBF_OK )
                  return status;
            }
            else
               index->cursor = cursor;
         }
      }
      setLogical( result, 1 );
      return DBF_OK;
   }
   if( index == NULL )
   {
      int cdx = strcmp( area->driver->name, "DBFCDX" ) == 0;
      if( info == DBOI_KEYCOUNT || info == DBOI_KEYCOUNTRAW )
      {
         uint64_t count;
         if( cdx && filters && area->filter.type == IT_BLOCK )
         {
            status = dbfAreaFlush( area );
            if( status == DBF_OK )
               status = measure( area, NULL, NULL, 1, &count );
         }
         else
            status = dbfAreaRecordCount( area, &count );
         if( status != DBF_OK )
            return status;
         setInteger( result, ( int64_t )count );
      }
      else if( info == DBOI_POSITION || info == DBOI_KEYNORAW )
      {
         uint64_t ordinal = IIF( cdx && area->state.eof, 0, area->state.record );
         if( cdx && ordinal != 0 && filters && area->filter.type == IT_BLOCK )
         {
            DBF_INDEX_KEY last = { 0 };
            last.record = ( uint32_t )ordinal;
            status = dbfAreaFlush( area );
            if( status == DBF_OK )
               status = measure( area, NULL, &last, 1, &ordinal );
            if( status != DBF_OK )
               return status;
         }
         setInteger( result, ( int64_t )ordinal );
      }
      else if( info == DBOI_UPDATECOUNTER )
         setInteger( result, 0 );
      return DBF_OK;
   }
   status = dbfAreaFlush( area );
   if( status != DBF_OK )
      return status;
   status = dbfOrderLock( area, 0, &lock );
   if( status != DBF_OK )
      return status;
   if( index->broken )
      return DBF_RECOVERY_REQUIRED;
   if( info == DBOI_UPDATECOUNTER )
   {
      setInteger( result, index->bag->version );
      return DBF_OK;
   }
   if( info == DBOI_KEYCOUNT || info == DBOI_KEYCOUNTRAW )
   {
      uint64_t count;
      status = countKeys( area, index, filters, &count );
      if( status == DBF_OK )
         setInteger( result, ( int64_t )count );
      return status;
   }
   if( area->state.eof )
   {
      if( info == DBOI_POSITION || info == DBOI_KEYNORAW )
         setInteger( result, 0 );
      return DBF_OK;
   }
   {
      DBF_INDEX_CURSOR cursor = { 0 };
      status = currentKey( index, &cursor );
      if( status != DBF_OK )
         return status;
      member = cursor.valid && compareScope( index, &cursor.key ) == 0;
      if( member )
         present = cursor.key;
   }
   if( !member )
   {
      ItemClear( result );
      if( info != DBOI_KEYVAL )
         setInteger( result, 0 );
   }
   else if( info == DBOI_KEYVAL )
      return keyValue( index, &present, result );
   else
   {
      uint64_t count;
      status = keyNumber( area, index, &present, filters, &count );
      if( status == DBF_OK )
         setInteger( result, ( int64_t )count );
      return status;
   }
   return status;
}
