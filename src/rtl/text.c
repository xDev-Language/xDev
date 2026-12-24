/*Name
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: text.c
 *
 */

#include "classes.h"
#include "private.h"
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
} CASE_RANGE;

/* The functions of a picture: @B left, @C CR, @X DB, @( parentheses, @R the rest of the template, @! upper case,
   @D date, @E British, @Z blank for zero */
enum
{
   TF_LEFT = 1,
   TF_CREDIT = 2,
   TF_DEBIT = 4,
   TF_PAREN = 8,
   TF_REMAIN = 16,
   TF_UPPER = 32,
   TF_DATE = 64,
   TF_EURO = 128,
   TF_BLANK = 256
};

/* CharSort(): one sorting element, equal keys keep their order */
typedef struct
{
   const uint32_t *key;
   size_t index;
   size_t compare;
   int descending;
} CHARSORT_ITEM;

/* CStr() and ValToPrgExp(): text built piece by piece */
typedef struct
{
   char *data;
   size_t length;
   size_t size;
} TEXT_BUFFER;

/* ValToPrgExp(): the arrays and hashes being written, to find an array that contains itself */
typedef struct TEXT_PARENT
{
   const void *container;
   const struct TEXT_PARENT *parent;
} TEXT_PARENT;

static const CASE_RANGE caseRanges[] = {
   { 0x00C0, 0x00D6, 32, 1 }, { 0x00D8, 0x00DE, 32, 1 }, { 0x0100, 0x012E, 1, 2 }, { 0x0132, 0x0136, 1, 2 },
   { 0x0139, 0x0147, 1, 2 }, { 0x014A, 0x0176, 1, 2 }, { 0x0178, 0x0178, -121, 1 }, { 0x0179, 0x017D, 1, 2 },
   { 0x01CD, 0x01DB, 1, 2 }, { 0x01DE, 0x01EE, 1, 2 }, { 0x01F8, 0x021E, 1, 2 }, { 0x0222, 0x0232, 1, 2 },
   { 0x0386, 0x0386, 38, 1 }, { 0x0388, 0x038A, 37, 1 }, { 0x038C, 0x038C, 64, 1 }, { 0x038E, 0x038F, 63, 1 },
   { 0x0391, 0x03A1, 32, 1 }, { 0x03A3, 0x03AB, 32, 1 }, { 0x0400, 0x040F, 80, 1 }, { 0x0410, 0x042F, 32, 1 },
   { 0x0460, 0x0480, 1, 2 }, { 0x048A, 0x04BE, 1, 2 }, { 0x04C0, 0x04C0, 15, 1 }, { 0x04C1, 0x04CD, 1, 2 },
   { 0x04D0, 0x052E, 1, 2 }, { 0x0531, 0x0556, 48, 1 }, { 0x1E00, 0x1E94, 1, 2 }, { 0x1EA0, 0x1EFE, 1, 2 }
};

/* IsAlpha(): letters supported by the Unicode text functions */
static const uint16_t letterRanges[][2] = {
   { 0x0041, 0x005A }, { 0x0061, 0x007A }, { 0x00AA, 0x00AA }, { 0x00B5, 0x00B5 }, { 0x00BA, 0x00BA },
   { 0x00C0, 0x00D6 }, { 0x00D8, 0x00F6 }, { 0x00F8, 0x02AF }, { 0x0370, 0x0373 }, { 0x0376, 0x0377 },
   { 0x037B, 0x037D }, { 0x037F, 0x037F }, { 0x0386, 0x0386 }, { 0x0388, 0x03F5 }, { 0x03F7, 0x0481 },
   { 0x048A, 0x052F }, { 0x0531, 0x0556 }, { 0x0561, 0x0587 }, { 0x05D0, 0x05EA }, { 0x0620, 0x064A },
   { 0x066E, 0x06D3 }, { 0x0E01, 0x0E30 }, { 0x0E32, 0x0E33 }, { 0x0E40, 0x0E46 }, { 0x1E00, 0x1FFF },
   { 0x3041, 0x3096 }, { 0x30A1, 0x30FA }, { 0x3400, 0x4DBF }, { 0x4E00, 0x9FFF }, { 0xAC00, 0xD7A3 }
};

/* The screen characters of the control codes 0 to 31 (code page 437) */
static const uint16_t controlCharacters[32] = {
   0x2007, 0x263A, 0x263B, 0x2665, 0x2666, 0x2663, 0x2660, 0x2022,
   0x25D8, 0x25CB, 0x25D9, 0x2642, 0x2640, 0x266A, 0x266B, 0x263C,
   0x25BA, 0x25C4, 0x2195, 0x203C, 0x00B6, 0x00A7, 0x25AC, 0x21A8,
   0x2191, 0x2193, 0x2192, 0x2190, 0x221F, 0x2194, 0x25B2, 0x25BC
};

/* The Base64 alphabet */
static const char base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* MD5: the integer part of abs( sin( i + 1 ) ) * 2^32 */
static const uint32_t md5Sine[64] = {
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
static const unsigned char md5Shift[64] = {
   7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
   5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
   4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
   6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

/* The environment of the incremental tokenizer: this head, the tokens, then a copy of the text, it lives in
   tokenEnv or in a string variable passed as @cTokenEnv, and SaveToken() returns it as a string */
typedef struct
{
   char magic[4];
   uint32_t reserved;
   uint64_t count;
   uint64_t next;
   uint64_t textLength;
} TOKEN_ENV;

/* The default delimiters, without the bytes 138 and 141, which are part of UTF-8 characters */
static const char tokenDefault[] = "\0\t\n\r\x1A ,.;:!?/\\<>()^#&%+-*";
static const char tokenEnvMagic[4] = { 'X', 'T', 'K', '1' };

/* The delimiters before and after the token of the last Token() call, see TokenSep() */
static char tokenSepChar[2];
static int tokenSepFound[2];

/* The global environment of TokenInit() and TokenNext() */
static char *tokenEnv;
static size_t tokenEnvLength;

/* ---------------------------------------------------------------------------------------------
   Memo lines and Transform()
   --------------------------------------------------------------------------------------------- */

/* The next line of a memo from *pos: columns and widths count UTF-8 characters, a broken byte counts as one
   character and a line never ends inside a character. A soft carriage return takes no column and does not
   go to the line. Returns the columns of the line, the line goes to
   buffer, which needs room for 4 * width bytes, and its length in bytes to *used */
size_t memoNext( const char *text, size_t len, size_t *pos, size_t width, size_t tab, int wrap, char *buffer,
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

      /* A soft carriage return, Chr( 141 ) and a line feed: word wrap breaks the lines again, so the line
         goes on, without word wrap the line ends here */
      if( *pos + 2 < len && memcmp( text + *pos, "\xC2\x8D\n", 3 ) == 0 )
      {
         *pos += 3;
         if( wrap )
            continue;

         break;
      }

      if( !wrap && col >= width )
         break;

      utf8Decode( text, len, &next, &codepoint );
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

/* Bytes of the UTF-8 character at pos, a broken byte counts as one character */
static size_t transformStep( const char *text, size_t size, size_t pos )
{
   size_t next = pos;
   uint32_t codepoint;

   return IIF( utf8Decode( text, size, &next, &codepoint ), next - pos, 1 );
}

/* The function letters after @ up to a space, *pic and *picLen move to the template */
static unsigned transformFlags( const char **pic, size_t *picLen )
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
         flags |= TF_LEFT;
         break;

      case 'C':
         flags |= TF_CREDIT;
         break;

      case 'X':
         flags |= TF_DEBIT;
         break;

      case '(':
         flags |= TF_PAREN;
         break;

      case 'R':
         flags |= TF_REMAIN;
         break;

      case '!':
         flags |= TF_UPPER;
         break;

      case 'D':
         flags |= TF_DATE;
         break;

      case 'E':
         flags |= TF_EURO;
         break;

      case 'Z':
         flags |= TF_BLANK;
         break;
      }
   }

   return flags;
}

/* Is a template character a place for a character of the value? */
static int transformSlot( int ch )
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

/* Copy text, in upper case with upper, returns the bytes written */
static size_t transformCopy( char *buffer, const char *text, size_t size, int upper )
{
   if( upper )
      return utf8Case( buffer, text, size, 1 );

   memcpy( buffer, text, size );

   return size;
}

/* A string through a template, the template and the value are walked by characters, not by bytes */
static char *transformString( const ITEM *value, const char *pic, size_t picLen, unsigned flags, size_t *len )
{
   const char *text = value->u.string.data;
   size_t size = value->u.string.len;
   int upper = ( flags & TF_UPPER ) != 0;
   size_t pos = 0;
   size_t step, i;
   char datePic[13];
   char *buffer;

   if( flags & ( TF_DATE | TF_EURO ) )
   {
      dateFormat( "XXXXXXXX", datePic, setDateFormat( NULL ) );
      pic = datePic;
      picLen = strlen( pic );
   }

   /* A template position holds one character of up to 4 bytes */
   buffer = ( char * )xgrab( size + picLen * 4 + 1 );
   *len = 0;
   if( picLen == 0 )
      *len = transformCopy( buffer, text, size, upper );

   for( i = 0; i < picLen; i += step )
   {
      int ch, slot;

      step = transformStep( pic, picLen, i );
      ch = IIF( step == 1, toupper( ( unsigned char )pic[i] ), 0 );
      slot = transformSlot( ch );
      if( pos >= size )
      {
         /* @R: the rest of the template, spaces in the places */
         if( !( flags & TF_REMAIN ) )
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
         size_t width = transformStep( text, size, pos );
         unsigned char item = ( unsigned char )text[pos];

         if( ch == 'Y' )
            buffer[( *len )++] = IIF( item == 't' || item == 'T' || item == 'y' || item == 'Y', 'Y', 'N' );
         else
            *len += transformCopy( buffer + *len, text + pos, width, ch == '!' || upper );

         pos += width;
      }
      else
      {
         /* A template character, without @R it covers a character of the value */
         memcpy( buffer + *len, pic + i, step );
         *len += step;
         if( !( flags & TF_REMAIN ) )
            pos += transformStep( text, size, pos );
      }
   }

   if( picLen != 0 && ( flags & TF_REMAIN ) && pos == 0 )
      *len += transformCopy( buffer + *len, text, size, upper );

   /* @E: day and month change places */
   if( ( flags & TF_EURO ) && *len >= 5 )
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
static void transformBritish( const char *format, char british[13] )
{
   const char *fields = IIF( setCentury( -1 ), "DDMMYYYY", "DDMMYY" );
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
      {
         size_t size = 1;

         while( size < 4 && ( ( unsigned char )format[source + size] & 0xC0 ) == 0x80 )
            ++size;

         if( target + size > 12 )
            break;

         memcpy( british + target, format + source, size );
         target += size;
         source += size;
      }
   }

   british[target] = '\0';
}

/* A date in the SET DATE format with its separators */
static char *transformDate( const ITEM *value, unsigned flags, size_t *len )
{
   const char *format = setDateFormat( NULL );
   char date[9], british[13];
   char *buffer;

   if( flags & TF_EURO )
   {
      transformBritish( format, british );
      format = british;
   }

   buffer = ( char * )xgrab( 13 );
   dateFormat( dateToString( ( long )value->u.integer, date ), buffer, format );
   *len = strlen( buffer );

   return buffer;
}

/* The letter of a logical value for a place Y (Y/N) or L and # (T/F) */
static char transformLogicalChar( int value, int ch )
{
   if( ch == 'Y' )
      return IIF( value, 'Y', 'N' );

   return IIF( value, 'T', 'F' );
}

/* A logical value, the first place gets the letter, later places with @R get spaces */
static char *transformLogical( const ITEM *value, const char *pic, size_t picLen, unsigned flags, size_t *len )
{
   size_t pos = 0;
   int done = 0;
   char datePic[13];
   char *buffer;

   if( flags & ( TF_DATE | TF_EURO ) )
   {
      dateFormat( "99999999", datePic, setDateFormat( NULL ) );
      pic = datePic;
      picLen = strlen( pic );
   }

   buffer = ( char * )xgrab( picLen + 2 );
   *len = 0;
   do
   {
      int ch = IIF( pos < picLen, toupper( ( unsigned char )pic[pos] ), 'L' );

      if( ch == 'Y' || ch == 'L' || ch == '#' )
      {
         buffer[( *len )++] = IIF( done, ' ', transformLogicalChar( value->u.logical, ch ) );
         done = 1;
      }
      else
         buffer[( *len )++] = pic[pos];

      ++pos;
   } while( ( flags & TF_REMAIN ) && ( pos < picLen || !done ) );

   return buffer;
}

/* The digits of an integer, with absolute the digits of a negative number without the sign */
static int transformDigits( const ITEM *value, int absolute, char digits[32] )
{
   if( IS_UINT64( value ) )
      return snprintf( digits, 32, "%llu", ( unsigned long long )value->u.unsignedInteger );

   if( absolute )
      return snprintf( digits, 32, "%llu", ( unsigned long long )( 0 - ( uint64_t )value->u.integer ) );

   return snprintf( digits, 32, "%lld", ( long long )value->u.integer );
}

/* The number in width characters with decimals places, '*' when it does not fit */
static void transformNumberText( const ITEM *value, int absolute, int width, int decimals, char *num )
{
   double number = ItemAsDouble( value );
   char digits[32];
   int size, whole, needed;

   if( !IS_INTEGER( value ) )
   {
      needed = snprintf( num, ( size_t )width + 1, "%*.*f", width, decimals, mathRoundTo( IIF( absolute, -number, number ), decimals ) );
      if( needed < 0 || needed > width || !isfinite( number ) )
         memset( num, '*', ( size_t )width );

      return;
   }

   size = transformDigits( value, absolute, digits );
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
static void transformNumberPicture( const char *num, int width, const char *pic, size_t picLen, unsigned flags,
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
         buffer[at] = IIF( flags & TF_EURO, ',', '.' );
         ++pos;
      }
      else if( ch == ',' && at && pos < ( size_t )width )
      {
         char previous = buffer[at - 1];

         /* A separator between digits, before them it takes the character on its left */
         if( previous >= '0' && previous <= '9' )
            buffer[at] = IIF( flags & TF_EURO, '.', ',' );
         else
            buffer[at] = previous;

         if( previous == '-' )
            buffer[at - 1] = IIF( at > 1 && buffer[at - 2] != '$', buffer[at - 2], ' ' );
      }
      else
         buffer[at] = ch;
   }
}

/* @(: a negative number in parentheses, digits that do not fit become '*' */
static void transformParen( const char *pic, size_t picLen, char *buffer, size_t *len )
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
static char *transformNumber( const ITEM *value, const char *pic, size_t picLen, unsigned *flags, size_t *len,
                              size_t *offset )
{
   int width = 0;
   int decimals = 0;
   int point = 0;
   int isInt = IS_INTEGER( value );
   double number = ItemAsDouble( value );
   int negative = number < 0;
   int absolute = negative && ( *flags & ( TF_DEBIT | TF_PAREN ) );
   int noInt;
   char datePic[13];
   char *buffer, *num;
   size_t i;

   if( *flags & TF_DATE )
   {
      dateFormat( "99999999", datePic, setDateFormat( NULL ) );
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
      decimals = IIF( setFixed || !isInt, setDecimals, 0 );
      width = 10;
      if( isInt )
      {
         char digits[32];
         int size = transformDigits( value, 0, digits );

         if( size > width )
            width = size;
      }

      width += IIF( decimals, decimals + 1, 0 );
   }

   /* A template without whole digits, such as .99 */
   noInt = decimals > 0 && width == decimals + 1;
   width += noInt;
   num = ( char * )xgrab( ( size_t )width + 1 );
   transformNumberText( value, absolute, width, decimals, num );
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
   buffer = ( char * )xgrab( IIF( picLen, picLen, ( size_t )width ) + 5 );
   if( picLen == 0 )
   {
      *len = ( size_t )width;
      memcpy( buffer, num, *len );
      if( *flags & TF_EURO )
      {
         for( i = 0; i < *len; ++i )
         {
            if( buffer[i] == '.' )
               buffer[i] = ',';
         }
      }
   }
   else
      transformNumberPicture( num, width, pic, picLen, *flags, buffer, len );

   xfree( num );
   if( negative && ( *flags & TF_PAREN ) )
   {
      transformParen( pic, picLen, buffer, len );
      *offset = 1;
   }

   if( negative && ( *flags & TF_DEBIT ) )
   {
      memcpy( buffer + *len, " DB", 3 );
      *len += 3;
   }
   else if( number > 0 && ( *flags & TF_CREDIT ) )
   {
      memcpy( buffer + *len, " CR", 3 );
      *len += 3;
   }

   if( number != 0 )
      *flags &= ~TF_BLANK;

   return buffer;
}

/* Transform(): a value as text through a picture of functions (@...) and a template */
void transform( ITEM *result, const ITEM *value, const char *pic, size_t picLen )
{
   unsigned flags = transformFlags( &pic, &picLen );
   size_t len = 0;
   size_t offset = 0;
   char *buffer;

   if( value->type == IT_STRING )
      buffer = transformString( value, pic, picLen, flags, &len );
   else if( value->type == IT_DATE )
      buffer = transformDate( value, flags, &len );
   else if( value->type == IT_LOGICAL )
      buffer = transformLogical( value, pic, picLen, flags, &len );
   else
      buffer = transformNumber( value, pic, picLen, &flags, &len, &offset );

   /* @Z: blank, @B: the leading spaces move to the end */
   if( flags & TF_BLANK )
      memset( buffer, ' ', len );
   else if( flags & TF_LEFT )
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
   ItemPutStringBuffer( result, buffer, len );
}

/* ---------------------------------------------------------------------------------------------
   String API
   --------------------------------------------------------------------------------------------- */

/* A to Z only */
static int charUpperAscii( int ch )
{
   return IIF( ch >= 'a' && ch <= 'z', ch - ( 'a' - 'A' ), ch );
}

/* A to z only */
static int charLowerAscii( int ch )
{
   return IIF( ch >= 'A' && ch <= 'Z', ch + ( 'a' - 'A' ), ch );
}

/* Space, tab, CR, LF, VT or FF */
static int charWhiteSpaceAscii( int ch )
{
   return ch == ' ' || ( ch >= '\t' && ch <= '\r' );
}

/* Compare without case (A to Z) */
int xstricmp( const char *s1, const char *s2 )
{
   int ch1;
   int ch2;

   do
   {
      ch1 = charLowerAscii( ( unsigned char )*s1++ );
      ch2 = charLowerAscii( ( unsigned char )*s2++ );
   } while( ch1 == ch2 && ch1 != '\0' );

   return ch1 - ch2;
}

/* Compare length bytes without case (A to Z) */
int xstrnicmp( const char *s1, const char *s2, size_t length )
{
   int ch1 = 0;
   int ch2 = 0;

   while( length-- > 0 )
   {
      ch1 = charLowerAscii( ( unsigned char )*s1++ );
      ch2 = charLowerAscii( ( unsigned char )*s2++ );

      if( ch1 != ch2 || ch1 == '\0' )
         break;
   }

   return ch1 - ch2;
}

/* A to Z in place */
char *xstrupr( char *text )
{
   char *ptr = text;

   while( *ptr != '\0' )
   {
      *ptr = ( char )charUpperAscii( ( unsigned char )*ptr );
      ++ptr;
   }

   return text;
}

/* A to z in place */
char *xstrlow( char *text )
{
   char *ptr = text;

   while( *ptr != '\0' )
   {
      *ptr = ( char )charLowerAscii( ( unsigned char )*ptr );
      ++ptr;
   }

   return text;
}

/* The length of a string, at most maximum */
size_t xstrnlen( const char *text, size_t maximum )
{
   size_t length = 0;

   while( length < maximum && text[length] != '\0' )
      ++length;

   return length;
}

