/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: math.c
 *
 */

#include "private.h"
#include "operators.h"

#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "platform.h"
#if OS_WINDOWS
#include <windows.h>
#include <ntsecapi.h>
#else
#include <unistd.h>
#endif

/* The state of Random() and whether a seed has been set */
static uint64_t randomState;
static int randomSeeded;

/* ---------------------------------------------------------------------------------------------
   Math
   --------------------------------------------------------------------------------------------- */

/* Return a floating point result, a NaN or an infinity raises BASE/3105 named after the function */
void mathRetnd( CALL_CTX *ctx, double value, const char *operation )
{
   if( isfinite( value ) )
      retnd( ctx, value );
   else
      errorRaiseNamed( ctx->result, 3105, operation );
}

/* Rotate the low bits (1 to 64) of value left by count places, a negative count rotates right and
   the bits above the low bits keep their value */
uint64_t mathRotateLeft( uint64_t value, int bits, int64_t count )
{
   uint64_t mask = IIF( bits >= 64, UINT64_MAX, ( UINT64_C( 1 ) << bits ) - 1 );
   uint64_t low = value & mask;
   int shift = ( int )( ( count % bits + bits ) % bits );

   if( shift != 0 )
      low = ( ( low << shift ) | ( low >> ( bits - shift ) ) ) & mask;

   return ( value & ~mask ) | low;
}

/* Mirror the order of the low bits of value, the bits above them keep their value */
uint64_t mathMirror( uint64_t value, int bits )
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

/* A number rounded to decimals places, a half goes away from zero */
double mathRoundTo( double value, int decimals )
{
   double scale = pow( 10.0, IIF( decimals < 0, -( double )decimals, ( double )decimals ) );
   double scaled = IIF( decimals < 0, value / scale, value * scale );
   double result;

   if( decimals < 0 && !isfinite( scale ) )
      return 0.0;

   if( !isfinite( scaled ) || fabs( scaled ) >= 4503599627370496.0 )
      return value;

   result = trunc( ( scaled * 10.0 + IIF( scaled < 0.0, -5.0, 5.0 ) ) / 10.0 * 1.0000000000000002 );
   result = IIF( decimals < 0, result * scale, result / scale );

   return IIF( result == 0.0, 0.0, result );
}

/* The number of characters of a number written without a format */
int mathDisplayLength( const ITEM *value )
{
   if( IS_UINT64( value ) )
      return snprintf( NULL, 0, "%llu", ( unsigned long long )value->u.unsignedInteger );

   if( IS_INTEGER( value ) )
      return snprintf( NULL, 0, "%lld", ( long long )value->u.integer );

   return snprintf( NULL, 0, "%.15g", value->u.dbl );
}

/* ---------------------------------------------------------------------------------------------
   Random numbers
   --------------------------------------------------------------------------------------------- */

/* Start the random numbers of Random() with a seed */
void randomSeed( uint64_t seed )
{
   randomState = seed;
   randomSeeded = 1;
}

/* A different seed for each run */
void randomSeedTime( void )
{
   struct timespec now;

   timespec_get( &now, TIME_UTC );
   randomSeed( ( uint64_t )now.tv_sec * 1000000000u + ( uint64_t )now.tv_nsec );
}

/* 64 random bits from the system, the time and an address when the system gives none */
uint64_t randomEntropy( void )
{
   uint64_t value = 0;
   struct timespec now;

#if OS_WINDOWS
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
static uint64_t randomNext( void )
{
   uint64_t value;

   if( !randomSeeded )
      randomSeedTime();

   value = randomState += 0x9E3779B97F4A7C15u;
   value = ( value ^ ( value >> 30 ) ) * 0xBF58476D1CE4E5B9u;
   value = ( value ^ ( value >> 27 ) ) * 0x94D049BB133111EBu;

   return value ^ ( value >> 31 );
}

/* [0, 1) with the 53 bits a double holds */
double randomDouble( void )
{
   return ( double )( randomNext() >> 11 ) * ( 1.0 / 9007199254740992.0 );
}

/* Min to max inclusive, the boundaries in either order */
int64_t randomInt( int64_t min, int64_t max )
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
      return ( int64_t )randomNext();

   return ( int64_t )( ( uint64_t )min + randomNext() % ( span + 1 ) );
}

