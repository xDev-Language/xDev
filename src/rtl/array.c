/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: array.c
 *
 */

#include "private.h"
#include "classes.h"
#include "operators.h"
#include "statements.h"

#include <math.h>
#include <string.h>

#define HASH_NONE SIZE_MAX

/* The random start of the hash codes of this run: keys chosen to collide work only by chance */
static uint64_t hashSeed;

/* ---------------------------------------------------------------------------------------------
   Arrays: AClone(), AEval(), AScan() and ASort()
   --------------------------------------------------------------------------------------------- */

/* AClone(): nested arrays become new arrays and an array met again gives the clone made before, also in
   cycles, objects are not cloned */
void ArrayClone( ITEM *result, const ITEM *source )
{
   ITEM sources __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM copies __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM clone __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t pos;

   if( ArrayIsObject( source ) )
   {
      ItemCopy( result, source );
      return;
   }

   ArrayNew( &sources, 0 );
   ArrayNew( &copies, 0 );
   ArrayNew( &clone, ArrayLen( source ) );
   ArrayAdd( &sources, source );
   ArrayAdd( &copies, &clone );

   for( pos = 1; pos <= ArrayLen( &sources ); ++pos )
   {
      ITEM input __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM output __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      int64_t i;

      ArrayGet( &sources, ( size_t )pos, &input );
      ArrayGet( &copies, ( size_t )pos, &output );

      for( i = 1; i <= ArrayLen( &input ); ++i )
      {
         const ITEM *value = ArrayGetItemPtr( &input, ( size_t )i );
         int64_t found;

         if( !IS_ARRAY( value ) || ArrayIsObject( value ) )
         {
            ArraySet( &output, ( size_t )i, value );
            continue;
         }

         for( found = 1; found <= ArrayLen( &sources ); ++found )
         {
            if( ArrayId( ArrayGetItemPtr( &sources, ( size_t )found ) ) == ArrayId( value ) )
               break;
         }

         if( found > ArrayLen( &sources ) )
         {
            ITEM child __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

            ArrayNew( &child, ArrayLen( value ) );
            ArrayAdd( &sources, value );
            ArrayAdd( &copies, &child );
         }

         ArraySet( &output, ( size_t )i, ArrayGetItemPtr( &copies, ( size_t )found ) );
      }
   }

   ItemCopy( result, &clone );
}

/* The last position of count elements from start, cut at the end of the array */
static int64_t arrayEnd( const ITEM *array, int64_t start, int64_t count )
{
   int64_t length = ArrayLen( array );

   if( start > length || count <= 0 )
      return start - 1;

   if( count > length - start + 1 )
      count = length - start + 1;

   return start + count - 1;
}

/* AEval(): the block gets the element and its position */
void ArrayEval( CALL_CTX *ctx, const ITEM *source, const ITEM *code, int64_t start, int64_t count )
{
   ITEM array __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t end, i;

   ItemCopy( &array, source );
   ItemCopy( &block, code );
   start = IIF( start < 1, 1, start );
   end = arrayEnd( &array, start, count );

   for( i = start; i <= end && i <= ArrayLen( &array ); ++i )
   {
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM index = { IT_INTEGER, { .integer = i } };
      ARG args[2] = { { &value, 0 }, { &index, 0 } };

      ArrayGet( &array, ( size_t )i, &value );
      evalBlock( ctx, &result, &block, 2, args );
   }
}

/* Can AScan() compare these two values with = or ==? Numbers, or NIL, strings or logical values of one type */
static int arrayScanComparable( const ITEM *value, const ITEM *needle )
{
   if( IS_NUMERIC( value ) && IS_NUMERIC( needle ) )
      return 1;

   if( value->type != needle->type )
      return 0;

   return value->type == IT_NIL || value->type == IT_STRING || value->type == IT_LOGICAL;
}

/* AScan(): the position of the first element equal to search, or for which the block returns .T., 0 when none */
int64_t ArrayScan( CALL_CTX *ctx, const ITEM *source, const ITEM *search, int64_t start, int64_t count,
                   int exact )
{
   ITEM array __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM needle __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t end, i;

   ItemCopy( &array, source );
   ItemCopy( &needle, search );
   start = IIF( start < 1, 1, start );
   end = arrayEnd( &array, start, count );

   for( i = start; i <= end && i <= ArrayLen( &array ); ++i )
   {
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      ArrayGet( &array, ( size_t )i, &value );
      if( IS_BLOCK( &needle ) )
      {
         ITEM index = { IT_INTEGER, { .integer = i } };
         ARG args[2] = { { &value, 0 }, { &index, 0 } };

         evalBlock( ctx, &result, &needle, 2, args );
         if( IS_LOGICAL( &result ) && result.u.logical )
            return i;
      }
      else if( value.type == IT_DATE && needle.type == IT_DATE )
      {
         if( value.u.integer == needle.u.integer )
            return i;
      }
      else if( IS_POINTER( &value ) && IS_POINTER( &needle ) )
      {
         if( value.u.pointer == needle.u.pointer )
            return i;
      }
      else if( exact && IS_ARRAY( &value ) && IS_ARRAY( &needle ) )
      {
         if( ArrayId( &value ) == ArrayId( &needle ) )
            return i;
      }
      else if( arrayScanComparable( &value, &needle ) )
      {
         if( exact )
            ItemEq( ctx, &result, &value, &needle );
         else
            ItemEqS( ctx, &result, &value, &needle );

         if( result.u.logical )
            return i;
      }
   }

   return 0;
}

/* The order of the types in ASort() without a block */
static int sortRank( const ITEM *item )
{
   switch( item->type )
   {
   case IT_ARRAY:
      return 1;

   case IT_BLOCK:
      return 2;

   case IT_STRING:
      return 3;

   case IT_LOGICAL:
      return 4;

   case IT_DATE:
      return 5;

   case IT_INTEGER:
   case IT_UINT64:
   case IT_DOUBLE:
      return 6;
   }

   return 7;
}

/* Does element left come before element right? The block decides when there is one */
static int sortLess( CALL_CTX *ctx, ARR *array, const ITEM *block, int64_t left, int64_t right )
{
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM *first = &array->items[left];
   const ITEM *second = &array->items[right];

   if( IS_BLOCK( block ) )
   {
      ITEM firstCopy __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM secondCopy __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ARG args[2] = { { &firstCopy, 0 }, { &secondCopy, 0 } };

      ItemCopy( &firstCopy, first );
      ItemCopy( &secondCopy, second );
      evalBlock( ctx, &result, block, 2, args );

      return errorCondition( &result );
   }

   if( sortRank( first ) != sortRank( second ) )
      return sortRank( first ) < sortRank( second );

   if( first->type == IT_DATE )
      return first->u.integer < second->u.integer;

   if( first->type == IT_STRING || first->type == IT_LOGICAL || IS_NUMERIC( first ) )
   {
      ItemLt( ctx, &result, first, second );
      return result.u.logical;
   }

   return 0;
}

/* Sift element root down the heap of count elements from start, 0 when the block made the array shorter */
static int sortSift( CALL_CTX *ctx, ARR *array, const ITEM *block, int64_t start, int64_t count,
                     int64_t root )
{
   while( root < count / 2 )
   {
      int64_t child = root * 2 + 1;
      ITEM swap;
      int less;

      if( child + 1 < count )
      {
         less = sortLess( ctx, array, block, start + child, start + child + 1 );
         if( array->len < start + count )
            return 0;

         if( less )
            ++child;
      }

      less = sortLess( ctx, array, block, start + root, start + child );
      if( array->len < start + count )
         return 0;

      if( !less )
         break;

      swap = array->items[start + root];
      array->items[start + root] = array->items[start + child];
      array->items[start + child] = swap;
      root = child;
   }

   return 1;
}

