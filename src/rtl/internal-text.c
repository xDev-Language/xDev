/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: internal-text.c
 *
 */

#include "classes.h"
#include "internal-private.h"
#include "platform.h"
#include "terminal.h"

#include "../../include/xdev/inkey.ch"

#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Upper() and Lower(): uppercase letters first..last and their lowercase pairs at letter + delta. With step 2
   only every second code point is uppercase. The tables cover the alphabets supported by the Unicode text
   functions. A pair never takes more UTF-8 bytes in the other case, so a converted text is never longer. */
typedef struct
{
   uint16_t first;
   uint16_t last;
   int16_t delta;
   uint16_t step;
} X_CASE_RANGE;

/* The functions of a picture: @B left, @C CR, @X DB, @( parentheses, @R the rest of the template, @! upper case,
   @D date, @E British, @Z blank for zero */
enum
{
   X_TF_LEFT = 1,
   X_TF_CREDIT = 2,
   X_TF_DEBIT = 4,
   X_TF_PAREN = 8,
   X_TF_REMAIN = 16,
   X_TF_UPPER = 32,
   X_TF_DATE = 64,
   X_TF_EURO = 128,
   X_TF_BLANK = 256
};

/* CharSort(): one sorting element; equal keys keep their order */
typedef struct
{
   const uint32_t *key;
   size_t index;
   size_t compare;
   int descending;
} X_CHARSORT_ITEM;

/* CStr() and ValToPrgExp(): text built piece by piece */
typedef struct
{
   char *data;
   size_t length;
   size_t size;
} X_TEXT;

/* ValToPrgExp(): the arrays and hashes being written, to find an array that contains itself */
typedef struct X_TEXT_PARENT
{
   const void *container;
   const struct X_TEXT_PARENT *parent;
} X_TEXT_PARENT;

static const X_CASE_RANGE s_caseRanges[] = {
   { 0x00C0, 0x00D6, 32, 1 }, { 0x00D8, 0x00DE, 32, 1 }, { 0x0100, 0x012E, 1, 2 }, { 0x0132, 0x0136, 1, 2 },
   { 0x0139, 0x0147, 1, 2 }, { 0x014A, 0x0176, 1, 2 }, { 0x0178, 0x0178, -121, 1 }, { 0x0179, 0x017D, 1, 2 },
   { 0x01CD, 0x01DB, 1, 2 }, { 0x01DE, 0x01EE, 1, 2 }, { 0x01F8, 0x021E, 1, 2 }, { 0x0222, 0x0232, 1, 2 },
   { 0x0386, 0x0386, 38, 1 }, { 0x0388, 0x038A, 37, 1 }, { 0x038C, 0x038C, 64, 1 }, { 0x038E, 0x038F, 63, 1 },
   { 0x0391, 0x03A1, 32, 1 }, { 0x03A3, 0x03AB, 32, 1 }, { 0x0400, 0x040F, 80, 1 }, { 0x0410, 0x042F, 32, 1 },
   { 0x0460, 0x0480, 1, 2 }, { 0x048A, 0x04BE, 1, 2 }, { 0x04C0, 0x04C0, 15, 1 }, { 0x04C1, 0x04CD, 1, 2 },
   { 0x04D0, 0x052E, 1, 2 }, { 0x0531, 0x0556, 48, 1 }, { 0x1E00, 0x1E94, 1, 2 }, { 0x1EA0, 0x1EFE, 1, 2 }
};

/* IsAlpha(): letters supported by the Unicode text functions */
static const uint16_t s_letterRanges[][2] = {
   { 0x0041, 0x005A }, { 0x0061, 0x007A }, { 0x00AA, 0x00AA }, { 0x00B5, 0x00B5 }, { 0x00BA, 0x00BA },
   { 0x00C0, 0x00D6 }, { 0x00D8, 0x00F6 }, { 0x00F8, 0x02AF }, { 0x0370, 0x0373 }, { 0x0376, 0x0377 },
   { 0x037B, 0x037D }, { 0x037F, 0x037F }, { 0x0386, 0x0386 }, { 0x0388, 0x03F5 }, { 0x03F7, 0x0481 },
   { 0x048A, 0x052F }, { 0x0531, 0x0556 }, { 0x0561, 0x0587 }, { 0x05D0, 0x05EA }, { 0x0620, 0x064A },
   { 0x066E, 0x06D3 }, { 0x0E01, 0x0E30 }, { 0x0E32, 0x0E33 }, { 0x0E40, 0x0E46 }, { 0x1E00, 0x1FFF },
   { 0x3041, 0x3096 }, { 0x30A1, 0x30FA }, { 0x3400, 0x4DBF }, { 0x4E00, 0x9FFF }, { 0xAC00, 0xD7A3 }
};

/* The screen characters of the control codes 0 to 31 (code page 437) */
static const uint16_t s_controlCharacters[32] = {
   0x2007, 0x263A, 0x263B, 0x2665, 0x2666, 0x2663, 0x2660, 0x2022,
   0x25D8, 0x25CB, 0x25D9, 0x2642, 0x2640, 0x266A, 0x266B, 0x263C,
   0x25BA, 0x25C4, 0x2195, 0x203C, 0x00B6, 0x00A7, 0x25AC, 0x21A8,
   0x2191, 0x2193, 0x2192, 0x2190, 0x221F, 0x2194, 0x25B2, 0x25BC
};

/* The Base64 alphabet */
static const char s_base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* MD5: the integer part of abs( sin( i + 1 ) ) * 2^32 */
static const uint32_t s_md5Sine[64] = {
   0xD76AA478, 0xE8C7B756, 0x242070DB, 0xC1BDCEEE,
   0xF57C0FAF, 0x4787C62A, 0xA8304613, 0xFD469501,
   0x698098D8, 0x8B44F7AF, 0xFFFF5BB1, 0x895CD7BE,
   0x6B901122, 0xFD987193, 0xA679438E, 0x49B40821,
   0xF61E2562, 0xC040B340, 0x265E5A51, 0xE9B6C7AA,
   0xD62F105D, 0x02441453, 0xD8A1E681, 0xE7D3FBC8,
   0x21E1CDE6, 0xC33707D6, 0xF4D50D87, 0x455A14ED,
   0xA9E3E905, 0xFCEFA3F8, 0x676F02D9, 0x8D2A4C8A,
   0xFFFA3942, 0x8771F681, 0x6D9D6122, 0xFDE5380C,
   0xA4BEEA44, 0x4BDECFA9, 0xF6BB4B60, 0xBEBFBC70,
   0x289B7EC6, 0xEAA127FA, 0xD4EF3085, 0x04881D05,
   0xD9D4D039, 0xE6DB99E5, 0x1FA27CF8, 0xC4AC5665,
   0xF4292244, 0x432AFF97, 0xAB9423A7, 0xFC93A039,
   0x655B59C3, 0x8F0CCC92, 0xFFEFF47D, 0x85845DD1,
   0x6FA87E4F, 0xFE2CE6E0, 0xA3014314, 0x4E0811A1,
   0xF7537E82, 0xBD3AF235, 0x2AD7D2BB, 0xEB86D391
};

