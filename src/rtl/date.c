/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: date.c
 *
 */

#include "classes.h"
#include "private.h"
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

#if OS_WINDOWS
#include <windows.h>
#endif

/* SET DATE FORMAT and SET CENTURY */
static char *dateFmt;
static int centuryOn;

/* ---------------------------------------------------------------------------------------------
   Dates
   --------------------------------------------------------------------------------------------- */

/* A Julian day as YYYYMMDD in date, which holds 9 bytes, 8 spaces for 0 */
char *dateToString( long julian, char *date )
{
   int year, month, day;

   if( julian == 0 )
      memset( date, ' ', 8 );
   else
   {
      dateDecode( julian, &year, &month, &day );
      snprintf( date, 9, "%04d%02d%02d", year, month, day );
   }

   date[8] = '\0';

   return date;
}

/* Today in local time */
void dateToday( int *year, int *month, int *day )
{
   time_t now = time( NULL );
   struct tm *local = localtime( &now );

   *year = local->tm_year + 1900;
   *month = local->tm_mon + 1;
   *day = local->tm_mday;
}

/* A date as a Julian day number */
long dateEncode( int year, int month, int day )
{
   int a = ( 14 - month ) / 12;
   long y = ( long )year + 4800 - a;
   int m = month + 12 * a - 3;

   return day + ( 153 * m + 2 ) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
}

/* A Julian day number as year, month and day */
void dateDecode( long julian, int *year, int *month, int *day )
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
int dateJulianDOW( long julian )
{
   return ( int )( ( julian + 1 ) % 7 ) + 1;
}

/* The day of the week of a date: 1 Sunday ... 7 Saturday */
int dateDOW( int year, int month, int day )
{
   return dateJulianDOW( dateEncode( year, month, day ) );
}

/* The English name of a month (1 to 12) */
const char *dateCMonth( int month )
{
   static const char *names[12] = {
      "January", "February", "March", "April", "May", "June",
      "July", "August", "September", "October", "November", "December"
   };

   return IIF( month >= 1 && month <= 12, names[month - 1], "" );
}

