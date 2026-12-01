/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CT
 * File......: internal-ct-text.c
 *
 */

#include "classes.h"
#include "internal-ct.h"
#include "platform.h"
#include "terminal.h"

#include "xdev/inkey.ch"

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------------------------------------
   Strings
   --------------------------------------------------------------------------------------------- */

/* XToC(): a string, logical, number or date as a string; a number as its 8 bytes, a date as yyyymmdd */
void x_textXToC( X_CALL_CTX *ctx )
{
   if( X_ISCHAR( ctx, 1 ) )
      x_retclen( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ) );
   else if( X_ISLOG( ctx, 1 ) )
      x_retc( ctx, IIF( x_parl( ctx, 1 ), "T", "F" ) );
   else if( X_ISNUM( ctx, 1 ) )
      x_binRetFloat64( ctx, x_parnd( ctx, 1 ) );
   else
      x_retclen( ctx, x_pards( ctx, 1 ), 8 );
}

/* CharAdd(), CharSub(), CharAND(), CharOR() and CharXOR(): every byte of the first string combined with
   the byte of the second one at the same place; the second string repeats when it is shorter */
void x_charCombine( X_CALL_CTX *ctx, char operation )
{
   const unsigned char *text = ( const unsigned char * )x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   const unsigned char *other = ( const unsigned char * )x_parc( ctx, 2 );
   size_t otherLength = x_parclen( ctx, 2 );
   char *result;
   size_t i;

   if( otherLength == 0 )
   {
      x_retclen( ctx, ( const char * )text, length );
      return;
   }

   result = ( char * )x_xgrab( length + 1 );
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
   x_storclen( ctx, result, length, 1 );
   x_retclen_buffer( ctx, result, length );
}

/* CharRLL(), CharRLR(), CharSHL() and CharSHR(): the bits of every byte rotated or shifted by nShift places,
   to the left or to the right; a shift drops the bits that leave the byte and brings in zeros */
void x_charBits( X_CALL_CTX *ctx, int rotate, int left )
{
   const unsigned char *text = ( const unsigned char * )x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t shift = x_parnint( ctx, 2 );
   char *result = ( char * )x_xgrab( length + 1 );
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
   x_retclen_buffer( ctx, result, length );
}

/* RemAll(), RemLeft() and RemRight(): the string without the character repeated on the chosen sides */
void x_charRemove( X_CALL_CTX *ctx, int left, int right )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t start, end;
   X_UCHAR c;

   /* c may be any UTF-8 character */
   x_ucharArg( ctx, 2, &c );
   start = IIF( left, x_ucharRun( text, length, &c, 0 ) * c.size, 0 );
   end = length - IIF( right, x_ucharRun( text + start, length - start, &c, 1 ) * c.size, 0 );
   x_retclen( ctx, text + start, end - start );
}

/* ReplAll(), ReplLeft() and ReplRight(): the character repeated on the chosen sides replaced */
void x_charReplaceSides( X_CALL_CTX *ctx, int left, int right )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t before = 0;
   size_t after = 0;
   size_t start, end;
   X_UCHAR replace, search;
   char *result, *cursor;

   /* Every search character on the chosen sides becomes one replace character; both may be any UTF-8 character */
   x_ucharArg( ctx, 2, &replace );
   x_ucharArg( ctx, 3, &search );
   if( left )
      before = x_ucharRun( text, length, &search, 0 );

   start = before * search.size;
   if( right )
      after = x_ucharRun( text + start, length - start, &search, 1 );

   end = length - after * search.size;
   result = ( char * )x_xgrab( ( before + after ) * replace.size + ( end - start ) + 1 );
   cursor = x_ucharFill( result, &replace, before );
   memcpy( cursor, text + start, end - start );
   cursor = x_ucharFill( cursor + end - start, &replace, after );
   *cursor = '\0';
   x_retclen_buffer( ctx, result, ( size_t )( cursor - result ) );
}

/* Center(): the trimmed string padded on the left, and with lBothSides on the right too */
void x_textCenter( X_CALL_CTX *ctx )
{
   /* A logical third argument is already lBothSides: Center( cString, 10, .T. ) */
   int both = IIF( X_ISLOG( ctx, 3 ), x_parl( ctx, 3 ), x_parl( ctx, 4 ) );
   const char *text = x_parc( ctx, 1 );
   size_t first = 0, last = x_parclen( ctx, 1 ), length, chars, left, right;
   int64_t width;
   X_UCHAR pad;
   char *result, *cursor;

   x_ucharArg( ctx, 3, &pad );

   if( X_ISNUM( ctx, 2 ) )
      width = x_parnint( ctx, 2 );
   else
   {
      /* Without nLength: the rest of the screen line from the cursor */
      unsigned short row = 0, col = 0;

      X_GTCHECK( ctx, "CENTER" );
      x_gtGetPos( &row, &col );
      width = x_gtMaxCol() + 1 - col;
   }

   /* Leading and trailing spaces and pad characters are replaced by the new padding */
   while( first < last )
   {
      if( text[first] == ' ' )
         ++first;
      else if( x_ucharAt( text, last, first, &pad ) )
         first += pad.size;
      else
         break;
   }
   while( last > first )
   {
      if( text[last - 1] == ' ' )
         --last;
      else if( last - first >= pad.size && x_ucharAt( text, last, last - pad.size, &pad ) )
         last -= pad.size;
      else
         break;
   }

   length = last - first;
   chars = x_utf8Length( text + first, length );
   if( width <= ( int64_t )chars )
   {
      x_retclen( ctx, text + first, length );
      return;
   }

   /* nLength counts characters; an odd padding puts the extra character at the beginning */
   left = ( size_t )width - chars - ( ( size_t )width - chars ) / 2;
   right = IIF( both, ( ( size_t )width - chars ) / 2, 0 );
   result = ( char * )x_xgrab( ( left + right ) * pad.size + length + 1 );
   cursor = x_ucharFill( result, &pad, left );
   memcpy( cursor, text + first, length );
   cursor = x_ucharFill( cursor + length, &pad, right );
   *cursor = '\0';
   x_retclen_buffer( ctx, result, ( size_t )( cursor - result ) );
}

/* x_atNumFind() on character codes: the index of the nth occurrence, the last one when occurrence < 1, ignoring
   the first ignored characters; occurrences do not overlap; SIZE_MAX when not found */
