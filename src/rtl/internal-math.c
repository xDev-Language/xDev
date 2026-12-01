/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: internal-math.c
 *
 */

#include "internal-private.h"
#include "operators.h"

#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "platform.h"
#if X_OS_WINDOWS
#include <windows.h>
#include <ntsecapi.h>
#else
#include <unistd.h>
#endif

/* The state of Random() and whether a seed has been set */
static uint64_t s_randomState;
static int s_randomSeeded;

/* ---------------------------------------------------------------------------------------------
   Math
   --------------------------------------------------------------------------------------------- */

/* Return a floating point result; a NaN or an infinity raises BASE/3105 named after the function */
void x_mathRetnd( X_CALL_CTX *ctx, double value, const char *operation )
{
   if( isfinite( value ) )
      x_retnd( ctx, value );
   else
      x_errorRaiseNamed( ctx->result, 3105, operation );
}

/* Rotate the low bits (1 to 64) of value left by count places; a negative count rotates right and
   the bits above the low bits keep their value */
uint64_t x_mathRotateLeft( uint64_t value, int bits, int64_t count )
{
   uint64_t mask = IIF( bits >= 64, UINT64_MAX, ( UINT64_C( 1 ) << bits ) - 1 );
   uint64_t low = value & mask;
   int shift = ( int )( ( count % bits + bits ) % bits );

   if( shift != 0 )
      low = ( ( low << shift ) | ( low >> ( bits - shift ) ) ) & mask;

   return ( value & ~mask ) | low;
}

/* Mirror the order of the low bits of value; the bits above them keep their value */
uint64_t x_mathMirror( uint64_t value, int bits )
{
   uint64_t mask = ( UINT64_C( 1 ) << bits ) - 1;
   uint64_t source = value & mask;
   uint64_t result = 0;
   int i;

   for( i = 0; i < bits; ++i )
   {
      result = ( result << 1 ) | ( source & 1 );
      source >>= 1;
   }

   return ( value & ~mask ) | result;
}

/* The number of characters of a number written without a format */
int x_mathDisplayLength( const X_ITEM *value )
{
   if( X_IS_UINT64( value ) )
      return snprintf( NULL, 0, "%llu", ( unsigned long long )value->u.unsignedInteger );

   if( X_IS_INTEGER( value ) )
      return snprintf( NULL, 0, "%lld", ( long long )value->u.integer );

   return snprintf( NULL, 0, "%.15g", value->u.dbl );
}

/* ---------------------------------------------------------------------------------------------
   Random numbers
   --------------------------------------------------------------------------------------------- */

/* Start the random numbers of Random() with a seed */
void x_randomSeed( uint64_t seed )
{
   s_randomState = seed;
   s_randomSeeded = 1;
}

/* A different seed for each run */
void x_randomSeedTime( void )
{
   struct timespec now;

   timespec_get( &now, TIME_UTC );
   x_randomSeed( ( uint64_t )now.tv_sec * 1000000000u + ( uint64_t )now.tv_nsec );
}

/* 64 random bits from the system; the time and an address when the system gives none */
uint64_t x_randomEntropy( void )
{
   uint64_t value = 0;
   struct timespec now;

#if X_OS_WINDOWS
   if( RtlGenRandom( &value, sizeof( value ) ) )
      return value;
#else
   if( getentropy( &value, sizeof( value ) ) == 0 )
      return value;
#endif

   timespec_get( &now, TIME_UTC );
   value = ( uint64_t )now.tv_sec * 1000000000u + ( uint64_t )now.tv_nsec;
   value ^= ( uint64_t )( uintptr_t )&now;
   value = ( value ^ ( value >> 30 ) ) * 0xBF58476D1CE4E5B9u;

   return value ^ ( value >> 31 );
}