/* The English name of a day of the week (1 Sunday to 7 Saturday) */
const char *dateCDOW( int day )
{
   static const char *names[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

   return IIF( day >= 1 && day <= 7, names[day - 1], "" );
}

/* SET DATE FORMAT, NULL only reads it */
const char *setDateFormat( const char *format )
{
   if( format != NULL )
   {
      char *copy = xstrdup( format );

      if( dateFmt != NULL )
         xfree( dateFmt );

      dateFmt = copy;
      int count = 0;

      while( *copy )
      {
         if( *copy == 'Y' || *copy == 'y' )
            ++count;
         else if( count )
            break;

         ++copy;
      }

      centuryOn = count >= 4;
   }

   return IIF( dateFmt != NULL, dateFmt, "MM/DD/YY" );
}

/* SET CENTURY, -1 only reads it */
int setCentury( int century )
{
   int old = centuryOn;

   if( century >= 0 && century != old )
   {
      const char *format = setDateFormat( NULL );
      size_t len = strlen( format ), start = 0, end;

      while( start < len && toupper( ( unsigned char )format[start] ) != 'Y' )
         ++start;

      if( start == len )
         start = 0;

      end = start;
      while( end < len && toupper( ( unsigned char )format[end] ) == 'Y' )
         ++end;

      size_t years = IIF( century, 4, 2 );
      char *next = ( char * )xgrab( len - ( end - start ) + years + 1 );

      memcpy( next, format, start );
      memset( next + start, 'Y', years );
      memcpy( next + start + years, format + end, len - end + 1 );
      xstrupr( next );
      setDateFormat( next );
      xfree( next );
   }

   return old;
}

/* The part of the date a letter of the format stands for: 1 year, 2 month, 4 day, 0 none */
static unsigned dateFormatBit( int ch )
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

/* Character i of a year of width letters (YYYYMMDD in date): the last digits, Y for a year wider than 4 */
static char dateYearChar( const char *date, size_t width, size_t i )
{
   if( width <= 4 )
      return date[4 - width + i];

   return IIF( i == 0, date[3], 'Y' );
}

/* DToC(): the date YYYYMMDD in the SET DATE format */
void dateFormat( const char *date, char *buffer, const char *format )
{
   size_t pos = 0;
   size_t limit = strlen( format );
   unsigned used = 0;

   if( limit > 12 )
   {
      limit = 12;
      while( limit > 9 && ( ( unsigned char )format[limit] & 0xC0 ) == 0x80 )
         --limit;
   }

   while( *format && pos < limit )
   {
      int ch = toupper( ( unsigned char )*format );
      size_t count = 1;

      while( format[count] && toupper( ( unsigned char )format[count] ) == ch )
         ++count;

      size_t width = IIF( count > limit - pos, limit - pos, count );
      unsigned bit = dateFormatBit( ch );

      for( size_t i = 0; i < width; ++i )
      {
         if( !bit || ( used & bit ) )
            buffer[pos++] = format[i];
         else if( ch == 'Y' )
            buffer[pos++] = dateYearChar( date, width, i );
         else
            buffer[pos++] = date[IIF( ch == 'M', 4, 6 ) + IIF( i + 1 == width, 1, 0 )];
      }

      used |= bit;
      format += count;
   }

   buffer[pos] = '\0';
}

/* CToD(): a text in a date format as a Julian day, 0 for an empty or wrong date */
long dateUnformat( const char *text, const char *format )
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
      y += setEpoch / 100 * 100;
      if( y < setEpoch )
         y += 100;
   }

   if( m < 1 || m > 12 || d < 1 || y <= 0 )
      return 0;

   /* A day that does not exist in its month ( 02/31 ) decodes to another date. */
   {
      long julian = dateEncode( y, m, d );
      int yCheck, mCheck, dCheck;

      dateDecode( julian, &yCheck, &mCheck, &dCheck );
      return IIF( dCheck == d, julian, 0 );
   }
}

/* ---------------------------------------------------------------------------------------------
   Date and time helpers of the API
   --------------------------------------------------------------------------------------------- */

/* The date argument as a Julian day, without one, today, 0 is the empty date */
long dateParam( CALL_CTX *ctx, int n )
{
   int year, month, day;

   if( ARG_ISDATE( ctx, n ) )
      return pardl( ctx, n );

   dateToday( &year, &month, &day );

   return dateEncode( year, month, day );
}

/* 1 for a leap year */
int dateIsLeap( int year )
{
   return ( year % 4 == 0 && year % 100 != 0 ) || year % 400 == 0;
}

/* The number of days of a month (1 to 12) */
int dateMonthDays( int month, int leap )
{
   static const int days[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

   return days[month - 1] + IIF( month == 2 && leap, 1, 0 );
}

/* The ISO day of the week: 1 Monday ... 7 Sunday */
int dateIsoDow( long julian )
{
   return ( dateJulianDOW( julian ) + 5 ) % 7 + 1;
}

/* "hh", "hh:mm", "hh:mm:ss" or "hh:mm:ss:cc" to seconds since midnight, -1 when not valid */
double timeToSeconds( const char *text, size_t length )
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

/* Seconds as "hh:mm:ss" or "hh:mm:ss:cc", hours are not limited to a day */
void timeReturn( CALL_CTX *ctx, double seconds, int hundredths )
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

   retc( ctx, text );
}

/* MilliSeconds(): the current UTC time as a Julian timestamp in milliseconds, the Julian day number
   times 86400000 plus the milliseconds since midnight */