/* ASort(): heap sort of count elements from start */
void ArraySort( CALL_CTX *ctx, const ITEM *source, const ITEM *code, int64_t start, int64_t count )
{
   ITEM held __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARR *array;
   int64_t root, end;

   ItemCopy( &held, source );
   ItemCopy( &block, code );
   start = IIF( start < 1, 1, start );
   count = arrayEnd( &held, start, count ) - start + 1;
   --start;
   array = ( ARR * )held.u.array;

   for( root = count / 2; root > 0; --root )
   {
      if( !sortSift( ctx, array, &block, start, count, root - 1 ) )
         return;
   }

   for( end = count - 1; end > 0; --end )
   {
      ITEM swap = array->items[start];

      array->items[start] = array->items[start + end];
      array->items[start + end] = swap;
      if( !sortSift( ctx, array, &block, start, end, 0 ) )
         return;
   }
}

/* ---------------------------------------------------------------------------------------------
   Arrays
   --------------------------------------------------------------------------------------------- */

/* A new array of length NIL elements in dest, 0 when the length is not valid */
int ArrayNew( ITEM *dest, int64_t length )
{
   ARR *storage;
   int64_t i;

   if( length < 0 || ( uint64_t )length > SIZE_MAX / sizeof( ITEM ) )
      return 0;

   storage = ( ARR * )xgrab( sizeof( ARR ) );
   storage->len = length;
   storage->capacity = ( size_t )length;
   storage->refs = 1;
   storage->classHandle = 0;
   storage->items = NULL;

   if( length > 0 )
   {
      ITEM nilInit = ITEM_NIL_INIT;

      storage->items = ( ITEM * )xgrabArray( ( size_t )length, sizeof( ITEM ) );
      for( i = 0; i < length; ++i )
         storage->items[i] = nilInit;
   }

   gcRegister( storage, &storage->refs, GC_ARRAY );
   ItemReplace( dest, ( ITEM ){ IT_ARRAY, { .array = storage } } );

   return 1;
}

/* A new item with a new array, NULL when the length is not valid */
ITEM *ItemArrayNew( size_t length )
{
   ITEM *item = ItemNew( NULL );

   if( length > ( size_t )INT64_MAX || !ArrayNew( item, ( int64_t )length ) )
   {
      ItemRelease( item );
      return NULL;
   }

   return item;
}

/* The length of an array, 0 for any other value */
int64_t ArrayLen( const ITEM *array )
{
   if( array->type != IT_ARRAY )
      return 0;

   return ( ( const ARR * )array->u.array )->len;
}

/* Is the array an object? */
int ArrayIsObject( const ITEM *array )
{
   return ArrayClass( array ) != 0;
}

/* The class handle of an object, 0 for a plain array or any other value */
uint32_t ArrayClass( const ITEM *array )
{
   if( array == NULL || array->type != IT_ARRAY || array->u.array == NULL )
      return 0;

   return ( ( const ARR * )array->u.array )->classHandle;
}

/* Make an array an object of an associated class, its length must be the instance data count */
int ArraySetClass( ITEM *array, uint32_t classHandle )
{
   const CLASS *classInfo;
   ARR *storage;

   if( array == NULL || array->type != IT_ARRAY || array->u.array == NULL )
      return 0;

   storage = ( ARR * )array->u.array;
   if( storage->classHandle == classHandle )
      return 1;

   if( storage->classHandle != 0 )
      return 0;

   classInfo = clsGet( classHandle );
   if( classInfo == NULL || !classInfo->associated || ( size_t )storage->len != classInfo->instanceDataCount )
      return 0;

   storage->classHandle = classHandle;

   return 1;
}

/* The identity of an array, NULL for any other value */
void *ArrayId( const ITEM *array )
{
   return IIF( array->type == IT_ARRAY, array->u.array, NULL );
}

/* The block of ArrayBlock(): without an argument it reads the element, with one it assigns it */
static void arrayBlockEval( CALL_CTX *ctx, ITEM *const *env )
{
   const ITEM *array = boxItem( ( BOX * )env[0] );
   const ITEM *index = boxItem( ( BOX * )env[1] );

   if( pcount( ctx ) == 0 )
      ItemArrayGet( ctx, ctx->result, array, index );
   else
      ItemArraySet( ctx, ctx->result, array, index, paritem( ctx, 1 ) );
}

/* ArrayBlock(): a block that gets or sets one element */
void ArrayBlock( CALL_CTX *ctx, const ITEM *array, const ITEM *index )
{
   BOX *arrayBox = boxCapture( array );
   BOX *indexBox = boxCapture( index );
   ITEM *environment[2] = { ( ITEM * )arrayBox, ( ITEM * )indexBox };

   ItemClosureInto( ctx, ctx->result, arrayBlockEval, environment, 2 );
   boxRelease( indexBox );
   boxRelease( arrayBox );
}

/* The arguments of a call as an array */
void ArrayParams( ITEM *result, int32_t argc, const ARG *args )
{
   int32_t index;

   ArrayNew( result, argc );
   for( index = 0; index < argc; ++index )
      ArraySet( result, ( size_t )index + 1, args[index].value );
}

/* The reference count of an array, 0 for any other value */
size_t ArrayRefs( const ITEM *array )
{
   return IIF( array->type == IT_ARRAY, ( ( const ARR * )array->u.array )->refs, 0 );
}

/* ASize(): new elements are NIL, an object keeps its size */
int ArraySize( ITEM *array, size_t length )
{
   ARR *storage;
   int64_t oldLength;
   int64_t i;

   if( array->type != IT_ARRAY || length > ( size_t )INT64_MAX || length > SIZE_MAX / sizeof( ITEM ) )
      return 0;

   storage = ( ARR * )array->u.array;
   oldLength = storage->len;

   if( ( size_t )oldLength == length )
      return 1;

   if( storage->classHandle != 0 )
      return 0;

   unsigned int depth __attribute__( ( cleanup( gcRestore ) ) ) = gcPause();

   if( length < ( size_t )oldLength )
   {
      for( i = ( int64_t )length; i < oldLength; ++i )
         ItemClear( &storage->items[i] );
   }

   /* Grow with a reserve so repeated AAdd() stays linear, give memory back when mostly unused */
   if( length > storage->capacity )
   {
      size_t capacity = storage->capacity + storage->capacity / 2;

      if( capacity < length || capacity > SIZE_MAX / sizeof( ITEM ) || capacity > ( size_t )INT64_MAX )
         capacity = length;

      storage->items = ( ITEM * )xreallocArray( storage->items, capacity, sizeof( ITEM ) );
      storage->capacity = capacity;
   }
   else if( length < storage->capacity / 4 )
   {
      storage->items = ( ITEM * )xreallocArray( storage->items, length, sizeof( ITEM ) );
      storage->capacity = length;
   }

   if( length > ( size_t )oldLength )
   {
      ITEM nilInit = ITEM_NIL_INIT;

      for( i = oldLength; i < ( int64_t )length; ++i )
         storage->items[i] = nilInit;
   }

   storage->len = ( int64_t )length;

   return 1;
}

/* AAdd() */
int ArrayAdd( ITEM *array, const ITEM *value )
{
   ITEM copy __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t length;

   if( array->type != IT_ARRAY )
      return 0;

   length = ArrayLen( array );
   if( length == INT64_MAX )
      return 0;

   ItemCopy( &copy, value );
   if( !ArraySize( array, ( size_t )( length + 1 ) ) )
      return 0;

   ItemCopy( ArrayGetItemPtr( array, ( size_t )( length + 1 ) ), &copy );

   return 1;
}

