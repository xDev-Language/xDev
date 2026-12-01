/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: internal-date.c
 *
 */

#include "classes.h"
#include "internal-private.h"
#include "operators.h"
#include "platform.h"
#include "statements.h"
#include "terminal.h"

#include "../../include/xdev/fileio.ch"
#include "../../include/xdev/inkey.ch"
#include "../../include/xdev/set.ch"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if X_OS_WINDOWS
#include <windows.h>
#endif

/* SET DATE FORMAT and SET CENTURY */
static char *s_dateFmt;
static int s_century;

/* ---------------------------------------------------------------------------------------------
   Dates
   --------------------------------------------------------------------------------------------- */

/* A Julian day as YYYYMMDD in date, which holds 9 bytes; 8 spaces for 0 */
char *x_dateToString( long julian, char *date )
{
   int year, month, day;

   if( julian == 0 )
      memset( date, ' ', 8 );
   else
   {
      x_dateDecode( julian, &year, &month, &day );
      snprintf( date, 9, "%04d%02d%02d", year, month, day );
   }

   date[8] = '\0';

   return date;
}

/* Today in local time */
void x_dateToday( int *year, int *month, int *day )
{
   time_t now = time( NULL );
   struct tm *local = localtime( &now );

   *year = local->tm_year + 1900;
   *month = local->tm_mon + 1;
   *day = local->tm_mday;
}

/* A date as a Julian day number */
long x_dateEncode( int year, int month, int day )
{
   int a = ( 14 - month ) / 12;
   long y = ( long )year + 4800 - a;
   int m = month + 12 * a - 3;

   return day + ( 153 * m + 2 ) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}

/* A Julian day number as year, month and day */
void x_dateDecode( long julian, int *year, int *month, int *day )
{
   long a, b, c, d, e, m;

   a = julian + 32044;
   b = ( 4 * a + 3 ) / 146097;
   c = a - ( 146097 * b ) / 4;
   d = ( 4 * c + 3 ) / 1461;
   e = c - ( 1461 * d ) / 4;
   m = ( 5 * e + 2 ) / 153;

   *day = ( int )( e - ( 153 * m + 2 ) / 5 + 1 );
   *month = ( int )( m + 3 - 12 * ( m / 10 ) );
   *year = ( int )( 100 * b + d - 4800 + m / 10 );
}

/* The day of the week of a Julian day: 1 Sunday ... 7 Saturday */
int x_dateJulianDOW( long julian )
{
   return ( int )( ( julian + 1 ) % 7 ) + 1;
}

/* The day of the week of a date: 1 Sunday ... 7 Saturday */
int x_dateDOW( int year, int month, int day )
{
   return x_dateJulianDOW( x_dateEncode( year, month, day ) );
}

/* The English name of a month (1 to 12) */
const char *x_dateCMonth( int month )
{
   static const char *names[12] = {
      "January", "February", "March", "April", "May", "June",
      "July", "August", "September", "October", "November", "December"
   };

   return IIF( month >= 1 && month <= 12, names[month - 1], "" );
}