int64_t dateMilliSeconds( void )
{
   struct timespec now;
   int64_t seconds;

   timespec_get( &now, TIME_UTC );
   seconds = ( int64_t )dateEncode( 1970, 1, 1 ) * 86400 + ( int64_t )now.tv_sec;

   return seconds * 1000 + now.tv_nsec / 1000000;
}

/* ---------------------------------------------------------------------------------------------
   Date and time functions of the API
   --------------------------------------------------------------------------------------------- */

/* AmPm(): a 24-hour time in 12-hour form with an am/pm suffix */
void timeAmPm( CALL_CTX *ctx )
{
   const char *time = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t resultLength;
   char *result = ( char * )xgrab( IIF( length < 2, 2, length ) + 4 );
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
   retclen_buffer( ctx, result, resultLength );
}

/* SetCentury(): the century setting from a logical or "ON" / "OFF", returns the previous setting */
void dateSetCentury( CALL_CTX *ctx )
{
   int century = -1;

   if( ARG_ISLOG( ctx, 1 ) )
      century = parl( ctx, 1 );
   else if( ARG_ISCHAR( ctx, 1 ) )
      century = xstricmp( parc( ctx, 1 ), "ON" ) == 0;

   retl( ctx, setCentury( century ) );
}

/* SToD(): a "yyyymmdd" string as a date, an invalid string gives the empty date */
void dateSToD( CALL_CTX *ctx )
{
   const char *text = IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), "" );
   size_t length = IIF( ARG_ISCHAR( ctx, 1 ), parclen( ctx, 1 ), 0 );
   int digits[8];
   int year, month, day;
   size_t i;

   if( length != 8 )
   {
      retdl( ctx, 0 );
      return;
   }

   for( i = 0; i < 8; ++i )
   {
      if( !isdigit( ( unsigned char )text[i] ) )
      {
         retdl( ctx, 0 );
         return;
      }

      digits[i] = text[i] - '0';
   }

   year = digits[0] * 1000 + digits[1] * 100 + digits[2] * 10 + digits[3];
   month = digits[4] * 10 + digits[5];
   day = digits[6] * 10 + digits[7];
   if( year < 1 || month < 1 || month > 12 || day < 1 || day > dateMonthDays( month, dateIsLeap( year ) ) )
   {
      retdl( ctx, 0 );
      return;
   }

   retdl( ctx, dateEncode( year, month, day ) );
}

/* ---------------------------------------------------------------------------------------------
   Dates
   --------------------------------------------------------------------------------------------- */

/* WaitPeriod(): the end of the period, in milliseconds of dateMilliSeconds() */
static int64_t waitPeriodEnd;

/* The number of a day or month from its English name or the beginning of it, ignoring case, 0 when not found */
int dateNameNumber( const char *text, size_t length, const char *( *nameOf )( int ), int count )
{
   int i;

   if( length > 0 )
   {
      for( i = 1; i <= count; ++i )
      {
         if( length <= strlen( nameOf( i ) ) && xstrnicmp( nameOf( i ), text, length ) == 0 )
            return i;
      }
   }

   return 0;
}

/* The system clock set to a date (year 0 keeps it) and to seconds since midnight (-1 keeps the time) */
static int dateSetClock( int year, int month, int day, double seconds )
{
#if OS_WINDOWS
   SYSTEMTIME local;

   GetLocalTime( &local );
   if( year > 0 )
   {
      local.wYear = ( WORD )year;
      local.wMonth = ( WORD )month;
      local.wDay = ( WORD )day;
   }

   if( seconds >= 0 )
   {
      local.wHour = ( WORD )( seconds / 3600 );
      local.wMinute = ( WORD )( ( int )seconds / 60 % 60 );
      local.wSecond = ( WORD )( ( int )seconds % 60 );
      local.wMilliseconds = ( WORD )( ( seconds - ( int )seconds ) * 1000 );
   }

   return SetLocalTime( &local ) != 0;
#else
   struct timespec now;
   struct tm local;
   time_t moment;

   clock_gettime( CLOCK_REALTIME, &now );
   localtime_r( &now.tv_sec, &local );
   if( year > 0 )
   {
      local.tm_year = year - 1900;
      local.tm_mon = month - 1;
      local.tm_mday = day;
   }

   if( seconds >= 0 )
   {
      local.tm_hour = ( int )( seconds / 3600 );
      local.tm_min = ( int )seconds / 60 % 60;
      local.tm_sec = ( int )seconds % 60;
      now.tv_nsec = ( long )( ( seconds - ( int )seconds ) * 1000000000.0 );
   }

   local.tm_isdst = -1;
   moment = mktime( &local );
   if( moment == ( time_t )-1 )
      return 0;

   now.tv_sec = moment;

   return clock_settime( CLOCK_REALTIME, &now ) == 0;
#endif
}