/* AIns(): a NIL element at index, the last element falls out */
int ArrayIns( ITEM *array, size_t index )
{
   ARR *storage;
   size_t i;

   if( array->type != IT_ARRAY || index == 0 || index > ( size_t )ArrayLen( array ) )
      return 0;

   storage = ( ARR * )array->u.array;
   if( storage->classHandle != 0 )
      return 0;

   unsigned int depth __attribute__( ( cleanup( gcRestore ) ) ) = gcPause();

   ItemClear( &storage->items[storage->len - 1] );
   for( i = ( size_t )storage->len - 1; i >= index; --i )
      storage->items[i] = storage->items[i - 1];

   storage->items[index - 1] = ( ITEM )ITEM_NIL_INIT;

   return 1;
}

/* ADel(): the element at index falls out, the last element becomes NIL */
int ArrayDel( ITEM *array, size_t index )
{
   ARR *storage;
   size_t i;

   if( array->type != IT_ARRAY || index == 0 || index > ( size_t )ArrayLen( array ) )
      return 0;

   storage = ( ARR * )array->u.array;
   if( storage->classHandle != 0 )
      return 0;

   unsigned int depth __attribute__( ( cleanup( gcRestore ) ) ) = gcPause();

   ItemClear( &storage->items[index - 1] );
   for( i = index - 1; i < ( size_t )storage->len - 1; ++i )
      storage->items[i] = storage->items[i + 1];

   storage->items[storage->len - 1] = ( ITEM )ITEM_NIL_INIT;

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Array elements
   --------------------------------------------------------------------------------------------- */

/* The element at index (from 1), NULL outside the array */
ITEM *ArrayGetItemPtr( const ITEM *array, size_t index )
{
   if( index == 0 || index > ( uint64_t )ArrayLen( array ) )
      return NULL;

   return &( ( ARR * )array->u.array )->items[index - 1];
}

/* A copy of the element at index */
int ArrayGet( const ITEM *array, size_t index, ITEM *result )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   if( !item )
      return 0;

   ItemCopy( result, item );

   return 1;
}

/* A copy of the last element */
int ArrayLast( const ITEM *array, ITEM *result )
{
   int64_t length = ArrayLen( array );

   if( length == 0 )
      return 0;

   return ArrayGet( array, ( size_t )length, result );
}

/* The type of the element at index */
ITEMTYPE ArrayGetType( const ITEM *array, size_t index )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   return IIF( item != NULL, ITEM_TYPE( item ), IT_NIL );
}

/* The text of a string element, NULL for any other value */
const char *ArrayGetCPtr( const ITEM *array, size_t index )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   return IIF( item != NULL && item->type == IT_STRING, item->u.string.data, NULL );
}

/* A copy of the text of a string element, allocated by xgrab() */
char *ArrayGetC( const ITEM *array, size_t index )
{
   const char *value = ArrayGetCPtr( array, index );
   size_t length;
   char *copy;

   if( value == NULL )
      return NULL;

   length = ArrayGetCLen( array, index );
   copy = ( char * )xgrab( length + 1 );
   memcpy( copy, value, length );
   copy[length] = '\0';

   return copy;
}

/* The length of a string element */
size_t ArrayGetCLen( const ITEM *array, size_t index )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   return IIF( item != NULL && item->type == IT_STRING, item->u.string.len, 0 );
}

const char *arrayGetStrUTF8( const ITEM *array, size_t index, void **handle, size_t *length )
{
   return itemGetStrUTF8( ArrayGetItemPtr( array, index ), handle, length );
}

int ArrayGetL( const ITEM *array, size_t index )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   return IIF( item != NULL && item->type == IT_LOGICAL, item->u.logical, 0 );
}

int ArrayGetNI( const ITEM *array, size_t index )
{
   return ( int )ItemAsInt64( ArrayGetItemPtr( array, index ) );
}

long ArrayGetNL( const ITEM *array, size_t index )
{
   return ( long )ItemAsInt64( ArrayGetItemPtr( array, index ) );
}

long long ArrayGetNLL( const ITEM *array, size_t index )
{
   return ( long long )ItemAsInt64( ArrayGetItemPtr( array, index ) );
}

ptrdiff_t ArrayGetNS( const ITEM *array, size_t index )
{
   return ( ptrdiff_t )ItemAsInt64( ArrayGetItemPtr( array, index ) );
}

int64_t ArrayGetNInt( const ITEM *array, size_t index )
{
   return ItemAsInt64( ArrayGetItemPtr( array, index ) );
}

double ArrayGetND( const ITEM *array, size_t index )
{
   return ItemAsDouble( ArrayGetItemPtr( array, index ) );
}

void *ArrayGetPtr( const ITEM *array, size_t index )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   return IIF( item != NULL && IS_POINTER( item ), item->u.pointer, NULL );
}

/* Put a copy of value at index */
int ArraySet( ITEM *array, size_t index, const ITEM *value )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   if( !item )
      return 0;

   ItemCopy( item, value );

   return 1;
}

static int arraySetLogical( ITEM *array, size_t index, int value )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_LOGICAL, { .logical = IIF( value, 1, 0 ) } } );

   return 1;
}

static int arraySetInteger( ITEM *array, size_t index, int64_t value )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_INTEGER, { .integer = value } } );

   return 1;
}

static int arraySetDouble( ITEM *array, size_t index, double value )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_DOUBLE, { .dbl = value } } );

   return 1;
}

/* A copy of length bytes of value, NULL gives "" */
static int arraySetString( ITEM *array, size_t index, const char *value, size_t length )
{
   ITEM *item = ArrayGetItemPtr( array, index );
   char *copy;

   if( item == NULL )
      return 0;

   if( value == NULL )
   {
      value = "";
      length = 0;
   }

   copy = ( char * )xgrab( length + 1 );
   memcpy( copy, value, length );
   copy[length] = '\0';
   ItemReplace( item, ( ITEM ){ IT_STRING, { .string = { copy, length } } } );

   return 1;
}

static int arraySetPointer( ITEM *array, size_t index, void *ptr )
{
   ITEM *item = ArrayGetItemPtr( array, index );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_POINTER, { .pointer = ptr } } );

   return 1;
}

int ArraySetL( ITEM *array, size_t index, int value )
{
   return arraySetLogical( array, index, value );
}

int ArraySetNI( ITEM *array, size_t index, int value )
{
   return arraySetInteger( array, index, value );
}

int ArraySetNL( ITEM *array, size_t index, long value )
{
   return arraySetInteger( array, index, value );
}

int ArraySetNLL( ITEM *array, size_t index, long long value )
{
   return arraySetInteger( array, index, value );
}

int ArraySetNS( ITEM *array, size_t index, ptrdiff_t value )
{
   return arraySetInteger( array, index, value );
}

int ArraySetNInt( ITEM *array, size_t index, int64_t value )
{
   return arraySetInteger( array, index, value );
}

int ArraySetND( ITEM *array, size_t index, double value )
{
   return arraySetDouble( array, index, value );
}

int ArraySetC( ITEM *array, size_t index, const char *value )
{
   return arraySetString( array, index, value, IIF( value != NULL, strlen( value ), 0 ) );
}

int ArraySetCL( ITEM *array, size_t index, const char *value, size_t length )
{
   return arraySetString( array, index, value, length );
}

int arraySetStrUTF8( ITEM *array, size_t index, const char *value )
{
   return ArraySetC( array, index, value );
}

int ArraySetPtr( ITEM *array, size_t index, void *ptr )
{
   return arraySetPointer( array, index, ptr );
}

/* ---------------------------------------------------------------------------------------------
   Index operator: array[index] and hash[key]
   --------------------------------------------------------------------------------------------- */

/* A hash: a new key is added by assignment when AutoAdd is on, reading a missing key gives the default
   value when it is set */
static ITEM *hashIndexSlot( const ITEM *hash, const ITEM *key, int assign )
{
   ITEM ignored __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM *slot = hashGetItemPtr( hash, key );
   int autoAdd = assign && ( hashFlags( hash ) & HASH_AUTOADD );

   if( slot == NULL && autoAdd && hashAdd( ( ITEM * )hash, key, hashDefault( hash ) ) )
      slot = hashGetItemPtr( hash, key );
   else if( slot == NULL && !assign && !IS_NIL( hashDefault( hash ) ) )
      slot = hashDefault( hash );

   if( slot == NULL )
      errorRaise( &ignored, IIF( assign, 1133, 1132 ), hash, key );

   return slot;
}