/* MD5: the rotation of each step */
static const unsigned char s_md5Shift[64] = {
   7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
   5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
   4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
   6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

/* The environment of the incremental tokenizer: this head, the tokens, then a copy of the text; it lives in
   s_tokenEnv or in a string variable passed as @cTokenEnv, and SaveToken() returns it as a string */
typedef struct
{
   char magic[4];
   uint32_t reserved;
   uint64_t count;
   uint64_t next;
   uint64_t textLength;
} X_TOKEN_ENV;

/* The default delimiters, without the bytes 138 and 141, which are part of UTF-8 characters */
static const char s_tokenDefault[] = "\0\t\n\r\x1A ,.;:!?/\\<>()^#&%+-*";
static const char s_tokenEnvMagic[4] = { 'X', 'T', 'K', '1' };

/* The delimiters before and after the token of the last Token() call, see TokenSep() */
static char s_tokenSepChar[2];
static int s_tokenSepFound[2];

/* The global environment of TokenInit() and TokenNext() */
static char *s_tokenEnv;
static size_t s_tokenEnvLength;

/* ---------------------------------------------------------------------------------------------
   Memo lines and Transform()
   --------------------------------------------------------------------------------------------- */

/* The next line of a memo from *pos: columns and widths count UTF-8 characters, a broken byte counts as one
   character and a line never ends inside a character. Returns the columns of the line; the line goes to
   buffer, which needs room for 4 * width bytes, and its length in bytes to *used */
size_t x_memoNext( const char *text, size_t len, size_t *pos, size_t width, size_t tab, int wrap, char *buffer,
                   size_t *used )
{
   size_t col = 0, blankCol = 0, blankPos = 0;
   size_t bytes = 0, blankBytes = 0;

   if( tab >= width )
      tab = width - 1;

   if( tab == 0 )
      tab = 1;

   while( *pos < len )
   {
      unsigned char ch = ( unsigned char )text[*pos];
      size_t last = *pos;
      size_t next = *pos;
      uint32_t codepoint;

      if( ch == '\n' || ( ch == '\r' && *pos + 1 < len && text[*pos + 1] == '\n' ) )
      {
         *pos += IIF( ch == '\r', 2, 1 );
         break;
      }

      if( !wrap && col >= width )
         break;

      x_utf8Decode( text, len, &next, &codepoint );
      *pos = next;

      size_t step = IIF( ch == '\t', tab - col % tab, 1 );

      if( buffer != NULL && col < width )
      {
         size_t spaces = IIF( step > width - col, width - col, step );

         if( ch == '\t' )
            memset( buffer + bytes, ' ', spaces );
         else
            memcpy( buffer + bytes, text + last, next - last );

         bytes += IIF( ch == '\t', spaces, next - last );
      }

      col += step;
      if( col > width )
      {
         if( wrap && ( ch == ' ' || ch == '\t' ) )
            break;

         if( wrap && blankCol != 0 )
         {
            col = blankCol;
            *pos = blankPos;
            bytes = blankBytes;
         }
         else
            *pos = last;
         break;
      }

      if( col > 1 && ( ch == ' ' || ch == '\t' ) )
      {
         blankCol = col;
         blankPos = *pos;
         blankBytes = bytes;
      }
   }

   if( used != NULL )
      *used = bytes;

   return IIF( col > width, width, col );
}

/* Bytes of the UTF-8 character at pos; a broken byte counts as one character */
static size_t s_transformStep( const char *text, size_t size, size_t pos )
{
   size_t next = pos;
   uint32_t codepoint;

   return IIF( x_utf8Decode( text, size, &next, &codepoint ), next - pos, 1 );
}

/* The function letters after @ up to a space; *pic and *picLen move to the template */
static unsigned s_transformFlags( const char **pic, size_t *picLen )
{
   unsigned flags = 0;

   if( *picLen == 0 || ( *pic )[0] != '@' )
      return 0;

   ++*pic;
   --*picLen;
   while( *picLen )
   {
      unsigned char ch = ( unsigned char )*( *pic )++;

      --*picLen;
      if( ch == ' ' || ch == '\t' )
         break;

      switch( toupper( ch ) )
      {
      case 'B':
         flags |= X_TF_LEFT;
         break;

      case 'C':
         flags |= X_TF_CREDIT;
         break;

      case 'X':
         flags |= X_TF_DEBIT;
         break;

      case '(':
         flags |= X_TF_PAREN;
         break;

      case 'R':
         flags |= X_TF_REMAIN;
         break;

      case '!':
         flags |= X_TF_UPPER;
         break;

      case 'D':
         flags |= X_TF_DATE;
         break;

      case 'E':
         flags |= X_TF_EURO;
         break;

      case 'Z':
         flags |= X_TF_BLANK;
         break;
      }
   }

   return flags;
}

/* Is a template character a place for a character of the value? */
static int s_transformSlot( int ch )
{
   switch( ch )
   {
   case '!':
   case '#':
   case '9':
   case 'A':
   case 'L':
   case 'N':
   case 'X':
   case 'Y':
      return 1;

   default:
      return 0;
   }
}

/* Copy text, in upper case with upper; returns the bytes written */
static size_t s_transformCopy( char *buffer, const char *text, size_t size, int upper )
{
   if( upper )
      return x_utf8Case( buffer, text, size, 1 );

   memcpy( buffer, text, size );

   return size;
}

/* A string through a template; the template and the value are walked by characters, not by bytes */
static char *s_transformString( const X_ITEM *value, const char *pic, size_t picLen, unsigned flags, size_t *len )
{
   const char *text = value->u.string.data;
   size_t size = value->u.string.len;
   int upper = ( flags & X_TF_UPPER ) != 0;
   size_t pos = 0;
   size_t step, i;
   char datePic[13];
   char *buffer;

   if( flags & ( X_TF_DATE | X_TF_EURO ) )
   {
      x_dateFormat( "XXXXXXXX", datePic, x_setDateFormat( NULL ) );
      pic = datePic;
      picLen = strlen( pic );
   }

   /* A template position holds one character of up to 4 bytes */
   buffer = ( char * )x_xgrab( size + picLen * 4 + 1 );
   *len = 0;
   if( picLen == 0 )
      *len = s_transformCopy( buffer, text, size, upper );

   for( i = 0; i < picLen; i += step )
   {
      int ch, slot;

      step = s_transformStep( pic, picLen, i );
      ch = IIF( step == 1, toupper( ( unsigned char )pic[i] ), 0 );
      slot = s_transformSlot( ch );
      if( pos >= size )
      {
         /* @R: the rest of the template, spaces in the places */
         if( !( flags & X_TF_REMAIN ) )
            break;

         if( slot )
            buffer[( *len )++] = ' ';
         else
         {
            memcpy( buffer + *len, pic + i, step );
            *len += step;
         }
      }
      else if( slot )
      {
         size_t width = s_transformStep( text, size, pos );
         unsigned char item = ( unsigned char )text[pos];

         if( ch == 'Y' )
            buffer[( *len )++] = IIF( item == 't' || item == 'T' || item == 'y' || item == 'Y', 'Y', 'N' );
         else
            *len += s_transformCopy( buffer + *len, text + pos, width, ch == '!' || upper );

         pos += width;
      }
      else
      {
         /* A template character; without @R it covers a character of the value */
         memcpy( buffer + *len, pic + i, step );
         *len += step;
         if( !( flags & X_TF_REMAIN ) )
            pos += s_transformStep( text, size, pos );
      }
   }

   if( picLen != 0 && ( flags & X_TF_REMAIN ) && pos == 0 )
      *len += s_transformCopy( buffer + *len, text, size, upper );

   /* @E: day and month change places */
   if( ( flags & X_TF_EURO ) && *len >= 5 )
   {
      char first = buffer[0];
      char second = buffer[1];

      buffer[0] = buffer[3];
      buffer[1] = buffer[4];
      buffer[3] = first;
      buffer[4] = second;
   }

   return buffer;
}

/* @E: the SET DATE format with the fields in the order day, month, year */
static void s_transformBritish( const char *format, char british[13] )
{
   const char *fields = IIF( x_setCentury( -1 ), "DDMMYYYY", "DDMMYY" );
   size_t source = 0;
   size_t target = 0;
   size_t field = 0;

   while( format[source] && target < 12 )
   {
      int ch = toupper( ( unsigned char )format[source] );

      if( ( ch == 'Y' || ch == 'M' || ch == 'D' ) && fields[field] )
      {
         char next = fields[field];

         while( fields[field] == next && target < 12 )
            british[target++] = fields[field++];

         do
            ++source;
         while( toupper( ( unsigned char )format[source] ) == ch );
      }
      else
         british[target++] = format[source++];
   }

   british[target] = '\0';
}

/* A date in the SET DATE format with its separators */
static char *s_transformDate( const X_ITEM *value, unsigned flags, size_t *len )
{
   const char *format = x_setDateFormat( NULL );
   char date[9], british[13];
   char *buffer;

   if( flags & X_TF_EURO )
   {
      s_transformBritish( format, british );
      format = british;
   }

   buffer = ( char * )x_xgrab( 13 );
   x_dateFormat( x_dateToString( ( long )value->u.integer, date ), buffer, format );
   *len = strlen( buffer );

   return buffer;
}

/* The letter of a logical value for a place Y (Y/N) or L and # (T/F) */
static char s_transformLogicalChar( int value, int ch )
{
   if( ch == 'Y' )
      return IIF( value, 'Y', 'N' );

   return IIF( value, 'T', 'F' );
}

/* A logical value; the first place gets the letter, later places with @R get spaces */
static char *s_transformLogical( const X_ITEM *value, const char *pic, size_t picLen, unsigned flags, size_t *len )
{
   size_t pos = 0;
   int done = 0;
   char datePic[13];
   char *buffer;

   if( flags & ( X_TF_DATE | X_TF_EURO ) )
   {
      x_dateFormat( "99999999", datePic, x_setDateFormat( NULL ) );
      pic = datePic;
      picLen = strlen( pic );
   }

   buffer = ( char * )x_xgrab( picLen + 2 );
   *len = 0;
   do
   {
      int ch = IIF( pos < picLen, toupper( ( unsigned char )pic[pos] ), 'L' );

      if( ch == 'Y' || ch == 'L' || ch == '#' )
      {
         buffer[( *len )++] = IIF( done, ' ', s_transformLogicalChar( value->u.logical, ch ) );
         done = 1;
      }
      else
         buffer[( *len )++] = pic[pos];

      ++pos;
   } while( ( flags & X_TF_REMAIN ) && ( pos < picLen || !done ) );

   return buffer;
}

/* The digits of an integer; with absolute the digits of a negative number without the sign */
static int s_transformDigits( const X_ITEM *value, int absolute, char digits[32] )
{
   if( X_IS_UINT64( value ) )
      return snprintf( digits, 32, "%llu", ( unsigned long long )value->u.unsignedInteger );

   if( absolute )
      return snprintf( digits, 32, "%llu", ( unsigned long long )( 0 - ( uint64_t )value->u.integer ) );

   return snprintf( digits, 32, "%lld", ( long long )value->u.integer );
}

/* The number in width characters with decimals places, '*' when it does not fit */
static void s_transformNumberText( const X_ITEM *value, int absolute, int width, int decimals, char *num )
{
   double number = x_itemAsDouble( value );
   char digits[32];
   int size, whole, needed;

   if( !X_IS_INTEGER( value ) )
   {
      needed = snprintf( num, ( size_t )width + 1, "%*.*f", width, decimals, IIF( absolute, -number, number ) );
      if( needed < 0 || needed > width || !isfinite( number ) )
         memset( num, '*', ( size_t )width );

      return;
   }

   size = s_transformDigits( value, absolute, digits );
   whole = width - IIF( decimals, decimals + 1, 0 );
   if( size > whole )
   {
      memset( num, '*', ( size_t )width );
      return;
   }

   memset( num, ' ', ( size_t )( whole - size ) );
   memcpy( num + whole - size, digits, ( size_t )size );
   if( decimals )
   {
      num[whole] = '.';
      memset( num + whole + 1, '0', ( size_t )decimals );
   }
}

/* The number in the places of the template: 9 # $ * take digits, . the point, , a separator between digits */
static void s_transformNumberPicture( const char *num, int width, const char *pic, size_t picLen, unsigned flags,
                                      char *buffer, size_t *len )
{
   size_t pos = 0;

   for( *len = 0; *len < picLen; ++*len )
   {
      size_t at = *len;
      char ch = pic[at];

      if( ch == '9' || ch == '#' || ch == '$' || ch == '*' )
      {
         buffer[at] = IIF( pos < ( size_t )width, num[pos], ' ' );
         if( pos < ( size_t )width )
         {
            /* $ and * fill the leading spaces */
            if( num[pos] == ' ' && ( ch == '$' || ch == '*' ) )
               buffer[at] = ch;

            ++pos;
         }
      }
      else if( ch == '.' && pos < ( size_t )width )
      {
         buffer[at] = IIF( flags & X_TF_EURO, ',', '.' );
         ++pos;
      }
      else if( ch == ',' && at && pos < ( size_t )width )
      {
         char previous = buffer[at - 1];

         /* A separator between digits; before them it takes the character on its left */
         if( previous >= '0' && previous <= '9' )
            buffer[at] = IIF( flags & X_TF_EURO, '.', ',' );
         else
            buffer[at] = previous;

         if( previous == '-' )
            buffer[at - 1] = IIF( at > 1 && buffer[at - 2] != '$', buffer[at - 2], ' ' );
      }
      else
         buffer[at] = ch;
   }
}

/* @(: a negative number in parentheses; digits that do not fit become '*' */
static void s_transformParen( const char *pic, size_t picLen, char *buffer, size_t *len )
{
   size_t i;

   if( buffer[0] >= '1' && buffer[0] <= '9' && ( !picLen || pic[0] == '9' || pic[0] != buffer[0] ) )
   {
      for( i = 1; i < *len; ++i )
      {
         if( buffer[i] < '0' || buffer[i] > '9' )
            continue;

         if( !picLen || pic[i] == '9' || pic[i] != buffer[i] )
            buffer[i] = '*';
      }
   }

   buffer[0] = '(';
   buffer[( *len )++] = ')';
}

/* A number through a template, or as Str() without one */
static char *s_transformNumber( const X_ITEM *value, const char *pic, size_t picLen, unsigned *flags, size_t *len,
                                size_t *offset )
{
   int width = 0;
   int decimals = 0;
   int point = 0;
   int isInt = X_IS_INTEGER( value );
   double number = x_itemAsDouble( value );
   int negative = number < 0;
   int absolute = negative && ( *flags & ( X_TF_DEBIT | X_TF_PAREN ) );
   int noInt;
   char datePic[13];
   char *buffer, *num;
   size_t i;

   if( *flags & X_TF_DATE )
   {
      x_dateFormat( "99999999", datePic, x_setDateFormat( NULL ) );
      pic = datePic;
      picLen = strlen( pic );
   }

   for( i = 0; i < picLen; ++i )
   {
      if( pic[i] == '.' && !point )
         point = 1;
      else if( pic[i] == '9' || pic[i] == '#' || pic[i] == '$' || pic[i] == '*' )
      {
         ++width;
         decimals += point;
      }
   }

   if( decimals )
      ++width;

   /* Without a template: the width of Str() */
   if( width == 0 )
   {
      decimals = IIF( x_setFixed || !isInt, x_setDecimals, 0 );
      width = 10;
      if( isInt )
      {
         char digits[32];
         int size = s_transformDigits( value, 0, digits );

         if( size > width )
            width = size;
      }

      width += IIF( decimals, decimals + 1, 0 );
   }

   /* A template without whole digits, such as .99 */
   noInt = decimals > 0 && width == decimals + 1;
   width += noInt;
   num = ( char * )x_xgrab( ( size_t )width + 1 );
   s_transformNumberText( value, absolute, width, decimals, num );
   if( noInt )
   {
      --width;
      if( num[0] == '0' )
         memmove( num, num + 1, ( size_t )width );
      else
      {
         num[0] = '.';
         memset( num + 1, '*', ( size_t )width - 1 );
      }
   }

   num[width] = '\0';
   buffer = ( char * )x_xgrab( IIF( picLen, picLen, ( size_t )width ) + 5 );
   if( picLen == 0 )
   {
      *len = ( size_t )width;
      memcpy( buffer, num, *len );
      if( *flags & X_TF_EURO )
      {
         for( i = 0; i < *len; ++i )
         {
            if( buffer[i] == '.' )
               buffer[i] = ',';
         }
      }
   }
   else
      s_transformNumberPicture( num, width, pic, picLen, *flags, buffer, len );

   x_xfree( num );
   if( negative && ( *flags & X_TF_PAREN ) )
   {
      s_transformParen( pic, picLen, buffer, len );
      *offset = 1;
   }

   if( negative && ( *flags & X_TF_DEBIT ) )
   {
      memcpy( buffer + *len, " DB", 3 );
      *len += 3;
   }
   else if( number > 0 && ( *flags & X_TF_CREDIT ) )
   {
      memcpy( buffer + *len, " CR", 3 );
      *len += 3;
   }

   if( number != 0 )
      *flags &= ~X_TF_BLANK;

   return buffer;
}

/* Transform(): a value as text through a picture of functions (@...) and a template */
void x_transform( X_ITEM *result, const X_ITEM *value, const char *pic, size_t picLen )
{
   unsigned flags = s_transformFlags( &pic, &picLen );
   size_t len = 0;
   size_t offset = 0;
   char *buffer;

   if( value->type == X_IT_STRING )
      buffer = s_transformString( value, pic, picLen, flags, &len );
   else if( value->type == X_IT_DATE )
      buffer = s_transformDate( value, flags, &len );
   else if( value->type == X_IT_LOGICAL )
      buffer = s_transformLogical( value, pic, picLen, flags, &len );
   else
      buffer = s_transformNumber( value, pic, picLen, &flags, &len, &offset );

   /* @Z: blank; @B: the leading spaces move to the end */
   if( flags & X_TF_BLANK )
      memset( buffer, ' ', len );
   else if( flags & X_TF_LEFT )
   {
      size_t first = offset;

      while( first < len && buffer[first] == ' ' )
         ++first;

      if( first > offset && first < len )
      {
         memmove( buffer + offset, buffer + first, len - first );
         memset( buffer + offset + len - first, ' ', first - offset );
      }
   }

   buffer[len] = '\0';
   x_itemPutStringBuffer( result, buffer, len );
}

/* ---------------------------------------------------------------------------------------------
   String API
   --------------------------------------------------------------------------------------------- */

/* A to Z only */
static int s_charUpperAscii( int ch )
{
   return IIF( ch >= 'a' && ch <= 'z', ch - ( 'a' - 'A' ), ch );
}

/* A to z only */
static int s_charLowerAscii( int ch )
{
   return IIF( ch >= 'A' && ch <= 'Z', ch + ( 'a' - 'A' ), ch );
}

/* Space, tab, CR, LF, VT or FF */
static int s_charWhiteSpaceAscii( int ch )
{
   return ch == ' ' || ( ch >= '\t' && ch <= '\r' );
}

/* Compare without case (A to Z) */
int x_stricmp( const char *s1, const char *s2 )
{
   int ch1;
   int ch2;

   do
   {
      ch1 = s_charLowerAscii( ( unsigned char )*s1++ );
      ch2 = s_charLowerAscii( ( unsigned char )*s2++ );
   } while( ch1 == ch2 && ch1 != '\0' );

   return ch1 - ch2;
}

/* Compare length bytes without case (A to Z) */
int x_strnicmp( const char *s1, const char *s2, size_t length )
{
   int ch1 = 0;
   int ch2 = 0;

   while( length-- > 0 )
   {
      ch1 = s_charLowerAscii( ( unsigned char )*s1++ );
      ch2 = s_charLowerAscii( ( unsigned char )*s2++ );

      if( ch1 != ch2 || ch1 == '\0' )
         break;
   }

   return ch1 - ch2;
}

/* A to Z in place */
char *x_strupr( char *text )
{
   char *ptr = text;

   while( *ptr != '\0' )
   {
      *ptr = ( char )s_charUpperAscii( ( unsigned char )*ptr );
      ++ptr;
   }

   return text;
}

/* A to z in place */
char *x_strlow( char *text )
{
   char *ptr = text;

   while( *ptr != '\0' )
   {
      *ptr = ( char )s_charLowerAscii( ( unsigned char )*ptr );
      ++ptr;
   }

   return text;
}

/* The length of a string, at most maximum */
size_t x_strnlen( const char *text, size_t maximum )
{
   size_t length = 0;

   while( length < maximum && text[length] != '\0' )
      ++length;

   return length;
}

/* The length without trailing spaces (or white space with anySpace) */
size_t x_strRTrimLen( const char *text, size_t length, int anySpace )
{
   while( length > 0 )
   {
      unsigned char c = ( unsigned char )text[length - 1];

      if( anySpace && !s_charWhiteSpaceAscii( c ) )
         break;

      if( !anySpace && c != ' ' )
         break;

      --length;
   }

   return length;
}

/* The length without trailing spaces */
size_t x_strlentrim( const char *text )
{
   return x_strRTrimLen( text, strlen( text ), 0 );
}

/* A copy allocated by x_xgrab() */
char *x_strdup( const char *text )
{
   return x_strndup( text, strlen( text ) );
}

/* A copy of at most maximum bytes allocated by x_xgrab() */
char *x_strndup( const char *text, size_t maximum )
{
   size_t length = x_strnlen( text, maximum );
   char *copy = ( char * )x_xgrab( length + 1 );

   memcpy( copy, text, length );
   copy[length] = '\0';

   return copy;
}

/* A copy without leading and trailing spaces */
char *x_strduptrim( const char *text )
{
   return x_strndup( text, x_strlentrim( text ) );
}

/* Is the text only white space? */
int x_strEmpty( const char *text, size_t length )
{
   size_t i;

   for( i = 0; i < length; ++i )
   {
      if( !s_charWhiteSpaceAscii( ( unsigned char )text[i] ) )
         return 0;
   }

   return 1;
}

/* The position (from 1) of sub in text; 0 when not found */
size_t x_strAt( const char *sub, size_t subLen, const char *text, size_t textLen )
{
   const char *from;
   const char *last;

   if( subLen == 0 || subLen > textLen )
      return 0;

   from = text;
   last = text + ( textLen - subLen );
   while( from <= last && ( from = ( const char * )memchr( from, sub[0], ( size_t )( last - from ) + 1 ) ) != NULL )
   {
      if( memcmp( from + 1, sub + 1, subLen - 1 ) == 0 )
         return ( size_t )( from - text ) + 1;

      ++from;
   }

   return 0;
}

/* The position (from 1) of the last sub in text; 0 when not found */
size_t x_strRAt( const char *sub, size_t subLen, const char *text, size_t textLen )
{
   size_t i;

   if( subLen == 0 || subLen > textLen )
      return 0;

   for( i = textLen - subLen + 1; i > 0; --i )
   {
      if( memcmp( text + i - 1, sub, subLen ) == 0 )
         return i;
   }

   return 0;
}

/* x_strAt() without case */
size_t x_strAtI( const char *sub, size_t subLen, const char *text, size_t textLen )
{
   size_t i;
   size_t j;

   if( subLen == 0 || subLen > textLen )
      return 0;

   for( i = 0; i <= textLen - subLen; ++i )
   {
      for( j = 0; j < subLen; ++j )
      {
         if( s_charLowerAscii( ( unsigned char )text[i + j] ) != s_charLowerAscii( ( unsigned char )sub[j] ) )
            break;
      }

      if( j == subLen )
         return i + 1;
   }

   return 0;
}

/* Copy at most length bytes and a zero */
char *x_strncpy( char *dest, const char *source, size_t length )
{
   size_t i = 0;

   while( i < length && source[i] != '\0' )
   {
      dest[i] = source[i];
      ++i;
   }

   dest[i] = '\0';

   return dest;
}

/* Append at most up to length bytes in all */
char *x_strncat( char *dest, const char *source, size_t maximum )
{
   size_t length = x_strnlen( dest, maximum );

   if( length < maximum )
      x_strncpy( dest + length, source, maximum - length );
   else
      dest[maximum] = '\0';

   return dest;
}

/* Copy without trailing spaces */
char *x_strncpyTrim( char *dest, const char *source, size_t maximum )
{
   size_t length;

   x_strncpy( dest, source, maximum );
   length = x_strRTrimLen( dest, x_strnlen( dest, maximum ), 0 );
   dest[length] = '\0';

   return dest;
}

/* Copy in lower case (A to Z) */
char *x_strncpyLower( char *dest, const char *source, size_t length )
{
   size_t i = 0;

   while( i < length && source[i] != '\0' )
   {
      dest[i] = ( char )s_charLowerAscii( ( unsigned char )source[i] );
      ++i;
   }

   dest[i] = '\0';

   return dest;
}

/* Copy in upper case (a to z) */
char *x_strncpyUpper( char *dest, const char *source, size_t length )
{
   size_t i = 0;

   while( i < length && source[i] != '\0' )
   {
      dest[i] = ( char )s_charUpperAscii( ( unsigned char )source[i] );
      ++i;
   }

   dest[i] = '\0';

   return dest;
}

/* Copy in upper case without trailing spaces */
char *x_strncpyUpperTrim( char *dest, const char *source, size_t maximum )
{
   size_t length;

   x_strncpyUpper( dest, source, maximum );
   length = x_strRTrimLen( dest, x_strnlen( dest, maximum ), 0 );
   dest[length] = '\0';

   return dest;
}

/* The text without leading spaces; *length gets the new length */
const char *x_strLTrim( const char *text, size_t *length )
{
   while( *length > 0 && s_charWhiteSpaceAscii( ( unsigned char )*text ) )
   {
      ++text;
      --*length;
   }

   return text;
}

/* ---------------------------------------------------------------------------------------------
   UTF-8 and platform text
   --------------------------------------------------------------------------------------------- */

/* A code point, or U+FFFD for a surrogate or a value above U+10FFFF */
static uint32_t s_unicodeScalar( uint32_t codepoint )
{
   return IIF( codepoint <= 0x10FFFF && !( codepoint >= 0xD800 && codepoint <= 0xDFFF ), codepoint, 0xFFFD );
}

/* The line end of the operating system */
const char *x_eol( void )
{
#if X_OS_WINDOWS
   return "\r\n";
#else
   return "\n";
#endif
}

/* The line end used by a text: CR LF, LF or CR; the line end of the system when it has none */
const char *x_eolDetect( const char *text, size_t length )
{
   int lf = 0;
   int cr = 0;
   size_t i;

   for( i = 0; i < length; ++i )
   {
      if( text[i] == '\r' && i + 1 < length && text[i + 1] == '\n' )
         return "\r\n";

      if( text[i] == '\n' )
         lf = 1;
      else if( text[i] == '\r' )
         cr = 1;
   }

   if( lf )
      return "\n";

   if( cr )
      return "\r";

   return x_eol();
}

/* The screen character of a control code; other characters stay */
uint16_t x_u16Ctrl( uint16_t character )
{
   if( character < 32 )
      return s_controlCharacters[character];

   return IIF( character == 0x007F, 0x2302, character );
}

/* The number of UTF-8 bytes of a code point */
size_t x_utf8CharSize( uint32_t codepoint )
{
   codepoint = s_unicodeScalar( codepoint );
   if( codepoint < 0x80 )
      return 1;

   if( codepoint < 0x800 )
      return 2;

   return IIF( codepoint < 0x10000, 3, 4 );
}

/* Write a code point as UTF-8; NULL destination only measures; returns the number of bytes */
size_t x_utf8Encode( char *destination, uint32_t codepoint )
{
   size_t size;

   codepoint = s_unicodeScalar( codepoint );
   size = x_utf8CharSize( codepoint );
   if( destination == NULL )
      return size;

   if( size == 1 )
      destination[0] = ( char )codepoint;
   else if( size == 2 )
   {
      destination[0] = ( char )( 0xC0 | codepoint >> 6 );
      destination[1] = ( char )( 0x80 | ( codepoint & 0x3F ) );
   }
   else if( size == 3 )
   {
      destination[0] = ( char )( 0xE0 | codepoint >> 12 );
      destination[1] = ( char )( 0x80 | ( codepoint >> 6 & 0x3F ) );
      destination[2] = ( char )( 0x80 | ( codepoint & 0x3F ) );
   }
   else
   {
      destination[0] = ( char )( 0xF0 | codepoint >> 18 );
      destination[1] = ( char )( 0x80 | ( codepoint >> 12 & 0x3F ) );
      destination[2] = ( char )( 0x80 | ( codepoint >> 6 & 0x3F ) );
      destination[3] = ( char )( 0x80 | ( codepoint & 0x3F ) );
   }

   return size;
}

/* Read one UTF-8 character at *offset */
int x_utf8Decode( const char *source, size_t length, size_t *offset, uint32_t *codepoint )
{
   const unsigned char *bytes = ( const unsigned char * )source;
   size_t index;
   uint32_t value;
   uint32_t minimum;
   unsigned int continuationCount;
   unsigned int continuation;

   if( source == NULL || offset == NULL || codepoint == NULL || *offset >= length )
      return 0;

   index = *offset;
   value = bytes[index++];
   if( value < 0x80 )
   {
      *offset = index;
      *codepoint = value;
      return 1;
   }

   if( value >= 0xC2 && value <= 0xDF )
   {
      value &= 0x1F;
      minimum = 0x80;
      continuationCount = 1;
   }
   else if( value >= 0xE0 && value <= 0xEF )
   {
      value &= 0x0F;
      minimum = 0x800;
      continuationCount = 2;
   }
   else if( value >= 0xF0 && value <= 0xF4 )
   {
      value &= 0x07;
      minimum = 0x10000;
      continuationCount = 3;
   }
   else
   {
      *offset = index;
      *codepoint = 0xFFFD;
      return 0;
   }

   if( length - index < continuationCount )
   {
      *offset = index;
      *codepoint = 0xFFFD;
      return 0;
   }

   for( continuation = 0; continuation < continuationCount; ++continuation )
   {
      unsigned char byte = bytes[index + continuation];

      if( ( byte & 0xC0 ) != 0x80 )
      {
         *offset = index;
         *codepoint = 0xFFFD;
         return 0;
      }

      value = value << 6 | ( byte & 0x3F );
   }

   if( value < minimum || value > 0x10FFFF || ( value >= 0xD800 && value <= 0xDFFF ) )
   {
      *offset = index;
      *codepoint = 0xFFFD;
      return 0;
   }

   *offset = index + continuationCount;
   *codepoint = value;

   return 1;
}

/* Is the text valid UTF-8? */
int x_utf8Validate( const char *source, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( source == NULL )
      return length == 0;

   while( offset < length )
   {
      if( !x_utf8Decode( source, length, &offset, &codepoint ) )
         return 0;
   }

   return 1;
}

/* Is the number a code point that can be written as UTF-8? */
static int s_utf8ScalarNumber( double number, uint32_t *codepoint )
{
   if( !( number >= 0 && number <= 0x10FFFF ) )
      return 0;

   *codepoint = ( uint32_t )number;

   return number == *codepoint && ( *codepoint < 0xD800 || *codepoint > 0xDFFF );
}

/* The bytes first..after of the character at a position (from 1); 0 outside the text, -1 for broken UTF-8 */
static int s_utf8Character( const char *text, size_t length, double requested, size_t *first, size_t *after,
                            uint32_t *codepoint )
{
   size_t offset = 0, position;

   if( !( requested >= 1 && requested < ( double )SIZE_MAX ) || requested >= ( double )length + 1 )
      return 0;

   position = ( size_t )requested;
   while( offset < length )
   {
      *first = offset;
      if( !x_utf8Decode( text, length, &offset, codepoint ) )
         return -1;

      if( --position == 0 )
      {
         *after = offset;
         return 1;
      }
   }

   return 0;
}

/* UTF8Chr(): the character of a code point */
void x_utf8Chr( X_CALL_CTX *ctx, double number )
{
   uint32_t codepoint;
   char result[4];

   X_ARGCHECK( ctx, s_utf8ScalarNumber( number, &codepoint ), "UTF8CHR" );

   x_retclen( ctx, result, x_utf8Encode( result, codepoint ) );
}

/* UTF8Asc(): the code point of the first character */
void x_utf8Asc( X_CALL_CTX *ctx, const char *text, size_t length )
{
   uint32_t codepoint = 0;
   size_t offset = 0;

   if( length && !x_utf8Decode( text, length, &offset, &codepoint ) )
   {
      x_errorRaiseNamed( ctx->result, 1102, "UTF8ASC" );
      return;
   }

   x_retnint( ctx, codepoint );
}

/* UPeek(): the code point of the character at a position, 0 outside the text */
void x_utf8Peek( X_CALL_CTX *ctx, const char *text, size_t length, double position )
{
   uint32_t codepoint = 0;
   size_t first, after;
   int found = s_utf8Character( text, length, position, &first, &after, &codepoint );

   X_ARGCHECK( ctx, found >= 0, "UPEEK" );
   x_retnint( ctx, IIF( found, codepoint, 0 ) );
}

/* UPoke(): the character at a position replaced by a code point */
void x_utf8Poke( X_CALL_CTX *ctx, const char *text, size_t length, double position, double number )
{
   uint32_t codepoint, previous;
   size_t first, after, encoded, total;
   char *result;
   int found;

   X_ARGCHECK( ctx, s_utf8ScalarNumber( number, &codepoint ), "UPOKE" );
   found = s_utf8Character( text, length, position, &first, &after, &previous );
   X_ARGCHECK( ctx, found >= 0, "UPOKE" );
   if( !found )
   {
      x_retclen( ctx, text, length );
      return;
   }

   encoded = x_utf8CharSize( codepoint );
   total = length - ( after - first );
   X_ARGCHECK( ctx, encoded <= SIZE_MAX - total - 1, "UPOKE" );
   total += encoded;
   result = ( char * )x_xgrab( total + 1 );
   memcpy( result, text, first );
   x_utf8Encode( result + first, codepoint );
   memcpy( result + first + encoded, text + after, length - after );
   result[total] = '\0';
   x_storclen( ctx, result, total, 1 );
   x_retclen_buffer( ctx, result, total );
}

/* The number of characters of a UTF-8 text; a broken byte counts as one character */
size_t x_utf8Length( const char *source, size_t length )
{
   size_t offset = 0;
   size_t count = 0;
   uint32_t codepoint;

   if( source == NULL )
      return 0;

   while( offset < length )
   {
      x_utf8Decode( source, length, &offset, &codepoint );
      ++count;
   }

   return count;
}

/* The byte offset of character count (from 0); the length when the text is shorter */
size_t x_utf8Offset( const char *source, size_t length, size_t count )
{
   size_t offset = 0;
   uint32_t codepoint;

   while( count > 0 && offset < length )
   {
      x_utf8Decode( source, length, &offset, &codepoint );
      --count;
   }

   return offset;
}

/* USubStr(): characters from start; a negative start counts from the end */
void x_utf8SubStr( X_CALL_CTX *ctx, const char *text, size_t length, int64_t start, int hasCount, int64_t count )
{
   int64_t chars = ( int64_t )x_utf8Length( text, length );
   size_t first;

   if( start < 0 )
      start = IIF( chars + start + 1 < 1, 1, chars + start + 1 );
   else if( start == 0 )
      start = 1;

   if( start > chars )
   {
      x_retclen( ctx, "", 0 );
      return;
   }

   if( !hasCount || count > chars - ( start - 1 ) )
      count = chars - ( start - 1 );
   else if( count < 0 )
      count = 0;

   first = x_utf8Offset( text, length, ( size_t )( start - 1 ) );
   x_retclen( ctx, text + first, x_utf8Offset( text + first, length - first, ( size_t )count ) );
}

/* ULeft(): the first count characters */
void x_utf8Left( X_CALL_CTX *ctx, const char *text, size_t length, int64_t count )
{
   x_retclen( ctx, text, IIF( count <= 0, 0, x_utf8Offset( text, length, ( size_t )count ) ) );
}

/* URight(): the last count characters */
void x_utf8Right( X_CALL_CTX *ctx, const char *text, size_t length, int64_t count )
{
   size_t chars = x_utf8Length( text, length );
   size_t first;

   if( count <= 0 )
      first = length;
   else if( ( uint64_t )count >= chars )
      first = 0;
   else
      first = x_utf8Offset( text, length, chars - ( size_t )count );

   x_retclen( ctx, text + first, length - first );
}

/* The Pad*() functions: the text cut or padded to width characters with one fill character */
void x_utf8Pad( X_CALL_CTX *ctx, const char *text, size_t length, int64_t width, const char *fill, size_t fillLength,
                int leftPad, int rightPad, const char *operation )
{
   size_t total = IIF( width < 0, 0, ( size_t )width );
   size_t chars = x_utf8Length( text, length );
   size_t fillBytes, padTotal, padLeft, size, i;
   char *buffer, *cursor;

   if( chars >= total )
   {
      x_retclen( ctx, text, x_utf8Offset( text, length, total ) );
      return;
   }

   if( fill == NULL || fillLength == 0 )
   {
      fill = " ";
      fillLength = 1;
   }

   fillBytes = x_utf8Offset( fill, fillLength, 1 );
   padTotal = total - chars;
   if( padTotal > ( SIZE_MAX - length - 1 ) / fillBytes )
   {
      x_errorRaiseNamed( ctx->result, 1102, operation );
      return;
   }

   if( leftPad && rightPad )
      padLeft = padTotal / 2;
   else if( leftPad )
      padLeft = padTotal;
   else
      padLeft = 0;

   size = length + padTotal * fillBytes;
   buffer = ( char * )x_xgrab( size + 1 );
   cursor = buffer;
   for( i = 0; i < padLeft; ++i, cursor += fillBytes )
      memcpy( cursor, fill, fillBytes );

   memcpy( cursor, text, length );
   cursor += length;
   for( i = padLeft; i < padTotal; ++i, cursor += fillBytes )
      memcpy( cursor, fill, fillBytes );

   *cursor = '\0';
   x_retclen_buffer( ctx, buffer, size );
}

/* UAt(): the character position (from 1) of search between the characters start and end; 0 when not found */
int64_t x_utf8At( const char *search, size_t searchLength, const char *text, size_t length, int64_t start,
                  int hasStart, int64_t end, int hasEnd )
{
   int64_t chars = ( int64_t )x_utf8Length( text, length );
   size_t first, last, from, found;
   uint32_t codepoint;

   start = IIF( !hasStart || start < 1, 1, start );
   end = IIF( !hasEnd || end > chars, chars, end );
   if( start > end )
      return 0;

   first = x_utf8Offset( text, length, ( size_t )( start - 1 ) );
   last = first + x_utf8Offset( text + first, length - first, ( size_t )( end - start + 1 ) );
   for( from = first; from < last && ( found = x_strAt( search, searchLength, text + from, last - from ) ) != 0; )
   {
      size_t at = from + found - 1;
      size_t offset = first;
      int64_t index = start;

      while( offset < at )
      {
         x_utf8Decode( text, length, &offset, &codepoint );
         ++index;
      }

      if( offset == at )
         return index;

      from = at + 1;
   }

   return 0;
}

/* URAt(): the character position (from 1) of the last search between the characters start and end */
void x_utf8RAt( X_CALL_CTX *ctx, const char *search, size_t searchLength, const char *text, size_t length,
                int64_t start, int hasStart, int64_t end, int hasEnd )
{
   int64_t chars;
   size_t first, last, found;

   X_ARGCHECK( ctx, x_utf8Validate( search, searchLength ) && x_utf8Validate( text, length ), "URAT" );
   chars = ( int64_t )x_utf8Length( text, length );
   start = IIF( !hasStart || start < 1, 1, start );
   end = IIF( !hasEnd || end > chars, chars, end );
   if( start > end )
   {
      x_retni( ctx, 0 );
      return;
   }

   first = x_utf8Offset( text, length, ( size_t )( start - 1 ) );
   last = first + x_utf8Offset( text + first, length - first, ( size_t )( end - start + 1 ) );
   found = x_strRAt( search, searchLength, text + first, last - first );
   x_retnint( ctx, IIF( found, start + ( int64_t )x_utf8Length( text + first, found - 1 ), 0 ) );
}

/* UStuff(): remove characters at start and insert a text there */
void x_utf8Stuff( X_CALL_CTX *ctx, const char *text, size_t length, int64_t start, int64_t remove, const char *insert,
                  size_t insertLength )
{
   int64_t chars = ( int64_t )x_utf8Length( text, length );
   int64_t head = start - 1;
   int64_t count = remove;
   size_t first, after, total;
   char *buffer;

   /* Start 0 inserts in front, a start outside the text appends */
   if( start == 0 )
      head = 0;
   else if( start < 0 || start > chars )
      head = chars;

   /* A negative count or one past the end removes the rest */
   if( remove < 0 || remove > chars - head )
      count = chars - head;

   first = x_utf8Offset( text, length, ( size_t )head );
   after = first + x_utf8Offset( text + first, length - first, ( size_t )count );
   total = first + insertLength + ( length - after );
   buffer = ( char * )x_xgrab( total + 1 );

   memcpy( buffer, text, first );
   memcpy( buffer + first, insert, insertLength );
   memcpy( buffer + first + insertLength, text + after, length - after );
   buffer[total] = '\0';
   x_retclen_buffer( ctx, buffer, total );
}

/* A little endian number of size bytes; missing bytes are 0 */
static uint64_t s_binRead( const char *text, size_t length, size_t size )
{
   uint64_t value = 0;
   size_t i;

   for( i = 0; i < size; ++i )
      value |= ( uint64_t )IIF( i < length, ( unsigned char )text[i], 0 ) << ( i * 8 );

   return value;
}

/* Return a number as size little endian bytes */
static void s_binReturn( X_CALL_CTX *ctx, uint64_t value, size_t size )
{
   char buffer[8];
   size_t i;

   for( i = 0; i < size; ++i )
      buffer[i] = ( char )( ( value >> ( i * 8 ) ) & 0xFF );

   x_retclen( ctx, buffer, size );
}

/* Bin2U(): 4 little endian bytes as a number */
uint32_t x_binUInt32( const char *text, size_t length )
{
   return ( uint32_t )s_binRead( text, length, 4 );
}

/* 4 bytes as a FLOAT32 */
double x_binFloat32( const char *text, size_t length )
{
   uint32_t bits = ( uint32_t )s_binRead( text, length, 4 );
   float value;

   memcpy( &value, &bits, sizeof( value ) );

   return value;
}

/* 8 bytes as a FLOAT64 */
double x_binFloat64( const char *text, size_t length )
{
   uint64_t bits = s_binRead( text, length, 8 );
   double value;

   memcpy( &value, &bits, sizeof( value ) );

   return value;
}

/* U2Bin(): a number as 4 little endian bytes */
void x_binRetUInt32( X_CALL_CTX *ctx, uint32_t value )
{
   s_binReturn( ctx, value, 4 );
}

/* A FLOAT32 as 4 bytes */
void x_binRetFloat32( X_CALL_CTX *ctx, double value )
{
   float single = ( float )value;
   uint32_t bits;

   memcpy( &bits, &single, sizeof( bits ) );
   s_binReturn( ctx, bits, 4 );
}

/* A FLOAT64 as 8 bytes */
void x_binRetFloat64( X_CALL_CTX *ctx, double value )
{
   uint64_t bits;

   memcpy( &bits, &value, sizeof( bits ) );
   s_binReturn( ctx, bits, 8 );
}

/* A UTF-8 text as screen cells; returns the number of cells */
size_t x_utf8ToU16( const char *source, size_t length, uint16_t *destination, size_t capacity )
{
   size_t offset = 0;
   size_t count = 0;
   uint32_t codepoint;

   if( source == NULL )
      return 0;

   while( offset < length )
   {
      x_utf8Decode( source, length, &offset, &codepoint );
      if( count < capacity && destination != NULL )
         destination[count] = ( uint16_t )IIF( codepoint <= 0xFFFF, codepoint, 0xFFFD );

      ++count;
   }

   return count;
}

/* A UTF-8 text as UTF-16; returns the number of units */
size_t x_utf8ToUtf16( const char *source, size_t length, uint16_t *destination, size_t capacity )
{
   size_t offset = 0;
   size_t count = 0;
   uint32_t codepoint;

   if( source == NULL )
      return 0;

   while( offset < length )
   {
      x_utf8Decode( source, length, &offset, &codepoint );
      if( codepoint <= 0xFFFF )
      {
         if( count < capacity && destination != NULL )
            destination[count] = ( uint16_t )codepoint;

         ++count;
      }
      else
      {
         uint32_t pair = codepoint - 0x10000;

         if( count + 1 < capacity && destination != NULL )
         {
            destination[count] = ( uint16_t )( 0xD800 | pair >> 10 );
            destination[count + 1] = ( uint16_t )( 0xDC00 | ( pair & 0x3FF ) );
         }

         count += 2;
      }
   }

   return count;
}

/* A UTF-16 text as UTF-8; a lone surrogate becomes U+FFFD; returns the number of bytes */
size_t x_utf16ToUtf8( const uint16_t *source, size_t length, char *destination, size_t capacity )
{
   size_t sourceIndex;
   size_t targetIndex = 0;

   if( source == NULL )
      return 0;

   for( sourceIndex = 0; sourceIndex < length; ++sourceIndex )
   {
      uint32_t codepoint = source[sourceIndex];
      uint32_t next = IIF( sourceIndex + 1 < length, source[sourceIndex + 1], 0 );
      int highSurrogate = codepoint >= 0xD800 && codepoint <= 0xDBFF;
      int lowSurrogateNext = next >= 0xDC00 && next <= 0xDFFF;
      size_t size;

      if( highSurrogate && lowSurrogateNext )
      {
         codepoint = 0x10000 + ( ( codepoint - 0xD800 ) << 10 ) + ( next - 0xDC00 );
         ++sourceIndex;
      }
      else if( codepoint >= 0xD800 && codepoint <= 0xDFFF )
         codepoint = 0xFFFD;

      size = x_utf8CharSize( codepoint );
      if( targetIndex + size <= capacity && destination != NULL )
         x_utf8Encode( destination + targetIndex, codepoint );

      targetIndex += size;
   }

   return targetIndex;
}

/* A UTF-16 copy with a zero at the end, allocated by x_xgrab() */
uint16_t *x_utf8ToUtf16Alloc( const char *source, size_t length, size_t *resultLength )
{
   size_t count = x_utf8ToUtf16( source, length, NULL, 0 );
   uint16_t *result = ( uint16_t * )x_xgrabArray( count + 1, sizeof( uint16_t ) );

   x_utf8ToUtf16( source, length, result, count );
   result[count] = 0;
   if( resultLength != NULL )
      *resultLength = count;

   return result;
}

/* A UTF-8 copy with a zero at the end, allocated by x_xgrab() */
char *x_utf16ToUtf8Alloc( const uint16_t *source, size_t length, size_t *resultLength )
{
   size_t count = x_utf16ToUtf8( source, length, NULL, 0 );
   char *result = ( char * )x_xgrabArray( count + 1, sizeof( char ) );

   x_utf16ToUtf8( source, length, result, count );
   result[count] = '\0';
   if( resultLength != NULL )
      *resultLength = count;

   return result;
}

/* The UTF-8 text a key types; 0 bytes for a key that types nothing */
size_t x_inkeyKeyText( int key, char *text )
{
   int character = X_INKEY_ISCHAR( key ) || X_INKEY_ISUNICODE( key );
   int plain = X_INKEY_VALUE( key ) >= 128 || !( X_INKEY_FLAGS( key ) & ( KF_CTRL | KF_ALT ) );
   int value;

   if( character && plain )
      value = X_INKEY_VALUE( key );
   else
   {
      value = x_inkeyKeyStd( key );
      if( value >= 128 )
         return 0;
   }

   return IIF( value >= 32 && value != 127, x_utf8Encode( text, ( uint32_t )value ), 0 );
}

/* ---------------------------------------------------------------------------------------------
   Letter case
   --------------------------------------------------------------------------------------------- */

/* The uppercase pair of a code point */
uint32_t x_utf8UpperChar( uint32_t codepoint )
{
   size_t i;

   if( codepoint < 0x80 )
      return IIF( codepoint >= 'a' && codepoint <= 'z', codepoint - 32, codepoint );

   /* Lowercase letters whose uppercase pair lies outside the ranges */
   switch( codepoint )
   {
   case 0x00B5:
      return 0x039C;

   case 0x0131:
      return 0x0049;

   case 0x017F:
      return 0x0053;

   case 0x03C2:
      return 0x03A3;
   }

   for( i = 0; i < sizeof( s_caseRanges ) / sizeof( s_caseRanges[0] ); ++i )
   {
      const X_CASE_RANGE *range = &s_caseRanges[i];
      int64_t upper = ( int64_t )codepoint - range->delta;

      if( upper >= range->first && upper <= range->last && ( upper - range->first ) % range->step == 0 )
         return ( uint32_t )upper;
   }

   return codepoint;
}

/* The lowercase pair of a code point */
uint32_t x_utf8LowerChar( uint32_t codepoint )
{
   size_t i;

   if( codepoint < 0x80 )
      return IIF( codepoint >= 'A' && codepoint <= 'Z', codepoint + 32, codepoint );

   if( codepoint == 0x0130 )
      return 0x0069;

   for( i = 0; i < sizeof( s_caseRanges ) / sizeof( s_caseRanges[0] ); ++i )
   {
      const X_CASE_RANGE *range = &s_caseRanges[i];

      if( codepoint >= range->first && codepoint <= range->last && ( codepoint - range->first ) % range->step == 0 )
         return ( uint32_t )( ( int64_t )codepoint + range->delta );
   }

   return codepoint;
}

/* Convert a text to one case and return its new length; destination holds at least length bytes. Broken UTF-8 bytes
   are copied unchanged, so binary data and UTF-8 text stay intact. */
size_t x_utf8Case( char *destination, const char *source, size_t length, int upper )
{
   size_t offset = 0;
   size_t first;
   size_t written = 0;
   uint32_t codepoint;

   while( offset < length )
   {
      first = offset;
      if( x_utf8Decode( source, length, &offset, &codepoint ) )
      {
         codepoint = IIF( upper, x_utf8UpperChar( codepoint ), x_utf8LowerChar( codepoint ) );
         written += x_utf8Encode( destination + written, codepoint );
      }
      else
         destination[written++] = source[first];
   }

   return written;
}

/* Is the code point a letter of the supported alphabets? */
static int s_utf8IsLetter( uint32_t codepoint )
{
   size_t i;

   for( i = 0; i < sizeof( s_letterRanges ) / sizeof( s_letterRanges[0] ); ++i )
   {
      if( codepoint >= s_letterRanges[i][0] && codepoint <= s_letterRanges[i][1] )
         return 1;
   }

   return 0;
}

/* IsAlpha(), IsAlNum(), IsUpper() and IsLower() test the first character of a text */
int x_utf8IsAlpha( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   return x_utf8Decode( text, length, &offset, &codepoint ) && s_utf8IsLetter( codepoint );
}

/* IsAlNum(): a letter or a digit */
int x_utf8IsAlnum( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( !x_utf8Decode( text, length, &offset, &codepoint ) )
      return 0;

   return s_utf8IsLetter( codepoint ) || ( codepoint >= '0' && codepoint <= '9' );
}

/* IsUpper() */
int x_utf8IsUpper( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   return x_utf8Decode( text, length, &offset, &codepoint ) && x_utf8LowerChar( codepoint ) != codepoint;
}

/* IsLower() */
int x_utf8IsLower( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( !x_utf8Decode( text, length, &offset, &codepoint ) )
      return 0;

   /* Sharp s has no single uppercase letter */
   return x_utf8UpperChar( codepoint ) != codepoint || codepoint == 0x00DF;
}

/* AChoice(): does the text start with the character of the key, in either case */
int x_inkeyStartsWith( int key, const char *text, size_t length )
{
   char keyText[4];
   size_t keyLength = x_inkeyKeyText( key, keyText );
   size_t offset = 0;
   uint32_t keyCodepoint, codepoint;

   if( keyLength == 0 || !x_utf8Decode( keyText, keyLength, &offset, &keyCodepoint ) )
      return 0;

   offset = 0;
   if( !x_utf8Decode( text, length, &offset, &codepoint ) )
      return 0;

   return x_utf8UpperChar( codepoint ) == x_utf8UpperChar( keyCodepoint );
}

/* ---------------------------------------------------------------------------------------------
   Hex and Base64
   --------------------------------------------------------------------------------------------- */

/* The value of a hex digit; -1 for another character */
static int s_hexValue( char c )
{
   if( c >= '0' && c <= '9' )
      return c - '0';

   if( c >= 'A' && c <= 'F' )
      return c - 'A' + 10;

   if( c >= 'a' && c <= 'f' )
      return c - 'a' + 10;

   return -1;
}

/* The value of a Base64 character, also of the URL alphabet; -1 for another character */
static int s_base64Value( char c )
{
   if( c >= 'A' && c <= 'Z' )
      return c - 'A';

   if( c >= 'a' && c <= 'z' )
      return c - 'a' + 26;

   if( c >= '0' && c <= '9' )
      return c - '0' + 52;

   if( c == '+' || c == '-' )
      return 62;

   if( c == '/' || c == '_' )
      return 63;

   return -1;
}

/* Upper case hex digits of an unsigned 64-bit value, with leading zeros up to width; a longer value is not cut */
char *x_numToHex( uint64_t value, int width, size_t *resultLength )
{
   static const char digits[] = "0123456789ABCDEF";
   char buffer[16];
   size_t count = 0, size, i;
   char *result;

   do
   {
      buffer[count++] = digits[value & 0xF];
      value >>= 4;
   }
   while( value != 0 );
   size = IIF( width > 0 && ( size_t )width > count, ( size_t )width, count );
   result = ( char * )x_xgrab( size + 1 );
   for( i = 0; i < size; ++i )
      result[i] = IIF( i < size - count, '0', buffer[size - 1 - i] );

   result[size] = '\0';
   *resultLength = size;

   return result;
}

/* ---------------------------------------------------------------------------------------------
   Values as text: CStr(), ValToPrgExp() and XToC()
   --------------------------------------------------------------------------------------------- */

/* Append bytes */
static void s_textAdd( X_TEXT *text, const char *data, size_t length )
{
   if( text->length + length + 1 > text->size )
   {
      text->size = ( text->length + length + 1 ) * 2;
      text->data = ( char * )x_xrealloc( text->data, text->size );
   }

   memcpy( text->data + text->length, data, length );
   text->length += length;
   text->data[text->length] = '\0';
}

/* Append a C string */
static void s_textAddC( X_TEXT *text, const char *data )
{
   s_textAdd( text, data, strlen( data ) );
}

/* The built text and its length */
static char *s_textEnd( X_TEXT *text, size_t *length )
{
   if( text->data == NULL )
      s_textAdd( text, "", 0 );

   *length = text->length;

   return text->data;
}

/* A number as Str() writes it; width 10 is Str() without a length, 0 is the bare number */
static void s_textNumber( X_TEXT *text, const X_ITEM *item, int width )
{
   char buffer[64];
   int size;

   if( X_IS_UINT64( item ) )
      size = snprintf( buffer, sizeof( buffer ), "%*llu", width, ( unsigned long long )item->u.unsignedInteger );
   else if( X_IS_INTEGER( item ) )
      size = snprintf( buffer, sizeof( buffer ), "%*lld", width, ( long long )item->u.integer );
   else
      size = snprintf( buffer, sizeof( buffer ), "%*.15g", width, item->u.dbl );

   s_textAdd( text, buffer, ( size_t )size );
}

/* A date as DToS() writes it: YYYYMMDD, 8 spaces for an empty date */
static void s_textDate( X_TEXT *text, const X_ITEM *item )
{
   char buffer[9];

   s_textAdd( text, x_dateToString( ( long )item->u.integer, buffer ), 8 );
}

/* Arrays, hashes, objects, blocks and pointers as CStr() describes them */
static void s_textLabel( X_TEXT *text, const X_ITEM *item )
{
   char buffer[64];
   char *hex;
   size_t length;

   if( X_IS_HASH( item ) )
   {
      snprintf( buffer, sizeof( buffer ), "{ Hash of %zu Items }", x_hashLen( item ) );
      s_textAddC( text, buffer );
   }
   else if( X_IS_OBJECT( item ) )
   {
      s_textAddC( text, "{ " );
      s_textAddC( text, x_objGetClsName( item ) );
      s_textAddC( text, " Object }" );
   }
   else if( X_IS_ARRAY( item ) )
   {
      snprintf( buffer, sizeof( buffer ), "{ Array of %lld Items }", ( long long )x_arrayLen( item ) );
      s_textAddC( text, buffer );
   }
   else if( X_IS_BLOCK( item ) )
      s_textAddC( text, "{|| Block }" );
   else
   {
      hex = x_numToHex( ( uint64_t )( uintptr_t )item->u.pointer, 0, &length );
      s_textAdd( text, hex, length );
      x_xfree( hex );
   }
}

/* CStr(): any value as a text for the screen or a log */
char *x_valToCStr( const X_ITEM *item, size_t *length )
{
   X_TEXT text = { NULL, 0, 0 };

   if( X_IS_NIL( item ) )
      s_textAddC( &text, "NIL" );
   else if( X_IS_STRING( item ) )
      s_textAdd( &text, item->u.string.data, item->u.string.len );
   else if( X_IS_NUMERIC( item ) )
      s_textNumber( &text, item, 10 );
   else if( X_IS_DATE( item ) )
      s_textDate( &text, item );
   else if( X_IS_LOGICAL( item ) )
      s_textAddC( &text, IIF( item->u.logical, ".T.", ".F." ) );
   else
      s_textLabel( &text, item );

   return s_textEnd( &text, length );
}

/* A string literal: printable parts in quotes, control characters as Chr( n ), joined with + */
static void s_textString( X_TEXT *text, const char *data, size_t length )
{
   size_t i = 0, start;
   char buffer[16];

   if( length == 0 )
      s_textAddC( text, "\"\"" );

   while( i < length )
   {
      if( i > 0 )
         s_textAddC( text, " + " );

      if( ( unsigned char )data[i] < 32 || data[i] == 127 )
      {
         snprintf( buffer, sizeof( buffer ), "Chr( %d )", ( unsigned char )data[i++] );
         s_textAddC( text, buffer );
         continue;
      }

      start = i;
      while( i < length && ( unsigned char )data[i] >= 32 && data[i] != 127 )
         ++i;

      if( !memchr( data + start, '"', i - start ) )
      {
         s_textAddC( text, "\"" );
         s_textAdd( text, data + start, i - start );
         s_textAddC( text, "\"" );
      }
      else if( !memchr( data + start, '\'', i - start ) )
      {
         s_textAddC( text, "'" );
         s_textAdd( text, data + start, i - start );
         s_textAddC( text, "'" );
      }
      else
      {
         s_textAddC( text, "e\"" );
         for( ; start < i; ++start )
         {
            if( data[start] == '"' || data[start] == '\\' )
               s_textAddC( text, "\\" );

            s_textAdd( text, data + start, 1 );
         }

         s_textAddC( text, "\"" );
      }
   }
}

/* Write a value as an expression */
static void s_textPrgExp( X_TEXT *text, const X_ITEM *item, const X_TEXT_PARENT *parent )
{
   X_TEXT_PARENT self = { NULL, parent };
   const X_TEXT_PARENT *walk;
   size_t i, count;

   if( X_IS_NIL( item ) )
      s_textAddC( text, "NIL" );
   else if( X_IS_STRING( item ) )
      s_textString( text, item->u.string.data, item->u.string.len );
   else if( X_IS_NUMERIC( item ) )
      s_textNumber( text, item, 0 );
   else if( X_IS_DATE( item ) )
   {
      s_textAddC( text, "SToD( \"" );
      if( item->u.integer != 0 )
         s_textDate( text, item );

      s_textAddC( text, "\" )" );
   }
   else if( X_IS_LOGICAL( item ) )
      s_textAddC( text, IIF( item->u.logical, ".T.", ".F." ) );
   else if( X_IS_POINTER( item ) )
   {
      s_textAddC( text, "0x" );
      s_textLabel( text, item );
   }
   else if( X_IS_OBJECT( item ) || X_IS_BLOCK( item ) )
      s_textLabel( text, item );
   else
   {
      /* An array or a hash inside itself cannot be written as an expression */
      for( walk = parent; walk != NULL; walk = walk->parent )
      {
         if( walk->container == item->u.array )
         {
            s_textAddC( text, "NIL" );
            return;
         }
      }

      self.container = item->u.array;
      if( X_IS_HASH( item ) )
      {
         count = x_hashLen( item );
         s_textAddC( text, IIF( count, "{ ", "{ =>" ) );
         for( i = 1; i <= count; ++i )
         {
            s_textAddC( text, IIF( i > 1, ", ", "" ) );
            s_textPrgExp( text, x_hashKeyAt( item, i ), &self );
            s_textAddC( text, " => " );
            s_textPrgExp( text, x_hashValueAt( item, i ), &self );
         }

         s_textAddC( text, " }" );
      }
      else
      {
         count = x_arrayLen( item );
         s_textAddC( text, IIF( count, "{ ", "{" ) );
         for( i = 1; i <= count; ++i )
         {
            s_textAddC( text, IIF( i > 1, ", ", "" ) );
            s_textPrgExp( text, x_arrayGetItemPtr( item, i ), &self );
         }

         s_textAddC( text, IIF( count, " }", "}" ) );
      }
   }
}

/* ValToPrgExp(): a value as an expression that gives the value again; not for objects and blocks */
char *x_valToPrgExp( const X_ITEM *item, size_t *length )
{
   X_TEXT text = { NULL, 0, 0 };

   s_textPrgExp( &text, item, NULL );

   return s_textEnd( &text, length );
}

/* Upper case hex digits of every byte, with the separator between bytes */
char *x_hexEncode( const char *data, size_t length, const char *separator, size_t separatorLength,
                   size_t *resultLength )
{
   static const char digits[] = "0123456789ABCDEF";
   size_t size = length * 2 + IIF( length > 0, ( length - 1 ) * separatorLength, 0 );
   char *result = ( char * )x_xgrab( size + 1 );
   char *out = result;
   size_t i;

   for( i = 0; i < length; i++ )
   {
      if( i > 0 && separatorLength > 0 )
      {
         memcpy( out, separator, separatorLength );
         out += separatorLength;
      }

      *out++ = digits[( unsigned char )data[i] >> 4];
      *out++ = digits[( unsigned char )data[i] & 0x0F];
   }

   *out = '\0';
   *resultLength = size;

   return result;
}

/* Bytes from pairs of hex digits; characters that are not hex digits are skipped */
char *x_hexDecode( const char *text, size_t length, size_t *resultLength )
{
   char *result = ( char * )x_xgrab( length / 2 + 1 );
   size_t count = 0;
   int high = -1;
   size_t i;

   for( i = 0; i < length; i++ )
   {
      int value = s_hexValue( text[i] );

      if( value < 0 )
         continue;

      if( high < 0 )
         high = value;
      else
      {
         result[count++] = ( char )( ( high << 4 ) | value );
         high = -1;
      }
   }

   result[count] = '\0';
   *resultLength = count;

   return result;
}

/* Standard Base64 with padding, in one line */
char *x_base64Encode( const char *data, size_t length, size_t *resultLength )
{
   size_t size = ( length + 2 ) / 3 * 4;
   char *result = ( char * )x_xgrab( size + 1 );
   const unsigned char *in = ( const unsigned char * )data;
   char *out = result;
   size_t i;

   for( i = 0; i + 2 < length; i += 3 )
   {
      *out++ = s_base64[in[i] >> 2];
      *out++ = s_base64[( ( in[i] & 0x03 ) << 4 ) | ( in[i + 1] >> 4 )];
      *out++ = s_base64[( ( in[i + 1] & 0x0F ) << 2 ) | ( in[i + 2] >> 6 )];
      *out++ = s_base64[in[i + 2] & 0x3F];
   }

   if( i < length )
   {
      *out++ = s_base64[in[i] >> 2];
      if( i + 1 < length )
      {
         *out++ = s_base64[( ( in[i] & 0x03 ) << 4 ) | ( in[i + 1] >> 4 )];
         *out++ = s_base64[( in[i + 1] & 0x0F ) << 2];
      }
      else
      {
         *out++ = s_base64[( in[i] & 0x03 ) << 4];
         *out++ = '=';
      }

      *out++ = '=';
   }

   *out = '\0';
   *resultLength = size;

   return result;
}

/* Base64 and its URL variant; line breaks and other characters outside the alphabet are skipped,
   decoding stops at the first '=' */
char *x_base64Decode( const char *text, size_t length, size_t *resultLength )
{
   char *result = ( char * )x_xgrab( length / 4 * 3 + 3 );
   size_t count = 0;
   uint32_t bits = 0;
   int filled = 0;
   size_t i;

   for( i = 0; i < length && text[i] != '='; i++ )
   {
      int value = s_base64Value( text[i] );

      if( value < 0 )
         continue;

      bits = ( bits << 6 ) | ( uint32_t )value;
      filled += 6;

      if( filled >= 8 )
      {
         filled -= 8;
         result[count++] = ( char )( ( bits >> filled ) & 0xFF );
      }
   }

   result[count] = '\0';
   *resultLength = count;

   return result;
}

/* ---------------------------------------------------------------------------------------------
   MD5 (RFC 1321)
   --------------------------------------------------------------------------------------------- */

/* One block of 64 bytes */
static void s_md5Block( uint32_t state[4], const unsigned char block[64] )
{
   uint32_t words[16];
   uint32_t a = state[0];
   uint32_t b = state[1];
   uint32_t c = state[2];
   uint32_t d = state[3];
   int i;

   /* The block as 16 little endian words */
   for( i = 0; i < 16; ++i )
   {
      const unsigned char *bytes = block + i * 4;

      words[i] = ( uint32_t )bytes[0] | ( ( uint32_t )bytes[1] << 8 );
      words[i] |= ( ( uint32_t )bytes[2] << 16 ) | ( ( uint32_t )bytes[3] << 24 );
   }

   for( i = 0; i < 64; ++i )
   {
      uint32_t f;
      int g;

      if( i < 16 )
      {
         f = ( b & c ) | ( ~b & d );
         g = i;
      }
      else if( i < 32 )
      {
         f = ( d & b ) | ( ~d & c );
         g = ( 5 * i + 1 ) % 16;
      }
      else if( i < 48 )
      {
         f = b ^ c ^ d;
         g = ( 3 * i + 5 ) % 16;
      }
      else
      {
         f = c ^ ( b | ~d );
         g = ( 7 * i ) % 16;
      }

      f += a + s_md5Sine[i] + words[g];
      a = d;
      d = c;
      c = b;
      b += ( f << s_md5Shift[i] ) | ( f >> ( 32 - s_md5Shift[i] ) );
   }

   state[0] += a;
   state[1] += b;
   state[2] += c;
   state[3] += d;
}

/* Start a digest */
void x_md5Init( X_MD5 *md5 )
{
   md5->state[0] = 0x67452301;
   md5->state[1] = 0xEFCDAB89;
   md5->state[2] = 0x98BADCFE;
   md5->state[3] = 0x10325476;
   md5->length = 0;
}

/* Add data to a digest */
void x_md5Update( X_MD5 *md5, const void *data, size_t length )
{
   const unsigned char *bytes = ( const unsigned char * )data;
   size_t used = ( size_t )( md5->length % 64 );

   md5->length += length;
   while( length > 0 )
   {
      size_t take = IIF( 64 - used < length, 64 - used, length );

      memcpy( md5->buffer + used, bytes, take );
      used += take;
      bytes += take;
      length -= take;
      if( used == 64 )
      {
         s_md5Block( md5->state, md5->buffer );
         used = 0;
      }
   }
}

/* The digest as 32 lowercase hex digits and a zero byte */
void x_md5Final( X_MD5 *md5, char hex[33] )
{
   static const unsigned char padding[64] = { 0x80 };
   uint64_t bits = md5->length * 8;
   size_t used = ( size_t )( md5->length % 64 );
   unsigned char size[8];
   int i;

   for( i = 0; i < 8; ++i )
      size[i] = ( unsigned char )( bits >> ( 8 * i ) );

   x_md5Update( md5, padding, IIF( used < 56, 56 - used, 120 - used ) );
   x_md5Update( md5, size, 8 );
   for( i = 0; i < 16; ++i )
   {
      unsigned char byte = ( unsigned char )( md5->state[i / 4] >> ( 8 * ( i % 4 ) ) );

      hex[i * 2] = "0123456789abcdef"[byte >> 4];
      hex[i * 2 + 1] = "0123456789abcdef"[byte & 15];
   }

   hex[32] = '\0';
}

/* ---------------------------------------------------------------------------------------------
   Character sort and ranges: CharSort(), RangeRem() and RangeRepl()
   --------------------------------------------------------------------------------------------- */

/* qsort() order of CharSort() */
static int s_charSortCompare( const void *a, const void *b )
{
   const X_CHARSORT_ITEM *first = ( const X_CHARSORT_ITEM * )a;
   const X_CHARSORT_ITEM *second = ( const X_CHARSORT_ITEM * )b;
   int result = 0;
   size_t i;

   /* The characters compare by their code */
   for( i = 0; i < first->compare && result == 0; ++i )
      result = ( first->key[i] > second->key[i] ) - ( first->key[i] < second->key[i] );

   if( first->descending )
      result = -result;

   return IIF( result != 0, result, ( first->index > second->index ) - ( first->index < second->index ) );
}

/* Sort count elements of element characters, which start skip characters into text, into result (a copy of
   text); compare characters from offset inside each element are compared by their code, and equal elements keep
   their order */
void x_charSort( uint32_t *result, const uint32_t *text, size_t skip, size_t count, size_t element, size_t compare,
                 size_t offset, int descending )
{
   X_CHARSORT_ITEM *items;
   size_t i;

   if( count < 2 )
      return;

   items = ( X_CHARSORT_ITEM * )x_xgrabArray( count, sizeof( X_CHARSORT_ITEM ) );
   for( i = 0; i < count; ++i )
   {
      items[i].key = text + skip + i * element + offset;
      items[i].index = i;
      items[i].compare = compare;
      items[i].descending = descending;
   }

   qsort( items, count, sizeof( X_CHARSORT_ITEM ), s_charSortCompare );
   for( i = 0; i < count; ++i )
      memcpy( result + skip + i * element, items[i].key - offset, element * sizeof( uint32_t ) );

   x_xfree( items );
}

/* A range bound of RangeRem() and RangeRepl(): a character code or the first character of a string, 0 for "" */
uint32_t x_rangeBound( X_CALL_CTX *ctx, int n )
{
   return x_ucodeArg( ctx, n, 0 );
}

/* Is the character code c in the range; a range that runs back to front wraps past the last code */
int x_rangeHas( uint32_t first, uint32_t last, uint32_t c )
{
   return IIF( first <= last, c >= first && c <= last, c >= first || c <= last );
}

/* ---------------------------------------------------------------------------------------------
   Character helpers of the API: Char*(), Pad*(), Pos*(), AtNum(), Rem*()/Repl*() and Center()
   --------------------------------------------------------------------------------------------- */

/* The offset of the nth occurrence of search in text, the last one when occurrence < 1, ignoring
   the first ignored bytes; occurrences do not overlap; SIZE_MAX when not found */
size_t x_atNumFind( const char *search, size_t searchLength, const char *text, size_t textLength,
                    int64_t occurrence, int64_t ignored )
{
   size_t offset = ( size_t )IIF( ignored > 0, ignored, 0 );
   size_t found = SIZE_MAX;
   int64_t matched = 0;

   if( searchLength == 0 || offset >= textLength )
      return SIZE_MAX;

   while( offset + searchLength <= textLength )
   {
      if( memcmp( text + offset, search, searchLength ) == 0 )
      {
         found = offset;
         if( ++matched == occurrence )
            return found;

         offset += searchLength;
      }
      else
         ++offset;
   }

   return IIF( occurrence > 0, SIZE_MAX, found );
}

/* The text without the listed characters, or with only them when keep is set */
void x_charFilter( X_CALL_CTX *ctx, const char *chars, size_t charsLength, const char *text, size_t length,
                   int keep )
{
   size_t listCount, count, i;
   size_t kept = 0;
   uint32_t *list = x_ucodes( chars, charsLength, &listCount );
   uint32_t *codes = x_ucodes( text, length, &count );

   /* The characters are UTF-8 characters, in the list as in the text */
   for( i = 0; i < count; ++i )
   {
      if( x_ucodeListed( list, listCount, codes[i] ) == keep )
         codes[kept++] = codes[i];
   }

   x_xfree( list );
   x_ucodesReturn( ctx, codes, kept );
}

/* The character argument n as one UTF-8 character: the first character of a string, or the character of a
   code point; a space without it. A number that is no code point stays the byte it was */
void x_ucharArg( X_CALL_CTX *ctx, int n, X_UCHAR *c )
{
   uint32_t codepoint;

   c->bytes[0] = ' ';
   c->size = 1;

   if( X_ISCHAR( ctx, n ) && x_parclen( ctx, n ) > 0 )
   {
      c->size = x_utf8Offset( x_parc( ctx, n ), x_parclen( ctx, n ), 1 );
      memcpy( c->bytes, x_parc( ctx, n ), c->size );
   }
   else if( X_ISNUM( ctx, n ) && s_utf8ScalarNumber( x_parnd( ctx, n ), &codepoint ) )
      c->size = x_utf8Encode( c->bytes, codepoint );
   else if( X_ISNUM( ctx, n ) )
      c->bytes[0] = ( char )x_parni( ctx, n );
}

/* Whether the character c starts at byte pos of text */
int x_ucharAt( const char *text, size_t length, size_t pos, const X_UCHAR *c )
{
   return pos <= length && length - pos >= c->size && memcmp( text + pos, c->bytes, c->size ) == 0;
}

/* How many times the character repeats at the beginning or, with fromRight, at the end of text */
size_t x_ucharRun( const char *text, size_t length, const X_UCHAR *c, int fromRight )
{
   size_t count = 0;
   size_t used = 0;

   while( length - used >= c->size )
   {
      size_t pos = IIF( fromRight, length - used - c->size, used );

      if( !x_ucharAt( text, length, pos, c ) )
         break;

      used += c->size;
      ++count;
   }

   return count;
}

/* Count copies of the character; returns the end of the copies */
char *x_ucharFill( char *destination, const X_UCHAR *c, size_t count )
{
   size_t i;

   for( i = 0; i < count; ++i, destination += c->size )
      memcpy( destination, c->bytes, c->size );

   return destination;
}

/* The characters of a UTF-8 text as codes, in an array of x_xgrab() with room for one code per byte;
   a broken byte becomes X_UCODE_BYTE + the byte, so it comes back unchanged */
uint32_t *x_ucodes( const char *text, size_t length, size_t *count )
{
   uint32_t *codes = ( uint32_t * )x_xgrab( ( length + 1 ) * sizeof( uint32_t ) );
   size_t offset = 0;
   size_t first;
   uint32_t codepoint;

   *count = 0;
   while( offset < length )
   {
      first = offset;
      if( x_utf8Decode( text, length, &offset, &codepoint ) )
         codes[( *count )++] = codepoint;
      else
         codes[( *count )++] = X_UCODE_BYTE + ( unsigned char )text[first];
   }

   return codes;
}

/* The codes as a UTF-8 string of x_xgrab() */
char *x_ucodesString( const uint32_t *codes, size_t count, size_t *length )
{
   char *text = ( char * )x_xgrab( count * 4 + 1 );
   size_t i;

   *length = 0;
   for( i = 0; i < count; ++i )
   {
      if( codes[i] >= X_UCODE_BYTE )
         text[( *length )++] = ( char )( codes[i] - X_UCODE_BYTE );
      else
         *length += x_utf8Encode( text + *length, codes[i] );
   }

   text[*length] = '\0';

   return text;
}

/* Returns the codes as a UTF-8 string and releases them */
void x_ucodesReturn( X_CALL_CTX *ctx, uint32_t *codes, size_t count )
{
   size_t length;
   char *text = x_ucodesString( codes, count, &length );

   x_xfree( codes );
   x_retclen_buffer( ctx, text, length );
}

/* The character argument n as a code: the first character of a string, or a code point; def without it.
   A number that is no code point keeps its low byte */
uint32_t x_ucodeArg( X_CALL_CTX *ctx, int n, uint32_t def )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( X_ISCHAR( ctx, n ) && x_parclen( ctx, n ) > 0 )
   {
      if( x_utf8Decode( x_parc( ctx, n ), x_parclen( ctx, n ), &offset, &codepoint ) )
         return codepoint;

      return X_UCODE_BYTE + ( unsigned char )x_parc( ctx, n )[0];
   }

   if( X_ISNUM( ctx, n ) && s_utf8ScalarNumber( x_parnd( ctx, n ), &codepoint ) )
      return codepoint;

   if( X_ISNUM( ctx, n ) )
      return ( uint32_t )( x_parni( ctx, n ) & 0xFF );

   return def;
}