/* ---------------------------------------------------------------------------------------------
   Bit and byte functions
   --------------------------------------------------------------------------------------------- */

/* A number argument of the bit and byte functions, or hex digits after leading spaces, 0 when it is neither */
static int ctNumber( CALL_CTX *ctx, int argument, int64_t *value )
{
   const char *text;
   size_t length, i = 0;
   uint64_t hex;

   if( ARG_ISNUM( ctx, argument ) )
   {
      *value = parnint( ctx, argument );
      return 1;
   }

   if( !ARG_ISCHAR( ctx, argument ) )
      return 0;

   text = parc( ctx, argument );
   length = parclen( ctx, argument );
   while( i < length && text[i] == ' ' )
      ++i;

   if( i == length || !isxdigit( ( unsigned char )text[i] ) || !hexNumber( text + i, length - i, &hex ) )
      return 0;

   *value = ( int64_t )hex;

   return 1;
}

/* SetBit() and ClearBit(): the bits at the positions 1 to 32 set or cleared, -1 for an invalid argument */
void numBit( CALL_CTX *ctx, int set )
{
   int64_t value, position;
   int i;

   if( !ctNumber( ctx, 1, &value ) )
   {
      retnint( ctx, -1 );
      return;
   }

   for( i = 2; i <= pcount( ctx ); ++i )
   {
      position = parnint( ctx, i );
      if( !ARG_ISNUM( ctx, i ) || position < 1 || position > 32 )
      {
         retnint( ctx, -1 );
         return;
      }

      if( set )
         value |= ( int64_t )1 << ( position - 1 );
      else
         value &= ~( ( int64_t )1 << ( position - 1 ) );
   }

   retnint( ctx, value );
}

/* NumHigh() and NumLow(): the high or low byte of a 16-bit value, -1 for an invalid argument */
void numByte( CALL_CTX *ctx, int high )
{
   int64_t value;

   if( ctNumber( ctx, 1, &value ) && value >= 0 && value <= 0xFFFF )
      retni( ctx, ( int )( ( value >> IIF( high, 8, 0 ) ) & 0xFF ) );
   else
      retni( ctx, -1 );
}

/* IsBit(): one bit of a signed or unsigned 32-bit value, nBitPos 1 is the lowest bit, .F. for an invalid argument */
void numIsBit( CALL_CTX *ctx )
{
   int64_t position = parnintdef( ctx, 2, 1 );
   int64_t value = 0;
   int valid = ctNumber( ctx, 1, &value ) && value >= INT32_MIN && value <= UINT32_MAX;

   if( !ARG_ISNIL( ctx, 2 ) && !ARG_ISNUM( ctx, 2 ) )
      valid = 0;

   retl( ctx, valid && position >= 1 && position <= 32 && ( ( value >> ( position - 1 ) ) & 1 ) );
}

/* NumAnd(), NumOr() and NumXor(): all arguments joined bit by bit, -1 for an invalid argument */
void numLogic( CALL_CTX *ctx, char operation )
{
   int64_t result, value;
   int i;

   if( !ctNumber( ctx, 1, &result ) )
   {
      retnint( ctx, -1 );
      return;
   }

   for( i = 2; i <= pcount( ctx ); ++i )
   {
      if( !ctNumber( ctx, i, &value ) )
      {
         retnint( ctx, -1 );
         return;
      }

      if( operation == '&' )
         result &= value;
      else if( operation == '|' )
         result |= value;
      else
         result ^= value;
   }

   retnint( ctx, result );
}

/* NumMirr() and NumMirrX(): the low bits of a value in reverse order, -1 for an invalid argument */
void numMirror( CALL_CTX *ctx, int argument, int bits, int64_t maximum )
{
   int64_t value;

   if( ctNumber( ctx, argument, &value ) && value >= 0 && value <= maximum && bits >= 1 && bits <= 32 )
      retnint( ctx, ( int64_t )mathMirror( ( uint64_t )value, bits ) );
   else
      retnint( ctx, -1 );
}