/* The length without trailing spaces (or white space with anySpace) */
size_t strRTrimLen( const char *text, size_t length, int anySpace )
{
   while( length > 0 )
   {
      unsigned char c = ( unsigned char )text[length - 1];

      if( anySpace && !charWhiteSpaceAscii( c ) )
         break;

      if( !anySpace && c != ' ' )
         break;

      --length;
   }

   return length;
}

/* The length without trailing spaces */
size_t strlentrim( const char *text )
{
   return strRTrimLen( text, strlen( text ), 0 );
}

/* A copy allocated by xgrab() */
char *xstrdup( const char *text )
{
   return xstrndup( text, strlen( text ) );
}

/* A copy of at most maximum bytes allocated by xgrab() */
char *xstrndup( const char *text, size_t maximum )
{
   size_t length = xstrnlen( text, maximum );
   char *copy = ( char * )xgrab( length + 1 );

   memcpy( copy, text, length );
   copy[length] = '\0';

   return copy;
}

/* A copy without leading and trailing spaces */
char *strduptrim( const char *text )
{
   return xstrndup( text, strlentrim( text ) );
}

/* Is the text only white space? */
int strEmpty( const char *text, size_t length )
{
   size_t i;

   for( i = 0; i < length; ++i )
   {
      if( !charWhiteSpaceAscii( ( unsigned char )text[i] ) )
         return 0;
   }

   return 1;
}

/* The position (from 1) of sub in text, 0 when not found */
size_t strAt( const char *sub, size_t subLen, const char *text, size_t textLen )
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

/* The position (from 1) of the last sub in text, 0 when not found */
size_t strRAt( const char *sub, size_t subLen, const char *text, size_t textLen )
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

/* strAt() without case */
size_t strAtI( const char *sub, size_t subLen, const char *text, size_t textLen )
{
   size_t i;
   size_t j;

   if( subLen == 0 || subLen > textLen )
      return 0;

   for( i = 0; i <= textLen - subLen; ++i )
   {
      for( j = 0; j < subLen; ++j )
      {
         if( charLowerAscii( ( unsigned char )text[i + j] ) != charLowerAscii( ( unsigned char )sub[j] ) )
            break;
      }

      if( j == subLen )
         return i + 1;
   }

   return 0;
}

/* Copy at most length bytes and a zero */
char *xstrncpy( char *dest, const char *source, size_t length )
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
char *xstrncat( char *dest, const char *source, size_t maximum )
{
   size_t length = xstrnlen( dest, maximum );

   if( length < maximum )
      xstrncpy( dest + length, source, maximum - length );
   else
      dest[maximum] = '\0';

   return dest;
}

/* Copy without trailing spaces */
char *strncpyTrim( char *dest, const char *source, size_t maximum )
{
   size_t length;

   xstrncpy( dest, source, maximum );
   length = strRTrimLen( dest, xstrnlen( dest, maximum ), 0 );
   dest[length] = '\0';

   return dest;
}

/* Copy in lower case (A to Z) */
char *strncpyLower( char *dest, const char *source, size_t length )
{
   size_t i = 0;

   while( i < length && source[i] != '\0' )
   {
      dest[i] = ( char )charLowerAscii( ( unsigned char )source[i] );
      ++i;
   }

   dest[i] = '\0';

   return dest;
}

/* Copy in upper case (a to z) */
char *strncpyUpper( char *dest, const char *source, size_t length )
{
   size_t i = 0;

   while( i < length && source[i] != '\0' )
   {
      dest[i] = ( char )charUpperAscii( ( unsigned char )source[i] );
      ++i;
   }

   dest[i] = '\0';

   return dest;
}

/* Copy in upper case without trailing spaces */
char *strncpyUpperTrim( char *dest, const char *source, size_t maximum )
{
   size_t length;

   strncpyUpper( dest, source, maximum );
   length = strRTrimLen( dest, xstrnlen( dest, maximum ), 0 );
   dest[length] = '\0';

   return dest;
}

/* The text without leading spaces, *length gets the new length */
const char *strLTrim( const char *text, size_t *length )
{
   while( *length > 0 && charWhiteSpaceAscii( ( unsigned char )*text ) )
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
static uint32_t unicodeScalar( uint32_t codepoint )
{
   return IIF( codepoint <= 0x10FFFF && !( codepoint >= 0xD800 && codepoint <= 0xDFFF ), codepoint, 0xFFFD );
}

/* The line end of the operating system */
const char *eol( void )
{
#if OS_WINDOWS
   return "\r\n";
#else
   return "\n";
#endif
}

/* The line end used by a text: CR LF, LF or CR, the line end of the system when it has none */
const char *eolDetect( const char *text, size_t length )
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

   return eol();
}

/* The screen character of a control code, other characters stay */
uint16_t u16Ctrl( uint16_t character )
{
   if( character < 32 )
      return controlCharacters[character];

   return IIF( character == 0x007F, 0x2302, character );
}

/* The number of UTF-8 bytes of a code point */
size_t utf8CharSize( uint32_t codepoint )
{
   codepoint = unicodeScalar( codepoint );
   if( codepoint < 0x80 )
      return 1;

   if( codepoint < 0x800 )
      return 2;

   return IIF( codepoint < 0x10000, 3, 4 );
}

/* Write a code point as UTF-8, NULL destination only measures, returns the number of bytes */
size_t utf8Encode( char *destination, uint32_t codepoint )
{
   size_t size;

   codepoint = unicodeScalar( codepoint );
   size = utf8CharSize( codepoint );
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
int utf8Decode( const char *source, size_t length, size_t *offset, uint32_t *codepoint )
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
int utf8Validate( const char *source, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( source == NULL )
      return length == 0;

   while( offset < length )
   {
      if( !utf8Decode( source, length, &offset, &codepoint ) )
         return 0;
   }

   return 1;
}

/* Is the number a code point that can be written as UTF-8? */
static int utf8ScalarNumber( double number, uint32_t *codepoint )
{
   if( !( number >= 0 && number <= 0x10FFFF ) )
      return 0;

   *codepoint = ( uint32_t )number;

   return number == *codepoint && ( *codepoint < 0xD800 || *codepoint > 0xDFFF );
}

/* The bytes first..after of the character at a position (from 1), 0 outside the text, -1 for broken UTF-8 */
static int utf8Character( const char *text, size_t length, double requested, size_t *first, size_t *after,
                          uint32_t *codepoint )
{
   size_t offset = 0, position;

   if( !( requested >= 1 && requested < ( double )SIZE_MAX ) || requested >= ( double )length + 1 )
      return 0;

   position = ( size_t )requested;
   while( offset < length )
   {
      *first = offset;
      if( !utf8Decode( text, length, &offset, codepoint ) )
         return -1;

      if( --position == 0 )
      {
         *after = offset;
         return 1;
      }
   }

   return 0;
}

void utf8Asc( CALL_CTX *ctx, const char *text, size_t length )
{
   uint32_t codepoint = 0;
   size_t offset = 0;

   if( length )
      utf8Decode( text, length, &offset, &codepoint );

   retnint( ctx, codepoint );
}

/* StrPeek(): the code (Unicode) of the character at a position, 0 outside the text */
void utf8Peek( CALL_CTX *ctx, const char *text, size_t length, double position )
{
   uint32_t codepoint = 0;
   size_t first, after;
   int found = utf8Character( text, length, position, &first, &after, &codepoint );

   ARGCHECK( ctx, found >= 0, "STRPEEK" );
   retnint( ctx, IIF( found, codepoint, 0 ) );
}

/* StrPoke(): the character at a position replaced by the character of a code (Unicode) */
void utf8Poke( CALL_CTX *ctx, const char *text, size_t length, double position, double number )
{
   uint32_t codepoint, previous;
   size_t first, after, encoded, total;
   char *result;
   int found;

   ARGCHECK( ctx, utf8ScalarNumber( number, &codepoint ), "STRPOKE" );
   found = utf8Character( text, length, position, &first, &after, &previous );
   ARGCHECK( ctx, found >= 0, "STRPOKE" );
   if( !found )
   {
      retclen( ctx, text, length );
      return;
   }

   encoded = utf8CharSize( codepoint );
   total = length - ( after - first );
   ARGCHECK( ctx, encoded <= SIZE_MAX - total - 1, "STRPOKE" );
   total += encoded;
   result = ( char * )xgrab( total + 1 );
   memcpy( result, text, first );
   utf8Encode( result + first, codepoint );
   memcpy( result + first + encoded, text + after, length - after );
   result[total] = '\0';
   storclen( ctx, result, total, 1 );
   retclen_buffer( ctx, result, total );
}

/* The number of characters of a UTF-8 text, a broken byte counts as one character */
size_t utf8Length( const char *source, size_t length )
{
   size_t offset = 0;
   size_t count = 0;
   uint32_t codepoint;

   if( source == NULL )
      return 0;

   while( offset < length )
   {
      utf8Decode( source, length, &offset, &codepoint );
      ++count;
   }

   return count;
}

/* The byte offset of character count (from 0), the length when the text is shorter */
size_t utf8Offset( const char *source, size_t length, size_t count )
{
   size_t offset = 0;
   uint32_t codepoint;

   while( count > 0 && offset < length )
   {
      utf8Decode( source, length, &offset, &codepoint );
      --count;
   }

   return offset;
}

/* SubStr(): characters from start, a negative start counts from the end */
void utf8SubStr( CALL_CTX *ctx, const char *text, size_t length, int64_t start, int hasCount, int64_t count )
{
   int64_t chars = ( int64_t )utf8Length( text, length );
   size_t first;

   if( start < 0 )
      start = IIF( chars + start + 1 < 1, 1, chars + start + 1 );
   else if( start == 0 )
      start = 1;

   if( start > chars )
   {
      retclen( ctx, "", 0 );
      return;
   }

   if( !hasCount || count > chars - ( start - 1 ) )
      count = chars - ( start - 1 );
   else if( count < 0 )
      count = 0;

   first = utf8Offset( text, length, ( size_t )( start - 1 ) );
   retclen( ctx, text + first, utf8Offset( text + first, length - first, ( size_t )count ) );
}

/* Left(): the first count characters */
void utf8Left( CALL_CTX *ctx, const char *text, size_t length, int64_t count )
{
   retclen( ctx, text, IIF( count <= 0, 0, utf8Offset( text, length, ( size_t )count ) ) );
}

/* Right(): the last count characters */
void utf8Right( CALL_CTX *ctx, const char *text, size_t length, int64_t count )
{
   size_t chars = utf8Length( text, length );
   size_t first;

   if( count <= 0 )
      first = length;
   else if( ( uint64_t )count >= chars )
      first = 0;
   else
      first = utf8Offset( text, length, chars - ( size_t )count );

   retclen( ctx, text + first, length - first );
}

/* The Pad*() functions: the text cut or padded to width characters with one fill character */
void utf8Pad( CALL_CTX *ctx, const char *text, size_t length, int64_t width, const char *fill, size_t fillLength,
              int leftPad, int rightPad, const char *operation )
{
   size_t total = IIF( width < 0, 0, ( size_t )width );
   size_t chars = utf8Length( text, length );
   size_t fillBytes, padTotal, padLeft, size, i;
   char *buffer, *cursor;

   if( chars >= total )
   {
      retclen( ctx, text, utf8Offset( text, length, total ) );
      return;
   }

   if( fill == NULL || fillLength == 0 )
   {
      fill = " ";
      fillLength = 1;
   }

   fillBytes = utf8Offset( fill, fillLength, 1 );
   padTotal = total - chars;
   if( padTotal > ( SIZE_MAX - length - 1 ) / fillBytes )
   {
      errorRaiseNamed( ctx->result, 1102, operation );
      return;
   }

   if( leftPad && rightPad )
      padLeft = padTotal / 2;
   else if( leftPad )
      padLeft = padTotal;
   else
      padLeft = 0;

   size = length + padTotal * fillBytes;
   buffer = ( char * )xgrab( size + 1 );
   cursor = buffer;
   for( i = 0; i < padLeft; ++i, cursor += fillBytes )
      memcpy( cursor, fill, fillBytes );

   memcpy( cursor, text, length );
   cursor += length;
   for( i = padLeft; i < padTotal; ++i, cursor += fillBytes )
      memcpy( cursor, fill, fillBytes );

   *cursor = '\0';
   retclen_buffer( ctx, buffer, size );
}

/* At(): the character position (from 1) of search between the characters start and end, 0 when not found */
int64_t utf8At( const char *search, size_t searchLength, const char *text, size_t length, int64_t start,
                int hasStart, int64_t end, int hasEnd )
{
   int64_t chars = ( int64_t )utf8Length( text, length );
   size_t first, last, from, found;
   uint32_t codepoint;

   start = IIF( !hasStart || start < 1, 1, start );
   end = IIF( !hasEnd || end > chars, chars, end );
   if( start > end )
      return 0;

   first = utf8Offset( text, length, ( size_t )( start - 1 ) );
   last = first + utf8Offset( text + first, length - first, ( size_t )( end - start + 1 ) );
   for( from = first; from < last && ( found = strAt( search, searchLength, text + from, last - from ) ) != 0; )
   {
      size_t at = from + found - 1;
      size_t offset = first;
      int64_t index = start;

      while( offset < at )
      {
         utf8Decode( text, length, &offset, &codepoint );
         ++index;
      }

      if( offset == at )
         return index;

      from = at + 1;
   }

   return 0;
}

/* RAt(): the character position (from 1) of the last search between the characters start and end */
void utf8RAt( CALL_CTX *ctx, const char *search, size_t searchLength, const char *text, size_t length,
              int64_t start, int hasStart, int64_t end, int hasEnd )
{
   int64_t chars;
   size_t first, last, found;

   ARGCHECK( ctx, utf8Validate( search, searchLength ) && utf8Validate( text, length ), "URAT" );
   chars = ( int64_t )utf8Length( text, length );
   start = IIF( !hasStart || start < 1, 1, start );
   end = IIF( !hasEnd || end > chars, chars, end );
   if( start > end )
   {
      retni( ctx, 0 );
      return;
   }

   first = utf8Offset( text, length, ( size_t )( start - 1 ) );
   last = first + utf8Offset( text + first, length - first, ( size_t )( end - start + 1 ) );
   found = strRAt( search, searchLength, text + first, last - first );
   retnint( ctx, IIF( found, start + ( int64_t )utf8Length( text + first, found - 1 ), 0 ) );
}

/* Stuff(): remove characters at start and insert a text there */
void utf8Stuff( CALL_CTX *ctx, const char *text, size_t length, int64_t start, int64_t remove, const char *insert,
                size_t insertLength )
{
   int64_t chars = ( int64_t )utf8Length( text, length );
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

   first = utf8Offset( text, length, ( size_t )head );
   after = first + utf8Offset( text + first, length - first, ( size_t )count );
   total = first + insertLength + ( length - after );
   buffer = ( char * )xgrab( total + 1 );

   memcpy( buffer, text, first );
   memcpy( buffer + first, insert, insertLength );
   memcpy( buffer + first + insertLength, text + after, length - after );
   buffer[total] = '\0';
   retclen_buffer( ctx, buffer, total );
}

/* A little endian number of size bytes, missing bytes are 0 */
static uint64_t binRead( const char *text, size_t length, size_t size )
{
   uint64_t value = 0;
   size_t i;

   for( i = 0; i < size; ++i )
      value |= ( uint64_t )IIF( i < length, ( unsigned char )text[i], 0 ) << ( i * 8 );

   return value;
}

/* Return a number as size little endian bytes */
static void binReturn( CALL_CTX *ctx, uint64_t value, size_t size )
{
   char buffer[8];
   size_t i;

   for( i = 0; i < size; ++i )
      buffer[i] = ( char )( ( value >> ( i * 8 ) ) & 0xFF );

   retclen( ctx, buffer, size );
}

/* Bin2U(): 4 little endian bytes as a number */
uint32_t binUInt32( const char *text, size_t length )
{
   return ( uint32_t )binRead( text, length, 4 );
}

/* 4 bytes as a FLOAT32 */
double binFloat32( const char *text, size_t length )
{
   uint32_t bits = ( uint32_t )binRead( text, length, 4 );
   float value;

   memcpy( &value, &bits, sizeof( value ) );

   return value;
}

/* 8 bytes as a FLOAT64 */
double binFloat64( const char *text, size_t length )
{
   uint64_t bits = binRead( text, length, 8 );
   double value;

   memcpy( &value, &bits, sizeof( value ) );

   return value;
}

/* U2Bin(): a number as 4 little endian bytes */
void binRetUInt32( CALL_CTX *ctx, uint32_t value )
{
   binReturn( ctx, value, 4 );
}

/* A FLOAT32 as 4 bytes */
void binRetFloat32( CALL_CTX *ctx, double value )
{
   float single = ( float )value;
   uint32_t bits;

   memcpy( &bits, &single, sizeof( bits ) );
   binReturn( ctx, bits, 4 );
}

/* A FLOAT64 as 8 bytes */
void binRetFloat64( CALL_CTX *ctx, double value )
{
   uint64_t bits;

   memcpy( &bits, &value, sizeof( bits ) );
   binReturn( ctx, bits, 8 );
}

/* A UTF-8 text as screen cells, returns the number of cells */
size_t utf8ToU16( const char *source, size_t length, uint16_t *destination, size_t capacity )
{
   size_t offset = 0;
   size_t count = 0;
   uint32_t codepoint;

   if( source == NULL )
      return 0;

   while( offset < length )
   {
      utf8Decode( source, length, &offset, &codepoint );
      if( count < capacity && destination != NULL )
         destination[count] = ( uint16_t )IIF( codepoint <= 0xFFFF, codepoint, 0xFFFD );

      ++count;
   }

   return count;
}

/* A UTF-8 text as UTF-16, returns the number of units */
size_t utf8ToUtf16( const char *source, size_t length, uint16_t *destination, size_t capacity )
{
   size_t offset = 0;
   size_t count = 0;
   uint32_t codepoint;

   if( source == NULL )
      return 0;

   while( offset < length )
   {
      utf8Decode( source, length, &offset, &codepoint );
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

/* A UTF-16 text as UTF-8, a lone surrogate becomes U+FFFD, returns the number of bytes */
size_t utf16ToUtf8( const uint16_t *source, size_t length, char *destination, size_t capacity )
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

      size = utf8CharSize( codepoint );
      if( targetIndex + size <= capacity && destination != NULL )
         utf8Encode( destination + targetIndex, codepoint );

      targetIndex += size;
   }

   return targetIndex;
}

/* A UTF-16 copy with a zero at the end, allocated by xgrab() */
uint16_t *utf8ToUtf16Alloc( const char *source, size_t length, size_t *resultLength )
{
   size_t count = utf8ToUtf16( source, length, NULL, 0 );
   uint16_t *result = ( uint16_t * )xgrabArray( count + 1, sizeof( uint16_t ) );

   utf8ToUtf16( source, length, result, count );
   result[count] = 0;
   if( resultLength != NULL )
      *resultLength = count;

   return result;
}

/* A UTF-8 copy with a zero at the end, allocated by xgrab() */
char *utf16ToUtf8Alloc( const uint16_t *source, size_t length, size_t *resultLength )
{
   size_t count = utf16ToUtf8( source, length, NULL, 0 );
   char *result = ( char * )xgrabArray( count + 1, sizeof( char ) );

   utf16ToUtf8( source, length, result, count );
   result[count] = '\0';
   if( resultLength != NULL )
      *resultLength = count;

   return result;
}

/* The UTF-8 text a key types, 0 bytes for a key that types nothing */
size_t inkeyKeyText( int key, char *text )
{
   int character = INKEY_ISCHAR( key ) || INKEY_ISUNICODE( key );
   int plain = INKEY_VALUE( key ) >= 128 || !( INKEY_FLAGS( key ) & ( KF_CTRL | KF_ALT ) );
   int value;

   if( character && plain )
      value = INKEY_VALUE( key );
   else
   {
      value = inkeyKeyStd( key );
      if( value >= 128 )
         return 0;
   }

   return IIF( value >= 32 && value != 127, utf8Encode( text, ( uint32_t )value ), 0 );
}

/* ---------------------------------------------------------------------------------------------
   Letter case
   --------------------------------------------------------------------------------------------- */

/* The uppercase pair of a code point */
uint32_t transformUpper( uint32_t codepoint )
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

   for( i = 0; i < sizeof( caseRanges ) / sizeof( caseRanges[0] ); ++i )
   {
      const CASE_RANGE *range = &caseRanges[i];
      int64_t upper = ( int64_t )codepoint - range->delta;

      if( upper >= range->first && upper <= range->last && ( upper - range->first ) % range->step == 0 )
         return ( uint32_t )upper;
   }

   return codepoint;
}