/* The element for array[index], to read or to assign, NULL after an error */
static ITEM *arrayIndexSlot( const ITEM *array, const ITEM *index, int assign )
{
   ITEM ignored __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t position = 0;

   if( array->type == IT_HASH )
      return hashIndexSlot( array, index, assign );

   if( array->type != IT_ARRAY || !IS_NUMERIC( index ) )
   {
      errorRaise( &ignored, IIF( assign, 1069, 1068 ), array, index );
      return NULL;
   }

   if( index->type == IT_INTEGER )
      position = index->u.integer;
   else if( index->type == IT_UINT64 && index->u.unsignedInteger <= INT64_MAX )
      position = ( int64_t )index->u.unsignedInteger;
   else if( index->type == IT_DOUBLE && isfinite( index->u.dbl ) && index->u.dbl >= 1 && index->u.dbl < 0x1p63 )
      position = ( int64_t )index->u.dbl;

   if( position < 1 || position > ArrayLen( array ) )
   {
      errorRaise( &ignored, IIF( assign, 1133, 1132 ), array, index );
      return NULL;
   }

   return ArrayGetItemPtr( array, ( size_t )position );
}

/* result := array[index] */
int ItemArrayGet( CALL_CTX *ctx, ITEM *result, const ITEM *array, const ITEM *index )
{
   ITEM *slot;

   if( objHasOperator( array, OO_OP_ARRAYINDEX ) )
      return objOperatorCall( ctx, OO_OP_ARRAYINDEX, result, ( ITEM * )array, index, NULL );

   slot = arrayIndexSlot( array, index, 0 );
   if( !slot )
   {
      ItemClear( result );
      return 0;
   }

   ItemCopy( result, slot );

   return 1;
}

/* array[index] := value, the slot is looked up again after the assignment, which can change the array */
int ItemArraySet( CALL_CTX *ctx, ITEM *result, const ITEM *array, const ITEM *index,
                  const ITEM *value )
{
   ITEM receiver __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM position __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM assigned __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM *slot;
   int success;

   if( objHasOperator( array, OO_OP_ARRAYINDEX ) )
      return objOperatorCall( ctx, OO_OP_ARRAYINDEX, result, ( ITEM * )array, index, value );

   slot = arrayIndexSlot( array, index, 1 );
   if( !slot )
   {
      ItemClear( result );
      return 0;
   }

   ItemCopy( &receiver, array );
   ItemCopy( &position, index );
   ItemCopy( &assigned, slot );
   success = ItemAssign( ctx, &assigned, value );

   slot = NULL;
   if( success )
      slot = arrayIndexSlot( &receiver, &position, 1 );

   if( slot != NULL )
   {
      ItemCopy( slot, &assigned );
      ItemCopy( result, slot );
   }
   else
      ItemClear( result );

   success = slot != NULL;
   ItemClear( &assigned );
   ItemClear( &position );
   ItemClear( &receiver );

   return success;
}

/* ---------------------------------------------------------------------------------------------
   Hashes
   --------------------------------------------------------------------------------------------- */

/* The storage of a hash, NULL for any other value */
static HASH *hashOf( const ITEM *hash )
{
   return IIF( hash != NULL && hash->type == IT_HASH, ( HASH * )hash->u.pointer, NULL );
}

/* Keys are texts, numbers, dates and logical values */
int hashIsKey( const ITEM *key )
{
   return key != NULL && ( IS_STRING( key ) || IS_NUMERIC( key ) || IS_DATE( key ) || IS_LOGICAL( key ) );
}

/* FNV-1a over the bytes of data */
static uint64_t hashMix( uint64_t code, const void *data, size_t length )
{
   const unsigned char *bytes = ( const unsigned char * )data;
   size_t i;

   for( i = 0; i < length; ++i )
      code = ( code ^ bytes[i] ) * 1099511628211ULL;

   return code;
}

/* The next character of a key without case, a broken UTF-8 byte stays different from every character */
static uint32_t hashFold( const char *text, size_t length, size_t *offset )
{
   size_t first = *offset;
   uint32_t codepoint;

   if( utf8Decode( text, length, offset, &codepoint ) )
      return utf8LowerChar( codepoint );

   return 0x110000 + ( unsigned char )text[first];
}

/* The hash code of a key, a whole number has the same code as an integer, so 1 and 1.0 are the same key */
static uint64_t hashCode( const HASH *hash, const ITEM *key )
{
   uint64_t code;

   if( hashSeed == 0 )
      hashSeed = randomEntropy() | 1;

   code = 14695981039346656037ULL ^ hashSeed;

   if( IS_STRING( key ) )
   {
      const char *text = key->u.string.data;
      size_t offset = 0;

      if( hash->flags & HASH_CASEMATCH )
         return hashMix( code, text, key->u.string.len );

      while( offset < key->u.string.len )
         code = ( code ^ hashFold( text, key->u.string.len, &offset ) ) * 1099511628211ULL;

      return code;
   }

   if( IS_NUMERIC( key ) )
   {
      int64_t whole;
      double value;

      if( key->type == IT_INTEGER || key->type == IT_UINT64 )
         whole = key->u.integer;
      else
      {
         value = key->u.dbl;
         if( !( value == floor( value ) && fabs( value ) < 0x1p63 ) )
            return hashMix( code ^ 1, &value, sizeof( value ) );

         whole = ( int64_t )value;
      }

      return hashMix( code ^ 1, &whole, sizeof( whole ) );
   }

   if( IS_DATE( key ) )
      return hashMix( code ^ 2, &key->u.integer, sizeof( key->u.integer ) );

   return code ^ ( uint64_t )IIF( key->u.logical, 4, 3 );
}

/* Are two keys the same key? */
static int hashSame( const HASH *hash, const ITEM *first, const ITEM *second )
{
   if( IS_STRING( first ) && IS_STRING( second ) )
   {
      const char *one = first->u.string.data;
      const char *two = second->u.string.data;
      size_t oneLength = first->u.string.len;
      size_t twoLength = second->u.string.len;
      size_t oneOffset = 0;
      size_t twoOffset = 0;

      if( hash->flags & HASH_CASEMATCH )
         return oneLength == twoLength && memcmp( one, two, oneLength ) == 0;

      while( oneOffset < oneLength && twoOffset < twoLength )
      {
         if( hashFold( one, oneLength, &oneOffset ) != hashFold( two, twoLength, &twoOffset ) )
            return 0;
      }

      return oneOffset == oneLength && twoOffset == twoLength;
   }

   if( IS_NUMERIC( first ) && IS_NUMERIC( second ) )
   {
      if( !IS_DOUBLE( first ) && !IS_DOUBLE( second ) )
         return first->u.integer == second->u.integer;

      return ItemAsDouble( first ) == ItemAsDouble( second );
   }

   if( IS_DATE( first ) && IS_DATE( second ) )
      return first->u.integer == second->u.integer;

   if( IS_LOGICAL( first ) && IS_LOGICAL( second ) )
      return ( first->u.logical != 0 ) == ( second->u.logical != 0 );

   return 0;
}

/* The table of slots is made again, at least a third of it free */
static void hashIndex( HASH *hash, size_t want )
{
   size_t count = 8;
   size_t i;

   while( count < want + want / 2 + 1 )
      count *= 2;

   xfree( hash->slots );
   hash->slots = ( size_t * )xgrabzArray( count, sizeof( size_t ) );
   hash->slotCount = count;

   for( i = 0; i < hash->len; ++i )
   {
      size_t slot = ( size_t )hashCode( hash, &hash->keys[i] ) & ( count - 1 );

      while( hash->slots[slot] != 0 )
         slot = ( slot + 1 ) & ( count - 1 );

      hash->slots[slot] = i + 1;
   }
}