/* NumNot(): the complement of a 16-bit value, -1 for an invalid argument */
void numNot( CALL_CTX *ctx )
{
   int64_t value;

   if( ctNumber( ctx, 1, &value ) )
      retnint( ctx, ~value & 0xFFFF );
   else
      retnint( ctx, -1 );
}

/* NumRol(): a 16-bit value, or only its low byte, rotated to the left, -1 for an invalid argument */
void numRol( CALL_CTX *ctx )
{
   int bits = IIF( parl( ctx, 3 ), 8, 16 );
   int64_t mask = ( ( int64_t )1 << bits ) - 1;
   int64_t value, shift, part;
   int valid = ctNumber( ctx, 1, &value ) && ctNumber( ctx, 2, &shift );

   if( !valid || value < 0 || value > 0xFFFF || shift < 0 || shift > 0xFFFF )
   {
      retnint( ctx, -1 );
      return;
   }

   shift %= bits;
   part = value & mask;
   part = ( ( part << shift ) | ( part >> ( bits - shift ) ) ) & mask;

   retnint( ctx, ( value & ~mask & 0xFFFF ) | part );
}

/* IntNeg(): an unsigned 16-bit or 32-bit value as a signed one, 0 for an invalid argument or one out of range */
void numSigned( CALL_CTX *ctx )
{
   int bit32 = parl( ctx, 2 );
   int64_t maximum = IIF( bit32, ( int64_t )UINT32_MAX, 0xFFFF );
   int64_t value;

   if( !ctNumber( ctx, 1, &value ) || value < 0 || value > maximum )
      retnint( ctx, 0 );
   else if( bit32 )
      retnint( ctx, ( int32_t )( uint32_t )value );
   else
      retnint( ctx, ( int16_t )( uint16_t )value );
}

/* IntPos(): a signed 16-bit or 32-bit value as an unsigned one, 0 for an invalid argument */
void numUnsigned( CALL_CTX *ctx )
{
   int64_t value;

   if( !ctNumber( ctx, 1, &value ) )
      retnint( ctx, 0 );
   else if( parl( ctx, 2 ) )
      retnint( ctx, ( uint32_t )value );
   else
      retnint( ctx, ( uint16_t )value );
}

/* ---------------------------------------------------------------------------------------------
   Numeric functions of the API
   --------------------------------------------------------------------------------------------- */

/* Abs(): the absolute value, an UINT64 stays unchanged and Abs() of the lowest INT64 is a floating point
   number, as an integer that overflows */
void mathAbs( CALL_CTX *ctx )
{
   if( IS_UINT64( paritem( ctx, 1 ) ) )
      ItemCopy( ctx->result, paritem( ctx, 1 ) );
   else if( IS_DOUBLE( paritem( ctx, 1 ) ) )
      retnd( ctx, fabs( parnd( ctx, 1 ) ) );
   else
   {
      int64_t value = parnint( ctx, 1 );

      if( value == INT64_MIN )
         retnd( ctx, 0x1p63 );
      else
         retnint( ctx, IIF( value < 0, -value, value ) );
   }
}

/* BitShift(): the bits shifted left by a positive count or right by a negative one, filling with 0 */
void mathBitShift( CALL_CTX *ctx )
{
   uint64_t value = ( uint64_t )parnint( ctx, 1 );
   int64_t shift = parnint( ctx, 2 );

   if( shift >= 64 || shift <= -64 )
      retnint( ctx, 0 );
   else if( shift >= 0 )
      retnint( ctx, ( int64_t )( value << shift ) );
   else
      retnint( ctx, ( int64_t )( value >> -shift ) );
}

/* Int(): the integer part of a number, a whole part outside INT64 stays a floating point number */
void mathInt( CALL_CTX *ctx )
{
   if( IS_DOUBLE( paritem( ctx, 1 ) ) )
   {
      double whole = trunc( parnd( ctx, 1 ) );

      if( whole >= -0x1p63 && whole < 0x1p63 )
         retnint( ctx, ( int64_t )whole );
      else
         retnd( ctx, whole );
   }
   else
      ItemCopy( ctx->result, paritem( ctx, 1 ) );
}