/* The lowercase pair of a code point */
uint32_t utf8LowerChar( uint32_t codepoint )
{
   size_t i;

   if( codepoint < 0x80 )
      return IIF( codepoint >= 'A' && codepoint <= 'Z', codepoint + 32, codepoint );

   if( codepoint == 0x0130 )
      return 0x0069;

   for( i = 0; i < sizeof( caseRanges ) / sizeof( caseRanges[0] ); ++i )
   {
      const CASE_RANGE *range = &caseRanges[i];

      if( codepoint >= range->first && codepoint <= range->last && ( codepoint - range->first ) % range->step == 0 )
         return ( uint32_t )( ( int64_t )codepoint + range->delta );
   }

   return codepoint;
}

/* Convert a text to one case and return its new length, destination holds at least length bytes. Broken UTF-8 bytes
   are copied unchanged, so binary data and UTF-8 text stay intact. */
size_t utf8Case( char *destination, const char *source, size_t length, int upper )
{
   size_t offset = 0;
   size_t first;
   size_t written = 0;
   uint32_t codepoint;

   while( offset < length )
   {
      first = offset;
      if( utf8Decode( source, length, &offset, &codepoint ) )
      {
         codepoint = IIF( upper, transformUpper( codepoint ), utf8LowerChar( codepoint ) );
         written += utf8Encode( destination + written, codepoint );
      }
      else
         destination[written++] = source[first];
   }

   return written;
}

/* Is the code point a letter of the supported alphabets? */
static int utf8IsLetter( uint32_t codepoint )
{
   size_t i;

   for( i = 0; i < sizeof( letterRanges ) / sizeof( letterRanges[0] ); ++i )
   {
      if( codepoint >= letterRanges[i][0] && codepoint <= letterRanges[i][1] )
         return 1;
   }

   return 0;
}

/* IsAlpha(), IsAlNum(), IsUpper() and IsLower() test the first character of a text */
int utf8IsAlpha( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   return utf8Decode( text, length, &offset, &codepoint ) && utf8IsLetter( codepoint );
}

/* IsAlNum(): a letter or a digit */
int utf8IsAlnum( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( !utf8Decode( text, length, &offset, &codepoint ) )
      return 0;

   return utf8IsLetter( codepoint ) || ( codepoint >= '0' && codepoint <= '9' );
}

/* IsUpper() */
int utf8IsUpper( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   return utf8Decode( text, length, &offset, &codepoint ) && utf8LowerChar( codepoint ) != codepoint;
}

/* IsLower() */
int utf8IsLower( const char *text, size_t length )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( !utf8Decode( text, length, &offset, &codepoint ) )
      return 0;

   /* Sharp s has no single uppercase letter */
   return transformUpper( codepoint ) != codepoint || codepoint == 0x00DF;
}

/* AChoice(): does the text start with the character of the key, in either case */
int inkeyStartsWith( int key, const char *text, size_t length )
{
   char keyText[4];
   size_t keyLength = inkeyKeyText( key, keyText );
   size_t offset = 0;
   uint32_t keyCodepoint, codepoint;

   if( keyLength == 0 || !utf8Decode( keyText, keyLength, &offset, &keyCodepoint ) )
      return 0;

   offset = 0;
   if( !utf8Decode( text, length, &offset, &codepoint ) )
      return 0;

   return transformUpper( codepoint ) == transformUpper( keyCodepoint );
}

/* ---------------------------------------------------------------------------------------------
   Hex and Base64
   --------------------------------------------------------------------------------------------- */

/* The value of a hex digit, -1 for another character */
static int hexValue( char c )
{
   if( c >= '0' && c <= '9' )
      return c - '0';

   if( c >= 'A' && c <= 'F' )
      return c - 'A' + 10;

   if( c >= 'a' && c <= 'f' )
      return c - 'a' + 10;

   return -1;
}

/* The value of a Base64 character, also of the URL alphabet, -1 for another character */
static int base64Value( char c )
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

/* Upper case hex digits of an unsigned 64-bit value, with leading zeros up to width, a longer value is not cut */
char *numToHex( uint64_t value, int width, size_t *resultLength )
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
   result = ( char * )xgrab( size + 1 );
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
static void textAdd( TEXT_BUFFER *text, const char *data, size_t length )
{
   if( text->length + length + 1 > text->size )
   {
      text->size = ( text->length + length + 1 ) * 2;
      text->data = ( char * )xrealloc( text->data, text->size );
   }

   memcpy( text->data + text->length, data, length );
   text->length += length;
   text->data[text->length] = '\0';
}

/* Append a C string */
static void textAddC( TEXT_BUFFER *text, const char *data )
{
   textAdd( text, data, strlen( data ) );
}

/* The built text and its length */
static char *textEnd( TEXT_BUFFER *text, size_t *length )
{
   if( text->data == NULL )
      textAdd( text, "", 0 );

   *length = text->length;

   return text->data;
}

/* A number as Str() writes it, width 10 is Str() without a length, 0 is the bare number */
static void textNumber( TEXT_BUFFER *text, const ITEM *item, int width )
{
   char buffer[64];
   int size;

   if( IS_UINT64( item ) )
      size = snprintf( buffer, sizeof( buffer ), "%*llu", width, ( unsigned long long )item->u.unsignedInteger );
   else if( IS_INTEGER( item ) )
      size = snprintf( buffer, sizeof( buffer ), "%*lld", width, ( long long )item->u.integer );
   else
      size = snprintf( buffer, sizeof( buffer ), "%*.15g", width, item->u.dbl );

   textAdd( text, buffer, ( size_t )size );
}

/* A date as DToS() writes it: YYYYMMDD, 8 spaces for an empty date */
static void textDate( TEXT_BUFFER *text, const ITEM *item )
{
   char buffer[9];

   textAdd( text, dateToString( ( long )item->u.integer, buffer ), 8 );
}

/* Arrays, hashes, objects, blocks and pointers as CStr() describes them */
static void textLabel( TEXT_BUFFER *text, const ITEM *item )
{
   char buffer[64];
   char *hex;
   size_t length;

   if( IS_HASH( item ) )
   {
      snprintf( buffer, sizeof( buffer ), "{ Hash of %zu Items }", hashLen( item ) );
      textAddC( text, buffer );
   }
   else if( IS_OBJECT( item ) )
   {
      textAddC( text, "{ " );
      textAddC( text, objGetClsName( item ) );
      textAddC( text, " Object }" );
   }
   else if( IS_ARRAY( item ) )
   {
      snprintf( buffer, sizeof( buffer ), "{ Array of %lld Items }", ( long long )ArrayLen( item ) );
      textAddC( text, buffer );
   }
   else if( IS_BLOCK( item ) )
      textAddC( text, "{|| Block }" );
   else
   {
      hex = numToHex( ( uint64_t )( uintptr_t )item->u.pointer, 0, &length );
      textAdd( text, hex, length );
      xfree( hex );
   }
}

/* CStr(): any value as a text for the screen or a log */
char *valToCStr( const ITEM *item, size_t *length )
{
   TEXT_BUFFER text = { NULL, 0, 0 };

   if( IS_NIL( item ) )
      textAddC( &text, "NIL" );
   else if( IS_STRING( item ) )
      textAdd( &text, item->u.string.data, item->u.string.len );
   else if( IS_NUMERIC( item ) )
      textNumber( &text, item, 10 );
   else if( IS_DATE( item ) )
      textDate( &text, item );
   else if( IS_LOGICAL( item ) )
      textAddC( &text, IIF( item->u.logical, ".T.", ".F." ) );
   else
      textLabel( &text, item );

   return textEnd( &text, length );
}

/* A string literal: printable parts in quotes, control characters as Chr( n ), joined with + */
static void textString( TEXT_BUFFER *text, const char *data, size_t length )
{
   size_t i = 0, start;
   char buffer[16];

   if( length == 0 )
      textAddC( text, "\"\"" );

   while( i < length )
   {
      if( i > 0 )
         textAddC( text, " + " );

      if( ( unsigned char )data[i] < 32 || data[i] == 127 )
      {
         snprintf( buffer, sizeof( buffer ), "Chr( %d )", ( unsigned char )data[i++] );
         textAddC( text, buffer );
         continue;
      }

      start = i;
      while( i < length && ( unsigned char )data[i] >= 32 && data[i] != 127 )
         ++i;

      if( !memchr( data + start, '"', i - start ) )
      {
         textAddC( text, "\"" );
         textAdd( text, data + start, i - start );
         textAddC( text, "\"" );
      }
      else if( !memchr( data + start, '\'', i - start ) )
      {
         textAddC( text, "'" );
         textAdd( text, data + start, i - start );
         textAddC( text, "'" );
      }
      else
      {
         textAddC( text, "e\"" );
         for( ; start < i; ++start )
         {
            if( data[start] == '"' || data[start] == '\\' )
               textAddC( text, "\\" );

            textAdd( text, data + start, 1 );
         }

         textAddC( text, "\"" );
      }
   }
}

/* Write a value as an expression */
static void textPrgExp( TEXT_BUFFER *text, const ITEM *item, const TEXT_PARENT *parent )
{
   TEXT_PARENT self = { NULL, parent };
   const TEXT_PARENT *walk;
   size_t i, count;

   if( IS_NIL( item ) )
      textAddC( text, "NIL" );
   else if( IS_STRING( item ) )
      textString( text, item->u.string.data, item->u.string.len );
   else if( IS_NUMERIC( item ) )
      textNumber( text, item, 0 );
   else if( IS_DATE( item ) )
   {
      textAddC( text, "SToD( \"" );
      if( item->u.integer != 0 )
         textDate( text, item );

      textAddC( text, "\" )" );
   }
   else if( IS_LOGICAL( item ) )
      textAddC( text, IIF( item->u.logical, ".T.", ".F." ) );
   else if( IS_POINTER( item ) )
   {
      textAddC( text, "0x" );
      textLabel( text, item );
   }
   else if( IS_OBJECT( item ) || IS_BLOCK( item ) )
      textLabel( text, item );
   else
   {
      /* An array or a hash inside itself cannot be written as an expression */
      for( walk = parent; walk != NULL; walk = walk->parent )
      {
         if( walk->container == item->u.array )
         {
            textAddC( text, "NIL" );
            return;
         }
      }

      self.container = item->u.array;
      if( IS_HASH( item ) )
      {
         count = hashLen( item );
         textAddC( text, IIF( count, "{ ", "{ =>" ) );
         for( i = 1; i <= count; ++i )
         {
            textAddC( text, IIF( i > 1, ", ", "" ) );
            textPrgExp( text, hashKeyAt( item, i ), &self );
            textAddC( text, " => " );
            textPrgExp( text, hashValueAt( item, i ), &self );
         }

         textAddC( text, " }" );
      }
      else
      {
         count = ArrayLen( item );
         textAddC( text, IIF( count, "{ ", "{" ) );
         for( i = 1; i <= count; ++i )
         {
            textAddC( text, IIF( i > 1, ", ", "" ) );
            textPrgExp( text, ArrayGetItemPtr( item, i ), &self );
         }

         textAddC( text, IIF( count, " }", "}" ) );
      }
   }
}

/* ValToPrgExp(): a value as an expression that gives the value again, not for objects and blocks */
char *valToPrgExp( const ITEM *item, size_t *length )
{
   TEXT_BUFFER text = { NULL, 0, 0 };

   textPrgExp( &text, item, NULL );

   return textEnd( &text, length );
}

/* Upper case hex digits of every byte, with the separator between bytes */
char *hexEncode( const char *data, size_t length, const char *separator, size_t separatorLength,
                 size_t *resultLength )
{
   static const char digits[] = "0123456789ABCDEF";
   size_t size = length * 2 + IIF( length > 0, ( length - 1 ) * separatorLength, 0 );
   char *result = ( char * )xgrab( size + 1 );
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

/* Bytes from pairs of hex digits, characters that are not hex digits are skipped */
char *hexDecode( const char *text, size_t length, size_t *resultLength )
{
   char *result = ( char * )xgrab( length / 2 + 1 );
   size_t count = 0;
   int high = -1;
   size_t i;

   for( i = 0; i < length; i++ )
   {
      int value = hexValue( text[i] );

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
char *base64Encode( const char *data, size_t length, size_t *resultLength )
{
   size_t size = ( length + 2 ) / 3 * 4;
   char *result = ( char * )xgrab( size + 1 );
   const unsigned char *in = ( const unsigned char * )data;
   char *out = result;
   size_t i;

   for( i = 0; i + 2 < length; i += 3 )
   {
      *out++ = base64[in[i] >> 2];
      *out++ = base64[( ( in[i] & 0x03 ) << 4 ) | ( in[i + 1] >> 4 )];
      *out++ = base64[( ( in[i + 1] & 0x0F ) << 2 ) | ( in[i + 2] >> 6 )];
      *out++ = base64[in[i + 2] & 0x3F];
   }

   if( i < length )
   {
      *out++ = base64[in[i] >> 2];
      if( i + 1 < length )
      {
         *out++ = base64[( ( in[i] & 0x03 ) << 4 ) | ( in[i + 1] >> 4 )];
         *out++ = base64[( in[i + 1] & 0x0F ) << 2];
      }
      else
      {
         *out++ = base64[( in[i] & 0x03 ) << 4];
         *out++ = '=';
      }

      *out++ = '=';
   }

   *out = '\0';
   *resultLength = size;

   return result;
}

/* Base64 and its URL variant, line breaks and other characters outside the alphabet are skipped,
   decoding stops at the first '=' */
char *base64Decode( const char *text, size_t length, size_t *resultLength )
{
   char *result = ( char * )xgrab( length / 4 * 3 + 3 );
   size_t count = 0;
   uint32_t bits = 0;
   int filled = 0;
   size_t i;

   for( i = 0; i < length && text[i] != '='; i++ )
   {
      int value = base64Value( text[i] );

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
static void md5Block( uint32_t state[4], const unsigned char block[64] )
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

      f += a + md5Sine[i] + words[g];
      a = d;
      d = c;
      c = b;
      b += ( f << md5Shift[i] ) | ( f >> ( 32 - md5Shift[i] ) );
   }

   state[0] += a;
   state[1] += b;
   state[2] += c;
   state[3] += d;
}

/* Start a digest */
void md5Init( MD5_STATE *md5 )
{
   md5->state[0] = 0x67452301;
   md5->state[1] = 0xEFCDAB89;
   md5->state[2] = 0x98BADCFE;
   md5->state[3] = 0x10325476;
   md5->length = 0;
}

/* Add data to a digest */
void md5Update( MD5_STATE *md5, const void *data, size_t length )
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
         md5Block( md5->state, md5->buffer );
         used = 0;
      }
   }
}