/* The English name of a day of the week (1 Sunday to 7 Saturday) */
const char *x_dateCDOW( int day )
{
   static const char *names[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

   return IIF( day >= 1 && day <= 7, names[day - 1], "" );
}

/* SET DATE FORMAT; NULL only reads it */
const char *x_setDateFormat( const char *format )
{
   if( format != NULL )
   {
      char *copy = x_strdup( format );

      if( s_dateFmt != NULL )
         x_xfree( s_dateFmt );

      s_dateFmt = copy;
      int count = 0;

      while( *copy )
      {
         if( *copy == 'Y' || *copy == 'y' )
            ++count;
         else if( count )
            break;

         ++copy;
      }

      s_century = count >= 4;
   }

   return IIF( s_dateFmt != NULL, s_dateFmt, "MM/DD/YY" );
}

/* SET CENTURY; -1 only reads it */
int x_setCentury( int century )
{
   int old = s_century;

   if( century >= 0 && century != old )
   {
      const char *format = x_setDateFormat( NULL );
      size_t len = strlen( format ), start = 0, end;

      while( start < len && toupper( ( unsigned char )format[start] ) != 'Y' )
         ++start;

      if( start == len )
         start = 0;

      end = start;
      while( end < len && toupper( ( unsigned char )format[end] ) == 'Y' )
         ++end;

      size_t years = IIF( century, 4, 2 );
      char *next = ( char * )x_xgrab( len - ( end - start ) + years + 1 );

      memcpy( next, format, start );
      memset( next + start, 'Y', years );
      memcpy( next + start + years, format + end, len - end + 1 );
      x_strupr( next );
      x_setDateFormat( next );
      x_xfree( next );
   }

   return old;
}

/* The part of the date a letter of the format stands for: 1 year, 2 month, 4 day, 0 none */
static unsigned s_dateFormatBit( int ch )
{
   switch( ch )
   {
   case 'Y':
      return 1;

   case 'M':
      return 2;

   case 'D':
      return 4;

   default:
      return 0;
   }
}

/* Character i of a year of width letters (YYYYMMDD in date): the last digits; Y for a year wider than 4 */
static char s_dateYearChar( const char *date, size_t width, size_t i )
{
   if( width <= 4 )
      return date[4 - width + i];

   return IIF( i == 0, date[3], 'Y' );
}

/* DToC(): the date YYYYMMDD in the SET DATE format */
void x_dateFormat( const char *date, char *buffer, const char *format )
{
   size_t pos = 0;
   unsigned used = 0;

   while( *format && pos < 12 )
   {
      int ch = toupper( ( unsigned char )*format );
      size_t count = 1;

      while( format[count] && toupper( ( unsigned char )format[count] ) == ch )
         ++count;

      size_t width = IIF( count > 12 - pos, 12 - pos, count );
      unsigned bit = s_dateFormatBit( ch );

      for( size_t i = 0; i < width; ++i )
      {
         if( !bit || ( used & bit ) )
            buffer[pos++] = format[i];
         else if( ch == 'Y' )
            buffer[pos++] = s_dateYearChar( date, width, i );
         else
            buffer[pos++] = date[IIF( ch == 'M', 4, 6 ) + IIF( i + 1 == width, 1, 0 )];
      }

      used |= bit;
      format += count;
   }

   buffer[pos] = '\0';
}

/* CToD(): a text in a date format as a Julian day; 0 for an empty or wrong date */
long x_dateUnformat( const char *text, const char *format )
{
   int y = 0, m = 0, d = 0, yWidth = 0;

   if( text == NULL || format == NULL )
      return 0;

   while( *format )
   {
      char ch = *format;

      if( ch == 'Y' || ch == 'y' || ch == 'M' || ch == 'm' || ch == 'D' || ch == 'd' )
      {
         int fieldWidth = 0, value = 0, i;

         while( *format == ch )
         {
            ++format;
            ++fieldWidth;
         }

         for( i = 0; i < fieldWidth; ++i )
         {
            if( !*text || !isdigit( ( unsigned char )*text ) )
               return 0;

            value = value * 10 + ( *text - '0' );
            ++text;
         }

         if( ch == 'Y' || ch == 'y' )
         {
            y = value;
            yWidth = fieldWidth;
         }
         else if( ch == 'M' || ch == 'm' )
            m = value;
         else
            d = value;
      }
      else
      {
         ++format;
         if( *text )
            ++text;
      }
   }

   if( yWidth > 0 && yWidth <= 2 )
   {
      y += x_setEpoch / 100 * 100;
      if( y < x_setEpoch )
         y += 100;
   }

   if( m < 1 || m > 12 || d < 1 || y <= 0 )
      return 0;

   /* A day that does not exist in its month ( 02/31 ) decodes to another date. */
   {
      long julian = x_dateEncode( y, m, d );
      int yCheck, mCheck, dCheck;

      x_dateDecode( julian, &yCheck, &mCheck, &dCheck );
      return IIF( dCheck == d, julian, 0 );
   }
}

/* ---------------------------------------------------------------------------------------------
   Date and time helpers of the API
   --------------------------------------------------------------------------------------------- */

/* The date argument as a Julian day; without one, today; 0 is the empty date */
long x_dateParam( X_CALL_CTX *ctx, int n )
{
   int year, month, day;

   if( X_ISDATE( ctx, n ) )
      return x_pardl( ctx, n );

   x_dateToday( &year, &month, &day );

   return x_dateEncode( year, month, day );
}

/* 1 for a leap year */
int x_dateIsLeap( int year )
{
   return ( year % 4 == 0 && year % 100 != 0 ) || year % 400 == 0;
}

/* The number of days of a month (1 to 12) */
int x_dateMonthDays( int month, int leap )
{
   static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

   return days[month - 1] + IIF( month == 2 && leap, 1, 0 );
}

/* The ISO day of the week: 1 Monday ... 7 Sunday */
int x_dateIsoDow( long julian )
{
   return ( x_dateJulianDOW( julian ) + 5 ) % 7 + 1;
}

/* "hh", "hh:mm", "hh:mm:ss" or "hh:mm:ss:cc" to seconds since midnight; -1 when not valid */
double x_timeToSeconds( const char *text, size_t length )
{
   static const int limits[3] = { 24, 60, 60 };
   int parts[3] = { 0, 0, 0 };
   int hundredths = 0;
   size_t i;

   if( length != 2 && length != 5 && length != 8 && length != 11 )
      return -1;

   for( i = 0; i < length; ++i )
   {
      int separator = IIF( i == 2 || i == 5 || i == 8, ':', 0 );

      if( separator != 0 )
      {
         if( text[i] != separator )
            return -1;
      }
      else if( !isdigit( ( unsigned char )text[i] ) )
         return -1;
   }

   for( i = 0; i < 3 && i * 3 < length; ++i )
   {
      parts[i] = ( text[i * 3] - '0' ) * 10 + text[i * 3 + 1] - '0';
      if( parts[i] >= limits[i] )
         return -1;
   }

   if( length == 11 )
      hundredths = ( text[9] - '0' ) * 10 + text[10] - '0';

   return parts[0] * 3600 + parts[1] * 60 + parts[2] + hundredths / 100.0;
}

/* Seconds as "hh:mm:ss" or "hh:mm:ss:cc"; hours are not limited to a day */
void x_timeReturn( X_CALL_CTX *ctx, double seconds, int hundredths )
{
   int64_t total = ( int64_t )( IIF( seconds > 0, seconds, 0 ) * 100.0 + 0.5 );
   long long hours;
   int minutes, secs, cents;
   char text[32];

   if( hundredths )
   {
      hours = total / 360000;
      minutes = ( int )( total / 6000 % 60 );
      secs = ( int )( total / 100 % 60 );
      cents = ( int )( total % 100 );
      snprintf( text, sizeof( text ), "%02lld:%02d:%02d:%02d", hours, minutes, secs, cents );
   }
   else
   {
      total /= 100;
      hours = total / 3600;
      minutes = ( int )( total / 60 % 60 );
      secs = ( int )( total % 60 );
      snprintf( text, sizeof( text ), "%02lld:%02d:%02d", hours, minutes, secs );
   }

   x_retc( ctx, text );
}

/* MilliSeconds(): the current UTC time as a Julian timestamp in milliseconds, the Julian day number
   times 86400000 plus the milliseconds since midnight */
int64_t x_dateMilliSeconds( void )
{
   struct timespec now;
   int64_t seconds;

   timespec_get( &now, TIME_UTC );
   seconds = ( int64_t )x_dateEncode( 1970, 1, 1 ) * 86400 + ( int64_t )now.tv_sec;

   return seconds * 1000 + now.tv_nsec / 1000000;
}

/* ---------------------------------------------------------------------------------------------
   Date and time functions of the API
   --------------------------------------------------------------------------------------------- */

/* AmPm(): a 24-hour time in 12-hour form with an am/pm suffix */
void x_timeAmPm( X_CALL_CTX *ctx )
{
   const char *time = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t resultLength;
   char *result = ( char * )x_xgrab( IIF( length < 2, 2, length ) + 4 );
   int hour = 0;
   int isAM;

   if( length > 0 )
   {
      memcpy( result, time, length );
      hour = ( int )strtol( time, NULL, 10 );
   }

   if( hour == 0 || hour == 24 )
   {
      if( length < 2 )
         length = 2;

      result[0] = '1';
      result[1] = '2';
      isAM = 1;
   }
   else if( hour > 12 )
   {
      if( length < 2 )
         length = 2;

      hour -= 12;
      result[0] = ( char )( '0' + hour / 10 );
      result[1] = ( char )( '0' + hour % 10 );
      if( result[0] == '0' )
         result[0] = ' ';

      isAM = 0;
   }
   else
      isAM = hour != 12;

   resultLength = length + 3;
   memcpy( result + length, IIF( isAM, " am", " pm" ), 3 );
   result[resultLength] = '\0';
   x_retclen_buffer( ctx, result, resultLength );
}

/* SetCentury(): the century setting from a logical or "ON" / "OFF"; returns the previous setting */
void x_dateSetCentury( X_CALL_CTX *ctx )
{
   int century = -1;

   if( X_ISLOG( ctx, 1 ) )
      century = x_parl( ctx, 1 );
   else if( X_ISCHAR( ctx, 1 ) )
      century = x_stricmp( x_parc( ctx, 1 ), "ON" ) == 0;

   x_retl( ctx, x_setCentury( century ) );
}

/* SToD(): a "yyyymmdd" string as a date; an invalid string gives the empty date */
void x_dateSToD( X_CALL_CTX *ctx )
{
   const char *text = IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), "" );
   size_t length = IIF( X_ISCHAR( ctx, 1 ), x_parclen( ctx, 1 ), 0 );
   int digits[8];
   int year, month, day;
   size_t i;

   if( length != 8 )
   {
      x_retdl( ctx, 0 );
      return;
   }

   for( i = 0; i < 8; ++i )
   {
      if( !isdigit( ( unsigned char )text[i] ) )
      {
         x_retdl( ctx, 0 );
         return;
      }

      digits[i] = text[i] - '0';
   }

   year = digits[0] * 1000 + digits[1] * 100 + digits[2] * 10 + digits[3];
   month = digits[4] * 10 + digits[5];
   day = digits[6] * 10 + digits[7];
   if( year < 1 || month < 1 || month > 12 || day < 1 || day > x_dateMonthDays( month, x_dateIsLeap( year ) ) )
   {
      x_retdl( ctx, 0 );
      return;
   }

   x_retdl( ctx, x_dateEncode( year, month, day ) );
}