/* Max(): the larger of two numbers or dates, integers are compared exactly */
void mathMax( CALL_CTX *ctx )
{
   const ITEM *item1 = paritem( ctx, 1 );
   const ITEM *item2 = paritem( ctx, 2 );
   ITEM comparison __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   ItemGe( ctx, &comparison, item1, item2 );
   ItemCopy( ctx->result, IIF( comparison.u.logical, item1, item2 ) );
}

/* Min(): the smaller of two numbers or dates, integers are compared exactly */
void mathMin( CALL_CTX *ctx )
{
   const ITEM *item1 = paritem( ctx, 1 );
   const ITEM *item2 = paritem( ctx, 2 );
   ITEM comparison __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   ItemLe( ctx, &comparison, item1, item2 );
   ItemCopy( ctx->result, IIF( comparison.u.logical, item1, item2 ) );
}

/* Mod(): the dBASE III PLUS modulus, the result has the sign of the divisor */
void mathMod( CALL_CTX *ctx )
{
   ITEM *result;

   result = ctx->result;

   if( parnd( ctx, 2 ) == 0.0 )
   {
      if( errorRaise( result, 1341, paritem( ctx, 1 ), paritem( ctx, 2 ) ) )
         ItemReturn( ctx, paritem( ctx, 1 ) );
      return;
   }

   ItemMod( ctx, result, paritem( ctx, 1 ), paritem( ctx, 2 ) );

   if( IS_UINT64( result ) )
   {
      const ITEM *divisor = paritem( ctx, 2 );

      if( divisor->type == IT_INTEGER && divisor->u.integer < 0 && result->u.unsignedInteger != 0 )
         retnint( ctx, ( int64_t )result->u.unsignedInteger + divisor->u.integer );
   }
   else if( IS_DOUBLE( result ) )
   {
      if( result->u.dbl != 0.0 && ( result->u.dbl < 0.0 ) != ( parnd( ctx, 2 ) < 0.0 ) )
         result->u.dbl += parnd( ctx, 2 );
   }
   else if( result->u.integer != 0 && ( result->u.integer < 0 ) != ( parnint( ctx, 2 ) < 0 ) )
      result->u.integer += parnint( ctx, 2 );
}

/* RandomInt(): a random integer from nMinLimit to nMaxLimit, from 1 with one limit, 0 or 1 without them */
void mathRandomInt( CALL_CTX *ctx )
{
   if( ARG_ISNUM( ctx, 2 ) )
      retnint( ctx, randomInt( IIF( ARG_ISNUM( ctx, 1 ), parnint( ctx, 1 ), 1 ), parnint( ctx, 2 ) ) );
   else if( ARG_ISNUM( ctx, 1 ) )
      retnint( ctx, randomInt( 1, parnint( ctx, 1 ) ) );
   else
      retnint( ctx, randomInt( 0, 1 ) );
}

/* Round(): a number rounded to a number of decimals, half away from zero */
void mathRound( CALL_CTX *ctx )
{
   if( IS_UINT64( paritem( ctx, 1 ) ) )
   {
      uint64_t value = paruint64( ctx, 1 ), divisor = 1, rounded;
      int decimals = parni( ctx, 2 );

      if( decimals >= 0 )
      {
         retuint64( ctx, value );
         return;
      }

      if( decimals < -19 )
      {
         retuint64( ctx, 0 );
         return;
      }

      for( int i = 0; i > decimals; --i )
         divisor *= 10;

      uint64_t quotient = value / divisor + ( value % divisor >= divisor / 2 );

      if( __builtin_mul_overflow( quotient, divisor, &rounded ) )
         errorRaiseNamed( ctx->result, 3106, "ROUND UINT64" );
      else
         retuint64( ctx, rounded );
      return;
   }

   retnd( ctx, mathRoundTo( parnd( ctx, 1 ), parni( ctx, 2 ) ) );
}