/* Is the code in the list? */
int x_ucodeListed( const uint32_t *list, size_t count, uint32_t code )
{
   size_t i;

   for( i = 0; i < count; ++i )
   {
      if( list[i] == code )
         return 1;
   }

   return 0;
}

/* The position of the first UTF-8 character after the ignored ones that passes the test, or with negate
   the first one that does not; 0 when there is none. The positions count characters; test gets the text
   from the character on */
int64_t x_posFind( const char *text, size_t length, int64_t ignored, int ( *test )( const char *, size_t ),
                   int negate )
{
   size_t skip = ( size_t )IIF( ignored > 0, ignored, 0 );
   size_t i = x_utf8Offset( text, length, skip );
   size_t position = skip;
   uint32_t codepoint;

   while( i < length )
   {
      ++position;
      if( ( test( text + i, length - i ) != 0 ) != negate )
         return ( int64_t )position;

      x_utf8Decode( text, length, &i, &codepoint );
   }

   return 0;
}

/* A 16-bit value as 2 bytes, low byte first */
void x_binRetUInt16( X_CALL_CTX *ctx, uint16_t value )
{
   char bytes[2];

   bytes[0] = ( char )( value & 0xFF );
   bytes[1] = ( char )( value >> 8 );
   x_retclen( ctx, bytes, sizeof( bytes ) );
}