/* The position (from 0) of a key, HASH_NONE when it is not there */
static size_t hashFind( const HASH *hash, const ITEM *key )
{
   size_t slot;

   if( hash->slotCount == 0 || !hashIsKey( key ) )
      return HASH_NONE;

   slot = ( size_t )hashCode( hash, key ) & ( hash->slotCount - 1 );
   while( hash->slots[slot] != 0 )
   {
      if( hashSame( hash, &hash->keys[hash->slots[slot] - 1], key ) )
         return hash->slots[slot] - 1;

      slot = ( slot + 1 ) & ( hash->slotCount - 1 );
   }

   return HASH_NONE;
}

/* A new empty hash in dest, case sensitive with AutoAdd on */
int hashNew( ITEM *dest )
{
   HASH *hash = ( HASH * )xgrabz( sizeof( HASH ) );

   hash->defaultValue = ( ITEM )ITEM_NIL_INIT;
   hash->refs = 1;
   hash->flags = HASH_CASEMATCH | HASH_AUTOADD;

   gcRegister( hash, &hash->refs, GC_HASH );
   ItemReplace( dest, ( ITEM ){ IT_HASH, { .pointer = hash } } );

   return 1;
}

/* The number of pairs, 0 for any other value */
size_t hashLen( const ITEM *hashItem )
{
   const HASH *hash = hashOf( hashItem );

   return IIF( hash != NULL, hash->len, 0 );
}

/* The identity of a hash, NULL for any other value */
void *hashId( const ITEM *hashItem )
{
   return hashOf( hashItem );
}

/* The value of a key, NULL when the key is not there */
ITEM *hashGetItemPtr( const ITEM *hashItem, const ITEM *key )
{
   const HASH *hash = hashOf( hashItem );
   size_t pos = IIF( hash != NULL, hashFind( hash, key ), HASH_NONE );

   return IIF( pos != HASH_NONE, &hash->values[pos], NULL );
}

/* The position from 1 in the order of adding, 0 when the key is not there */
size_t hashPos( const ITEM *hashItem, const ITEM *key )
{
   const HASH *hash = hashOf( hashItem );
   size_t pos = IIF( hash != NULL, hashFind( hash, key ), HASH_NONE );

   return IIF( pos != HASH_NONE, pos + 1, 0 );
}

/* Add a pair or change the value of a key, a NULL value gives NIL */
int hashAdd( ITEM *hashItem, const ITEM *keyItem, const ITEM *valueItem )
{
   HASH *hash = hashOf( hashItem );
   ITEM key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t pos;

   if( hash == NULL || !hashIsKey( keyItem ) )
      return 0;

   /* The key and the value can lie in this hash, which moves when it grows */
   ItemCopy( &key, keyItem );
   if( valueItem != NULL )
      ItemCopy( &value, valueItem );

   pos = hashFind( hash, &key );
   if( pos != HASH_NONE )
   {
      ItemCopy( &hash->values[pos], &value );
      return 1;
   }

   if( hash->len == hash->capacity )
   {
      size_t capacity = IIF( hash->capacity == 0, 8, hash->capacity * 2 );

      hash->keys = ( ITEM * )xreallocArray( hash->keys, capacity, sizeof( ITEM ) );
      hash->values = ( ITEM * )xreallocArray( hash->values, capacity, sizeof( ITEM ) );
      hash->capacity = capacity;
   }

   hash->keys[hash->len] = ( ITEM )ITEM_NIL_INIT;
   hash->values[hash->len] = ( ITEM )ITEM_NIL_INIT;
   ItemCopy( &hash->keys[hash->len], &key );
   ItemCopy( &hash->values[hash->len], &value );
   ++hash->len;

   if( hash->len * 3 >= hash->slotCount * 2 )
      hashIndex( hash, hash->len );
   else
   {
      size_t slot = ( size_t )hashCode( hash, &key ) & ( hash->slotCount - 1 );

      while( hash->slots[slot] != 0 )
         slot = ( slot + 1 ) & ( hash->slotCount - 1 );

      hash->slots[slot] = hash->len;
   }

   return 1;
}

/* Remove the pair at position pos (from 1) */
int hashDelAt( ITEM *hashItem, size_t pos )
{
   HASH *hash = hashOf( hashItem );
   ITEM key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t moved;

   if( hash == NULL || pos < 1 || pos > hash->len )
      return 0;

   /* The pair leaves the hash before it is released, as its value can hold this hash */
   key = hash->keys[pos - 1];
   value = hash->values[pos - 1];
   moved = ( hash->len - pos ) * sizeof( ITEM );
   memmove( &hash->keys[pos - 1], &hash->keys[pos], moved );
   memmove( &hash->values[pos - 1], &hash->values[pos], moved );
   --hash->len;
   hashIndex( hash, hash->len );

   return 1;
}

/* Remove the pair of a key */
int hashDel( ITEM *hashItem, const ITEM *key )
{
   return hashDelAt( hashItem, hashPos( hashItem, key ) );
}

/* Remove all pairs */
void hashClear( ITEM *hashItem )
{
   while( hashLen( hashItem ) > 0 )
      hashDelAt( hashItem, hashLen( hashItem ) );
}

/* The key at position pos (from 1), NULL outside the hash */
ITEM *hashKeyAt( const ITEM *hashItem, size_t pos )
{
   const HASH *hash = hashOf( hashItem );

   return IIF( hash != NULL && pos >= 1 && pos <= hash->len, &hash->keys[pos - 1], NULL );
}

/* The value at position pos (from 1), NULL outside the hash */
ITEM *hashValueAt( const ITEM *hashItem, size_t pos )
{
   const HASH *hash = hashOf( hashItem );

   return IIF( hash != NULL && pos >= 1 && pos <= hash->len, &hash->values[pos - 1], NULL );
}

/* The flags HASH_CASEMATCH and HASH_AUTOADD */
uint32_t hashFlags( const ITEM *hashItem )
{
   const HASH *hash = hashOf( hashItem );

   return IIF( hash != NULL, hash->flags, 0 );
}

/* Set or clear flags, changing the case match makes the index again */
void hashSetFlags( ITEM *hashItem, uint32_t flags, int on )
{
   HASH *hash = hashOf( hashItem );

   if( hash == NULL )
      return;

   hash->flags = IIF( on, hash->flags | flags, hash->flags & ~flags );
   if( flags & HASH_CASEMATCH )
      hashIndex( hash, hash->len );
}

/* The default value of missing keys */
ITEM *hashDefault( const ITEM *hashItem )
{
   HASH *hash = hashOf( hashItem );

   return IIF( hash != NULL, &hash->defaultValue, NULL );
}

/* Set the default value of missing keys */
void hashSetDefault( ITEM *hashItem, const ITEM *value )
{
   HASH *hash = hashOf( hashItem );

   if( hash != NULL )
      ItemCopy( &hash->defaultValue, value );
}

/* Nested hashes become new hashes too and a hash met again gives the clone made before, also in cycles
   arrays are cloned as by AClone() */
static void hashCloneTo( ITEM *result, const ITEM *source, ITEM *sources, ITEM *copies )
{
   ITEM clone __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t i;

   for( i = 1; i <= ( size_t )ArrayLen( sources ); ++i )
   {
      if( hashId( ArrayGetItemPtr( sources, i ) ) == hashId( source ) )
      {
         ItemCopy( result, ArrayGetItemPtr( copies, i ) );
         return;
      }
   }

   hashNew( &clone );
   hashOf( &clone )->flags = hashOf( source )->flags;
   ItemCopy( &hashOf( &clone )->defaultValue, &hashOf( source )->defaultValue );
   ArrayAdd( sources, source );
   ArrayAdd( copies, &clone );

   for( i = 1; i <= hashLen( source ); ++i )
   {
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      const ITEM *item = hashValueAt( source, i );

      if( IS_HASH( item ) )
         hashCloneTo( &value, item, sources, copies );
      else if( IS_ARRAY( item ) )
         ArrayClone( &value, item );
      else
         ItemCopy( &value, item );

      hashAdd( &clone, hashKeyAt( source, i ), &value );
   }

   ItemCopy( result, &clone );
}