/* Str(): a number as text, with or without a length and decimals */
void mathStr( CALL_CTX *ctx )
{
   if( IS_UINT64( paritem( ctx, 1 ) ) )
   {
      char digits[32];
      int size = snprintf( digits, sizeof( digits ), "%llu", ( unsigned long long )paruint64( ctx, 1 ) );
      int length = IIF( size < 10, 10, size );
      int decimals = IIF( pcount( ctx ) < 3, 0, parni( ctx, 3 ) );

      if( pcount( ctx ) >= 2 )
         length = parni( ctx, 2 );

      length = IIF( length < 0, 0, length );
      decimals = IIF( decimals < 0, 0, decimals );
      int64_t needed = ( int64_t )size + IIF( decimals, ( int64_t )decimals + 1, 0 );
      char *buffer = ( char * )xgrab( ( size_t )length + 1 );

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
      retclen_buffer( ctx, buffer, ( size_t )length );
      return;
   }

   double value = parnd( ctx, 1 );

   /*
    * Str( n ) without a length: an integer in full, any other number as C prints
    * it with 15 significant digits ( 3.1400 -> "3.14", 0.1 + 0.2 -> "0.3",
    * 1.5e30 -> "1.5e+30", 0.00001 -> "1e-05" ), right-aligned to 10 columns.
    * A longer number widens the field instead of turning into asterisks.
    */
   if( pcount( ctx ) < 2 )
   {
      const ITEM *integer = param( ctx, 1, IT_INTEGER );
      char text[32];
      int textLen;

      if( integer )
         textLen = snprintf( text, sizeof( text ), "%lld", ( long long )integer->u.integer );
      else
         textLen = snprintf( text, sizeof( text ), "%.15g", value );

      int width = IIF( textLen < 10, 10, textLen );
      char *buffer = ( char * )xgrab( ( size_t )width + 1 );

      snprintf( buffer, ( size_t )width + 1, "%*s", width, text );
      retclen_buffer( ctx, buffer, ( size_t )width );
      return;
   }

   int length = parni( ctx, 2 );
   int decimals = IIF( pcount( ctx ) >= 3, parni( ctx, 3 ), 0 );

   if( length < 0 )
      length = 0;

   if( decimals < 0 )
      decimals = 0;

   decimals = IIF( decimals > 255, 255, decimals );
   value = mathRoundTo( value, decimals );

   int needed = snprintf( NULL, 0, "%.*f", decimals, value );

   if( needed < 0 )
      needed = 0;

   char *buffer = ( char * )xgrab( ( size_t )length + 1 );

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

   retclen_buffer( ctx, buffer, ( size_t )length );
}

/* StrZero(): the text of Str() with zeros for its leading spaces */
void mathStrZero( CALL_CTX *ctx )
{
   const char *text;
   char *buffer;
   size_t length, i;
   int negative = 0;

   /* The text of Str(), its leading spaces become zeros and a minus goes to the front: StrZero( -5, 4 ) is "-005" */
   mathStr( ctx );
   if( !IS_STRING( ctx->result ) )
      return;

   text = ItemGetCPtr( ctx->result );
   length = ItemGetCLen( ctx->result );
   buffer = ( char * )xgrab( length + 1 );
   memcpy( buffer, text, length + 1 );
   for( i = 0; i < length && ( buffer[i] == ' ' || buffer[i] == '-' ); ++i )
   {
      negative |= buffer[i] == '-';
      buffer[i] = '0';
   }

   if( negative && length > 0 )
      buffer[0] = '-';

   retclen_buffer( ctx, buffer, length );
}

/* Val(): the number at the beginning of a string */
void mathVal( CALL_CTX *ctx )
{
   /* Only [spaces][sign]digits[.digits] is a number, strtod() alone would also
      accept "nan", "inf", "0x10" and exponents. */
   const char *text = parc( ctx, 1 );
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

   number = ( char * )xgrab( end - start + 1 );
   memcpy( number, text + start, end - start );
   number[end - start] = '\0';
   retnd( ctx, strtod( number, NULL ) );
   xfree( number );
}

/* ---------------------------------------------------------------------------------------------
   Numbers
   --------------------------------------------------------------------------------------------- */

/* The decimal places of GetPrec() and SetPrec(), the trigonometric functions always use full double precision */
static int precisionDigits = 16;

/* The counter of NumCount() */
static int64_t counterValue;

/* Degrees to radians */
double mathDegToRad( double degrees )
{
   return ( MATH_PI / 180.0 ) * degrees;
}

/* Radians to degrees */
double mathRadToDeg( double radians )
{
   return ( 180.0 / MATH_PI ) * radians;
}