static size_t s_ucodesFind( const uint32_t *search, size_t searchLength, const uint32_t *text, size_t textLength,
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
void x_atAdjust( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 2 );
   size_t bytes = x_parclen( ctx, 2 );
   int64_t position = x_parnint( ctx, 3 );
   uint32_t fill = x_ucodeArg( ctx, 6, ' ' );
   int64_t count = x_parnintdef( ctx, 4, 0 );
   int64_t skip = x_parnintdef( ctx, 5, 0 );
   size_t searchLength, length, target, change, size, i;
   uint32_t *search = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &searchLength );
   uint32_t *codes = x_ucodes( text, bytes, &length );
   size_t found = s_ucodesFind( search, searchLength, codes, length, count, skip );
   uint32_t *result;

   x_xfree( search );
   if( found == SIZE_MAX || position < 1 )
   {
      x_xfree( codes );
      x_retclen( ctx, text, bytes );
      return;
   }

   target = ( size_t )( position - 1 );
   if( target >= found )
   {
      change = target - found;
      if( change > SIZE_MAX / sizeof( uint32_t ) - length - 1 )
      {
         x_xfree( codes );
         x_errorRaiseNamed( ctx->result, 1102, "ATADJUST" );
         return;
      }

      size = length + change;
      result = ( uint32_t * )x_xgrab( ( size + 1 ) * sizeof( uint32_t ) );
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
            x_xfree( codes );
            x_retclen( ctx, text, bytes );
            return;
         }
      }

      size = length - change;
      result = ( uint32_t * )x_xgrab( ( size + 1 ) * sizeof( uint32_t ) );
      memcpy( result, codes, target * sizeof( uint32_t ) );
      memcpy( result + target, codes + found, ( length - found ) * sizeof( uint32_t ) );
   }

   x_xfree( codes );
   x_ucodesReturn( ctx, result, size );
}

/* AtRepl(): the occurrences of search replaced, up to requested of them, or only the requested one */
void x_atReplace( X_CALL_CTX *ctx )
{
   const char *search = x_parc( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   const char *replacement = x_parc( ctx, 3 );
   size_t searchLength = x_parclen( ctx, 1 );
   size_t length = x_parclen( ctx, 2 );
   size_t replacementLength = x_parclen( ctx, 3 );
   int64_t requested = x_parnintdef( ctx, 4, 0 );
   int only = x_parl( ctx, 5 );
   size_t offset = 0;
   size_t first = 0;
   size_t count = 0;
   size_t copied = 0;
   size_t written = 0;
   size_t found, size, i;
   char *result;

   if( searchLength == 0 )
   {
      x_retclen( ctx, text, length );
      return;
   }

   if( only )
   {
      first = x_atNumFind( search, searchLength, text, length, requested, 0 );
      count = IIF( first == SIZE_MAX, 0, 1 );
   }
   else
   {
      while( offset < length )
      {
         found = x_strAt( search, searchLength, text + offset, length - offset );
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
      x_retclen( ctx, text, length );
      return;
   }

   if( replacementLength > searchLength )
   {
      if( count > ( SIZE_MAX - length - 1 ) / ( replacementLength - searchLength ) )
      {
         x_errorRaiseNamed( ctx->result, 1102, "ATREPL" );
         return;
      }

      size = length + count * ( replacementLength - searchLength );
   }
   else
      size = length - count * ( searchLength - replacementLength );

   result = ( char * )x_xgrab( size + 1 );
   for( i = 0; i < count; ++i )
   {
      if( only )
         found = first;
      else
         found = copied + x_strAt( search, searchLength, text + copied, length - copied ) - 1;

      memcpy( result + written, text + copied, found - copied );
      written += found - copied;
      memcpy( result + written, replacement, replacementLength );
      written += replacementLength;
      copied = found + searchLength;
   }

   memcpy( result + written, text + copied, length - copied );
   result[size] = '\0';
   if( searchLength == replacementLength )
      x_storclen( ctx, result, size, 2 );

   x_retclen_buffer( ctx, result, size );
}

/* The number of screen lines of width columns a text takes, or with longest the length of its longest line */
size_t x_textLines( const char *text, size_t length, size_t width, int longest )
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

      line = position - start;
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
void x_textCharHist( X_CALL_CTX *ctx )
{
   /* Element n + 1 counts the UTF-8 characters with code n; characters above 255 are not counted */
   const char *text = IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), "" );
   size_t length = IIF( X_ISCHAR( ctx, 1 ), x_parclen( ctx, 1 ), 0 );
   int64_t counts[256] = { 0 };
   size_t chars, i;
   uint32_t *codes = x_ucodes( text, length, &chars );

   for( i = 0; i < chars; ++i )
   {
      if( codes[i] < 256 )
         ++counts[codes[i]];
   }

   x_xfree( codes );
   x_arrayNew( ctx->result, 256 );
   for( i = 0; i < 256; ++i )
      x_arraySetNLL( ctx->result, i + 1, ( long long )counts[i] );
}

/* CharList(): remove duplicate characters from a string */
void x_textCharList( X_CALL_CTX *ctx )
{
   /* Every UTF-8 character once, in the order of its first appearance */
   size_t length, count = 0, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );

   for( i = 0; i < length; ++i )
   {
      if( !x_ucodeListed( codes, count, codes[i] ) )
         codes[count++] = codes[i];
   }

   x_ucodesReturn( ctx, codes, count );
}

/* CharMirr(): reverse the order of the characters in a string */
void x_textCharMirr( X_CALL_CTX *ctx )
{
   /* The order of the UTF-8 characters is reversed; with lNoSpaces the trailing spaces stay at the end */
   size_t length, mirrored, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );
   uint32_t swap;

   mirrored = length;
   if( X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 ) )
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

   x_ucodesReturn( ctx, codes, length );
}

/* CharMix(): merge the characters of two strings */
void x_textCharMix( X_CALL_CTX *ctx )
{
   /* The characters are UTF-8 characters; the second string repeats when it is shorter */
   size_t length, otherLength, i;
   uint32_t *text;
   uint32_t *other;
   uint32_t *result;

   if( x_parclen( ctx, 2 ) == 0 )
   {
      x_retclen( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ) );
      return;
   }

   text = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );
   other = x_ucodes( x_parc( ctx, 2 ), x_parclen( ctx, 2 ), &otherLength );
   result = ( uint32_t * )x_xgrab( ( length * 2 + 1 ) * sizeof( uint32_t ) );
   for( i = 0; i < length; ++i )
   {
      result[i * 2] = text[i];
      result[i * 2 + 1] = other[i % otherLength];
   }

   x_xfree( text );
   x_xfree( other );
   x_ucodesReturn( ctx, result, length * 2 );
}

/* CharNoList(): return a string of all characters not included in a string */
void x_textCharNoList( X_CALL_CTX *ctx )
{
   /* The characters with codes 0 to 255 that the string lacks, as UTF-8 characters */
   const char *text = IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), "" );
   size_t length = IIF( X_ISCHAR( ctx, 1 ), x_parclen( ctx, 1 ), 0 );
   unsigned char seen[256] = { 0 };
   size_t chars, count = 0, size, i;
   uint32_t *codes = x_ucodes( text, length, &chars );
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

   x_xfree( codes );
   result = x_ucodesString( missing, count, &size );
   x_retclen_buffer( ctx, result, size );
}