/* SplitMix64 (Sebastiano Vigna): the state only adds a constant, the result mixes its bits */
static uint64_t s_randomNext( void )
{
   uint64_t value;

   if( !s_randomSeeded )
      x_randomSeedTime();

   value = s_randomState += 0x9E3779B97F4A7C15u;
   value = ( value ^ ( value >> 30 ) ) * 0xBF58476D1CE4E5B9u;
   value = ( value ^ ( value >> 27 ) ) * 0x94D049BB133111EBu;

   return value ^ ( value >> 31 );
}

/* [0, 1) with the 53 bits a double holds */
double x_randomDouble( void )
{
   return ( double )( s_randomNext() >> 11 ) * ( 1.0 / 9007199254740992.0 );
}

/* Min to max inclusive, the boundaries in either order */
int64_t x_randomInt( int64_t min, int64_t max )
{
   uint64_t span;

   if( max < min )
   {
      int64_t swap = min;

      min = max;
      max = swap;
   }

   span = ( uint64_t )max - ( uint64_t )min;
   if( span == UINT64_MAX )
      return ( int64_t )s_randomNext();

   return ( int64_t )( ( uint64_t )min + s_randomNext() % ( span + 1 ) );
}

/* ---------------------------------------------------------------------------------------------
   Bit and byte functions
   --------------------------------------------------------------------------------------------- */

/* A number argument of the bit and byte functions, or hex digits after leading spaces; 0 when it is neither */
static int s_ctNumber( X_CALL_CTX *ctx, int argument, int64_t *value )
{
   const char *text;
   size_t length, i = 0;
   uint64_t hex;

   if( X_ISNUM( ctx, argument ) )
   {
      *value = x_parnint( ctx, argument );
      return 1;
   }

   if( !X_ISCHAR( ctx, argument ) )
      return 0;

   text = x_parc( ctx, argument );
   length = x_parclen( ctx, argument );
   while( i < length && text[i] == ' ' )
      ++i;

   if( i == length || !isxdigit( ( unsigned char )text[i] ) || !x_hexNumber( text + i, length - i, &hex ) )
      return 0;

   *value = ( int64_t )hex;

   return 1;
}

/* SetBit() and ClearBit(): the bits at the positions 1 to 32 set or cleared; -1 for an invalid argument */
void x_numBit( X_CALL_CTX *ctx, int set )
{
   int64_t value, position;
   int i;

   if( !s_ctNumber( ctx, 1, &value ) )
   {
      x_retnint( ctx, -1 );
      return;
   }

   for( i = 2; i <= x_pcount( ctx ); ++i )
   {
      position = x_parnint( ctx, i );
      if( !X_ISNUM( ctx, i ) || position < 1 || position > 32 )
      {
         x_retnint( ctx, -1 );
         return;
      }

      if( set )
         value |= ( int64_t )1 << ( position - 1 );
      else
         value &= ~( ( int64_t )1 << ( position - 1 ) );
   }

   x_retnint( ctx, value );
}

/* NumHigh() and NumLow(): the high or low byte of a 16-bit value; -1 for an invalid argument */
void x_numByte( X_CALL_CTX *ctx, int high )
{
   int64_t value;

   if( s_ctNumber( ctx, 1, &value ) && value >= 0 && value <= 0xFFFF )
      x_retni( ctx, ( int )( ( value >> IIF( high, 8, 0 ) ) & 0xFF ) );
   else
      x_retni( ctx, -1 );
}

/* IsBit(): one bit of a signed or unsigned 32-bit value; nBitPos 1 is the lowest bit, .F. for an invalid argument */
void x_numIsBit( X_CALL_CTX *ctx )
{
   int64_t position = x_parnintdef( ctx, 2, 1 );
   int64_t value = 0;
   int valid = s_ctNumber( ctx, 1, &value ) && value >= INT32_MIN && value <= UINT32_MAX;

   if( !X_ISNIL( ctx, 2 ) && !X_ISNUM( ctx, 2 ) )
      valid = 0;

   x_retl( ctx, valid && position >= 1 && position <= 32 && ( ( value >> ( position - 1 ) ) & 1 ) );
}