/* The digest as 32 lowercase hex digits and a zero byte */
void md5Final( MD5_STATE *md5, char hex[33] )
{
   static const unsigned char padding[64] = { 0x80 };
   uint64_t bits = md5->length * 8;
   size_t used = ( size_t )( md5->length % 64 );
   unsigned char size[8];
   int i;

   for( i = 0; i < 8; ++i )
      size[i] = ( unsigned char )( bits >> ( 8 * i ) );

   md5Update( md5, padding, IIF( used < 56, 56 - used, 120 - used ) );
   md5Update( md5, size, 8 );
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
static int charSortCompare( const void *a, const void *b )
{
   const CHARSORT_ITEM *first = ( const CHARSORT_ITEM * )a;
   const CHARSORT_ITEM *second = ( const CHARSORT_ITEM * )b;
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
   text), compare characters from offset inside each element are compared by their code, and equal elements keep
   their order */
void charSort( uint32_t *result, const uint32_t *text, size_t skip, size_t count, size_t element, size_t compare,
               size_t offset, int descending )
{
   CHARSORT_ITEM *items;
   size_t i;

   if( count < 2 )
      return;

   items = ( CHARSORT_ITEM * )xgrabArray( count, sizeof( CHARSORT_ITEM ) );
   for( i = 0; i < count; ++i )
   {
      items[i].key = text + skip + i * element + offset;
      items[i].index = i;
      items[i].compare = compare;
      items[i].descending = descending;
   }

   qsort( items, count, sizeof( CHARSORT_ITEM ), charSortCompare );
   for( i = 0; i < count; ++i )
      memcpy( result + skip + i * element, items[i].key - offset, element * sizeof( uint32_t ) );

   xfree( items );
}

/* A range bound of RangeRem() and RangeRepl(): a character code or the first character of a string, 0 for "" */
uint32_t rangeBound( CALL_CTX *ctx, int n )
{
   return ucodeArg( ctx, n, 0 );
}

/* Is the character code c in the range, a range that runs back to front wraps past the last code */
int rangeHas( uint32_t first, uint32_t last, uint32_t c )
{
   return IIF( first <= last, c >= first && c <= last, c >= first || c <= last );
}

/* ---------------------------------------------------------------------------------------------
   Character helpers of the API: Char*(), Pad*(), Pos*(), AtNum(), Rem*()/Repl*() and Center()
   --------------------------------------------------------------------------------------------- */

/* The offset of the nth occurrence of search in text, the last one when occurrence < 1, ignoring
   the first ignored bytes, occurrences do not overlap, SIZE_MAX when not found */
size_t atNumFind( const char *search, size_t searchLength, const char *text, size_t textLength,
                  int64_t occurrence, int64_t ignored )
{
   size_t offset = utf8Offset( text, textLength, ( size_t )IIF( ignored > 0, ignored, 0 ) );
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
void charFilter( CALL_CTX *ctx, const char *chars, size_t charsLength, const char *text, size_t length,
                 int keep )
{
   size_t listCount, count, i;
   size_t kept = 0;
   uint32_t *list = ucodes( chars, charsLength, &listCount );
   uint32_t *codes = ucodes( text, length, &count );

   /* The characters are UTF-8 characters, in the list as in the text */
   for( i = 0; i < count; ++i )
   {
      if( ucodeListed( list, listCount, codes[i] ) == keep )
         codes[kept++] = codes[i];
   }

   xfree( list );
   ucodesReturn( ctx, codes, kept );
}

/* The character argument n as one UTF-8 character: the first character of a string, or the character of a
   code point, a space without it. A number that is no code point stays the byte it was */
void ucharArg( CALL_CTX *ctx, int n, UTF8_CHAR *c )
{
   uint32_t codepoint;

   c->bytes[0] = ' ';
   c->size = 1;

   if( ARG_ISCHAR( ctx, n ) && parclen( ctx, n ) > 0 )
   {
      c->size = utf8Offset( parc( ctx, n ), parclen( ctx, n ), 1 );
      memcpy( c->bytes, parc( ctx, n ), c->size );
   }
   else if( ARG_ISNUM( ctx, n ) && utf8ScalarNumber( parnd( ctx, n ), &codepoint ) )
      c->size = utf8Encode( c->bytes, codepoint );
   else if( ARG_ISNUM( ctx, n ) )
      c->bytes[0] = ( char )parni( ctx, n );
}

/* Whether the character c starts at byte pos of text */
int ucharAt( const char *text, size_t length, size_t pos, const UTF8_CHAR *c )
{
   return pos <= length && length - pos >= c->size && memcmp( text + pos, c->bytes, c->size ) == 0;
}

/* How many times the character repeats at the beginning or, with fromRight, at the end of text */
size_t ucharRun( const char *text, size_t length, const UTF8_CHAR *c, int fromRight )
{
   size_t count = 0;
   size_t used = 0;

   while( length - used >= c->size )
   {
      size_t pos = IIF( fromRight, length - used - c->size, used );

      if( !ucharAt( text, length, pos, c ) )
         break;

      used += c->size;
      ++count;
   }

   return count;
}

/* Count copies of the character, returns the end of the copies */
char *ucharFill( char *destination, const UTF8_CHAR *c, size_t count )
{
   size_t i;

   for( i = 0; i < count; ++i, destination += c->size )
      memcpy( destination, c->bytes, c->size );

   return destination;
}

/* The characters of a UTF-8 text as codes, in an array of xgrab() with room for one code per byte
   a broken byte becomes UCODE_BYTE + the byte, so it comes back unchanged */
uint32_t *ucodes( const char *text, size_t length, size_t *count )
{
   uint32_t *codes = ( uint32_t * )xgrab( ( length + 1 ) * sizeof( uint32_t ) );
   size_t offset = 0;
   size_t first;
   uint32_t codepoint;

   *count = 0;
   while( offset < length )
   {
      first = offset;
      if( utf8Decode( text, length, &offset, &codepoint ) )
         codes[( *count )++] = codepoint;
      else
         codes[( *count )++] = UCODE_BYTE + ( unsigned char )text[first];
   }

   return codes;
}

/* The codes as a UTF-8 string of xgrab() */
char *ucodesString( const uint32_t *codes, size_t count, size_t *length )
{
   char *text = ( char * )xgrab( count * 4 + 1 );
   size_t i;

   *length = 0;
   for( i = 0; i < count; ++i )
   {
      if( codes[i] >= UCODE_BYTE )
         text[( *length )++] = ( char )( codes[i] - UCODE_BYTE );
      else
         *length += utf8Encode( text + *length, codes[i] );
   }

   text[*length] = '\0';

   return text;
}

/* Returns the codes as a UTF-8 string and releases them */
void ucodesReturn( CALL_CTX *ctx, uint32_t *codes, size_t count )
{
   size_t length;
   char *text = ucodesString( codes, count, &length );

   xfree( codes );
   retclen_buffer( ctx, text, length );
}

/* The character argument n as a code: the first character of a string, or a code point, def without it.
   A number that is no code point keeps its low byte */
uint32_t ucodeArg( CALL_CTX *ctx, int n, uint32_t def )
{
   size_t offset = 0;
   uint32_t codepoint;

   if( ARG_ISCHAR( ctx, n ) && parclen( ctx, n ) > 0 )
   {
      if( utf8Decode( parc( ctx, n ), parclen( ctx, n ), &offset, &codepoint ) )
         return codepoint;

      return UCODE_BYTE + ( unsigned char )parc( ctx, n )[0];
   }

   if( ARG_ISNUM( ctx, n ) && utf8ScalarNumber( parnd( ctx, n ), &codepoint ) )
      return codepoint;

   if( ARG_ISNUM( ctx, n ) )
      return ( uint32_t )( parni( ctx, n ) & 0xFF );

   return def;
}

/* Is the code in the list? */
int ucodeListed( const uint32_t *list, size_t count, uint32_t code )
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
   the first one that does not, 0 when there is none. The positions count characters, test gets the text
   from the character on */
int64_t posFind( const char *text, size_t length, int64_t ignored, int ( *test )( const char *, size_t ),
                 int negate )
{
   size_t skip = ( size_t )IIF( ignored > 0, ignored, 0 );
   size_t i = utf8Offset( text, length, skip );
   size_t position = skip;
   uint32_t codepoint;

   while( i < length )
   {
      ++position;
      if( ( test( text + i, length - i ) != 0 ) != negate )
         return ( int64_t )position;

      utf8Decode( text, length, &i, &codepoint );
   }

   return 0;
}

/* A 16-bit value as 2 bytes, low byte first */
void binRetUInt16( CALL_CTX *ctx, uint16_t value )
{
   char bytes[2];

   bytes[0] = ( char )( value & 0xFF );
   bytes[1] = ( char )( value >> 8 );
   retclen( ctx, bytes, sizeof( bytes ) );
}

/* The hex digits at the start of text as a number, 0 when it does not fit into 64 bits */
int hexNumber( const char *text, size_t length, uint64_t *result )
{
   uint64_t value = 0;
   size_t i;
   int digit;

   for( i = 0; i < length; ++i )
   {
      digit = hexValue( text[i] );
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
void hexToNum( CALL_CTX *ctx )
{
   uint64_t value;

   if( !hexNumber( parc( ctx, 1 ), parclen( ctx, 1 ), &value ) )
   {
      errorRaiseNamed( ctx->result, 3106, "HEXTONUM" );
      return;
   }

   if( value <= INT64_MAX )
      retnint( ctx, ( int64_t )value );
   else
      retnint( ctx, -1 - ( int64_t )( UINT64_MAX - value ) );
}

/* AtSkipStrings(): the position (from 1) of search outside of quoted strings and [ ], 0 when not found */
size_t atSkipStrings( const char *search, size_t searchLength, const char *text, size_t length )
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

         found = strAt( search, searchLength, text + start, position - start );
         if( found != 0 )
            return start + found;
      }
   }

   return 0;
}

/* WildMatch(): * matches any characters, ? one character of UTF-8, without full the pattern may match the
   start of text */
int wildMatch( const char *pattern, size_t patternLength, const char *text, size_t length, int full )
{
   size_t position = 0;
   size_t current = 0;
   size_t star = SIZE_MAX;
   size_t retry = 0;
   uint32_t codepoint;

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
      else if( more && pattern[position] == '?' )
      {
         ++position;
         utf8Decode( text, length, &current, &codepoint );
      }
      else if( more && pattern[position] == text[current] )
      {
         ++position;
         ++current;
      }
      else if( star != SIZE_MAX && retry < length )
      {
         position = star;
         utf8Decode( text, length, &retry, &codepoint );
         current = retry;
      }
      else
         return 0;
   }
}

/* BPeek() reads and BPoke() writes one byte of a string, a position outside does nothing */
void stringByte( CALL_CTX *ctx, int write )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   double requested = parnd( ctx, 2 );
   size_t position;
   char *result;

   if( !( requested >= 1 && requested < ( double )SIZE_MAX ) || requested >= ( double )length + 1 )
   {
      if( write )
         retclen( ctx, text, length );
      else
         retni( ctx, 0 );

      return;
   }

   position = ( size_t )requested - 1;
   if( !write )
   {
      retni( ctx, ( unsigned char )text[position] );
      return;
   }

   result = ( char * )xmemdup( text, length + 1 );
   result[position] = ( char )parni( ctx, 3 );
   storclen( ctx, result, length, 1 );
   retclen_buffer( ctx, result, length );
}

/* Checksum(): CRC-32, or the sum of the bytes in the low 24 bits and the length in the high byte */
uint32_t textCheckSum( const char *text, size_t length, int crc )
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

/* StrDel(): the characters of the text under a space of the mask, and all characters past the mask */
void strDelete( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   const char *mask = parc( ctx, 2 );
   size_t length = parclen( ctx, 1 );
   size_t maskLength = parclen( ctx, 2 );
   size_t written = 0;
   size_t offset = 0;
   size_t maskOffset = 0;
   size_t start;
   uint32_t codepoint, maskCodepoint;
   char *result = ( char * )xgrab( length + 1 );

   while( offset < length )
   {
      start = offset;
      utf8Decode( text, length, &offset, &codepoint );
      maskCodepoint = ' ';
      if( maskOffset < maskLength )
         utf8Decode( mask, maskLength, &maskOffset, &maskCodepoint );

      if( maskCodepoint == ' ' )
      {
         memcpy( result + written, text + start, offset - start );
         written += offset - start;
      }
   }

   result[written] = '\0';
   retclen_buffer( ctx, result, written );
}

/* UUEncode(): lines of 45 bytes, each byte group of 3 as 4 characters, ending with a ` line */
char *uuEncode( const char *data, size_t length, size_t *resultLength )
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
   result = ( char * )xgrab( size + 1 );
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
static int uuBegin( const char *line, size_t lineLength )
{
   return lineLength > 10 && memcmp( line, "begin ", 6 ) == 0;
}

/* Is the mode of a begin line three octal digits and a space? */
static int uuMode( const char *line )
{
   int i;

   for( i = 6; i < 9; ++i )
   {
      if( line[i] < '0' || line[i] > '7' )
         return 0;
   }

   return line[9] == ' ';
}

