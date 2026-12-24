/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: operators.c
 *
 */

#include "private.h"
#include "classes.h"

#include "operators.h"
#include "statements.h"

#include <math.h>
#include <string.h>

/* ---------------------------------------------------------------------------------------------
   Helpers
   --------------------------------------------------------------------------------------------- */

/* An operator overloaded by the class of object, *handled is 0 when the class has none */
static int objectOperator( CALL_CTX *ctx, ITEM *result, const ITEM *object, const ITEM *argument,
                           OO_OPERATOR operation, int *handled )
{
   if( IS_OBJECT( object ) && objHasOperator( object, operation ) )
   {
      *handled = 1;
      return objOperatorCall( ctx, operation, result, ( ITEM * )object, argument, NULL );
   }

   *handled = 0;

   return 0;
}

static int isNumber( const ITEM *value )
{
   return IS_NUMERIC( value );
}

static double asDouble( const ITEM *value )
{
   return ItemAsDouble( value );
}

static int64_t asDays( const ITEM *value )
{
   return ItemAsInt64( value );
}

/* An integer of either sign in 128 bits */
static __int128 asWide( const ITEM *value )
{
   if( IS_UINT64( value ) )
      return ( __int128 )value->u.unsignedInteger;

   return ( __int128 )value->u.integer;
}

/* An integer result, or a floating point one when integer is 0 */
static void numberResult( ITEM *result, int integer, int64_t integerValue, double doubleValue )
{
   ItemClear( result );

   if( integer )
   {
      result->type = IT_INTEGER;
      result->u.integer = integerValue;
   }
   else
   {
      result->type = IT_DOUBLE;
      result->u.dbl = doubleValue;
   }
}

/* A date result */
static void dateResult( ITEM *result, int64_t julian )
{
   ItemClear( result );

   result->type = IT_DATE;
   result->u.integer = julian;
}

/* ---------------------------------------------------------------------------------------------
   Arithmetic
   --------------------------------------------------------------------------------------------- */

/* The error of an arithmetic operator with an argument that is not a number */
static int numbersErrorCode( char op )
{
   switch( op )
   {
   case '+':
      return 1081;

   case '-':
      return 1082;

   case '*':
      return 1083;

   case '/':
      return 1084;

   case '%':
      return 1085;
   }

   return 1088;
}

/* +, -, * and % with UINT64: the result must fit into UINT64 */
static int numbersUInt64( ITEM *result, const ITEM *left, const ITEM *right, char op )
{
   __int128 leftWide = asWide( left );
   __int128 rightWide = asWide( right );
   __int128 wide = 0;
   int overflow = 0;

   switch( op )
   {
   case '+':
      wide = leftWide + rightWide;
      break;

   case '-':
      wide = leftWide - rightWide;
      break;

   case '*':
      overflow = __builtin_mul_overflow( leftWide, rightWide, &wide );
      break;

   case '%':
      wide = leftWide % rightWide;
      break;
   }

   if( overflow || wide < 0 || wide > ( __int128 )UINT64_MAX )
      return errorRaiseNamed( result, 3106, "UINT64 arithmetic" );

   ItemReplace( result, ( ITEM ){ IT_UINT64, { .unsignedInteger = ( uint64_t )wide } } );

   return 1;
}