/* The hex digits at the start of text as a number; 0 when it does not fit into 64 bits */
int x_hexNumber( const char *text, size_t length, uint64_t *result )
{
   uint64_t value = 0;
   size_t i;
   int digit;

   for( i = 0; i < length; ++i )
   {
      digit = s_hexValue( text[i] );
      if( digit < 0 )
         break;

      if( value > ( UINT64_MAX - ( unsigned int )digit ) / 16 )
         return 0;

      value = value * 16 + ( unsigned int )digit;
   }

   *result = value;

   return 1;
}

/* HexToNum(): 16 hex digits wrap into a negative INT64 */
void x_hexToNum( X_CALL_CTX *ctx )
{
   uint64_t value;

   if( !x_hexNumber( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &value ) )
   {
      x_errorRaiseNamed( ctx->result, 3106, "HEXTONUM" );
      return;
   }

   if( value <= INT64_MAX )
      x_retnint( ctx, ( int64_t )value );
   else
      x_retnint( ctx, -1 - ( int64_t )( UINT64_MAX - value ) );
}

/* AtSkipStrings(): the position (from 1) of search outside of quoted strings and [ ]; 0 when not found */
size_t x_atSkipStrings( const char *search, size_t searchLength, const char *text, size_t length )
{
   size_t position = 0;
   size_t start, found;
   char close;

   if( searchLength == 0 )
      return 0;

   while( position < length )
   {
      char c = text[position];

      if( c == '\'' || c == '"' || c == '[' )
      {
         close = IIF( c == '[', ']', c );
         ++position;
         while( position < length && text[position] != close )
            ++position;

         if( position < length )
            ++position;
      }
      else
      {
         start = position;
         while( position < length && text[position] != '\'' && text[position] != '"' && text[position] != '[' )
            ++position;

         found = x_strAt( search, searchLength, text + start, position - start );
         if( found != 0 )
            return start + found;
      }
   }

   return 0;
}