/* CharOne(): remove duplicate adjacent characters from a string */
void x_textCharOne( X_CALL_CTX *ctx )
{
   /* With one argument it is the string and every character is reduced; the characters are UTF-8 characters */
   int hasList = X_ISCHAR( ctx, 2 );
   int n = IIF( hasList, 2, 1 );
   size_t listCount = 0, count, kept = 0, i;
   uint32_t *list = NULL;
   uint32_t *codes = x_ucodes( x_parc( ctx, n ), x_parclen( ctx, n ), &count );
   uint32_t previous = 0;

   if( hasList )
      list = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &listCount );

   for( i = 0; i < count; ++i )
   {
      uint32_t code = codes[i];

      if( i == 0 || code != previous || ( hasList && !x_ucodeListed( list, listCount, code ) ) )
         codes[kept++] = code;

      previous = code;
   }

   if( list != NULL )
      x_xfree( list );

   x_ucodesReturn( ctx, codes, kept );
}

/* CharPack(): compress a string */
void x_textCharPack( X_CALL_CTX *ctx )
{
   const unsigned char *text = ( const unsigned char * )x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   char *result = ( char * )x_xgrab( 4 + length + length / 128 + 2 );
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
   x_retclen_buffer( ctx, result, j );
}

/* CharRela(): test if two substrings in two strings have the same position */
void x_textCharRela( X_CALL_CTX *ctx )
{
   const char *search1 = x_parc( ctx, 1 );
   const char *text1 = x_parc( ctx, 2 );
   const char *search2 = x_parc( ctx, 3 );
   const char *text2 = x_parc( ctx, 4 );
   size_t length1 = x_parclen( ctx, 1 );
   size_t length2 = x_parclen( ctx, 3 );
   size_t textLength1 = x_parclen( ctx, 2 );
   size_t textLength2 = x_parclen( ctx, 4 );
   size_t position;

   /* The first position where cSearch1 starts in cString1 and cSearch2 starts in cString2 */
   if( length1 > 0 && length2 > 0 )
   {
      for( position = 0; position + length1 <= textLength1 && position + length2 <= textLength2; ++position )
      {
         if( memcmp( text1 + position, search1, length1 ) == 0 && memcmp( text2 + position, search2, length2 ) == 0 )
         {
            x_retnint( ctx, ( int64_t )position + 1 );
            return;
         }
      }
   }

   x_retni( ctx, 0 );
}

/* CharRelRep(): replace characters if two substrings in two strings have the same position */
void x_textCharRelRep( X_CALL_CTX *ctx )
{
   const char *search1 = x_parc( ctx, 1 );
   const char *text1 = x_parc( ctx, 2 );
   const char *search2 = x_parc( ctx, 3 );
   const char *text2 = x_parc( ctx, 4 );
   const char *replace = x_parc( ctx, 5 );
   size_t search1Length = x_parclen( ctx, 1 );
   size_t search2Length = x_parclen( ctx, 3 );
   size_t replaceLength = x_parclen( ctx, 5 );
   size_t length = x_parclen( ctx, 4 );
   size_t common = IIF( x_parclen( ctx, 2 ) < length, x_parclen( ctx, 2 ), length );
   char *result = ( char * )x_xgrab( length + 1 );
   size_t i, position;

   memcpy( result, text2, length );
   result[length] = '\0';
   /* Step i pairs the i-th characters of the three strings, a shorter cSearch2 or cReplace repeats its last one;
      the positions are found in the original cString2 */
   if( search2Length > 0 && replaceLength > 0 )
   {
      for( i = 0; i < search1Length; ++i )
      {
         char c1 = search1[i];
         char c2 = search2[IIF( i < search2Length, i, search2Length - 1 )];
         char cr = replace[IIF( i < replaceLength, i, replaceLength - 1 )];

         for( position = 0; position < common; ++position )
         {
            if( text1[position] == c1 && text2[position] == c2 )
               result[position] = cr;
         }
      }
   }

   x_storclen( ctx, result, length, 4 );
   x_retclen_buffer( ctx, result, length );
}

/* CharRepl(): replace a list of characters with a corresponding list */
void x_textCharRepl( X_CALL_CTX *ctx )
{
   /* The lists and the string are UTF-8 characters, so a character may be replaced by a longer one */
   size_t searchLength, replaceLength, length, i, j;
   uint32_t *search = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &searchLength );
   uint32_t *replace = x_ucodes( x_parc( ctx, 3 ), x_parclen( ctx, 3 ), &replaceLength );
   uint32_t *result = x_ucodes( x_parc( ctx, 2 ), x_parclen( ctx, 2 ), &length );

   if( replaceLength > 0 )
   {
      /* A shorter replacement list repeats its last character */
      if( X_ISLOG( ctx, 4 ) && x_parl( ctx, 4 ) )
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

   x_xfree( search );
   x_xfree( replace );
   x_ucodesReturn( ctx, result, length );
}

/* CharSList(): remove duplicate characters from a string and sort the result */
void x_textCharSList( X_CALL_CTX *ctx )
{
   /* Every UTF-8 character once, sorted by its code */
   size_t length, count = 0, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );
   uint32_t *list;

   for( i = 0; i < length; ++i )
   {
      if( !x_ucodeListed( codes, count, codes[i] ) )
         codes[count++] = codes[i];
   }

   /* x_charSort() sorts into a copy of its text */
   list = ( uint32_t * )x_xgrab( ( count + 1 ) * sizeof( uint32_t ) );
   memcpy( list, codes, count * sizeof( uint32_t ) );
   x_charSort( list, codes, 0, count, 1, 1, 0, 0 );
   x_xfree( codes );
   x_ucodesReturn( ctx, list, count );
}

/* CharSort(): sort characters or character sequences within a string */
void x_textCharSort( X_CALL_CTX *ctx )
{
   /* The lengths count UTF-8 characters, which compare by their code */
   size_t chars;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &chars );
   int64_t length = ( int64_t )chars;
   int64_t element = x_parnintdef( ctx, 2, 1 );
   int64_t compare = x_parnintdef( ctx, 3, element );
   int64_t skip = x_parnintdef( ctx, 4, 0 );
   int64_t offset = x_parnintdef( ctx, 5, 0 );
   int64_t sortSize = x_parnintdef( ctx, 6, length - skip );
   int descending = x_parl( ctx, 7 );
   int valid;
   uint32_t *sorted;
   size_t first, count, size;
   char *result;

   /* Invalid lengths give an empty string */
   valid = element >= 1 && compare >= 1 && offset >= 0 && offset + compare <= element;
   valid = valid && skip >= 0 && skip <= length && sortSize >= 0 && sortSize <= length - skip;
   if( !valid )
   {
      x_xfree( codes );
      x_retc( ctx, "" );
      return;
   }

   sorted = ( uint32_t * )x_xgrab( ( chars + 1 ) * sizeof( uint32_t ) );
   memcpy( sorted, codes, chars * sizeof( uint32_t ) );
   first = ( size_t )skip;
   count = ( size_t )( sortSize / element );
   x_charSort( sorted, codes, first, count, ( size_t )element, ( size_t )compare, ( size_t )offset, descending );
   result = x_ucodesString( sorted, chars, &size );
   x_xfree( codes );
   x_xfree( sorted );
   x_storclen( ctx, result, size, 1 );
   x_retclen_buffer( ctx, result, size );
}