/* +, -, *, /, % and ^ of two numbers, integers stay integers until they overflow */
static int numbers( ITEM *result, const ITEM *left, const ITEM *right, char op )
{
   int integers;
   int64_t value = 0;
   double leftDouble, rightDouble;

   if( !isNumber( left ) || !isNumber( right ) )
      return errorRaise( result, numbersErrorCode( op ), left, right );

   leftDouble = asDouble( left );
   rightDouble = asDouble( right );

   if( ( op == '/' || op == '%' ) && rightDouble == 0.0 )
      return errorRaise( result, IIF( op == '/', 1340, 1341 ), left, right );

   if( IS_INTEGER( left ) && IS_INTEGER( right ) && ( IS_UINT64( left ) || IS_UINT64( right ) ) && op != '/' && op != '^' )
      return numbersUInt64( result, left, right, op );

   integers = left->type == IT_INTEGER && right->type == IT_INTEGER;

   switch( op )
   {
   case '+':
      if( integers )
         integers = !__builtin_add_overflow( left->u.integer, right->u.integer, &value );

      numberResult( result, integers, value, leftDouble + rightDouble );
      break;

   case '-':
      if( integers )
         integers = !__builtin_sub_overflow( left->u.integer, right->u.integer, &value );

      numberResult( result, integers, value, leftDouble - rightDouble );
      break;

   case '*':
      if( integers )
         integers = !__builtin_mul_overflow( left->u.integer, right->u.integer, &value );

      numberResult( result, integers, value, leftDouble * rightDouble );
      break;

   case '/':
      numberResult( result, 0, 0, leftDouble / rightDouble );
      break;

   case '%':
      if( integers && left->u.integer == INT64_MIN && right->u.integer == -1 )
         numberResult( result, 1, 0, 0.0 );
      else if( integers )
         numberResult( result, 1, left->u.integer % right->u.integer, 0.0 );
      else
         numberResult( result, 0, 0, fmod( leftDouble, rightDouble ) );
      break;

   case '^':
      numberResult( result, 0, 0, pow( leftDouble, rightDouble ) );
      break;
   }

   return 1;
}

/* ++ and -- */
static int updateNumber( ITEM *result, const ITEM *value, int increment )
{
   double step = IIF( increment, 1.0, -1.0 );
   int64_t integer;
   int overflow;

   if( !isNumber( value ) )
      return errorRaise( result, IIF( increment, 1086, 1087 ), value, NULL );

   if( IS_UINT64( value ) )
   {
      uint64_t number;

      if( increment )
         overflow = __builtin_add_overflow( value->u.unsignedInteger, UINT64_C( 1 ), &number );
      else
         overflow = __builtin_sub_overflow( value->u.unsignedInteger, UINT64_C( 1 ), &number );

      if( overflow )
         return errorRaiseNamed( result, 3106, "UINT64 update" );

      ItemReplace( result, ( ITEM ){ IT_UINT64, { .unsignedInteger = number } } );
      return 1;
   }

   if( value->type == IT_INTEGER )
   {
      if( increment )
         overflow = __builtin_add_overflow( value->u.integer, ( int64_t )1, &integer );
      else
         overflow = __builtin_sub_overflow( value->u.integer, ( int64_t )1, &integer );

      numberResult( result, !overflow, integer, ( double )value->u.integer + step );
   }
   else
      numberResult( result, 0, 0, value->u.dbl + step );

   return 1;
}