/* AddMonth(): a date, or today, shifted by calendar months, a day past the end of the month becomes its last day */
void dateAddMonth( CALL_CTX *ctx )
{
   int year;
   int month;
   int day;
   int64_t months;

   if( ARG_ISNUM( ctx, 1 ) )
   {
      months = parnint( ctx, 1 );
      dateToday( &year, &month, &day );
   }
   else
   {
      dateDecode( pardl( ctx, 1 ), &year, &month, &day );
      months = parnint( ctx, 2 );
   }

   int64_t yearShift = months / 12;
   int64_t monthShift = months % 12;
   int64_t shiftedYear = ( int64_t )year + yearShift;
   int64_t shiftedMonth = ( int64_t )month + monthShift;

   if( shiftedMonth <= 0 )
   {
      shiftedMonth += 12;
      --shiftedYear;
   }
   else if( shiftedMonth > 12 )
   {
      shiftedMonth -= 12;
      ++shiftedYear;
   }

   ARGCHECK( ctx, shiftedYear >= INT_MIN && shiftedYear <= INT_MAX, "ADDMONTH" );

   static const int daysPerMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
   int days = daysPerMonth[shiftedMonth - 1];
   int shiftedYearInt = ( int )shiftedYear;

   if( shiftedMonth == 2 && ( shiftedYearInt % 4 == 0 && ( shiftedYearInt % 100 != 0 || shiftedYearInt % 400 == 0 ) ) )
      ++days;

   if( day > days )
      day = days;

   retd( ctx, shiftedYearInt, ( int )shiftedMonth, day );
}

/* DaysToMonth(): the days from the first of January to the beginning of a month */
void dateDaysToMonth( CALL_CTX *ctx )
{
   int64_t month = parnint( ctx, 1 );
   int leap = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );
   int days = 0;
   int i;

   if( month >= 1 && month <= 12 )
   {
      for( i = 1; i < month; ++i )
         days += dateMonthDays( i, leap );
   }

   retni( ctx, days );
}

/* DMY(): a date as "dd. Month yyyy" */
void dateDMY( CALL_CTX *ctx )
{
   /* DMY( .T. ): the period without a date */
   int period = IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 ) );
   long julian = dateParam( ctx, 1 );
   int century = setCentury( -1 );
   int year, month, day;
   int width, shown;
   char text[48];

   if( julian == 0 )
   {
      retc( ctx, "" );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   width = IIF( century, 4, 2 );
   shown = IIF( century, year, year % 100 );
   snprintf( text, sizeof( text ), "%d%s %s %0*d", day, IIF( period, ".", "" ), dateCMonth( month ), width, shown );
   retc( ctx, text );
}