/* WildMatch(): * matches any bytes, ? one byte; without full the pattern may match the start of text */
int x_wildMatch( const char *pattern, size_t patternLength, const char *text, size_t length, int full )
{
   size_t position = 0;
   size_t current = 0;
   size_t star = SIZE_MAX;
   size_t retry = 0;

   for( ;; )
   {
      int more = position < patternLength && current < length;

      if( position == patternLength && ( !full || current == length ) )
         return 1;

      if( position < patternLength && pattern[position] == '*' )
      {
         star = ++position;
         retry = current;
      }
      else if( more && ( pattern[position] == '?' || pattern[position] == text[current] ) )
      {
         ++position;
         ++current;
      }
      else if( star != SIZE_MAX && retry < length )
      {
         position = star;
         current = ++retry;
      }
      else
         return 0;
   }
}

/* StrPeek() reads and StrPoke() writes one byte of a string; a position outside does nothing */
void x_stringByte( X_CALL_CTX *ctx, int write )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   double requested = x_parnd( ctx, 2 );
   size_t position;
   char *result;

   if( !( requested >= 1 && requested < ( double )SIZE_MAX ) || requested >= ( double )length + 1 )
   {
      if( write )
         x_retclen( ctx, text, length );
      else
         x_retni( ctx, 0 );

      return;
   }

   position = ( size_t )requested - 1;
   if( !write )
   {
      x_retni( ctx, ( unsigned char )text[position] );
      return;
   }

   result = ( char * )x_xmemdup( text, length + 1 );
   result[position] = ( char )x_parni( ctx, 3 );
   x_storclen( ctx, result, length, 1 );
   x_retclen_buffer( ctx, result, length );
}