/* UUDecode(): the data of UU lines, with or without the begin and end envelope, NULL for a broken text */
char *uuDecode( const char *data, size_t length, size_t *resultLength )
{
   size_t position = 0;
   size_t written = 0;
   size_t end, lineLength, count, expected, i, j;
   int envelope = 0;
   int zero = 0;
   int ended = 0;
   int digit;
   uint32_t triple;
   char *result = ( char * )xgrab( length + 1 );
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
      if( end == lineLength && uuBegin( line, lineLength ) )
      {
         if( !uuMode( line ) )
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
   xfree( result );

   return NULL;
}

/* UUEncode() and UUDecode(): the result, or error 1102 for a broken text */
void uuResult( CALL_CTX *ctx, int decode )
{
   size_t length = parclen( ctx, 1 );
   size_t resultLength;
   char *result;

   if( !decode && ARG_ISNUM( ctx, 2 ) )
      length = ( size_t )parnint( ctx, 2 );

   if( decode )
      result = uuDecode( parc( ctx, 1 ), length, &resultLength );
   else
      result = uuEncode( parc( ctx, 1 ), length, &resultLength );

   if( result == NULL )
      errorRaiseNamed( ctx->result, 1102, IIF( decode, "UUDECODE", "UUENCODE" ) );
   else
      retclen_buffer( ctx, result, resultLength );
}

/* The length of the line ending at position: CR LF, CR or LF, or one of the given endings, 0 for none */
static size_t readLineDelimiter( const char *text, size_t length, size_t position, const ITEM *endings )
{
   size_t i, count, size;
   const char *ending;

   if( endings == NULL || IS_NIL( endings ) )
   {
      if( text[position] == '\r' )
         return IIF( position + 1 < length && text[position + 1] == '\n', 2, 1 );

      return IIF( text[position] == '\n', 1, 0 );
   }

   count = IIF( IS_ARRAY( endings ), ArrayLen( endings ), 1 );
   for( i = 1; i <= count; ++i )
   {
      if( IS_ARRAY( endings ) )
      {
         ending = ArrayGetCPtr( endings, i );
         size = ArrayGetCLen( endings, i );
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
void textReadLineCall( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   const ITEM *endings = paritem( ctx, 2 );
   size_t length = parclen( ctx, 1 );
   size_t width = ( size_t )parnint( ctx, 3 );
   size_t tab = ( size_t )parnintdef( ctx, 4, 4 );
   size_t columns = 0;
   size_t blank = SIZE_MAX;
   size_t afterBlank = 0;
   size_t position, start, end, next, delimiter, step, i;
   int64_t requested = parnintdef( ctx, 6, 1 );
   int wrap = parldef( ctx, 5, 1 );
   int found = 0;

   if( endings != NULL && IS_ARRAY( endings ) )
   {
      for( i = 1; i <= ( size_t )ArrayLen( endings ); ++i )
      {
         const ITEM *item = ArrayGetItemPtr( endings, i );

         if( !IS_STRING( item ) || item->u.string.len == 0 )
         {
            errorRaiseNamed( ctx->result, 1102, "READLINE" );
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
      delimiter = readLineDelimiter( text, length, position, endings );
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

   storl( ctx, found, 7 );
   storl( ctx, next >= length, 8 );
   stornint( ctx, ( int64_t )end, 9 );
   stornint( ctx, ( int64_t )next, 10 );
   ret( ctx );
}

/* ---------------------------------------------------------------------------------------------
   Text functions of the API
   --------------------------------------------------------------------------------------------- */

/* AnsiToHtml(): escape HTML markup characters in a UTF-8 string while preserving existing entities */
void textAnsiToHtml( CALL_CTX *ctx )
{
   const char *source = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t capacity;
   size_t input;
   size_t output = 0;
   char *result;

   if( length > ( SIZE_MAX - 1 ) / 5 )
   {
      errorRaiseNamed( ctx->result, 1102, "ANSITOHTML" );
      return;
   }

   capacity = length * 5 + 1;
   result = ( char * )xgrab( capacity );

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
   retclen_buffer( ctx, result, output );
}

/* BAt(): the position in bytes of a substring within a string */
void textAt( CALL_CTX *ctx )
{
   const char *search = parc( ctx, 1 );
   size_t searchLen = parclen( ctx, 1 );
   const char *text = parc( ctx, 2 );
   size_t textLen = parclen( ctx, 2 );

   int64_t start = IIF( pcount( ctx ) >= 3, parnint( ctx, 3 ), 1 );
   int64_t end = IIF( pcount( ctx ) >= 4, parnint( ctx, 4 ), ( int64_t )textLen );

   if( start < 1 )
      start = 1;

   if( end > ( int64_t )textLen )
      end = ( int64_t )textLen;

   if( start > end )
   {
      retni( ctx, 0 );
      return;
   }

   size_t found = strAt( search, searchLen, text + ( start - 1 ), ( size_t )( end - start + 1 ) );

   retni( ctx, IIF( found, ( int )( found + ( size_t )( start - 1 ) ), 0 ) );
}

/* ATokens(): split a string into tokens based on a delimiter */
void textATokens( CALL_CTX *ctx )
{
   const char *text;
   const char *delimiter;
   size_t length, delimiterLength, position, start, count, index;
   int eolDelimiter, collapse, skipQuotes, doubleQuotesOnly;
   char quote;

   text = parc( ctx, 1 );
   length = parclen( ctx, 1 );
   eolDelimiter = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );
   delimiter = IIF( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ), parc( ctx, 2 ), " " );
   delimiterLength = IIF( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ), parclen( ctx, 2 ), 1 );
   collapse = !eolDelimiter && !( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) );
   skipQuotes = parldef( ctx, 3, 0 );
   doubleQuotesOnly = parldef( ctx, 4, 0 );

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

   ArrayNew( ctx->result, count );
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
         ArraySetCL( ctx->result, index++, text + start, position - start );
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

   ArraySetCL( ctx->result, index, text + start, length - start );
}

void textChr( CALL_CTX *ctx )
{
   int64_t code = parnint( ctx, 1 );
   char result[4];

   if( code < 0 )
   {
      retclen( ctx, "", 0 );
      return;
   }

   if( code > 0x10FFFF || ( code >= 0xD800 && code <= 0xDFFF ) )
      code = 0xFFFD;

   retclen( ctx, result, utf8Encode( result, ( uint32_t )code ) );
}

/* Descend(): create a descending index key value */
void textDescend( CALL_CTX *ctx )
{
   const ITEM *item = paritem( ctx, 1 );

   if( IS_STRING( item ) )
   {
      const char *text = parc( ctx, 1 );
      size_t length = parclen( ctx, 1 );
      char *buffer = ( char * )xgrab( length + 1 );
      size_t i;

      for( i = 0; i < length; ++i )
         buffer[i] = ( char )( 255 - ( unsigned char )text[i] );

      buffer[length] = '\0';

      retclen_buffer( ctx, buffer, length );
   }
   else if( IS_DOUBLE( item ) )
      retnd( ctx, -parnd( ctx, 1 ) );
   else
      retnint( ctx, -parnint( ctx, 1 ) );
}

/* HardCR(): replace soft carriage returns with hard carriage returns. A soft carriage return is Chr( 141 ),
   in UTF-8 the bytes C2 8D, and it is replaced only when a line feed follows it */
void textHardCR( CALL_CTX *ctx )
{
   size_t i;

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   char *buffer = ( char * )xgrab( length + 1 );
   size_t pos = 0;

   for( i = 0; i < length; ++i )
   {
      if( i + 2 < length && memcmp( text + i, "\xC2\x8D\n", 3 ) == 0 )
      {
         buffer[pos++] = '\r';
         ++i;
      }
      else
         buffer[pos++] = text[i];
   }

   buffer[pos] = '\0';

   retclen_buffer( ctx, buffer, pos );
}

/* BLeft(): the first bytes of a string */
void textLeft( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   int64_t count = parnint( ctx, 2 );

   if( count < 0 )
      count = 0;

   if( ( uint64_t )count > length )
      count = ( int64_t )length;

   retclen( ctx, text, ( size_t )count );
}

/* Len(): the number of characters of a string, or the number of elements of an array or a hash */
void textLen( CALL_CTX *ctx )
{
   const ITEM *item = paritem( ctx, 1 );

   if( item != NULL && item->type == IT_ARRAY )
   {
      retnint( ctx, ArrayLen( item ) );
      return;
   }

   if( item != NULL && item->type == IT_HASH )
   {
      retnint( ctx, ( int64_t )hashLen( item ) );
      return;
   }

   if( item == NULL || item->type != IT_STRING )
      ( void )errorRaise( ctx->result, 1111, item, NULL );
   else
      retnint( ctx, ( int64_t )utf8Length( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

/* MemoLine(): extract a line of text from a character string or memo field */
void textMemoLine( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t len = parclen( ctx, 1 ), pos = 0;
   int64_t width = parnintdef( ctx, 2, 79 );
   size_t tab = ( size_t )parnintdef( ctx, 4, 4 );
   int wrap = parldef( ctx, 5, 1 );
   int64_t line = parnintdef( ctx, 3, 1 );

   if( width <= 0 || line < 1 )
   {
      retc( ctx, "" );
      return;
   }
   while( --line )
   {
      if( pos >= len )
         break;

      memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
   }

   /* A line number greater than the number of lines of MLCount() gives an empty string */
   if( line != 0 || pos >= len )
   {
      retc( ctx, "" );
      return;
   }

   /* The width counts characters: a UTF-8 character takes up to 4 bytes, the spaces after the text one each */
   char *buffer = ( char * )xgrab( ( size_t )width * 4 + 1 );
   size_t used = 0;
   size_t cols = memoNext( text, len, &pos, ( size_t )width, tab, wrap, buffer, &used );
   size_t total = used + ( size_t )width - cols;

   memset( buffer + used, ' ', ( size_t )width - cols );
   buffer[total] = '\0';
   retclen_buffer( ctx, buffer, total );
}

/* MemoTran(): replace carriage return/linefeeds in character strings */
void textMemoTran( CALL_CTX *ctx )
{
   size_t i;

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   /* A replacement is the first UTF-8 character of its argument, up to 4 bytes in place of 2 or 3 */
   const char *hard = IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), ";" );
   const char *soft = IIF( ARG_ISCHAR( ctx, 3 ), parc( ctx, 3 ), " " );
   size_t hardLength = transformStep( hard, IIF( ARG_ISCHAR( ctx, 2 ), parclen( ctx, 2 ), 1 ), 0 );
   size_t softLength = transformStep( soft, IIF( ARG_ISCHAR( ctx, 3 ), parclen( ctx, 3 ), 1 ), 0 );
   char *buffer = ( char * )xgrab( length * 2 + 1 );
   size_t pos = 0;

   for( i = 0; i < length; ++i )
   {
      if( text[i] == '\r' && i + 1 < length && text[i + 1] == '\n' )
      {
         memcpy( buffer + pos, hard, hardLength );
         pos += hardLength;
         ++i;
      }
      else if( i + 2 < length && memcmp( text + i, "\xC2\x8D\n", 3 ) == 0 )
      {
         /* a soft carriage return, Chr( 141 ), and a line feed */
         memcpy( buffer + pos, soft, softLength );
         pos += softLength;
         i += 2;
      }
      else
         buffer[pos++] = text[i];
   }

   buffer[pos] = '\0';

   retclen_buffer( ctx, buffer, pos );
}

/* MLCount(): count the number of lines in a character string or memo field */
void textMLCount( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t len = parclen( ctx, 1 ), pos = 0;
   int64_t width = parnintdef( ctx, 2, 79 );
   size_t tab = ( size_t )parnintdef( ctx, 3, 4 );
   int wrap = parldef( ctx, 4, 1 );
   size_t count = 0;

   if( width > 0 )
   {
      while( pos < len )
      {
         memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
         ++count;
      }
   }

   retns( ctx, ( ptrdiff_t )count );
}

/* MLCToPos(): return position of a string based on line and column position */
void textMLCToPos( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t len = parclen( ctx, 1 );
   int64_t width = parnint( ctx, 2 );
   int64_t line = parnint( ctx, 3 );
   int64_t col = parnint( ctx, 4 );
   size_t tab = ( size_t )parnintdef( ctx, 5, 4 );
   int wrap = parldef( ctx, 6, 1 );
   size_t pos = 0;

   if( width > 4 && line > 0 )
   {
      while( --line && pos < len )
         memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );

      if( line == 0 )
      {
         size_t start = pos;
         size_t next = pos;
         size_t scan;

         memoNext( text, len, &next, ( size_t )width, tab, wrap, NULL, NULL );
         while( pos < next )
         {
            uint32_t codepoint;

            scan = start;
            if( ( int64_t )memoNext( text, pos, &scan, ( size_t )width, tab, wrap, NULL, NULL ) >= col )
               break;

            /* a soft carriage return is passed whole, it takes no column */
            if( pos + 2 < len && memcmp( text + pos, "\xC2\x8D\n", 3 ) == 0 )
            {
               pos += 3;
               continue;
            }

            utf8Decode( text, len, &pos, &codepoint );
         }
      }
   }

   /* The position counts characters */
   retns( ctx, ( ptrdiff_t )utf8Length( text, pos ) + 1 );
}

/* MLPos(): determine the position of a line in a string or memo field */
void textMLPos( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t len = parclen( ctx, 1 ), pos = 0;
   int64_t width = parnint( ctx, 2 );
   size_t tab = ( size_t )parnintdef( ctx, 4, 4 );
   int wrap = parldef( ctx, 5, 1 );
   int64_t line = parnint( ctx, 3 );

   if( width <= 0 || line < 1 )
   {
      retns( ctx, 0 );
      return;
   }
   while( --line )
   {
      if( pos >= len )
         break;

      memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
   }

   /* The position counts characters. A line after the last one gives the length of the text */
   retns( ctx, ( ptrdiff_t )( utf8Length( text, pos ) + ( pos < len ) ) );
}

/* MPosToLC(): return line/ column position of a string based on a position */
void textMPosToLC( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t len = parclen( ctx, 1 );
   int64_t width = parnint( ctx, 2 );
   int64_t target = parnint( ctx, 3 ) - 1;
   size_t tab = ( size_t )parnintdef( ctx, 4, 4 );
   int wrap = parldef( ctx, 5, 1 );
   size_t pos = 0;
   size_t start = 0;
   int64_t line = 0;
   size_t col = 0;

   /* nPos counts characters, target becomes the byte offset of that character */
   if( width > 0 && target >= 0 && ( size_t )target <= utf8Length( text, len ) )
   {
      target = ( int64_t )utf8Offset( text, len, ( size_t )target );
      do
      {
         start = pos;
         memoNext( text, len, &pos, ( size_t )width, tab, wrap, NULL, NULL );
         ++line;
      }
      while( pos <= ( size_t )target && pos < len );

      /* A position on the line feed of a soft carriage return has the column of the soft carriage return,
         which takes no column */
      if( target >= 2 && ( size_t )target < len && memcmp( text + target - 2, "\xC2\x8D\n", 3 ) == 0 )
         target -= 2;

      col = memoNext( text, ( size_t )target, &start, ( size_t )width, tab, wrap, NULL, NULL );
   }

   reta( ctx, 2 );
   ArraySetNInt( ctx->result, 1, line );
   ArraySetNInt( ctx->result, 2, ( int64_t )col );
}

/* Occurs(): count the occurrences of a substring, also those that overlap */
void textOccurs( CALL_CTX *ctx )
{
   const char *search = parc( ctx, 1 );
   size_t searchLength = parclen( ctx, 1 );
   const char *text = parc( ctx, 2 );
   size_t textLength = parclen( ctx, 2 );
   size_t offset;
   int64_t count = 0;

   for( offset = 0; searchLength > 0 && offset + searchLength <= textLength; ++offset )
   {
      if( memcmp( text + offset, search, searchLength ) == 0 )
         ++count;
   }

   retnint( ctx, count );
}

/* BRAt(): the position in bytes of the last occurrence of a substring */
void textRAt( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 2 );
   size_t searchLen = parclen( ctx, 1 );
   size_t textLen = parclen( ctx, 2 );
   int64_t start = parnint( ctx, 3 );
   int64_t end = IIF( pcount( ctx ) >= 4, parnint( ctx, 4 ), ( int64_t )textLen );

   if( start < 1 )
      start = 1;

   if( end > ( int64_t )textLen )
      end = ( int64_t )textLen;

   if( start > end )
   {
      retni( ctx, 0 );
      return;
   }

   size_t found = strRAt( parc( ctx, 1 ), searchLen, text + ( start - 1 ), ( size_t )( end - start + 1 ) );

   retni( ctx, IIF( found, ( int )( found + ( size_t )( start - 1 ) ), 0 ) );
}

/* Replicate(): return a string repeated a specified number of times */
void textReplicate( CALL_CTX *ctx )
{
   int64_t i;

   const char *text = parc( ctx, 1 );
   size_t textLen = parclen( ctx, 1 );
   int64_t count = parnint( ctx, 2 );

   if( count < 0 )
      count = 0;

   char *buffer = ( char * )IIF( textLen != 0, xgrabArray( ( size_t )count + 1, textLen ), xgrab( 1 ) );
   size_t resultLength = ( size_t )count * textLen;

   for( i = 0; i < count; ++i )
      memcpy( buffer + ( size_t )i * textLen, text, textLen );

   buffer[resultLength] = '\0';

   retclen_buffer( ctx, buffer, resultLength );
}

/* BRight(): the last bytes of a string */
void textRight( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   int64_t count = parnint( ctx, 2 );

   if( count < 0 )
      count = 0;

   if( ( uint64_t )count > length )
      count = ( int64_t )length;

   retclen( ctx, text + ( length - ( size_t )count ), ( size_t )count );
}

/* SoundEx(): convert a character string to "soundex" form */
void textSoundEx( CALL_CTX *ctx )
{
   static const char codes[] = "01230120022455012623010202";
   size_t i;

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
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

   retclen( ctx, result, 4 );
}

/* StrTran(): search and replace characters within a string or memo field */
void textStrTran( CALL_CTX *ctx )
{
   int64_t start = IIF( pcount( ctx ) >= 4, parnint( ctx, 4 ), 1 );
   int64_t count = IIF( pcount( ctx ) >= 5, parnint( ctx, 5 ), -1 );

   if( start == 0 || count == 0 )
   {
      retclen( ctx, "", 0 );
      return;
   }

   const char *text = parc( ctx, 1 );
   const char *search = parc( ctx, 2 );
   size_t textLen = parclen( ctx, 1 );
   size_t searchLen = parclen( ctx, 2 );
   size_t replaceLen = parclen( ctx, 3 );
   const char *replace = IIF( replaceLen > 0, parc( ctx, 3 ), "" );

   if( searchLen == 0 || searchLen > textLen || start < 0 )
   {
      ItemReturn( ctx, paritem( ctx, 1 ) );
      return;
   }

   if( count < 0 )
      count = INT64_MAX;

   size_t maxLen = textLen + IIF( replaceLen > searchLen, ( textLen / searchLen ) * ( replaceLen - searchLen ), 0 );
   char *buffer = ( char * )xgrab( maxLen + 1 );
   size_t outLen = 0;
   size_t pos = 0;
   size_t occurrence = 0;
   size_t replaced = 0;
   size_t found;

   while( replaced < ( size_t )count && ( found = strAt( search, searchLen, text + pos, textLen - pos ) ) != 0 )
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

   retclen_buffer( ctx, buffer, outLen );
}

/* BStuff(): delete and insert bytes in a string */
void textStuff( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   const char *insert = parc( ctx, 4 );
   size_t textLen = parclen( ctx, 1 );
   size_t insertLen = parclen( ctx, 4 );
   int64_t start = parnint( ctx, 2 );
   int64_t removeLen = parnint( ctx, 3 );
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
   buffer = ( char * )xgrab( total + 1 );

   memcpy( buffer, text, head );
   memcpy( buffer + head, insert, insertLen );
   memcpy( buffer + head + insertLen, text + head + removeCount, textLen - head - removeCount );
   buffer[total] = '\0';

   retclen_buffer( ctx, buffer, total );
}

/* BSubStr(): the bytes of a string from a byte position */
void textSubStr( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   int64_t length = ( int64_t )parclen( ctx, 1 );
   int64_t start = parnint( ctx, 2 );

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
      retclen( ctx, "", 0 );
      return;
   }

   int64_t count = IIF( pcount( ctx ) >= 3, parnint( ctx, 3 ), length - start + 1 );

   if( count < 0 )
      count = 0;

   if( start - 1 + count > length )
      count = length - ( start - 1 );

   retclen( ctx, text + ( start - 1 ), ( size_t )count );
}

/* Chars(): the code points of a UTF-8 string as strings, a combining mark and an invalid byte are own elements */
void textUChars( CALL_CTX *ctx )
{
   const char *text;
   size_t length, offset, start, index;
   uint32_t codepoint;

   text = parc( ctx, 1 );
   length = parclen( ctx, 1 );
   ArrayNew( ctx->result, ( int64_t )utf8Length( text, length ) );
   offset = 0;
   index = 1;
   while( offset < length )
   {
      start = offset;
      utf8Decode( text, length, &offset, &codepoint );
      ArraySetCL( ctx->result, index++, text + start, offset - start );
   }
}

/* ---------------------------------------------------------------------------------------------
   Tokens: Token(), NumToken(), AtToken(), TokenLower(), TokenUpper() and TokenSep()
   --------------------------------------------------------------------------------------------- */

/* The delimiter table: the characters of list, or the default list when list is NULL */
void tokenDelimiters( const char *list, size_t length, unsigned char isDelimiter[256] )
{
   size_t i;

   if( list == NULL )
   {
      list = tokenDefault;
      length = sizeof( tokenDefault ) - 1;
   }

   memset( isDelimiter, 0, 256 );
   for( i = 0; i < length; ++i )
      isDelimiter[( unsigned char )list[i]] = 1;
}

/* Count the tokens of text and, when tokens is not NULL, store where they are, without skip the delimiters between
   tokens are skipped, with skip > 0 up to skip delimiters end one token, so empty tokens count too */
size_t tokenScan( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                  TOKEN_SPAN *tokens )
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

/* All tokens of text, allocated by xgrab() */
TOKEN_SPAN *tokenList( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                       size_t *count )
{
   TOKEN_SPAN *tokens;

   *count = tokenScan( text, length, isDelimiter, skip, NULL );
   tokens = ( TOKEN_SPAN * )xgrabArray( *count + 1, sizeof( TOKEN_SPAN ) );
   tokenScan( text, length, isDelimiter, skip, tokens );

   return tokens;
}

/* TokenLower() and TokenUpper(): change the first character of the first count tokens of text */
void tokenCase( char *text, size_t length, const unsigned char isDelimiter[256], size_t skip, int64_t count,
                int upper )
{
   size_t found, i;
   TOKEN_SPAN *tokens = tokenList( text, length, isDelimiter, skip, &found );

   for( i = 0; i < found && ( int64_t )i < count; ++i )
   {
      if( tokens[i].length > 0 )
      {
         size_t start = tokens[i].start;
         size_t offset = start;
         uint32_t codepoint, changed;

         /* The text is changed in place, so a letter whose pair takes fewer bytes stays as it is */
         if( utf8Decode( text, start + tokens[i].length, &offset, &codepoint ) )
         {
            changed = IIF( upper, transformUpper( codepoint ), utf8LowerChar( codepoint ) );
            if( utf8CharSize( changed ) == offset - start )
               utf8Encode( text + start, changed );
         }
      }
   }

   xfree( tokens );
}

/* Remember the separators of token for TokenSep(): the first characters of the delimiter runs before and after it
   a NULL token clears them */
void tokenSepFind( const char *text, size_t length, const unsigned char isDelimiter[256], const TOKEN_SPAN *token )
{
   tokenSepFound[0] = 0;
   tokenSepFound[1] = 0;
   if( token == NULL )
      return;

   if( token->start > 0 && isDelimiter[( unsigned char )text[token->start - 1]] )
   {
      size_t first = token->start - 1;

      while( first > 0 && isDelimiter[( unsigned char )text[first - 1]] )
         --first;

      tokenSepChar[0] = text[first];
      tokenSepFound[0] = 1;
   }

   if( token->start + token->length < length )
   {
      tokenSepChar[1] = text[token->start + token->length];
      tokenSepFound[1] = 1;
   }
}

/* The separator before (after 0) or after the token of the last Token() call, the length is 0 or 1 */
size_t tokenSep( int after, const char **separator )
{
   int side = IIF( after, 1, 0 );

   *separator = &tokenSepChar[side];

   return ( size_t )tokenSepFound[side];
}

/* ---------------------------------------------------------------------------------------------
   Incremental tokenizer: TokenInit(), TokenNext(), TokenNum(), TokenAt(), TokenEnd(), TokenExit(),
   SaveToken() and RestToken()
   --------------------------------------------------------------------------------------------- */

/* A new environment for text, allocated by xgrab() */
char *tokenEnvBuild( const char *text, size_t length, const unsigned char isDelimiter[256], size_t skip,
                     size_t *envLength )
{
   size_t count = tokenScan( text, length, isDelimiter, skip, NULL );
   size_t spans = count * sizeof( TOKEN_SPAN );
   TOKEN_ENV head = { { 0 }, 0, count, 0, length };
   char *env;

   *envLength = sizeof( TOKEN_ENV ) + spans + length;
   env = ( char * )xgrab( *envLength );
   memcpy( head.magic, tokenEnvMagic, 4 );
   memcpy( env, &head, sizeof( head ) );
   tokenScan( text, length, isDelimiter, skip, ( TOKEN_SPAN * )( env + sizeof( TOKEN_ENV ) ) );
   memcpy( env + sizeof( TOKEN_ENV ) + spans, text, length );

   return env;
}

/* Is env an environment of length bytes? */
int tokenEnvValid( const char *env, size_t length )
{
   TOKEN_ENV head;

   if( env == NULL || length < sizeof( TOKEN_ENV ) )
      return 0;

   memcpy( &head, env, sizeof( head ) );
   if( memcmp( head.magic, tokenEnvMagic, 4 ) != 0 )
      return 0;

   /* The environment may come from the program: the counts must fit in the string and every token in the text */
   size_t room = length - sizeof( TOKEN_ENV );
   const TOKEN_SPAN *tokens = ( const TOKEN_SPAN * )( env + sizeof( TOKEN_ENV ) );
   uint64_t i;

   if( head.count > room / sizeof( TOKEN_SPAN ) || head.textLength != room - head.count * sizeof( TOKEN_SPAN ) )
      return 0;

   for( i = 0; i < head.count; ++i )
   {
      TOKEN_SPAN span;

      memcpy( &span, tokens + i, sizeof( span ) );
      if( span.start > head.textLength || span.length > head.textLength - span.start )
         return 0;
   }

   return 1;
}

/* The environment of argument n when it is a string (a copy, *owned is 1), else the global one, NULL without one */
char *tokenEnvLoad( CALL_CTX *ctx, int n, size_t *length, int *owned )
{
   *owned = ARG_ISCHAR( ctx, n );
   if( *owned )
   {
      if( !tokenEnvValid( parc( ctx, n ), parclen( ctx, n ) ) )
         return NULL;

      *length = parclen( ctx, n );
      return ( char * )xmemdup( parc( ctx, n ), *length );
   }

   *length = tokenEnvLength;

   return IIF( tokenEnvValid( tokenEnv, tokenEnvLength ), tokenEnv, NULL );
}

/* Write a changed copy back to argument n, the global environment was changed in place */
void tokenEnvSave( CALL_CTX *ctx, int n, char *env, size_t length, int owned )
{
   if( owned )
   {
      storclen( ctx, env, length, n );
      xfree( env );
   }
}

/* Release an environment from tokenEnvLoad() that did not change */
void tokenEnvRelease( char *env, int owned )
{
   if( owned && env != NULL )
      xfree( env );
}

/* The global environment, NULL without one */
const char *tokenEnvGlobal( size_t *length )
{
   *length = tokenEnvLength;

   return IIF( tokenEnvValid( tokenEnv, tokenEnvLength ), tokenEnv, NULL );
}

/* Replace the global environment with env, which was allocated by xgrab(), NULL clears it */
void tokenEnvSetGlobal( char *env, size_t length )
{
   if( tokenEnv != NULL )
      xfree( tokenEnv );

   tokenEnv = env;
   tokenEnvLength = length;
}

/* The number of tokens of the environment */
uint64_t tokenEnvCount( const char *env )
{
   TOKEN_ENV head;

   memcpy( &head, env, sizeof( head ) );

   return head.count;
}

/* The index of the token that TokenNext() returns next */
uint64_t tokenEnvNext( const char *env )
{
   TOKEN_ENV head;

   memcpy( &head, env, sizeof( head ) );

   return head.next;
}

/* Set the index of the token that TokenNext() returns next */
void tokenEnvSetNext( char *env, uint64_t next )
{
   TOKEN_ENV head;

   memcpy( &head, env, sizeof( head ) );
   head.next = next;
   memcpy( env, &head, sizeof( head ) );
}

/* Token index of the environment: its text, *start in the text and *length, NULL when there is no such token */
const char *tokenEnvToken( const char *env, uint64_t index, size_t *start, size_t *length )
{
   TOKEN_ENV head;
   const TOKEN_SPAN *tokens = ( const TOKEN_SPAN * )( env + sizeof( TOKEN_ENV ) );
   const char *text;

   memcpy( &head, env, sizeof( head ) );
   if( index >= head.count )
      return NULL;

   *start = tokens[index].start;
   *length = tokens[index].length;
   text = env + sizeof( TOKEN_ENV ) + head.count * sizeof( TOKEN_SPAN );

   return text + tokens[index].start;
}

/* ---------------------------------------------------------------------------------------------
   Strings
   --------------------------------------------------------------------------------------------- */

/* XToC(): a string, logical, number or date as a string, a number as its 8 bytes, a date as yyyymmdd */
void textXToC( CALL_CTX *ctx )
{
   if( ARG_ISCHAR( ctx, 1 ) )
      retclen( ctx, parc( ctx, 1 ), parclen( ctx, 1 ) );
   else if( ARG_ISLOG( ctx, 1 ) )
      retc( ctx, IIF( parl( ctx, 1 ), "T", "F" ) );
   else if( ARG_ISNUM( ctx, 1 ) )
      binRetFloat64( ctx, parnd( ctx, 1 ) );
   else
      retclen( ctx, pards( ctx, 1 ), 8 );
}

/* CharAdd(), CharSub(), CharAND(), CharOR() and CharXOR(): every byte of the first string combined with
   the byte of the second one at the same place, the second string repeats when it is shorter */
void charCombine( CALL_CTX *ctx, char operation )
{
   const unsigned char *text = ( const unsigned char * )parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   const unsigned char *other = ( const unsigned char * )parc( ctx, 2 );
   size_t otherLength = parclen( ctx, 2 );
   char *result;
   size_t i;

   if( otherLength == 0 )
   {
      retclen( ctx, ( const char * )text, length );
      return;
   }

   result = ( char * )xgrab( length + 1 );
   for( i = 0; i < length; ++i )
   {
      unsigned char a = text[i];
      unsigned char b = other[i % otherLength];

      switch( operation )
      {
      case '+':
         result[i] = ( char )( unsigned char )( a + b );
         break;

      case '&':
         result[i] = ( char )( a & b );
         break;

      case '|':
         result[i] = ( char )( a | b );
         break;

      case '-':
         result[i] = ( char )( unsigned char )( a - b );
         break;

      default:
         result[i] = ( char )( a ^ b );
         break;
      }
   }

   result[length] = '\0';
   storclen( ctx, result, length, 1 );
   retclen_buffer( ctx, result, length );
}

/* CharRLL(), CharRLR(), CharSHL() and CharSHR(): the bits of every byte rotated or shifted by nShift places,
   to the left or to the right, a shift drops the bits that leave the byte and brings in zeros */
void charBits( CALL_CTX *ctx, int rotate, int left )
{
   const unsigned char *text = ( const unsigned char * )parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   int64_t shift = parnint( ctx, 2 );
   char *result = ( char * )xgrab( length + 1 );
   size_t i;

   if( shift < 0 )
      shift = 0;

   if( rotate )
      shift %= 8;

   for( i = 0; i < length; ++i )
   {
      unsigned int c = text[i];

      if( rotate && left )
         c = ( c << shift ) | ( c >> ( 8 - shift ) );
      else if( rotate )
         c = ( c >> shift ) | ( c << ( 8 - shift ) );
      else if( shift >= 8 )
         c = 0;
      else if( left )
         c = c << shift;
      else
         c = c >> shift;

      result[i] = ( char )( unsigned char )c;
   }

   result[length] = '\0';
   retclen_buffer( ctx, result, length );
}

/* RemAll(), RemLeft() and RemRight(): the string without the character repeated on the chosen sides */
void charRemove( CALL_CTX *ctx, int left, int right )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t start, end;
   UTF8_CHAR c;

   /* c may be any UTF-8 character */
   ucharArg( ctx, 2, &c );
   start = IIF( left, ucharRun( text, length, &c, 0 ) * c.size, 0 );
   end = length - IIF( right, ucharRun( text + start, length - start, &c, 1 ) * c.size, 0 );
   retclen( ctx, text + start, end - start );
}

