/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CT
 * File......: ct-api.c
 *
 */

#include "classes.h"
#include "gtinfo.h"
#include "internal-ct.h"
#include "platform.h"
#include "terminal.h"

#include "xdev/fileio.ch"
#include "xdev/inkey.ch"

#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------------------------------------------------------------------------------------------
   CT API
   --------------------------------------------------------------------------------------------- */

// Calculate the arc cosine in radians
// ACos( nValue ) --> nRadians
X_FUNC( ACOS )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ACOS" );

   x_mathRetnd( ctx, acos( x_parnd( ctx, 1 ) ), "ACOS" );
}

// Add a numeric value to a byte in a string, optionally carrying through earlier bytes
// AddASCII( cString, nValue, [nPosition], [lCarry] ) --> cString
X_FUNC( ADDASCII )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ADDASCII" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "ADDASCII" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "ADDASCII" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "ADDASCII" );

   x_textAddASCII( ctx );
}

// Shift a date by a number of calendar months
// AddMonth( [dDate,] nMonths ) --> dDate
X_FUNC( ADDMONTH )
{
   /* AddMonth( nMonths ) or AddMonth( dDate, nMonths ) */
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ), "ADDMONTH" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) || X_ISNUM( ctx, 2 ), "ADDMONTH" );

   x_dateAddMonth( ctx );
}

// Return the portion of a string after the nth occurrence of a substring
// AfterAtNum( cSearch, cString, [nOccurrence], [nIgnore] ) --> cRest
X_FUNC( AFTERATNUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "AFTERATNUM" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "AFTERATNUM" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "AFTERATNUM" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "AFTERATNUM" );

   x_textAfterAtNum( ctx );
}

// Return the sum of all byte values in a string
// ASCIISum( cString ) --> nSum
X_FUNC( ASCIISUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ASCIISUM" );

   x_textASCIISum( ctx );
}

// Return the byte value at a position in a string
// AscPos( cString, [nPosition] ) --> nCode
X_FUNC( ASCPOS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ASCPOS" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "ASCPOS" );

   size_t length = x_parclen( ctx, 1 );
   int64_t position = x_parnintdef( ctx, 2, ( int64_t )length );

   if( position >= 1 && ( uint64_t )position <= length )
      x_retni( ctx, ( unsigned char )x_parc( ctx, 1 )[position - 1] );
   else
      x_retni( ctx, 0 );
}

// Calculate the arc sine in radians
// ASin( nValue ) --> nRadians
X_FUNC( ASIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ASIN" );

   x_mathRetnd( ctx, asin( x_parnd( ctx, 1 ) ), "ASIN" );
}

// Justify a character sequence within a string
// AtAdjust( cSearch, cString, nEndPos, [nCount], [nSkipChars], [xInsChar] ) --> cJustified
X_FUNC( ATADJUST )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && X_ISNUM( ctx, 3 ), "ATADJUST" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "ATADJUST" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "ATADJUST" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISCHAR( ctx, 6 ) || X_ISNUM( ctx, 6 ), "ATADJUST" );
   X_ARGCHECK_OPT( ctx, 6, !X_ISNUM( ctx, 6 ) || x_parnint( ctx, 6 ) >= 0, "ATADJUST" );
   X_ARGCHECK_OPT( ctx, 6, !X_ISNUM( ctx, 6 ) || x_parnint( ctx, 6 ) <= 255, "ATADJUST" );

   x_atAdjust( ctx );
}

// Calculate the arc tangent in radians
// ATan( nValue ) --> nRadians
X_FUNC( ATAN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ATAN" );

   x_mathRetnd( ctx, atan( x_parnd( ctx, 1 ) ), "ATAN" );
}

// Calculate the arc tangent from Cartesian coordinates
// Atn2( nY, nX ) --> nRadians
X_FUNC( ATN2 )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ), "ATN2" );

   x_mathRetnd( ctx, atan2( x_parnd( ctx, 1 ), x_parnd( ctx, 2 ) ), "ATN2" );
}

// Search multiple occurrences of a substring within a string
// AtNum( cSearch, cString, [nCount], [nSkipChars] ) --> nPos
X_FUNC( ATNUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "ATNUM" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "ATNUM" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "ATNUM" );

   const char *text = x_parc( ctx, 2 );
   size_t textLength = x_parclen( ctx, 2 );
   int64_t occurrence = x_parnintdef( ctx, 3, 0 );
   int64_t ignored = x_parnintdef( ctx, 4, 0 );
   size_t found = x_atNumFind( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), text, textLength, occurrence, ignored );

   x_retnint( ctx, IIF( found == SIZE_MAX, 0, ( int64_t )found + 1 ) );
}

// Search and replace a substring within a string
// AtRepl( cSearch, cString, cReplace, [nCount], [lOneOnly] ) --> cResult
X_FUNC( ATREPL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && X_ISCHAR( ctx, 3 ), "ATREPL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "ATREPL" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "ATREPL" );

   x_atReplace( ctx );
}

// Return the position of the n-th token in a string
// AtToken( cString, [cDelimiter], [nCount] ) --> nPos
X_FUNC( ATTOKEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ATTOKEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "ATTOKEN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "ATTOKEN" );

   x_tokenAtToken( ctx );
}

// Extract the part of a string before the last occurrence of a search string
// BeforAtNum( cSearch, cString, [nCount], [nSkipChars] ) --> cResult
X_FUNC( BEFORATNUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "BEFORATNUM" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "BEFORATNUM" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "BEFORATNUM" );

   const char *text = x_parc( ctx, 2 );

   int64_t occurrence = x_parnintdef( ctx, 3, 0 );
   int64_t ignored = x_parnintdef( ctx, 4, 0 );
   size_t found = x_atNumFind( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), text, x_parclen( ctx, 2 ), occurrence, ignored );

   if( found == SIZE_MAX )
      x_retc_null( ctx );
   else
      x_retclen( ctx, text, found );
}

// Translate bits of an integer to a character string; the last character of cBitPattern stands for bit 0
// BitToC( nInteger, cBitPattern, [lSpaces] ) --> cResult
X_FUNC( BITTOC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ) <= 64, "BITTOC" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "BITTOC" );

   x_mathBitToC( ctx );
}

// Return an empty value for the data types A, C, D, L, M and N
// Blank( xValue, [lSpaces] ) --> xEmptyValue
X_FUNC( BLANK )
{
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "BLANK" );

   x_textBlank( ctx );
}

// Return the date of the first day of a month
// BoM( [dDate] ) --> dFirstDayOfMonth
X_FUNC( BOM )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "BOM" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retdl( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retdl( ctx, x_dateEncode( year, month, 1 ) );
}

// Return the date of the first day of a quarter
// BoQ( [dDate] ) --> dFirstDayOfQuarter
X_FUNC( BOQ )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "BOQ" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retdl( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retdl( ctx, x_dateEncode( year, ( month - 1 ) / 3 * 3 + 1, 1 ) );
}

// Return the date of the first day of a year
// BoY( [dDate] ) --> dFirstDayOfYear
X_FUNC( BOY )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "BOY" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retdl( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retdl( ctx, x_dateEncode( year, 1, 1 ) );
}

// Round a number toward positive infinity
// Ceiling( nValue ) --> nInteger
X_FUNC( CEILING )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "CEILING" );

   x_mathRetnd( ctx, ceil( x_parnd( ctx, 1 ) ), "CEILING" );
}

// Convert degrees Fahrenheit to Celsius
// Celsius( nFahrenheit ) --> nCelsius
X_FUNC( CELSIUS )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "CELSIUS" );

   x_mathRetnd( ctx, ( x_parnd( ctx, 1 ) - 32.0 ) * 5.0 / 9.0, "CELSIUS" );
}

// Return a string for centered display
// Center( cString, [nLength], [cPadChar], [lBothSides] ) --> cCenteredString
X_FUNC( CENTER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CENTER" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "CENTER" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISLOG( ctx, 3 ), "CENTER" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "CENTER" );

   x_textCenter( ctx );
}

// Create a string from the sum of ASCII codes of two strings
// CharAdd( cString1, cString2 ) --> cResult
X_FUNC( CHARADD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARADD" );

   x_charCombine( ctx, '+' );
}

// Combine the characters of two strings with a binary AND
// CharAND( cString1, cString2 ) --> cResult
X_FUNC( CHARAND )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARAND" );

   x_charCombine( ctx, '&' );
}

// Extract the characters at even positions from a string
// CharEven( cString ) --> cResult
X_FUNC( CHAREVEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHAREVEN" );

   /* The positions count UTF-8 characters */
   size_t length, count = 0, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );

   for( i = 1; i < length; i += 2 )
      codes[count++] = codes[i];

   x_ucodesReturn( ctx, codes, count );
}

// Create a histogram of the characters in a string
// CharHist( [cString] ) --> aHistogram
X_FUNC( CHARHIST )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "CHARHIST" );

   x_textCharHist( ctx );
}

// Remove duplicate characters from a string
// CharList( cString ) --> cResult
X_FUNC( CHARLIST )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARLIST" );

   x_textCharList( ctx );
}

// Reverse the order of the characters in a string
// CharMirr( cString, [lNoSpaces] ) --> cResult
X_FUNC( CHARMIRR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARMIRR" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "CHARMIRR" );

   x_textCharMirr( ctx );
}

// Merge the characters of two strings
// CharMix( cString1, cString2 ) --> cResult
X_FUNC( CHARMIX )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARMIX" );

   x_textCharMix( ctx );
}

// Return a string of all characters not included in a string
// CharNoList( [cString] ) --> cNotInString
X_FUNC( CHARNOLIST )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "CHARNOLIST" );

   x_textCharNoList( ctx );
}