/* Date arithmetic: date + days, days + date, date - days give a date, date - date gives days */
static int dates( ITEM *result, const ITEM *left, const ITEM *right, char op, int *handled )
{
   int64_t julian;
   int overflow;

   *handled = 1;

   if( left->type == IT_DATE && isNumber( right ) && op == '+' )
      overflow = __builtin_add_overflow( left->u.integer, asDays( right ), &julian );
   else if( left->type == IT_DATE && isNumber( right ) )
      overflow = __builtin_sub_overflow( left->u.integer, asDays( right ), &julian );
   else if( op == '+' && isNumber( left ) && right->type == IT_DATE )
      overflow = __builtin_add_overflow( asDays( left ), right->u.integer, &julian );
   else if( op == '-' && left->type == IT_DATE && right->type == IT_DATE )
   {
      numberResult( result, 1, left->u.integer - right->u.integer, 0.0 );
      return 1;
   }
   else
   {
      *handled = 0;
      return 1;
   }

   /* A date runs from the Julian day 0 to 31.12.9999: the date functions cannot decode the others */
   if( overflow || julian < 0 || julian > dateEncode( 9999, 12, 31 ) )
      return errorRaise( result, numbersErrorCode( op ), left, right );

   dateResult( result, julian );

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Comparison
   --------------------------------------------------------------------------------------------- */

/* UINT64 against a double: -1, 0 or 1 from the side of the UINT64 */
static int compareUInt64Double( uint64_t integer, double real )
{
   uint64_t whole;

   if( real < 0.0 )
      return 1;

   if( real >= 0x1p64 )
      return -1;

   whole = ( uint64_t )real;
   if( integer < whole )
      return -1;

   if( integer > whole )
      return 1;

   if( real > trunc( real ) )
      return -1;

   return 0;
}

/* Compare two values: *cmp is -1, 0 or 1, 0 when they cannot be compared */
static int compare( const ITEM *left, const ITEM *right, int *cmp, int forceExact )
{
   int bothIntegers = left->type == IT_INTEGER && right->type == IT_INTEGER;
   int bothDates = left->type == IT_DATE && right->type == IT_DATE;
   int unsignedLeft = IS_UINT64( left ) && right->type == IT_DOUBLE;
   int unsignedRight = left->type == IT_DOUBLE && IS_UINT64( right );

   if( IS_INTEGER( left ) && IS_INTEGER( right ) )
   {
      __int128 leftWide = asWide( left );
      __int128 rightWide = asWide( right );

      if( leftWide < rightWide )
         *cmp = -1;
      else if( leftWide > rightWide )
         *cmp = 1;
      else
         *cmp = 0;

      return 1;
   }

   if( unsignedLeft || unsignedRight )
   {
      uint64_t integer = IIF( IS_UINT64( left ), left->u.unsignedInteger, right->u.unsignedInteger );
      double real = IIF( IS_UINT64( left ), right->u.dbl, left->u.dbl );

      if( isnan( real ) )
         *cmp = 1;
      else
      {
         *cmp = compareUInt64Double( integer, real );
         if( !IS_UINT64( left ) )
            *cmp = -*cmp;
      }

      return 1;
   }

   /* A date holds its Julian day number in u.integer, so dates compare like integers */
   if( bothIntegers || bothDates )
   {
      if( left->u.integer < right->u.integer )
         *cmp = -1;
      else if( left->u.integer > right->u.integer )
         *cmp = 1;
      else
         *cmp = 0;

      return 1;
   }

   if( isNumber( left ) && isNumber( right ) )
   {
      double leftDouble = asDouble( left );
      double rightDouble = asDouble( right );

      /* NaN equals nothing, not even 0 */
      if( leftDouble < rightDouble )
         *cmp = -1;
      else if( leftDouble > rightDouble || isnan( leftDouble ) || isnan( rightDouble ) )
         *cmp = 1;
      else
         *cmp = 0;

      return 1;
   }

   if( left->type == IT_STRING && right->type == IT_STRING )
   {
      const char *leftText = left->u.string.data;
      const char *rightText = right->u.string.data;
      size_t leftLength = left->u.string.len;
      size_t rightLength = right->u.string.len;
      size_t length;
      int exact = forceExact || getExact();

      if( exact && !forceExact )
      {
         while( leftLength > rightLength && leftText[leftLength - 1] == ' ' )
            --leftLength;

         while( rightLength > leftLength && rightText[rightLength - 1] == ' ' )
            --rightLength;
      }

      length = IIF( leftLength < rightLength, leftLength, rightLength );
      *cmp = memcmp( leftText, rightText, length );

      if( *cmp == 0 && leftLength < rightLength )
         *cmp = -1;
      else if( *cmp == 0 && exact && leftLength > rightLength )
         *cmp = 1;

      return 1;
   }

   if( left->type == IT_LOGICAL && right->type == IT_LOGICAL )
   {
      *cmp = left->u.logical - right->u.logical;
      return 1;
   }

   return 0;
}

/* <, <=, > and >=: op is '<', 'l', '>' or 'g' */
static int relation( ITEM *result, const ITEM *left, const ITEM *right, char op )
{
   int cmp;
   int code;
   int truth;

   switch( op )
   {
   case '<':
      code = 1073;
      break;

   case 'l':
      code = 1074;
      break;

   case '>':
      code = 1075;
      break;

   default:
      code = 1076;
      break;
   }

   if( !compare( left, right, &cmp, 0 ) )
      return errorRaise( result, code, left, right );

   switch( op )
   {
   case '<':
      truth = cmp < 0;
      break;

   case 'l':
      truth = cmp <= 0;
      break;

   case '>':
      truth = cmp > 0;
      break;

   default:
      truth = cmp >= 0;
      break;
   }

   ItemClear( result );
   result->type = IT_LOGICAL;
   result->u.logical = truth;

   return 1;
}

/* ==, = and != by the error code: 1070 exactly equal, 1071 equal, 1072 not equal */
static int equality( ITEM *result, const ITEM *left, const ITEM *right, int code )
{
   int cmp, equal;

   if( left->type == IT_NIL || right->type == IT_NIL )
      equal = left->type == IT_NIL && right->type == IT_NIL;
   else if( left->type == IT_ARRAY && right->type == IT_ARRAY && code == 1070 )
      equal = left->u.array == right->u.array;
   else if( IS_POINTER( left ) && IS_POINTER( right ) )
      equal = left->u.pointer == right->u.pointer;
   else
   {
      if( !compare( left, right, &cmp, code == 1070 ) )
         return errorRaise( result, code, left, right );

      equal = cmp == 0;
   }

   ItemClear( result );
   result->type = IT_LOGICAL;
   result->u.logical = IIF( code == 1072, !equal, equal );

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Operators
   --------------------------------------------------------------------------------------------- */

/* left $ right */
int ItemContains( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_INSTRING, &handled );
   int found;

   if( handled )
      return status;

   if( left->type != IT_STRING || right->type != IT_STRING )
      return errorRaise( result, 1089, left, right );

   found = left->u.string.len == 0;
   if( !found )
      found = strAt( left->u.string.data, left->u.string.len, right->u.string.data, right->u.string.len ) != 0;

   ItemClear( result );
   result->type = IT_LOGICAL;
   result->u.logical = found;

   return 1;
}

/* left % right */
int ItemMod( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_MOD, &handled );

   if( handled )
      return status;

   return numbers( result, left, right, '%' );
}

