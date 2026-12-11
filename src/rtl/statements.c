/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: statements.c
 *
 */

#include "internal.h"

#include "statements.h"
#include "operators.h"

#include <math.h>
#include <string.h>

/* ---------------------------------------------------------------------------------------------
   FOR loop
   --------------------------------------------------------------------------------------------- */

/* Has the counter passed the limit? The sign of the step gives the direction */
int forTest( CALL_CTX *ctx, ITEM *dest, const ITEM *counter, const ITEM *limit, const ITEM *step )
{
   ITEM direction __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM zero = { IT_INTEGER, { .integer = 0 } };
   int backwards;

   ItemLt( ctx, &direction, step, &zero );

   backwards = direction.u.logical;
   ItemClear( &direction );

   if( backwards )
      return ItemLt( ctx, dest, counter, limit );

   return ItemGt( ctx, dest, counter, limit );
}

/* The counter plus one */
int forIncrement( CALL_CTX *ctx, ITEM *dest, const ITEM *counter )
{
   return ItemInc( ctx, dest, counter );
}

/* ---------------------------------------------------------------------------------------------
   Arguments of INIT procedures
   --------------------------------------------------------------------------------------------- */

/* The command line arguments as string items, NULL without any */
ARG *initArgs( int32_t count, const char *const *values )
{
   ARG *args;
   int32_t i;

   if( count <= 0 )
      return NULL;

   args = ( ARG * )xgrabArray( ( size_t )count, sizeof( ARG ) );

   for( i = 0; i < count; ++i )
   {
      ITEM *item = ( ITEM * )xgrab( sizeof( ITEM ) );

      *item = ( ITEM )ITEM_NIL_INIT;
      args[i].value = item;
      args[i].byReference = 0;
      ItemPutCL( item, values[i], strlen( values[i] ) );
   }

   return args;
}

/* Release the arguments of initArgs() */
void initArgsFree( int32_t count, ARG *args )
{
   int32_t i;

   for( i = 0; i < count; ++i )
   {
      ITEM *item = ( ITEM * )args[i].value;

      ItemClear( item );
      xfree( item );
   }

   xfree( args );
}

/* ---------------------------------------------------------------------------------------------
   Arrays with dimensions: LOCAL a[2, 3]
   --------------------------------------------------------------------------------------------- */

/* The length of one dimension, 0 when it is not a number or out of range */
int ArrayDimensionLength( const ITEM *dimension, int64_t *length )
{
   *length = 0;

   if( dimension->type == IT_INTEGER )
      *length = dimension->u.integer;
   else if( dimension->type == IT_UINT64 )
   {
      if( dimension->u.unsignedInteger > INT64_MAX )
         return 0;

      *length = ( int64_t )dimension->u.unsignedInteger;
   }
   else if( dimension->type == IT_DOUBLE )
   {
      if( !isfinite( dimension->u.dbl ) || dimension->u.dbl <= -1 || dimension->u.dbl >= 0x1p63 )
         return 0;

      *length = ( int64_t )dimension->u.dbl;
   }
   else
      return 0;

   return *length >= 0 && ( uint64_t )*length <= SIZE_MAX / sizeof( ITEM );
}