/* Rate(): the interest rate per period at which periods payments repay the loan, found by Newton's method
   -1 when the iteration does not converge */
double mathRate( double loan, double payment, double periods )
{
   double rate = payment / loan - loan / ( periods * periods * payment );
   int i;

   if( payment * periods == loan )
      return 0.0;

   for( i = 0; i < 100; ++i )
   {
      double growth = pow( 1.0 + rate, -periods );
      double value = payment * ( 1.0 - growth ) / rate - loan;
      double derivative = periods * growth / ( 1.0 + rate ) * rate - ( 1.0 - growth );
      double slope = payment * derivative / ( rate * rate );
      double step = value / slope;

      rate -= step;
      if( !isfinite( rate ) || rate <= -1.0 )
         return -1.0;

      if( fabs( step ) < 1e-12 )
         return rate;
   }

   return -1.0;
}

/* The decimal places of GetPrec() */
int mathPrecision( void )
{
   return precisionDigits;
}

/* SetPrec() */
void mathSetPrecision( int decimals )
{
   precisionDigits = decimals;
}

/* NumCount(): add to the counter, or set it when the second argument is .T., the result is the counter */
void mathCounter( CALL_CTX *ctx )
{
   const ITEM *item = paritem( ctx, 1 );
   int64_t value, next;
   int tooBig = 0;

   if( item != NULL && IS_UINT64( item ) && item->u.unsignedInteger > INT64_MAX )
      tooBig = 1;
   else if( item != NULL && IS_DOUBLE( item ) && !( item->u.dbl >= -0x1p63 && item->u.dbl < 0x1p63 ) )
      tooBig = 1;

   if( tooBig )
   {
      errorRaiseNamed( ctx->result, 3106, "NUMCOUNT" );
      return;
   }

   value = parnintdef( ctx, 1, 0 );
   if( parl( ctx, 2 ) )
      counterValue = value;
   else
   {
      if( __builtin_add_overflow( counterValue, value, &next ) )
      {
         errorRaiseNamed( ctx->result, 3106, "NUMCOUNT" );
         return;
      }

      counterValue = next;
   }

   retnint( ctx, counterValue );
}

/* BitToC(): the characters of the pattern whose bits are set, the last character stands for bit 0 */
void mathBitToC( CALL_CTX *ctx )
{
   uint64_t value = ( uint64_t )parnint( ctx, 1 );
   const char *pattern = parc( ctx, 2 );
   size_t length = parclen( ctx, 2 );
   int spaces = ARG_ISLOG( ctx, 3 ) && parl( ctx, 3 );
   char result[64];
   size_t count = 0;
   size_t i;

   for( i = 0; i < length; ++i )
   {
      if( ( value >> ( length - 1 - i ) ) & 1 )
         result[count++] = pattern[i];
      else if( spaces )
         result[count++] = ' ';
   }

   retclen( ctx, result, count );
}

/* CToBit(): the bits of the pattern characters found in a string */
void mathCToBit( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   const char *pattern = parc( ctx, 2 );
   size_t length = parclen( ctx, 1 );
   size_t patternLength = parclen( ctx, 2 );
   uint64_t value = 0;
   size_t i;

   /* The last character of cBitPattern stands for bit 0, as in BitToC() */
   for( i = 0; i < length; ++i )
   {
      const char *found = memchr( pattern, text[i], patternLength );

      if( found )
         value |= UINT64_C( 1 ) << ( patternLength - 1 - ( size_t )( found - pattern ) );
   }

   retnint( ctx, ( int64_t )value );
}

/* CToN(): a string of digits in a base as an integer, an invalid string gives 0 */
void mathCToN( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t start = 0;
   size_t end = parclen( ctx, 1 );
   int64_t base = parnintdef( ctx, 2, 10 );
   uint64_t value = 0;

   while( start < end && text[start] == ' ' )
      ++start;

   while( end > start && text[end - 1] == ' ' )
      --end;

   if( base < 2 || base > 36 || start == end )
   {
      retni( ctx, 0 );
      return;
   }

   /* A digit outside the base or a value above 64 bits gives 0 */
   for( ; start < end; ++start )
   {
      unsigned char c = ( unsigned char )text[start];
      int64_t digit = 99;

      if( isdigit( c ) )
         digit = c - '0';
      else if( isalpha( c ) )
         digit = toupper( c ) - 'A' + 10;

      if( digit >= base || value > ( UINT64_MAX - ( uint64_t )digit ) / ( uint64_t )base )
      {
         retni( ctx, 0 );
         return;
      }

      value = value * ( uint64_t )base + ( uint64_t )digit;
   }

   /* lNegative reads the 64 bits as a signed number: "FFFFFFFFFFFFFFFF" is -1 */
   if( parl( ctx, 3 ) || value <= INT64_MAX )
      retnint( ctx, ( int64_t )value );
   else
      retuint64( ctx, value );
}