/* left * right */
int ItemMul( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_MULT, &handled );

   if( handled )
      return status;

   return numbers( result, left, right, '*' );
}

/* left ^ right */
int ItemPow( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_POWER, &handled );

   if( handled )
      return status;

   return numbers( result, left, right, '^' );
}

/* left + right: numbers, strings joined, or a date and days */
int ItemAdd( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_PLUS, &handled );

   if( handled )
      return status;

   if( left->type == IT_STRING && right->type == IT_STRING )
   {
      size_t leftLength = left->u.string.len;
      size_t rightLength = right->u.string.len;
      char *text = ( char * )xgrab( leftLength + rightLength + 1 );

      memcpy( text, left->u.string.data, leftLength );
      memcpy( text + leftLength, right->u.string.data, rightLength );
      text[leftLength + rightLength] = '\0';

      ItemPutStringBuffer( result, text, leftLength + rightLength );

      return 1;
   }

   status = dates( result, left, right, '+', &handled );
   if( handled )
      return status;

   return numbers( result, left, right, '+' );
}

/* target += right, where left is the value of target taken before right was evaluated. When target still
   holds that string and owns it alone, right is appended in place, otherwise target := left + right. */
int ItemAddAssign( CALL_CTX *ctx, ITEM *result, ITEM *target, ITEM *left, const ITEM *right )
{
   int strings = target->type == IT_STRING && left->type == IT_STRING && right->type == IT_STRING;
   int status;

   if( strings && target->u.string.data == left->u.string.data && right->u.string.data != left->u.string.data )
   {
      ItemClear( left );
      if( stringAppend( &target->u.string, right->u.string.data, right->u.string.len ) )
      {
         ItemCopy( result, target );
         return 1;
      }

      ItemCopy( left, target );
   }

   status = ItemAdd( ctx, result, left, right );
   ItemCopy( target, result );

   return status;
}

/* ItemAddAssign() for a typed STRING variable, snapshot and left both hold the value of target
   taken before right was evaluated. A result that is not a string leaves target unchanged. */
int stringAddAssign( CALL_CTX *ctx, ITEM *result, ITEM_TEXT *target, ITEM *snapshot, ITEM *left,
                     const ITEM *right )
{
   ITEM view = { IT_STRING, { 0 } };
   int strings = left->type == IT_STRING && right->type == IT_STRING;
   int status;

   if( strings && target->data == left->u.string.data && right->u.string.data != left->u.string.data )
   {
      ItemClear( snapshot );
      ItemClear( left );
      if( stringAppend( target, right->u.string.data, right->u.string.len ) )
      {
         view.u.string = *target;
         ItemCopy( result, &view );
         return 1;
      }

      view.u.string = *target;
      ItemCopy( left, &view );
   }

   status = ItemAdd( ctx, result, left, right );
   if( result->type == IT_STRING )
   {
      xrelease( target->data );
      target->data = ( char * )xretain( result->u.string.data );
      target->len = result->u.string.len;
   }

   return status;
}