/* CharSpread(): format a character string for block paragraphs */
void x_textCharSpread( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t chars = x_utf8Length( text, length );
   int64_t target = x_parnint( ctx, 2 );
   size_t first, last, gaps = 0, gap = 0, extra, base, rest, i, next, j = 0;
   uint32_t codepoint;
   X_UCHAR c;
   char *result;

   /* nLength counts characters and c may be any UTF-8 character; the gaps are the runs of c between the
      first and the last other character */
   x_ucharArg( ctx, 3, &c );
   first = x_ucharRun( text, length, &c, 0 ) * c.size;
   last = length - x_ucharRun( text + first, length - first, &c, 1 ) * c.size;
   for( i = first; i < last; i = next )
   {
      next = i;
      x_utf8Decode( text, length, &next, &codepoint );
      if( x_ucharAt( text, last, i, &c ) && next < last && !x_ucharAt( text, last, next, &c ) )
         ++gaps;
   }

   if( gaps == 0 || target <= ( int64_t )chars )
   {
      x_retclen( ctx, text, length );
      return;
   }

   /* The remainder goes to the gaps alternately from the left and from the right */
   extra = ( size_t )target - chars;
   base = extra / gaps;
   rest = extra % gaps;
   result = ( char * )x_xgrab( length + extra * c.size + 1 );
   for( i = 0; i < length; i = next )
   {
      next = i;
      x_utf8Decode( text, length, &next, &codepoint );
      memcpy( result + j, text + i, next - i );
      j += next - i;
      if( i >= first && next < last && x_ucharAt( text, last, i, &c ) && !x_ucharAt( text, last, next, &c ) )
      {
         size_t add = base + IIF( gap < ( rest + 1 ) / 2 || gap >= gaps - rest / 2, 1, 0 );

         j = ( size_t )( x_ucharFill( result + j, &c, add ) - result );
         ++gap;
      }
   }

   result[j] = '\0';
   x_retclen_buffer( ctx, result, j );
}

/* CharUnpack(): uncompress a string compressed with CharPack() */
void x_textCharUnpack( X_CALL_CTX *ctx )
{
   const unsigned char *packed = ( const unsigned char * )x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t total = 0, i = 4, j = 0;
   char *result;

   /* A string that CharPack() did not create gives "" */
   if( length < 4 || memcmp( packed, "XPK0", 4 ) != 0 )
   {
      x_retc( ctx, "" );
      return;
   }
   while( i < length )
   {
      int count = ( signed char )packed[i++];

      if( count >= 0 )
      {
         if( i + ( size_t )count + 1 > length )
         {
            x_retc( ctx, "" );
            return;
         }

         total += ( size_t )count + 1;
         i += ( size_t )count + 1;
      }
      else
      {
         if( i >= length || count == -128 )
         {
            x_retc( ctx, "" );
            return;
         }

         total += ( size_t )( 1 - count );
         ++i;
      }
   }

   result = ( char * )x_xgrab( total + 1 );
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
   x_retclen_buffer( ctx, result, total );
}

/* PosChar(): replace a single character at a specified position in a string */
void x_textPosChar( X_CALL_CTX *ctx )
{
   /* nPos counts characters and xChar may be any UTF-8 character */
   size_t length;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );
   int64_t position = x_parnintdef( ctx, 3, ( int64_t )length );
   size_t size;
   char *result;

   if( position >= 1 && ( uint64_t )position <= length )
      codes[position - 1] = x_ucodeArg( ctx, 2, ' ' );

   result = x_ucodesString( codes, length, &size );
   x_xfree( codes );
   x_storclen( ctx, result, size, 1 );
   x_retclen_buffer( ctx, result, size );
}

/* PosDel(): delete character(s) at a specified position in a string */
void x_textPosDel( X_CALL_CTX *ctx )
{
   /* nPos and nCount count characters */
   const char *text = x_parc( ctx, 1 );
   size_t chars;
   uint32_t *codes = x_ucodes( text, x_parclen( ctx, 1 ), &chars );
   int64_t length = ( int64_t )chars;
   int64_t count = x_parnintdef( ctx, 3, 1 );
   int64_t position = x_parnintdef( ctx, 2, length - count + 1 );
   size_t rest;

   /* Without a position the last characters go */
   if( count < 1 || position < 1 || position > length )
   {
      x_xfree( codes );
      x_retclen( ctx, text, x_parclen( ctx, 1 ) );
      return;
   }

   if( count > length - position + 1 )
      count = length - position + 1;

   rest = ( size_t )( length - position + 1 - count );
   memmove( codes + position - 1, codes + position - 1 + count, rest * sizeof( uint32_t ) );
   x_ucodesReturn( ctx, codes, ( size_t )( length - count ) );
}

/* PosDiff(): search the first position where two character strings differ */
void x_textPosDiff( X_CALL_CTX *ctx )
{
   /* nSkipChars and the position count UTF-8 characters */
   size_t length1, length2, i;
   uint32_t *text1 = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length1 );
   uint32_t *text2 = x_ucodes( x_parc( ctx, 2 ), x_parclen( ctx, 2 ), &length2 );
   int64_t ignored = x_parnintdef( ctx, 3, 0 );
   int64_t found = 0;

   for( i = ( size_t )IIF( ignored > 0, ignored, 0 ); i < length1 || i < length2; ++i )
   {
      if( i >= length1 || i >= length2 || text1[i] != text2[i] )
      {
         found = ( int64_t )i + 1;
         break;
      }
   }

   x_xfree( text1 );
   x_xfree( text2 );
   x_retnint( ctx, found );
}

/* PosEqual(): search the first position where two character strings are equal */
void x_textPosEqual( X_CALL_CTX *ctx )
{
   /* nCompare, nSkipChars and the position count UTF-8 characters */
   size_t length1, length2, shorter, i;
   uint32_t *text1 = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length1 );
   uint32_t *text2 = x_ucodes( x_parc( ctx, 2 ), x_parclen( ctx, 2 ), &length2 );
   int64_t compare, ignored = x_parnintdef( ctx, 4, 0 );
   int64_t found = 0;

   shorter = IIF( length1 < length2, length1, length2 );
   compare = x_parnintdef( ctx, 3, ( int64_t )shorter );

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

   x_xfree( text1 );
   x_xfree( text2 );
   x_retnint( ctx, found );
}