/* EoM() and EoQ(): the last day of the month or, with quarter, of the quarter of a date */
void dateEnd( CALL_CTX *ctx, int quarter )
{
   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retdl( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   if( quarter )
      month = ( month - 1 ) / 3 * 3 + 3;

   retdl( ctx, dateEncode( year, month, dateMonthDays( month, dateIsLeap( year ) ) ) );
}

/* LastDayOM(): the number of days in the month of a date or of a month number */
void dateLastDayOM( CALL_CTX *ctx )
{
   int year, month, day;

   if( ARG_ISNUM( ctx, 1 ) )
   {
      int64_t number = parnint( ctx, 1 );

      if( number < 1 || number > 12 )
      {
         retni( ctx, 0 );
         return;
      }

      dateToday( &year, &month, &day );
      month = ( int )number;
   }
   else
   {
      long julian = dateParam( ctx, 1 );

      if( julian == 0 )
      {
         retni( ctx, 0 );
         return;
      }

      dateDecode( julian, &year, &month, &day );
   }

   retni( ctx, dateMonthDays( month, dateIsLeap( year ) ) );
}

/* MDY(): a date as "Month dd, yy" */
void dateMDY( CALL_CTX *ctx )
{
   long julian = dateParam( ctx, 1 );
   int century = setCentury( -1 );
   int year, month, day;
   int width, shown;
   char text[48];

   if( julian == 0 )
   {
      retc( ctx, "" );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   width = IIF( century, 4, 2 );
   shown = IIF( century, year, year % 100 );
   snprintf( text, sizeof( text ), "%s %d, %0*d", dateCMonth( month ), day, width, shown );
   retc( ctx, text );
}

/* SecToTime(): seconds, or the time of day, as a time string */
void timeSecToTime( CALL_CTX *ctx )
{
   double seconds;

   if( ARG_ISNUM( ctx, 1 ) )
      seconds = parnd( ctx, 1 );
   else
   {
      struct timespec now;
      struct tm *local;

      timespec_get( &now, TIME_UTC );
      local = localtime( &now.tv_sec );
      seconds = local->tm_hour * 3600 + local->tm_min * 60 + local->tm_sec + ( now.tv_nsec / 10000000 ) / 100.0;
   }

   timeReturn( ctx, fmod( seconds, 86400.0 ), ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 ) );
}

/* SetDate(): the system date from a date from 1970 on, .F. without the right to change the clock */
void dateSetDate( CALL_CTX *ctx )
{
   long julian = pardl( ctx, 1 );
   int year, month, day;

   dateDecode( julian, &year, &month, &day );
   retl( ctx, julian != 0 && year >= 1970 && dateSetClock( year, month, day, -1 ) );
}

/* SetTime(): the system time from "hh", "hh:mm", "hh:mm:ss" or "hh:mm:ss:cc", .F. for another text */
void dateSetTime( CALL_CTX *ctx )
{
   double seconds = timeToSeconds( parc( ctx, 1 ), parclen( ctx, 1 ) );

   retl( ctx, seconds >= 0 && dateSetClock( 0, 0, 0, seconds ) );
}

/* WaitPeriod(): nDelay in 1/100 seconds starts a period, .T. while it has not elapsed, also over midnight */
void dateWaitPeriod( CALL_CTX *ctx )
{
   int64_t now = dateMilliSeconds();

   if( ARG_ISNUM( ctx, 1 ) )
      waitPeriodEnd = now + ( int64_t )( parnd( ctx, 1 ) * 10.0 );

   retl( ctx, now < waitPeriodEnd );
}

/* Week(): the ISO 8601 week of a date */
void dateWeek( CALL_CTX *ctx )
{
   long julian = dateParam( ctx, 1 );
   long thursday;
   int year, month, day;

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   /* ISO 8601: the week belongs to the year of its Thursday */
   thursday = julian - dateIsoDow( julian ) + 4;
   dateDecode( thursday, &year, &month, &day );
   retni( ctx, ( int )( ( thursday - dateEncode( year, 1, 1 ) ) / 7 + 1 ) );
}

/* WoM(): the week of the month of a date */
void dateWoM( CALL_CTX *ctx )
{
   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retni( ctx, ( day + dateIsoDow( dateEncode( year, month, 1 ) ) - 2 ) / 7 + 1 );
}