// Invert the bits of the characters in a string with a binary NOT
// CharNOT( cString ) --> cResult
X_FUNC( CHARNOT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARNOT" );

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

// Extract the characters at odd positions from a string
// CharOdd( cString ) --> cResult
X_FUNC( CHARODD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARODD" );

   /* The positions count UTF-8 characters */
   size_t length, count = 0, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );

   for( i = 0; i < length; i += 2 )
      codes[count++] = codes[i];

   x_ucodesReturn( ctx, codes, count );
}

// Remove duplicate adjacent characters from a string
// CharOne( [cDelete], cString ) --> cResult
X_FUNC( CHARONE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARONE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "CHARONE" );

   x_textCharOne( ctx );
}

// Remove all characters but the specified ones from a string
// CharOnly( cRemaining, cString ) --> cResult
X_FUNC( CHARONLY )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARONLY" );

   x_charFilter( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parc( ctx, 2 ), x_parclen( ctx, 2 ), 1 );
}

// Combine the characters of two strings with a binary OR
// CharOR( cString1, cString2 ) --> cResult
X_FUNC( CHAROR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHAROR" );

   x_charCombine( ctx, '|' );
}

// Compress a string
// CharPack( cString ) --> cCompressed
X_FUNC( CHARPACK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARPACK" );

   x_textCharPack( ctx );
}

// Test if two substrings in two strings have the same position
// CharRela( cSearch1, cString1, cSearch2, cString2 ) --> nPosition
X_FUNC( CHARRELA )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && X_ISCHAR( ctx, 3 ) && X_ISCHAR( ctx, 4 ), "CHARRELA" );

   x_textCharRela( ctx );
}

// Replace characters if two substrings in two strings have the same position
// CharRelRep( cSearch1, cString1, cSearch2, cString2, cReplace ) --> cResult
X_FUNC( CHARRELREP )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && X_ISCHAR( ctx, 3 ), "CHARRELREP" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 4 ) && X_ISCHAR( ctx, 5 ), "CHARRELREP" );

   x_textCharRelRep( ctx );
}

// Delete specified characters from a string
// CharRem( cDelete, cString ) --> cResult
X_FUNC( CHARREM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARREM" );

   x_charFilter( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parc( ctx, 2 ), x_parclen( ctx, 2 ), 0 );
}

// Replace a list of characters with a corresponding list
// CharRepl( cSearch, cString, cReplace, [lOnePass] ) --> cResult
X_FUNC( CHARREPL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && X_ISCHAR( ctx, 3 ), "CHARREPL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "CHARREPL" );

   x_textCharRepl( ctx );
}

// Rotate the bits of the characters in a string to the left
// CharRLL( cString, nShift ) --> cResult
X_FUNC( CHARRLL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "CHARRLL" );

   x_charBits( ctx, 1, 1 );
}

// Rotate the bits of the characters in a string to the right
// CharRLR( cString, nShift ) --> cResult
X_FUNC( CHARRLR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "CHARRLR" );

   x_charBits( ctx, 1, 0 );
}

// Shift the bits of the characters in a string to the left
// CharSHL( cString, nShift ) --> cResult
X_FUNC( CHARSHL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "CHARSHL" );

   x_charBits( ctx, 0, 1 );
}

// Shift the bits of the characters in a string to the right
// CharSHR( cString, nShift ) --> cResult
X_FUNC( CHARSHR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "CHARSHR" );

   x_charBits( ctx, 0, 0 );
}

// Remove duplicate characters from a string and sort the result
// CharSList( cString ) --> cSortedList
X_FUNC( CHARSLIST )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARSLIST" );

   x_textCharSList( ctx );
}

// Sort characters or character sequences within a string
// CharSort( cString, [nSeqLen], [nCompareLen], [nSkipChars], [nSkipSeq], [nSortLen], [lDescending] ) --> cResult
X_FUNC( CHARSORT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARSORT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "CHARSORT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "CHARSORT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "CHARSORT" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "CHARSORT" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISNUM( ctx, 6 ), "CHARSORT" );
   X_ARGCHECK_OPT( ctx, 7, X_ISNIL( ctx, 7 ) || X_ISLOG( ctx, 7 ), "CHARSORT" );

   x_textCharSort( ctx );
}

// Format a character string for block paragraphs
// CharSpread( cString, nLineLen, [xInsChar] ) --> cResult
X_FUNC( CHARSPREAD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "CHARSPREAD" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "CHARSPREAD" );

   x_textCharSpread( ctx );
}

// Create a string by subtracting the ASCII codes of two strings
// CharSub( cString1, cString2 ) --> cResult
X_FUNC( CHARSUB )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARSUB" );

   x_charCombine( ctx, '-' );
}

// Exchange adjacent characters in a string
// CharSwap( cString ) --> cResult
X_FUNC( CHARSWAP )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARSWAP" );

   /* The pairs are pairs of UTF-8 characters */
   size_t length, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );
   uint32_t swap;

   for( i = 0; i + 1 < length; i += 2 )
   {
      swap = codes[i];
      codes[i] = codes[i + 1];
      codes[i + 1] = swap;
   }

   x_ucodesReturn( ctx, codes, length );
}

// Uncompress a string compressed with CharPack()
// CharUnpack( cCompressed ) --> cUncompressed
X_FUNC( CHARUNPACK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHARUNPACK" );

   x_textCharUnpack( ctx );
}

// Replace characters in a screen area
// CharWin( [nTop], [nLeft], [nBottom], [nRight], [xNewChar], [xOldChar] ) --> cNull
X_FUNC( CHARWIN )
{
   X_GTCHECK( ctx, "CHARWIN" );

   x_screenCharWin( ctx );
}

// Combine the characters of two strings with a binary XOR
// CharXOR( cString1, cString2 ) --> cResult
X_FUNC( CHARXOR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "CHARXOR" );

   x_charCombine( ctx, '^' );
}

// Calculate the checksum of a string
// CheckSum( cString ) --> nCheckSum
X_FUNC( CHECKSUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CHECKSUM" );

   x_retnint( ctx, x_textCheckSum( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), 0 ) );
}

// Clear bits of a number; nBitPos 1 is the lowest bit, -1 for an invalid argument
// ClearBit( nLong | cHexLong, nBitPos1, [nBitPosN, ...] ) --> nNewValue
X_FUNC( CLEARBIT )
{
   x_numBit( ctx, 0 );
}

// Clear a row on the screen from a specified position
// ClearEol( [nRow], [nCol], [xColor], [xChar] ) --> cNull
X_FUNC( CLEAREOL )
{
   X_GTCHECK( ctx, "CLEAREOL" );

   x_screenClearEol( ctx );
}

// Clear a screen area gradually with an imploding effect
// ClearSlow( nDelay, [nTop], [nLeft], [nBottom], [nRight], [xChar] ) --> cNull
X_FUNC( CLEARSLOW )
{
   X_GTCHECK( ctx, "CLEARSLOW" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "CLEARSLOW" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "CLEARSLOW" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "CLEARSLOW" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "CLEARSLOW" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "CLEARSLOW" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISNUM( ctx, 6 ) || X_ISCHAR( ctx, 6 ), "CLEARSLOW" );

   x_screenClearSlow( ctx );
}

// Clear all or part of the screen
// ClearWin( [nTop], [nLeft], [nBottom], [nRight], [xColor], [xChar] ) --> cNull
X_FUNC( CLEARWIN )
{
   X_GTCHECK( ctx, "CLEARWIN" );

   x_screenClearWin( ctx );
}

// Clear the characters and colors in a row on the screen
// ClEol( [nRow], [nCol] ) --> cNull
X_FUNC( CLEOL )
{
   X_GTCHECK( ctx, "CLEOL" );

   unsigned short row, col;
   int top, left;

   x_gtGetPos( &row, &col );
   top = ( int )x_parnintdef( ctx, 1, row );
   left = ( int )x_parnintdef( ctx, 2, col );
   x_screenFill( top, left, top, x_gtMaxCol(), x_clearColor, x_clearChar );
   x_retc( ctx, "" );
}

// Clear the characters and colors in a screen area
// ClWin( [nTop], [nLeft], [nBottom], [nRight] ) --> cNull
X_FUNC( CLWIN )
{
   X_GTCHECK( ctx, "CLWIN" );

   unsigned short rect[4];

   x_screenRange( ctx, rect, 1, 1 );
   x_screenFill( rect[0], rect[1], rect[2], rect[3], x_clearColor, x_clearChar );
   x_retc( ctx, "" );
}

// Replace color attributes on the screen
// ColorRepl( [xNewColor], [xOldColor] ) --> cNull
X_FUNC( COLORREPL )
{
   X_GTCHECK( ctx, "COLORREPL" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "COLORREPL" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "COLORREPL" );

   x_screenColorRepl( ctx );
}

// Convert a color string to a numeric color attribute
// ColorToN( cColor ) --> nColorAttribute
X_FUNC( COLORTON )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "COLORTON" );

   int color = x_gtColorToN( x_parc( ctx, 1 ) );

   x_retni( ctx, IIF( color < 0, 0, color ) );
}

// Replace a color attribute in a screen area
// ColorWin( [nTop], [nLeft], [nBottom], [nRight], [xNewColor], [xOldColor] ) --> cNull
X_FUNC( COLORWIN )
{
   X_GTCHECK( ctx, "COLORWIN" );

   x_screenColorWin( ctx );
}

// Create the complement of a value of type C, D, L, M or N
// Complement( xValue ) --> xComplement
X_FUNC( COMPLEMENT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISLOG( ctx, 1 ) || X_ISDATE( ctx, 1 ), "COMPLEMENT" );

   x_textComplement( ctx );
}