/* NumAnd(), NumOr() and NumXor(): all arguments joined bit by bit; -1 for an invalid argument */
void x_numLogic( X_CALL_CTX *ctx, char operation )
{
   int64_t result, value;
   int i;

   if( !s_ctNumber( ctx, 1, &result ) )
   {
      x_retnint( ctx, -1 );
      return;
   }

   for( i = 2; i <= x_pcount( ctx ); ++i )
   {
      if( !s_ctNumber( ctx, i, &value ) )
      {
         x_retnint( ctx, -1 );
         return;
      }

      if( operation == '&' )
         result &= value;
      else if( operation == '|' )
         result |= value;
      else
         result ^= value;
   }

   x_retnint( ctx, result );
}

/* NumMirr() and NumMirrX(): the low bits of a value in reverse order; -1 for an invalid argument */
void x_numMirror( X_CALL_CTX *ctx, int argument, int bits, int64_t maximum )
{
   int64_t value;

   if( s_ctNumber( ctx, argument, &value ) && value >= 0 && value <= maximum && bits >= 1 && bits <= 32 )
      x_retnint( ctx, ( int64_t )x_mathMirror( ( uint64_t )value, bits ) );
   else
      x_retnint( ctx, -1 );
}

/* NumNot(): the complement of a 16-bit value; -1 for an invalid argument */
void x_numNot( X_CALL_CTX *ctx )
{
   int64_t value;

   if( s_ctNumber( ctx, 1, &value ) )
      x_retnint( ctx, ~value & 0xFFFF );
   else
      x_retnint( ctx, -1 );
}

/* NumRol(): a 16-bit value, or only its low byte, rotated to the left; -1 for an invalid argument */
void x_numRol( X_CALL_CTX *ctx )
{
   int bits = IIF( x_parl( ctx, 3 ), 8, 16 );
   int64_t mask = ( ( int64_t )1 << bits ) - 1;
   int64_t value, shift, part;
   int valid = s_ctNumber( ctx, 1, &value ) && s_ctNumber( ctx, 2, &shift );

   if( !valid || value < 0 || value > 0xFFFF || shift < 0 || shift > 0xFFFF )
   {
      x_retnint( ctx, -1 );
      return;
   }

   shift %= bits;
   part = value & mask;
   part = ( ( part << shift ) | ( part >> ( bits - shift ) ) ) & mask;

   x_retnint( ctx, ( value & ~mask & 0xFFFF ) | part );
}

/* IntNeg(): an unsigned 16-bit or 32-bit value as a signed one; 0 for an invalid argument or one out of range */
void x_numSigned( X_CALL_CTX *ctx )
{
   int bit32 = x_parl( ctx, 2 );
   int64_t maximum = IIF( bit32, ( int64_t )UINT32_MAX, 0xFFFF );
   int64_t value;

   if( !s_ctNumber( ctx, 1, &value ) || value < 0 || value > maximum )
      x_retnint( ctx, 0 );
   else if( bit32 )
      x_retnint( ctx, ( int32_t )( uint32_t )value );
   else
      x_retnint( ctx, ( int16_t )( uint16_t )value );
}

/* IntPos(): a signed 16-bit or 32-bit value as an unsigned one; 0 for an invalid argument */
void x_numUnsigned( X_CALL_CTX *ctx )
{
   int64_t value;

   if( !s_ctNumber( ctx, 1, &value ) )
      x_retnint( ctx, 0 );
   else if( x_parl( ctx, 2 ) )
      x_retnint( ctx, ( uint32_t )value );
   else
      x_retnint( ctx, ( uint16_t )value );
}

/* ---------------------------------------------------------------------------------------------
   Numeric functions of the API
   --------------------------------------------------------------------------------------------- */

/* Abs(): the absolute value; an UINT64 stays unchanged and Abs() of the lowest INT64 is a floating point
   number, as an integer that overflows */