/* Checksum(): CRC-32, or the sum of the bytes in the low 24 bits and the length in the high byte */
uint32_t x_textCheckSum( const char *text, size_t length, int crc )
{
   uint32_t value = IIF( crc, UINT32_MAX, 0 );
   size_t i;
   int bit;

   for( i = 0; i < length; ++i )
   {
      if( crc )
      {
         value ^= ( unsigned char )text[i];
         for( bit = 0; bit < 8; ++bit )
            value = ( value >> 1 ) ^ IIF( value & 1, UINT32_C( 0xEDB88320 ), 0 );
      }
      else
         value += ( unsigned char )text[i] * IIF( i == 0, 1U, 257U );
   }

   if( crc )
      return ~value;

   return ( value & UINT32_C( 0xFFFFFF ) ) | ( ( uint32_t )( length & 255 ) << 24 );
}

/* StrDel(): the bytes of the text under a space of the mask, and all bytes past the mask */
void x_strDelete( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   const char *mask = x_parc( ctx, 2 );
   size_t length = x_parclen( ctx, 1 );
   size_t maskLength = x_parclen( ctx, 2 );
   size_t written = 0;
   size_t i;
   char *result = ( char * )x_xgrab( length + 1 );

   for( i = 0; i < length; ++i )
   {
      if( i >= maskLength || mask[i] == ' ' )
         result[written++] = text[i];
   }

   result[written] = '\0';
   x_retclen_buffer( ctx, result, written );
}

/* UUEncode(): lines of 45 bytes, each byte group of 3 as 4 characters, ending with a ` line */
char *x_uuEncode( const char *data, size_t length, size_t *resultLength )
{
   const unsigned char *bytes = ( const unsigned char * )data;
   size_t lines = length / 45 + ( length % 45 != 0 );
   size_t groups = length / 3 + ( length % 3 != 0 );
   size_t read = 0;
   size_t written = 0;
   size_t size, line, count, i;
   uint32_t triple;
   unsigned int digit;
   char *result;

   if( groups > ( SIZE_MAX - 3 ) / 4 || lines > ( SIZE_MAX - 3 - groups * 4 ) / 2 )
      return NULL;

   size = groups * 4 + lines * 2 + 2;
   result = ( char * )x_xgrab( size + 1 );
   while( read < length )
   {
      count = IIF( length - read > 45, 45, length - read );
      result[written++] = ( char )( count + 32 );
      for( line = 0; line < count; line += 3 )
      {
         triple = ( uint32_t )bytes[read + line] << 16;
         if( line + 1 < count )
            triple |= ( uint32_t )bytes[read + line + 1] << 8;

         if( line + 2 < count )
            triple |= bytes[read + line + 2];

         for( i = 0; i < 4; ++i )
         {
            digit = ( triple >> ( 18 - i * 6 ) ) & 63;
            result[written++] = ( char )IIF( digit, digit + 32, 96 );
         }
      }

      result[written++] = '\n';
      read += count;
   }

   result[written++] = '`';
   result[written++] = '\n';
   result[written] = '\0';
   *resultLength = written;

   return result;
}

/* Is the line the "begin mode name" line of a UU envelope? */
static int s_uuBegin( const char *line, size_t lineLength )
{
   return lineLength > 10 && memcmp( line, "begin ", 6 ) == 0;
}

/* Is the mode of a begin line three octal digits and a space? */
static int s_uuMode( const char *line )
{
   int i;

   for( i = 6; i < 9; ++i )
   {
      if( line[i] < '0' || line[i] > '7' )
         return 0;
   }

   return line[9] == ' ';
}

/* UUDecode(): the data of UU lines, with or without the begin and end envelope; NULL for a broken text */
char *x_uuDecode( const char *data, size_t length, size_t *resultLength )
{
   size_t position = 0;
   size_t written = 0;
   size_t end, lineLength, count, expected, i, j;
   int envelope = 0;
   int zero = 0;
   int ended = 0;
   int digit;
   uint32_t triple;
   char *result = ( char * )x_xgrab( length + 1 );
   const char *line;

   while( position < length )
   {
      end = position;
      while( end < length && data[end] != '\r' && data[end] != '\n' )
         ++end;

      line = data + position;
      lineLength = end - position;
      position = end;
      if( position < length && data[position++] == '\r' && position < length && data[position] == '\n' )
         ++position;

      if( lineLength == 0 )
         continue;

      /* Only the first line can begin the envelope */
      if( end == lineLength && s_uuBegin( line, lineLength ) )
      {
         if( !s_uuMode( line ) )
            goto invalid;

         envelope = 1;
         continue;
      }

      if( zero && envelope && !ended && lineLength == 3 && memcmp( line, "end", 3 ) == 0 )
      {
         ended = 1;
         continue;
      }

      if( zero || ended || ( unsigned char )line[0] < 32 || ( unsigned char )line[0] > 96 )
         goto invalid;

      count = ( ( unsigned char )line[0] - 32 ) & 63;
      if( count > 45 )
         goto invalid;

      expected = 1 + 4 * ( ( count + 2 ) / 3 );
      if( lineLength != expected )
         goto invalid;

      if( count == 0 )
      {
         zero = 1;
         continue;
      }

      for( i = 1; i < expected; i += 4 )
      {
         triple = 0;
         for( j = 0; j < 4; ++j )
         {
            digit = ( unsigned char )line[i + j];
            if( digit < 32 || digit > 96 )
               goto invalid;

            triple = ( triple << 6 ) | ( ( digit - 32 ) & 63 );
         }

         for( j = 0; j < 3 && ( ( i - 1 ) / 4 ) * 3 + j < count; ++j )
            result[written++] = ( char )( triple >> ( 16 - j * 8 ) );
      }
   }

   if( length != 0 && ( !zero || ( envelope && !ended ) ) )
      goto invalid;

   result[written] = '\0';
   *resultLength = written;

   return result;

invalid:
   x_xfree( result );

   return NULL;
}

/* UUEncode() and UUDecode(): the result, or error 1102 for a broken text */
void x_uuResult( X_CALL_CTX *ctx, int decode )
{
   size_t length = x_parclen( ctx, 1 );
   size_t resultLength;
   char *result;

   if( !decode && X_ISNUM( ctx, 2 ) )
      length = ( size_t )x_parnint( ctx, 2 );

   if( decode )
      result = x_uuDecode( x_parc( ctx, 1 ), length, &resultLength );
   else
      result = x_uuEncode( x_parc( ctx, 1 ), length, &resultLength );

   if( result == NULL )
      x_errorRaiseNamed( ctx->result, 1102, IIF( decode, "UUDECODE", "UUENCODE" ) );
   else
      x_retclen_buffer( ctx, result, resultLength );
}

/* The length of the line ending at position: CR LF, CR or LF, or one of the given endings; 0 for none */
static size_t s_readLineDelimiter( const char *text, size_t length, size_t position, const X_ITEM *endings )
{
   size_t i, count, size;
   const char *ending;

   if( endings == NULL || X_IS_NIL( endings ) )
   {
      if( text[position] == '\r' )
         return IIF( position + 1 < length && text[position + 1] == '\n', 2, 1 );

      return IIF( text[position] == '\n', 1, 0 );
   }

   count = IIF( X_IS_ARRAY( endings ), x_arrayLen( endings ), 1 );
   for( i = 1; i <= count; ++i )
   {
      if( X_IS_ARRAY( endings ) )
      {
         ending = x_arrayGetCPtr( endings, i );
         size = x_arrayGetCLen( endings, i );
      }
      else
      {
         ending = endings->u.string.data;
         size = endings->u.string.len;
      }

      if( size <= length - position && memcmp( text + position, ending, size ) == 0 )
         return size;
   }

   return 0;
}