// Calculate the cosine of an angle in radians
// Cos( nRadians ) --> nCosine
X_FUNC( COS )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "COS" );

   x_mathRetnd( ctx, cos( x_parnd( ctx, 1 ) ), "COS" );
}

// Calculate the hyperbolic cosine
// CosH( nValue ) --> nHyperbolicCosine
X_FUNC( COSH )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "COSH" );

   x_mathRetnd( ctx, cosh( x_parnd( ctx, 1 ) ), "COSH" );
}

// Calculate the cotangent
// Cot( nAngle ) --> nCotangent
X_FUNC( COT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "COT" );

   x_mathRetnd( ctx, 1.0 / tan( x_parnd( ctx, 1 ) ), "COT" );
}

// Count a specified character on the left side of a string
// CountLeft( cString, [xChar] ) --> nCount
X_FUNC( COUNTLEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "COUNTLEFT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "COUNTLEFT" );

   X_UCHAR c;

   /* The count is a count of characters; c may be any UTF-8 character */
   x_ucharArg( ctx, 2, &c );
   x_retnint( ctx, ( int64_t )x_ucharRun( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &c, 0 ) );
}

// Count a specified character on the right side of a string
// CountRight( cString, [xChar] ) --> nCount
X_FUNC( COUNTRIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "COUNTRIGHT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "COUNTRIGHT" );

   X_UCHAR c;

   /* The count is a count of characters; c may be any UTF-8 character */
   x_ucharArg( ctx, 2, &c );
   x_retnint( ctx, ( int64_t )x_ucharRun( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &c, 1 ) );
}

// Query or change the SET CENTURY setting
// CSetCent( [lNewMode] ) --> lOldMode
X_FUNC( CSETCENT )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "CSETCENT" );

   x_retl( ctx, x_setCentury( IIF( X_ISLOG( ctx, 1 ), x_parl( ctx, 1 ), -1 ) ) );
}

// Query or change the SET CURSOR setting
// CSetCurs( [lNewMode] ) --> lOldMode
X_FUNC( CSETCURS )
{
   X_GTCHECK( ctx, "CSETCURS" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "CSETCURS" );

   x_screenCSetCurs( ctx );
}

// Convert a character string to an integer based on a bit pattern
// CToBit( cString, cBitPattern ) --> nInteger
X_FUNC( CTOBIT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ) <= 64, "CTOBIT" );

   x_mathCToBit( ctx );
}

// Return the number of a week day from its name
// CToDoW( cDayName ) --> nDayOfWeek
X_FUNC( CTODOW )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CTODOW" );

   x_retni( ctx, x_dateNameNumber( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_dateCDOW, 7 ) );
}

// Convert an 8 byte string to a floating point number
// CToF( cFloat ) --> nNumber
X_FUNC( CTOF )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CTOF" );

   x_retnd( ctx, x_binFloat64( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Return the number of a month from its name
// CToMonth( cMonthName ) --> nMonth
X_FUNC( CTOMONTH )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CTOMONTH" );

   x_retni( ctx, x_dateNameNumber( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_dateCMonth, 12 ) );
}

// Convert a string of digits to an integer of the specified base
// CToN( cDigits, [nBase], [lNegative] ) --> nInteger
X_FUNC( CTON )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CTON" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "CTON" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "CTON" );

   x_mathCToN( ctx );
}

// Return the number of days in a month
// DaysInMonth( nMonth, [lLeapYear] ) --> nDaysInMonth
X_FUNC( DAYSINMONTH )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "DAYSINMONTH" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "DAYSINMONTH" );

   int64_t month = x_parnint( ctx, 1 );

   int leap = X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 );

   x_retni( ctx, IIF( month >= 1 && month <= 12, x_dateMonthDays( ( int )month, leap ), 0 ) );
}

// Return the number of days from the first of January to the beginning of a month
// DaysToMonth( nMonth, [lLeapYear] ) --> nDays
X_FUNC( DAYSTOMONTH )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "DAYSTOMONTH" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "DAYSTOMONTH" );

   x_dateDaysToMonth( ctx );
}

// Delete a file with error handling
// DeleteFile( cFileName ) --> nErrorCode
X_FUNC( DELETEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DELETEFILE" );

   x_fsDeleteFileCall( ctx );
}

// Return the current directory
// DirName( [cDrive] ) --> cDirectory
X_FUNC( DIRNAME )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "DIRNAME" );

   x_fsDirNameCall( ctx );
}

// Return the free storage space of a disk drive in bytes
// DiskFree( [cDrive] ) --> nFreeDiskSpace
X_FUNC( DISKFREE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "DISKFREE" );

   x_fsDiskFreeCall( ctx );
}

// Return the total storage space of a disk drive in bytes
// DiskTotal( [cDrive] ) --> nTotalBytes
X_FUNC( DISKTOTAL )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "DISKTOTAL" );

   x_fsDiskTotalCall( ctx );
}

// Format a date as "dd. Month yyyy"
// DMY( [dDate], [lPeriod] ) --> cDate
X_FUNC( DMY )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DMY" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "DMY" );

   x_dateDMY( ctx );
}

// Return the day number of a date in its year
// DoY( [dDate] ) --> nDayOfYear
X_FUNC( DOY )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "DOY" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retni( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retnint( ctx, julian - x_dateEncode( year, 1, 1 ) + 1 );
}

// Convert degrees to radians
// DToR( nDegrees ) --> nRadians
X_FUNC( DTOR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "DTOR" );

   x_mathRetnd( ctx, x_mathDegToRad( x_parnd( ctx, 1 ) ), "DTOR" );
}

// Select the enhanced color of SetColor()
// Enhanced( ) --> cNull
X_FUNC( ENHANCED )
{
   X_GTCHECK( ctx, "ENHANCED" );

   x_gtColorSelect( 1 );
   x_retc( ctx, "" );
}

// Return the date of the last day of a month
// EoM( [dDate] ) --> dLastDayOfMonth
X_FUNC( EOM )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "EOM" );

   x_dateEnd( ctx, 0 );
}

// Return the date of the last day of a quarter
// EoQ( [dDate] ) --> dEndOfQuarter
X_FUNC( EOQ )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "EOQ" );

   x_dateEnd( ctx, 1 );
}

// Return the date of the last day of a year
// EoY( [dDate] ) --> dLastDayOfYear
X_FUNC( EOY )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "EOY" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retdl( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retdl( ctx, x_dateEncode( year, 12, 31 ) );
}

// Return the executable file name of the application
// ExeName( ) --> cExeFileName
X_FUNC( EXENAME )
{
   x_fsExeNameCall( ctx );
}

// Insert characters between all characters of a string
// Expand( cString, [nCount], [xChar] ) --> cResult
X_FUNC( EXPAND )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "EXPAND" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "EXPAND" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "EXPAND" );

   x_textExpand( ctx );
}

// Calculate the exponent of a floating point number
// Exponent( nFloat ) --> nExponent
X_FUNC( EXPONENT )
{
   int exponent = 0;

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "EXPONENT" );

   /* A frexp() mantissa is from 0.5 to 1, an xBase one from 1 to 2 */
   if( x_parnd( ctx, 1 ) != 0.0 )
   {
      frexp( x_parnd( ctx, 1 ), &exponent );
      --exponent;
   }

   x_retni( ctx, exponent );
}

// Calculate the factorial of a number
// Fact( nInteger ) --> nFactorial
X_FUNC( FACT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FACT" );

   x_mathFact( ctx );
}

// Convert degrees Celsius to Fahrenheit
// Fahrenheit( nCelsius ) --> nFahrenheit
X_FUNC( FAHRENHEIT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FAHRENHEIT" );

   x_mathRetnd( ctx, x_parnd( ctx, 1 ) * 9.0 / 5.0 + 32.0, "FAHRENHEIT" );
}

// Append the contents of one file to another
// FileAppend( cSourceFile, cTargetFile ) --> nBytesAdded
X_FUNC( FILEAPPEND )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "FILEAPPEND" );

   x_fileAppendCall( ctx );
}

// Return the attributes of a file
// FileAttr( cFileName ) --> nAttributes
X_FUNC( FILEATTR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEATTR" );

   x_fileAttrCall( ctx );
}

// Copy a file, replacing the destination.
// FileCopy( cSource, cTarget ) --> nResult
X_FUNC( FILECOPY )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILECOPY" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILECOPY" );

   x_retni( ctx, IIF( x_fileCopy( x_parc( ctx, 1 ), x_parc( ctx, 2 ) ), 0, -1 ) );
}

// Return the date of a file
// FileDate( cFileName ) --> dDate
X_FUNC( FILEDATE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEDATE" );

   x_fileDateCall( ctx );
}

// Delete files specified by a file mask and file attributes
// FileDelete( cFileMask, [nAttributes] ) --> lDeleted
X_FUNC( FILEDELETE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEDELETE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "FILEDELETE" );

   /* .T. when at least one file was deleted; nAttributes adds the hidden (2) and system (4) files */
   x_retl( ctx, x_fsDeleteMask( x_parc( ctx, 1 ), ( int )x_parnintdef( ctx, 2, 0 ) ) > 0 );
}

// Move a file, replacing the destination.
// FileMove( cSource, cTarget ) --> nResult
X_FUNC( FILEMOVE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEMOVE" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILEMOVE" );

   x_retni( ctx, IIF( x_fileMove( x_parc( ctx, 1 ), x_parc( ctx, 2 ) ), 0, -1 ) );
}

