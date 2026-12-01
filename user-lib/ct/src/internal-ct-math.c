/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CT
 * File......: internal-ct-math.c
 *
 */

#include "internal-ct.h"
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

/* ---------------------------------------------------------------------------------------------
   Numbers
   --------------------------------------------------------------------------------------------- */

/* The decimal places of GetPrec() and SetPrec(); the trigonometric functions always use full double precision */
static int s_mathPrecision = 16;

/* The counter of NumCount() */
static int64_t s_mathCounter;

/* Degrees to radians */
double x_mathDegToRad( double degrees )
{
   return ( X_MATH_PI / 180.0 ) * degrees;
}

/* Radians to degrees */
double x_mathRadToDeg( double radians )
{
   return ( 180.0 / X_MATH_PI ) * radians;
}

/* Rate(): the interest rate per period at which periods payments repay the loan, found by Newton's method;
   -1 when the iteration does not converge */
double x_mathRate( double loan, double payment, double periods )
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
int x_mathPrecision( void )
{
   return s_mathPrecision;
}

/* SetPrec() */
void x_mathSetPrecision( int decimals )
{
   s_mathPrecision = decimals;
}

/* NumCount(): add to the counter, or set it when the second argument is .T.; the result is the counter */
void x_mathCounter( X_CALL_CTX *ctx )
{
   const X_ITEM *item = x_paritem( ctx, 1 );
   int64_t value, next;
   int tooBig = 0;

   if( item != NULL && X_IS_UINT64( item ) && item->u.unsignedInteger > INT64_MAX )
      tooBig = 1;
   else if( item != NULL && X_IS_DOUBLE( item ) && !( item->u.dbl >= -0x1p63 && item->u.dbl < 0x1p63 ) )
      tooBig = 1;

   if( tooBig )
   {
      x_errorRaiseNamed( ctx->result, 3106, "NUMCOUNT" );
      return;
   }

   value = x_parnintdef( ctx, 1, 0 );
   if( x_parl( ctx, 2 ) )
      s_mathCounter = value;
   else
   {
      if( __builtin_add_overflow( s_mathCounter, value, &next ) )
      {
         x_errorRaiseNamed( ctx->result, 3106, "NUMCOUNT" );
         return;
      }

      s_mathCounter = next;
   }

   x_retnint( ctx, s_mathCounter );
}

/* BitToC(): the characters of the pattern whose bits are set; the last character stands for bit 0 */
void x_mathBitToC( X_CALL_CTX *ctx )
{
   uint64_t value = ( uint64_t )x_parnint( ctx, 1 );
   const char *pattern = x_parc( ctx, 2 );
   size_t length = x_parclen( ctx, 2 );
   int spaces = X_ISLOG( ctx, 3 ) && x_parl( ctx, 3 );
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

   x_retclen( ctx, result, count );
}

/* CToBit(): the bits of the pattern characters found in a string */
void x_mathCToBit( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   const char *pattern = x_parc( ctx, 2 );
   size_t length = x_parclen( ctx, 1 );
   size_t patternLength = x_parclen( ctx, 2 );
   uint64_t value = 0;
   size_t i;

   /* The last character of cBitPattern stands for bit 0, as in BitToC() */
   for( i = 0; i < length; ++i )
   {
      const char *found = memchr( pattern, text[i], patternLength );

      if( found )
         value |= UINT64_C( 1 ) << ( patternLength - 1 - ( size_t )( found - pattern ) );
   }

   x_retnint( ctx, ( int64_t )value );
}

/* CToN(): a string of digits in a base as an integer; an invalid string gives 0 */
void x_mathCToN( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t start = 0;
   size_t end = x_parclen( ctx, 1 );
   int64_t base = x_parnintdef( ctx, 2, 10 );
   uint64_t value = 0;

   while( start < end && text[start] == ' ' )
      ++start;

   while( end > start && text[end - 1] == ' ' )
      --end;

   if( base < 2 || base > 36 || start == end )
   {
      x_retni( ctx, 0 );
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
         x_retni( ctx, 0 );
         return;
      }

      value = value * ( uint64_t )base + ( uint64_t )digit;
   }

   /* lNegative reads the 64 bits as a signed number: "FFFFFFFFFFFFFFFF" is -1 */
   if( x_parl( ctx, 3 ) || value <= INT64_MAX )
      x_retnint( ctx, ( int64_t )value );
   else
      x_retuint64( ctx, value );
}