/* Fact(): the factorial, -1 outside 0 to 21, and 21! as a floating point number */
void mathFact( CALL_CTX *ctx )
{
   int64_t value, factorial = 1, i;

   value = parnint( ctx, 1 );
   if( value < 0 || value > 21 )
      retni( ctx, -1 );
   else if( value == 21 )
      retnd( ctx, 51090942171709440000.0 );
   else
   {
      for( i = 2; i <= value; ++i )
         factorial *= i;

      retnint( ctx, factorial );
   }
}

/* NToC(): an integer as digits of a base, padded to a length */
void mathNToC( CALL_CTX *ctx )
{
   /* A negative integer is converted as its 64 bits, like NumToHex() */
   uint64_t value = IIF( IS_UINT64( paritem( ctx, 1 ) ), paruint64( ctx, 1 ), ( uint64_t )parnint( ctx, 1 ) );
   int64_t base = parnintdef( ctx, 2, 10 );
   size_t length = ( size_t )parnintdef( ctx, 3, 0 );
   char digits[64];
   size_t count = 0;
   UTF8_CHAR pad;
   char *result, *cursor;

   ucharArg( ctx, 4, &pad );

   if( base >= 2 && base <= 36 )
      do
      {
         digits[63 - count++] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[value % ( uint64_t )base];
         value /= ( uint64_t )base;
      } while( value != 0 );

   if( length == 0 )
      length = IIF( count == 0, 1, count );
   /* nLength counts characters, an invalid base or a result longer than nLength gives asterisks */
   if( count == 0 || count > length )
   {
      result = xgrab( length + 1 );
      memset( result, '*', length );
      result[length] = '\0';
      retclen_buffer( ctx, result, length );
      return;
   }

   result = xgrab( ( length - count ) * pad.size + count + 1 );
   cursor = ucharFill( result, &pad, length - count );
   memcpy( cursor, digits + 64 - count, count );
   cursor[count] = '\0';
   retclen_buffer( ctx, result, ( size_t )( cursor + count - result ) );
}

/* Periods(): calculate the duration for paying back a loan at fixed interest rate and payments */
void mathPeriods( CALL_CTX *ctx )
{
   double loan, payment, rate;

   loan = parnd( ctx, 1 );
   payment = parnd( ctx, 2 );
   rate = parnd( ctx, 3 );

   if( payment <= loan * rate )
      retni( ctx, -1 );
   else if( rate == 0.0 )
      mathRetnd( ctx, loan / payment, "PERIODS" );
   else
      mathRetnd( ctx, -log( 1.0 - loan * rate / payment ) / log( 1.0 + rate ), "PERIODS" );
}

/* Random(): a random number from nMinLimit (default 0) to nMaxLimit (default 1) */
void mathRandom( CALL_CTX *ctx )
{
   double minimum = 0.0;
   double maximum = 1.0;

   if( ARG_ISNUM( ctx, 2 ) )
   {
      minimum = parnd( ctx, 1 );
      maximum = parnd( ctx, 2 );
   }
   else if( ARG_ISNUM( ctx, 1 ) )
      maximum = parnd( ctx, 1 );

   retnd( ctx, minimum + ( maximum - minimum ) * randomDouble() );
}

/* Sign(): 1, 0 or -1 for the sign of a number */
void mathSign( CALL_CTX *ctx )
{
   double value;
   int sign = 0;

   value = parnd( ctx, 1 );
   if( value > 0 )
      sign = 1;
   else if( value < 0 )
      sign = -1;

   retni( ctx, sign );
}