// Set the file position and return the resulting offset.
// FileSeek( pHandle, nOffset, [nWhence := FS_SET] ) --> nPosition | -1
X_FUNC( FILESEEK )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILESEEK" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILESEEK" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FILESEEK" );

   x_retnint( ctx, x_fileSeek( x_paritem( ctx, 1 ), x_parnint( ctx, 2 ), x_parnidef( ctx, 3, FS_SET ) ) );
}

// Return the file size without changing its position.
// FileSize( pHandle | cFileName, [lUseDirEntry := .T.] ) --> nBytes | -1
X_FUNC( FILESIZE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILESIZE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "FILESIZE" );

   x_retnint( ctx, x_fileSize( x_paritem( ctx, 1 ), x_parldef( ctx, 2, 1 ) ) );
}

// Read a string from a file beginning at a specified offset
// FileStr( cFileName, [nBytes], [nStart], [lCtrl_Z] ) --> cString
X_FUNC( FILESTR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILESTR" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ) || X_ISLOG( ctx, 2 ), "FILESTR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FILESTR" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "FILESTR" );

   x_fileStrCall( ctx );
}

// Return the change time of a file
// FileTime( cFileName ) --> cFileTime
X_FUNC( FILETIME )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILETIME" );

   x_fileTimeCall( ctx );
}

// Test if a string contains a valid file name
// FileValid( cFileName, [nMaxName], [nMaxExtension], [lNoExtension], [lSpaces] ) --> lIsValid
X_FUNC( FILEVALID )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEVALID" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "FILEVALID" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FILEVALID" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "FILEVALID" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "FILEVALID" );

   int64_t maxName = x_parnintdef( ctx, 2, 0 );
   int64_t maxExt = x_parnintdef( ctx, 3, 0 );
   int noExt = x_parl( ctx, 4 );
   int spaces = x_parldef( ctx, 5, 1 );

   /* The rules of the system; nMaxName and nMaxExtension limit the lengths only when given, spaces are allowed */
   x_retl( ctx, x_fsNameValid( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), maxName, maxExt, noExt, spaces ) );
}

// Round a number toward negative infinity
// Floor( nValue ) --> nInteger
X_FUNC( FLOOR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FLOOR" );

   x_mathRetnd( ctx, floor( x_parnd( ctx, 1 ) ), "FLOOR" );
}

// Convert a floating point number to an 8 byte binary string
// FToC( nFloat ) --> cFloat
X_FUNC( FTOC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FTOC" );

   x_binRetFloat64( ctx, x_parnd( ctx, 1 ) );
}

// Calculate the future value of constant, periodic investments
// FV( nInvestment, nInterestRate, nPeriods ) --> nFutureValue
X_FUNC( FV )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ), "FV" );

   double payment = x_parnd( ctx, 1 ), rate = x_parnd( ctx, 2 ), periods = x_parnd( ctx, 3 );

   double value = IIF( rate == 0.0, payment * periods, payment * ( pow( 1.0 + rate, periods ) - 1.0 ) / rate );

   x_mathRetnd( ctx, value, "FV" );
}

// Return the default color attribute for clearing the screen
// GetClearA( ) --> nClearAttribute
X_FUNC( GETCLEARA )
{
   x_retni( ctx, x_clearColor );
}

// Return the default character for clearing the screen
// GetClearB( ) --> nClearCharacter
X_FUNC( GETCLEARB )
{
   x_retni( ctx, x_clearChar );
}

// Return the computing precision for trigonometric functions
// GetPrec( ) --> nDecimalPlaces
// To be checked whether GetPrec() stays; the precision could be handled by the compiler.
X_FUNC( GETPREC )
{
   x_retni( ctx, x_mathPrecision() );
}

// Return the largest FLOAT64 number
// Infinity() --> nLargestNumber
X_FUNC_ALIAS( INFINITY, XDEV_INFINITY )
{
   x_retnd( ctx, DBL_MAX );
}

// Convert an unsigned 16-bit or 32-bit integer to a signed one; 0 for an invalid argument
// IntNeg( nUnsigned | cHexUnsigned, [l32Bit] ) --> nSigned
X_FUNC( INTNEG )
{
   x_numSigned( ctx );
}

// Convert a signed 16-bit or 32-bit integer to an unsigned one; 0 for an invalid argument
// IntPos( nSigned | cHexSigned, [l32Bit] ) --> nUnsigned
X_FUNC( INTPOS )
{
   x_numUnsigned( ctx );
}

// Exchange the foreground and background color
// InvertAttr( xColor ) --> nInvertedAttribute
X_FUNC( INVERTATTR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "INVERTATTR" );

   x_retni( ctx, x_colorInvert( x_colorArg( ctx, 1, 0 ) ) );
}

// Exchange the foreground and background color on the screen
// InvertWin( [nTop], [nLeft], [nBottom], [nRight] ) --> cNull
X_FUNC( INVERTWIN )
{
   X_GTCHECK( ctx, "INVERTWIN" );

   x_screenInvertWin( ctx );
}

// Test a bit of a number; nBitPos 1 is the lowest bit, .F. for an invalid argument
// IsBit( nLong | cHexLong, [nBitPos] ) --> lSet
X_FUNC( ISBIT )
{
   x_numIsBit( ctx );
}

// Check if a Date value belongs to a leap year
// IsLeap( [dDate] ) --> lIsLeapYear
X_FUNC( ISLEAP )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "ISLEAP" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retl( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retl( ctx, x_dateIsLeap( year ) );
}

// Justify the characters of a string to the left
// JustLeft( cString, [xChar] ) --> cResult
X_FUNC( JUSTLEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "JUSTLEFT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "JUSTLEFT" );

   x_textJustLeft( ctx );
}

// Justify the characters of a string to the right
// JustRight( cString, [xChar] ) --> cResult
X_FUNC( JUSTRIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "JUSTRIGHT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "JUSTRIGHT" );

   x_textJustRight( ctx );
}

// Determine the state of special keys like Ctrl or Shift keys
// KbdStat( ) --> nKeyState
X_FUNC( KBDSTAT )
{
   X_GTCHECK( ctx, "KBDSTAT" );

   x_screenKbdStat( ctx );
}

// Query or change the status of the Caps lock key
// KSetCaps( [lNewMode] ) --> lOldMode
X_FUNC( KSETCAPS )
{
   X_GTCHECK( ctx, "KSETCAPS" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "KSETCAPS" );

   x_screenKSet( ctx, X_GTI_KBD_CAPSLOCK );
}

// Query or change the status of the Insert/Overwrite key
// KSetIns( [lNewMode] ) --> lOldMode
X_FUNC( KSETINS )
{
   X_GTCHECK( ctx, "KSETINS" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "KSETINS" );

   x_screenKSet( ctx, X_GTI_KBD_INSERT );
}

// Query or change the status of the Num lock key
// KSetNum( [lNewMode] ) --> lOldMode
X_FUNC( KSETNUM )
{
   X_GTCHECK( ctx, "KSETNUM" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "KSETNUM" );

   x_screenKSet( ctx, X_GTI_KBD_NUMLOCK );
}

// Query or change the status of the Scroll lock key
// KSetScroll( [lNewMode] ) --> lOldMode
X_FUNC( KSETSCROLL )
{
   X_GTCHECK( ctx, "KSETSCROLL" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "KSETSCROLL" );

   x_screenKSet( ctx, X_GTI_KBD_SCROLOCK );
}

// Return the number of days in a month
// LastDayOM( dDate | nMonth ) --> nDaysInMonth
X_FUNC( LASTDAYOM )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISNUM( ctx, 1 ), "LASTDAYOM" );

   x_dateLastDayOM( ctx );
}

// Calculate the base-10 logarithm
// Log10( nValue ) --> nLogarithm
X_FUNC( LOG10 )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "LOG10" );

   x_mathRetnd( ctx, log10( x_parnd( ctx, 1 ) ), "LOG10" );
}

// Convert a logical value to a character
// LToC( [lLogic] ) --> cChar
X_FUNC( LTOC )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "LTOC" );

   x_retc( ctx, IIF( x_parl( ctx, 1 ), "T", "F" ) );
}

// Convert a logical value to a numeric value
// LToN( [lLogic] ) --> nLogic
X_FUNC( LTON )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "LTON" );

   x_retni( ctx, IIF( x_parl( ctx, 1 ), 1, 0 ) );
}

// Calculate the mantissa of a floating point number
// Mantissa( nFloat ) --> nMantissa
X_FUNC( MANTISSA )
{
   int exponent;

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MANTISSA" );

   x_retnd( ctx, frexp( x_parnd( ctx, 1 ), &exponent ) * 2.0 );
}

// Return the longest line in an ASCII formatted character string
// MaxLine( cText ) --> nMaxLineLength
X_FUNC( MAXLINE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MAXLINE" );

   x_retnint( ctx, ( int64_t )x_textLines( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), 80, 1 ) );
}

// Format a date as "Month dd, yy"
// MDY( [dDate] ) --> cDate
X_FUNC( MDY )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "MDY" );

   x_dateMDY( ctx );
}

// Define a time delay in milliseconds
// MilliSec( nMilliSeconds ) --> cNull
X_FUNC( MILLISEC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MILLISEC" );

   x_sysSleep( x_parnd( ctx, 1 ) / 1000.0 );
   x_retc( ctx, "" );
}

// Convert an integer to a string of digits for a specified number base
// NToC( nInteger, [nBase], [nLength], [cPad] ) --> cString
X_FUNC( NTOC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "NTOC" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "NTOC" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || ( X_ISNUM( ctx, 3 ) && x_parnint( ctx, 3 ) >= 0 ), "NTOC" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISCHAR( ctx, 4 ), "NTOC" );

   x_mathNToC( ctx );
}