/* ReplAll(), ReplLeft() and ReplRight(): the character repeated on the chosen sides replaced */
void charReplaceSides( CALL_CTX *ctx, int left, int right )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t before = 0;
   size_t after = 0;
   size_t start, end;
   UTF8_CHAR replace, search;
   char *result, *cursor;

   /* Every search character on the chosen sides becomes one replace character, both may be any UTF-8 character */
   ucharArg( ctx, 2, &replace );
   ucharArg( ctx, 3, &search );
   if( left )
      before = ucharRun( text, length, &search, 0 );

   start = before * search.size;
   if( right )
      after = ucharRun( text + start, length - start, &search, 1 );

   end = length - after * search.size;
   result = ( char * )xgrab( ( before + after ) * replace.size + ( end - start ) + 1 );
   cursor = ucharFill( result, &replace, before );
   memcpy( cursor, text + start, end - start );
   cursor = ucharFill( cursor + end - start, &replace, after );
   *cursor = '\0';
   retclen_buffer( ctx, result, ( size_t )( cursor - result ) );
}

/* Center(): the trimmed string padded on the left, and with lBothSides on the right too */
void textCenter( CALL_CTX *ctx )
{
   /* A logical third argument is already lBothSides: Center( cString, 10, .T. ) */
   int both = IIF( ARG_ISLOG( ctx, 3 ), parl( ctx, 3 ), parl( ctx, 4 ) );
   const char *text = parc( ctx, 1 );
   size_t first = 0, last = parclen( ctx, 1 ), length, chars, left, right;
   int64_t width;
   UTF8_CHAR pad;
   char *result, *cursor;

   ucharArg( ctx, 3, &pad );

   if( ARG_ISNUM( ctx, 2 ) )
      width = parnint( ctx, 2 );
   else
   {
      /* Without nLength: the rest of the screen line from the cursor */
      unsigned short row = 0, col = 0;

      GTCHECK( ctx, "CENTER" );
      gtGetPos( &row, &col );
      width = gtMaxCol() + 1 - col;
   }

   /* Leading and trailing spaces and pad characters are replaced by the new padding */
   while( first < last )
   {
      if( text[first] == ' ' )
         ++first;
      else if( ucharAt( text, last, first, &pad ) )
         first += pad.size;
      else
         break;
   }
   while( last > first )
   {
      if( text[last - 1] == ' ' )
         --last;
      else if( last - first >= pad.size && ucharAt( text, last, last - pad.size, &pad ) )
         last -= pad.size;
      else
         break;
   }

   length = last - first;
   chars = utf8Length( text + first, length );
   if( width <= ( int64_t )chars )
   {
      retclen( ctx, text + first, length );
      return;
   }

   /* nLength counts characters, an odd padding puts the extra character at the beginning */
   left = ( size_t )width - chars - ( ( size_t )width - chars ) / 2;
   right = IIF( both, ( ( size_t )width - chars ) / 2, 0 );
   result = ( char * )xgrab( ( left + right ) * pad.size + length + 1 );
   cursor = ucharFill( result, &pad, left );
   memcpy( cursor, text + first, length );
   cursor = ucharFill( cursor + length, &pad, right );
   *cursor = '\0';
   retclen_buffer( ctx, result, ( size_t )( cursor - result ) );
}

/* atNumFind() on character codes: the index of the nth occurrence, the last one when occurrence < 1, ignoring
   the first ignored characters, occurrences do not overlap, SIZE_MAX when not found */
static size_t ucodesFind( const uint32_t *search, size_t searchLength, const uint32_t *text, size_t textLength,
                          int64_t occurrence, int64_t ignored )
{
   size_t offset = ( size_t )IIF( ignored > 0, ignored, 0 );
   size_t found = SIZE_MAX;
   int64_t matched = 0;

   if( searchLength == 0 || offset >= textLength )
      return SIZE_MAX;

   while( offset + searchLength <= textLength )
   {
      if( memcmp( text + offset, search, searchLength * sizeof( uint32_t ) ) == 0 )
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

/* AtAdjust(): nEndPos, nSkipChars and the moved distance count UTF-8 characters, and the fill character may be
   any of them, so the sequence lines up in a column of the screen */
void atAdjust( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 2 );
   size_t bytes = parclen( ctx, 2 );
   int64_t position = parnint( ctx, 3 );
   uint32_t fill = ucodeArg( ctx, 6, ' ' );
   int64_t count = parnintdef( ctx, 4, 0 );
   int64_t skip = parnintdef( ctx, 5, 0 );
   size_t searchLength, length, target, change, size, i;
   uint32_t *search = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &searchLength );
   uint32_t *codes = ucodes( text, bytes, &length );
   size_t found = ucodesFind( search, searchLength, codes, length, count, skip );
   uint32_t *result;

   xfree( search );
   if( found == SIZE_MAX || position < 1 )
   {
      xfree( codes );
      retclen( ctx, text, bytes );
      return;
   }

   target = ( size_t )( position - 1 );
   if( target >= found )
   {
      change = target - found;
      if( change > SIZE_MAX / sizeof( uint32_t ) - length - 1 )
      {
         xfree( codes );
         errorRaiseNamed( ctx->result, 1102, "ATADJUST" );
         return;
      }

      size = length + change;
      result = ( uint32_t * )xgrab( ( size + 1 ) * sizeof( uint32_t ) );
      memcpy( result, codes, found * sizeof( uint32_t ) );
      for( i = found; i < target; ++i )
         result[i] = fill;

      memcpy( result + target, codes + found, ( length - found ) * sizeof( uint32_t ) );
   }
   else
   {
      change = found - target;
      for( i = target; i < found; ++i )
      {
         if( codes[i] != fill )
         {
            xfree( codes );
            retclen( ctx, text, bytes );
            return;
         }
      }

      size = length - change;
      result = ( uint32_t * )xgrab( ( size + 1 ) * sizeof( uint32_t ) );
      memcpy( result, codes, target * sizeof( uint32_t ) );
      memcpy( result + target, codes + found, ( length - found ) * sizeof( uint32_t ) );
   }

   xfree( codes );
   ucodesReturn( ctx, result, size );
}

/* AtRepl(): the occurrences of search replaced, up to requested of them, or only the requested one */
void atReplace( CALL_CTX *ctx )
{
   const char *search = parc( ctx, 1 );
   const char *text = parc( ctx, 2 );
   const char *replacement = parc( ctx, 3 );
   size_t searchLength = parclen( ctx, 1 );
   size_t length = parclen( ctx, 2 );
   size_t replacementLength = parclen( ctx, 3 );
   int64_t requested = parnintdef( ctx, 4, 0 );
   int only = parl( ctx, 5 );
   size_t offset = 0;
   size_t first = 0;
   size_t count = 0;
   size_t copied = 0;
   size_t written = 0;
   size_t found, size, i;
   char *result;

   if( searchLength == 0 )
   {
      retclen( ctx, text, length );
      return;
   }

   if( only )
   {
      first = atNumFind( search, searchLength, text, length, requested, 0 );
      count = IIF( first == SIZE_MAX, 0, 1 );
   }
   else
   {
      while( offset < length )
      {
         found = strAt( search, searchLength, text + offset, length - offset );
         if( found == 0 )
            break;

         ++count;
         offset += found - 1 + searchLength;
         if( requested > 0 && count == ( uint64_t )requested )
            break;
      }
   }

   if( count == 0 )
   {
      retclen( ctx, text, length );
      return;
   }

   if( replacementLength > searchLength )
   {
      if( count > ( SIZE_MAX - length - 1 ) / ( replacementLength - searchLength ) )
      {
         errorRaiseNamed( ctx->result, 1102, "ATREPL" );
         return;
      }

      size = length + count * ( replacementLength - searchLength );
   }
   else
      size = length - count * ( searchLength - replacementLength );

   result = ( char * )xgrab( size + 1 );
   for( i = 0; i < count; ++i )
   {
      if( only )
         found = first;
      else
         found = copied + strAt( search, searchLength, text + copied, length - copied ) - 1;

      memcpy( result + written, text + copied, found - copied );
      written += found - copied;
      memcpy( result + written, replacement, replacementLength );
      written += replacementLength;
      copied = found + searchLength;
   }

   memcpy( result + written, text + copied, length - copied );
   result[size] = '\0';
   if( searchLength == replacementLength )
      storclen( ctx, result, size, 2 );

   retclen_buffer( ctx, result, size );
}

/* The number of screen lines of width columns a text takes, or with longest the length of its longest line */
size_t textLines( const char *text, size_t length, size_t width, int longest )
{
   size_t position = 0;
   size_t line = 0;
   size_t result = 0;
   size_t start;
   char newline;

   while( position < length )
   {
      start = position;
      while( position < length && text[position] != '\r' && text[position] != '\n' )
         ++position;

      line = utf8Length( text + start, position - start );
      if( longest )
         result = IIF( line > result, line, result );
      else
         result += IIF( line == 0, 1, 1 + ( line - 1 ) / width );

      /* CR LF and LF CR end one line */
      if( position < length )
      {
         newline = text[position++];
         if( position < length && text[position] != newline )
         {
            if( text[position] == '\r' || text[position] == '\n' )
               ++position;
         }
      }
   }

   return result;
}

/* CharHist(): create a histogram of the characters in a string */
void textCharHist( CALL_CTX *ctx )
{
   /* Element n + 1 counts the UTF-8 characters with code n, characters above 255 are not counted */
   const char *text = IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), "" );
   size_t length = IIF( ARG_ISCHAR( ctx, 1 ), parclen( ctx, 1 ), 0 );
   int64_t counts[256] = { 0 };
   size_t chars, i;
   uint32_t *codes = ucodes( text, length, &chars );

   for( i = 0; i < chars; ++i )
   {
      if( codes[i] < 256 )
         ++counts[codes[i]];
   }

   xfree( codes );
   ArrayNew( ctx->result, 256 );
   for( i = 0; i < 256; ++i )
      ArraySetNLL( ctx->result, i + 1, ( long long )counts[i] );
}

/* CharList(): remove duplicate characters from a string */
void textCharList( CALL_CTX *ctx )
{
   /* Every UTF-8 character once, in the order of its first appearance */
   size_t length, count = 0, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );

   for( i = 0; i < length; ++i )
   {
      if( !ucodeListed( codes, count, codes[i] ) )
         codes[count++] = codes[i];
   }

   ucodesReturn( ctx, codes, count );
}

/* CharMirr(): reverse the order of the characters in a string */
void textCharMirr( CALL_CTX *ctx )
{
   /* The order of the UTF-8 characters is reversed, with lNoSpaces the trailing spaces stay at the end */
   size_t length, mirrored, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );
   uint32_t swap;

   mirrored = length;
   if( ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 ) )
   {
      while( mirrored > 0 && codes[mirrored - 1] == ' ' )
         --mirrored;
   }

   for( i = 0; i < mirrored / 2; ++i )
   {
      swap = codes[i];
      codes[i] = codes[mirrored - 1 - i];
      codes[mirrored - 1 - i] = swap;
   }

   ucodesReturn( ctx, codes, length );
}

/* CharMix(): merge the characters of two strings */
void textCharMix( CALL_CTX *ctx )
{
   /* The characters are UTF-8 characters, the second string repeats when it is shorter */
   size_t length, otherLength, i;
   uint32_t *text;
   uint32_t *other;
   uint32_t *result;

   if( parclen( ctx, 2 ) == 0 )
   {
      retclen( ctx, parc( ctx, 1 ), parclen( ctx, 1 ) );
      return;
   }

   text = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );
   other = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &otherLength );
   result = ( uint32_t * )xgrab( ( length * 2 + 1 ) * sizeof( uint32_t ) );
   for( i = 0; i < length; ++i )
   {
      result[i * 2] = text[i];
      result[i * 2 + 1] = other[i % otherLength];
   }

   xfree( text );
   xfree( other );
   ucodesReturn( ctx, result, length * 2 );
}

/* CharNoList(): return a string of all characters not included in a string */
void textCharNoList( CALL_CTX *ctx )
{
   /* The characters with codes 0 to 255 that the string lacks, as UTF-8 characters */
   const char *text = IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), "" );
   size_t length = IIF( ARG_ISCHAR( ctx, 1 ), parclen( ctx, 1 ), 0 );
   unsigned char seen[256] = { 0 };
   size_t chars, count = 0, size, i;
   uint32_t *codes = ucodes( text, length, &chars );
   uint32_t missing[256];
   char *result;

   for( i = 0; i < chars; ++i )
   {
      if( codes[i] < 256 )
         seen[codes[i]] = 1;
   }

   for( i = 0; i < 256; ++i )
   {
      if( !seen[i] )
         missing[count++] = ( uint32_t )i;
   }

   xfree( codes );
   result = ucodesString( missing, count, &size );
   retclen_buffer( ctx, result, size );
}

/* CharOne(): remove duplicate adjacent characters from a string */
void textCharOne( CALL_CTX *ctx )
{
   /* With one argument it is the string and every character is reduced, the characters are UTF-8 characters */
   int hasList = ARG_ISCHAR( ctx, 2 );
   int n = IIF( hasList, 2, 1 );
   size_t listCount = 0, count, kept = 0, i;
   uint32_t *list = NULL;
   uint32_t *codes = ucodes( parc( ctx, n ), parclen( ctx, n ), &count );
   uint32_t previous = 0;

   if( hasList )
      list = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &listCount );

   for( i = 0; i < count; ++i )
   {
      uint32_t code = codes[i];

      if( i == 0 || code != previous || ( hasList && !ucodeListed( list, listCount, code ) ) )
         codes[kept++] = code;

      previous = code;
   }

   if( list != NULL )
      xfree( list );

   ucodesReturn( ctx, codes, kept );
}

/* CharPack(): compress a string */
void textCharPack( CALL_CTX *ctx )
{
   const unsigned char *text = ( const unsigned char * )parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   char *result = ( char * )xgrab( 4 + length + length / 128 + 2 );
   size_t i = 0, j = 4;

   /* The header "XPK0", then runs: a count byte 0..127 copies count + 1 literal bytes, a count byte -127..-2
      repeats the next byte 1 - count times */
   memcpy( result, "XPK0", 4 );
   while( i < length )
   {
      size_t run = 1;

      while( i + run < length && run < 128 && text[i + run] == text[i] )
         ++run;

      if( run >= 3 )
      {
         result[j++] = ( char )( 1 - ( int )run );
         result[j++] = ( char )text[i];
         i += run;
      }
      else
      {
         size_t start = i, count = 0;

         while( i < length && count < 128 && !( i + 2 < length && text[i] == text[i + 1] && text[i] == text[i + 2] ) )
         {
            ++i;
            ++count;
         }

         result[j++] = ( char )( count - 1 );
         memcpy( result + j, text + start, count );
         j += count;
      }
   }

   result[j] = '\0';
   retclen_buffer( ctx, result, j );
}

/* CharRela(): test if two substrings in two strings have the same position */
void textCharRela( CALL_CTX *ctx )
{
   size_t length1, length2, textLength1, textLength2, position;
   uint32_t *search1 = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length1 );
   uint32_t *text1 = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &textLength1 );
   uint32_t *search2 = ucodes( parc( ctx, 3 ), parclen( ctx, 3 ), &length2 );
   uint32_t *text2 = ucodes( parc( ctx, 4 ), parclen( ctx, 4 ), &textLength2 );
   int64_t found = 0;

   /* The first position where cSearch1 starts in cString1 and cSearch2 starts in cString2 */
   if( length1 > 0 && length2 > 0 )
   {
      for( position = 0; position + length1 <= textLength1 && position + length2 <= textLength2; ++position )
      {
         if( memcmp( text1 + position, search1, length1 * sizeof( uint32_t ) ) == 0 &&
             memcmp( text2 + position, search2, length2 * sizeof( uint32_t ) ) == 0 )
         {
            found = ( int64_t )position + 1;
            break;
         }
      }
   }

   xfree( search1 );
   xfree( text1 );
   xfree( search2 );
   xfree( text2 );
   retnint( ctx, found );
}

/* CharRelRep(): replace characters if two substrings in two strings have the same position */
void textCharRelRep( CALL_CTX *ctx )
{
   size_t search1Length, search2Length, replaceLength, length1, length, common, size, i, position;
   uint32_t *search1 = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &search1Length );
   uint32_t *text1 = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &length1 );
   uint32_t *search2 = ucodes( parc( ctx, 3 ), parclen( ctx, 3 ), &search2Length );
   uint32_t *text2 = ucodes( parc( ctx, 4 ), parclen( ctx, 4 ), &length );
   uint32_t *replace = ucodes( parc( ctx, 5 ), parclen( ctx, 5 ), &replaceLength );
   uint32_t *codes = ( uint32_t * )xgrab( ( length + 1 ) * sizeof( uint32_t ) );
   char *result;

   common = IIF( length1 < length, length1, length );
   memcpy( codes, text2, length * sizeof( uint32_t ) );
   if( search2Length > 0 && replaceLength > 0 )
   {
      for( i = 0; i < search1Length; ++i )
      {
         uint32_t c1 = search1[i];
         uint32_t c2 = search2[IIF( i < search2Length, i, search2Length - 1 )];
         uint32_t cr = replace[IIF( i < replaceLength, i, replaceLength - 1 )];

         for( position = 0; position < common; ++position )
         {
            if( text1[position] == c1 && text2[position] == c2 )
               codes[position] = cr;
         }
      }
   }

   result = ucodesString( codes, length, &size );
   xfree( search1 );
   xfree( text1 );
   xfree( search2 );
   xfree( text2 );
   xfree( replace );
   xfree( codes );
   storclen( ctx, result, size, 4 );
   retclen_buffer( ctx, result, size );
}