/* value + 1 */
int ItemInc( CALL_CTX *ctx, ITEM *result, const ITEM *value )
{
   int handled;
   int status = objectOperator( ctx, result, value, NULL, OO_OP_INC, &handled );

   if( handled )
      return status;

   return updateNumber( result, value, 1 );
}

/* left - right: numbers, strings joined with the trailing spaces of left moved to the end, or dates */
int ItemSub( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_MINUS, &handled );

   if( handled )
      return status;

   if( left->type == IT_STRING && right->type == IT_STRING )
   {
      const char *leftText = left->u.string.data;
      size_t leftLength = left->u.string.len;
      size_t rightLength = right->u.string.len;
      size_t trimmed = leftLength;
      size_t spaces;
      char *text;

      while( trimmed > 0 && leftText[trimmed - 1] == ' ' )
         --trimmed;

      spaces = leftLength - trimmed;
      text = ( char * )xgrab( leftLength + rightLength + 1 );

      memcpy( text, leftText, trimmed );
      memcpy( text + trimmed, right->u.string.data, rightLength );
      memset( text + trimmed + rightLength, ' ', spaces );
      text[leftLength + rightLength] = '\0';

      ItemPutStringBuffer( result, text, leftLength + rightLength );

      return 1;
   }

   status = dates( result, left, right, '-', &handled );
   if( handled )
      return status;

   return numbers( result, left, right, '-' );
}

/* -value */
int ItemNeg( CALL_CTX *ctx, ITEM *result, const ITEM *value )
{
   int integer;
   int handled;
   int status = objectOperator( ctx, result, value, NULL, OO_OP_MINUS, &handled );

   if( handled )
      return status;

   if( !isNumber( value ) )
      return errorRaise( result, 1080, value, NULL );

   if( IS_UINT64( value ) )
   {
      if( value->u.unsignedInteger != 0 )
         return errorRaiseNamed( result, 3106, "UINT64 negation" );

      ItemCopy( result, value );
      return 1;
   }

   integer = value->type == IT_INTEGER && value->u.integer != INT64_MIN;
   numberResult( result, integer, IIF( integer, -value->u.integer, 0 ), -asDouble( value ) );

   return 1;
}

/* value - 1 */
int ItemDec( CALL_CTX *ctx, ITEM *result, const ITEM *value )
{
   int handled;
   int status = objectOperator( ctx, result, value, NULL, OO_OP_DEC, &handled );

   if( handled )
      return status;

   return updateNumber( result, value, 0 );
}

/* .NOT. value */
int ItemNot( CALL_CTX *ctx, ITEM *result, const ITEM *value )
{
   int handled;
   int status = objectOperator( ctx, result, value, NULL, OO_OP_NOT, &handled );

   if( handled )
      return status;

   if( value->type != IT_LOGICAL )
      return errorRaise( result, 1077, value, NULL );

   ItemClear( result );
   result->type = IT_LOGICAL;
   result->u.logical = !value->u.logical;

   return 1;
}

/* left / right */
int ItemDiv( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_DIVIDE, &handled );

   if( handled )
      return status;

   return numbers( result, left, right, '/' );
}

/* left < right */
int ItemLt( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_LESS, &handled );

   if( handled )
      return status;

   return relation( result, left, right, '<' );
}

/* left <= right */
int ItemLe( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_LESSEQUAL, &handled );

   if( handled )
      return status;

   return relation( result, left, right, 'l' );
}

/* left != right */
int ItemNe( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_NOTEQUAL, &handled );

   if( handled )
      return status;

   return equality( result, left, right, 1072 );
}

/* left = right */
int ItemEqS( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_EQUAL, &handled );

   if( handled )
      return status;

   return equality( result, left, right, 1071 );
}

/* left == right */
int ItemEq( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_EXACTEQUAL, &handled );

   if( handled )
      return status;

   return equality( result, left, right, 1070 );
}

/* left > right */
int ItemGt( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_GREATER, &handled );

   if( handled )
      return status;

   return relation( result, left, right, '>' );
}

/* left >= right */
int ItemGe( CALL_CTX *ctx, ITEM *result, const ITEM *left, const ITEM *right )
{
   int handled;
   int status = objectOperator( ctx, result, left, right, OO_OP_GREATEREQUAL, &handled );

   if( handled )
      return status;

   return relation( result, left, right, 'g' );
}