// Convert a numeric week day to its name
// NToCDoW( nDayOfWeek ) --> cDayName
X_FUNC( NTOCDOW )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "NTOCDOW" );

   int64_t number = x_parnint( ctx, 1 );

   x_retc( ctx, IIF( number >= 1 && number <= 7, x_dateCDOW( ( int )number ), "" ) );
}

// Convert a numeric month to its name
// NToCMonth( nMonth ) --> cMonthName
X_FUNC( NTOCMONTH )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "NTOCMONTH" );

   int64_t number = x_parnint( ctx, 1 );

   x_retc( ctx, IIF( number >= 1 && number <= 12, x_dateCMonth( ( int )number ), "" ) );
}

// Convert a numeric color attribute to a color string
// NToColor( nColor, [lAsChar] ) --> cColor
X_FUNC( NTOCOLOR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "NTOCOLOR" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "NTOCOLOR" );

   x_screenNToColor( ctx );
}

// Return a null string ("")
// Nul( [xValue] ) --> cNullString
X_FUNC( NUL )
{
   x_retc( ctx, "" );
}

// Join numbers with a bitwise AND; -1 for an invalid argument
// NumAnd( nWord1 | cHexWord1, nWord2 | cHexWord2, [nWordN | cHexWordN, ...] ) --> nWordAnd
X_FUNC( NUMAND )
{
   x_numLogic( ctx, '&' );
}

// Count multiple occurrences of a substring within a string
// NumAt( cSearch, cString, [nSkipChars] ) --> nCount
X_FUNC( NUMAT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "NUMAT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "NUMAT" );

   x_textNumAt( ctx );
}

// Install and/or increments an internal counter value
// NumCount( [nValue], [lIsStart] ) --> nCounter
X_FUNC( NUMCOUNT )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "NUMCOUNT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "NUMCOUNT" );

   x_mathCounter( ctx );
}

// Return the high byte of a 16-bit integer; -1 for an invalid argument
// NumHigh( nInteger | cHex ) --> nHighByte
X_FUNC( NUMHIGH )
{
   x_numByte( ctx, 1 );
}

// Return the number of lines in an ASCII formatted character string
// NumLine( cText, [nLineLength] ) --> nLineCount
X_FUNC( NUMLINE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "NUMLINE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) >= 1 ), "NUMLINE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parnd( ctx, 2 ) < 0x1p63, "NUMLINE" );

   size_t width = ( size_t )x_parnintdef( ctx, 2, 80 );

   x_retnint( ctx, ( int64_t )x_textLines( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, 0 ) );
}

// Return the low byte of a 16-bit integer; -1 for an invalid argument
// NumLow( nInteger | cHex ) --> nLowByte
X_FUNC( NUMLOW )
{
   x_numByte( ctx, 0 );
}

// Mirror 8 or 16 bits of a 16-bit integer; -1 for an invalid argument
// NumMirr( nInteger | cHex, [lEightBits] ) --> nInteger
X_FUNC( NUMMIRR )
{
   x_numMirror( ctx, 1, IIF( x_parl( ctx, 2 ), 8, 16 ), 0xFFFF );
}

// Return the 16-bit complement of a number; -1 for an invalid argument
// NumNot( nWord | cHexWord ) --> nNegatedWord
X_FUNC( NUMNOT )
{
   x_numNot( ctx );
}

// Join numbers with a bitwise OR; -1 for an invalid argument
// NumOr( nWord1 | cHexWord1, nWord2 | cHexWord2, [nWordN | cHexWordN, ...] ) --> nWordOr
X_FUNC( NUMOR )
{
   x_numLogic( ctx, '|' );
}

// Rotate the bits of a 16-bit value, or of its low byte, to the left; -1 for an invalid argument
// NumRol( nWord | cHexWord, nCount | cHexCount, [lLowByte] ) --> nWordRotated
X_FUNC( NUMROL )
{
   x_numRol( ctx );
}

// Return the number of tokens in a string
// NumToken( cString, [cDelimiter], [nSkipWidth] ) --> nCount
X_FUNC( NUMTOKEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "NUMTOKEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "NUMTOKEN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "NUMTOKEN" );

   /* A number as the second argument is already nSkipWidth: NumToken( cString, 1 ) */
   size_t skip = ( size_t )x_parnintdef( ctx, IIF( X_ISNUM( ctx, 2 ), 2, 3 ), 0 );
   unsigned char isDelimiter[256];

   x_tokenDelimiters( IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), NULL ), x_parclen( ctx, 2 ), isDelimiter );
   x_retnint( ctx, ( int64_t )x_tokenScan( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), isDelimiter, skip, NULL ) );
}

// Join numbers with a bitwise exclusive OR; -1 for an invalid argument
// NumXor( nWord1 | cHexWord1, nWord2 | cHexWord2 ) --> nWordXor
X_FUNC( NUMXOR )
{
   x_numLogic( ctx, '^' );
}

// Pad a character string on the left
// PadLeft( cString, nLength, [xChar] ) --> cResult
X_FUNC( PADLEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "PADLEFT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "PADLEFT" );

   x_textPadLeft( ctx );
}

// Pad a character string on the right
// PadRight( cString, nLength, [xChar] ) --> cResult
X_FUNC( PADRIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "PADRIGHT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "PADRIGHT" );

   X_UCHAR c;

   x_ucharArg( ctx, 3, &c );

   /* nLength counts characters: a shorter one keeps the first characters, a negative one gives "" */
   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnint( ctx, 2 ), c.bytes, c.size, 0, 1, "PADRIGHT" );
}

// Calculate a periodical payment for loans
// Payment( nLoan, nInterestRate, nPeriods ) --> nPayment
X_FUNC( PAYMENT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ), "PAYMENT" );

   double loan = x_parnd( ctx, 1 ), rate = x_parnd( ctx, 2 ), periods = x_parnd( ctx, 3 );

   double value = IIF( rate == 0.0, loan / periods, loan * rate / ( 1.0 - pow( 1.0 + rate, -periods ) ) );

   x_mathRetnd( ctx, value, "PAYMENT" );
}

// Calculate the duration for paying back a loan at fixed interest rate and payments
// Periods( nLoan, nPayBack, nInterestRate ) --> nDuration
X_FUNC( PERIODS )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ), "PERIODS" );

   x_mathPeriods( ctx );
}

// Return the mathematical constant pi
// Pi( ) --> nPi
X_FUNC( PI )
{
   x_retnd( ctx, X_MATH_PI );
}

// Return the position of the first alphabetic characters in a character string
// PosAlpha( cString, [lNoAlpha], [nSkipChars] ) --> nPos
X_FUNC( POSALPHA )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "POSALPHA" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "POSALPHA" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSALPHA" );

   int64_t ignored = x_parnintdef( ctx, 3, 0 );
   int negate = X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 );

   x_retnint( ctx, x_posFind( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), ignored, x_utf8IsAlpha, negate ) );
}

// Replace a single character at a specified position in a string
// PosChar( cString, xChar, [nPos] ) --> cResult
X_FUNC( POSCHAR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && ( X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ) ), "POSCHAR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSCHAR" );

   x_textPosChar( ctx );
}

// Delete character(s) at a specified position in a string
// PosDel( cString, [nPos], [nCount] ) --> cResult
X_FUNC( POSDEL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "POSDEL" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "POSDEL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSDEL" );

   x_textPosDel( ctx );
}

// Search the first position where two character strings differ
// PosDiff( cString1, cString2, [nSkipChars] ) --> nPos
X_FUNC( POSDIFF )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "POSDIFF" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSDIFF" );

   x_textPosDiff( ctx );
}

// Search the first position where two character strings are equal
// PosEqual( cString1, cString2, [nCompare], [nSkipChars] ) --> nPos
X_FUNC( POSEQUAL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "POSEQUAL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSEQUAL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "POSEQUAL" );

   x_textPosEqual( ctx );
}

// Insert character(s) at a specified position in a string
// PosIns( cString, cInsert, [nPos] ) --> cResult
X_FUNC( POSINS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "POSINS" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSINS" );

   x_textPosIns( ctx );
}

// Return the position of the first lower case letter in a character string
// PosLower( cString, [lNoLower], [nSkipChars] ) --> nPos
X_FUNC( POSLOWER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "POSLOWER" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "POSLOWER" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSLOWER" );

   int64_t ignored = x_parnintdef( ctx, 3, 0 );
   int negate = X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 );

   x_retnint( ctx, x_posFind( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), ignored, x_utf8IsLower, negate ) );
}

// Retrieve the position of the first character out of a range found in a string
// PosRange( cRangeStart, cRangeEnd, cString, [lNotInRange], [nSkipChars] ) --> nPos
X_FUNC( POSRANGE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ), "POSRANGE" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "POSRANGE" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 3 ), "POSRANGE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "POSRANGE" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "POSRANGE" );

   x_textPosRange( ctx );
}

// Replace characters in a string beginning at a specified position
// PosRepl( cString, cReplace, [nPos] ) --> cResult
X_FUNC( POSREPL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "POSREPL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSREPL" );

   x_textPosRepl( ctx );
}

// Return the position of the first upper case letter in a character string
// PosUpper( cString, [lNoUpper], [nSkipChars] ) --> nPos
X_FUNC( POSUPPER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "POSUPPER" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "POSUPPER" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "POSUPPER" );

   int64_t ignored = x_parnintdef( ctx, 3, 0 );
   int negate = X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 );

   x_retnint( ctx, x_posFind( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), ignored, x_utf8IsUpper, negate ) );
}