void x_mathAbs( X_CALL_CTX *ctx )
{
   if( X_IS_UINT64( x_paritem( ctx, 1 ) ) )
      x_itemCopy( ctx->result, x_paritem( ctx, 1 ) );
   else if( X_IS_DOUBLE( x_paritem( ctx, 1 ) ) )
      x_retnd( ctx, fabs( x_parnd( ctx, 1 ) ) );
   else
   {
      int64_t value = x_parnint( ctx, 1 );

      if( value == INT64_MIN )
         x_retnd( ctx, 0x1p63 );
      else
         x_retnint( ctx, IIF( value < 0, -value, value ) );
   }
}

/* BitShift(): the bits shifted left by a positive count or right by a negative one, filling with 0 */
void x_mathBitShift( X_CALL_CTX *ctx )
{
   uint64_t value = ( uint64_t )x_parnint( ctx, 1 );
   int64_t shift = x_parnint( ctx, 2 );

   if( shift >= 64 || shift <= -64 )
      x_retnint( ctx, 0 );
   else if( shift >= 0 )
      x_retnint( ctx, ( int64_t )( value << shift ) );
   else
      x_retnint( ctx, ( int64_t )( value >> -shift ) );
}

/* Int(): the integer part of a number; a whole part outside INT64 stays a floating point number */
void x_mathInt( X_CALL_CTX *ctx )
{
   if( X_IS_DOUBLE( x_paritem( ctx, 1 ) ) )
   {
      double whole = trunc( x_parnd( ctx, 1 ) );

      if( whole >= -0x1p63 && whole < 0x1p63 )
         x_retnint( ctx, ( int64_t )whole );
      else
         x_retnd( ctx, whole );
   }
   else
      x_itemCopy( ctx->result, x_paritem( ctx, 1 ) );
}

/* Max(): the larger of two numbers or dates; integers are compared exactly */
void x_mathMax( X_CALL_CTX *ctx )
{
   const X_ITEM *item1 = x_paritem( ctx, 1 );
   const X_ITEM *item2 = x_paritem( ctx, 2 );
   X_ITEM comparison __attribute__( ( cleanup( x_itemClear ) ) ) = X_ITEM_NIL_INIT;

   x_itemGe( ctx, &comparison, item1, item2 );
   x_itemCopy( ctx->result, IIF( comparison.u.logical, item1, item2 ) );
}

/* Min(): the smaller of two numbers or dates; integers are compared exactly */
void x_mathMin( X_CALL_CTX *ctx )
{
   const X_ITEM *item1 = x_paritem( ctx, 1 );
   const X_ITEM *item2 = x_paritem( ctx, 2 );
   X_ITEM comparison __attribute__( ( cleanup( x_itemClear ) ) ) = X_ITEM_NIL_INIT;

   x_itemLe( ctx, &comparison, item1, item2 );
   x_itemCopy( ctx->result, IIF( comparison.u.logical, item1, item2 ) );
}

/* Mod(): the dBASE III PLUS modulus; the result has the sign of the divisor */
void x_mathMod( X_CALL_CTX *ctx )
{
   X_ITEM *result;

   result = ctx->result;

   if( x_parnd( ctx, 2 ) == 0.0 )
   {
      if( x_errorRaise( result, 1341, x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) ) )
         x_itemReturn( ctx, x_paritem( ctx, 1 ) );
      return;
   }

   x_itemMod( ctx, result, x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) );

   if( X_IS_UINT64( result ) )
   {
      const X_ITEM *divisor = x_paritem( ctx, 2 );

      if( divisor->type == X_IT_INTEGER && divisor->u.integer < 0 && result->u.unsignedInteger != 0 )
         x_retnint( ctx, ( int64_t )result->u.unsignedInteger + divisor->u.integer );
   }
   else if( X_IS_DOUBLE( result ) )
   {
      if( result->u.dbl != 0.0 && ( result->u.dbl < 0.0 ) != ( x_parnd( ctx, 2 ) < 0.0 ) )
         result->u.dbl += x_parnd( ctx, 2 );
   }
   else if( result->u.integer != 0 && ( result->u.integer < 0 ) != ( x_parnint( ctx, 2 ) < 0 ) )
      result->u.integer += x_parnint( ctx, 2 );
}