/* ReadLine(): one line from the byte nStartOffset, cut at nLineLen columns with lWrap */
void x_textReadLineCall( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   const X_ITEM *endings = x_paritem( ctx, 2 );
   size_t length = x_parclen( ctx, 1 );
   size_t width = ( size_t )x_parnint( ctx, 3 );
   size_t tab = ( size_t )x_parnintdef( ctx, 4, 4 );
   size_t columns = 0;
   size_t blank = SIZE_MAX;
   size_t afterBlank = 0;
   size_t position, start, end, next, delimiter, step, i;
   int64_t requested = x_parnintdef( ctx, 6, 1 );
   int wrap = x_parldef( ctx, 5, 1 );
   int found = 0;

   if( endings != NULL && X_IS_ARRAY( endings ) )
   {
      for( i = 1; i <= ( size_t )x_arrayLen( endings ); ++i )
      {
         const X_ITEM *item = x_arrayGetItemPtr( endings, i );

         if( !X_IS_STRING( item ) || item->u.string.len == 0 )
         {
            x_errorRaiseNamed( ctx->result, 1102, "READLINE" );
            return;
         }
      }
   }

   if( requested < 1 )
      start = 0;
   else if( ( uint64_t )requested > length )
      start = length;
   else
      start = ( size_t )requested - 1;

   end = start;
   next = start;
   position = start;
   while( position < length )
   {
      delimiter = s_readLineDelimiter( text, length, position, endings );
      if( delimiter )
      {
         end = position;
         next = position + delimiter;
         found = 1;
         break;
      }

      if( !wrap )
      {
         ++position;
         end = position;
         next = position;
         continue;
      }

      step = IIF( text[position] == '\t', tab - columns % tab, 1 );
      if( step > width - columns )
      {
         if( blank != SIZE_MAX && blank > start )
         {
            end = blank;
            next = afterBlank;
         }
         else
         {
            end = IIF( position == start, position + 1, position );
            next = end;
         }

         break;
      }

      columns += step;
      if( text[position] == ' ' || text[position] == '\t' )
      {
         if( position == start || ( text[position - 1] != ' ' && text[position - 1] != '\t' ) )
            blank = position;

         afterBlank = position + 1;
      }

      ++position;
      end = position;
      next = position;
   }

   x_storl( ctx, found, 7 );
   x_storl( ctx, next >= length, 8 );
   x_stornint( ctx, ( int64_t )end, 9 );
   x_stornint( ctx, ( int64_t )next, 10 );
   x_ret( ctx );
}

/* ---------------------------------------------------------------------------------------------
   Text functions of the API
   --------------------------------------------------------------------------------------------- */

/* AnsiToHtml(): escape HTML markup characters in a UTF-8 string while preserving existing entities */
void x_textAnsiToHtml( X_CALL_CTX *ctx )
{
   const char *source = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t capacity;
   size_t input;
   size_t output = 0;
   char *result;

   if( length > ( SIZE_MAX - 1 ) / 5 )
   {
      x_errorRaiseNamed( ctx->result, 1102, "ANSITOHTML" );
      return;
   }

   capacity = length * 5 + 1;
   result = ( char * )x_xgrab( capacity );

   for( input = 0; input < length; ++input )
   {
      const char *replacement = NULL;
      size_t replacementLength = 0;

      if( source[input] == '&' )
      {
         size_t end = input + 1;

         while( end < length && source[end] != ';' && !isspace( ( unsigned char )source[end] ) )
         {
            if( source[end] == '<' || source[end] == '>' || source[end] == '&' )
               break;

            ++end;
         }

         if( end < length && source[end] == ';' && end > input + 1 )
         {
            replacementLength = end - input + 1;
            memcpy( result + output, source + input, replacementLength );
            output += replacementLength;
            input = end;
            continue;
         }

         replacement = "&amp;";
         replacementLength = 5;
      }
      else if( source[input] == '<' )
      {
         replacement = "&lt;";
         replacementLength = 4;
      }
      else if( source[input] == '>' )
      {
         replacement = "&gt;";
         replacementLength = 4;
      }

      if( replacement != NULL )
      {
         memcpy( result + output, replacement, replacementLength );
         output += replacementLength;
      }
      else
         result[output++] = source[input];
   }

   result[output] = '\0';
   x_retclen_buffer( ctx, result, output );
}

/* At(): return the position of a substring within a character string */
void x_textAt( X_CALL_CTX *ctx )
{
   const char *search = x_parc( ctx, 1 );
   size_t searchLen = x_parclen( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   size_t textLen = x_parclen( ctx, 2 );

   int64_t start = IIF( x_pcount( ctx ) >= 3, x_parnint( ctx, 3 ), 1 );
   int64_t end = IIF( x_pcount( ctx ) >= 4, x_parnint( ctx, 4 ), ( int64_t )textLen );

   if( start < 1 )
      start = 1;

   if( end > ( int64_t )textLen )
      end = ( int64_t )textLen;

   if( start > end )
   {
      x_retni( ctx, 0 );
      return;
   }

   size_t found = x_strAt( search, searchLen, text + ( start - 1 ), ( size_t )( end - start + 1 ) );

   x_retni( ctx, IIF( found, ( int )( found + ( size_t )( start - 1 ) ), 0 ) );
}

/* ATokens(): split a string into tokens based on a delimiter */
void x_textATokens( X_CALL_CTX *ctx )
{
   const char *text;
   const char *delimiter;
   size_t length, delimiterLength, position, start, count, index;
   int eolDelimiter, collapse, skipQuotes, doubleQuotesOnly;
   char quote;

   text = x_parc( ctx, 1 );
   length = x_parclen( ctx, 1 );
   eolDelimiter = X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 );
   delimiter = IIF( X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ), x_parc( ctx, 2 ), " " );
   delimiterLength = IIF( X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ), x_parclen( ctx, 2 ), 1 );
   collapse = !eolDelimiter && !( X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ) );
   skipQuotes = x_parldef( ctx, 3, 0 );
   doubleQuotesOnly = x_parldef( ctx, 4, 0 );

   if( collapse )
   {
      while( length && *text == delimiter[0] )
      {
         ++text;
         --length;
      }
      while( length && text[length - 1] == delimiter[0] )
         --length;
   }

   count = 1;
   quote = 0;
   for( position = 0; position < length; ++position )
   {
      int separator = 0;

      if( quote )
      {
         if( text[position] == quote )
            quote = 0;
      }
      else if( skipQuotes && ( text[position] == '"' || ( !doubleQuotesOnly && text[position] == '\'' ) ) )
         quote = text[position];
      else if( eolDelimiter )
         separator = text[position] == '\r' || text[position] == '\n';
      else if( text[position] == delimiter[0] && position + delimiterLength <= length )
         separator = memcmp( text + position, delimiter, delimiterLength ) == 0;

      if( separator )
      {
         ++count;
         if( eolDelimiter )
         {
            /* CR LF and LF CR are one line end */
            if( position + 1 < length && text[position + 1] != text[position] )
            {
               if( text[position + 1] == '\r' || text[position + 1] == '\n' )
                  ++position;
            }
         }
         else
         {
            position += delimiterLength - 1;
            if( collapse )
            {
               while( position + 1 < length && text[position + 1] == delimiter[0] )
                  ++position;
            }
         }
      }
   }

   x_arrayNew( ctx->result, count );
   quote = 0;
   index = 1;
   start = 0;
   for( position = 0; position < length; ++position )
   {
      int separator = 0;

      if( quote )
      {
         if( text[position] == quote )
            quote = 0;
      }
      else if( skipQuotes && ( text[position] == '"' || ( !doubleQuotesOnly && text[position] == '\'' ) ) )
         quote = text[position];
      else if( eolDelimiter )
         separator = text[position] == '\r' || text[position] == '\n';
      else if( text[position] == delimiter[0] && position + delimiterLength <= length )
         separator = memcmp( text + position, delimiter, delimiterLength ) == 0;

      if( separator )
      {
         x_arraySetCL( ctx->result, index++, text + start, position - start );
         if( eolDelimiter )
         {
            /* CR LF and LF CR are one line end */
            if( position + 1 < length && text[position + 1] != text[position] )
            {
               if( text[position + 1] == '\r' || text[position + 1] == '\n' )
                  ++position;
            }
         }
         else
         {
            position += delimiterLength - 1;
            if( collapse )
            {
               while( position + 1 < length && text[position + 1] == delimiter[0] )
                  ++position;
            }
         }

         start = position + 1;
      }
   }

   x_arraySetCL( ctx->result, index, text + start, length - start );
}

/* Descend(): create a descending index key value */
void x_textDescend( X_CALL_CTX *ctx )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   if( X_IS_STRING( item ) )
   {
      const char *text = x_parc( ctx, 1 );
      size_t length = x_parclen( ctx, 1 );
      char *buffer = ( char * )x_xgrab( length + 1 );
      size_t i;

      for( i = 0; i < length; ++i )
         buffer[i] = ( char )( 255 - ( unsigned char )text[i] );

      buffer[length] = '\0';

      x_retclen_buffer( ctx, buffer, length );
   }
   else if( X_IS_DOUBLE( item ) )
      x_retnd( ctx, -x_parnd( ctx, 1 ) );
   else
      x_retnint( ctx, -x_parnint( ctx, 1 ) );
}

/* Left(): extract substring beginning with first character in a string */
void x_textLeft( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t count = x_parnint( ctx, 2 );

   if( count < 0 )
      count = 0;

   if( ( uint64_t )count > length )
      count = ( int64_t )length;

   x_retclen( ctx, text, ( size_t )count );
}

/* Len(): the length of a string, or the number of elements of an array or a hash */
void x_textLen( X_CALL_CTX *ctx )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   if( item != NULL && item->type == X_IT_ARRAY )
   {
      x_retnint( ctx, x_arrayLen( item ) );
      return;
   }

   if( item != NULL && item->type == X_IT_HASH )
   {
      x_retnint( ctx, ( int64_t )x_hashLen( item ) );
      return;
   }

   if( item == NULL || item->type != X_IT_STRING )
      ( void )x_errorRaise( ctx->result, 1111, item, NULL );
   else
      x_retnint( ctx, ( int64_t )x_parclen( ctx, 1 ) );
}

/* MemoLine(): extract a line of text from a character string or memo field */
void x_textMemoLine( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t len = x_parclen( ctx, 1 ), pos = 0;
   int64_t width = x_parnintdef( ctx, 2, 79 );
   size_t tab = ( size_t )x_parnintdef( ctx, 4, 4 );
   int wrap = x_parldef( ctx, 5, 1 );
   int64_t line = x_parnintdef( ctx, 3, 1 );

   if( width <= 0 || line < 1 )
   {
      x_retc( ctx, "" );
      return;
   }
   while( --line )
   {
      if( pos >= len )
         break;

      x_memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
   }

   if( line != 0 )
   {
      x_retc( ctx, "" );
      return;
   }

   /* The width counts characters: a UTF-8 character takes up to 4 bytes, the spaces after the text one each */
   char *buffer = ( char * )x_xgrab( ( size_t )width * 4 + 1 );
   size_t used = 0;
   size_t cols = x_memoNext( text, len, &pos, ( size_t )width, tab, wrap, buffer, &used );
   size_t total = used + ( size_t )width - cols;

   memset( buffer + used, ' ', ( size_t )width - cols );
   buffer[total] = '\0';
   x_retclen_buffer( ctx, buffer, total );
}

/* MemoTran(): replace carriage return/linefeeds in character strings */
void x_textMemoTran( X_CALL_CTX *ctx )
{
   size_t i;

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   char replace = IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 )[0], ';' );
   char *buffer = ( char * )x_xgrab( length + 1 );
   size_t pos = 0;

   for( i = 0; i < length; ++i )
   {
      if( text[i] == '\r' && i + 1 < length && text[i + 1] == '\n' )
      {
         buffer[pos++] = replace;
         ++i;
      }
      else
         buffer[pos++] = text[i];
   }

   buffer[pos] = '\0';

   x_retclen_buffer( ctx, buffer, pos );
}

/* MLCount(): count the number of lines in a character string or memo field */
void x_textMLCount( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t len = x_parclen( ctx, 1 ), pos = 0;
   int64_t width = x_parnintdef( ctx, 2, 79 );
   size_t tab = ( size_t )x_parnintdef( ctx, 3, 4 );
   int wrap = x_parldef( ctx, 4, 1 );
   size_t count = 0;

   if( width > 0 )
   {
      while( pos < len )
      {
         x_memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
         ++count;
      }
   }

   x_retns( ctx, ( ptrdiff_t )count );
}

/* MLCToPos(): return position of a string based on line and column position */
void x_textMLCToPos( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t len = x_parclen( ctx, 1 );
   int64_t width = x_parnint( ctx, 2 );
   int64_t line = x_parnint( ctx, 3 );
   int64_t col = x_parnint( ctx, 4 );
   size_t tab = ( size_t )x_parnintdef( ctx, 5, 4 );
   int wrap = x_parldef( ctx, 6, 1 );
   size_t pos = 0;

   if( width > 4 && line > 0 )
   {
      while( --line && pos < len )
         x_memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );

      if( line == 0 )
      {
         size_t start = pos;
         size_t next = pos;
         size_t scan;

         x_memoNext( text, len, &next, ( size_t )width, tab, wrap, NULL, NULL );
         while( pos < next )
         {
            uint32_t codepoint;

            scan = start;
            if( ( int64_t )x_memoNext( text, pos, &scan, ( size_t )width, tab, wrap, NULL, NULL ) >= col )
               break;

            x_utf8Decode( text, len, &pos, &codepoint );
         }
      }
   }

   /* The position counts characters */
   x_retns( ctx, ( ptrdiff_t )x_utf8Length( text, pos ) + 1 );
}

/* MLPos(): determine the position of a line in a string or memo field */
void x_textMLPos( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t len = x_parclen( ctx, 1 ), pos = 0;
   int64_t width = x_parnint( ctx, 2 );
   size_t tab = ( size_t )x_parnintdef( ctx, 4, 4 );
   int wrap = x_parldef( ctx, 5, 1 );
   int64_t line = x_parnint( ctx, 3 );

   if( width <= 0 || line < 1 )
   {
      x_retns( ctx, 0 );
      return;
   }
   while( --line )
   {
      if( pos >= len )
         break;

      x_memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
   }

   /* The position counts characters */
   x_retns( ctx, ( ptrdiff_t )IIF( line <= 1, x_utf8Length( text, pos ) + ( pos < len ), 0 ) );
}

/* MPosToLC(): return line/ column position of a string based on a position */
void x_textMPosToLC( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t len = x_parclen( ctx, 1 );
   int64_t width = x_parnint( ctx, 2 );
   int64_t target = x_parnint( ctx, 3 ) - 1;
   size_t tab = ( size_t )x_parnintdef( ctx, 4, 4 );
   int wrap = x_parldef( ctx, 5, 1 );
   size_t pos = 0;
   size_t start = 0;
   int64_t line = 0;
   size_t col = 0;

   /* nPos counts characters; target becomes the byte offset of that character */
   if( width > 0 && target >= 0 && ( size_t )target <= x_utf8Length( text, len ) )
   {
      target = ( int64_t )x_utf8Offset( text, len, ( size_t )target );
      do
      {
         start = pos;
         x_memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
         ++line;
      }
      while( pos <= ( size_t )target && pos < len );
      col = x_memoNext( text, ( size_t )target, &start, ( size_t )width, tab, wrap, NULL, NULL );
   }

   x_reta( ctx, 2 );
   x_arraySetNInt( ctx->result, 1, line );
   x_arraySetNInt( ctx->result, 2, ( int64_t )col );
}

/* Occurs(): count the occurrences of a substring, also those that overlap */
void x_textOccurs( X_CALL_CTX *ctx )
{
   const char *search = x_parc( ctx, 1 );
   size_t searchLength = x_parclen( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   size_t textLength = x_parclen( ctx, 2 );
   size_t offset;
   int64_t count = 0;

   for( offset = 0; searchLength > 0 && offset + searchLength <= textLength; ++offset )
   {
      if( memcmp( text + offset, search, searchLength ) == 0 )
         ++count;
   }

   x_retnint( ctx, count );
}

/* RAt(): return the position of the last occurrence of a substring */
void x_textRAt( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 2 );
   size_t searchLen = x_parclen( ctx, 1 );
   size_t textLen = x_parclen( ctx, 2 );
   int64_t start = x_parnint( ctx, 3 );
   int64_t end = IIF( x_pcount( ctx ) >= 4, x_parnint( ctx, 4 ), ( int64_t )textLen );

   if( start < 1 )
      start = 1;

   if( end > ( int64_t )textLen )
      end = ( int64_t )textLen;

   if( start > end )
   {
      x_retni( ctx, 0 );
      return;
   }

   size_t found = x_strRAt( x_parc( ctx, 1 ), searchLen, text + ( start - 1 ), ( size_t )( end - start + 1 ) );

   x_retni( ctx, IIF( found, ( int )( found + ( size_t )( start - 1 ) ), 0 ) );
}