/* PosIns(): insert character(s) at a specified position in a string */
void x_textPosIns( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t bytes = x_parclen( ctx, 1 );
   size_t length = x_utf8Length( text, bytes );
   const char *insert = x_parc( ctx, 2 );
   size_t insertLength = x_parclen( ctx, 2 );
   int64_t position = x_parnintdef( ctx, 3, ( int64_t )length );
   size_t before;
   char *result;

   /* nPos counts characters: the new characters go in front of the character at nPos, by default in front
      of the last one */
   if( position < 1 || ( uint64_t )position > length + 1 )
   {
      x_retclen( ctx, text, bytes );
      return;
   }

   before = x_utf8Offset( text, bytes, ( size_t )position - 1 );
   result = ( char * )x_xgrab( bytes + insertLength + 1 );
   memcpy( result, text, before );
   memcpy( result + before, insert, insertLength );
   memcpy( result + before + insertLength, text + before, bytes - before );
   result[bytes + insertLength] = '\0';
   x_retclen_buffer( ctx, result, bytes + insertLength );
}

/* PosRange(): retrieve the position of the first character out of a range found in a string */
void x_textPosRange( X_CALL_CTX *ctx )
{
   /* The bounds are UTF-8 characters or code points; nSkipChars and the position count characters */
   uint32_t first = x_ucodeArg( ctx, 1, 0 );
   uint32_t last = x_ucodeArg( ctx, 2, 0 );
   int outside = X_ISLOG( ctx, 4 ) && x_parl( ctx, 4 );
   int64_t ignored = x_parnintdef( ctx, 5, 0 );
   size_t length, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 3 ), x_parclen( ctx, 3 ), &length );
   int64_t found = 0;

   for( i = ( size_t )IIF( ignored > 0, ignored, 0 ); i < length; ++i )
   {
      if( ( codes[i] >= first && codes[i] <= last ) != outside )
      {
         found = ( int64_t )i + 1;
         break;
      }
   }

   x_xfree( codes );
   x_retnint( ctx, found );
}

/* PosRepl(): replace characters in a string beginning at a specified position */
void x_textPosRepl( X_CALL_CTX *ctx )
{
   /* nPos counts characters, and the replacement overwrites as many characters as it has */
   const char *text = x_parc( ctx, 1 );
   size_t chars, replaceChars, total;
   uint32_t *codes = x_ucodes( text, x_parclen( ctx, 1 ), &chars );
   uint32_t *replace = x_ucodes( x_parc( ctx, 2 ), x_parclen( ctx, 2 ), &replaceChars );
   int64_t length = ( int64_t )chars;
   int64_t position = x_parnintdef( ctx, 3, length - ( int64_t )replaceChars + 1 );
   int64_t size;
   uint32_t *result;
   char *string;

   /* Without a position the replacement overwrites the end; it may make the string longer */
   if( position < 1 )
      position = 1;

   if( position > length + 1 )
   {
      x_xfree( codes );
      x_xfree( replace );
      x_retclen( ctx, text, x_parclen( ctx, 1 ) );
      return;
   }

   size = IIF( position - 1 + ( int64_t )replaceChars > length, position - 1 + ( int64_t )replaceChars, length );
   result = ( uint32_t * )x_xgrab( ( ( size_t )size + 1 ) * sizeof( uint32_t ) );
   memcpy( result, codes, ( size_t )length * sizeof( uint32_t ) );
   memcpy( result + position - 1, replace, replaceChars * sizeof( uint32_t ) );
   string = x_ucodesString( result, ( size_t )size, &total );
   x_xfree( codes );
   x_xfree( replace );
   x_xfree( result );
   x_storclen( ctx, string, total, 1 );
   x_retclen_buffer( ctx, string, total );
}

/* RangeRem(): delete character(s) within a specified range of characters */
void x_textRangeRem( X_CALL_CTX *ctx )
{
   /* The bounds and the string are UTF-8 characters */
   uint32_t first = x_rangeBound( ctx, 1 );
   uint32_t last = x_rangeBound( ctx, 2 );
   size_t length, count = 0, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 3 ), x_parclen( ctx, 3 ), &length );

   for( i = 0; i < length; ++i )
   {
      if( !x_rangeHas( first, last, codes[i] ) )
         codes[count++] = codes[i];
   }

   x_ucodesReturn( ctx, codes, count );
}

/* RangeRepl(): replace character(s) within a specified range of characters */
void x_textRangeRepl( X_CALL_CTX *ctx )
{
   /* The bounds, the string and the replacement are UTF-8 characters */
   uint32_t first = x_rangeBound( ctx, 1 );
   uint32_t last = x_rangeBound( ctx, 2 );
   uint32_t replace = x_ucodeArg( ctx, 4, ' ' );
   size_t length, size, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 3 ), x_parclen( ctx, 3 ), &length );
   char *result;

   for( i = 0; i < length; ++i )
   {
      if( x_rangeHas( first, last, codes[i] ) )
         codes[i] = replace;
   }

   result = x_ucodesString( codes, length, &size );
   x_xfree( codes );
   x_storclen( ctx, result, size, 3 );
   x_retclen_buffer( ctx, result, size );
}