/* RandomInt(): a random integer from nMinLimit to nMaxLimit; from 1 with one limit, 0 or 1 without them */
void x_mathRandomInt( X_CALL_CTX *ctx )
{
   if( X_ISNUM( ctx, 2 ) )
      x_retnint( ctx, x_randomInt( x_parnint( ctx, 1 ), x_parnint( ctx, 2 ) ) );
   else if( X_ISNUM( ctx, 1 ) )
      x_retnint( ctx, x_randomInt( 1, x_parnint( ctx, 1 ) ) );
   else
      x_retnint( ctx, x_randomInt( 0, 1 ) );
}

/* Round(): a number rounded to a number of decimals; half away from zero */
void x_mathRound( X_CALL_CTX *ctx )
{
   if( X_IS_UINT64( x_paritem( ctx, 1 ) ) )
   {
      uint64_t value = x_paruint64( ctx, 1 ), divisor = 1, rounded;
      int decimals = x_parni( ctx, 2 );

      if( decimals >= 0 )
      {
         x_retuint64( ctx, value );
         return;
      }

      if( decimals < -19 )
      {
         x_retuint64( ctx, 0 );
         return;
      }

      for( int i = 0; i > decimals; --i )
         divisor *= 10;

      uint64_t quotient = value / divisor + ( value % divisor >= divisor / 2 );

      if( __builtin_mul_overflow( quotient, divisor, &rounded ) )
         x_errorRaiseNamed( ctx->result, 3106, "ROUND UINT64" );
      else
         x_retuint64( ctx, rounded );
      return;
   }

   double value = x_parnd( ctx, 1 );
   double scale = pow( 10.0, ( double )x_parni( ctx, 2 ) );
   double scaled = value * scale;

   scaled = IIF( scaled >= 0.0, floor( scaled + 0.5 ), ceil( scaled - 0.5 ) );

   x_retnd( ctx, scaled / scale );
}