// Calculate the present value of future capital, based on periodic investments
// PV( nInvestment, nInterestRate, nPeriods ) --> nPresentValue
X_FUNC( PV )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ), "PV" );

   double payment = x_parnd( ctx, 1 ), rate = x_parnd( ctx, 2 ), periods = x_parnd( ctx, 3 );

   double value = IIF( rate == 0.0, payment * periods, payment * ( 1.0 - pow( 1.0 + rate, -periods ) ) / rate );

   x_mathRetnd( ctx, value, "PV" );
}

// Return the quarter a date belongs to
// Quarter( [dDate] ) --> nQuarter
X_FUNC( QUARTER )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "QUARTER" );

   long julian = x_dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      x_retni( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retni( ctx, ( month - 1 ) / 3 + 1 );
}

// Generate a random number between two boundaries
// Random( [nMaxLimit] ) --> nRandomNumber or Random( nMinLimit, nMaxLimit ) --> nRandomNumber
X_FUNC( RANDOM )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNUM( ctx, 1 ), "RANDOM" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNUM( ctx, 2 ), "RANDOM" );

   x_mathRandom( ctx );
}

// Delete character(s) within a specified range of characters
// RangeRem( xRangeStart, xRangeEnd, cString ) --> cResult
X_FUNC( RANGEREM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ), "RANGEREM" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "RANGEREM" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 3 ), "RANGEREM" );

   x_textRangeRem( ctx );
}

// Replace character(s) within a specified range of characters
// RangeRepl( xRangeStart, xRangeEnd, cString, cReplace ) --> cResult
X_FUNC( RANGEREPL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ), "RANGEREPL" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "RANGEREPL" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 3 ), "RANGEREPL" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 4 ) && x_parclen( ctx, 4 ) > 0, "RANGEREPL" );

   x_textRangeRepl( ctx );
}

// Calculate the interest rate for a loan
// Rate( nLoan, nPayment, nPeriods ) --> nInterestRate
X_FUNC( RATE )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ), "RATE" );

   x_retnd( ctx, x_mathRate( x_parnd( ctx, 1 ), x_parnd( ctx, 2 ), x_parnd( ctx, 3 ) ) );
}

// Delete a specified character from both sides of a string
// RemAll( cString, [xChar] ) --> cResult
X_FUNC( REMALL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "REMALL" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "REMALL" );

   x_charRemove( ctx, 1, 1 );
}

// Delete a specified character from the left side of a string
// RemLeft( cString, [xChar] ) --> cResult
X_FUNC( REMLEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "REMLEFT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "REMLEFT" );

   x_charRemove( ctx, 1, 0 );
}

// Delete a specified character from the right side of a string
// RemRight( cString, [xChar] ) --> cResult
X_FUNC( REMRIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "REMRIGHT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "REMRIGHT" );

   x_charRemove( ctx, 0, 1 );
}

// Replace a specified character on both sides of a string
// ReplAll( cString, xReplace, [xSearch] ) --> cResult
X_FUNC( REPLALL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && ( X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ) ), "REPLALL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "REPLALL" );

   x_charReplaceSides( ctx, 1, 1 );
}

// Replace a specified character on the left side of a string
// ReplLeft( cString, xReplace, [xSearch] ) --> cResult
X_FUNC( REPLLEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && ( X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ) ), "REPLLEFT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "REPLLEFT" );

   x_charReplaceSides( ctx, 1, 0 );
}

// Replace a specified character on the right side of a string
// ReplRight( cString, xReplace, [xSearch] ) --> cResult
X_FUNC( REPLRIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && ( X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ) ), "REPLRIGHT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "REPLRIGHT" );

   x_charReplaceSides( ctx, 0, 1 );
}

// Restore shape and position of the screen cursor
// RestCursor( nSaved ) --> cNull
X_FUNC( RESTCURSOR )
{
   X_GTCHECK( ctx, "RESTCURSOR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "RESTCURSOR" );

   x_screenRestCursor( ctx );
}

// Restore SetKey() settings and associated code blocks
// RestSetKey( aSavedSetKey ) --> lRestored
X_FUNC( RESTSETKEY )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "RESTSETKEY" );

   x_screenRestSetKey( ctx );
}

// Restore the global environment of the incremental tokenizer
// RestToken( cSavedTokenEnv ) --> cNullString
X_FUNC( RESTTOKEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "RESTTOKEN" );

   x_tokenRestToken( ctx );
}

// Convert radians to degrees
// RToD( nRadians ) --> nDegrees
X_FUNC( RTOD )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "RTOD" );

   x_mathRetnd( ctx, x_mathRadToDeg( x_parnd( ctx, 1 ) ), "RTOD" );
}

// Save the current cursor shape and position
// SaveCursor( ) --> nSaved
X_FUNC( SAVECURSOR )
{
   X_GTCHECK( ctx, "SAVECURSOR" );

   x_screenSaveCursor( ctx );
}

// Save SetKey() settings and associated code blocks
// SaveSetKey( ) --> aSavedSetKeys
X_FUNC( SAVESETKEY )
{
   x_screenSetKeySave( ctx, 0 );
}

// Save the global environment of the incremental tokenizer
// SaveToken( ) --> cGlobalTokenEnv
X_FUNC( SAVETOKEN )
{
   size_t length;
   const char *env = x_tokenEnvGlobal( &length );

   if( env != NULL )
      x_retclen( ctx, env, length );
   else
      x_retc( ctx, "" );
}

// Output a string vertically to the bottom of the screen
// SayDown( cString, [nDelay], [nRow], [nCol] ) --> cNull
X_FUNC( SAYDOWN )
{
   X_GTCHECK( ctx, "SAYDOWN" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SAYDOWN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SAYDOWN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "SAYDOWN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "SAYDOWN" );

   x_screenSayDown( ctx );
}

// Output a string on the screen using a "move in" effect
// SayMoveIn( cString [nDelay], [nRow], [nCol], [lRight] ) --> cNull
X_FUNC( SAYMOVEIN )
{
   X_GTCHECK( ctx, "SAYMOVEIN" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SAYMOVEIN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SAYMOVEIN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "SAYMOVEIN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "SAYMOVEIN" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "SAYMOVEIN" );

   x_screenSayMoveIn( ctx );
}

// Display a string on screen keeping existing color attributes
// SayScreen( cString, [nRow], [nCol] ) --> cNull
X_FUNC( SAYSCREEN )
{
   X_GTCHECK( ctx, "SAYSCREEN" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SAYSCREEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SAYSCREEN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "SAYSCREEN" );

   x_screenSayScreen( ctx );
}

// Output a string on the screen using a "spread" effect
// SaySpread( cString, [nMilliSecondsDelay], [nRow], [nCol] ) --> cNull
X_FUNC( SAYSPREAD )
{
   X_GTCHECK( ctx, "SAYSPREAD" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SAYSPREAD" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SAYSPREAD" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "SAYSPREAD" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "SAYSPREAD" );

   x_screenSaySpread( ctx );
}

// Return the numeric color attribute for a specified coordinate on the screen
// ScreenAttr( [nRow], [nCol] ) --> nAttribute
X_FUNC( SCREENATTR )
{
   X_GTCHECK( ctx, "SCREENATTR" );

   unsigned short row, col;
   int color = 0;
   uint8_t attr;
   uint16_t character;

   x_gtGetPos( &row, &col );
   x_gtGetCell( ( int )x_parnintdef( ctx, 1, row ), ( int )x_parnintdef( ctx, 2, col ), &color, &attr, &character );
   x_retni( ctx, color );
}

// Search strings on the screen and change their color
// ScreenMark( cSearch, xColor, lCase, [lAll], [cPre], [cPost] ) --> lFound
X_FUNC( SCREENMARK )
{
   X_GTCHECK( ctx, "SCREENMARK" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SCREENMARK" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "SCREENMARK" );
   X_ARGCHECK( ctx, X_ISLOG( ctx, 3 ), "SCREENMARK" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "SCREENMARK" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISCHAR( ctx, 5 ), "SCREENMARK" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISCHAR( ctx, 6 ), "SCREENMARK" );

   x_screenScreenMark( ctx );
}

// Convert numeric seconds into a time formatted character string
// SecToTime( [nSeconds], [lHundredth] ) --> cTime
X_FUNC( SECTOTIME )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "SECTOTIME" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "SECTOTIME" );

   x_timeSecToTime( ctx );
}

// Set bits of a number; nBitPos 1 is the lowest bit, -1 for an invalid argument
// SetBit( nLong | cHexLong, nBitPos1, [nBitPosN, ...] ) --> nNewValue
X_FUNC( SETBIT )
{
   x_numBit( ctx, 1 );
}

// Set the default color attribute for clearing the screen
// SetClearA( [xColor] ) --> cNull
X_FUNC( SETCLEARA )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "SETCLEARA" );

   x_clearColor = x_colorArg( ctx, 1, 7 );
   x_retc( ctx, "" );
}

// Set the default character attribute for clearing the screen
// SetClearB( [xChar] ) --> cNull
X_FUNC( SETCLEARB )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "SETCLEARB" );

   x_clearChar = x_cellChar( ctx, 1, ' ' );
   x_retc( ctx, "" );
}

// Change the system date from a Date value
// SetDate( dDate ) --> lSuccess
X_FUNC( SETDATE )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "SETDATE" );

   x_dateSetDate( ctx );
}

// Set file attributes
// SetFAttr( cFileName, [nAttributes] ) --> nErrorCode
X_FUNC( SETFATTR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SETFATTR" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SETFATTR" );

   x_fsSetFAttrCall( ctx );
}