/* AddASCII(): add a numeric value to a byte in a string, optionally carrying through earlier bytes */
void x_textAddASCII( X_CALL_CTX *ctx )
{
   const char *source = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t position = x_parnintdef( ctx, 3, ( int64_t )length );
   int64_t value = x_parnint( ctx, 2 );
   char *result = ( char * )x_xgrab( length + 1 );

   memcpy( result, source, length );
   result[length] = '\0';

   if( position >= 1 && ( uint64_t )position <= length )
   {
      if( x_parldef( ctx, 4, 0 ) )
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

   x_storclen( ctx, result, length, 1 );
   x_retclen_buffer( ctx, result, length );
}

/* AfterAtNum(): return the portion of a string after the nth occurrence of a substring */
void x_textAfterAtNum( X_CALL_CTX *ctx )
{
   size_t searchLength = x_parclen( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   size_t textLength = x_parclen( ctx, 2 );

   int64_t occurrence = x_parnintdef( ctx, 3, 0 );
   int64_t ignored = x_parnintdef( ctx, 4, 0 );
   size_t found = x_atNumFind( x_parc( ctx, 1 ), searchLength, text, textLength, occurrence, ignored );

   if( found == SIZE_MAX || found + searchLength >= textLength )
      x_retc_null( ctx );
   else
      x_retclen( ctx, text + found + searchLength, textLength - found - searchLength );
}

/* ASCIISum(): return the sum of all byte values in a string */
void x_textASCIISum( X_CALL_CTX *ctx )
{
   const unsigned char *text = ( const unsigned char * )x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   uint64_t sum = 0;

   for( size_t i = 0; i < length; ++i )
      sum += text[i];

   if( sum <= INT64_MAX )
      x_retnint( ctx, ( int64_t )sum );
   else
      x_retuint64( ctx, sum );
}

/* Blank(): return an empty value for the data types A, C, D, L, M and N */
void x_textBlank( X_CALL_CTX *ctx )
{
   if( X_ISCHAR( ctx, 1 ) )
   {
      size_t length = IIF( x_parl( ctx, 2 ), x_parclen( ctx, 1 ), 0 );
      char *result = ( char * )x_xgrab( length + 1 );

      memset( result, ' ', length );
      result[length] = '\0';
      x_storclen( ctx, result, length, 1 );
      x_retclen_buffer( ctx, result, length );
   }
   else if( X_ISNUM( ctx, 1 ) )
   {
      x_stornint( ctx, 0, 1 );
      x_retni( ctx, 0 );
   }
   else if( X_ISDATE( ctx, 1 ) )
   {
      x_stordl( ctx, 0, 1 );
      x_retdl( ctx, 0 );
   }
   else if( X_ISHASH( ctx, 1 ) )
      x_hashNew( ctx->result );
   else if( X_ISARRAY( ctx, 1 ) )
      x_arrayNew( ctx->result, 0 );
   else
   {
      if( X_ISLOG( ctx, 1 ) )
         x_storl( ctx, 0, 1 );

      x_retl( ctx, 0 );
   }
}

/* Complement(): create the complement of a value of type C, D, L, M or N */
void x_textComplement( X_CALL_CTX *ctx )
{
   if( X_ISCHAR( ctx, 1 ) )
   {
      const char *text = x_parc( ctx, 1 );
      size_t length = x_parclen( ctx, 1 );
      char *result = ( char * )x_xgrab( length + 1 );
      size_t i;

      for( i = 0; i < length; ++i )
         result[i] = ( char )~text[i];

      result[length] = '\0';
      x_storclen( ctx, result, length, 1 );
      x_retclen_buffer( ctx, result, length );
   }
   else if( X_ISLOG( ctx, 1 ) )
      x_retl( ctx, !x_parl( ctx, 1 ) );
   else if( X_ISDATE( ctx, 1 ) )
   {
      /* A date is mirrored inside the span from day 0, the day before 0000-01-01, to 3000-01-01: day n becomes
         day ( span - n ); the empty date is day 0, so it pairs with 3000-01-01 and 1900-01-01 pairs with 1099-12-31 */
      long zero = x_dateEncode( 0, 1, 1 ) - 1;
      long span = x_dateEncode( 3000, 1, 1 ) - zero;
      long day = IIF( x_pardl( ctx, 1 ) == 0, 0, x_pardl( ctx, 1 ) - zero );
      long result = span - day;

      x_retdl( ctx, IIF( result == 0, 0, zero + result ) );
   }
   else if( X_IS_DOUBLE( x_paritem( ctx, 1 ) ) || X_IS_UINT64( x_paritem( ctx, 1 ) ) )
      x_retnd( ctx, -x_parnd( ctx, 1 ) );
   else if( x_parnint( ctx, 1 ) == INT64_MIN )
      x_retnd( ctx, -x_parnd( ctx, 1 ) );
   else
      x_retnint( ctx, -x_parnint( ctx, 1 ) );
}

/* Expand(): insert characters between all characters of a string */
void x_textExpand( X_CALL_CTX *ctx )
{
   /* The second argument may already be the character: Expand( "123", "." ) */
   int64_t count = IIF( X_ISNUM( ctx, 2 ), x_parnint( ctx, 2 ), 1 );
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t chars = x_utf8Length( text, length );
   size_t total, i, next, j = 0;
   uint32_t codepoint;
   X_UCHAR c;
   char *result;

   /* The characters are UTF-8 characters, and c may be any of them */
   x_ucharArg( ctx, IIF( X_ISCHAR( ctx, 2 ), 2, 3 ), &c );
   if( chars < 2 || count < 1 )
   {
      x_retclen( ctx, text, length );
      return;
   }

   total = length + ( chars - 1 ) * ( size_t )count * c.size;
   result = ( char * )x_xgrab( total + 1 );
   for( i = 0; i < length; i = next )
   {
      next = i;
      x_utf8Decode( text, length, &next, &codepoint );
      memcpy( result + j, text + i, next - i );
      j += next - i;
      if( next < length )
         j = ( size_t )( x_ucharFill( result + j, &c, ( size_t )count ) - result );
   }

   result[total] = '\0';
   x_retclen_buffer( ctx, result, total );
}

/* JustLeft(): justify the characters of a string to the left */
void x_textJustLeft( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   X_UCHAR c;
   size_t moved;
   char *result = ( char * )x_xgrab( length + 1 );

   /* The run of c at the beginning moves to the end; c may be any UTF-8 character */
   x_ucharArg( ctx, 2, &c );
   moved = x_ucharRun( text, length, &c, 0 ) * c.size;
   memcpy( result, text + moved, length - moved );
   memcpy( result + length - moved, text, moved );
   result[length] = '\0';
   x_retclen_buffer( ctx, result, length );
}

/* JustRight(): justify the characters of a string to the right */
void x_textJustRight( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   X_UCHAR c;
   size_t moved;
   char *result = ( char * )x_xgrab( length + 1 );

   /* The run of c at the end moves to the beginning; c may be any UTF-8 character */
   x_ucharArg( ctx, 2, &c );
   moved = x_ucharRun( text, length, &c, 1 ) * c.size;
   memcpy( result, text + length - moved, moved );
   memcpy( result + moved, text, length - moved );
   result[length] = '\0';
   x_retclen_buffer( ctx, result, length );
}

/* NumAt(): count multiple occurrences of a substring within a string */
void x_textNumAt( X_CALL_CTX *ctx )
{
   const char *search = x_parc( ctx, 1 );
   size_t searchLength = x_parclen( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   size_t textLength = x_parclen( ctx, 2 );
   int64_t ignored = x_parnintdef( ctx, 3, 0 );
   size_t offset = ( size_t )IIF( ignored > 0, ignored, 0 );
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

   x_retnint( ctx, count );
}

/* PadLeft(): pad a character string on the left */
void x_textPadLeft( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t chars = x_utf8Length( text, length );
   int64_t width = x_parnint( ctx, 2 );
   X_UCHAR c;
   size_t skip;

   x_ucharArg( ctx, 3, &c );

   /* nLength counts characters: a shorter one keeps the last characters, a negative one gives "" */
   if( width > 0 && ( size_t )width < chars )
   {
      skip = x_utf8Offset( text, length, chars - ( size_t )width );
      x_retclen( ctx, text + skip, length - skip );
      return;
   }

   x_utf8Pad( ctx, text, length, width, c.bytes, c.size, 1, 0, "PADLEFT" );
}

/* StrDiff(): calculate the similarity of two strings */
void x_textStrDiff( X_CALL_CTX *ctx )
{
   const char *text1 = x_parc( ctx, 1 );
   const char *text2 = x_parc( ctx, 2 );
   size_t length1 = x_parclen( ctx, 1 );
   size_t length2 = x_parclen( ctx, 2 );
   int64_t replace = x_parnintdef( ctx, 3, 3 );
   int64_t remove = x_parnintdef( ctx, 4, 6 );
   int64_t insert = x_parnintdef( ctx, 5, 1 );
   int64_t *before = ( int64_t * )x_xgrabArray( length2 + 1, sizeof( int64_t ) );
   int64_t *current = ( int64_t * )x_xgrabArray( length2 + 1, sizeof( int64_t ) );
   size_t i, j;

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

   x_retnint( ctx, before[length2] );
   x_xfree( before );
   x_xfree( current );
}

/* StrSwap(): exchange characters between two strings */
void x_textStrSwap( X_CALL_CTX *ctx )
{
   size_t length1 = x_parclen( ctx, 1 );
   size_t length2 = x_parclen( ctx, 2 );
   size_t common = IIF( length1 < length2, length1, length2 );
   char *text1 = ( char * )x_xmemdup( x_parc( ctx, 1 ), length1 + 1 );
   char *text2 = ( char * )x_xmemdup( x_parc( ctx, 2 ), length2 + 1 );
   size_t i;

   /* Only the arguments passed by reference change */
   for( i = 0; i < common; ++i )
   {
      char c = text1[i];

      text1[i] = text2[i];
      text2[i] = c;
   }

   x_storclen( ctx, text1, length1, 1 );
   x_storclen( ctx, text2, length2, 2 );
   x_xfree( text1 );
   x_xfree( text2 );
   x_retc( ctx, "" );
}

/* TabExpand(): replace a tab with a specified number of another character */
void x_textTabExpand( X_CALL_CTX *ctx )
{
   /* The second argument may already be the fill character: TabExpand( cText, "+" ) */
   size_t width = ( size_t )IIF( X_ISNUM( ctx, 2 ), x_parnint( ctx, 2 ), 8 );
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   size_t total = 0, column = 0, i, next, j = 0;
   uint32_t codepoint;
   X_UCHAR c;
   char *result;

   /* The columns count characters; the fill character may be any UTF-8 character */
   x_ucharArg( ctx, IIF( X_ISCHAR( ctx, 2 ), 2, 3 ), &c );
   for( i = 0; i < length; i = next )
   {
      size_t step = IIF( text[i] == '\t', width - column % width, 1 );

      next = i;
      x_utf8Decode( text, length, &next, &codepoint );
      total += IIF( text[i] == '\t', step * c.size, next - i );
      column = IIF( text[i] == '\r' || text[i] == '\n', 0, column + step );
   }

   result = ( char * )x_xgrab( total + 1 );
   column = 0;
   for( i = 0; i < length; i = next )
   {
      next = i;
      x_utf8Decode( text, length, &next, &codepoint );
      if( text[i] == '\t' )
      {
         size_t step = width - column % width;

         x_ucharFill( result + j, &c, step );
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
   x_retclen_buffer( ctx, result, total );
}

/* TabPack(): insert a Tab (Chr(9)) for multiple occurrences of a character */
void x_textTabPack( X_CALL_CTX *ctx )
{
   /* The second argument may already be the packed character: TabPack( cText, "*" ) */
   size_t width = ( size_t )IIF( X_ISNUM( ctx, 2 ), x_parnint( ctx, 2 ), 8 );
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   char *result = ( char * )x_xgrab( length + 1 );
   size_t run = 0, column = 0, i = 0, next, j = 0;
   uint32_t codepoint;
   X_UCHAR c;

   /* The columns count characters and c may be any UTF-8 character; at least two c that end at a tab position
      become one tab */
   x_ucharArg( ctx, IIF( X_ISCHAR( ctx, 2 ), 2, 3 ), &c );
   while( i < length )
   {
      if( x_ucharAt( text, length, i, &c ) )
      {
         i += c.size;
         ++run;
         if( ++column % width == 0 )
         {
            if( run >= 2 )
               result[j++] = '\t';
            else
               j = ( size_t )( x_ucharFill( result + j, &c, 1 ) - result );

            run = 0;
         }
         continue;
      }

      j = ( size_t )( x_ucharFill( result + j, &c, run ) - result );
      run = 0;
      next = i;
      x_utf8Decode( text, length, &next, &codepoint );
      memcpy( result + j, text + i, next - i );
      j += next - i;
      if( text[i] == '\t' )
         column += width - column % width;
      else
         column = IIF( text[i] == '\r' || text[i] == '\n', 0, column + 1 );

      i = next;
   }

   j = ( size_t )( x_ucharFill( result + j, &c, run ) - result );
   result[j] = '\0';
   x_retclen_buffer( ctx, result, j );
}

/* AtToken(): return the position of the n-th token in a string */
void x_tokenAtToken( X_CALL_CTX *ctx )
{
   /* A number as the second argument is already nCount: AtToken( cString, 4 ) */
   int64_t wanted = x_parnintdef( ctx, IIF( X_ISNUM( ctx, 2 ), 2, 3 ), 0 );
   unsigned char isDelimiter[256];
   size_t count;
   X_TOKEN_SPAN *tokens;

   x_tokenDelimiters( IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), NULL ), x_parclen( ctx, 2 ), isDelimiter );
   tokens = x_tokenList( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), isDelimiter, 0, &count );
   /* nCount 0 or missing asks for the last token */
   if( wanted == 0 )
      wanted = ( int64_t )count;

   x_retnint( ctx, IIF( wanted >= 1 && ( size_t )wanted <= count, ( int64_t )tokens[wanted - 1].start + 1, 0 ) );
   x_xfree( tokens );
}

/* RestToken(): restore the global environment of the incremental tokenizer */
void x_tokenRestToken( X_CALL_CTX *ctx )
{
   /* A string that SaveToken() did not return clears the environment */
   if( x_tokenEnvValid( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) )
      x_tokenEnvSetGlobal( ( char * )x_xmemdup( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ), x_parclen( ctx, 1 ) );
   else
      x_tokenEnvSetGlobal( NULL, 0 );

   x_retc( ctx, "" );
}

/* Token(): retrieve the n-th token from a string */
void x_tokenToken( X_CALL_CTX *ctx )
{
   /* A number as the second argument is already nTokenPos: Token( cString, 1 ) */
   int shift = IIF( X_ISNUM( ctx, 2 ), 1, 0 );
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t wanted = x_parnintdef( ctx, 3 - shift, 0 );
   unsigned char isDelimiter[256];
   const char *separator;
   size_t count, separatorLength;
   X_TOKEN_SPAN *tokens;

   x_tokenDelimiters( IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), NULL ), x_parclen( ctx, 2 ), isDelimiter );
   tokens = x_tokenList( text, length, isDelimiter, ( size_t )x_parnintdef( ctx, 4 - shift, 0 ), &count );
   /* nTokenPos 0 or missing asks for the last token */
   if( wanted == 0 )
      wanted = ( int64_t )count;

   if( wanted >= 1 && ( size_t )wanted <= count )
   {
      x_tokenSepFind( text, length, isDelimiter, &tokens[wanted - 1] );
      x_retclen( ctx, text + tokens[wanted - 1].start, tokens[wanted - 1].length );
   }
   else
   {
      x_tokenSepFind( text, length, isDelimiter, NULL );
      x_retc( ctx, "" );
   }

   separatorLength = x_tokenSep( 0, &separator );
   x_storclen( ctx, separator, separatorLength, 5 - shift );
   separatorLength = x_tokenSep( 1, &separator );
   x_storclen( ctx, separator, separatorLength, 6 - shift );
   x_xfree( tokens );
}