/* Str(): a number as text, with or without a length and decimals */
void x_mathStr( X_CALL_CTX *ctx )
{
   if( X_IS_UINT64( x_paritem( ctx, 1 ) ) )
   {
      char digits[32];
      int size = snprintf( digits, sizeof( digits ), "%llu", ( unsigned long long )x_paruint64( ctx, 1 ) );
      int length = IIF( size < 10, 10, size );
      int decimals = IIF( x_pcount( ctx ) < 3, 0, x_parni( ctx, 3 ) );

      if( x_pcount( ctx ) >= 2 )
         length = x_parni( ctx, 2 );

      length = IIF( length < 0, 0, length );
      decimals = IIF( decimals < 0, 0, decimals );
      int64_t needed = ( int64_t )size + IIF( decimals, ( int64_t )decimals + 1, 0 );
      char *buffer = ( char * )x_xgrab( ( size_t )length + 1 );

      if( needed > length )
         memset( buffer, '*', ( size_t )length );
      else
      {
         size_t padding = ( size_t )( length - needed );

         memset( buffer, ' ', padding );
         memcpy( buffer + padding, digits, ( size_t )size );
         if( decimals )
         {
            buffer[padding + size] = '.';
            memset( buffer + padding + size + 1, '0', ( size_t )decimals );
         }
      }

      buffer[length] = '\0';
      x_retclen_buffer( ctx, buffer, ( size_t )length );
      return;
   }

   double value = x_parnd( ctx, 1 );

   /*
    * Str( n ) without a length: an integer in full, any other number as C prints
    * it with 15 significant digits ( 3.1400 -> "3.14", 0.1 + 0.2 -> "0.3",
    * 1.5e30 -> "1.5e+30", 0.00001 -> "1e-05" ), right-aligned to 10 columns.
    * A longer number widens the field instead of turning into asterisks.
    */
   if( x_pcount( ctx ) < 2 )
   {
      const X_ITEM *integer = x_param( ctx, 1, X_IT_INTEGER );
      char text[32];
      int textLen;

      if( integer )
         textLen = snprintf( text, sizeof( text ), "%lld", ( long long )integer->u.integer );
      else
         textLen = snprintf( text, sizeof( text ), "%.15g", value );

      int width = IIF( textLen < 10, 10, textLen );
      char *buffer = ( char * )x_xgrab( ( size_t )width + 1 );

      snprintf( buffer, ( size_t )width + 1, "%*s", width, text );
      x_retclen_buffer( ctx, buffer, ( size_t )width );
      return;
   }

   int length = x_parni( ctx, 2 );
   int decimals = IIF( x_pcount( ctx ) >= 3, x_parni( ctx, 3 ), 0 );

   if( length < 0 )
      length = 0;

   if( decimals < 0 )
      decimals = 0;

   int needed = snprintf( NULL, 0, "%.*f", decimals, value );

   if( needed < 0 )
      needed = 0;

   char *buffer = ( char * )x_xgrab( ( size_t )length + 1 );

   if( needed <= length )
      snprintf( buffer, ( size_t )length + 1, "%*.*f", length, decimals, value );
   else
   {
      /* When the integer part itself does not fit, use the most precise
         scientific notation that fits ( Str( 1.5e30, 10 ) -> "   1.5e+30" ).
         Asterisks remain when even that does not fit, or when only the
         decimals overflow ( Str( 1.23, 3, 2 ) -> "***" ). */
      int digits = 0;

      if( snprintf( NULL, 0, "%.0f", value ) > length )
      {
         for( digits = 15; digits > 0 && snprintf( NULL, 0, "%.*g", digits, value ) > length; --digits )
            ;
      }

      if( digits > 0 )
         snprintf( buffer, ( size_t )length + 1, "%*.*g", length, digits, value );
      else
         memset( buffer, '*', ( size_t )length );
   }

   buffer[length] = '\0';

   x_retclen_buffer( ctx, buffer, ( size_t )length );
}

/* StrZero(): the text of Str() with zeros for its leading spaces */
void x_mathStrZero( X_CALL_CTX *ctx )
{
   const char *text;
   char *buffer;
   size_t length, i;
   int negative = 0;

   /* The text of Str(), its leading spaces become zeros and a minus goes to the front: StrZero( -5, 4 ) is "-005" */
   x_mathStr( ctx );
   if( !X_IS_STRING( ctx->result ) )
      return;

   text = x_itemGetCPtr( ctx->result );
   length = x_itemGetCLen( ctx->result );
   buffer = ( char * )x_xgrab( length + 1 );
   memcpy( buffer, text, length + 1 );
   for( i = 0; i < length && ( buffer[i] == ' ' || buffer[i] == '-' ); ++i )
   {
      negative |= buffer[i] == '-';
      buffer[i] = '0';
   }

   if( negative && length > 0 )
      buffer[0] = '-';

   x_retclen_buffer( ctx, buffer, length );
}

/* Val(): the number at the beginning of a string */
void x_mathVal( X_CALL_CTX *ctx )
{
   /* Only [spaces][sign]digits[.digits] is a number; strtod() alone would also
      accept "nan", "inf", "0x10" and exponents. */
   const char *text = x_parc( ctx, 1 );
   size_t start = 0;
   size_t end;
   char *number;

   while( text[start] == ' ' )
      ++start;

   end = start;
   if( text[end] == '+' || text[end] == '-' )
      ++end;

   while( isdigit( ( unsigned char )text[end] ) )
      ++end;

   if( text[end] == '.' )
   {
      ++end;
      while( isdigit( ( unsigned char )text[end] ) )
         ++end;
   }

   number = ( char * )x_xgrab( end - start + 1 );
   memcpy( number, text + start, end - start );
   number[end - start] = '\0';
   x_retnd( ctx, strtod( number, NULL ) );
   x_xfree( number );
}