// Set the last change date and time of a file
// SetFDaTi( cFileName, [dFileDate], [cFileTime] ) --> lSuccess
X_FUNC( SETFDATI )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SETFDATI" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISDATE( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "SETFDATI" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ), "SETFDATI" );

   x_fsSetFDaTiCall( ctx );
}

// Change the return value of function LastKey()
// SetLastKey( nKey ) --> cNullString
X_FUNC( SETLASTKEY )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETLASTKEY" );

   x_inkeySetLast( x_parni( ctx, 1 ) );
   x_retc( ctx, "" );
}

// Specify the computing precision for trigonometric functions
// SetPrec( nDecimalPlaces ) --> cNullString
// To be checked whether SetPrec() stays; the precision could be handled by the compiler.
X_FUNC( SETPREC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETPREC" );

   if( x_parnint( ctx, 1 ) >= 1 && x_parnint( ctx, 1 ) <= 16 )
      x_mathSetPrecision( ( int )x_parnint( ctx, 1 ) );

   x_retc( ctx, "" );
}

// Change the system time from a Time string
// SetTime( cTime ) --> lSuccess
X_FUNC( SETTIME )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SETTIME" );

   x_dateSetTime( ctx );
}

// Convert the sign of a number to a numeric value
// Sign( nNumber ) --> nSign
X_FUNC( SIGN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SIGN" );

   x_mathSign( ctx );
}

// Calculate the sine of an angle in radians
// Sin( nRadians ) --> nSine
X_FUNC( SIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SIN" );

   x_mathRetnd( ctx, sin( x_parnd( ctx, 1 ) ), "SIN" );
}

// Calculate the hyperbolic sine
// SinH( nValue ) --> nHyperbolicSine
X_FUNC( SINH )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SINH" );

   x_mathRetnd( ctx, sinh( x_parnd( ctx, 1 ) ), "SINH" );
}

// Select the standard color of SetColor()
// Standard( ) --> cNull
X_FUNC( STANDARD )
{
   X_GTCHECK( ctx, "STANDARD" );

   x_gtColorSelect( 0 );
   x_retc( ctx, "" );
}

// Calculate the similarity of two strings
// StrDiff( cString1, cString2, [nReplace], [nDelete], [nInsert] ) --> nSimilarity
X_FUNC( STRDIFF )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "STRDIFF" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "STRDIFF" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "STRDIFF" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "STRDIFF" );

   x_textStrDiff( ctx );
}

// Write a string to a file starting at a specified position
// StrFile( cString, cFileName, [lUseExisting], [nOffset], [lTruncate] ) --> nBytesWritten
X_FUNC( STRFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "STRFILE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "STRFILE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || ( X_ISNUM( ctx, 4 ) && x_parnint( ctx, 4 ) >= 0 ), "STRFILE" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "STRFILE" );

   x_fsStrFileCall( ctx );
}

// Exchange characters between two strings
// StrSwap( [@]cString1, [@]cString2 ) --> cNull
X_FUNC( STRSWAP )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "STRSWAP" );

   x_textStrSwap( ctx );
}

// Replace a tab with a specified number of another character
// TabExpand( cString, [nTabWidth], [xFillChar] ) --> cResultString
X_FUNC( TABEXPAND )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TABEXPAND" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TABEXPAND" );
   X_ARGCHECK_OPT( ctx, 2, !X_ISNUM( ctx, 2 ) || x_parnint( ctx, 2 ) >= 1, "TABEXPAND" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "TABEXPAND" );

   x_textTabExpand( ctx );
}

// Insert a Tab (Chr(9)) for multiple occurrences of a character
// TabPack( cString, [nTabWidth], [xFillChar] ) --> cResult
X_FUNC( TABPACK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TABPACK" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TABPACK" );
   X_ARGCHECK_OPT( ctx, 2, !X_ISNUM( ctx, 2 ) || x_parnint( ctx, 2 ) >= 1, "TABPACK" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ), "TABPACK" );

   x_textTabPack( ctx );
}

// Calculate the tangent of an angle in radians
// Tan( nRadians ) --> nTangent
X_FUNC( TAN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "TAN" );

   x_mathRetnd( ctx, tan( x_parnd( ctx, 1 ) ), "TAN" );
}

// Calculate the hyperbolic tangent
// TanH( nValue ) --> nHyperbolicTangent
X_FUNC( TANH )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "TANH" );

   x_mathRetnd( ctx, tanh( x_parnd( ctx, 1 ) ), "TANH" );
}

// Calculate the number of seconds since midnight
// TimeToSec( [cTime] ) --> nSeconds
X_FUNC( TIMETOSEC )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "TIMETOSEC" );

   if( X_ISCHAR( ctx, 1 ) )
   {
      double seconds = x_timeToSeconds( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) );

      x_retnd( ctx, IIF( seconds < 0, 0, seconds ) );
   }
   else
   {
      time_t now = time( NULL );
      struct tm *local = localtime( &now );

      x_retnd( ctx, local->tm_hour * 3600 + local->tm_min * 60 + local->tm_sec );
   }
}

// Check if a character string is a valid time string
// TimeValid( cTime ) --> lIsTimeString
X_FUNC( TIMEVALID )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TIMEVALID" );

   x_retl( ctx, x_timeToSeconds( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) >= 0 );
}

// Retrieve the n-th token from a string
// Token( cString, [cDelimiter], [nTokenPos], [nSkipWidth], [@cPreTokenSep], [@cPostTokenSep] ) --> cToken
X_FUNC( TOKEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TOKEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TOKEN" );

   /* A number as the second argument is already nTokenPos: Token( cString, 1 ) */
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "TOKEN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 2 ) || X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "TOKEN" );

   x_tokenToken( ctx );
}

// Return the start and end position of a token
// TokenAt( [lNextDelimiter], [nCount], [@cTokenEnv] ) --> nPosition
X_FUNC( TOKENAT )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "TOKENAT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TOKENAT" );

   x_tokenTokenAt( ctx );
}

// Test if tokens can still be found with TokenNext()
// TokenEnd( [@cTokenEnv] ) --> lTokenEnd
X_FUNC( TOKENEND )
{
   x_tokenTokenEnd( ctx );
}

// Release memory resources of the global tokenizer environment
// TokenExit( ) --> lSuccess
X_FUNC( TOKENEXIT )
{
   x_tokenEnvSetGlobal( NULL, 0 );
   x_retl( ctx, 1 );
}

// Initialize the environment for the incremental tokenizer
// TokenInit( [@cString], [cDelimiter], [nSkipWidth], [@cTokenEnv] ) --> lSuccess
X_FUNC( TOKENINIT )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "TOKENINIT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "TOKENINIT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "TOKENINIT" );

   x_tokenTokenInit( ctx );
}

// Change the first character of tokens to lower case
// TokenLower( cString, [cDelimiter], [nTokenPos], [nSkipWidth] ) --> cResult
X_FUNC( TOKENLOWER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TOKENLOWER" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TOKENLOWER" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "TOKENLOWER" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "TOKENLOWER" );

   x_tokenTokenLower( ctx );
}

// Retrieve the next token from a string
// TokenNext( [@]cString, [nTokenPos], [@cTokenEnv] ) --> cToken
X_FUNC( TOKENNEXT )
{
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TOKENNEXT" );

   x_tokenTokenNext( ctx );
}

// Return the number of tokens in a tokenizer environment
// TokenNum( [@cTokenEnv] ) --> nTokenCount
X_FUNC( TOKENNUM )
{
   size_t length;
   int owned;
   char *env = x_tokenEnvLoad( ctx, 1, &length, &owned );

   x_retnint( ctx, IIF( env != NULL, ( int64_t )x_tokenEnvCount( env ), 0 ) );
   x_tokenEnvRelease( env, owned );
}

// Retrieve the separating characters of a token
// TokenSep( [lRightSeparator] ) --> cSeparator
X_FUNC( TOKENSEP )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "TOKENSEP" );

   const char *separator;
   size_t length = x_tokenSep( x_parl( ctx, 1 ), &separator );

   x_retclen( ctx, separator, length );
}

// Change the first character of tokens to upper case
// TokenUpper( cString, [cDelimiter], [nTokenPos], [nSkipWidth] ) --> cResult
X_FUNC( TOKENUPPER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TOKENUPPER" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TOKENUPPER" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "TOKENUPPER" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "TOKENUPPER" );

   x_tokenTokenUpper( ctx );
}

// Complete a relative path to include the root directory
// TrueName( cPath ) --> cRoot
X_FUNC( TRUENAME )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TRUENAME" );

   x_fsTrueNameCall( ctx );
}

// Select the unselected color of SetColor()
// Unselected( ) --> cNull
X_FUNC( UNSELECTED )
{
   X_GTCHECK( ctx, "UNSELECTED" );

   x_gtColorSelect( 4 );
   x_retc( ctx, "" );
}

// Return the numeric value of a digit at a specified position in a string
// ValPos( cString, [nPos] ) --> nValue
X_FUNC( VALPOS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "VALPOS" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "VALPOS" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t position = x_parnintdef( ctx, 2, ( int64_t )length );

   /* The digit at nPos, the last character without it; 0 for any other character */
   if( position >= 1 && ( size_t )position <= length && isdigit( ( unsigned char )text[position - 1] ) )
      x_retni( ctx, text[position - 1] - '0' );
   else
      x_retni( ctx, 0 );
}

// Close all windows
// WAClose( ) --> nErrorCode
X_FUNC( WACLOSE )
{
   X_GTCHECK( ctx, "WACLOSE" );

   x_retni( ctx, x_ctCloseAll() );
}

// Define a wait period and allow for time controlled loops
// WaitPeriod( [nTime] ) --> lPeriodIsActive
X_FUNC( WAITPERIOD )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "WAITPERIOD" );

   x_dateWaitPeriod( ctx );
}