/* TokenAt(): return the start and end position of a token */
void x_tokenTokenAt( X_CALL_CTX *ctx )
{
   size_t length, start, tokenLength;
   int owned;
   char *env = x_tokenEnvLoad( ctx, 3, &length, &owned );
   int64_t index;

   if( env == NULL )
   {
      x_retni( ctx, 0 );
      return;
   }

   /* The token last returned by TokenNext(), or token nCount; lNextDelimiter asks for the position after it */
   index = IIF( X_ISNUM( ctx, 2 ), x_parnint( ctx, 2 ) - 1, ( int64_t )x_tokenEnvNext( env ) - 1 );
   if( index >= 0 && x_tokenEnvToken( env, ( uint64_t )index, &start, &tokenLength ) != NULL )
      x_retnint( ctx, ( int64_t )( start + 1 + IIF( x_parl( ctx, 1 ), tokenLength, 0 ) ) );
   else
      x_retni( ctx, 0 );

   x_tokenEnvRelease( env, owned );
}

/* TokenEnd(): test if tokens can still be found with TokenNext() */
void x_tokenTokenEnd( X_CALL_CTX *ctx )
{
   size_t length;
   int owned;
   char *env = x_tokenEnvLoad( ctx, 1, &length, &owned );

   x_retl( ctx, env == NULL || x_tokenEnvNext( env ) >= x_tokenEnvCount( env ) );
   x_tokenEnvRelease( env, owned );
}