/* HClone() */
void hashClone( ITEM *result, const ITEM *source )
{
   ITEM sources __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM copies __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   ArrayNew( &sources, 0 );
   ArrayNew( &copies, 0 );
   hashCloneTo( result, source, &sources, &copies );
}

/* The last position of count pairs from start, a negative count goes to the end */
static size_t hashEnd( const ITEM *hash, size_t start, int64_t count )
{
   size_t length = hashLen( hash );

   if( start > length || count == 0 )
      return start - 1;

   if( count < 0 || ( uint64_t )count > length - start + 1 )
      return length;

   return start + ( size_t )count - 1;
}

/* HEval(): the block gets the key, the value and the position */
void hashEval( CALL_CTX *ctx, const ITEM *source, const ITEM *code, size_t start, int64_t count )
{
   ITEM hash __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t end, i;

   ItemCopy( &hash, source );
   ItemCopy( &block, code );
   start = IIF( start < 1, 1, start );
   end = hashEnd( &hash, start, count );

   for( i = start; i <= end && i <= hashLen( &hash ); ++i )
   {
      ITEM key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM index = { IT_INTEGER, { .integer = ( int64_t )i } };
      ARG args[3] = { { &key, 0 }, { &value, 0 }, { &index, 0 } };

      ItemCopy( &key, hashKeyAt( &hash, i ) );
      ItemCopy( &value, hashValueAt( &hash, i ) );
      evalBlock( ctx, &result, &block, 3, args );
   }
}

/* HScan(): the value is compared as in AScan(), a block gets the key, the value and the position */
size_t hashScan( CALL_CTX *ctx, const ITEM *source, const ITEM *search, size_t start, int64_t count,
                 int exact )
{
   ITEM hash __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM values __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t end, i;

   ItemCopy( &hash, source );
   start = IIF( start < 1, 1, start );
   end = hashEnd( &hash, start, count );

   if( !IS_BLOCK( search ) )
   {
      int64_t found;

      /* The values in a row, searched the same way as an array */
      ArrayNew( &values, 0 );
      for( i = start; i <= end; ++i )
         ArrayAdd( &values, hashValueAt( &hash, i ) );

      found = ArrayScan( ctx, &values, search, 1, ArrayLen( &values ), exact );

      return IIF( found > 0, start + ( size_t )found - 1, 0 );
   }

   for( i = start; i <= end && i <= hashLen( &hash ); ++i )
   {
      ITEM key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM index = { IT_INTEGER, { .integer = ( int64_t )i } };
      ARG args[3] = { { &key, 0 }, { &value, 0 }, { &index, 0 } };

      ItemCopy( &key, hashKeyAt( &hash, i ) );
      ItemCopy( &value, hashValueAt( &hash, i ) );
      evalBlock( ctx, &result, search, 3, args );
      if( IS_LOGICAL( &result ) && result.u.logical )
         return i;
   }

   return 0;
}

/* HMerge(): the pairs start..start+count-1 of the source go into the target by the mode HASH_UNION (added
   or changed), HASH_INTERSECT (only the keys of both stay, with the values of the source), HASH_DIFFERENCE
   (the keys of one of them only) or HASH_REMOVE (the keys of the source leave the target), with a block
   a pair is added when the block, given the key, the value and the position, returns .T. */
void hashMerge( CALL_CTX *ctx, ITEM *target, const ITEM *source, size_t start, int64_t count, int mode,
                const ITEM *code )
{
   ITEM part __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int hasBlock = code != NULL && IS_BLOCK( code );
   size_t end, i;

   /* The chosen pairs are taken first, the target can be the source itself */
   start = IIF( start < 1, 1, start );
   end = hashEnd( source, start, count );
   hashNew( &part );
   hashOf( &part )->flags = hashOf( source )->flags;

   /* The pair is copied and the length is read again: the block can remove pairs from the source */
   for( i = start; i <= end && i <= hashLen( source ); ++i )
   {
      ITEM key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      ItemCopy( &key, hashKeyAt( source, i ) );
      ItemCopy( &value, hashValueAt( source, i ) );
      if( hasBlock )
      {
         ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
         ITEM index = { IT_INTEGER, { .integer = ( int64_t )i } };
         ARG args[3] = { { &key, 0 }, { &value, 0 }, { &index, 0 } };

         evalBlock( ctx, &result, code, 3, args );
         if( !( IS_LOGICAL( &result ) && result.u.logical ) )
            continue;
      }

      hashAdd( &part, &key, &value );
   }

   if( hasBlock )
      mode = HASH_UNION;

   switch( mode )
   {
   case HASH_INTERSECT:
      for( i = hashLen( target ); i >= 1; --i )
      {
         ITEM *value = hashGetItemPtr( &part, hashKeyAt( target, i ) );

         if( value == NULL )
            hashDelAt( target, i );
         else
            ItemCopy( hashValueAt( target, i ), value );
      }
      break;

   case HASH_DIFFERENCE:
      for( i = 1; i <= hashLen( &part ); ++i )
      {
         if( hashPos( target, hashKeyAt( &part, i ) ) != 0 )
            hashDel( target, hashKeyAt( &part, i ) );
         else
            hashAdd( target, hashKeyAt( &part, i ), hashValueAt( &part, i ) );
      }
      break;

   case HASH_REMOVE:
      for( i = 1; i <= hashLen( &part ); ++i )
         hashDel( target, hashKeyAt( &part, i ) );
      break;

   default:
      for( i = 1; i <= hashLen( &part ); ++i )
         hashAdd( target, hashKeyAt( &part, i ), hashValueAt( &part, i ) );
      break;
   }
}

/* ---------------------------------------------------------------------------------------------
   FOR EACH
   --------------------------------------------------------------------------------------------- */

/* The byte offset of the character at position pos (from 1) of a text and its number of bytes, a wrong byte
   of UTF-8 is one character */
static size_t enumChar( const ITEM *base, int64_t pos, size_t *bytes )
{
   const char *text = base->u.string.data;
   size_t length = base->u.string.len;
   size_t offset = 0;
   size_t start = 0;
   uint32_t codepoint;

   while( pos-- > 0 && offset < length )
   {
      start = offset;
      utf8Decode( text, length, &offset, &codepoint );
   }

   *bytes = offset - start;

   return start;
}

/* The number of turns over a base: elements of an array, pairs of a hash, characters of a text, 0 for others */
int enumLength( const ITEM *base, int64_t *length )
{
   if( base != NULL && IS_HASH( base ) )
      *length = ( int64_t )hashLen( base );
   else if( base != NULL && base->type == IT_ARRAY )
      *length = ArrayLen( base );
   else if( base != NULL && IS_STRING( base ) )
      *length = ( int64_t )utf8Length( base->u.string.data, base->u.string.len );
   else
      return 0;

   return 1;
}

/* The element at a position into dest: the element of an array, the value of a hash, the character of a text
   NIL outside the base */
void enumGet( const ITEM *base, int64_t pos, ITEM *dest )
{
   int64_t length;
   size_t offset, bytes;

   if( !enumLength( base, &length ) || pos < 1 || pos > length )
      ItemClear( dest );
   else if( IS_HASH( base ) )
      ItemCopy( dest, hashValueAt( base, ( size_t )pos ) );
   else if( base->type == IT_ARRAY )
      ItemCopy( dest, ArrayGetItemPtr( base, ( size_t )pos ) );
   else
   {
      offset = enumChar( base, pos, &bytes );
      ItemPutCL( dest, base->u.string.data + offset, bytes );
   }
}