/* Fact(): the factorial; -1 outside 0 to 21, and 21! as a floating point number */
void x_mathFact( X_CALL_CTX *ctx )
{
   int64_t value, factorial = 1, i;

   value = x_parnint( ctx, 1 );
   if( value < 0 || value > 21 )
      x_retni( ctx, -1 );
   else if( value == 21 )
      x_retnd( ctx, 51090942171709440000.0 );
   else
   {
      for( i = 2; i <= value; ++i )
         factorial *= i;

      x_retnint( ctx, factorial );
   }
}

/* NToC(): an integer as digits of a base, padded to a length */
void x_mathNToC( X_CALL_CTX *ctx )
{
   /* A negative integer is converted as its 64 bits, like NumToHex() */
   uint64_t value = IIF( X_IS_UINT64( x_paritem( ctx, 1 ) ), x_paruint64( ctx, 1 ), ( uint64_t )x_parnint( ctx, 1 ) );
   int64_t base = x_parnintdef( ctx, 2, 10 );
   size_t length = ( size_t )x_parnintdef( ctx, 3, 0 );
   char digits[64];
   size_t count = 0;
   X_UCHAR pad;
   char *result, *cursor;

   x_ucharArg( ctx, 4, &pad );

   if( base >= 2 && base <= 36 )
      do
      {
         digits[63 - count++] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[value % ( uint64_t )base];
         value /= ( uint64_t )base;
      } while( value != 0 );

   if( length == 0 )
      length = IIF( count == 0, 1, count );
   /* nLength counts characters; an invalid base or a result longer than nLength gives asterisks */
   if( count == 0 || count > length )
   {
      result = x_xgrab( length + 1 );
      memset( result, '*', length );
      result[length] = '\0';
      x_retclen_buffer( ctx, result, length );
      return;
   }

   result = x_xgrab( ( length - count ) * pad.size + count + 1 );
   cursor = x_ucharFill( result, &pad, length - count );
   memcpy( cursor, digits + 64 - count, count );
   cursor[count] = '\0';
   x_retclen_buffer( ctx, result, ( size_t )( cursor + count - result ) );
}

/* Periods(): calculate the duration for paying back a loan at fixed interest rate and payments */
void x_mathPeriods( X_CALL_CTX *ctx )
{
   double loan, payment, rate;

   loan = x_parnd( ctx, 1 );
   payment = x_parnd( ctx, 2 );
   rate = x_parnd( ctx, 3 );

   if( payment <= loan * rate )
      x_retni( ctx, -1 );
   else if( rate == 0.0 )
      x_mathRetnd( ctx, loan / payment, "PERIODS" );
   else
      x_mathRetnd( ctx, -log( 1.0 - loan * rate / payment ) / log( 1.0 + rate ), "PERIODS" );
}

/* Random(): a random number from nMinLimit (default 0) to nMaxLimit (default 1) */
void x_mathRandom( X_CALL_CTX *ctx )
{
   double minimum = 0.0;
   double maximum = 1.0;

   if( X_ISNUM( ctx, 2 ) )
   {
      minimum = x_parnd( ctx, 1 );
      maximum = x_parnd( ctx, 2 );
   }
   else if( X_ISNUM( ctx, 1 ) )
      maximum = x_parnd( ctx, 1 );

   x_retnd( ctx, minimum + ( maximum - minimum ) * x_randomDouble() );
}

/* Sign(): 1, 0 or -1 for the sign of a number */
void x_mathSign( X_CALL_CTX *ctx )
{
   double value;
   int sign = 0;

   value = x_parnd( ctx, 1 );
   if( value > 0 )
      sign = 1;
   else if( value < 0 )
      sign = -1;

   x_retni( ctx, sign );
}