/* A new array with count dimensions, each element of a dimension holds an array of the next one */
int ArrayDimensions( ITEM *dest, int32_t count, const ARG *dimensions )
{
   const ITEM *dimension;
   int64_t length;
   int64_t i;

   if( count <= 0 )
      return ArrayNew( dest, 0 );

   dimension = dimensions[0].value;

   if( !ArrayDimensionLength( dimension, &length ) )
      return errorRaise( dest, 1131, dimension, NULL );

   if( !ArrayNew( dest, length ) )
      return errorRaise( dest, 1131, dimension, NULL );

   if( count > 1 )
   {
      for( i = 0; i < length; ++i )
         ArrayDimensions( ArrayGetItemPtr( dest, ( size_t )i + 1 ), count - 1, dimensions + 1 );
   }

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   SWITCH
   --------------------------------------------------------------------------------------------- */

/* The value of SWITCH: an integer or a string, else error 3104 */
int switchValue( ITEM *dest, const ITEM *value )
{
   if( !IS_INTEGER( value ) && value->type != IT_STRING )
      return errorRaise( dest, 3104, value, NULL );

   ItemCopy( dest, value );

   return 1;
}

/* Does the value of SWITCH match the CASE label? */
int switchMatch( const ITEM *value, const ITEM *label )
{
   if( IS_INTEGER( value ) && IS_INTEGER( label ) )
   {
      const ITEM *signedValue = IIF( IS_UINT64( value ), label, value );
      const ITEM *unsignedValue = IIF( IS_UINT64( value ), value, label );

      if( IS_UINT64( value ) == IS_UINT64( label ) )
         return value->u.unsignedInteger == label->u.unsignedInteger;

      return signedValue->u.integer >= 0 && ( uint64_t )signedValue->u.integer == unsignedValue->u.unsignedInteger;
   }

   if( value->type != label->type )
      return 0;

   if( value->type == IT_INTEGER )
      return value->u.integer == label->u.integer;

   if( value->type == IT_STRING )
   {
      const char *valueText = value->u.string.data;
      const char *labelText = label->u.string.data;
      size_t length = value->u.string.len;

      return length == label->u.string.len && memcmp( valueText, labelText, length ) == 0;
   }

   return 0;
}

/* SET EXACT for comparisons */
int getExact( void )
{
   return setExact;
}

/* ---------------------------------------------------------------------------------------------
   FOR EACH: the compiler writes the loop with these, it goes through an array, a hash (its values)
   or a text (its characters of UTF-8)
   --------------------------------------------------------------------------------------------- */

/* var:enumBase( xNew ): the old base gets the variable, the base becomes xNew, the variable takes its element
   at the same position and the number of turns follows the new base, the other bases of the
   same FOR EACH come after @xVar
   eachBase( @xBase, xNew, @nCount, @nPos, @xVar, [xBaseN] ) --> xOldBase */
void eachBase( CALL_CTX *ctx )
{
   ITEM *base = ( ITEM * )ctx->args[0].value;
   ITEM *count = ( ITEM * )ctx->args[2].value;
   ITEM *var = ( ITEM * )ctx->args[4].value;
   int64_t pos = ItemGetNInt( ( ITEM * )ctx->args[3].value );
   int64_t value, length;
   int i;

   enumPut( ctx, pos, var );
   ItemReturn( ctx, base );
   ItemCopy( base, paritem( ctx, 2 ) );
   if( !enumLength( base, &value ) )
   {
      ( void )errorRaise( ctx->result, 1068, base, NULL );
      return;
   }

   enumGet( base, pos, var );
   for( i = 6; i <= pcount( ctx ); ++i )
   {
      if( enumLength( paritem( ctx, i ), &length ) )
         value = IIF( length < value, length, value );
   }

   ItemPutNInt( count, value );
}

/* The number of turns of FOR EACH: the shortest of the values gone through
   eachCount( xBase1, [xBaseN] ) --> nCount */
void eachCount( CALL_CTX *ctx )
{
   int64_t count = INT64_MAX;
   int i;

   for( i = 1; i <= pcount( ctx ); ++i )
   {
      int64_t length;

      if( !enumLength( paritem( ctx, i ), &length ) )
      {
         ( void )errorRaise( ctx->result, 1068, paritem( ctx, i ), NULL );
         return;
      }

      count = IIF( length < count, length, count );
   }

   retnint( ctx, IIF( pcount( ctx ) > 0, count, 0 ) );
}

/* The position of the turn nTurn, from the end with DESCEND
   eachPos( xBase, nTurn, lDescend ) --> nPos */
void eachPos( CALL_CTX *ctx )
{
   int64_t length = 0;
   int64_t turn = parnint( ctx, 2 );

   enumLength( paritem( ctx, 1 ), &length );

   if( ARG_ISLOG( ctx, 3 ) && parl( ctx, 3 ) )
      retnint( ctx, length - turn + 1 );
   else
      retnint( ctx, turn );
}

/* The element at a position: the element of an array, the value of a hash, the character of a text
   eachGet( xBase, nPos ) --> xValue */
void eachGet( CALL_CTX *ctx )
{
   enumGet( paritem( ctx, 1 ), parnint( ctx, 2 ), ctx->result );
}

/* var:enumIndex( nNew ): the element gets the variable, the turn goes to position nNew and the variable
   takes its element, the loop goes on from there. The turn is shared by all variables of
   one FOR EACH.
   eachIndex( @xBase, @nPos, @nTurn, @xVar, nNew, lDescend ) --> nOldPos */
void eachIndex( CALL_CTX *ctx )
{
   ITEM *pos = ( ITEM * )ctx->args[1].value;
   ITEM *turn = ( ITEM * )ctx->args[2].value;
   ITEM *var = ( ITEM * )ctx->args[3].value;
   int64_t old = ItemGetNInt( pos );
   int64_t index = parnint( ctx, 5 );
   int64_t length = 0;

   enumPut( ctx, old, var );
   enumLength( paritem( ctx, 1 ), &length );
   ItemPutNInt( pos, index );
   ItemPutNInt( turn, IIF( parl( ctx, 6 ), length - index + 1, index ) );
   enumGet( paritem( ctx, 1 ), index, var );

   retnint( ctx, old );
}

/* The key at a position of a hash, NIL for an array or a text
   eachKey( xBase, nPos ) --> xKey */
void eachKey( CALL_CTX *ctx )
{
   const ITEM *key = hashKeyAt( paritem( ctx, 1 ), ( size_t )parnint( ctx, 2 ) );

   if( key != NULL )
      ItemReturn( ctx, key );
}

/* The value of the loop variable goes back into its element, as the variable stands for the element, a text
   changes only its own copy, which goes back to the variable after IN @cText
   eachPut( @xBase, nPos, xValue ) --> NIL */
void eachPut( CALL_CTX *ctx )
{
   enumPut( ctx, parnint( ctx, 2 ), paritem( ctx, 3 ) );
}

/* var:enumValue( xNew ): the variable takes xNew, which goes into the element at the end of the turn
   eachSwap( @xVar, xNew ) --> xOldValue */
void eachSwap( CALL_CTX *ctx )
{
   ITEM *var = ( ITEM * )ctx->args[0].value;

   ItemReturn( ctx, var );
   ItemCopy( var, paritem( ctx, 2 ) );
}