/* CharRepl(): replace a list of characters with a corresponding list */
void textCharRepl( CALL_CTX *ctx )
{
   /* The lists and the string are UTF-8 characters, so a character may be replaced by a longer one */
   size_t searchLength, replaceLength, length, i, j;
   uint32_t *search = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &searchLength );
   uint32_t *replace = ucodes( parc( ctx, 3 ), parclen( ctx, 3 ), &replaceLength );
   uint32_t *result = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &length );

   if( replaceLength > 0 )
   {
      /* A shorter replacement list repeats its last character */
      if( ARG_ISLOG( ctx, 4 ) && parl( ctx, 4 ) )
      {
         for( j = 0; j < length; ++j )
         {
            for( i = 0; i < searchLength; ++i )
            {
               if( result[j] == search[i] )
               {
                  result[j] = replace[IIF( i < replaceLength, i, replaceLength - 1 )];
                  break;
               }
            }
         }
      }
      else
      {
         for( i = 0; i < searchLength; ++i )
         {
            for( j = 0; j < length; ++j )
            {
               if( result[j] == search[i] )
                  result[j] = replace[IIF( i < replaceLength, i, replaceLength - 1 )];
            }
         }
      }
   }

   xfree( search );
   xfree( replace );
   ucodesReturn( ctx, result, length );
}

/* CharSList(): remove duplicate characters from a string and sort the result */
void textCharSList( CALL_CTX *ctx )
{
   /* Every UTF-8 character once, sorted by its code */
   size_t length, count = 0, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );
   uint32_t *list;

   for( i = 0; i < length; ++i )
   {
      if( !ucodeListed( codes, count, codes[i] ) )
         codes[count++] = codes[i];
   }

   /* charSort() sorts into a copy of its text */
   list = ( uint32_t * )xgrab( ( count + 1 ) * sizeof( uint32_t ) );
   memcpy( list, codes, count * sizeof( uint32_t ) );
   charSort( list, codes, 0, count, 1, 1, 0, 0 );
   xfree( codes );
   ucodesReturn( ctx, list, count );
}

/* CharSort(): sort characters or character sequences within a string */
void textCharSort( CALL_CTX *ctx )
{
   /* The lengths count UTF-8 characters, which compare by their code */
   size_t chars;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &chars );
   int64_t length = ( int64_t )chars;
   int64_t element = parnintdef( ctx, 2, 1 );
   int64_t compare = parnintdef( ctx, 3, element );
   int64_t skip = parnintdef( ctx, 4, 0 );
   int64_t offset = parnintdef( ctx, 5, 0 );
   int64_t sortSize = parnintdef( ctx, 6, length - skip );
   int descending = parl( ctx, 7 );
   int valid;
   uint32_t *sorted;
   size_t first, count, size;
   char *result;

   /* Invalid lengths give an empty string */
   /* offset <= element - compare cannot overflow, offset + compare can */
   valid = element >= 1 && compare >= 1 && offset >= 0 && compare <= element && offset <= element - compare;
   valid = valid && skip >= 0 && skip <= length && sortSize >= 0 && sortSize <= length - skip;
   if( !valid )
   {
      xfree( codes );
      retc( ctx, "" );
      return;
   }

   sorted = ( uint32_t * )xgrab( ( chars + 1 ) * sizeof( uint32_t ) );
   memcpy( sorted, codes, chars * sizeof( uint32_t ) );
   first = ( size_t )skip;
   count = ( size_t )( sortSize / element );
   charSort( sorted, codes, first, count, ( size_t )element, ( size_t )compare, ( size_t )offset, descending );
   result = ucodesString( sorted, chars, &size );
   xfree( codes );
   xfree( sorted );
   storclen( ctx, result, size, 1 );
   retclen_buffer( ctx, result, size );
}

/* CharSpread(): format a character string for block paragraphs */
void textCharSpread( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t chars = utf8Length( text, length );
   int64_t target = parnint( ctx, 2 );
   size_t first, last, gaps = 0, gap = 0, extra, base, rest, i, next, j = 0, size;
   uint32_t codepoint;
   UTF8_CHAR c;
   char *result;

   /* nLength counts characters and c may be any UTF-8 character, the gaps are the runs of c between the
      first and the last other character */
   ucharArg( ctx, 3, &c );
   first = ucharRun( text, length, &c, 0 ) * c.size;
   last = length - ucharRun( text + first, length - first, &c, 1 ) * c.size;
   for( i = first; i < last; i = next )
   {
      next = i;
      utf8Decode( text, length, &next, &codepoint );
      if( ucharAt( text, last, i, &c ) && next < last && !ucharAt( text, last, next, &c ) )
         ++gaps;
   }

   if( gaps == 0 || target <= ( int64_t )chars )
   {
      retclen( ctx, text, length );
      return;
   }

   /* The remainder goes to the gaps alternately from the left and from the right */
   extra = ( size_t )target - chars;
   base = extra / gaps;
   rest = extra % gaps;

   /* A huge length with a character of several bytes must not wrap the size of the result */
   if( __builtin_mul_overflow( extra, c.size, &size ) || __builtin_add_overflow( size, length + 1, &size ) )
   {
      errorRaiseNamed( ctx->result, 1102, "CHARSPREAD" );
      return;
   }

   result = ( char * )xgrab( size );
   for( i = 0; i < length; i = next )
   {
      next = i;
      utf8Decode( text, length, &next, &codepoint );
      memcpy( result + j, text + i, next - i );
      j += next - i;
      if( i >= first && next < last && ucharAt( text, last, i, &c ) && !ucharAt( text, last, next, &c ) )
      {
         size_t add = base + IIF( gap < ( rest + 1 ) / 2 || gap >= gaps - rest / 2, 1, 0 );

         j = ( size_t )( ucharFill( result + j, &c, add ) - result );
         ++gap;
      }
   }

   result[j] = '\0';
   retclen_buffer( ctx, result, j );
}

/* CharUnpack(): uncompress a string compressed with CharPack() */
void textCharUnpack( CALL_CTX *ctx )
{
   const unsigned char *packed = ( const unsigned char * )parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t total = 0, i = 4, j = 0;
   char *result;

   /* A string that CharPack() did not create gives "" */
   if( length < 4 || memcmp( packed, "XPK0", 4 ) != 0 )
   {
      retc( ctx, "" );
      return;
   }
   while( i < length )
   {
      int count = ( signed char )packed[i++];

      if( count >= 0 )
      {
         if( i + ( size_t )count + 1 > length )
         {
            retc( ctx, "" );
            return;
         }

         total += ( size_t )count + 1;
         i += ( size_t )count + 1;
      }
      else
      {
         if( i >= length || count == -128 )
         {
            retc( ctx, "" );
            return;
         }

         total += ( size_t )( 1 - count );
         ++i;
      }
   }

   result = ( char * )xgrab( total + 1 );
   for( i = 4; i < length; )
   {
      int count = ( signed char )packed[i++];

      if( count >= 0 )
      {
         memcpy( result + j, packed + i, ( size_t )count + 1 );
         j += ( size_t )count + 1;
         i += ( size_t )count + 1;
      }
      else
      {
         memset( result + j, packed[i++], ( size_t )( 1 - count ) );
         j += ( size_t )( 1 - count );
      }
   }

   result[total] = '\0';
   retclen_buffer( ctx, result, total );
}

/* PosChar(): replace a single character at a specified position in a string */
void textPosChar( CALL_CTX *ctx )
{
   /* nPos counts characters and xChar may be any UTF-8 character */
   size_t length;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );
   int64_t position = parnintdef( ctx, 3, ( int64_t )length );
   size_t size;
   char *result;

   if( position >= 1 && ( uint64_t )position <= length )
      codes[position - 1] = ucodeArg( ctx, 2, ' ' );

   result = ucodesString( codes, length, &size );
   xfree( codes );
   storclen( ctx, result, size, 1 );
   retclen_buffer( ctx, result, size );
}

/* PosDel(): delete character(s) at a specified position in a string */
void textPosDel( CALL_CTX *ctx )
{
   /* nPos and nCount count characters */
   const char *text = parc( ctx, 1 );
   size_t chars;
   uint32_t *codes = ucodes( text, parclen( ctx, 1 ), &chars );
   int64_t length = ( int64_t )chars;
   int64_t count = parnintdef( ctx, 3, 1 );
   int64_t position = parnintdef( ctx, 2, length - count + 1 );
   size_t rest;

   /* Without a position the last characters go */
   if( count < 1 || position < 1 || position > length )
   {
      xfree( codes );
      retclen( ctx, text, parclen( ctx, 1 ) );
      return;
   }

   if( count > length - position + 1 )
      count = length - position + 1;

   rest = ( size_t )( length - position + 1 - count );
   memmove( codes + position - 1, codes + position - 1 + count, rest * sizeof( uint32_t ) );
   ucodesReturn( ctx, codes, ( size_t )( length - count ) );
}

/* PosDiff(): search the first position where two character strings differ */
void textPosDiff( CALL_CTX *ctx )
{
   /* nSkipChars and the position count UTF-8 characters */
   size_t length1, length2, i;
   uint32_t *text1 = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length1 );
   uint32_t *text2 = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &length2 );
   int64_t ignored = parnintdef( ctx, 3, 0 );
   int64_t found = 0;

   for( i = ( size_t )IIF( ignored > 0, ignored, 0 ); i < length1 || i < length2; ++i )
   {
      if( i >= length1 || i >= length2 || text1[i] != text2[i] )
      {
         found = ( int64_t )i + 1;
         break;
      }
   }

   xfree( text1 );
   xfree( text2 );
   retnint( ctx, found );
}

/* PosEqual(): search the first position where two character strings are equal */
void textPosEqual( CALL_CTX *ctx )
{
   /* nCompare, nSkipChars and the position count UTF-8 characters */
   size_t length1, length2, shorter, i;
   uint32_t *text1 = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length1 );
   uint32_t *text2 = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &length2 );
   int64_t compare, ignored = parnintdef( ctx, 4, 0 );
   int64_t found = 0;

   shorter = IIF( length1 < length2, length1, length2 );
   compare = parnintdef( ctx, 3, ( int64_t )shorter );

   /* The first position from which compare characters agree in both strings */
   if( compare >= 1 )
   {
      for( i = ( size_t )IIF( ignored > 0, ignored, 0 ); i + ( size_t )compare <= shorter; ++i )
      {
         if( memcmp( text1 + i, text2 + i, ( size_t )compare * sizeof( uint32_t ) ) == 0 )
         {
            found = ( int64_t )i + 1;
            break;
         }
      }
   }

   xfree( text1 );
   xfree( text2 );
   retnint( ctx, found );
}

/* PosIns(): insert character(s) at a specified position in a string */
void textPosIns( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t bytes = parclen( ctx, 1 );
   size_t length = utf8Length( text, bytes );
   const char *insert = parc( ctx, 2 );
   size_t insertLength = parclen( ctx, 2 );
   int64_t position = parnintdef( ctx, 3, ( int64_t )length );
   size_t before;
   char *result;

   /* nPos counts characters: the new characters go in front of the character at nPos, by default in front
      of the last one */
   if( position < 1 || ( uint64_t )position > length + 1 )
   {
      retclen( ctx, text, bytes );
      return;
   }

   before = utf8Offset( text, bytes, ( size_t )position - 1 );
   result = ( char * )xgrab( bytes + insertLength + 1 );
   memcpy( result, text, before );
   memcpy( result + before, insert, insertLength );
   memcpy( result + before + insertLength, text + before, bytes - before );
   result[bytes + insertLength] = '\0';
   retclen_buffer( ctx, result, bytes + insertLength );
}

/* PosRange(): retrieve the position of the first character out of a range found in a string */
void textPosRange( CALL_CTX *ctx )
{
   /* The bounds are UTF-8 characters or code points, nSkipChars and the position count characters */
   uint32_t first = ucodeArg( ctx, 1, 0 );
   uint32_t last = ucodeArg( ctx, 2, 0 );
   int outside = ARG_ISLOG( ctx, 4 ) && parl( ctx, 4 );
   int64_t ignored = parnintdef( ctx, 5, 0 );
   size_t length, i;
   uint32_t *codes = ucodes( parc( ctx, 3 ), parclen( ctx, 3 ), &length );
   int64_t found = 0;

   for( i = ( size_t )IIF( ignored > 0, ignored, 0 ); i < length; ++i )
   {
      if( ( codes[i] >= first && codes[i] <= last ) != outside )
      {
         found = ( int64_t )i + 1;
         break;
      }
   }

   xfree( codes );
   retnint( ctx, found );
}

/* PosRepl(): replace characters in a string beginning at a specified position */
void textPosRepl( CALL_CTX *ctx )
{
   /* nPos counts characters, and the replacement overwrites as many characters as it has */
   const char *text = parc( ctx, 1 );
   size_t chars, replaceChars, total;
   uint32_t *codes = ucodes( text, parclen( ctx, 1 ), &chars );
   uint32_t *replace = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &replaceChars );
   int64_t length = ( int64_t )chars;
   int64_t position = parnintdef( ctx, 3, length - ( int64_t )replaceChars + 1 );
   int64_t size;
   uint32_t *result;
   char *string;

   if( position < 1 )
      position = 1;

   if( position > length + 1 )
   {
      xfree( codes );
      xfree( replace );
      retclen( ctx, text, parclen( ctx, 1 ) );
      return;
   }

   size = IIF( position - 1 + ( int64_t )replaceChars > length, position - 1 + ( int64_t )replaceChars, length );
   result = ( uint32_t * )xgrab( ( ( size_t )size + 1 ) * sizeof( uint32_t ) );
   memcpy( result, codes, ( size_t )length * sizeof( uint32_t ) );
   memcpy( result + position - 1, replace, replaceChars * sizeof( uint32_t ) );
   string = ucodesString( result, ( size_t )size, &total );
   xfree( codes );
   xfree( replace );
   xfree( result );
   storclen( ctx, string, total, 1 );
   retclen_buffer( ctx, string, total );
}

/* RangeRem(): delete character(s) within a specified range of characters */
void textRangeRem( CALL_CTX *ctx )
{
   /* The bounds and the string are UTF-8 characters */
   uint32_t first = rangeBound( ctx, 1 );
   uint32_t last = rangeBound( ctx, 2 );
   size_t length, count = 0, i;
   uint32_t *codes = ucodes( parc( ctx, 3 ), parclen( ctx, 3 ), &length );

   for( i = 0; i < length; ++i )
   {
      if( !rangeHas( first, last, codes[i] ) )
         codes[count++] = codes[i];
   }

   ucodesReturn( ctx, codes, count );
}

/* RangeRepl(): replace character(s) within a specified range of characters */
void textRangeRepl( CALL_CTX *ctx )
{
   /* The bounds, the string and the replacement are UTF-8 characters */
   uint32_t first = rangeBound( ctx, 1 );
   uint32_t last = rangeBound( ctx, 2 );
   uint32_t replace = ucodeArg( ctx, 4, ' ' );
   size_t length, size, i;
   uint32_t *codes = ucodes( parc( ctx, 3 ), parclen( ctx, 3 ), &length );
   char *result;

   for( i = 0; i < length; ++i )
   {
      if( rangeHas( first, last, codes[i] ) )
         codes[i] = replace;
   }

   result = ucodesString( codes, length, &size );
   xfree( codes );
   storclen( ctx, result, size, 3 );
   retclen_buffer( ctx, result, size );
}

/* AddASCII(): add a numeric value to a byte in a string, optionally carrying through earlier bytes */
void textAddASCII( CALL_CTX *ctx )
{
   const char *source = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   int64_t position = parnintdef( ctx, 3, ( int64_t )length );
   int64_t value = parnint( ctx, 2 );
   char *result = ( char * )xgrab( length + 1 );

   memcpy( result, source, length );
   result[length] = '\0';

   if( position >= 1 && ( uint64_t )position <= length )
   {
      if( parldef( ctx, 4, 0 ) )
      {
         size_t current = ( size_t )position;

         while( current > 0 && value != 0 )
         {
            int64_t byte = ( int64_t )( unsigned char )source[current - 1] + value % 256;

            value /= 256;
            if( byte > 255 )
               ++value;
            else if( byte < 0 )
               --value;

            result[current - 1] = ( char )( unsigned char )byte;
            --current;
         }
      }
      else
      {
         uint64_t byte = ( unsigned char )result[position - 1];

         result[position - 1] = ( char )( unsigned char )( byte + ( uint64_t )value );
      }
   }

   storclen( ctx, result, length, 1 );
   retclen_buffer( ctx, result, length );
}

/* AfterAtNum(): return the portion of a string after the nth occurrence of a substring */
void textAfterAtNum( CALL_CTX *ctx )
{
   size_t searchLength = parclen( ctx, 1 );
   const char *text = parc( ctx, 2 );
   size_t textLength = parclen( ctx, 2 );

   int64_t occurrence = parnintdef( ctx, 3, 0 );
   int64_t ignored = parnintdef( ctx, 4, 0 );
   size_t found = atNumFind( parc( ctx, 1 ), searchLength, text, textLength, occurrence, ignored );

   if( found == SIZE_MAX || found + searchLength >= textLength )
      retc_null( ctx );
   else
      retclen( ctx, text + found + searchLength, textLength - found - searchLength );
}

/* ASCIISum(): return the sum of all byte values in a string */
void textASCIISum( CALL_CTX *ctx )
{
   const unsigned char *text = ( const unsigned char * )parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   uint64_t sum = 0;

   for( size_t i = 0; i < length; ++i )
      sum += text[i];

   if( sum <= INT64_MAX )
      retnint( ctx, ( int64_t )sum );
   else
      retuint64( ctx, sum );
}

/* Blank(): return an empty value for the data types A, C, D, L, M and N */
void textBlank( CALL_CTX *ctx )
{
   if( ARG_ISCHAR( ctx, 1 ) )
   {
      size_t length = IIF( parl( ctx, 2 ), parclen( ctx, 1 ), 0 );
      char *result = ( char * )xgrab( length + 1 );

      memset( result, ' ', length );
      result[length] = '\0';
      storclen( ctx, result, length, 1 );
      retclen_buffer( ctx, result, length );
   }
   else if( ARG_ISNUM( ctx, 1 ) )
   {
      stornint( ctx, 0, 1 );
      retni( ctx, 0 );
   }
   else if( ARG_ISDATE( ctx, 1 ) )
   {
      stordl( ctx, 0, 1 );
      retdl( ctx, 0 );
   }
   else if( ARG_ISHASH( ctx, 1 ) )
      hashNew( ctx->result );
   else if( ARG_ISARRAY( ctx, 1 ) )
      ArrayNew( ctx->result, 0 );
   else
   {
      if( ARG_ISLOG( ctx, 1 ) )
         storl( ctx, 0, 1 );

      retl( ctx, 0 );
   }
}