// Determine the area that can be used for displaying windows
// WBoard( [nTop], [nLeft], [nBottom], [nRight] ) --> nErrorCode
X_FUNC( WBOARD )
{
   X_GTCHECK( ctx, "WBOARD" );

   if( x_pcount( ctx ) == 0 )
   {
      x_retni( ctx, x_ctBoard( 0, 0, 0, 0, 0 ) );
      return;
   }

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "WBOARD" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && fabs( x_parnd( ctx, 2 ) ) <= USHRT_MAX, "WBOARD" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && fabs( x_parnd( ctx, 3 ) ) <= USHRT_MAX, "WBOARD" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ) && fabs( x_parnd( ctx, 4 ) ) <= USHRT_MAX, "WBOARD" );

   x_retni( ctx, x_ctBoard( 1, x_parni( ctx, 1 ), x_parni( ctx, 2 ), x_parni( ctx, 3 ), x_parni( ctx, 4 ) ) );
}

// Draw a frame around the current window
// WBox( [cBoxChars | nBoxType] ) --> nWindowID
X_FUNC( WBOX )
{
   X_GTCHECK( ctx, "WBOX" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "WBOX" );

   if( X_ISCHAR( ctx, 1 ) && x_parclen( ctx, 1 ) > 0 )
      x_retni( ctx, x_ctBox( x_parc( ctx, 1 ) ) );
   else
      x_retni( ctx, x_ctBoxType( x_parni( ctx, 1 ) ) );
}

// Center a window on the screen or make it entirely visible
// WCenter( [lCenter] ) --> nWindowID
X_FUNC( WCENTER )
{
   X_GTCHECK( ctx, "WCENTER" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WCENTER" );

   x_retni( ctx, x_ctCenter( x_parl( ctx, 1 ) ) );
}

// Close the current window and select the open window with the highest ID
// WClose( ) --> nNextWindowID
X_FUNC( WCLOSE )
{
   X_GTCHECK( ctx, "WCLOSE" );

   x_retni( ctx, x_ctClose() );
}

// Return the left column position of the selected window
// WCol( [lCentered] ) --> nLeftColumn
X_FUNC( WCOL )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WCOL" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WCOL" );

   x_ctCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, left );
}

// Calculate the numeric calendar week from a date
// Week( [dDate] ) --> nWeekOfYear
X_FUNC( WEEK )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "WEEK" );

   x_dateWeek( ctx );
}

// Return the left column position of the usable area in a formatted window
// WFCol( [lRelative] ) --> nLeftColumn
X_FUNC( WFCOL )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WFCOL" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WFCOL" );

   x_ctFormatCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, left );
}

// Return the right column position of the usable area in a formatted window
// WFLastCol( [lRelative] ) --> nRightColumn
X_FUNC( WFLASTCOL )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WFLASTCOL" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WFLASTCOL" );

   x_ctFormatCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, right );
}

// Return the bottom row position of the usable area in a formatted window
// WFLastRow( [lRelative] ) --> nBottomRow
X_FUNC( WFLASTROW )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WFLASTROW" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WFLASTROW" );

   x_ctFormatCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, bottom );
}

// Define the usable display area inside the current window; without parameters remove all margins
// WFormat( [nTop], [nLeft], [nBottom], [nRight] ) --> nWindowID
X_FUNC( WFORMAT )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WFORMAT" );

   if( x_pcount( ctx ) == 0 )
   {
      x_ctFormatCoords( 1, &top, &left, &bottom, &right );
      x_retni( ctx, x_ctFormat( -top, -left, -bottom, -right ) );
      return;
   }

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "WFORMAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && fabs( x_parnd( ctx, 2 ) ) <= USHRT_MAX, "WFORMAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && fabs( x_parnd( ctx, 3 ) ) <= USHRT_MAX, "WFORMAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ) && fabs( x_parnd( ctx, 4 ) ) <= USHRT_MAX, "WFORMAT" );

   x_retni( ctx, x_ctFormat( x_parni( ctx, 1 ), x_parni( ctx, 2 ), x_parni( ctx, 3 ), x_parni( ctx, 4 ) ) );
}

// Return the top row position of the usable area in a formatted window
// WFRow( [lRelative] ) --> nTopRow
X_FUNC( WFROW )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WFROW" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WFROW" );

   x_ctFormatCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, top );
}

// Return the right column position of the selected window
// WLastCol( [lCentered] ) --> nRightColumn
X_FUNC( WLASTCOL )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WLASTCOL" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WLASTCOL" );

   x_ctCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, right );
}

// Return the bottom row position of the selected window
// WLastRow( [lCentered] ) --> nBottomRow
X_FUNC( WLASTROW )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WLASTROW" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WLASTROW" );

   x_ctCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, bottom );
}

// Determine on which side windows are allowed to be moved off the screen; NIL keeps a side
// WMode( [lTop], [lLeft], [lBottom], [lRight] ) --> Zero
X_FUNC( WMODE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WMODE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "WMODE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "WMODE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "WMODE" );

   int top = IIF( X_ISLOG( ctx, 1 ), x_parl( ctx, 1 ), -1 );
   int left = IIF( X_ISLOG( ctx, 2 ), x_parl( ctx, 2 ), -1 );
   int bottom = IIF( X_ISLOG( ctx, 3 ), x_parl( ctx, 3 ), -1 );
   int right = IIF( X_ISLOG( ctx, 4 ), x_parl( ctx, 4 ), -1 );

   x_retni( ctx, x_ctMode( top, left, bottom, right ) );
}

// Change the upper left coordinate for the current window within WBoard() and WMode()
// WMove( nTop, nLeft ) --> nWindowID
X_FUNC( WMOVE )
{
   X_GTCHECK( ctx, "WMOVE" );

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "WMOVE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && fabs( x_parnd( ctx, 2 ) ) <= USHRT_MAX, "WMOVE" );

   x_retni( ctx, x_ctMove( x_parni( ctx, 1 ), x_parni( ctx, 2 ) ) );
}

// Return the largest window ID of all windows
// WNum( ) --> nMaxWindowID
X_FUNC( WNUM )
{
   x_retni( ctx, x_ctMaxWindow() );
}

// Calculate the week number in a month
// WoM( [dDate] ) --> nWeekOfMonth
X_FUNC( WOM )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISDATE( ctx, 1 ), "WOM" );

   x_dateWoM( ctx );
}

// Create a new window and select it
// WOpen( nTop, nLeft, nBottom, nRight, [lClear] ) --> nWindowID
X_FUNC( WOPEN )
{
   X_GTCHECK( ctx, "WOPEN" );

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "WOPEN" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && fabs( x_parnd( ctx, 2 ) ) <= USHRT_MAX, "WOPEN" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && fabs( x_parnd( ctx, 3 ) ) <= USHRT_MAX, "WOPEN" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ) && fabs( x_parnd( ctx, 4 ) ) <= USHRT_MAX, "WOPEN" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "WOPEN" );

   int top = x_parni( ctx, 1 );
   int left = x_parni( ctx, 2 );
   int bottom = x_parni( ctx, 3 );
   int right = x_parni( ctx, 4 );

   x_retni( ctx, x_ctOpen( top, left, bottom, right, x_parl( ctx, 5 ) ) );
}

// Return the top row position of the selected window
// WRow( [lCentered] ) --> nTopRow
X_FUNC( WROW )
{
   int top, left, bottom, right;

   X_GTCHECK( ctx, "WROW" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WROW" );

   x_ctCoords( x_parl( ctx, 1 ), &top, &left, &bottom, &right );
   x_retni( ctx, top );
}

// Return and/or select an open window as the current window; -1 for a window that is not open
// WSelect( [nWindowID] ) --> nCurrentWindow
X_FUNC( WSELECT )
{
   X_GTCHECK( ctx, "WSELECT" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "WSELECT" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "WSELECT" );

   x_retni( ctx, IIF( X_ISNUM( ctx, 1 ), x_ctSelect( x_parni( ctx, 1 ) ), x_ctCurrent() ) );
}

// Toggle the setting for moving windows interactively
// WSetMove( [lNewMoveMode] ) --> lOldMoveMode
X_FUNC( WSETMOVE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "WSETMOVE" );

   x_retl( ctx, x_ctSetMove( IIF( X_ISLOG( ctx, 1 ), x_parl( ctx, 1 ), -1 ) ) );
}

// Define the shadow color for windows opened later; -1 turns the shadow off
// WSetShadow( [cColor | nColor] ) --> nOldColor
X_FUNC( WSETSHADOW )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ), "WSETSHADOW" );
   X_ARGCHECK_OPT( ctx, 1, !X_ISNUM( ctx, 1 ) || x_parnd( ctx, 1 ) >= -1, "WSETSHADOW" );
   X_ARGCHECK_OPT( ctx, 1, !X_ISNUM( ctx, 1 ) || x_parnd( ctx, 1 ) <= 255, "WSETSHADOW" );

   x_ctWSetShadow( ctx );
}

// Set the increments for vertical and horizontal interactive window movement; only without open windows
// WStep( nVertical, nHorizontal ) --> nErrorCode
X_FUNC( WSTEP )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "WSTEP" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && fabs( x_parnd( ctx, 2 ) ) <= USHRT_MAX, "WSTEP" );

   x_retni( ctx, x_ctStep( x_parni( ctx, 1 ), x_parni( ctx, 2 ) ) );
}

// Convert values of data type C, D, L, M, N to a string
// XToC( xValue ) --> cValue
X_FUNC( XTOC )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISLOG( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ), "XTOC" );

   x_textXToC( ctx );
}