/* The value of the loop variable goes back into its element of the base, the 1st parameter passed with @
   a text changes only its own copy, which goes back to the variable after IN @cText */
void enumPut( CALL_CTX *ctx, int64_t pos, const ITEM *value )
{
   const ITEM *base = paritem( ctx, 1 );
   int64_t length;
   size_t offset, bytes, valueBytes, size;
   char *text;

   if( !enumLength( base, &length ) || pos < 1 || pos > length )
      return;

   if( IS_HASH( base ) )
   {
      ItemCopy( hashValueAt( base, ( size_t )pos ), value );
      return;
   }

   if( base->type == IT_ARRAY )
   {
      ArraySet( ( ITEM * )base, ( size_t )pos, value );
      return;
   }

   if( value == NULL || !IS_STRING( value ) || value->u.string.len == 0 )
      return;

   /* The first character of the value takes the place of the character of the text, they may differ in bytes */
   offset = enumChar( base, pos, &bytes );
   enumChar( value, 1, &valueBytes );
   if( valueBytes == bytes && memcmp( value->u.string.data, base->u.string.data + offset, bytes ) == 0 )
      return;

   size = base->u.string.len - bytes + valueBytes;
   text = ( char * )xgrab( size + 1 );
   memcpy( text, base->u.string.data, offset );
   memcpy( text + offset, value->u.string.data, valueBytes );
   memcpy( text + offset + valueBytes, base->u.string.data + offset + bytes, base->u.string.len - offset - bytes );
   text[size] = '\0';
   storclen_buffer( ctx, text, size, 1 );
}

/* ---------------------------------------------------------------------------------------------
   RAScan()
   --------------------------------------------------------------------------------------------- */

/* RAScan( aArray, xbSearch, [nStart], [nCount], [lExact], [lASCII] ): AScan() from the end, with lASCII
   a one byte string and a number match by the code of the byte */
void ArrayReverseScanCall( CALL_CTX *ctx )
{
   ITEM array __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM needle __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t length, start, count, position, scanned;
   int exact = parl( ctx, 5 );
   int ascii = parl( ctx, 6 );
   int match;
   const ITEM *item;

   ItemCopy( &array, paritem( ctx, 1 ) );
   ItemCopy( &needle, paritem( ctx, 2 ) );
   length = ArrayLen( &array );
   start = parnintdef( ctx, 3, length );
   count = parnintdef( ctx, 4, start );
   if( start < 1 || start > length || count < 1 )
   {
      retni( ctx, 0 );
      return;
   }

   count = IIF( count > start, start, count );
   for( scanned = 0, position = start; scanned < count && position > 0; ++scanned, --position )
   {
      item = ArrayGetItemPtr( &array, ( size_t )position );
      if( item == NULL )
         continue;

      if( ascii && IS_STRING( item ) && item->u.string.len == 1 && IS_NUMERIC( &needle ) )
         match = ( unsigned char )item->u.string.data[0] == ItemAsDouble( &needle );
      else if( ascii && IS_STRING( &needle ) && needle.u.string.len == 1 && IS_NUMERIC( item ) )
         match = ( unsigned char )needle.u.string.data[0] == ItemAsDouble( item );
      else
         match = ArrayScan( ctx, &array, &needle, position, 1, exact ) != 0;

      if( match )
      {
         retnint( ctx, position );
         return;
      }
   }

   retni( ctx, 0 );
}

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

/* A new STRUCT with one reference, zero fields are NIL items and empty STRING texts */
void *structNew( const STRUCT_TYPE *type )
{
   STRUCT *structure = ( STRUCT * )xgrabz( sizeof( STRUCT ) + type->size );

   structure->type = type;
   structure->refs = 1;
   gcRegister( structure, &structure->refs, GC_STRUCT );

   return structure;
}

/* A new STRUCT with zero fields in an item */
void ItemPutStruct( ITEM *item, const STRUCT_TYPE *type )
{
   ItemReplace( item, ( ITEM ){ IT_STRUCT, { .structure = structNew( type ) } } );
}

/* The fields of the STRUCT in an item, NULL for an item without a STRUCT */
void *structFields( const ITEM *item )
{
   if( !IS_STRUCT( item ) )
      return NULL;

   return ( ( STRUCT * )item->u.structure )->fields;
}

/* Is the item a STRUCT of the type with this name? */
int structIs( const ITEM *item, const char *name )
{
   if( !IS_STRUCT( item ) )
      return 0;

   return strcmp( ( ( const STRUCT * )item->u.structure )->type->name, name ) == 0;
}

/* A new STRUCT with a copy of the fields: nested STRUCTs lie in the fields and are copied with them, STRING
   texts are shared, the ITEM fields are cloned together as the elements of one array by AClone() */
void structCopy( ITEM *result, const STRUCT_TYPE *type, const void *fields )
{
   ITEM items __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM clone __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   STRUCT *copy = ( STRUCT * )structNew( type );
   const unsigned char *source = ( const unsigned char * )fields;
   size_t i;

   ItemReplace( result, ( ITEM ){ IT_STRUCT, { .structure = copy } } );

   /* The copied ITEM fields hold no references yet: they are NIL until the clones come */
   memcpy( copy->fields, source, type->size );
   for( i = 0; i < type->itemCount; ++i )
      *( ITEM * )( copy->fields + type->items[i] ) = ( ITEM )ITEM_NIL_INIT;

   for( i = 0; i < type->stringCount; ++i )
      xretain( ( ( ITEM_TEXT * )( copy->fields + type->strings[i] ) )->data );

   ArrayNew( &items, ( int64_t )type->itemCount );
   for( i = 0; i < type->itemCount; ++i )
      ArraySet( &items, i + 1, ( const ITEM * )( source + type->items[i] ) );

   ArrayClone( &clone, &items );
   for( i = 0; i < type->itemCount; ++i )
      ArrayGet( &clone, i + 1, ( ITEM * )( copy->fields + type->items[i] ) );
}

/* SClone(): a new STRUCT with a copy of the fields */
void structSClone( CALL_CTX *ctx )
{
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const STRUCT *source = ( const STRUCT * )paritem( ctx, 1 )->u.structure;

   structCopy( &result, source->type, source->fields );
   ItemReturn( ctx, &result );
}

/* ---------------------------------------------------------------------------------------------
   Array and hash functions of the API
   --------------------------------------------------------------------------------------------- */

/* ACopy(): elements of one array copied into another, the count is cut to the elements and the room there are */
void ArrayACopy( CALL_CTX *ctx )
{
   const ITEM *source = paritem( ctx, 1 );
   ITEM *target = ( ITEM * )paritem( ctx, 2 );
   int64_t start = parnintdef( ctx, 3, 1 );
   int64_t position = parnintdef( ctx, 5, 1 );
   int64_t i;

   if( start < 1 )
      start = 1;

   if( position < 1 )
      position = 1;

   int64_t available = ArrayLen( source ) - start + 1;
   int64_t room = ArrayLen( target ) - position + 1;
   int64_t count = parnintdef( ctx, 4, available );

   if( count > available )
      count = available;

   if( count > room )
      count = room;

   for( i = 0; i < count; ++i )
      ArraySet( target, ( size_t )( position + i ), ArrayGetItemPtr( source, ( size_t )( start + i ) ) );

   ItemReturn( ctx, target );
}

/* ADel(): an element deleted, the rest moved up and NIL put at the end, with lAutoSize the array gets shorter */
void ArrayADel( CALL_CTX *ctx )
{
   const ITEM *array = paritem( ctx, 1 );
   int64_t pos = parnint( ctx, 2 );

   if( ArrayDel( ( ITEM * )array, ( size_t )pos ) && parl( ctx, 3 ) )
      ArraySize( ( ITEM * )array, ( size_t )ArrayLen( array ) - 1 );

   ItemReturn( ctx, array );
}