/* Complement(): create the complement of a value of type C, D, L, M or N */
void textComplement( CALL_CTX *ctx )
{
   if( ARG_ISCHAR( ctx, 1 ) )
   {
      const char *text = parc( ctx, 1 );
      size_t length = parclen( ctx, 1 );
      char *result = ( char * )xgrab( length + 1 );
      size_t i;

      for( i = 0; i < length; ++i )
         result[i] = ( char )~text[i];

      result[length] = '\0';
      storclen( ctx, result, length, 1 );
      retclen_buffer( ctx, result, length );
   }
   else if( ARG_ISLOG( ctx, 1 ) )
      retl( ctx, !parl( ctx, 1 ) );
   else if( ARG_ISDATE( ctx, 1 ) )
   {
      /* A date is mirrored inside the span from day 0, the day before 0000-01-01, to 3000-01-01: day n becomes
         day ( span - n ), the empty date is day 0, so it pairs with 3000-01-01 and 1900-01-01 pairs with 1099-12-31 */
      long zero = dateEncode( 0, 1, 1 ) - 1;
      long span = dateEncode( 3000, 1, 1 ) - zero;
      long day = IIF( pardl( ctx, 1 ) == 0, 0, pardl( ctx, 1 ) - zero );
      long result = span - day;

      retdl( ctx, IIF( result == 0, 0, zero + result ) );
   }
   else if( IS_DOUBLE( paritem( ctx, 1 ) ) || IS_UINT64( paritem( ctx, 1 ) ) )
      retnd( ctx, -parnd( ctx, 1 ) );
   else if( parnint( ctx, 1 ) == INT64_MIN )
      retnd( ctx, -parnd( ctx, 1 ) );
   else
      retnint( ctx, -parnint( ctx, 1 ) );
}

/* Expand(): insert characters between all characters of a string */
void textExpand( CALL_CTX *ctx )
{
   /* The second argument may already be the character: Expand( "123", "." ) */
   int64_t count = IIF( ARG_ISNUM( ctx, 2 ), parnint( ctx, 2 ), 1 );
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t chars = utf8Length( text, length );
   size_t total, i, next, j = 0;
   uint32_t codepoint;
   UTF8_CHAR c;
   char *result;

   /* The characters are UTF-8 characters, and c may be any of them */
   ucharArg( ctx, IIF( ARG_ISCHAR( ctx, 2 ), 2, 3 ), &c );
   if( chars < 2 || count < 1 )
   {
      retclen( ctx, text, length );
      return;
   }

   /* A huge count must not wrap the size of the result */
   if( __builtin_mul_overflow( chars - 1, ( size_t )count, &total ) || __builtin_mul_overflow( total, c.size, &total ) || __builtin_add_overflow( total, length + 1, &total ) )
   {
      errorRaiseNamed( ctx->result, 1102, "EXPAND" );
      return;
   }

   total -= 1;
   result = ( char * )xgrab( total + 1 );
   for( i = 0; i < length; i = next )
   {
      next = i;
      utf8Decode( text, length, &next, &codepoint );
      memcpy( result + j, text + i, next - i );
      j += next - i;
      if( next < length )
         j = ( size_t )( ucharFill( result + j, &c, ( size_t )count ) - result );
   }

   result[total] = '\0';
   retclen_buffer( ctx, result, total );
}

/* JustLeft(): justify the characters of a string to the left */
void textJustLeft( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   UTF8_CHAR c;
   size_t moved;
   char *result = ( char * )xgrab( length + 1 );

   /* The run of c at the beginning moves to the end, c may be any UTF-8 character */
   ucharArg( ctx, 2, &c );
   moved = ucharRun( text, length, &c, 0 ) * c.size;
   memcpy( result, text + moved, length - moved );
   memcpy( result + length - moved, text, moved );
   result[length] = '\0';
   retclen_buffer( ctx, result, length );
}

/* JustRight(): justify the characters of a string to the right */
void textJustRight( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   UTF8_CHAR c;
   size_t moved;
   char *result = ( char * )xgrab( length + 1 );

   /* The run of c at the end moves to the beginning, c may be any UTF-8 character */
   ucharArg( ctx, 2, &c );
   moved = ucharRun( text, length, &c, 1 ) * c.size;
   memcpy( result, text + length - moved, moved );
   memcpy( result + moved, text, length - moved );
   result[length] = '\0';
   retclen_buffer( ctx, result, length );
}

/* NumAt(): count multiple occurrences of a substring within a string */
void textNumAt( CALL_CTX *ctx )
{
   const char *search = parc( ctx, 1 );
   size_t searchLength = parclen( ctx, 1 );
   const char *text = parc( ctx, 2 );
   size_t textLength = parclen( ctx, 2 );
   int64_t ignored = parnintdef( ctx, 3, 0 );
   size_t offset = utf8Offset( text, textLength, ( size_t )IIF( ignored > 0, ignored, 0 ) );
   int64_t count = 0;

   while( searchLength > 0 && offset + searchLength <= textLength )
   {
      if( memcmp( text + offset, search, searchLength ) == 0 )
      {
         ++count;
         offset += searchLength;
      }
      else
         ++offset;
   }

   retnint( ctx, count );
}

/* PadLeft(): pad a character string on the left */
void textPadLeft( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t chars = utf8Length( text, length );
   int64_t width = parnint( ctx, 2 );
   UTF8_CHAR c;
   size_t skip;

   ucharArg( ctx, 3, &c );

   /* nLength counts characters: a shorter one keeps the last characters, a negative one gives "" */
   if( width > 0 && ( size_t )width < chars )
   {
      skip = utf8Offset( text, length, chars - ( size_t )width );
      retclen( ctx, text + skip, length - skip );
      return;
   }

   utf8Pad( ctx, text, length, width, c.bytes, c.size, 1, 0, "PADLEFT" );
}

/* StrDiff(): calculate the similarity of two strings */
void textStrDiff( CALL_CTX *ctx )
{
   size_t length1, length2, i, j;
   uint32_t *text1 = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length1 );
   uint32_t *text2 = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &length2 );
   int64_t replace = parnintdef( ctx, 3, 3 );
   int64_t remove = parnintdef( ctx, 4, 6 );
   int64_t insert = parnintdef( ctx, 5, 1 );
   int64_t *before = ( int64_t * )xgrabArray( length2 + 1, sizeof( int64_t ) );
   int64_t *current = ( int64_t * )xgrabArray( length2 + 1, sizeof( int64_t ) );

   /* The cheapest way to turn cString1 into cString2 by replacing, deleting and inserting characters */
   for( j = 0; j <= length2; ++j )
      before[j] = ( int64_t )j * insert;

   for( i = 1; i <= length1; ++i )
   {
      int64_t *swap;

      current[0] = ( int64_t )i * remove;
      for( j = 1; j <= length2; ++j )
      {
         int64_t cost = before[j - 1] + IIF( text1[i - 1] == text2[j - 1], 0, replace );

         if( before[j] + remove < cost )
            cost = before[j] + remove;

         if( current[j - 1] + insert < cost )
            cost = current[j - 1] + insert;

         current[j] = cost;
      }

      swap = before;
      before = current;
      current = swap;
   }

   retnint( ctx, before[length2] );
   xfree( before );
   xfree( current );
   xfree( text1 );
   xfree( text2 );
}

/* StrSwap(): exchange characters between two strings */
void textStrSwap( CALL_CTX *ctx )
{
   size_t length1, length2, common, size1, size2, i;
   uint32_t *codes1 = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length1 );
   uint32_t *codes2 = ucodes( parc( ctx, 2 ), parclen( ctx, 2 ), &length2 );
   char *text1, *text2;

   common = IIF( length1 < length2, length1, length2 );
   for( i = 0; i < common; ++i )
   {
      uint32_t c = codes1[i];

      codes1[i] = codes2[i];
      codes2[i] = c;
   }

   text1 = ucodesString( codes1, length1, &size1 );
   text2 = ucodesString( codes2, length2, &size2 );
   xfree( codes1 );
   xfree( codes2 );
   storclen( ctx, text1, size1, 1 );
   storclen( ctx, text2, size2, 2 );
   xfree( text1 );
   xfree( text2 );
   retc( ctx, "" );
}

/* TabExpand(): replace a tab with a specified number of another character */
void textTabExpand( CALL_CTX *ctx )
{
   /* The second argument may already be the fill character: TabExpand( cText, "+" ) */
   size_t width = ( size_t )IIF( ARG_ISNUM( ctx, 2 ), parnint( ctx, 2 ), 8 );
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t total = 0, column = 0, i, next, j = 0;
   uint32_t codepoint;
   UTF8_CHAR c;
   char *result;

   /* The columns count characters, the fill character may be any UTF-8 character */
   ucharArg( ctx, IIF( ARG_ISCHAR( ctx, 2 ), 2, 3 ), &c );
   for( i = 0; i < length; i = next )
   {
      size_t step = IIF( text[i] == '\t', width - column % width, 1 );
      size_t bytes;

      next = i;
      utf8Decode( text, length, &next, &codepoint );

      /* A huge width must not wrap the size of the result */
      if( text[i] != '\t' )
         bytes = next - i;
      else if( __builtin_mul_overflow( step, c.size, &bytes ) )
         bytes = SIZE_MAX;

      if( __builtin_add_overflow( total, bytes, &total ) || total == SIZE_MAX )
      {
         errorRaiseNamed( ctx->result, 1102, "TABEXPAND" );
         return;
      }

      column = IIF( text[i] == '\r' || text[i] == '\n', 0, column + step );
   }

   result = ( char * )xgrab( total + 1 );
   column = 0;
   for( i = 0; i < length; i = next )
   {
      next = i;
      utf8Decode( text, length, &next, &codepoint );
      if( text[i] == '\t' )
      {
         size_t step = width - column % width;

         ucharFill( result + j, &c, step );
         j += step * c.size;
         column += step;
      }
      else
      {
         memcpy( result + j, text + i, next - i );
         j += next - i;
         column = IIF( text[i] == '\r' || text[i] == '\n', 0, column + 1 );
      }
   }

   result[total] = '\0';
   retclen_buffer( ctx, result, total );
}

/* TabPack(): insert a Tab (Chr(9)) for multiple occurrences of a character */
void textTabPack( CALL_CTX *ctx )
{
   /* The second argument may already be the packed character: TabPack( cText, "*" ) */
   size_t width = ( size_t )IIF( ARG_ISNUM( ctx, 2 ), parnint( ctx, 2 ), 8 );
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   char *result = ( char * )xgrab( length + 1 );
   size_t run = 0, column = 0, i = 0, next, j = 0;
   uint32_t codepoint;
   UTF8_CHAR c;

   /* The columns count characters and c may be any UTF-8 character, at least two c that end at a tab position
      become one tab */
   ucharArg( ctx, IIF( ARG_ISCHAR( ctx, 2 ), 2, 3 ), &c );
   while( i < length )
   {
      if( ucharAt( text, length, i, &c ) )
      {
         i += c.size;
         ++run;
         if( ++column % width == 0 )
         {
            if( run >= 2 )
               result[j++] = '\t';
            else
               j = ( size_t )( ucharFill( result + j, &c, 1 ) - result );

            run = 0;
         }
         continue;
      }

      j = ( size_t )( ucharFill( result + j, &c, run ) - result );
      run = 0;
      next = i;
      utf8Decode( text, length, &next, &codepoint );
      memcpy( result + j, text + i, next - i );
      j += next - i;
      if( text[i] == '\t' )
         column += width - column % width;
      else
         column = IIF( text[i] == '\r' || text[i] == '\n', 0, column + 1 );

      i = next;
   }

   j = ( size_t )( ucharFill( result + j, &c, run ) - result );
   result[j] = '\0';
   retclen_buffer( ctx, result, j );
}

/* AtToken(): return the position of the n-th token in a string */
void tokenAtToken( CALL_CTX *ctx )
{
   /* A number as the second argument is already nCount: AtToken( cString, 4 ) */
   int64_t wanted = parnintdef( ctx, IIF( ARG_ISNUM( ctx, 2 ), 2, 3 ), 0 );
   unsigned char isDelimiter[256];
   size_t count;
   size_t position = 0;
   TOKEN_SPAN *tokens;

   tokenDelimiters( IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL ), parclen( ctx, 2 ), isDelimiter );
   tokens = tokenList( parc( ctx, 1 ), parclen( ctx, 1 ), isDelimiter, 0, &count );
   /* nCount 0 or missing asks for the last token */
   if( wanted == 0 )
      wanted = ( int64_t )count;

   if( wanted >= 1 && ( size_t )wanted <= count )
      position = utf8Length( parc( ctx, 1 ), tokens[wanted - 1].start ) + 1;

   retnint( ctx, ( int64_t )position );
   xfree( tokens );
}

/* RestToken(): restore the global environment of the incremental tokenizer */
void tokenRestToken( CALL_CTX *ctx )
{
   /* A string that SaveToken() did not return clears the environment */
   if( tokenEnvValid( parc( ctx, 1 ), parclen( ctx, 1 ) ) )
      tokenEnvSetGlobal( ( char * )xmemdup( parc( ctx, 1 ), parclen( ctx, 1 ) ), parclen( ctx, 1 ) );
   else
      tokenEnvSetGlobal( NULL, 0 );

   retc( ctx, "" );
}

/* Token(): retrieve the n-th token from a string */
void tokenToken( CALL_CTX *ctx )
{
   /* A number as the second argument is already nTokenPos: Token( cString, 1 ) */
   int shift = IIF( ARG_ISNUM( ctx, 2 ), 1, 0 );
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   int64_t wanted = parnintdef( ctx, 3 - shift, 0 );
   unsigned char isDelimiter[256];
   const char *separator;
   size_t count, separatorLength;
   TOKEN_SPAN *tokens;

   tokenDelimiters( IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL ), parclen( ctx, 2 ), isDelimiter );
   tokens = tokenList( text, length, isDelimiter, ( size_t )parnintdef( ctx, 4 - shift, 0 ), &count );
   /* nTokenPos 0 or missing asks for the last token */
   if( wanted == 0 )
      wanted = ( int64_t )count;

   if( wanted >= 1 && ( size_t )wanted <= count )
   {
      tokenSepFind( text, length, isDelimiter, &tokens[wanted - 1] );
      retclen( ctx, text + tokens[wanted - 1].start, tokens[wanted - 1].length );
   }
   else
   {
      tokenSepFind( text, length, isDelimiter, NULL );
      retc( ctx, "" );
   }

   separatorLength = tokenSep( 0, &separator );
   storclen( ctx, separator, separatorLength, 5 - shift );
   separatorLength = tokenSep( 1, &separator );
   storclen( ctx, separator, separatorLength, 6 - shift );
   xfree( tokens );
}

/* TokenAt(): return the start and end position of a token */
void tokenTokenAt( CALL_CTX *ctx )
{
   size_t length, start, tokenLength;
   int owned;
   char *env = tokenEnvLoad( ctx, 3, &length, &owned );
   int64_t index;
   const char *token = NULL;

   if( env == NULL )
   {
      retni( ctx, 0 );
      return;
   }

   /* The token last returned by TokenNext(), or token nCount, lNextDelimiter asks for the position after it */
   index = IIF( ARG_ISNUM( ctx, 2 ), parnint( ctx, 2 ) - 1, ( int64_t )tokenEnvNext( env ) - 1 );
   if( index >= 0 )
      token = tokenEnvToken( env, ( uint64_t )index, &start, &tokenLength );

   if( token != NULL )
      retnint( ctx, ( int64_t )utf8Length( token - start, start + IIF( parl( ctx, 1 ), tokenLength, 0 ) ) + 1 );
   else
      retni( ctx, 0 );

   tokenEnvRelease( env, owned );
}

/* TokenEnd(): test if tokens can still be found with TokenNext() */
void tokenTokenEnd( CALL_CTX *ctx )
{
   size_t length;
   int owned;
   char *env = tokenEnvLoad( ctx, 1, &length, &owned );

   retl( ctx, env == NULL || tokenEnvNext( env ) >= tokenEnvCount( env ) );
   tokenEnvRelease( env, owned );
}

/* TokenInit(): initialize the environment for the incremental tokenizer */
void tokenTokenInit( CALL_CTX *ctx )
{
   unsigned char isDelimiter[256];
   size_t skip = ( size_t )parnintdef( ctx, 3, 0 );
   size_t length;
   int owned;
   char *env;

   /* Without cString TokenNext() starts again from the first token */
   if( !ARG_ISCHAR( ctx, 1 ) )
   {
      env = tokenEnvLoad( ctx, 4, &length, &owned );
      if( env == NULL )
      {
         retl( ctx, 0 );
         return;
      }

      tokenEnvSetNext( env, 0 );
      tokenEnvSave( ctx, 4, env, length, owned );
      retl( ctx, 1 );
      return;
   }

   /* The tokens are found once here, cString itself does not change */
   tokenDelimiters( IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL ), parclen( ctx, 2 ), isDelimiter );
   env = tokenEnvBuild( parc( ctx, 1 ), parclen( ctx, 1 ), isDelimiter, skip, &length );

   /* With @cTokenEnv the environment goes there, else it becomes the global one */
   if( ARG_ISBYREF( ctx, 4 ) )
   {
      storclen( ctx, env, length, 4 );
      xfree( env );
   }
   else
      tokenEnvSetGlobal( env, length );

   retl( ctx, 1 );
}

/* TokenLower(): change the first character of tokens to lower case */
void tokenTokenLower( CALL_CTX *ctx )
{
   /* A number as the second argument is already nTokenPos, without nTokenPos all tokens change */
   int shift = IIF( ARG_ISNUM( ctx, 2 ), 1, 0 );
   size_t length = parclen( ctx, 1 );
   char *result = ( char * )xmemdup( parc( ctx, 1 ), length + 1 );
   unsigned char isDelimiter[256];
   size_t skip = ( size_t )parnintdef( ctx, 4 - shift, 0 );
   int64_t count = parnintdef( ctx, 3 - shift, INT64_MAX );

   tokenDelimiters( IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL ), parclen( ctx, 2 ), isDelimiter );
   tokenCase( result, length, isDelimiter, skip, count, 0 );
   storclen( ctx, result, length, 1 );
   retclen_buffer( ctx, result, length );
}

/* TokenNext(): retrieve the next token from a string */
void tokenTokenNext( CALL_CTX *ctx )
{
   size_t length, start, tokenLength;
   int owned;
   char *env = tokenEnvLoad( ctx, 3, &length, &owned );
   uint64_t index;
   const char *token;

   if( env == NULL )
   {
      retc( ctx, "" );
      return;
   }

   /* The next token, or token nTokenPos, the text comes from the copy that TokenInit() made */
   if( ARG_ISNUM( ctx, 2 ) )
      index = IIF( parnint( ctx, 2 ) < 1, tokenEnvCount( env ), ( uint64_t )parnint( ctx, 2 ) - 1 );
   else
      index = tokenEnvNext( env );

   token = tokenEnvToken( env, index, &start, &tokenLength );
   if( token != NULL )
   {
      retclen( ctx, token, tokenLength );
      tokenEnvSetNext( env, index + 1 );
   }
   else
   {
      retc( ctx, "" );
      tokenEnvSetNext( env, tokenEnvCount( env ) );
   }

   tokenEnvSave( ctx, 3, env, length, owned );
}

/* TokenUpper(): change the first character of tokens to upper case */
void tokenTokenUpper( CALL_CTX *ctx )
{
   /* A number as the second argument is already nTokenPos, without nTokenPos all tokens change */
   int shift = IIF( ARG_ISNUM( ctx, 2 ), 1, 0 );
   size_t length = parclen( ctx, 1 );
   char *result = ( char * )xmemdup( parc( ctx, 1 ), length + 1 );
   unsigned char isDelimiter[256];
   size_t skip = ( size_t )parnintdef( ctx, 4 - shift, 0 );
   int64_t count = parnintdef( ctx, 3 - shift, INT64_MAX );

   tokenDelimiters( IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL ), parclen( ctx, 2 ), isDelimiter );
   tokenCase( result, length, isDelimiter, skip, count, 1 );
   storclen( ctx, result, length, 1 );
   retclen_buffer( ctx, result, length );
}