/* Replicate(): return a string repeated a specified number of times */
void x_textReplicate( X_CALL_CTX *ctx )
{
   int64_t i;

   const char *text = x_parc( ctx, 1 );
   size_t textLen = x_parclen( ctx, 1 );
   int64_t count = x_parnint( ctx, 2 );

   if( count < 0 )
      count = 0;

   char *buffer = ( char * )IIF( textLen != 0, x_xgrabArray( ( size_t )count + 1, textLen ), x_xgrab( 1 ) );
   size_t resultLength = ( size_t )count * textLen;

   for( i = 0; i < count; ++i )
      memcpy( buffer + ( size_t )i * textLen, text, textLen );

   buffer[resultLength] = '\0';

   x_retclen_buffer( ctx, buffer, resultLength );
}

/* Right(): return a substring beginning with the rightmost character */
void x_textRight( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t count = x_parnint( ctx, 2 );

   if( count < 0 )
      count = 0;

   if( ( uint64_t )count > length )
      count = ( int64_t )length;

   x_retclen( ctx, text + ( length - ( size_t )count ), ( size_t )count );
}

/* SoundEx(): convert a character string to "soundex" form */
void x_textSoundEx( X_CALL_CTX *ctx )
{
   static const char codes[] = "01230120022455012623010202";
   size_t i;

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   char result[] = "0000";
   char previous = '0';
   size_t pos = 0;

   for( i = 0; i < length && pos < 4; ++i )
   {
      char c = ( char )toupper( ( unsigned char )text[i] );

      if( c >= 'A' && c <= 'Z' )
      {
         char code = codes[c - 'A'];

         if( pos == 0 )
            result[pos++] = c;
         else if( code != '0' && code != previous )
            result[pos++] = code;

         previous = code;
      }
   }

   x_retclen( ctx, result, 4 );
}

/* StrTran(): search and replace characters within a string or memo field */
void x_textStrTran( X_CALL_CTX *ctx )
{
   int64_t start = IIF( x_pcount( ctx ) >= 4, x_parnint( ctx, 4 ), 1 );
   int64_t count = IIF( x_pcount( ctx ) >= 5, x_parnint( ctx, 5 ), -1 );

   if( start == 0 || count == 0 )
   {
      x_retclen( ctx, "", 0 );
      return;
   }

   const char *text = x_parc( ctx, 1 );
   const char *search = x_parc( ctx, 2 );
   size_t textLen = x_parclen( ctx, 1 );
   size_t searchLen = x_parclen( ctx, 2 );
   size_t replaceLen = x_parclen( ctx, 3 );
   const char *replace = IIF( replaceLen > 0, x_parc( ctx, 3 ), "" );

   if( searchLen == 0 || searchLen > textLen || start < 0 )
   {
      x_itemReturn( ctx, x_paritem( ctx, 1 ) );
      return;
   }

   if( count < 0 )
      count = INT64_MAX;

   size_t maxLen = textLen + IIF( replaceLen > searchLen, ( textLen / searchLen ) * ( replaceLen - searchLen ), 0 );
   char *buffer = ( char * )x_xgrab( maxLen + 1 );
   size_t outLen = 0;
   size_t pos = 0;
   size_t occurrence = 0;
   size_t replaced = 0;
   size_t found;

   while( replaced < ( size_t )count && ( found = x_strAt( search, searchLen, text + pos, textLen - pos ) ) != 0 )
   {
      memcpy( buffer + outLen, text + pos, found - 1 );
      outLen += found - 1;
      pos += found - 1 + searchLen;

      if( ++occurrence >= ( size_t )start )
      {
         memcpy( buffer + outLen, replace, replaceLen );
         outLen += replaceLen;
         ++replaced;
      }
      else
      {
         memcpy( buffer + outLen, search, searchLen );
         outLen += searchLen;
      }
   }

   memcpy( buffer + outLen, text + pos, textLen - pos );
   outLen += textLen - pos;
   buffer[outLen] = '\0';

   x_retclen_buffer( ctx, buffer, outLen );
}

/* Stuff(): delete and insert characters in a string */
void x_textStuff( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   const char *insert = x_parc( ctx, 4 );
   size_t textLen = x_parclen( ctx, 1 );
   size_t insertLen = x_parclen( ctx, 4 );
   int64_t start = x_parnint( ctx, 2 );
   int64_t removeLen = x_parnint( ctx, 3 );
   size_t head, removeCount, total;
   char *buffer;

   if( start == 0 )
      head = 0;
   else if( start < 0 || ( uint64_t )start > textLen )
      head = textLen;
   else
      head = ( size_t )start - 1;

   if( removeLen == 0 )
      removeCount = 0;
   else if( removeLen < 0 || ( uint64_t )removeLen > textLen - head )
      removeCount = textLen - head;
   else
      removeCount = ( size_t )removeLen;

   total = textLen - removeCount + insertLen;
   buffer = ( char * )x_xgrab( total + 1 );

   memcpy( buffer, text, head );
   memcpy( buffer + head, insert, insertLen );
   memcpy( buffer + head + insertLen, text + head + removeCount, textLen - head - removeCount );
   buffer[total] = '\0';

   x_retclen_buffer( ctx, buffer, total );
}

/* SubStr(): extract a substring from a character string */
void x_textSubStr( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   int64_t length = ( int64_t )x_parclen( ctx, 1 );
   int64_t start = x_parnint( ctx, 2 );

   if( start < 0 )
   {
      start = length + start + 1;
      if( start < 1 )
         start = 1;
   }
   else if( start == 0 )
      start = 1;

   if( start > length )
   {
      x_retclen( ctx, "", 0 );
      return;
   }

   int64_t count = IIF( x_pcount( ctx ) >= 3, x_parnint( ctx, 3 ), length - start + 1 );

   if( count < 0 )
      count = 0;

   if( start - 1 + count > length )
      count = length - ( start - 1 );

   x_retclen( ctx, text + ( start - 1 ), ( size_t )count );
}

/* UChars(): the code points of a UTF-8 string as strings; a combining mark and an invalid byte are own elements */
void x_textUChars( X_CALL_CTX *ctx )
{
   const char *text;
   size_t length, offset, start, index;
   uint32_t codepoint;

   text = x_parc( ctx, 1 );
   length = x_parclen( ctx, 1 );
   x_arrayNew( ctx->result, ( int64_t )x_utf8Length( text, length ) );
   offset = 0;
   index = 1;
   while( offset < length )
   {
      start = offset;
      x_utf8Decode( text, length, &offset, &codepoint );
      x_arraySetCL( ctx->result, index++, text + start, offset - start );
   }
}

/* ---------------------------------------------------------------------------------------------
   Tokens: Token(), NumToken(), AtToken(), TokenLower(), TokenUpper() and TokenSep()
   --------------------------------------------------------------------------------------------- */

/* The delimiter table: the characters of list, or the default list when list is NULL */
void x_tokenDelimiters( const char *list, size_t length, unsigned char isDelimiter[256] )
{
   size_t i;

   if( list == NULL )
   {
      list = s_tokenDefault;
      length = sizeof( s_tokenDefault ) - 1;
   }

   memset( isDelimiter, 0, 256 );
   for( i = 0; i < length; ++i )
      isDelimiter[( unsigned char )list[i]] = 1;
}

/* Count the tokens of text and, when tokens is not NULL, store where they are; without skip the delimiters between
   tokens are skipped, with skip > 0 up to skip delimiters end one token, so empty tokens count too */
size_t x_tokenScan( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                    X_TOKEN_SPAN *tokens )
{
   size_t count = 0;
   size_t i = 0;
   size_t start = 0;
   size_t n;

   if( length == 0 )
      return 0;

   if( skip == 0 )
   {
      while( i < length )
      {
         while( i < length && isDelimiter[( unsigned char )text[i]] )
            ++i;

         if( i == length )
            break;

         start = i;
         while( i < length && !isDelimiter[( unsigned char )text[i]] )
            ++i;

         if( tokens )
         {
            tokens[count].start = start;
            tokens[count].length = i - start;
         }

         ++count;
      }

      return count;
   }

   for( ;; )
   {
      while( i < length && !isDelimiter[( unsigned char )text[i]] )
         ++i;

      if( tokens )
      {
         tokens[count].start = start;
         tokens[count].length = i - start;
      }

      ++count;
      if( i == length )
         return count;

      for( n = 0; n < skip && i < length && isDelimiter[( unsigned char )text[i]]; ++n )
         ++i;

      start = i;
   }
}

/* All tokens of text, allocated by x_xgrab() */
X_TOKEN_SPAN *x_tokenList( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                           size_t *count )
{
   X_TOKEN_SPAN *tokens;

   *count = x_tokenScan( text, length, isDelimiter, skip, NULL );
   tokens = ( X_TOKEN_SPAN * )x_xgrabArray( *count + 1, sizeof( X_TOKEN_SPAN ) );
   x_tokenScan( text, length, isDelimiter, skip, tokens );

   return tokens;
}

/* TokenLower() and TokenUpper(): change the first character of the first count tokens of text */
void x_tokenCase( char *text, size_t length, const unsigned char isDelimiter[256], size_t skip, int64_t count,
                  int upper )
{
   size_t found, i;
   X_TOKEN_SPAN *tokens = x_tokenList( text, length, isDelimiter, skip, &found );

   for( i = 0; i < found && ( int64_t )i < count; ++i )
   {
      if( tokens[i].length > 0 )
      {
         size_t start = tokens[i].start;
         size_t offset = start;
         uint32_t codepoint, changed;

         /* The text is changed in place, so a letter whose pair takes fewer bytes stays as it is */
         if( x_utf8Decode( text, start + tokens[i].length, &offset, &codepoint ) )
         {
            changed = IIF( upper, x_utf8UpperChar( codepoint ), x_utf8LowerChar( codepoint ) );
            if( x_utf8CharSize( changed ) == offset - start )
               x_utf8Encode( text + start, changed );
         }
      }
   }

   x_xfree( tokens );
}

/* Remember the separators of token for TokenSep(): the first characters of the delimiter runs before and after it;
   a NULL token clears them */
void x_tokenSepFind( const char *text, size_t length, const unsigned char isDelimiter[256], const X_TOKEN_SPAN *token )
{
   s_tokenSepFound[0] = 0;
   s_tokenSepFound[1] = 0;
   if( token == NULL )
      return;

   if( token->start > 0 && isDelimiter[( unsigned char )text[token->start - 1]] )
   {
      size_t first = token->start - 1;

      while( first > 0 && isDelimiter[( unsigned char )text[first - 1]] )
         --first;

      s_tokenSepChar[0] = text[first];
      s_tokenSepFound[0] = 1;
   }

   if( token->start + token->length < length )
   {
      s_tokenSepChar[1] = text[token->start + token->length];
      s_tokenSepFound[1] = 1;
   }
}

/* The separator before (after 0) or after the token of the last Token() call; the length is 0 or 1 */
size_t x_tokenSep( int after, const char **separator )
{
   int side = IIF( after, 1, 0 );

   *separator = &s_tokenSepChar[side];

   return ( size_t )s_tokenSepFound[side];
}

/* ---------------------------------------------------------------------------------------------
   Incremental tokenizer: TokenInit(), TokenNext(), TokenNum(), TokenAt(), TokenEnd(), TokenExit(),
   SaveToken() and RestToken()
   --------------------------------------------------------------------------------------------- */

/* A new environment for text, allocated by x_xgrab() */
char *x_tokenEnvBuild( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                       size_t *envLength )
{
   size_t count = x_tokenScan( text, length, isDelimiter, skip, NULL );
   size_t spans = count * sizeof( X_TOKEN_SPAN );
   X_TOKEN_ENV head = { { 0 }, 0, count, 0, length };
   char *env;

   *envLength = sizeof( X_TOKEN_ENV ) + spans + length;
   env = ( char * )x_xgrab( *envLength );
   memcpy( head.magic, s_tokenEnvMagic, 4 );
   memcpy( env, &head, sizeof( head ) );
   x_tokenScan( text, length, isDelimiter, skip, ( X_TOKEN_SPAN * )( env + sizeof( X_TOKEN_ENV ) ) );
   memcpy( env + sizeof( X_TOKEN_ENV ) + spans, text, length );

   return env;
}

/* Is env an environment of length bytes? */
int x_tokenEnvValid( const char *env, size_t length )
{
   X_TOKEN_ENV head;

   if( env == NULL || length < sizeof( X_TOKEN_ENV ) )
      return 0;

   memcpy( &head, env, sizeof( head ) );
   if( memcmp( head.magic, s_tokenEnvMagic, 4 ) != 0 )
      return 0;

   return length == sizeof( X_TOKEN_ENV ) + head.count * sizeof( X_TOKEN_SPAN ) + head.textLength;
}

/* The environment of argument n when it is a string (a copy, *owned is 1), else the global one; NULL without one */
char *x_tokenEnvLoad( X_CALL_CTX *ctx, int n, size_t *length, int *owned )
{
   *owned = X_ISCHAR( ctx, n );
   if( *owned )
   {
      if( !x_tokenEnvValid( x_parc( ctx, n ), x_parclen( ctx, n ) ) )
         return NULL;

      *length = x_parclen( ctx, n );
      return ( char * )x_xmemdup( x_parc( ctx, n ), *length );
   }

   *length = s_tokenEnvLength;

   return IIF( x_tokenEnvValid( s_tokenEnv, s_tokenEnvLength ), s_tokenEnv, NULL );
}

/* Write a changed copy back to argument n; the global environment was changed in place */
void x_tokenEnvSave( X_CALL_CTX *ctx, int n, char *env, size_t length, int owned )
{
   if( owned )
   {
      x_storclen( ctx, env, length, n );
      x_xfree( env );
   }
}

/* Release an environment from x_tokenEnvLoad() that did not change */
void x_tokenEnvRelease( char *env, int owned )
{
   if( owned && env != NULL )
      x_xfree( env );
}

/* The global environment, NULL without one */
const char *x_tokenEnvGlobal( size_t *length )
{
   *length = s_tokenEnvLength;

   return IIF( x_tokenEnvValid( s_tokenEnv, s_tokenEnvLength ), s_tokenEnv, NULL );
}

/* Replace the global environment with env, which was allocated by x_xgrab(); NULL clears it */
void x_tokenEnvSetGlobal( char *env, size_t length )
{
   if( s_tokenEnv != NULL )
      x_xfree( s_tokenEnv );

   s_tokenEnv = env;
   s_tokenEnvLength = length;
}

/* The number of tokens of the environment */
uint64_t x_tokenEnvCount( const char *env )
{
   X_TOKEN_ENV head;

   memcpy( &head, env, sizeof( head ) );

   return head.count;
}

/* The index of the token that TokenNext() returns next */
uint64_t x_tokenEnvNext( const char *env )
{
   X_TOKEN_ENV head;

   memcpy( &head, env, sizeof( head ) );

   return head.next;
}

/* Set the index of the token that TokenNext() returns next */
void x_tokenEnvSetNext( char *env, uint64_t next )
{
   X_TOKEN_ENV head;

   memcpy( &head, env, sizeof( head ) );
   head.next = next;
   memcpy( env, &head, sizeof( head ) );
}

/* Token index of the environment: its text, *start in the text and *length; NULL when there is no such token */
const char *x_tokenEnvToken( const char *env, uint64_t index, size_t *start, size_t *length )
{
   X_TOKEN_ENV head;
   const X_TOKEN_SPAN *tokens = ( const X_TOKEN_SPAN * )( env + sizeof( X_TOKEN_ENV ) );
   const char *text;

   memcpy( &head, env, sizeof( head ) );
   if( index >= head.count )
      return NULL;

   *start = tokens[index].start;
   *length = tokens[index].length;
   text = env + sizeof( X_TOKEN_ENV ) + head.count * sizeof( X_TOKEN_SPAN );

   return text + tokens[index].start;
}