/* AEval(): the block evaluated for each element from nStart, nCount times */
void ArrayAEval( CALL_CTX *ctx )
{
   ITEM array __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t count;

   ItemCopy( &array, paritem( ctx, 1 ) );
   count = parnintdef( ctx, 4, ArrayLen( &array ) );
   ArrayEval( ctx, &array, paritem( ctx, 2 ), parnintdef( ctx, 3, 1 ), count );
   ItemReturn( ctx, &array );
}

/* AFill(): elements from nStart set to one value */
void ArrayAFill( CALL_CTX *ctx )
{
   ITEM *array = ( ITEM * )paritem( ctx, 1 );
   int64_t start = IIF( pcount( ctx ) >= 3, parnint( ctx, 3 ), 1 );
   int64_t i;

   if( start < 1 )
      start = 1;

   int64_t available = ArrayLen( array ) - start + 1;
   int64_t count = IIF( pcount( ctx ) >= 4, parnint( ctx, 4 ), available );

   if( count > available )
      count = available;

   for( i = 0; i < count; ++i )
      ArraySet( array, ( size_t )( start + i ), paritem( ctx, 2 ) );

   ItemReturn( ctx, array );
}

/* AIns(): an element inserted, the last one dropped, with lAutoSize the array gets longer */
void ArrayAIns( CALL_CTX *ctx )
{
   const ITEM *array = paritem( ctx, 1 );
   int64_t pos = parnint( ctx, 2 );

   if( parl( ctx, 4 ) && pos >= 1 && pos <= ArrayLen( array ) + 1 )
      ArraySize( ( ITEM * )array, ( size_t )ArrayLen( array ) + 1 );

   if( ArrayIns( ( ITEM * )array, ( size_t )pos ) && !ARG_ISNIL( ctx, 3 ) )
      ArraySet( ( ITEM * )array, ( size_t )pos, paritem( ctx, 3 ) );

   ItemReturn( ctx, array );
}

/* Array(): a new array with one dimension per argument, a wrong length is an error */
void ArrayArray( CALL_CTX *ctx )
{
   int32_t i;

   for( i = 0; i < pcount( ctx ); ++i )
   {
      int64_t length;

      if( !ArrayDimensionLength( ctx->args[i].value, &length ) )
      {
         errorRaise( ctx->result, 1131, ctx->args[i].value, NULL );
         return;
      }
   }

   ArrayDimensions( ctx->result, ctx->argc, ctx->args );
}

/* ASort(): elements sorted in ascending order or by a block */
void ArrayASort( CALL_CTX *ctx )
{
   ITEM array __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   ItemCopy( &array, paritem( ctx, 1 ) );
   if( ARG_ISBLOCK( ctx, 4 ) )
      ItemCopy( &block, paritem( ctx, 4 ) );

   ArraySort( ctx, &array, &block, parnintdef( ctx, 2, 1 ), parnintdef( ctx, 3, ArrayLen( &array ) ) );
   ItemReturn( ctx, &array );
}

/* Hash(): a new hash from pairs of keys and values */
void hashHash( CALL_CTX *ctx )
{
   ITEM hash __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int count = pcount( ctx );
   int i;

   hashNew( &hash );
   for( i = 1; i < count; i += 2 )
      hashAdd( &hash, paritem( ctx, i ), paritem( ctx, i + 1 ) );

   ItemReturn( ctx, &hash );
}

/* HClone(): a full copy of a hash */
void hashHClone( CALL_CTX *ctx )
{
   ITEM clone __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   hashClone( &clone, paritem( ctx, 1 ) );
   ItemReturn( ctx, &clone );
}

/* HEval(): the block evaluated with the key, the value and the position of each pair */
void hashHEval( CALL_CTX *ctx )
{
   ITEM hash __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t start = ( size_t )IIF( ARG_ISNUM( ctx, 3 ), parnint( ctx, 3 ), 1 );
   int64_t count = IIF( ARG_ISNUM( ctx, 4 ), parnint( ctx, 4 ), -1 );

   ItemCopy( &hash, paritem( ctx, 1 ) );
   hashEval( ctx, &hash, paritem( ctx, 2 ), start, count );
   ItemReturn( ctx, &hash );
}

/* HGet(): the value of a key, or the default value of the hash, an unknown key is an error */
void hashHGet( CALL_CTX *ctx )
{
   ITEM *value = hashGetItemPtr( paritem( ctx, 1 ), paritem( ctx, 2 ) );

   if( value == NULL && !IS_NIL( hashDefault( paritem( ctx, 1 ) ) ) )
      value = hashDefault( paritem( ctx, 1 ) );

   if( value != NULL )
      ItemReturn( ctx, value );
   else
      ( void )errorRaise( ctx->result, 1132, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

/* HGetKeyAt() and HaaGetKeyAt(): the key at a position, a wrong position is an error */
void hashHGetKeyAt( CALL_CTX *ctx )
{
   ITEM *key = hashKeyAt( paritem( ctx, 1 ), ( size_t )parnint( ctx, 2 ) );

   if( key != NULL )
      ItemReturn( ctx, key );
   else
      ( void )errorRaise( ctx->result, 1187, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

/* HGetKeys() and HGetValues(): the keys or, with values, the values in an array */
void hashHGetList( CALL_CTX *ctx, int values )
{
   ITEM list __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t count = hashLen( paritem( ctx, 1 ) );
   size_t i;

   ArrayNew( &list, ( int64_t )count );
   for( i = 1; i <= count; ++i )
   {
      if( values )
         ArraySet( &list, i, hashValueAt( paritem( ctx, 1 ), i ) );
      else
         ArraySet( &list, i, hashKeyAt( paritem( ctx, 1 ), i ) );
   }

   ItemReturn( ctx, &list );
}

/* HGetPairAt(): the key and the value at a position as an array, a wrong position is an error */
void hashHGetPairAt( CALL_CTX *ctx )
{
   ITEM pair __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t pos = ( size_t )parnint( ctx, 2 );

   if( hashKeyAt( paritem( ctx, 1 ), pos ) == NULL )
   {
      ( void )errorRaise( ctx->result, 1187, paritem( ctx, 1 ), paritem( ctx, 2 ) );
      return;
   }

   ArrayNew( &pair, 2 );
   ArraySet( &pair, 1, hashKeyAt( paritem( ctx, 1 ), pos ) );
   ArraySet( &pair, 2, hashValueAt( paritem( ctx, 1 ), pos ) );
   ItemReturn( ctx, &pair );
}

/* HGetVaaPos(): the order of adding of all keys: 1, 2, 3... */
void hashHGetVaaPos( CALL_CTX *ctx )
{
   ITEM order __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t count = hashLen( paritem( ctx, 1 ) );
   size_t i;

   ArrayNew( &order, ( int64_t )count );
   for( i = 1; i <= count; ++i )
      ArraySetNInt( &order, i, ( int64_t )i );

   ItemReturn( ctx, &order );
}

/* HGetValueAt() and HaaGetValueAt(): the value at a position, a wrong position is an error */
void hashHGetValueAt( CALL_CTX *ctx )
{
   ITEM *value = hashValueAt( paritem( ctx, 1 ), ( size_t )parnint( ctx, 2 ) );

   if( value != NULL )
      ItemReturn( ctx, value );
   else
      ( void )errorRaise( ctx->result, 1187, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

/* HSetValueAt() and HaaSetValueAt(): the value at a position changed, a wrong position is an error */
void hashHSetValueAt( CALL_CTX *ctx )
{
   ITEM *value = hashValueAt( paritem( ctx, 1 ), ( size_t )parnint( ctx, 2 ) );

   if( value != NULL )
      ItemCopy( value, paritem( ctx, 3 ) );
   else
      ( void )errorRaise( ctx->result, 1187, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}