/* TokenInit(): initialize the environment for the incremental tokenizer */
void x_tokenTokenInit( X_CALL_CTX *ctx )
{
   unsigned char isDelimiter[256];
   size_t skip = ( size_t )x_parnintdef( ctx, 3, 0 );
   size_t length;
   int owned;
   char *env;

   /* Without cString TokenNext() starts again from the first token */
   if( !X_ISCHAR( ctx, 1 ) )
   {
      env = x_tokenEnvLoad( ctx, 4, &length, &owned );
      if( env == NULL )
      {
         x_retl( ctx, 0 );
         return;
      }

      x_tokenEnvSetNext( env, 0 );
      x_tokenEnvSave( ctx, 4, env, length, owned );
      x_retl( ctx, 1 );
      return;
   }

   /* The tokens are found once here; cString itself does not change */
   x_tokenDelimiters( IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), NULL ), x_parclen( ctx, 2 ), isDelimiter );
   env = x_tokenEnvBuild( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), isDelimiter, skip, &length );

   /* With @cTokenEnv the environment goes there, else it becomes the global one */
   if( X_ISBYREF( ctx, 4 ) )
   {
      x_storclen( ctx, env, length, 4 );
      x_xfree( env );
   }
   else
      x_tokenEnvSetGlobal( env, length );

   x_retl( ctx, 1 );
}

/* TokenLower(): change the first character of tokens to lower case */
void x_tokenTokenLower( X_CALL_CTX *ctx )
{
   /* A number as the second argument is already nTokenPos; without nTokenPos all tokens change */
   int shift = IIF( X_ISNUM( ctx, 2 ), 1, 0 );
   size_t length = x_parclen( ctx, 1 );
   char *result = ( char * )x_xmemdup( x_parc( ctx, 1 ), length + 1 );
   unsigned char isDelimiter[256];
   size_t skip = ( size_t )x_parnintdef( ctx, 4 - shift, 0 );
   int64_t count = x_parnintdef( ctx, 3 - shift, INT64_MAX );

   x_tokenDelimiters( IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), NULL ), x_parclen( ctx, 2 ), isDelimiter );
   x_tokenCase( result, length, isDelimiter, skip, count, 0 );
   x_storclen( ctx, result, length, 1 );
   x_retclen_buffer( ctx, result, length );
}

/* TokenNext(): retrieve the next token from a string */
void x_tokenTokenNext( X_CALL_CTX *ctx )
{
   size_t length, start, tokenLength;
   int owned;
   char *env = x_tokenEnvLoad( ctx, 3, &length, &owned );
   uint64_t index;
   const char *token;

   if( env == NULL )
   {
      x_retc( ctx, "" );
      return;
   }

   /* The next token, or token nTokenPos; the text comes from the copy that TokenInit() made */
   if( X_ISNUM( ctx, 2 ) )
      index = IIF( x_parnint( ctx, 2 ) < 1, x_tokenEnvCount( env ), ( uint64_t )x_parnint( ctx, 2 ) - 1 );
   else
      index = x_tokenEnvNext( env );

   token = x_tokenEnvToken( env, index, &start, &tokenLength );
   if( token != NULL )
   {
      x_retclen( ctx, token, tokenLength );
      x_tokenEnvSetNext( env, index + 1 );
   }
   else
   {
      x_retc( ctx, "" );
      x_tokenEnvSetNext( env, x_tokenEnvCount( env ) );
   }

   x_tokenEnvSave( ctx, 3, env, length, owned );
}

/* TokenUpper(): change the first character of tokens to upper case */
void x_tokenTokenUpper( X_CALL_CTX *ctx )
{
   /* A number as the second argument is already nTokenPos; without nTokenPos all tokens change */
   int shift = IIF( X_ISNUM( ctx, 2 ), 1, 0 );
   size_t length = x_parclen( ctx, 1 );
   char *result = ( char * )x_xmemdup( x_parc( ctx, 1 ), length + 1 );
   unsigned char isDelimiter[256];
   size_t skip = ( size_t )x_parnintdef( ctx, 4 - shift, 0 );
   int64_t count = x_parnintdef( ctx, 3 - shift, INT64_MAX );

   x_tokenDelimiters( IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), NULL ), x_parclen( ctx, 2 ), isDelimiter );
   x_tokenCase( result, length, isDelimiter, skip, count, 1 );
   x_storclen( ctx, result, length, 1 );
   x_retclen_buffer( ctx, result, length );
}
