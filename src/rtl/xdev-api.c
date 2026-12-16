/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-api.c
 *
 */

#ifndef XDEV_BUILDING_DLL
#define RTL_DEFAULT_API
#endif

#include "classes.h"
#include "internal.h"
#include "platform.h"
#include "screen.h"
#include "terminal.h"
#include "version.h"

#undef MIN
#undef MAX

#include "xdev-ct.h"

#include "../../include/xdev/fileio.ch"
#include "../../include/xdev/inkey.ch"

#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------------------------------------------------------------------------------------------
   xDev API
   --------------------------------------------------------------------------------------------- */

// Add a new element to the end of an array
// AAdd( aTarget, expValue ) --> Value
FUNC( AADD )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "AADD" );
   ARGCHECK( ctx, pcount( ctx ) >= 2, "AADD" );

   if( !ArrayAdd( ( ITEM * )paritem( ctx, 1 ), paritem( ctx, 2 ) ) )
   {
      errorRaiseNamed( ctx->result, 1102, "AADD" );
      return;
   }

   ItemReturn( ctx, paritem( ctx, 2 ) );
}

// Return the absolute value of a numeric expression
// Abs( nExp ) --> nPositive
FUNC( ABS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ABS" );

   mathAbs( ctx );
}

// Read a line of keyboard input, target of the ACCEPT command
// Accept( [xPrompt] ) --> cString
FUNC( ACCEPT )
{
   GTCHECK( ctx, "ACCEPT" );

   screenAccept( ctx );
}

// Execute a pop-up menu
// AChoice( nTop, nLeft, nBottom, nRight, acMenuItems, [alSelectableItems | lSelectableItems], [bUserBlock], [nInitialItem], [nWindowRow] ) --> nPosition
FUNC( ACHOICE )
{
   GTCHECK( ctx, "ACHOICE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "ACHOICE" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 5 ), "ACHOICE" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISLOG( ctx, 6 ) || ARG_ISARRAY( ctx, 6 ), "ACHOICE" );
   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISBLOCK( ctx, 7 ), "ACHOICE" );
   ARGCHECK_OPT( ctx, 8, ARG_ISNIL( ctx, 8 ) || ARG_ISNUM( ctx, 8 ), "ACHOICE" );
   ARGCHECK_OPT( ctx, 9, ARG_ISNIL( ctx, 9 ) || ARG_ISNUM( ctx, 9 ), "ACHOICE" );

   screenAChoice( ctx );
}

// Duplicate a nested or multidimensional array
// AClone( aSource ) --> aDuplicate
FUNC( ACLONE )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ACLONE" );

   ArrayClone( ctx->result, paritem( ctx, 1 ) );
}

// Copy elements from one array to another
// ACopy( aSource, aTarget, [nStart], [nCount], [nTargetPos] ) --> aTarget
FUNC( ACOPY )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ACOPY" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 2 ), "ACOPY" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ACOPY" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "ACOPY" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "ACOPY" );

   ArrayACopy( ctx );
}

// Calculate the arc cosine in radians
// ACos( nValue ) --> nRadians
FUNC( ACOS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ACOS" );

   mathRetnd( ctx, acos( parnd( ctx, 1 ) ), "ACOS" );
}

// Add a numeric value to a byte in a string, optionally carrying through earlier bytes
// AddASCII( cString, nValue, [nPosition], [lCarry] ) --> cString
FUNC( ADDASCII )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ADDASCII" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "ADDASCII" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ADDASCII" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "ADDASCII" );

   textAddASCII( ctx );
}

// Shift a date by a number of calendar months
// AddMonth( [dDate,] nMonths ) --> dDate
FUNC( ADDMONTH )
{
   /* AddMonth( nMonths ) or AddMonth( dDate, nMonths ) */
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "ADDMONTH" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISNUM( ctx, 2 ), "ADDMONTH" );

   dateAddMonth( ctx );
}

// Delete an array element
// ADel( aTarget, nPosition, [lAutoSize] ) --> aTarget
FUNC( ADEL )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ADEL" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "ADEL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISLOG( ctx, 3 ), "ADEL" );

   ArrayADel( ctx );
}

// Fill a series of arrays with directory information
// ADir( [cFilespec], [aFilenames], [aSizes], [aDates], [aTimes], [aAttributes] ) --> nFiles
FUNC( ADIR )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "ADIR" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISARRAY( ctx, 2 ), "ADIR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISARRAY( ctx, 3 ), "ADIR" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISARRAY( ctx, 4 ), "ADIR" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISARRAY( ctx, 5 ), "ADIR" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISARRAY( ctx, 6 ), "ADIR" );

   fsADirCall( ctx );
}

// Execute a code block for each element in an array
// AEval( aArray, bBlock, [nStart], [nCount] ) --> aArray
FUNC( AEVAL )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "AEVAL" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 2 ), "AEVAL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "AEVAL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "AEVAL" );

   ArrayAEval( ctx );
}

// Fill an array with a specified value
// AFill( aTarget, expValue, [nStart], [nCount] ) --> aTarget
FUNC( AFILL )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "AFILL" );
   ARGCHECK( ctx, pcount( ctx ) >= 2, "AFILL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "AFILL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ), "AFILL" );

   ArrayAFill( ctx );
}

// Return the portion of a string after the nth occurrence of a substring
// AfterAtNum( cSearch, cString, [nOccurrence], [nIgnore] ) --> cRest
FUNC( AFTERATNUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "AFTERATNUM" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "AFTERATNUM" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "AFTERATNUM" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "AFTERATNUM" );

   textAfterAtNum( ctx );
}

// Insert a NIL element into an array
// AIns( aTarget, nPosition, [xValue], [lAutoSize] ) --> aTarget
FUNC( AINS )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "AINS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "AINS" );
   ARGCHECK_OPT( ctx, 4, ARG_ISLOG( ctx, 4 ), "AINS" );

   ArrayAIns( ctx );
}

// Return the automatically managed array pre-allocation step
// ALenAlloc( aArray ) --> nStep
FUNC( ALENALLOC )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ALENALLOC" );

   retnint( ctx, ( ArrayLen( paritem( ctx, 1 ) ) >> 1 ) + 1 );
}

// Display a simple modal dialog box
// Alert( cMessage, [aOptions], [cColor], [nDelay] ) --> nChoice
FUNC( ALERT )
{
   GTCHECK( ctx, "ALERT" );
   ARGCHECK( ctx, pcount( ctx ) >= 1, "ALERT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISARRAY( ctx, 2 ) || ARG_ISNIL( ctx, 2 ), "ALERT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISCHAR( ctx, 3 ) || ARG_ISNIL( ctx, 3 ), "ALERT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ) || ARG_ISNIL( ctx, 4 ), "ALERT" );

   screenAlert( ctx );
}

// Remove leading and trailing spaces from a character string
// AllTrim( cString ) --> cTrimString
FUNC( ALLTRIM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ALLTRIM" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );

   while( length > 0 && *text == ' ' )
   {
      ++text;
      --length;
   }

   length = strRTrimLen( text, length, 0 );

   retclen( ctx, text, length );
}

// Invoke the xDev debugger
// AltD( [nAction] ) --> NIL
FUNC( ALTD )
{
   /* xDev has no debugger yet: the call is accepted and does nothing */
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "ALTD" );
   ret( ctx );
}

// Convert a 24-hour time string to 12-hour form with an am/pm suffix
// AmPm( cTime ) --> cTime
FUNC( AMPM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "AMPM" );

   timeAmPm( ctx );
}

// Escape HTML markup characters in a UTF-8 string while preserving existing entities
// AnsiToHtml( cText ) --> cHtml
FUNC( ANSITOHTML )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ANSITOHTML" );

   textAnsiToHtml( ctx );
}

// Return the values of all parameters passed to a function, method or procedure
// AParams( ) --> aValues
FUNC( APARAMS )
{
   ArrayParams( ctx->result, ctx->argc, ctx->args );
}

// Return the number of command line arguments
// ArgC( ) --> nArgCount
FUNC( ARGC )
{
   commandArgCount( ctx );
}

// Return the value of a command line argument
// ArgV( nPos ) --> cArgValue
FUNC( ARGV )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ARGV" );

   commandArgValue( ctx, parnint( ctx, 1 ) );
}

// Create an uninitialized array of specified length
// Array( nElements [, nElements...] ) --> aArray
FUNC( ARRAY )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ARRAY" );

   int32_t i;

   for( i = 2; i <= pcount( ctx ); ++i )
      ARGCHECK_OPT( ctx, i, ARG_ISNUM( ctx, i ), "ARRAY" );

   ArrayArray( ctx );
}

// Create a set/get code block for an array element
// ArrayBlock( aArray, nIndex ) --> bCodeblock
FUNC( ARRAYBLOCK )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "ARRAYBLOCK" );

   ArrayBlock( ctx, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

// Return a unique identifier of an array or an object
// ArrayId( aArray | oObject ) --> pID
FUNC( ARRAYID )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ARRAYID" );

   retptr( ctx, ArrayId( paritem( ctx, 1 ) ) );
}

// Return the code (Unicode) of the first character of a string
// Asc( cExp ) --> nCode
FUNC( ASC )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ASC" );

   utf8Asc( ctx, parc( ctx, 1 ), parclen( ctx, 1 ) );
}

// Scan an array for a value or until a block returns true ( .T. )
// AScan( aTarget, expSearch, [nStart], [nCount], [lExact] ) --> nStoppedAt
FUNC( ASCAN )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ASCAN" );
   ARGCHECK( ctx, pcount( ctx ) >= 2, "ASCAN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ASCAN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "ASCAN" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "ASCAN" );

   int64_t start, count;

   start = parnintdef( ctx, 3, 1 );
   count = parnintdef( ctx, 4, ArrayLen( paritem( ctx, 1 ) ) );
   retnint( ctx, ArrayScan( ctx, paritem( ctx, 1 ), paritem( ctx, 2 ), start, count, parl( ctx, 5 ) ) );
}

// Return the sum of all byte values in a string
// ASCIISum( cString ) --> nSum
FUNC( ASCIISUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ASCIISUM" );

   textASCIISum( ctx );
}

// Return the Unicode code of the character at a position in a string, of the last one without nPosition
// AscPos( cString, [nPosition] ) --> nCode
FUNC( ASCPOS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ASCPOS" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "ASCPOS" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t chars = utf8Length( text, length );
   int64_t position = parnintdef( ctx, 2, ( int64_t )chars );
   size_t offset;
   uint32_t codepoint = 0;

   /* The position counts UTF-8 characters, a wrong byte gives 0xFFFD, as in Asc() */
   if( position >= 1 && ( uint64_t )position <= chars )
   {
      offset = utf8Offset( text, length, ( size_t )position - 1 );
      utf8Decode( text, length, &offset, &codepoint );
   }

   retnint( ctx, ( int64_t )codepoint );
}

// Calculate the arc sine in radians
// ASin( nValue ) --> nRadians
FUNC( ASIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ASIN" );

   mathRetnd( ctx, asin( parnd( ctx, 1 ) ), "ASIN" );
}

// Grow or shrink an array
// ASize( aTarget, nLength ) --> aTarget
FUNC( ASIZE )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ASIZE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "ASIZE" );

   int64_t length = parnint( ctx, 2 );

   ArraySize( ( ITEM * )paritem( ctx, 1 ), ( size_t )IIF( length < 0, 0, length ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Accept an array pre-allocation hint; xDev manages array capacity automatically
// ASizeAlloc( aArray, nStep ) --> aArray
FUNC( ASIZEALLOC )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ASIZEALLOC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) >= 0, "ASIZEALLOC" );

   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Sort an array
// ASort( aTarget, [nStart], [nCount], [bOrder] ) --> aTarget
FUNC( ASORT )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ASORT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "ASORT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ASORT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISBLOCK( ctx, 4 ), "ASORT" );

   ArrayASort( ctx );
}

// Return the position in characters of a substring within a character string
// At( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
FUNC( AT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "AT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "AT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "AT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ), "AT" );

   const char *search = parc( ctx, 1 );
   size_t searchLength = parclen( ctx, 1 );
   const char *text = parc( ctx, 2 );
   size_t length = parclen( ctx, 2 );
   int64_t start = parnint( ctx, 3 );
   int64_t end = parnint( ctx, 4 );
   int hasStart = pcount( ctx ) >= 3;
   int hasEnd = pcount( ctx ) >= 4;

   retnint( ctx, utf8At( search, searchLength, text, length, start, hasStart, end, hasEnd ) );
}

// Justify a character sequence within a string
// AtAdjust( cSearch, cString, nEndPos, [nCount], [nSkipChars], [xInsChar] ) --> cJustified
FUNC( ATADJUST )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "ATADJUST" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "ATADJUST" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "ATADJUST" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "ATADJUST" );
   ARGCHECK_OPT( ctx, 6, !ARG_ISNUM( ctx, 6 ) || parnint( ctx, 6 ) >= 0, "ATADJUST" );
   ARGCHECK_OPT( ctx, 6, !ARG_ISNUM( ctx, 6 ) || parnint( ctx, 6 ) <= 255, "ATADJUST" );

   atAdjust( ctx );
}

// Return the highest numbered element of an array
// ATail( aArray ) --> Element
FUNC( ATAIL )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "ATAIL" );

   const ITEM *array = paritem( ctx, 1 );

   ItemReturn( ctx, ArrayGetItemPtr( array, ( size_t )ArrayLen( array ) ) );
}

// Calculate the arc tangent in radians
// ATan( nValue ) --> nRadians
FUNC( ATAN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ATAN" );

   mathRetnd( ctx, atan( parnd( ctx, 1 ) ), "ATAN" );
}

// Calculate the arc tangent from Cartesian coordinates
// Atn2( nY, nX ) --> nRadians
FUNC( ATN2 )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "ATN2" );

   mathRetnd( ctx, atan2( parnd( ctx, 1 ), parnd( ctx, 2 ) ), "ATN2" );
}

// Search multiple occurrences of a substring within a string
// AtNum( cSearch, cString, [nCount], [nSkipChars] ) --> nPos
FUNC( ATNUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "ATNUM" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ATNUM" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "ATNUM" );

   const char *text = parc( ctx, 2 );
   size_t textLength = parclen( ctx, 2 );
   int64_t occurrence = parnintdef( ctx, 3, 0 );
   int64_t ignored = parnintdef( ctx, 4, 0 );
   size_t found = atNumFind( parc( ctx, 1 ), parclen( ctx, 1 ), text, textLength, occurrence, ignored );

   size_t position = 0;

   /* The position counts UTF-8 characters */
   if( found != SIZE_MAX )
      position = utf8Length( text, found ) + 1;

   retnint( ctx, ( int64_t )position );
}

// Split a string into tokens based on a delimiter
// ATokens( cString, [cDelimiter], [lSkipQuotes], [lDoubleQuotesOnly] ) --> aTokens
FUNC( ATOKENS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ATOKENS" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "ATOKENS" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "ATOKENS" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "ATOKENS" );

   textATokens( ctx );
}

// Search and replace a substring within a string
// AtRepl( cSearch, cString, cReplace, [nCount], [lOneOnly] ) --> cResult
FUNC( ATREPL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ), "ATREPL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "ATREPL" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "ATREPL" );

   atReplace( ctx );
}

// Locate the position in characters of a substring outside of quoted strings
// AtSkipStrings( cSearch, cString ) --> nPos
FUNC( ATSKIPSTRINGS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "ATSKIPSTRINGS" );

   size_t found = atSkipStrings( parc( ctx, 1 ), parclen( ctx, 1 ), parc( ctx, 2 ), parclen( ctx, 2 ) );

   /* The bytes before the place found, counted as characters */
   if( found )
      found = utf8Length( parc( ctx, 2 ), found - 1 ) + 1;

   retnint( ctx, ( int64_t )found );
}

// Return the position of the n-th token in a string
// AtToken( cString, [cDelimiter], [nCount] ) --> nPos
FUNC( ATTOKEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ATTOKEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "ATTOKEN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ATTOKEN" );

   tokenAtToken( ctx );
}

// Return the value of the first byte of a string
// BAsc( cString ) --> nByte
FUNC( BASC )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BASC" );

   size_t length = parclen( ctx, 1 );

   retni( ctx, IIF( length > 0, ( unsigned char )parc( ctx, 1 )[0], 0 ) );
}

// Decode a base 64 encoded string
// Base64Decode( cBase64 ) --> cString
FUNC( BASE64DECODE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BASE64DECODE" );

   size_t length = 0;
   char *result = base64Decode( parc( ctx, 1 ), parclen( ctx, 1 ), &length );

   retclen_buffer( ctx, result, length );
}

// Decode a base 64 encoded file
// Base64DecodeFile( cBase64File, cTargetFile ) --> NIL
FUNC( BASE64DECODEFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "BASE64DECODEFILE" );

   fsBase64DecodeFileCall( ctx );
}

// Encode a string in base 64
// Base64Encode( cString, [nBytes] ) --> cBase64
FUNC( BASE64ENCODE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BASE64ENCODE" );

   size_t length = parclen( ctx, 1 );

   if( ARG_ISNUM( ctx, 2 ) && parnl( ctx, 2 ) >= 0 && ( size_t )parnl( ctx, 2 ) < length )
      length = ( size_t )parnl( ctx, 2 );

   char *result = base64Encode( parc( ctx, 1 ), length, &length );

   retclen_buffer( ctx, result, length );
}

// Encode a file in base 64
// Base64EncodeFile( cFilename, cBase64File ) --> NIL
FUNC( BASE64ENCODEFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "BASE64ENCODEFILE" );

   fsBase64EncodeFileCall( ctx );
}

// Return the position in bytes of a substring within a string
// BAt( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
FUNC( BAT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "BAT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "BAT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ), "BAT" );

   textAt( ctx );
}

// Convert a byte value to a one-byte string
// BChr( nByte ) --> cByte
FUNC( BCHR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "BCHR" );

   /* A byte for binary data: above 127 it is no UTF-8 character on its own, Chr() gives the character of a code */
   char value = ( char )( parni( ctx, 1 ) & 0xFF );

   retclen( ctx, &value, 1 );
}

// Extract the part of a string before the last occurrence of a search string
// BeforAtNum( cSearch, cString, [nCount], [nSkipChars] ) --> cResult
FUNC( BEFORATNUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "BEFORATNUM" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "BEFORATNUM" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "BEFORATNUM" );

   const char *text = parc( ctx, 2 );

   int64_t occurrence = parnintdef( ctx, 3, 0 );
   int64_t ignored = parnintdef( ctx, 4, 0 );
   size_t found = atNumFind( parc( ctx, 1 ), parclen( ctx, 1 ), text, parclen( ctx, 2 ), occurrence, ignored );

   if( found == SIZE_MAX )
      retc_null( ctx );
   else
      retclen( ctx, text, found );
}

// Convert a 4 byte IEEE single precision float to a numeric value
// Bin2F( cFloat ) --> nNumber
FUNC( BIN2F )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BIN2F" );

   retnd( ctx, binFloat32( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Convert a 16-bit signed integer to a numeric value
// Bin2I( cSignedInt ) --> nNumber
FUNC( BIN2I )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BIN2I" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   unsigned char b0 = IIF( length > 0, ( unsigned char )text[0], 0 );
   unsigned char b1 = IIF( length > 1, ( unsigned char )text[1], 0 );

   retni( ctx, ( int16_t )( ( uint16_t )b0 | ( ( uint16_t )b1 << 8 ) ) );
}

// Convert a 32-bit signed integer to a numeric value
// Bin2L( cSignedInt ) --> nNumber
FUNC( BIN2L )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BIN2L" );

   size_t i;
   uint32_t value = 0;

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );

   for( i = 0; i < 4; ++i )
      value |= ( uint32_t )( IIF( i < length, ( unsigned char )text[i], 0 ) ) << ( i * 8 );

   retnint( ctx, ( int32_t )value );
}

// Convert an unsigned long binary integer (4 bytes) into a numeric value
// Bin2U( cInteger ) --> nNumber
FUNC( BIN2U )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BIN2U" );

   retnint( ctx, binUInt32( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Convert a 16-bit unsigned integer to a numeric value
// Bin2W( cUnsignedInt ) --> nNumber
FUNC( BIN2W )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BIN2W" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   unsigned char b0 = IIF( length > 0, ( unsigned char )text[0], 0 );
   unsigned char b1 = IIF( length > 1, ( unsigned char )text[1], 0 );

   retni( ctx, ( uint16_t )b0 | ( ( uint16_t )b1 << 8 ) );
}

// Perform a bitwise AND of integer values
// BitAnd( nInteger1, nInteger2 ) --> nResult
FUNC( BITAND )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITAND" );

   retnint( ctx, parnint( ctx, 1 ) & parnint( ctx, 2 ) );
}

// Check if a bit is set in an integer value; nPosition 0 is the lowest bit
// BitIsSet( nInteger, nPosition ) --> lBitIsSet
FUNC( BITISSET )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITISSET" );
   ARGCHECK( ctx, parnint( ctx, 2 ) >= 0 && parnint( ctx, 2 ) < 64, "BITISSET" );

   retl( ctx, ( int )( ( ( uint64_t )parnint( ctx, 1 ) >> parnint( ctx, 2 ) ) & 1 ) );
}

// Perform a bitwise NOT of an integer value
// BitNot( nInteger ) --> nResult
FUNC( BITNOT )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ), "BITNOT" );

   retnint( ctx, ~parnint( ctx, 1 ) );
}

// Perform a bitwise OR of integer values
// BitOr( nInteger1, nInteger2 ) --> nResult
FUNC( BITOR )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITOR" );

   retnint( ctx, parnint( ctx, 1 ) | parnint( ctx, 2 ) );
}

// Set a bit of an integer value to 0; nPosition 0 is the lowest bit
// BitReset( nInteger, nPosition ) --> nResult
FUNC( BITRESET )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITRESET" );
   ARGCHECK( ctx, parnint( ctx, 2 ) >= 0 && parnint( ctx, 2 ) < 64, "BITRESET" );

   retnint( ctx, ( int64_t )( ( uint64_t )parnint( ctx, 1 ) & ~( ( uint64_t )1 << parnint( ctx, 2 ) ) ) );
}

// Rotate the bits of an integer; a positive nRotate rotates to the left, a negative one to the right
// BitRotate( nInteger, nRotate, [nBits] ) --> nResult
FUNC( BITROTATE )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITROTATE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISINT64( ctx, 3 ), "BITROTATE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || parnint( ctx, 3 ) >= 1, "BITROTATE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || parnint( ctx, 3 ) <= 64, "BITROTATE" );

   int bits;

   bits = ( int )parnintdef( ctx, 3, 64 );
   retnint( ctx, ( int64_t )mathRotateLeft( ( uint64_t )parnint( ctx, 1 ), bits, parnint( ctx, 2 ) ) );
}

// Set a bit in a numeric integer value to 1; nPosition 0 is the lowest bit
// BitSet( nInteger, nPosition ) --> nResult
FUNC( BITSET )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITSET" );
   ARGCHECK( ctx, parnint( ctx, 2 ) >= 0 && parnint( ctx, 2 ) < 64, "BITSET" );

   retnint( ctx, ( int64_t )( ( uint64_t )parnint( ctx, 1 ) | ( ( uint64_t )1 << parnint( ctx, 2 ) ) ) );
}

// Shift bits; a positive nShift shifts to the left, a negative one to the right filling with 0
// BitShift( nInteger, nShift ) --> nResult
FUNC( BITSHIFT )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITSHIFT" );

   mathBitShift( ctx );
}

// Translate bits of an integer to a character string; the last character of cBitPattern stands for bit 0
// BitToC( nInteger, cBitPattern, [lSpaces] ) --> cResult
FUNC( BITTOC )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) <= 64, "BITTOC" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "BITTOC" );

   mathBitToC( ctx );
}

// Perform a bitwise XOR operation with numeric integer values
// BitXOr( nInteger1, nInteger2 ) --> nResult
FUNC( BITXOR )
{
   ARGCHECK( ctx, ARG_ISINT64( ctx, 1 ) && ARG_ISINT64( ctx, 2 ), "BITXOR" );

   retnint( ctx, parnint( ctx, 1 ) ^ parnint( ctx, 2 ) );
}

// Return an empty value for the data types A, C, D, L, M and N
// Blank( xValue, [lSpaces] ) --> xEmptyValue
FUNC( BLANK )
{
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "BLANK" );

   textBlank( ctx );
}

// Return the first bytes of a string
// BLeft( cString, nBytes ) --> cSubString
FUNC( BLEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BLEFT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "BLEFT" );

   textLeft( ctx );
}

// Return the number of bytes of a string
// BLen( cString ) --> nBytes
FUNC( BLEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BLEN" );

   retnint( ctx, ( int64_t )parclen( ctx, 1 ) );
}

// Return the date of the first day of a month
// BoM( [dDate] ) --> dFirstDayOfMonth
FUNC( BOM )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "BOM" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retdl( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retdl( ctx, dateEncode( year, month, 1 ) );
}

// Return the date of the first day of a quarter
// BoQ( [dDate] ) --> dFirstDayOfQuarter
FUNC( BOQ )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "BOQ" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retdl( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retdl( ctx, dateEncode( year, ( month - 1 ) / 3 * 3 + 1, 1 ) );
}

// Return the date of the first day of a year
// BoY( [dDate] ) --> dFirstDayOfYear
FUNC( BOY )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "BOY" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retdl( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retdl( ctx, dateEncode( year, 1, 1 ) );
}

// Return the value of the byte at a position of a string; 0 outside the string
// BPeek( cString, nPos ) --> nByte
FUNC( BPEEK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "BPEEK" );

   stringByte( ctx, 0 );
}

// Change the byte at a position of a string
// BPoke( cString, nPos, nByte ) --> cString
FUNC( BPOKE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "BPOKE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && parnd( ctx, 3 ) >= 0 && parnd( ctx, 3 ) <= 255, "BPOKE" );

   stringByte( ctx, 1 );
}

// Return the position in bytes of the last occurrence of a substring
// BRAt( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
FUNC( BRAT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BRAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "BRAT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "BRAT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ), "BRAT" );

   textRAt( ctx );
}

// Branch out of a BEGIN SEQUENCE...END construct
// Break( exp ) --> NIL
FUNC( BREAK )
{
   if( pcount( ctx ) > 1 )
      errorRaiseNamed( ctx->result, 3003, "BREAK" );
   else
      breakRaise( paritem( ctx, 1 ) );
}

// Return the last bytes of a string
// BRight( cString, nBytes ) --> cSubString
FUNC( BRIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BRIGHT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "BRIGHT" );

   textRight( ctx );
}

// Delete and insert bytes in a string
// BStuff( cString, nStart, nDelete, cInsert ) --> cNewString
FUNC( BSTUFF )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BSTUFF" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "BSTUFF" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "BSTUFF" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 4 ), "BSTUFF" );

   textStuff( ctx );
}

// Return the bytes of a string from a byte position
// BSubStr( cString, nStart, [nBytes] ) --> cSubstring
FUNC( BSUBSTR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "BSUBSTR" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "BSUBSTR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "BSUBSTR" );

   textSubStr( ctx );
}

// Retrieve the formatted build date of the xDev compiler
// BuildDate( ) --> cDateTime
FUNC( BUILDDATE )
{
   sysBuildDate( ctx );
}

// Convert a date value to a character day of the week
// CDoW( dExp ) --> cDayName
FUNC( CDOW )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "CDOW" );

   long julian = pardl( ctx, 1 );

   retc( ctx, IIF( julian != 0, dateCDOW( dateJulianDOW( julian ) ), "" ) );
}

// Round a number toward positive infinity
// Ceiling( nValue ) --> nInteger
FUNC( CEILING )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CEILING" );

   mathRetnd( ctx, ceil( parnd( ctx, 1 ) ), "CEILING" );
}

// Convert degrees Fahrenheit to Celsius
// Celsius( nFahrenheit ) --> nCelsius
FUNC( CELSIUS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CELSIUS" );

   mathRetnd( ctx, ( parnd( ctx, 1 ) - 32.0 ) * 5.0 / 9.0, "CELSIUS" );
}

// Return a string for centered display
// Center( cString, [nLength], [cPadChar], [lBothSides] ) --> cCenteredString
FUNC( CENTER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CENTER" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "CENTER" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "CENTER" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "CENTER" );

   textCenter( ctx );
}

// Create a string from the sum of ASCII codes of two strings
// CharAdd( cString1, cString2 ) --> cResult
FUNC( CHARADD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARADD" );

   charCombine( ctx, '+' );
}

// Combine the characters of two strings with a binary AND
// CharAND( cString1, cString2 ) --> cResult
FUNC( CHARAND )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARAND" );

   charCombine( ctx, '&' );
}

// Extract the characters at even positions from a string
// CharEven( cString ) --> cResult
FUNC( CHAREVEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHAREVEN" );

   /* The positions count UTF-8 characters */
   size_t length, count = 0, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );

   for( i = 1; i < length; i += 2 )
      codes[count++] = codes[i];

   ucodesReturn( ctx, codes, count );
}

// Create a histogram of the characters in a string
// CharHist( [cString] ) --> aHistogram
FUNC( CHARHIST )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "CHARHIST" );

   textCharHist( ctx );
}

// Remove duplicate characters from a string
// CharList( cString ) --> cResult
FUNC( CHARLIST )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARLIST" );

   textCharList( ctx );
}

// Reverse the order of the characters in a string
// CharMirr( cString, [lNoSpaces] ) --> cResult
FUNC( CHARMIRR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARMIRR" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "CHARMIRR" );

   textCharMirr( ctx );
}

// Merge the characters of two strings
// CharMix( cString1, cString2 ) --> cResult
FUNC( CHARMIX )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARMIX" );

   textCharMix( ctx );
}

// Return a string of all characters not included in a string
// CharNoList( [cString] ) --> cNotInString
FUNC( CHARNOLIST )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "CHARNOLIST" );

   textCharNoList( ctx );
}

// Invert the bits of the characters in a string with a binary NOT
// CharNOT( cString ) --> cResult
FUNC( CHARNOT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARNOT" );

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

// Extract the characters at odd positions from a string
// CharOdd( cString ) --> cResult
FUNC( CHARODD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARODD" );

   /* The positions count UTF-8 characters */
   size_t length, count = 0, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );

   for( i = 0; i < length; i += 2 )
      codes[count++] = codes[i];

   ucodesReturn( ctx, codes, count );
}

// Remove duplicate adjacent characters from a string
// CharOne( [cDelete], cString ) --> cResult
FUNC( CHARONE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARONE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "CHARONE" );

   textCharOne( ctx );
}

// Remove all characters but the specified ones from a string
// CharOnly( cRemaining, cString ) --> cResult
FUNC( CHARONLY )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARONLY" );

   charFilter( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parc( ctx, 2 ), parclen( ctx, 2 ), 1 );
}

// Combine the characters of two strings with a binary OR
// CharOR( cString1, cString2 ) --> cResult
FUNC( CHAROR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHAROR" );

   charCombine( ctx, '|' );
}

// Compress a string
// CharPack( cString ) --> cCompressed
FUNC( CHARPACK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARPACK" );

   textCharPack( ctx );
}

// Test if two substrings in two strings have the same position
// CharRela( cSearch1, cString1, cSearch2, cString2 ) --> nPosition
FUNC( CHARRELA )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ) && ARG_ISCHAR( ctx, 4 ), "CHARRELA" );

   textCharRela( ctx );
}

// Replace characters if two substrings in two strings have the same position
// CharRelRep( cSearch1, cString1, cSearch2, cString2, cReplace ) --> cResult
FUNC( CHARRELREP )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ), "CHARRELREP" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 4 ) && ARG_ISCHAR( ctx, 5 ), "CHARRELREP" );

   textCharRelRep( ctx );
}

// Delete specified characters from a string
// CharRem( cDelete, cString ) --> cResult
FUNC( CHARREM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARREM" );

   charFilter( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parc( ctx, 2 ), parclen( ctx, 2 ), 0 );
}

// Replace a list of characters with a corresponding list
// CharRepl( cSearch, cString, cReplace, [lOnePass] ) --> cResult
FUNC( CHARREPL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ), "CHARREPL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "CHARREPL" );

   textCharRepl( ctx );
}

// Rotate the bits of the characters in a string to the left
// CharRLL( cString, nShift ) --> cResult
FUNC( CHARRLL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "CHARRLL" );

   charBits( ctx, 1, 1 );
}

// Rotate the bits of the characters in a string to the right
// CharRLR( cString, nShift ) --> cResult
FUNC( CHARRLR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "CHARRLR" );

   charBits( ctx, 1, 0 );
}

// Split a string into an array of its characters, one string each; a combining mark is an element
// of its own, and so is every invalid byte, kept unchanged like in SubStr()
// Chars( cString ) --> aChars
FUNC( CHARS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARS" );

   textUChars( ctx );
}

// Shift the bits of the characters in a string to the left
// CharSHL( cString, nShift ) --> cResult
FUNC( CHARSHL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "CHARSHL" );

   charBits( ctx, 0, 1 );
}

// Shift the bits of the characters in a string to the right
// CharSHR( cString, nShift ) --> cResult
FUNC( CHARSHR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "CHARSHR" );

   charBits( ctx, 0, 0 );
}

// Remove duplicate characters from a string and sort the result
// CharSList( cString ) --> cSortedList
FUNC( CHARSLIST )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARSLIST" );

   textCharSList( ctx );
}

// Sort characters or character sequences within a string
// CharSort( cString, [nSeqLen], [nCompareLen], [nSkipChars], [nSkipSeq], [nSortLen], [lDescending] ) --> cResult
FUNC( CHARSORT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARSORT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "CHARSORT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "CHARSORT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "CHARSORT" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "CHARSORT" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "CHARSORT" );
   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISLOG( ctx, 7 ), "CHARSORT" );

   textCharSort( ctx );
}

// Format a character string for block paragraphs
// CharSpread( cString, nLineLen, [xInsChar] ) --> cResult
FUNC( CHARSPREAD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "CHARSPREAD" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "CHARSPREAD" );

   textCharSpread( ctx );
}

// Create a string by subtracting the ASCII codes of two strings
// CharSub( cString1, cString2 ) --> cResult
FUNC( CHARSUB )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARSUB" );

   charCombine( ctx, '-' );
}

// Exchange adjacent characters in a string
// CharSwap( cString ) --> cResult
FUNC( CHARSWAP )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARSWAP" );

   /* The pairs are pairs of UTF-8 characters */
   size_t length, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &length );
   uint32_t swap;

   for( i = 0; i + 1 < length; i += 2 )
   {
      swap = codes[i];
      codes[i] = codes[i + 1];
      codes[i + 1] = swap;
   }

   ucodesReturn( ctx, codes, length );
}

// Uncompress a string compressed with CharPack()
// CharUnpack( cCompressed ) --> cUncompressed
FUNC( CHARUNPACK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHARUNPACK" );

   textCharUnpack( ctx );
}

// Replace characters in a screen area
// CharWin( [nTop], [nLeft], [nBottom], [nRight], [xNewChar], [xOldChar] ) --> cNull
FUNC( CHARWIN )
{
   GTCHECK( ctx, "CHARWIN" );

   screenCharWin( ctx );
}

// Combine the characters of two strings with a binary XOR
// CharXOR( cString1, cString2 ) --> cResult
FUNC( CHARXOR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "CHARXOR" );

   charCombine( ctx, '^' );
}

// Calculate the checksum of a string
// CheckSum( cString ) --> nCheckSum
FUNC( CHECKSUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHECKSUM" );

   retnint( ctx, textCheckSum( parc( ctx, 1 ), parclen( ctx, 1 ), 0 ) );
}

// Convert a code (Unicode) to its character
// Chr( nCode ) --> cChar
FUNC( CHR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CHR" );

   textChr( ctx );
}

// Clear bits of a number; nBitPos 1 is the lowest bit, -1 for an invalid argument
// ClearBit( nLong | cHexLong, nBitPos1, [nBitPosN, ...] ) --> nNewValue
FUNC( CLEARBIT )
{
   numBit( ctx, 0 );
}

// Clear a row on the screen from a specified position
// ClearEol( [nRow], [nCol], [xColor], [xChar] ) --> cNull
FUNC( CLEAREOL )
{
   GTCHECK( ctx, "CLEAREOL" );

   screenClearEol( ctx );
}

// Clear a screen area gradually with an imploding effect
// ClearSlow( nDelay, [nTop], [nLeft], [nBottom], [nRight], [xChar] ) --> cNull
FUNC( CLEARSLOW )
{
   GTCHECK( ctx, "CLEARSLOW" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CLEARSLOW" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "CLEARSLOW" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "CLEARSLOW" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "CLEARSLOW" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "CLEARSLOW" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ), "CLEARSLOW" );

   screenClearSlow( ctx );
}

// Clear all or part of the screen
// ClearWin( [nTop], [nLeft], [nBottom], [nRight], [xColor], [xChar] ) --> cNull
FUNC( CLEARWIN )
{
   GTCHECK( ctx, "CLEARWIN" );

   screenClearWin( ctx );
}

// Clear the characters and colors in a row on the screen
// ClEol( [nRow], [nCol] ) --> cNull
FUNC( CLEOL )
{
   GTCHECK( ctx, "CLEOL" );

   unsigned short row, col;
   int top, left;

   gtGetPos( &row, &col );
   top = ( int )parnintdef( ctx, 1, row );
   left = ( int )parnintdef( ctx, 2, col );
   screenFill( top, left, top, gtMaxCol(), clearColor, clearChar );
   retc( ctx, "" );
}

// Replace a color attribute in a screen region
// ClrArea( nTop, nLeft, nBottom, nRight, nColorAttr ) --> NIL
FUNC( CLRAREA )
{
   GTCHECK( ctx, "CLRAREA" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "CLRAREA" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "CLRAREA" );

   screenClrArea( ctx );
}

// Clear the screen and move the cursor to the top left corner
// Cls( ) --> NIL
FUNC( CLS )
{
   GTCHECK( ctx, "CLS" );

   screenCls( ctx );
}

// Clear the characters and colors in a screen area
// ClWin( [nTop], [nLeft], [nBottom], [nRight] ) --> cNull
FUNC( CLWIN )
{
   GTCHECK( ctx, "CLWIN" );

   unsigned short rect[4];

   screenRange( ctx, rect, 1, 1 );
   screenFill( rect[0], rect[1], rect[2], rect[3], clearColor, clearChar );
   retc( ctx, "" );
}

// Return the first command line argument (EXE file name)
// CmdArgArgV( ) --> cExeFile
FUNC( CMDARGARGV )
{
   commandArgValue( ctx, 0 );
}

// Convert a date to a character month name
// CMonth( dDate ) --> cMonth
FUNC( CMONTH )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "CMONTH" );

   int year, month, day;

   long julian = pardl( ctx, 1 );

   if( julian == 0 )
   {
      retc( ctx, "" );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retc( ctx, dateCMonth( month ) );
}

// Return the screen cursor column position
// Col( ) --> nCol
FUNC( COL )
{
   GTCHECK( ctx, "COL" );

   retni( ctx, Col() );
}

// Extract a color value from a color string; nColorIndex 0 is the first value
// ColorIndex( cColorString, nColorIndex ) --> cColorValue
FUNC( COLORINDEX )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "COLORINDEX" );

   screenColorIndex( ctx );
}

// Replace color attributes on the screen
// ColorRepl( [xNewColor], [xOldColor] ) --> cNull
FUNC( COLORREPL )
{
   GTCHECK( ctx, "COLORREPL" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "COLORREPL" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "COLORREPL" );

   screenColorRepl( ctx );
}

// Activate attribute in current color settings
// ColorSelect( nColorIndex ) --> NIL
FUNC( COLORSELECT )
{
   GTCHECK( ctx, "COLORSELECT" );

   ColorSelect( IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) );
   ret( ctx );
}

// Convert a color string to a numeric color attribute
// ColorToN( cColor ) --> nColorAttribute
FUNC( COLORTON )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "COLORTON" );

   int color = gtColorToN( parc( ctx, 1 ) );

   retni( ctx, IIF( color < 0, 0, color ) );
}

// Replace a color attribute in a screen area
// ColorWin( [nTop], [nLeft], [nBottom], [nRight], [xNewColor], [xOldColor] ) --> cNull
FUNC( COLORWIN )
{
   GTCHECK( ctx, "COLORWIN" );

   screenColorWin( ctx );
}

// Retrieve the version of the C compiler that built the xDev runtime
// Compiler( ) --> cCompilerVersion
FUNC( COMPILER )
{
   sysVersionOf( ctx, VERSION_COMPILER );
}

// Create the complement of a value of type C, D, L, M or N
// Complement( xValue ) --> xComplement
FUNC( COMPLEMENT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISLOG( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "COMPLEMENT" );

   textComplement( ctx );
}

// Calculate the cosine of an angle in radians
// Cos( nRadians ) --> nCosine
FUNC( COS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "COS" );

   mathRetnd( ctx, cos( parnd( ctx, 1 ) ), "COS" );
}

// Calculate the hyperbolic cosine
// CosH( nValue ) --> nHyperbolicCosine
FUNC( COSH )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "COSH" );

   mathRetnd( ctx, cosh( parnd( ctx, 1 ) ), "COSH" );
}

// Calculate the cotangent
// Cot( nAngle ) --> nCotangent
FUNC( COT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "COT" );

   mathRetnd( ctx, 1.0 / tan( parnd( ctx, 1 ) ), "COT" );
}

// Count a specified character on the left side of a string
// CountLeft( cString, [xChar] ) --> nCount
FUNC( COUNTLEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "COUNTLEFT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "COUNTLEFT" );

   UTF8_CHAR c;

   /* The count is a count of characters, c may be any UTF-8 character */
   ucharArg( ctx, 2, &c );
   retnint( ctx, ( int64_t )ucharRun( parc( ctx, 1 ), parclen( ctx, 1 ), &c, 0 ) );
}

// Count a specified character on the right side of a string
// CountRight( cString, [xChar] ) --> nCount
FUNC( COUNTRIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "COUNTRIGHT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "COUNTRIGHT" );

   UTF8_CHAR c;

   /* The count is a count of characters, c may be any UTF-8 character */
   ucharArg( ctx, 2, &c );
   retnint( ctx, ( int64_t )ucharRun( parc( ctx, 1 ), parclen( ctx, 1 ), &c, 1 ) );
}

// Calculate the checksum for a stream of data using the CRC 32 algorithm
// CRC32( cString ) --> nCRC32
FUNC( CRC32 )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CRC32" );

   retnint( ctx, textCheckSum( parc( ctx, 1 ), parclen( ctx, 1 ), 1 ) );
}

// Query or change the SET CENTURY setting
// CSetCent( [lNewMode] ) --> lOldMode
FUNC( CSETCENT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "CSETCENT" );

   retl( ctx, setCentury( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), -1 ) ) );
}

// Query or change the SET CURSOR setting
// CSetCurs( [lNewMode] ) --> lOldMode
FUNC( CSETCURS )
{
   GTCHECK( ctx, "CSETCURS" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "CSETCURS" );

   screenCSetCurs( ctx );
}

// Convert a value to a character string
// CStr( xValue ) --> cString
FUNC( CSTR )
{
   ARGCHECK( ctx, pcount( ctx ) >= 1, "CSTR" );

   size_t length;
   char *text = valToCStr( paritem( ctx, 1 ), &length );

   retclen_buffer( ctx, text, length );
}

// Convert a character string to an integer based on a bit pattern
// CToBit( cString, cBitPattern ) --> nInteger
FUNC( CTOBIT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) <= 64, "CTOBIT" );

   mathCToBit( ctx );
}

// Convert a date string to a date value
// CToD( cDate, [cFormat] ) --> dDate
FUNC( CTOD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CTOD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISCHAR( ctx, 2 ), "CTOD" );

   const char *format = IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), setDateFormat( NULL ) );

   retdl( ctx, dateUnformat( parc( ctx, 1 ), format ) );
}

// Return the number of a week day from its name
// CToDoW( cDayName ) --> nDayOfWeek
FUNC( CTODOW )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CTODOW" );

   retni( ctx, dateNameNumber( parc( ctx, 1 ), parclen( ctx, 1 ), dateCDOW, 7 ) );
}

// Convert an 8 byte string to a floating point number
// CToF( cFloat ) --> nNumber
FUNC( CTOF )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CTOF" );

   retnd( ctx, binFloat64( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Return the number of a month from its name
// CToMonth( cMonthName ) --> nMonth
FUNC( CTOMONTH )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CTOMONTH" );

   retni( ctx, dateNameNumber( parc( ctx, 1 ), parclen( ctx, 1 ), dateCMonth, 12 ) );
}

// Convert a string of digits to an integer of the specified base
// CToN( cDigits, [nBase], [lNegative] ) --> nInteger
FUNC( CTON )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CTON" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "CTON" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "CTON" );

   mathCToN( ctx );
}

// Return the current DOS directory
// CurDir( [cDrivespec] ) --> cDirectory
FUNC( CURDIR )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "CURDIR" );

   fsCurDirCall( ctx );
}

// (Windows only) Determine or change the current disk drive; Linux has no drives and gives ""
// CurDrive( [cNewDrive] ) --> cOldDrive
FUNC( CURDRIVE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "CURDRIVE" );

   fsCurDriveCall( ctx );
}

// Return the current directory with the drive and a trailing separator
// Cwd( ) --> cDirectory
FUNC( CWD )
{
   fsCwdCall( ctx );
}

// Return the system date as a date value
// Date( [nYear, nMonth, nDay] ) --> dDate
FUNC( DATE )
{
   if( pcount( ctx ) == 0 )
   {
      int year, month, day;

      dateToday( &year, &month, &day );
      retd( ctx, year, month, day );
   }
   else
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DATE" );
      ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "DATE" );
      ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "DATE" );
      retd( ctx, parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ) );
   }
}

// Return the day of the month as a numeric value
// Day( dDate ) --> nDay
FUNC( DAY )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "DAY" );

   int year, month, day;

   long julian = pardl( ctx, 1 );

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retni( ctx, day );
}

// Calculate the number of days from elapsed seconds
// Days( nSeconds ) --> nDays
FUNC( DAYS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DAYS" );

   retnint( ctx, ( int64_t )( parnd( ctx, 1 ) / 86400.0 ) );
}

// Return the number of days in a month
// DaysInMonth( nMonth, [lLeapYear] ) --> nDaysInMonth
FUNC( DAYSINMONTH )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DAYSINMONTH" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "DAYSINMONTH" );

   int64_t month = parnint( ctx, 1 );

   int leap = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );

   retni( ctx, IIF( month >= 1 && month <= 12, dateMonthDays( ( int )month, leap ), 0 ) );
}

// Return the number of days from the first of January to the beginning of a month
// DaysToMonth( nMonth, [lLeapYear] ) --> nDays
FUNC( DAYSTOMONTH )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DAYSTOMONTH" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "DAYSTOMONTH" );

   dateDaysToMonth( ctx );
}

// Assign a default value to a variable
// Default( @varName, xDefaultValue ) --> NIL
FUNC( DEFAULT )
{
   ARGCHECK( ctx, pcount( ctx ) >= 2, "DEFAULT" );

   sysDefault( ctx );
}

// Return a value, or the default when the value is NIL
// DefaultValue( xValue, xDefault ) --> xResult
FUNC( DEFAULTVALUE )
{
   ItemReturn( ctx, paritem( ctx, IIF( ARG_ISNIL( ctx, 1 ), 2, 1 ) ) );
}

// Return the SET DEFAULT directory
// DefPath( ) --> cDefaultPath
FUNC( DEFPATH )
{
   fsDefPathCall( ctx );
}

// Delete a file with error handling
// DeleteFile( cFileName ) --> nErrorCode
FUNC( DELETEFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DELETEFILE" );

   fsDeleteFileCall( ctx );
}

// Create a descending index key value
// Descend( exp ) --> ValueInverted
FUNC( DESCEND )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "DESCEND" );

   textDescend( ctx );
}

// Write a value to the current device
// DevOut( exp, [cColorString] ) --> NIL
FUNC( DEVOUT )
{
   /* With SET DEVICE TO PRINTER the value goes to the printer and no screen is needed */
   if( !printerDevice() )
      GTCHECK( ctx, "DEVOUT" );

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DEVOUT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "DEVOUT" );

   if( printerDevice() )
      printerOutCall( ctx, "", 0, "DEVOUT" );
   else
      dispOut( ctx, 1, "", 0, 2 );
}

// Write a value to the current device with 24-bit foreground and background colors
// DevOutExt( exp, nForeground, nBackground ) --> NIL
FUNC( DEVOUTEXT )
{
   /* With SET DEVICE TO PRINTER no screen is needed */
   if( !printerDevice() && !trueColorCheck( ctx, "DEVOUTEXT" ) )
      return;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DEVOUTEXT" );
   devOutExt( ctx, "", 0, 2, 3, "DEVOUTEXT" );
}

// Write a value to the current device using a picture clause
// DevOutPict( exp, cPicture, [cColorString] ) --> NIL
FUNC( DEVOUTPICT )
{
   if( !printerDevice() )
      GTCHECK( ctx, "DEVOUTPICT" );

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DEVOUTPICT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "DEVOUTPICT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "DEVOUTPICT" );

   if( printerDevice() )
      printerOutCall( ctx, parc( ctx, 2 ), parclen( ctx, 2 ), "DEVOUTPICT" );
   else
      dispOut( ctx, 1, parc( ctx, 2 ), parclen( ctx, 2 ), 3 );
}

// Write a value using a picture clause and 24-bit foreground and background colors
// DevOutPictExt( exp, cPicture, nForeground, nBackground ) --> NIL
FUNC( DEVOUTPICTEXT )
{
   int simple;

   if( !printerDevice() && !trueColorCheck( ctx, "DEVOUTPICTEXT" ) )
      return;

   simple = ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 );
   ARGCHECK( ctx, simple, "DEVOUTPICTEXT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "DEVOUTPICTEXT" );

   devOutExt( ctx, parc( ctx, 2 ), parclen( ctx, 2 ), 3, 4, "DEVOUTPICTEXT" );
}

// Move the cursor or printhead to a new position
// DevPos( nRow, nCol ) --> NIL
FUNC( DEVPOS )
{
   if( !printerDevice() )
      GTCHECK( ctx, "DEVPOS" );

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DEVPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "DEVPOS" );

   if( printerDevice() )
   {
      printerPosCall( ctx );
      return;
   }

   DevPos( parni( ctx, 1 ), parni( ctx, 2 ) );
   ret( ctx );
}

// Create missing directories in a path.
// DirBuild( cDir ) --> lOK
FUNC( DIRBUILD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRBUILD" );

   retl( ctx, fsDirBuild( parc( ctx, 1 ) ) );
}

// Change the current DOS directory
// DirChange( cDir ) --> nSuccess
FUNC( DIRCHANGE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRCHANGE" );

   retni( ctx, IIF( fsDirChange( parc( ctx, 1 ) ), 0, fsError() ) );
}

// Create an array of directory and file information
// Directory( cDirSpec, [cAttributes] ) --> aDirectory
FUNC( DIRECTORY )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRECTORY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "DIRECTORY" );

   fileDirectory( ctx->result, parc( ctx, 1 ), IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), "" ) );
}

// Load file information recursively into a two-dimensional array
// DirectoryRecurse( [cDirSpec], [cAttributes] ) --> aDirectory
FUNC( DIRECTORYRECURSE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "DIRECTORYRECURSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "DIRECTORYRECURSE" );

   const char *spec = IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), "*" );
   const char *attr = IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), "" );

   fileDirectoryRecurse( ctx->result, spec, attr );
}

// Check whether a directory exists.
// DirExists( cDir ) --> lExists
FUNC( DIREXISTS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIREXISTS" );

   fsDirExistsCall( ctx );
}

// Create a directory
// DIRMAKE( cNewDir ) --> nSuccess
FUNC( DIRMAKE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRMAKE" );

   retni( ctx, IIF( fsDirMake( parc( ctx, 1 ) ), 0, fsError() ) );
}

// Return the current directory
// DirName( [cDrive] ) --> cDirectory
FUNC( DIRNAME )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "DIRNAME" );

   fsDirNameCall( ctx );
}

// Remove a directory
// DirRemove( cDirName ) --> nSuccess
FUNC( DIRREMOVE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRREMOVE" );

   retni( ctx, IIF( fsDirRemove( parc( ctx, 1 ) ), 0, fsError() ) );
}

// Remove a directory with all its files and subdirectories; a link to a directory is removed, not
// followed. An empty name is an error, so the current directory is never emptied by mistake.
// DirRemoveAll( cDirName ) --> lSuccess
FUNC( DIRREMOVEALL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && parclen( ctx, 1 ) > 0, "DIRREMOVEALL" );

   retl( ctx, fsDirRemoveAll( parc( ctx, 1 ) ) );
}

// Change every / and \ of a path to the directory separator of the operating system
// DirSepToOS( cPath ) --> cPath
FUNC( DIRSEPTOOS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRSEPTOOS" );

   fsDirSepToOS( ctx );
}

// Return available, free, used or total disk space in bytes.
// DirSpace( cDir, [nInfoType := DISK_AVAIL] ) --> nBytes | -1
FUNC( DIRSPACE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRSPACE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "DIRSPACE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parni( ctx, 2 ) >= DISK_AVAIL, "DIRSPACE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parni( ctx, 2 ) <= DISK_TOTAL, "DIRSPACE" );

   retnint( ctx, fsDirSpace( parc( ctx, 1 ), parnidef( ctx, 2, DISK_AVAIL ) ) );
}

// Remove empty directories upwards without crossing the path root.
// DirUnbuild( cDir ) --> lOK
FUNC( DIRUNBUILD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DIRUNBUILD" );

   retl( ctx, fsDirUnbuild( parc( ctx, 1 ) ) );
}

// Change the current DOS disk drive
// DiskChange( cDrive ) --> lSuccess
FUNC( DISKCHANGE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "DISKCHANGE" );

   fsDiskChangeCall( ctx );
}

// Return the free storage space of a disk drive in bytes
// DiskFree( [cDrive] ) --> nFreeDiskSpace
FUNC( DISKFREE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "DISKFREE" );

   fsDiskFreeCall( ctx );
}

// Return the current DOS drive
// DiskName( ) --> cDrive
FUNC( DISKNAME )
{
   fsDiskNameCall( ctx );
}

// Return the space available on a specified disk
// DiskSpace( [nDrive] ) --> nBytes
FUNC( DISKSPACE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "DISKSPACE" );

   fsDiskSpaceCall( ctx );
}

// Return the total storage space of a disk drive in bytes
// DiskTotal( [cDrive] ) --> nTotalBytes
FUNC( DISKTOTAL )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "DISKTOTAL" );

   fsDiskTotalCall( ctx );
}

// Return the used storage space of a disk drive in bytes
// DiskUsed( [cDrive] ) --> nUsedDiskSpace
FUNC( DISKUSED )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "DISKUSED" );

   fsDiskUsedCall( ctx );
}

// Begin buffering screen output
// DispBegin( ) --> NIL
FUNC( DISPBEGIN )
{
   GTCHECK( ctx, "DISPBEGIN" );

   DispBegin();
}

// Display a box on the screen
// DispBox( nTop, nLeft, nBottom, nRight, [cnBoxString], [cColorString] ) --> NIL
FUNC( DISPBOX )
{
   GTCHECK( ctx, "DISPBOX" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && parnd( ctx, 1 ) >= 0 && parnd( ctx, 1 ) <= USHRT_MAX, "DISPBOX" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && parnd( ctx, 2 ) >= 0 && parnd( ctx, 2 ) <= USHRT_MAX, "DISPBOX" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && parnd( ctx, 3 ) >= 0 && parnd( ctx, 3 ) <= USHRT_MAX, "DISPBOX" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && parnd( ctx, 4 ) >= 0 && parnd( ctx, 4 ) <= USHRT_MAX, "DISPBOX" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "DISPBOX" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ), "DISPBOX" );

   screenDispBox( ctx );
}

// Display a box with 24-bit foreground and background colors
// DispBoxExt( nTop, nLeft, nBottom, nRight, [cnBoxString], nForeground, nBackground ) --> NIL
FUNC( DISPBOXEXT )
{
   uint32_t foreground, background;

   if( !trueColorCheck( ctx, "DISPBOXEXT" ) )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && parnd( ctx, 1 ) >= 0 && parnd( ctx, 1 ) <= USHRT_MAX, "DISPBOXEXT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && parnd( ctx, 2 ) >= 0 && parnd( ctx, 2 ) <= USHRT_MAX, "DISPBOXEXT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && parnd( ctx, 3 ) >= 0 && parnd( ctx, 3 ) <= USHRT_MAX, "DISPBOXEXT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && parnd( ctx, 4 ) >= 0 && parnd( ctx, 4 ) <= USHRT_MAX, "DISPBOXEXT" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "DISPBOXEXT" );
   if( !rgbArg( ctx, 6, "DISPBOXEXT", &foreground ) || !rgbArg( ctx, 7, "DISPBOXEXT", &background ) )
      return;

   screenDispBoxExt( ctx, foreground, background );
}

// Return the number of pending DISPEND( ) requests
// DispCount( ) --> nDispCount
FUNC( DISPCOUNT )
{
   GTCHECK( ctx, "DISPCOUNT" );

   retni( ctx, DispCount() );
}

// Display buffered screen updates
// DispEnd( ) --> NIL
FUNC( DISPEND )
{
   GTCHECK( ctx, "DISPEND" );

   DispEnd();
}

// Write a value to the display
// DispOut( exp, [cColorString] ) --> NIL
FUNC( DISPOUT )
{
   GTCHECK( ctx, "DISPOUT" );

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DISPOUT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "DISPOUT" );

   dispOut( ctx, 1, "", 0, 2 );
}

// Display a value on the screen at a certain position
// DispOutAt( nRow, nCol, expression, [cColor], [lSetPos] ) --> NIL
FUNC( DISPOUTAT )
{
   GTCHECK( ctx, "DISPOUTAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && parnd( ctx, 1 ) >= 0 && parnd( ctx, 1 ) <= USHRT_MAX, "DISPOUTAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && parnd( ctx, 2 ) >= 0 && parnd( ctx, 2 ) <= USHRT_MAX, "DISPOUTAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ) || ARG_ISDATE( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "DISPOUTAT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "DISPOUTAT" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "DISPOUTAT" );

   screenDispOutAt( ctx );
}

// Display a value at a position with 24-bit foreground and background colors
// DispOutAtExt( nRow, nCol, exp, nForeground, nBackground, [lSetPos] ) --> NIL
FUNC( DISPOUTATEXT )
{
   uint32_t foreground, background;
   int simple;

   if( !trueColorCheck( ctx, "DISPOUTATEXT" ) )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && parnd( ctx, 1 ) >= 0 && parnd( ctx, 1 ) <= USHRT_MAX, "DISPOUTATEXT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && parnd( ctx, 2 ) >= 0 && parnd( ctx, 2 ) <= USHRT_MAX, "DISPOUTATEXT" );
   simple = ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ) || ARG_ISDATE( ctx, 3 ) || ARG_ISLOG( ctx, 3 );
   ARGCHECK( ctx, simple, "DISPOUTATEXT" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISLOG( ctx, 6 ), "DISPOUTATEXT" );

   if( !rgbArg( ctx, 4, "DISPOUTATEXT", &foreground ) || !rgbArg( ctx, 5, "DISPOUTATEXT", &background ) )
      return;

   screenDispOutAtExt( ctx, foreground, background );
}

// Toggle the update of the screen cursor by DispOutAt()
// DispOutAtSetPos( [lNewSetting] ) --> lOldSetting
FUNC( DISPOUTATSETPOS )
{
   GTCHECK( ctx, "DISPOUTATSETPOS" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DISPOUTATSETPOS" );
   retl( ctx, dispOutAtSetPos );
   if( ARG_ISLOG( ctx, 1 ) )
      dispOutAtSetPos = parl( ctx, 1 );
}

// Write a value with 24-bit foreground and background colors
// DispOutExt( exp, nForeground, nBackground ) --> NIL
FUNC( DISPOUTEXT )
{
   if( !trueColorCheck( ctx, "DISPOUTEXT" ) )
      return;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DISPOUTEXT" );
   dispOutExt( ctx, "", 0, 2, 3, "DISPOUTEXT" );
}

// Format a date as "dd. Month yyyy"
// DMY( [dDate], [lPeriod] ) --> cDate
FUNC( DMY )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "DMY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "DMY" );

   dateDMY( ctx );
}

// Convert a date value to a numeric day of the week
// DoW( dDate ) --> nDay
FUNC( DOW )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "DOW" );

   long julian = pardl( ctx, 1 );

   retni( ctx, IIF( julian != 0, dateJulianDOW( julian ), 0 ) );
}

// Return the day number of a date in its year
// DoY( [dDate] ) --> nDayOfYear
FUNC( DOY )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "DOY" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retnint( ctx, julian - dateEncode( year, 1, 1 ) + 1 );
}

// Convert a date value to a character string
// DToC( dDate ) --> cDate
FUNC( DTOC )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "DTOC" );

   char buffer[13];

   dateFormat( pards( ctx, 1 ), buffer, setDateFormat( NULL ) );
   retc( ctx, buffer );
}

// Convert degrees to radians
// DToR( nDegrees ) --> nRadians
FUNC( DTOR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "DTOR" );

   mathRetnd( ctx, mathDegToRad( parnd( ctx, 1 ) ), "DTOR" );
}

// Convert a date value to a string formatted as yyyymmdd
// DToS( dDate ) --> cDate
FUNC( DTOS )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "DTOS" );

   retclen( ctx, pards( ctx, 1 ), 8 );
}

// Calculate the time elapsed between a start and an end time
// ElapTime( cStartTime, cEndTime ) --> cElapsedTime
FUNC( ELAPTIME )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "ELAPTIME" );

   double start = timeToSeconds( parc( ctx, 1 ), parclen( ctx, 1 ) );
   double end = timeToSeconds( parc( ctx, 2 ), parclen( ctx, 2 ) );

   if( start < 0 || end < 0 )
   {
      retc( ctx, "" );
      return;
   }

   timeReturn( ctx, IIF( end < start, end + 86400 - start, end - start ), 0 );
}

// Determine if the result of an expression is empty
// Empty( exp ) --> lEmpty
FUNC( EMPTY )
{
   ItemEmpty( ctx );
}

// Select the enhanced color of SetColor()
// Enhanced( ) --> cNull
FUNC( ENHANCED )
{
   GTCHECK( ctx, "ENHANCED" );

   gtColorSelect( 1 );
   retc( ctx, "" );
}

// Return the platform end-of-line sequence, or the one used in cText
// (CRLF before LF before CR; the platform one when cText has none)
// Eol( [cText] ) --> cEol
FUNC( EOL )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISCHAR( ctx, 1 ), "EOL" );

   retc( ctx, IIF( pcount( ctx ) >= 1, eolDetect( parc( ctx, 1 ), parclen( ctx, 1 ) ), eol() ) );
}

// Return the date of the last day of a month
// EoM( [dDate] ) --> dLastDayOfMonth
FUNC( EOM )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "EOM" );

   dateEnd( ctx, 0 );
}

// Return the date of the last day of a quarter
// EoQ( [dDate] ) --> dEndOfQuarter
FUNC( EOQ )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "EOQ" );

   dateEnd( ctx, 1 );
}

// Return the date of the last day of a year
// EoY( [dDate] ) --> dLastDayOfYear
FUNC( EOY )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "EOY" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retdl( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retdl( ctx, dateEncode( year, 12, 31 ) );
}

// Post a code block to execute when a runtime error occurs
// ErrorBlock( [bErrorHandler] ) --> bCurrentErrorHandler
FUNC( ERRORBLOCK )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISBLOCK( ctx, 1 ), "ERRORBLOCK" );

   errorErrorBlock( ctx );
}

// Set the xDev return code
// ErrorLevel( [nNewReturnCode] ) --> nCurrentReturnCode
FUNC( ERRORLEVEL )
{
   int previous = errorLevelGet();

   ARGCHECK_OPT( ctx, 1, ARG_ISNUM( ctx, 1 ), "ERRORLEVEL" );

   if( pcount( ctx ) >= 1 )
      errorLevelSet( parni( ctx, 1 ) );

   retni( ctx, previous );
}

// Evaluate a code block
// Eval( bBlock, [BlockArg list] ) --> LastBlockValue
FUNC( EVAL )
{
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ), "EVAL" );

   const ARG *args = IIF( pcount( ctx ) > 1, ctx->args + 1, NULL );

   evalBlock( ctx, ctx->result, paritem( ctx, 1 ), pcount( ctx ) - 1, args );
}

// Return the executable file name of the application
// ExeName( ) --> cExeFileName
FUNC( EXENAME )
{
   fsExeNameCall( ctx );
}

// Calculate e**x
// Exp( nExponent ) --> nAntilogarithm
FUNC( EXP )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "EXP" );

   retnd( ctx, exp( parnd( ctx, 1 ) ) );
}

// Insert characters between all characters of a string
// Expand( cString, [nCount], [xChar] ) --> cResult
FUNC( EXPAND )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "EXPAND" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "EXPAND" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "EXPAND" );

   textExpand( ctx );
}

// Calculate the exponent of a floating point number
// Exponent( nFloat ) --> nExponent
FUNC( EXPONENT )
{
   int exponent = 0;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "EXPONENT" );

   /* A frexp() mantissa is from 0.5 to 1, an xBase one from 1 to 2 */
   if( parnd( ctx, 1 ) != 0.0 )
   {
      frexp( parnd( ctx, 1 ), &exponent );
      --exponent;
   }

   retni( ctx, exponent );
}

// Convert a numeric value to a 4 byte IEEE single precision float
// F2Bin( nNumber ) --> cFloat
FUNC( F2BIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "F2BIN" );

   binRetFloat32( ctx, parnd( ctx, 1 ) );
}

// Calculate the factorial of a number
// Fact( nInteger ) --> nFactorial
FUNC( FACT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FACT" );

   mathFact( ctx );
}

// Convert degrees Celsius to Fahrenheit
// Fahrenheit( nCelsius ) --> nFahrenheit
FUNC( FAHRENHEIT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FAHRENHEIT" );

   mathRetnd( ctx, parnd( ctx, 1 ) * 9.0 / 5.0 + 32.0, "FAHRENHEIT" );
}

// Count the characters in a text file, ignoring white space characters
// FCharCount( cFileName ) --> nCharCount
FUNC( FCHARCOUNT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FCHARCOUNT" );

   fsCountCall( ctx, 1 );
}

// Close an open binary file and write DOS buffers to disk
// FClose( nHandle ) --> lError
FUNC( FCLOSE )
{
   retl( ctx, fsClose( parnint( ctx, 1 ) ) );
}

// Force a disk write
// FCommit( nFileHandle ) --> NIL
FUNC( FCOMMIT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FCOMMIT" );

   fsCommitCall( ctx );
}

// Create and/or truncate a binary file to zero-length
// FCreate( cFile, [nAttribute] ) --> nHandle
FUNC( FCREATE )
{
   retnint( ctx, fsCreate( parc( ctx, 1 ), parnidef( ctx, 2, FC_NORMAL ) ) );
}

// Delete a file from disk
// FErase( cFile ) --> nSuccess
FUNC( FERASE )
{
   retni( ctx, IIF( fsDelete( parc( ctx, 1 ) ), 0, F_ERROR ) );
}

// Test for errors after a binary file operation
// FError( ) --> nErrorCode
FUNC( FERROR )
{
   retni( ctx, fsError() );
}

// Determine if files exist in the default directory or path
// File( cFilespec ) --> lExists
FUNC_ALIAS( FILE, XDEV_FILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILE" );

   retl( ctx, fileFind( parc( ctx, 1 ) ) );
}

// Append the contents of one file to another
// FileAppend( cSourceFile, cTargetFile ) --> nBytesAdded
FUNC( FILEAPPEND )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "FILEAPPEND" );

   fileAppendCall( ctx );
}

// Return the attributes of a file
// FileAttr( cFileName ) --> nAttributes
FUNC( FILEATTR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEATTR" );

   fileAttrCall( ctx );
}

// Close the file handle shared by its references.
// FileClose( pHandle ) --> lOK
FUNC( FILECLOSE )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILECLOSE" );

   retl( ctx, fileClose( paritem( ctx, 1 ) ) );
}

// Synchronize file data with storage.
// FileCommit( pHandle ) --> lOK
FUNC( FILECOMMIT )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILECOMMIT" );

   retl( ctx, fileCommit( paritem( ctx, 1 ) ) );
}

// Query or configure the local file handle.
// FileConfig( pHandle, nSet, [xValue] ) --> xResult
FUNC( FILECONFIG )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILECONFIG" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILECONFIG" );

   fileConfigCall( ctx );
}

// Copy a file, replacing the destination.
// FileCopy( cSource, cTarget ) --> nResult
FUNC( FILECOPY )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILECOPY" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILECOPY" );

   retni( ctx, IIF( fileCopy( parc( ctx, 1 ), parc( ctx, 2 ) ), 0, -1 ) );
}

// Copy a file with optional progress reporting and timestamp preservation.
// FileCopyEx( cSource, cTarget, [nBufSize := 65536], [lKeepTime := .T.], [bProgress] ) --> nResult
FUNC( FILECOPYEX )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILECOPYEX" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILECOPYEX" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ( ARG_ISNUM( ctx, 3 ) && parnint( ctx, 3 ) > 0 ), "FILECOPYEX" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ( uint64_t )parnint( ctx, 3 ) <= SIZE_MAX, "FILECOPYEX" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "FILECOPYEX" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISBLOCK( ctx, 5 ), "FILECOPYEX" );

   fileCopyExCall( ctx );
}

// Return the date of a file
// FileDate( cFileName ) --> dDate
FUNC( FILEDATE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEDATE" );

   fileDateCall( ctx );
}

// Delete files specified by a file mask and file attributes
// FileDelete( cFileMask, [nAttributes] ) --> lDeleted
FUNC( FILEDELETE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEDELETE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "FILEDELETE" );

   /* .T. when at least one file was deleted, nAttributes adds the hidden (2) and system (4) files */
   retl( ctx, fsDeleteMask( parc( ctx, 1 ), ( int )parnintdef( ctx, 2, 0 ) ) > 0 );
}

// Check whether the file position has reached or passed the end.
// FileEof( pHandle ) --> lEOF
FUNC( FILEEOF )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEEOF" );

   retl( ctx, fileEof( paritem( ctx, 1 ) ) );
}

// Return the last file-operation error without clearing it.
// FileError( ) --> nError
FUNC( FILEERROR )
{
   retni( ctx, fsError() );
}

// Check whether a regular file exists at the supplied path.
// FileExists( cFileName, [@cResolved] ) --> lExists
FUNC( FILEEXISTS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEEXISTS" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISBYREF( ctx, 2 ), "FILEEXISTS" );

   fileExistsCall( ctx );
}

// Write the buffers of the file to the disk, as FileCommit(). The runtime itself buffers nothing
// FileFlush( pHandle, [lDirtyOnly := .F.] ) --> lOK
FUNC( FILEFLUSH )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEFLUSH" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "FILEFLUSH" );

   retl( ctx, fileCommit( paritem( ctx, 1 ) ) );
}

// Return the borrowed operating-system file handle.
// FileHandle( pHandle ) --> nOsHandle | -1
FUNC( FILEHANDLE )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEHANDLE" );

   retnint( ctx, fileHandle( paritem( ctx, 1 ) ) );
}

// Test EOF on a borrowed numeric file handle
// FileHandleEof( nHandle ) --> lEof
FUNC( FILEHANDLEEOF )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FILEHANDLEEOF" );

   fileHandleEofCall( ctx );
}

// Check whether the path uses the local file driver.
// FileIsLocal( cFileName ) --> lLocal
FUNC( FILEISLOCAL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEISLOCAL" );

   fileIsLocalCall( ctx );
}

// Create a hard link to an existing file.
// FileLink( cExisting, cNewName ) --> nResult
FUNC( FILELINK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILELINK" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILELINK" );

   retni( ctx, IIF( fsLink( parc( ctx, 1 ), parc( ctx, 2 ) ), 0, -1 ) );
}

// Read the target stored in a symbolic link.
// FileLinkRead( cFileName ) --> cTarget | ""
FUNC( FILELINKREAD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILELINKREAD" );

   fileLinkReadCall( ctx );
}

// Create a symbolic link to a file or directory.
// FileLinkSym( cTarget, cNewName, [lDir := .F.] ) --> nResult
FUNC( FILELINKSYM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILELINKSYM" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILELINKSYM" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "FILELINKSYM" );

   retni( ctx, IIF( fsLinkSym( parc( ctx, 1 ), parc( ctx, 2 ), parldef( ctx, 3, 0 ) ), 0, -1 ) );
}

// Load file bytes into a string, optionally limiting the size.
// FileLoad( cFileName, [nMaxSize] ) --> cData | NIL
FUNC( FILELOAD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILELOAD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) >= 0 ), "FILELOAD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( uint64_t )parnint( ctx, 2 ) < SIZE_MAX, "FILELOAD" );

   fileLoadCall( ctx );
}

// Lock a byte range for exclusive or shared access.
// FileLock( pHandle, nStart, nLen, [nType := FLX_EXCLUSIVE + FLX_NO_WAIT] ) --> lOK
FUNC( FILELOCK )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILELOCK" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILELOCK" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "FILELOCK" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "FILELOCK" );

   int type = parnidef( ctx, 4, FLX_EXCLUSIVE | FLX_NO_WAIT );

   retl( ctx, fileLock( paritem( ctx, 1 ), parnint( ctx, 2 ), parnint( ctx, 3 ), type, 0 ) );
}

// Check a byte range for a conflicting lock.
// FileLockTest( pHandle, nStart, nLen, [nType := FLX_EXCLUSIVE] ) --> nPID | 0 | -1
FUNC( FILELOCKTEST )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILELOCKTEST" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILELOCKTEST" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "FILELOCKTEST" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "FILELOCKTEST" );

   int type = parnidef( ctx, 4, FLX_EXCLUSIVE );

   retnint( ctx, fileLockTest( paritem( ctx, 1 ), parnint( ctx, 2 ), parnint( ctx, 3 ), type ) );
}

// Move a file, replacing the destination.
// FileMove( cSource, cTarget ) --> nResult
FUNC( FILEMOVE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEMOVE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILEMOVE" );

   retni( ctx, IIF( fileMove( parc( ctx, 1 ), parc( ctx, 2 ) ), 0, -1 ) );
}

// Check whether a filesystem entry exists.
// FileNameExists( cName ) --> lExists
FUNC( FILENAMEEXISTS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILENAMEEXISTS" );

   fileNameExistsCall( ctx );
}

// Open an existing file and return a managed handle.
// FileOpen( cFileName, [nMode := FO_READ + FO_COMPAT] ) --> pHandle | NIL
FUNC( FILEOPEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEOPEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "FILEOPEN" );

   fileOpenCall( ctx );
}

// Parse a CSV file into an array of records
// FileParse( cFileName, [cDelimiter] ) --> aRecords
FUNC( FILEPARSE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEPARSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) == 1 ), "FILEPARSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parc( ctx, 2 )[0] != '"', "FILEPARSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parc( ctx, 2 )[0] != '\r', "FILEPARSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parc( ctx, 2 )[0] != '\n', "FILEPARSE" );

   fileParseCall( ctx );
}

// Read bytes into a string passed by reference.
// FileRead( pHandle, @cBuffer, [nToRead], [nTimeOut := -1] ) --> nRead | -1
FUNC( FILEREAD )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEREAD" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILEREAD" );
   ARGCHECK( ctx, ARG_ISBYREF( ctx, 2 ), "FILEREAD" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FILEREAD" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "FILEREAD" );

   fileReadCall( ctx );
}

// Read bytes at an offset and preserve the file position.
// FileReadAt( pHandle, @cBuffer, nToRead, nOffset ) --> nRead | -1
FUNC( FILEREADAT )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEREADAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILEREADAT" );
   ARGCHECK( ctx, ARG_ISBYREF( ctx, 2 ), "FILEREADAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "FILEREADAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ), "FILEREADAT" );

   fileReadAtCall( ctx );
}

// Read an INI file into nested hashes
// FileReadIni( cFileName, [lCaseSens], [cDelimiters], [lAutoMain] ) --> hData | NIL
FUNC( FILEREADINI )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEREADINI" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "FILEREADINI" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ( ARG_ISCHAR( ctx, 3 ) && parclen( ctx, 3 ) > 0 ), "FILEREADINI" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "FILEREADINI" );

   fileReadIniCall( ctx );
}

// Read up to the requested number of bytes into a new string.
// FileReadLen( pHandle, nToRead, [nTimeOut := -1] ) --> cBuffer
FUNC( FILEREADLEN )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEREADLEN" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILEREADLEN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FILEREADLEN" );

   fileReadLenCall( ctx );
}

// Rename a file without replacing an existing destination.
// FileRename( cSource, cTarget ) --> nResult
FUNC( FILERENAME )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILERENAME" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILERENAME" );

   retni( ctx, IIF( fileRename( parc( ctx, 1 ), parc( ctx, 2 ) ), 0, -1 ) );
}

// Write a string to a file, replacing its contents.
// FileSave( cFileName, cData ) --> lOK
FUNC( FILESAVE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILESAVE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILESAVE" );

   retl( ctx, fileSave( parc( ctx, 1 ), parc( ctx, 2 ), parclen( ctx, 2 ) ) );
}

// Set the file position and return the resulting offset.
// FileSeek( pHandle, nOffset, [nWhence := FS_SET] ) --> nPosition | -1
FUNC( FILESEEK )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILESEEK" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILESEEK" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FILESEEK" );

   retnint( ctx, fileSeek( paritem( ctx, 1 ), parnint( ctx, 2 ), parnidef( ctx, 3, FS_SET ) ) );
}

// Set INI line and inline comment markers
// FileSetIniComment( cLineComment, cInlineComment ) --> NIL
FUNC( FILESETINICOMMENT )
{
   int i;

   for( i = 1; i <= 2; ++i )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, i ) && parclen( ctx, i ) <= 1, "FILESETINICOMMENT" );
      ARGCHECK( ctx, parclen( ctx, i ) == 0 || parc( ctx, i )[0] != '\0', "FILESETINICOMMENT" );
      ARGCHECK( ctx, parclen( ctx, i ) == 0 || parc( ctx, i )[0] != '\r', "FILESETINICOMMENT" );
      ARGCHECK( ctx, parclen( ctx, i ) == 0 || parc( ctx, i )[0] != '\n', "FILESETINICOMMENT" );
      ARGCHECK( ctx, parclen( ctx, i ) == 0 || parc( ctx, i )[0] != '"', "FILESETINICOMMENT" );
   }

   fileIniCommentsCall( ctx );
}

// Return the file size without changing its position.
// FileSize( pHandle | cFileName, [lUseDirEntry := .T.] ) --> nBytes | -1
FUNC( FILESIZE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILESIZE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "FILESIZE" );

   retnint( ctx, fileSize( paritem( ctx, 1 ), parldef( ctx, 2, 1 ) ) );
}

// Retrieve information about a single file
// FileStats( cFileName, [@cFileAttr], [@nFileSize], [@dCreateDate], [@nCreateTime], [@dChangeDate], [@nChangeTime] ) --> lSuccess
FUNC( FILESTATS )
{
   int i;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILESTATS" );
   for( i = 2; i <= 7; ++i )
      ARGCHECK_OPT( ctx, i, ARG_ISNIL( ctx, i ) || ARG_ISBYREF( ctx, i ), "FILESTATS" );

   fsStatsCall( ctx );
}

// Read a string from a file beginning at a specified offset
// FileStr( cFileName, [nBytes], [nStart], [lCtrl_Z] ) --> cString
FUNC( FILESTR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILESTR" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "FILESTR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FILESTR" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "FILESTR" );

   fileStrCall( ctx );
}

// Create and open a temporary file, returning its name by reference.
// FileTemp( @cFileName, [cDir], [cPrefix], [cExt], [nAttr := FC_NORMAL] ) --> pHandle | NIL
FUNC( FILETEMP )
{
   ARGCHECK( ctx, ARG_ISBYREF( ctx, 1 ), "FILETEMP" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "FILETEMP" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "FILETEMP" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "FILETEMP" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "FILETEMP" );

   fileTempCall( ctx );
}

// Operate on the selected text file area
// FileTextEof( ) --> lEof
FUNC( FILETEXTEOF )
{
   fileTextCall( ctx, 2 );
}

// Operate on the selected text file area
// FileTextGoBottom( ) --> NIL
FUNC( FILETEXTGOBOTTOM )
{
   fileTextCall( ctx, 4 );
}

// Operate on the selected text file area
// FileTextGoto( nLine ) --> NIL
FUNC( FILETEXTGOTO )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FILETEXTGOTO" );
   ARGCHECK( ctx, !IS_DOUBLE( paritem( ctx, 1 ) ) || parnd( ctx, 1 ) >= -0x1p63, "FILETEXTGOTO" );
   ARGCHECK( ctx, !IS_DOUBLE( paritem( ctx, 1 ) ) || parnd( ctx, 1 ) < 0x1p63, "FILETEXTGOTO" );

   fileTextCall( ctx, 5 );
}

// Operate on the selected text file area
// FileTextGoTop( ) --> NIL
FUNC( FILETEXTGOTOP )
{
   fileTextCall( ctx, 3 );
}

// Operate on the selected text file area
// FileTextInfo( ) --> aInfo
FUNC( FILETEXTINFO )
{
   fileTextCall( ctx, 9 );
}

// Operate on the selected text file area
// FileTextLastRec( ) --> nLineCount
FUNC( FILETEXTLASTREC )
{
   fileTextCall( ctx, 8 );
}

// Operate on the selected text file area
// FileTextReadAndSkip( ) --> cRecord
FUNC( FILETEXTREADANDSKIP )
{
   fileTextCall( ctx, 11 );
}

// Operate on the selected text file area
// FileTextReadLn( ) --> cLine
FUNC( FILETEXTREADLN )
{
   fileTextCall( ctx, 10 );
}

// Operate on the selected text file area
// FileTextRecNo( ) --> nLineNumber
FUNC( FILETEXTRECNO )
{
   fileTextCall( ctx, 7 );
}

// Operate on the selected text file area
// FileTextSelect( [nNewArea] ) --> nOldArea
FUNC( FILETEXTSELECT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ( ARG_ISNUM( ctx, 1 ) && parnd( ctx, 1 ) >= 0 ), "FILETEXTSELECT" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || parnd( ctx, 1 ) <= 10, "FILETEXTSELECT" );

   fileTextCall( ctx, 1 );
}

// Operate on the selected text file area
// FileTextSkip( [nLines] ) --> NIL
FUNC( FILETEXTSKIP )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "FILETEXTSKIP" );

   int whole = ARG_ISNIL( ctx, 1 ) || !IS_DOUBLE( paritem( ctx, 1 ) );

   ARGCHECK_OPT( ctx, 1, whole || parnd( ctx, 1 ) >= -0x1p63, "FILETEXTSKIP" );
   ARGCHECK_OPT( ctx, 1, whole || parnd( ctx, 1 ) < 0x1p63, "FILETEXTSKIP" );

   fileTextCall( ctx, 6 );
}

// Operate on the selected text file area
// FileTextUse( [cFileName], [nMode] ) --> nBorrowedHandle
FUNC( FILETEXTUSE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "FILETEXTUSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "FILETEXTUSE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( parni( ctx, 2 ) & 3 ) != FO_WRITE, "FILETEXTUSE" );

   fileTextCall( ctx, 0 );
}

// Return the change time of a file
// FileTime( cFileName ) --> cFileTime
FUNC( FILETIME )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILETIME" );

   fileTimeCall( ctx );
}

// Read the modification time in milliseconds since the Unix epoch.
// FileTimeGet( cFileName, @nTimeMs ) --> lOK
FUNC( FILETIMEGET )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILETIMEGET" );
   ARGCHECK( ctx, ARG_ISBYREF( ctx, 2 ), "FILETIMEGET" );

   fileTimeGetCall( ctx );
}

// Set the modification time in milliseconds since the Unix epoch.
// FileTimeSet( cFileName, nTimeMs ) --> lOK
FUNC( FILETIMESET )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILETIMESET" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILETIMESET" );

   retl( ctx, fsTimeSet( parc( ctx, 1 ), parnint( ctx, 2 ) ) );
}

// Set the file length without changing its position.
// FileTrunc( pHandle, [nOffset := 0] ) --> lOK
FUNC( FILETRUNC )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILETRUNC" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "FILETRUNC" );

   retl( ctx, fileTrunc( paritem( ctx, 1 ), parnintdef( ctx, 2, 0 ) ) );
}

// Release a lock on a byte range.
// FileUnlock( pHandle, nStart, nLen ) --> lOK
FUNC( FILEUNLOCK )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEUNLOCK" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "FILEUNLOCK" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "FILEUNLOCK" );

   retl( ctx, fileLock( paritem( ctx, 1 ), parnint( ctx, 2 ), parnint( ctx, 3 ), 0, 1 ) );
}

// Test if a string contains a valid file name
// FileValid( cFileName, [nMaxName], [nMaxExtension], [lNoExtension], [lSpaces] ) --> lIsValid
FUNC( FILEVALID )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FILEVALID" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "FILEVALID" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FILEVALID" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "FILEVALID" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "FILEVALID" );

   int64_t maxName = parnintdef( ctx, 2, 0 );
   int64_t maxExt = parnintdef( ctx, 3, 0 );
   int noExt = parl( ctx, 4 );
   int spaces = parldef( ctx, 5, 1 );

   /* The rules of the system, nMaxName and nMaxExtension limit the lengths only when given, spaces are allowed */
   retl( ctx, fsNameValid( parc( ctx, 1 ), parclen( ctx, 1 ), maxName, maxExt, noExt, spaces ) );
}

// Write bytes from a string at the current file position.
// FileWrite( pHandle, cBuffer, [nToWrite], [nTimeOut := -1] ) --> nWritten | -1
FUNC( FILEWRITE )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEWRITE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILEWRITE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FILEWRITE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "FILEWRITE" );

   fileWriteCall( ctx );
}

// Write bytes at an offset and preserve the file position.
// FileWriteAt( pHandle, cBuffer, nToWrite, nOffset ) --> nWritten | -1
FUNC( FILEWRITEAT )
{
   ARGCHECK( ctx, ItemGetPtrGC( paritem( ctx, 1 ), &fileGC ) != NULL, "FILEWRITEAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "FILEWRITEAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "FILEWRITEAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ), "FILEWRITEAT" );

   fileWriteAtCall( ctx );
}

// Write INI configuration from a hash
// FileWriteIni( cFileName, hData, [cCommentBegin], [cCommentEnd], [lAutoMain] ) --> lSuccess
FUNC( FILEWRITEINI )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISHASH( ctx, 2 ), "FILEWRITEINI" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "FILEWRITEINI" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "FILEWRITEINI" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "FILEWRITEINI" );

   fileWriteIniCall( ctx );
}

// Return function key name
// FKLabel( nFunctionKey ) --> cKeyLabel
FUNC( FKLABEL )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FKLABEL" );

   int64_t key = parnint( ctx, 1 );

   retc( ctx, FkLabel( IIF( key >= 1 && key <= 40, ( int )key, 0 ) ) );
}

// Return number of function keys as a constant
// FKMax( ) --> nFunctionKeys
FUNC( FKMAX )
{
   retni( ctx, FkMax() );
}

// Count the lines in a text file
// FLineCount( cFileName ) --> nLineCount
FUNC( FLINECOUNT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FLINECOUNT" );

   fsCountCall( ctx, 0 );
}

// Round a number toward negative infinity
// Floor( nValue ) --> nInteger
FUNC( FLOOR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FLOOR" );

   mathRetnd( ctx, floor( parnd( ctx, 1 ) ), "FLOOR" );
}

// Compose a file name from individual components
// FNameMerge( [cPath], [cFileName], [cExtension] ) --> cResult
FUNC( FNAMEMERGE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "FNAMEMERGE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "FNAMEMERGE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "FNAMEMERGE" );

   fsNameMergeCall( ctx );
}

// Split a file name into individual components
// FNameSplit( cString, [@cPath], [@cFileName], [@cExtension] ) --> NIL
FUNC( FNAMESPLIT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FNAMESPLIT" );

   fsFNameSplitCall( ctx );
}

// Open a binary file
// FOpen( cFile, [nMode] ) --> nHandle
FUNC( FOPEN )
{
   retnint( ctx, fsOpen( parc( ctx, 1 ), parnidef( ctx, 2, FO_READ | FO_COMPAT ) ) );
}

// Parse one line of delimited text into an array
// FParseLine( cTextLine, [cDelimiter] ) --> aTextFields
FUNC( FPARSELINE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FPARSELINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) == 1 ), "FPARSELINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parc( ctx, 2 )[0] != '"', "FPARSELINE" );

   fsParseLineCall( ctx );
}

// Read characters from a binary file into a buffer variable
// FRead( nHandle, @cBufferVar, nBytes ) --> nBytes
FUNC( FREAD )
{
   fsFReadCall( ctx );
}

// Extract the next line from a text file
// FReadLine( nFileHandle, @cLine, [caEndOfLine], [nLineLength] ) --> nReturn
FUNC( FREADLINE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISBYREF( ctx, 2 ), "FREADLINE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISARRAY( ctx, 3 ), "FREADLINE" );
   ARGCHECK_OPT( ctx, 3, !ARG_ISCHAR( ctx, 3 ) || parclen( ctx, 3 ) > 0, "FREADLINE" );
   ARGCHECK_OPT( ctx, 3, !ARG_ISARRAY( ctx, 3 ) || ArrayLen( paritem( ctx, 3 ) ) > 0, "FREADLINE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ( ARG_ISNUM( ctx, 4 ) && parnd( ctx, 4 ) >= 1 ), "FREADLINE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || parnd( ctx, 4 ) < 0x1p63, "FREADLINE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || parnd( ctx, 4 ) < ( double )SIZE_MAX, "FREADLINE" );

   fsReadLineCall( ctx );
}

// Read characters from a binary file
// FReadStr( nHandle, nBytes ) --> cString
FUNC( FREADSTR )
{
   fsFReadStrCall( ctx );
}

// Change the name of a file
// FRename( cOldFile, cNewFile ) --> nSuccess
FUNC( FRENAME )
{
   retni( ctx, IIF( fsRename( parc( ctx, 1 ), parc( ctx, 2 ) ), 0, F_ERROR ) );
}

// Set a binary file pointer to a new position
// FSeek( nHandle, nOffset, [nOrigin] ) --> nPosition
FUNC( FSEEK )
{
   int64_t handle = parnint( ctx, 1 );
   int64_t offset = parnint( ctx, 2 );
   int     mode = parnidef( ctx, 3, FS_SET );
   int64_t current = fsSeek( handle, 0, FS_RELATIVE );
   int64_t base = 0;

   if( current < 0 )
   {
      retnint( ctx, -1 );
      return;
   }

   if( mode == FS_RELATIVE )
      base = current;
   else if( mode == FS_END && ( base = fsSeek( handle, 0, FS_END ) ) < 0 )
   {
      int error = fsError();

      fsSeek( handle, current, FS_SET );
      fsSetError( error );
      retnint( ctx, -1 );
      return;
   }

   if( offset < -base || offset > INT64_MAX - base )
   {
      fsSeek( handle, current, FS_SET );
      fsSetError( 25 );
      retnint( ctx, current );
      return;
   }

   retnint( ctx, fsSeek( handle, base + offset, FS_SET ) );
}

// Create and open a temporary file
// FTempCreate( [cTempDir], [cPrefix], [nFileAttr], [@cFileName] ) --> nFileHandle
FUNC( FTEMPCREATE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "FTEMPCREATE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "FTEMPCREATE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "FTEMPCREATE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISBYREF( ctx, 4 ), "FTEMPCREATE" );

   fsTempCreateCall( ctx );
}

// Convert a floating point number to an 8 byte binary string
// FToC( nFloat ) --> cFloat
FUNC( FTOC )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "FTOC" );

   binRetFloat64( ctx, parnd( ctx, 1 ) );
}

// Calculate the future value of constant, periodic investments
// FV( nInvestment, nInterestRate, nPeriods ) --> nFutureValue
FUNC( FV )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "FV" );

   double payment = parnd( ctx, 1 ), rate = parnd( ctx, 2 ), periods = parnd( ctx, 3 );

   double value = IIF( rate == 0.0, payment * periods, payment * ( pow( 1.0 + rate, periods ) - 1.0 ) / rate );

   mathRetnd( ctx, value, "FV" );
}

// Count the words in a text file
// FWordCount( cFileName ) --> nWordCount
FUNC( FWORDCOUNT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "FWORDCOUNT" );

   fsCountCall( ctx, 2 );
}

// Write to an open binary file
// FWrite( nHandle, cBuffer, [nBytes] ) --> nBytesWritten
FUNC( FWRITE )
{
   fsFWriteCall( ctx );
}

// Start collecting drawing; the window shows it at GDispEnd()
// GDispBegin( ) --> NIL
FUNC( GDISPBEGIN )
{
   GTCHECK( ctx, "GDISPBEGIN" );

   GDispBegin();
}

// Show the drawing collected since GDispBegin()
// GDispEnd( ) --> NIL
FUNC( GDISPEND )
{
   GTCHECK( ctx, "GDISPEND" );

   GDispEnd();
}

// Set the drawing mode GFX_MODE_*, return the mode from before the call
// GDrawMode( [nMode] ) --> nOldMode
FUNC( GDRAWMODE )
{
   GTCHECK( ctx, "GDRAWMODE" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "GDRAWMODE" );

   retni( ctx, GDrawMode( parni( ctx, 1 ) ) );
}

// Draw an ellipse or a circle in pixels
// GEllipse( nY, nX, nRadiusY, nRadiusX, nColor, [lFilled] ) --> NIL
FUNC( GELLIPSE )
{
   GTCHECK( ctx, "GELLIPSE" );
   for( int index = 1; index <= 5; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GELLIPSE" );

   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISLOG( ctx, 6 ), "GELLIPSE" );

   int y = parni( ctx, 1 );
   int x = parni( ctx, 2 );
   int radiusY = parni( ctx, 3 );
   int radiusX = parni( ctx, 4 );

   GEllipse( y, x, radiusY, radiusX, parni( ctx, 5 ), IIF( parl( ctx, 6 ), T, F ) );
}

// Return the default color attribute for clearing the screen
// GetClearA( ) --> nClearAttribute
FUNC( GETCLEARA )
{
   retni( ctx, clearColor );
}

// Return the default character for clearing the screen
// GetClearB( ) --> nClearCharacter
FUNC( GETCLEARB )
{
   retni( ctx, clearChar );
}

// Return the background color of a color value
// GetClrBack( cColor ) --> cBackgroundColor
FUNC( GETCLRBACK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GETCLRBACK" );

   const char *text = parc( ctx, 1 );
   const char *slash = strchr( text, '/' );

   retc( ctx, IIF( slash != NULL, slash + 1, "" ) );
}

// Return the foreground color of a color value
// GetClrFore( cColor ) --> cForegroundColor
FUNC( GETCLRFORE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GETCLRFORE" );

   const char *text = parc( ctx, 1 );
   const char *slash = strchr( text, '/' );

   retclen( ctx, text, IIF( slash != NULL, ( size_t )( slash - text ), parclen( ctx, 1 ) ) );
}

// Extract a color value from a color string
// GetClrPair( cColorString, nPos ) --> cColorValue
FUNC( GETCLRPAIR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "GETCLRPAIR" );

   const char *text = parc( ctx, 1 );
   size_t start, length;

   if( colorPair( text, parclen( ctx, 1 ), parnint( ctx, 2 ), &start, &length ) )
      retclen( ctx, text + start, length );
   else
      retc( ctx, "" );
}

// Retrieve the contents of a DOS environment variable
// GetEnv( cEnvironmentVariable, [cDefault] ) --> cString
FUNC( GETENV )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GETENV" );
   ARGCHECK_OPT( ctx, 2, ARG_ISCHAR( ctx, 2 ), "GETENV" );

   const char *value = getenv( parc( ctx, 1 ) );

   retc( ctx, IIF( value != NULL, value, parc( ctx, 2 ) ) );
}

// Return the length of a color value within a color string
// GetPairLen( cColorString, nPos ) --> nLength
FUNC( GETPAIRLEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "GETPAIRLEN" );

   size_t start, length;
   int found;

   found = colorPair( parc( ctx, 1 ), parclen( ctx, 1 ), parnint( ctx, 2 ), &start, &length );
   retnint( ctx, IIF( found, ( int64_t )length, 0 ) );
}

// Return the absolute position of a color value in a color string
// GetPairPos( cColorString, nPos ) --> nAbsPos
FUNC( GETPAIRPOS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "GETPAIRPOS" );

   size_t start, length;
   int found;

   found = colorPair( parc( ctx, 1 ), parclen( ctx, 1 ), parnint( ctx, 2 ), &start, &length );
   retnint( ctx, IIF( found, ( int64_t )start + 1, 0 ) );
}

// Return the computing precision for trigonometric functions
// GetPrec( ) --> nDecimalPlaces
// To be checked whether GetPrec() stays; the precision could be handled by the compiler.
FUNC( GETPREC )
{
   retni( ctx, mathPrecision() );
}

// Fill the area of one color around a pixel
// GFloodFill( nY, nX, nColor ) --> NIL
FUNC( GFLOODFILL )
{
   GTCHECK( ctx, "GFLOODFILL" );
   for( int index = 1; index <= 3; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GFLOODFILL" );

   GFloodFill( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ) );
}

// Return the rectangle of GSetClip(); all zeros when drawing is not limited
// GGetClip( ) --> { nTop, nLeft, nBottom, nRight }
FUNC( GGETCLIP )
{
   GTCHECK( ctx, "GGETCLIP" );

   int top = 0;
   int left = 0;
   int bottom = 0;
   int right = 0;

   GGetClip( &top, &left, &bottom, &right );
   ArrayNew( ctx->result, 4 );
   ArraySetNI( ctx->result, 1, top );
   ArraySetNI( ctx->result, 2, left );
   ArraySetNI( ctx->result, 3, bottom );
   ArraySetNI( ctx->result, 4, right );
}

// Return the color of a pixel
// GGetPixel( nY, nX ) --> nColor
FUNC( GGETPIXEL )
{
   GTCHECK( ctx, "GGETPIXEL" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "GGETPIXEL" );

   retni( ctx, GGetPixel( parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

// Draw a line in pixels
// GLine( nTop, nLeft, nBottom, nRight, nColor ) --> NIL
FUNC( GLINE )
{
   GTCHECK( ctx, "GLINE" );
   for( int index = 1; index <= 5; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GLINE" );

   int top = parni( ctx, 1 );
   int left = parni( ctx, 2 );
   int bottom = parni( ctx, 3 );
   int right = parni( ctx, 4 );

   GLine( top, left, bottom, right, parni( ctx, 5 ) );
}

// Return a color of red, green and blue, 0 to 255 each
// GMakeColor( nRed, nGreen, nBlue ) --> nColor
FUNC( GMAKECOLOR )
{
   GTCHECK( ctx, "GMAKECOLOR" );
   for( int index = 1; index <= 3; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GMAKECOLOR" );

   retni( ctx, GMakeColor( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ) ) );
}

// Draw a pixel
// GPutPixel( nY, nX, nColor ) --> NIL
FUNC( GPUTPIXEL )
{
   GTCHECK( ctx, "GPUTPIXEL" );
   for( int index = 1; index <= 3; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GPUTPIXEL" );

   GPutPixel( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ) );
}

// Draw a rectangle in pixels
// GRect( nTop, nLeft, nBottom, nRight, nColor, [lFilled] ) --> NIL
FUNC( GRECT )
{
   GTCHECK( ctx, "GRECT" );
   for( int index = 1; index <= 5; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GRECT" );

   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISLOG( ctx, 6 ), "GRECT" );

   int top = parni( ctx, 1 );
   int left = parni( ctx, 2 );
   int bottom = parni( ctx, 3 );
   int right = parni( ctx, 4 );

   GRect( top, left, bottom, right, parni( ctx, 5 ), IIF( parl( ctx, 6 ), T, F ) );
}

// Limit the drawing to a rectangle in pixels; all zeros draw on the whole window again
// GSetClip( nTop, nLeft, nBottom, nRight ) --> NIL
FUNC( GSETCLIP )
{
   GTCHECK( ctx, "GSETCLIP" );
   for( int index = 1; index <= 4; ++index )
      ARGCHECK( ctx, ARG_ISNUM( ctx, index ), "GSETCLIP" );

   GSetClip( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), parni( ctx, 4 ) );
}

// Return a date moved by a number of days; an empty date stays empty
// GtDateAdd( dDate, nDays ) --> dDate
FUNC( GTDATEADD )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "GTDATEADD" );

   long julian = pardl( ctx, 1 );

   retdl( ctx, IIF( julian != 0, julian + parnl( ctx, 2 ), 0 ) );
}

// Return the number of days from dDate2 to dDate1; 0 when one of them is empty
// GtDateDiff( dDate1, dDate2 ) --> nDays
FUNC( GTDATEDIFF )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ) && ARG_ISDATE( ctx, 2 ), "GTDATEDIFF" );

   long julian1 = pardl( ctx, 1 );
   long julian2 = pardl( ctx, 2 );

   retnl( ctx, IIF( julian1 != 0 && julian2 != 0, julian1 - julian2, 0 ) );
}

// Show an image file on the window in pixels; without the coordinates on the whole screen, cFile "" gives the text back
// GtDispImage( cFile, [nLeft], [nTop], [nRight], [nBottom] ) --> lShown
FUNC( GTDISPIMAGE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTDISPIMAGE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "GTDISPIMAGE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "GTDISPIMAGE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "GTDISPIMAGE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "GTDISPIMAGE" );

   GTCHECK( ctx, "GTDISPIMAGE" );

   int left = parnidef( ctx, 2, NIL );
   int top = parnidef( ctx, 3, NIL );
   int right = parnidef( ctx, 4, NIL );
   int bottom = parnidef( ctx, 5, NIL );

   retl( ctx, GtDispImage( parc( ctx, 1 ), left, top, right, bottom ) );
}

// Show the file dialog of the system; aOptions is { cType, cTitle, cLocation, aFilters, lMany }, aResult is { lOk, aFiles, nFilter, cError }
// GtFileDialog( aOptions, @aResult ) --> lOk
FUNC( GTFILEDIALOG )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "GTFILEDIALOG" );

   GTCHECK( ctx, "GTFILEDIALOG" );

   ITEM result = ITEM_NIL_INIT;

   retl( ctx, GtFileDialog( ( ITEM * )paritem( ctx, 1 ), &result ) );
   storitem( ctx, &result, 2 );
   ItemClear( &result );
}

// Return the text of the clipboard
// GtGetClipboard( ) --> cText
FUNC( GTGETCLIPBOARD )
{
   GTCHECK( ctx, "GTGETCLIPBOARD" );

   retc( ctx, GtGetClipboard() );
}

// Return what the close button does: 0 ends the program, 1 gives K_CLOSE, 2 is disabled
// GtGetCloseMode( ) --> nMode
FUNC( GTGETCLOSEMODE )
{
   GTCHECK( ctx, "GTGETCLOSEMODE" );

   retni( ctx, GtGetCloseMode() );
}

// Return the content scale of the display
// GtGetContentScale( ) --> nScale
FUNC( GTGETCONTENTSCALE )
{
   GTCHECK( ctx, "GTGETCONTENTSCALE" );

   retnd( ctx, GtGetContentScale() );
}

// Return the blink rate of the cursor in milliseconds
// GtGetCursorBlinkRate( ) --> nRate
FUNC( GTGETCURSORBLINKRATE )
{
   GTCHECK( ctx, "GTGETCURSORBLINKRATE" );

   retni( ctx, GtGetCursorBlinkRate() );
}

// Return the number of columns of the desktop
// GtGetDesktopCols( ) --> nCols
FUNC( GTGETDESKTOPCOLS )
{
   GTCHECK( ctx, "GTGETDESKTOPCOLS" );

   retni( ctx, GtGetDesktopCols() );
}

// Return the color depth of the desktop
// GtGetDesktopDepth( ) --> nDepth
FUNC( GTGETDESKTOPDEPTH )
{
   GTCHECK( ctx, "GTGETDESKTOPDEPTH" );

   retni( ctx, GtGetDesktopDepth() );
}

// Return the height of the desktop in pixels
// GtGetDesktopHeight( ) --> nHeight
FUNC( GTGETDESKTOPHEIGHT )
{
   GTCHECK( ctx, "GTGETDESKTOPHEIGHT" );

   retni( ctx, GtGetDesktopHeight() );
}

// Return the number of rows of the desktop
// GtGetDesktopRows( ) --> nRows
FUNC( GTGETDESKTOPROWS )
{
   GTCHECK( ctx, "GTGETDESKTOPROWS" );

   retni( ctx, GtGetDesktopRows() );
}

// Return the width of the desktop in pixels
// GtGetDesktopWidth( ) --> nWidth
FUNC( GTGETDESKTOPWIDTH )
{
   GTCHECK( ctx, "GTGETDESKTOPWIDTH" );

   retni( ctx, GtGetDesktopWidth() );
}

// Return the scale of the display
// GtGetDisplayScale( ) --> nScale
FUNC( GTGETDISPLAYSCALE )
{
   GTCHECK( ctx, "GTGETDISPLAYSCALE" );

   retnd( ctx, GtGetDisplayScale() );
}

// Return the name of the font
// GtGetFontName( ) --> cName
FUNC( GTGETFONTNAME )
{
   GTCHECK( ctx, "GTGETFONTNAME" );

   retc( ctx, GtGetFontName() );
}

// Return the height of a cell in pixels
// GtGetFontSize( ) --> nHeight
FUNC( GTGETFONTSIZE )
{
   GTCHECK( ctx, "GTGETFONTSIZE" );

   retni( ctx, GtGetFontSize() );
}

// Return the width of a cell in pixels
// GtGetFontWidth( ) --> nWidth
FUNC( GTGETFONTWIDTH )
{
   GTCHECK( ctx, "GTGETFONTWIDTH" );

   retni( ctx, GtGetFontWidth() );
}

// Return the logical height of the window
// GtGetLogicalHeight( ) --> nHeight
FUNC( GTGETLOGICALHEIGHT )
{
   GTCHECK( ctx, "GTGETLOGICALHEIGHT" );

   retni( ctx, GtGetLogicalHeight() );
}

// Return the logical width of the window
// GtGetLogicalWidth( ) --> nWidth
FUNC( GTGETLOGICALWIDTH )
{
   GTCHECK( ctx, "GTGETLOGICALWIDTH" );

   retni( ctx, GtGetLogicalWidth() );
}

// Give the position of the mouse on the window in pixels
// GtGetMouseXY( @nX, @nY ) --> NIL
FUNC( GTGETMOUSEXY )
{
   GTCHECK( ctx, "GTGETMOUSEXY" );

   int x;
   int y;

   GtGetMouseXY( &x, &y );
   storni( ctx, x, 1 );
   storni( ctx, y, 2 );
}

// Return the height of the output of the renderer
// GtGetOutputHeight( ) --> nHeight
FUNC( GTGETOUTPUTHEIGHT )
{
   GTCHECK( ctx, "GTGETOUTPUTHEIGHT" );

   retni( ctx, GtGetOutputHeight() );
}

// Return the width of the output of the renderer
// GtGetOutputWidth( ) --> nWidth
FUNC( GTGETOUTPUTWIDTH )
{
   GTCHECK( ctx, "GTGETOUTPUTWIDTH" );

   retni( ctx, GtGetOutputWidth() );
}

// Return one color of the palette as 0x00BBGGRR
// GtGetPalette( nIndex ) --> nRGB
FUNC( GTGETPALETTE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTGETPALETTE" );

   GTCHECK( ctx, "GTGETPALETTE" );

   retni( ctx, GtGetPalette( parni( ctx, 1 ) ) );
}

// Return the pixel density of the window
// GtGetPixelDensity( ) --> nDensity
FUNC( GTGETPIXELDENSITY )
{
   GTCHECK( ctx, "GTGETPIXELDENSITY" );

   retnd( ctx, GtGetPixelDensity() );
}

// Return the name of the renderer
// GtGetRendererName( ) --> cName
FUNC( GTGETRENDERERNAME )
{
   GTCHECK( ctx, "GTGETRENDERERNAME" );

   retc( ctx, GtGetRendererName() );
}

// Return the color depth of the screen
// GtGetScreenDepth( ) --> nDepth
FUNC( GTGETSCREENDEPTH )
{
   GTCHECK( ctx, "GTGETSCREENDEPTH" );

   retni( ctx, GtGetScreenDepth() );
}

// Return the height of the screen in pixels
// GtGetScreenHeight( ) --> nHeight
FUNC( GTGETSCREENHEIGHT )
{
   GTCHECK( ctx, "GTGETSCREENHEIGHT" );

   retni( ctx, GtGetScreenHeight() );
}

// Return the width of the screen in pixels
// GtGetScreenWidth( ) --> nWidth
FUNC( GTGETSCREENWIDTH )
{
   GTCHECK( ctx, "GTGETSCREENWIDTH" );

   retni( ctx, GtGetScreenWidth() );
}

// Return the theme of the system: "LIGHT", "DARK" or "UNKNOWN"
// GtGetSystemTheme( ) --> cTheme
FUNC( GTGETSYSTEMTHEME )
{
   GTCHECK( ctx, "GTGETSYSTEMTHEME" );

   retc( ctx, GtGetSystemTheme() );
}

// Return the title of the window
// GtGetTitle( ) --> cTitle
FUNC( GTGETTITLE )
{
   GTCHECK( ctx, "GTGETTITLE" );

   retc( ctx, GtGetTitle() );
}

// Return the name of the driver; lFull gives the long name
// GtGetVersion( [lFull] ) --> cVersion
FUNC( GTGETVERSION )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "GTGETVERSION" );

   GTCHECK( ctx, "GTGETVERSION" );

   retc( ctx, GtGetVersion( IIF( parl( ctx, 1 ), T, F ) ) );
}

// Return the number of rows of the largest screen
// GtGetViewMaxHeight( ) --> nRows
FUNC( GTGETVIEWMAXHEIGHT )
{
   GTCHECK( ctx, "GTGETVIEWMAXHEIGHT" );

   retni( ctx, GtGetViewMaxHeight() );
}

// Return the number of columns of the largest screen
// GtGetViewMaxWidth( ) --> nCols
FUNC( GTGETVIEWMAXWIDTH )
{
   GTCHECK( ctx, "GTGETVIEWMAXWIDTH" );

   retni( ctx, GtGetViewMaxWidth() );
}

// Return the height of the viewport
// GtGetViewportHeight( ) --> nHeight
FUNC( GTGETVIEWPORTHEIGHT )
{
   GTCHECK( ctx, "GTGETVIEWPORTHEIGHT" );

   retni( ctx, GtGetViewportHeight() );
}

// Return the width of the viewport
// GtGetViewportWidth( ) --> nWidth
FUNC( GTGETVIEWPORTWIDTH )
{
   GTCHECK( ctx, "GTGETVIEWPORTWIDTH" );

   retni( ctx, GtGetViewportWidth() );
}

// Return the handle of the window in the system
// GtGetWindowHandle( ) --> pHandle
FUNC( GTGETWINDOWHANDLE )
{
   GTCHECK( ctx, "GTGETWINDOWHANDLE" );

   retptr( ctx, GtGetWindowHandle() );
}

// Return the height of the window
// GtGetWindowHeight( ) --> nHeight
FUNC( GTGETWINDOWHEIGHT )
{
   GTCHECK( ctx, "GTGETWINDOWHEIGHT" );

   retni( ctx, GtGetWindowHeight() );
}

// Return the opacity of the window
// GtGetWindowOpacity( ) --> nOpacity
FUNC( GTGETWINDOWOPACITY )
{
   GTCHECK( ctx, "GTGETWINDOWOPACITY" );

   retnd( ctx, GtGetWindowOpacity() );
}

// Give the position of the window on the desktop in pixels
// GtGetWindowPos( @nX, @nY ) --> NIL
FUNC( GTGETWINDOWPOS )
{
   GTCHECK( ctx, "GTGETWINDOWPOS" );

   int x;
   int y;

   GtGetWindowPos( &x, &y );
   storni( ctx, x, 1 );
   storni( ctx, y, 2 );
}

// Return the width of the window
// GtGetWindowWidth( ) --> nWidth
FUNC( GTGETWINDOWWIDTH )
{
   GTCHECK( ctx, "GTGETWINDOWWIDTH" );

   retni( ctx, GtGetWindowWidth() );
}

// Check whether Alert() shows the message box of the system in place of its text box
// GtIsAlertMsgBox( ) --> lOn
FUNC( GTISALERTMSGBOX )
{
   GTCHECK( ctx, "GTISALERTMSGBOX" );

   retl( ctx, GtIsAlertMsgBox() );
}

// Check whether the Alt key is down
// GtIsAlt( ) --> lDown
FUNC( GTISALT )
{
   GTCHECK( ctx, "GTISALT" );

   retl( ctx, GtIsAlt() );
}

// Check whether Alt+Enter switches the full screen
// GtIsAltEnter( ) --> lOn
FUNC( GTISALTENTER )
{
   GTCHECK( ctx, "GTISALTENTER" );

   retl( ctx, GtIsAltEnter() );
}

// Check whether the alternate screen is on
// GtIsAltScreen( ) --> lOn
FUNC( GTISALTSCREEN )
{
   GTCHECK( ctx, "GTISALTSCREEN" );

   retl( ctx, GtIsAltScreen() );
}

// Check whether the window stays above other windows
// GtIsAlwaysOnTop( ) --> lOn
FUNC( GTISALWAYSONTOP )
{
   GTCHECK( ctx, "GTISALWAYSONTOP" );

   retl( ctx, GtIsAlwaysOnTop() );
}

// Check whether the window has a border
// GtIsBordered( ) --> lOn
FUNC( GTISBORDERED )
{
   GTCHECK( ctx, "GTISBORDERED" );

   retl( ctx, GtIsBordered() );
}

// Check whether Caps Lock is on
// GtIsCapsLock( ) --> lOn
FUNC( GTISCAPSLOCK )
{
   GTCHECK( ctx, "GTISCAPSLOCK" );

   retl( ctx, GtIsCapsLock() );
}

// Check whether the Ctrl key is down
// GtIsCtrl( ) --> lDown
FUNC( GTISCTRL )
{
   GTCHECK( ctx, "GTISCTRL" );

   retl( ctx, GtIsCtrl() );
}

// Check whether the font is bold
// GtIsFontBold( ) --> lOn
FUNC( GTISFONTBOLD )
{
   GTCHECK( ctx, "GTISFONTBOLD" );

   retl( ctx, GtIsFontBold() );
}

// Check the font attribute: clear the background of a character
// GtIsFontClearBackground( ) --> lOn
FUNC( GTISFONTCLEARBACKGROUND )
{
   GTCHECK( ctx, "GTISFONTCLEARBACKGROUND" );

   retl( ctx, GtIsFontClearBackground() );
}

// Check whether the driver draws the box characters itself
// GtIsFontDrawBox( ) --> lOn
FUNC( GTISFONTDRAWBOX )
{
   GTCHECK( ctx, "GTISFONTDRAWBOX" );

   retl( ctx, GtIsFontDrawBox() );
}

// Check the font attribute: fixed metric
// GtIsFontFixMetric( ) --> lOn
FUNC( GTISFONTFIXMETRIC )
{
   GTCHECK( ctx, "GTISFONTFIXMETRIC" );

   retl( ctx, GtIsFontFixMetric() );
}

// Check the font attribute: no stretching
// GtIsFontNoStretch( ) --> lOn
FUNC( GTISFONTNOSTRETCH )
{
   GTCHECK( ctx, "GTISFONTNOSTRETCH" );

   retl( ctx, GtIsFontNoStretch() );
}

// Check whether the font is smoothed
// GtIsFontSmooth( ) --> lOn
FUNC( GTISFONTSMOOTH )
{
   GTCHECK( ctx, "GTISFONTSMOOTH" );

   retl( ctx, GtIsFontSmooth() );
}

// Check whether the window fills the screen
// GtIsFullScreen( ) --> lOn
FUNC( GTISFULLSCREEN )
{
   GTCHECK( ctx, "GTISFULLSCREEN" );

   retl( ctx, GtIsFullScreen() );
}

// Check whether the driver draws in pixels
// GtIsGraphic( ) --> lGraphic
FUNC( GTISGRAPHIC )
{
   GTCHECK( ctx, "GTISGRAPHIC" );

   retl( ctx, GtIsGraphic() );
}

// Check whether Insert is on
// GtIsInsert( ) --> lOn
FUNC( GTISINSERT )
{
   GTCHECK( ctx, "GTISINSERT" );

   retl( ctx, GtIsInsert() );
}

// Check whether the window is maximized
// GtIsMaximized( ) --> lOn
FUNC( GTISMAXIMIZED )
{
   GTCHECK( ctx, "GTISMAXIMIZED" );

   retl( ctx, GtIsMaximized() );
}

// Check whether the window is minimized
// GtIsMinimized( ) --> lOn
FUNC( GTISMINIMIZED )
{
   GTCHECK( ctx, "GTISMINIMIZED" );

   retl( ctx, GtIsMinimized() );
}

// Check whether the mouse is on
// GtIsMouse( ) --> lOn
FUNC( GTISMOUSE )
{
   GTCHECK( ctx, "GTISMOUSE" );

   retl( ctx, GtIsMouse() );
}

// Check whether Num Lock is on
// GtIsNumLock( ) --> lOn
FUNC( GTISNUMLOCK )
{
   GTCHECK( ctx, "GTISNUMLOCK" );

   retl( ctx, GtIsNumLock() );
}

// Check whether the user can change the size of the window
// GtIsResizable( ) --> lOn
FUNC( GTISRESIZABLE )
{
   GTCHECK( ctx, "GTISRESIZABLE" );

   retl( ctx, GtIsResizable() );
}

// Check whether a new size of the window changes the font and not the number of rows and columns
// GtIsResizeFont( ) --> lOn
FUNC( GTISRESIZEFONT )
{
   GTCHECK( ctx, "GTISRESIZEFONT" );

   retl( ctx, GtIsResizeFont() );
}

// Check whether the size of the window follows whole cells
// GtIsResizeStep( ) --> lOn
FUNC( GTISRESIZESTEP )
{
   GTCHECK( ctx, "GTISRESIZESTEP" );

   retl( ctx, GtIsResizeStep() );
}

// Check whether Scroll Lock is on
// GtIsScrollLock( ) --> lOn
FUNC( GTISSCROLLLOCK )
{
   GTCHECK( ctx, "GTISSCROLLLOCK" );

   retl( ctx, GtIsScrollLock() );
}

// Check whether a selection with the mouse copies the text
// GtIsSelectCopy( ) --> lOn
FUNC( GTISSELECTCOPY )
{
   GTCHECK( ctx, "GTISSELECTCOPY" );

   retl( ctx, GtIsSelectCopy() );
}

// Check whether the Shift key is down
// GtIsShift( ) --> lDown
FUNC( GTISSHIFT )
{
   GTCHECK( ctx, "GTISSHIFT" );

   retl( ctx, GtIsShift() );
}

// Check whether the standard error output is written on the screen
// GtIsStdErrConsole( ) --> lOn
FUNC( GTISSTDERRCONSOLE )
{
   GTCHECK( ctx, "GTISSTDERRCONSOLE" );

   retl( ctx, GtIsStdErrConsole() );
}

// Check whether the standard output is written on the screen
// GtIsStdOutConsole( ) --> lOn
FUNC( GTISSTDOUTCONSOLE )
{
   GTCHECK( ctx, "GTISSTDOUTCONSOLE" );

   retl( ctx, GtIsStdOutConsole() );
}

// Return the character of a key code as a UTF-8 string, "" when the key is not a character
// GtKeyChar( nKey ) --> cChar
FUNC( GTKEYCHAR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTKEYCHAR" );

   char text[4];

   retclen( ctx, text, inkeyKeyText( parni( ctx, 1 ), text ) );
}

// Return the KF_* flags of Shift, Ctrl, Alt and keypad of an extended key code, 0 for a classic code
// GtKeyMod( nKey ) --> nFlags
FUNC( GTKEYMOD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTKEYMOD" );

   int key = parni( ctx, 1 );

   retni( ctx, IIF( INKEY_ISEXT( key ) && !INKEY_ISMOUSEPOS( key ), INKEY_FLAGS( key ), 0 ) );
}

// Convert an extended key code to the classic code of inkey.ch; a classic code is returned unchanged
// GtKeyStd( nKey ) --> nKey
FUNC( GTKEYSTD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTKEYSTD" );

   retni( ctx, inkeyKeyStd( parni( ctx, 1 ) ) );
}

// Return the key of an extended key code alone, without Shift, Ctrl and Alt; a classic code is returned unchanged
// GtKeyVal( nKey ) --> nKey
FUNC( GTKEYVAL )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTKEYVAL" );

   retni( ctx, GtKeyVal( parni( ctx, 1 ) ) );
}

// Show a message box of the system; without aButtons the box has the button OK; nChoice is the number of the chosen button or 0
// GtMsgBox( cTitle, cText, [aButtons] ) --> nChoice
FUNC( GTMSGBOX )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTMSGBOX" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "GTMSGBOX" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISARRAY( ctx, 3 ), "GTMSGBOX" );

   GTCHECK( ctx, "GTMSGBOX" );

   /* The function in C takes the captions as an array of texts that ends with NULL */
   const ITEM *list = param( ctx, 3, IT_ARRAY );
   size_t count = 0;

   if( list != NULL )
      count = ( size_t )ArrayLen( list );

   const char **buttons = ( const char ** )xgrab( ( count + 1 ) * sizeof( const char * ) );

   for( size_t i = 0; i < count; ++i )
      buttons[i] = ArrayGetCPtr( list, i + 1 );

   buttons[count] = NULL;

   retni( ctx, GtMsgBox( parc( ctx, 1 ), parc( ctx, 2 ), buttons ) );
   xfree( buttons );
}

// Open an address in the program of the system
// GtOpenUrl( cUrl ) --> lOpened
FUNC( GTOPENURL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTOPENURL" );

   GTCHECK( ctx, "GTOPENURL" );

   retl( ctx, GtOpenUrl( parc( ctx, 1 ) ) );
}

// Put the text of the clipboard into the keyboard buffer
// GtPasteClipboard( ) --> lPasted
FUNC( GTPASTECLIPBOARD )
{
   GTCHECK( ctx, "GTPASTECLIPBOARD" );

   retl( ctx, GtPasteClipboard() );
}

// Play a sound file in the background
// GtPlaySound( cFile ) --> lStarted
FUNC( GTPLAYSOUND )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTPLAYSOUND" );

   GTCHECK( ctx, "GTPLAYSOUND" );

   retl( ctx, GtPlaySound( parc( ctx, 1 ) ) );
}

// Set whether Alert() shows the message box of the system in place of its text box
// GtSetAlertMsgBox( lOn ) --> NIL
FUNC( GTSETALERTMSGBOX )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETALERTMSGBOX" );

   GTCHECK( ctx, "GTSETALERTMSGBOX" );

   GtSetAlertMsgBox( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether Alt+Enter switches the full screen
// GtSetAltEnter( lOn ) --> NIL
FUNC( GTSETALTENTER )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETALTENTER" );

   GTCHECK( ctx, "GTSETALTENTER" );

   GtSetAltEnter( IIF( parl( ctx, 1 ), T, F ) );
}

// Switch the alternate screen on or off
// GtSetAltScreen( lOn ) --> NIL
FUNC( GTSETALTSCREEN )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETALTSCREEN" );

   GTCHECK( ctx, "GTSETALTSCREEN" );

   GtSetAltScreen( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether the window stays above other windows
// GtSetAlwaysOnTop( lOn ) --> NIL
FUNC( GTSETALWAYSONTOP )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETALWAYSONTOP" );

   GTCHECK( ctx, "GTSETALWAYSONTOP" );

   GtSetAlwaysOnTop( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether the window has a border
// GtSetBordered( lOn ) --> NIL
FUNC( GTSETBORDERED )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETBORDERED" );

   GTCHECK( ctx, "GTSETBORDERED" );

   GtSetBordered( IIF( parl( ctx, 1 ), T, F ) );
}

// Switch Caps Lock on or off
// GtSetCapsLock( lOn ) --> NIL
FUNC( GTSETCAPSLOCK )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETCAPSLOCK" );

   GTCHECK( ctx, "GTSETCAPSLOCK" );

   GtSetCapsLock( IIF( parl( ctx, 1 ), T, F ) );
}

// Put a text into the clipboard
// GtSetClipboard( cText ) --> NIL
FUNC( GTSETCLIPBOARD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTSETCLIPBOARD" );

   GTCHECK( ctx, "GTSETCLIPBOARD" );

   GtSetClipboard( parc( ctx, 1 ) );
}

// Set what the close button does: 0 ends the program, 1 gives K_CLOSE, 2 disables it
// GtSetCloseMode( nMode ) --> NIL
FUNC( GTSETCLOSEMODE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETCLOSEMODE" );

   GTCHECK( ctx, "GTSETCLOSEMODE" );

   GtSetCloseMode( parni( ctx, 1 ) );
}

// Set the blink rate of the cursor in milliseconds
// GtSetCursorBlinkRate( nRate ) --> NIL
FUNC( GTSETCURSORBLINKRATE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETCURSORBLINKRATE" );

   GTCHECK( ctx, "GTSETCURSORBLINKRATE" );

   GtSetCursorBlinkRate( parni( ctx, 1 ) );
}

// Set the font name and the size of a cell in pixels; an omitted value stays as it is
// GtSetFont( [cName], [nHeight], [nWidth] ) --> NIL
FUNC( GTSETFONT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "GTSETFONT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "GTSETFONT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "GTSETFONT" );

   GTCHECK( ctx, "GTSETFONT" );

   const char *name = NULL;

   if( ARG_ISCHAR( ctx, 1 ) )
      name = parc( ctx, 1 );

   GtSetFont( name, parnidef( ctx, 2, 0 ), parnidef( ctx, 3, 0 ) );
}

// Switch the bold font on or off
// GtSetFontBold( lOn ) --> NIL
FUNC( GTSETFONTBOLD )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFONTBOLD" );

   GTCHECK( ctx, "GTSETFONTBOLD" );

   GtSetFontBold( IIF( parl( ctx, 1 ), T, F ) );
}

// Set the font attribute: clear the background of a character
// GtSetFontClearBackground( lOn ) --> NIL
FUNC( GTSETFONTCLEARBACKGROUND )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFONTCLEARBACKGROUND" );

   GTCHECK( ctx, "GTSETFONTCLEARBACKGROUND" );

   GtSetFontClearBackground( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether the driver draws the box characters itself
// GtSetFontDrawBox( lOn ) --> NIL
FUNC( GTSETFONTDRAWBOX )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFONTDRAWBOX" );

   GTCHECK( ctx, "GTSETFONTDRAWBOX" );

   GtSetFontDrawBox( IIF( parl( ctx, 1 ), T, F ) );
}

// Set the font attribute: fixed metric
// GtSetFontFixMetric( lOn ) --> NIL
FUNC( GTSETFONTFIXMETRIC )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFONTFIXMETRIC" );

   GTCHECK( ctx, "GTSETFONTFIXMETRIC" );

   GtSetFontFixMetric( IIF( parl( ctx, 1 ), T, F ) );
}

// Set the font attribute: no stretching
// GtSetFontNoStretch( lOn ) --> NIL
FUNC( GTSETFONTNOSTRETCH )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFONTNOSTRETCH" );

   GTCHECK( ctx, "GTSETFONTNOSTRETCH" );

   GtSetFontNoStretch( IIF( parl( ctx, 1 ), T, F ) );
}

// Switch the smoothing of the font on or off
// GtSetFontSmooth( lOn ) --> NIL
FUNC( GTSETFONTSMOOTH )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFONTSMOOTH" );

   GTCHECK( ctx, "GTSETFONTSMOOTH" );

   GtSetFontSmooth( IIF( parl( ctx, 1 ), T, F ) );
}

// Switch the full screen on or off
// GtSetFullScreen( lOn ) --> NIL
FUNC( GTSETFULLSCREEN )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETFULLSCREEN" );

   GTCHECK( ctx, "GTSETFULLSCREEN" );

   GtSetFullScreen( IIF( parl( ctx, 1 ), T, F ) );
}

// Draw a picture in place of the glyph of a character; without cPicture the character goes back to its font
// GtSetGlyph( nChar, [nWidth], [nHeight], [cPicture] ) --> lDrawn
FUNC( GTSETGLYPH )
{
   GTCHECK( ctx, "GTSETGLYPH" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETGLYPH" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ( ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISCHAR( ctx, 4 ) ), "GTSETGLYPH" );

   const char *picture = IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), NULL );

   retl( ctx, gtGlyphSet( parni( ctx, 1 ), parnidef( ctx, 2, 0 ), parnidef( ctx, 3, 0 ), picture ) );
}

// Set the icon of the window from a file
// GtSetIcon( cFile ) --> NIL
FUNC( GTSETICON )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTSETICON" );

   GTCHECK( ctx, "GTSETICON" );

   GtSetIcon( parc( ctx, 1 ) );
}

// Set the icon of the window from the resources of the program
// GtSetIconResource( cName ) --> NIL
FUNC( GTSETICONRESOURCE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTSETICONRESOURCE" );

   GTCHECK( ctx, "GTSETICONRESOURCE" );

   GtSetIconResource( parc( ctx, 1 ) );
}

// Switch Insert on or off
// GtSetInsert( lOn ) --> NIL
FUNC( GTSETINSERT )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETINSERT" );

   GTCHECK( ctx, "GTSETINSERT" );

   GtSetInsert( IIF( parl( ctx, 1 ), T, F ) );
}

// Set a block for every key taken from the buffer: its result is the key, 0 drops the key; without bFilter the block is removed
// GtSetKeyFilter( [bFilter] ) --> NIL
FUNC( GTSETKEYFILTER )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISBLOCK( ctx, 1 ), "GTSETKEYFILTER" );

   GTCHECK( ctx, "GTSETKEYFILTER" );

   screenGtSetBlock( ctx, GT_INKEYFILTER );
}

// Set a block called before a key is read: a result other than 0 is the key; without bRead the block is removed
// GtSetKeyRead( [bRead] ) --> NIL
FUNC( GTSETKEYREAD )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISBLOCK( ctx, 1 ), "GTSETKEYREAD" );

   GTCHECK( ctx, "GTSETKEYREAD" );

   screenGtSetBlock( ctx, GT_INKEYREAD );
}

// Maximize the window or give it its size back
// GtSetMaximized( lOn ) --> NIL
FUNC( GTSETMAXIMIZED )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETMAXIMIZED" );

   GTCHECK( ctx, "GTSETMAXIMIZED" );

   GtSetMaximized( IIF( parl( ctx, 1 ), T, F ) );
}

// Minimize the window or give it its size back
// GtSetMinimized( lOn ) --> NIL
FUNC( GTSETMINIMIZED )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETMINIMIZED" );

   GTCHECK( ctx, "GTSETMINIMIZED" );

   GtSetMinimized( IIF( parl( ctx, 1 ), T, F ) );
}

// Switch the mouse on or off
// GtSetMouse( lOn ) --> NIL
FUNC( GTSETMOUSE )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETMOUSE" );

   GTCHECK( ctx, "GTSETMOUSE" );

   GtSetMouse( IIF( parl( ctx, 1 ), T, F ) );
}

// Switch Num Lock on or off
// GtSetNumLock( lOn ) --> NIL
FUNC( GTSETNUMLOCK )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETNUMLOCK" );

   GTCHECK( ctx, "GTSETNUMLOCK" );

   GtSetNumLock( IIF( parl( ctx, 1 ), T, F ) );
}

// Set one color of the palette, nRGB as 0x00BBGGRR
// GtSetPalette( nIndex, nRGB ) --> NIL
FUNC( GTSETPALETTE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETPALETTE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "GTSETPALETTE" );

   GTCHECK( ctx, "GTSETPALETTE" );

   GtSetPalette( parni( ctx, 1 ), parni( ctx, 2 ) );
}

// Set whether the user can change the size of the window
// GtSetResizable( lOn ) --> NIL
FUNC( GTSETRESIZABLE )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETRESIZABLE" );

   GTCHECK( ctx, "GTSETRESIZABLE" );

   GtSetResizable( IIF( parl( ctx, 1 ), T, F ) );
}

// Set a block called after the size of the screen changes; without bResize the block is removed
// GtSetResizeCallback( [bResize] ) --> NIL
FUNC( GTSETRESIZECALLBACK )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISBLOCK( ctx, 1 ), "GTSETRESIZECALLBACK" );

   GTCHECK( ctx, "GTSETRESIZECALLBACK" );

   screenGtSetBlock( ctx, GT_RESIZEBLOCK );
}

// Set whether a new size of the window changes the font (.T.) or the number of rows and columns (.F.)
// GtSetResizeFont( lOn ) --> NIL
FUNC( GTSETRESIZEFONT )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETRESIZEFONT" );

   GTCHECK( ctx, "GTSETRESIZEFONT" );

   GtSetResizeFont( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether the size of the window follows whole cells
// GtSetResizeStep( lOn ) --> NIL
FUNC( GTSETRESIZESTEP )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETRESIZESTEP" );

   GTCHECK( ctx, "GTSETRESIZESTEP" );

   GtSetResizeStep( IIF( parl( ctx, 1 ), T, F ) );
}

// Set the size of the screen in pixels
// GtSetScreenSize( nWidth, nHeight ) --> NIL
FUNC( GTSETSCREENSIZE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETSCREENSIZE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "GTSETSCREENSIZE" );

   GTCHECK( ctx, "GTSETSCREENSIZE" );

   GtSetScreenSize( parni( ctx, 1 ), parni( ctx, 2 ) );
}

// Switch Scroll Lock on or off
// GtSetScrollLock( lOn ) --> NIL
FUNC( GTSETSCROLLLOCK )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETSCROLLLOCK" );

   GTCHECK( ctx, "GTSETSCROLLLOCK" );

   GtSetScrollLock( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether a selection with the mouse copies the text
// GtSetSelectCopy( lOn ) --> NIL
FUNC( GTSETSELECTCOPY )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETSELECTCOPY" );

   GTCHECK( ctx, "GTSETSELECTCOPY" );

   GtSetSelectCopy( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether the standard error output is written on the screen
// GtSetStdErrConsole( lOn ) --> NIL
FUNC( GTSETSTDERRCONSOLE )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETSTDERRCONSOLE" );

   GTCHECK( ctx, "GTSETSTDERRCONSOLE" );

   GtSetStdErrConsole( IIF( parl( ctx, 1 ), T, F ) );
}

// Set whether the standard output is written on the screen
// GtSetStdOutConsole( lOn ) --> NIL
FUNC( GTSETSTDOUTCONSOLE )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "GTSETSTDOUTCONSOLE" );

   GTCHECK( ctx, "GTSETSTDOUTCONSOLE" );

   GtSetStdOutConsole( IIF( parl( ctx, 1 ), T, F ) );
}

// Set the title of the window
// GtSetTitle( cTitle ) --> NIL
FUNC( GTSETTITLE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "GTSETTITLE" );

   GTCHECK( ctx, "GTSETTITLE" );

   GtSetTitle( parc( ctx, 1 ) );
}

// Set the opacity of the window
// GtSetWindowOpacity( nOpacity ) --> NIL
FUNC( GTSETWINDOWOPACITY )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETWINDOWOPACITY" );

   GTCHECK( ctx, "GTSETWINDOWOPACITY" );

   GtSetWindowOpacity( parnd( ctx, 1 ) );
}

// Set the position of the window on the desktop in pixels
// GtSetWindowPos( nX, nY ) --> NIL
FUNC( GTSETWINDOWPOS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSETWINDOWPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "GTSETWINDOWPOS" );

   GTCHECK( ctx, "GTSETWINDOWPOS" );

   GtSetWindowPos( parni( ctx, 1 ), parni( ctx, 2 ) );
}

// Add an item of the system menu that puts nKey into the keyboard buffer; without cCaption the item is removed
// GtSysMenuAdd( nKey, [cCaption] ) --> lDone
FUNC( GTSYSMENUADD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "GTSYSMENUADD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "GTSYSMENUADD" );

   GTCHECK( ctx, "GTSYSMENUADD" );

   const char *caption = NULL;

   if( ARG_ISCHAR( ctx, 2 ) )
      caption = parc( ctx, 2 );

   retl( ctx, GtSysMenuAdd( parni( ctx, 1 ), caption ) );
}

// Write a text in pixels; without nSize and nWidth in the size of a cell of the window
// GWriteAt( nTop, nLeft, cText, nColor, [nSize], [nWidth] ) --> NIL
FUNC( GWRITEAT )
{
   GTCHECK( ctx, "GWRITEAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "GWRITEAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ), "GWRITEAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ), "GWRITEAT" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "GWRITEAT" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "GWRITEAT" );

   int top = parni( ctx, 1 );
   int left = parni( ctx, 2 );
   int color = parni( ctx, 4 );

   GWriteAt( top, left, parc( ctx, 3 ), color, parni( ctx, 5 ), parni( ctx, 6 ) );
}

// Remove a key/value pair from an associative array
// HaaDelAt( hArray, nPos ) --> NIL
FUNC( HAADELAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HAADELAT" );

   if( !hashDelAt( ( ITEM * )paritem( ctx, 1 ), ( size_t )parnint( ctx, 2 ) ) )
      ( void )errorRaise( ctx->result, 1187, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

// Return the key of an associative array at an ordinal position
// HaaGetKeyAt( hArray, nPos ) --> xKey
FUNC( HAAGETKEYAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HAAGETKEYAT" );

   hashHGetKeyAt( ctx );
}

// Return the ordinal position of a key in an associative array
// HaaGetPos( hArray, xKey ) --> nPos
FUNC( HAAGETPOS )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && hashIsKey( paritem( ctx, 2 ) ), "HAAGETPOS" );

   retnint( ctx, ( int64_t )hashPos( paritem( ctx, 1 ), paritem( ctx, 2 ) ) );
}

// Return the sort order of a key in an associative array; a hash keeps the order of adding, so it is nPos
// HaaGetRealPos( hArray, nPos ) --> nSortOrder
FUNC( HAAGETREALPOS )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HAAGETREALPOS" );

   size_t pos = ( size_t )parnint( ctx, 2 );

   retnint( ctx, ( int64_t )IIF( pos >= 1 && pos <= hashLen( paritem( ctx, 1 ) ), pos, 0 ) );
}

// Return the value of an associative array at an ordinal position
// HaaGetValueAt( hArray, nPos ) --> xValue
FUNC( HAAGETVALUEAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HAAGETVALUEAT" );

   hashHGetValueAt( ctx );
}

// Change the value of an associative array at an ordinal position
// HaaSetValueAt( hArray, nPos, xValue ) --> NIL
FUNC( HAASETVALUEAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && pcount( ctx ) >= 3, "HAASETVALUEAT" );

   hashHSetValueAt( ctx );
}

// Pre-allocate memory for a large hash; the hash grows by itself, so nothing is needed
// HAllocate( hHash, nCount ) --> NIL
FUNC( HALLOCATE )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HALLOCATE" );
}

// Replace all soft carriage returns in a character string with hard carriage returns
// HardCR( cString ) --> cConvertedString
FUNC( HARDCR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "HARDCR" );

   textHardCR( ctx );
}

// Create a new hash
// Hash( [xKey1, xValue1 [, xKeyN, xValueN]] ) --> hHash
FUNC( HASH )
{
   int count = pcount( ctx );
   int i;

   ARGCHECK( ctx, count % 2 == 0, "HASH" );
   for( i = 1; i < count; i += 2 )
      ARGCHECK( ctx, hashIsKey( paritem( ctx, i ) ), "HASH" );

   hashHash( ctx );
}

// Create an entire copy of a hash
// HClone( hHash ) --> hClone
FUNC( HCLONE )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HCLONE" );

   hashHClone( ctx );
}

// Copy key/value pairs from a hash into another hash; xMode is HASH_UNION (default), HASH_INTERSECT,
// HASH_DIFFERENCE, HASH_REMOVE from hash.ch or a block {| xKey, xValue, nPos | lCopy }
// HCopy( hSource, hTarget, [nStart], [nCount], [xMode] ) --> hTarget
FUNC( HCOPY )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISHASH( ctx, 2 ), "HCOPY" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ) || ARG_ISNIL( ctx, 3 ), "HCOPY" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ) || ARG_ISNIL( ctx, 4 ), "HCOPY" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNUM( ctx, 5 ) || ARG_ISBLOCK( ctx, 5 ) || ARG_ISNIL( ctx, 5 ), "HCOPY" );

   size_t start = ( size_t )IIF( ARG_ISNUM( ctx, 3 ), parnint( ctx, 3 ), 1 );
   int64_t count = IIF( ARG_ISNUM( ctx, 4 ), parnint( ctx, 4 ), -1 );
   int mode = IIF( ARG_ISNUM( ctx, 5 ), parni( ctx, 5 ), HASH_UNION );
   const ITEM *code = IIF( ARG_ISBLOCK( ctx, 5 ), paritem( ctx, 5 ), NULL );

   hashMerge( ctx, ( ITEM * )paritem( ctx, 2 ), paritem( ctx, 1 ), start, count, mode, code );
   ItemReturn( ctx, paritem( ctx, 2 ) );
}

// Remove a key/value pair from the hash by its key
// HDel( hHash, xKey ) --> NIL
FUNC( HDEL )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && hashIsKey( paritem( ctx, 2 ) ), "HDEL" );

   hashDel( ( ITEM * )paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

// Remove a key/value pair from the hash by its ordinal position
// HDelAt( hHash, nPos ) --> NIL
FUNC( HDELAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HDELAT" );

   if( !hashDelAt( ( ITEM * )paritem( ctx, 1 ), ( size_t )parnint( ctx, 2 ) ) )
      ( void )errorRaise( ctx->result, 1187, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

// Evaluate a code block with each hash element; the block gets the key, the value and the position
// HEval( hHash, bBlock, [nStart], [nCount] ) --> hHash
FUNC( HEVAL )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISBLOCK( ctx, 2 ), "HEVAL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ) || ARG_ISNIL( ctx, 3 ), "HEVAL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ) || ARG_ISNIL( ctx, 4 ), "HEVAL" );

   hashHEval( ctx );
}

// Convert a Hex string to a numeric value
// HexToNum( cHexString ) --> nNumber
FUNC( HEXTONUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "HEXTONUM" );

   hexToNum( ctx );
}

// Convert a Hex encoded character string to an ASCII string
// HexToStr( cHexString ) --> cASCIIstring
FUNC( HEXTOSTR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "HEXTOSTR" );

   size_t length = 0;
   char *result = hexDecode( parc( ctx, 1 ), parclen( ctx, 1 ), &length );

   retclen_buffer( ctx, result, length );
}

// Copy the same value into all key/value pairs
// HFill( Hash, xValue ) --> NIL
FUNC( HFILL )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && pcount( ctx ) >= 2, "HFILL" );

   size_t i;

   for( i = 1; i <= hashLen( paritem( ctx, 1 ) ); ++i )
      ItemCopy( hashValueAt( paritem( ctx, 1 ), i ), paritem( ctx, 2 ) );
}

// Retrieve the value associated with a specified key
// HGet( hHash, xKey ) --> xValue
FUNC( HGET )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && hashIsKey( paritem( ctx, 2 ) ), "HGET" );

   hashHGet( ctx );
}

// Check if a hash is compatible with an associative array; a hash always keeps the order of adding
// HGetAACompatibility( hHash ) --> lIsAssocArray
FUNC( HGETAACOMPATIBILITY )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETAACOMPATIBILITY" );

   retl( ctx, 1 );
}

// Retrieve the AutoAdd attribute of a hash
// HGetAutoAdd( hHash ) --> lIsAutoAdd
FUNC( HGETAUTOADD )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETAUTOADD" );

   retl( ctx, ( hashFlags( paritem( ctx, 1 ) ) & HASH_AUTOADD ) != 0 );
}

// Retrieve the case sensitivity attribute of a hash
// HGetCaseMatch( hHash ) --> lIsCaseSensitive
FUNC( HGETCASEMATCH )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETCASEMATCH" );

   retl( ctx, ( hashFlags( paritem( ctx, 1 ) ) & HASH_CASEMATCH ) != 0 );
}

// Retrieve the key from a hash by its ordinal position
// HGetKeyAt( hHash, nPos ) --> xKey
FUNC( HGETKEYAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HGETKEYAT" );

   hashHGetKeyAt( ctx );
}

// Collect all keys from a hash in an array
// HGetKeys( hHash ) --> aKeys
FUNC( HGETKEYS )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETKEYS" );

   hashHGetList( ctx, 0 );
}

// Retrieve a key/value pair from a hash by its ordinal position
// HGetPairAt( hHash, nPos ) --> { xKey, xValue }
FUNC( HGETPAIRAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HGETPAIRAT" );

   hashHGetPairAt( ctx );
}

// Check if a hash is partitioned; a hash is never partitioned, it has one table of slots
// HGetPartition( hHash, [@nPageSize], [@nLevel] ) --> lIsPartitioned
FUNC( HGETPARTITION )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETPARTITION" );

   retl( ctx, 0 );
}

// Retrieve the ordinal position of a key in a hash
// HGetPos( hHash, xKey ) --> nPos
FUNC( HGETPOS )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && hashIsKey( paritem( ctx, 2 ) ), "HGETPOS" );

   retnint( ctx, ( int64_t )hashPos( paritem( ctx, 1 ), paritem( ctx, 2 ) ) );
}

// Retrieve the sort order of all keys in an associative array; it is the order of adding: 1, 2, 3...
// HGetVaaPos( hArray ) --> aSortOrder
FUNC( HGETVAAPOS )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETVAAPOS" );

   hashHGetVaaPos( ctx );
}

// Retrieve the value from a hash by its ordinal position
// HGetValueAt( hHash, nPos ) --> xValue
FUNC( HGETVALUEAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "HGETVALUEAT" );

   hashHGetValueAt( ctx );
}

// Collect all values from a hash in an array
// HGetValues( hHash ) --> aValues
FUNC( HGETVALUES )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HGETVALUES" );

   hashHGetList( ctx, 1 );
}

// Determine if a key is present in a hash
// HHasKey( hHash, xKey ) --> lExists
FUNC( HHASKEY )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && hashIsKey( paritem( ctx, 2 ) ), "HHASKEY" );

   retl( ctx, hashPos( paritem( ctx, 1 ), paritem( ctx, 2 ) ) != 0 );
}

// Merge the contents of an entire hash into another hash; xMode as in HCopy()
// HMerge( hTarget, hSource, [xMode] ) --> hTarget
FUNC( HMERGE )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISHASH( ctx, 2 ), "HMERGE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ) || ARG_ISBLOCK( ctx, 3 ) || ARG_ISNIL( ctx, 3 ), "HMERGE" );

   int mode = IIF( ARG_ISNUM( ctx, 3 ), parni( ctx, 3 ), HASH_UNION );
   const ITEM *code = IIF( ARG_ISBLOCK( ctx, 3 ), paritem( ctx, 3 ), NULL );

   hashMerge( ctx, ( ITEM * )paritem( ctx, 1 ), paritem( ctx, 2 ), 1, -1, mode, code );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Search a value in a hash, compared as in AScan(); a block gets the key, the value and the position
// HScan( hHash, xValue, [nStart], [nCount], [lExact], [lASCII] ) --> nPos
FUNC( HSCAN )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HSCAN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ) || ARG_ISNIL( ctx, 3 ), "HSCAN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ) || ARG_ISNIL( ctx, 4 ), "HSCAN" );

   ITEM nil = ITEM_NIL_INIT;
   const ITEM *search = IIF( paritem( ctx, 2 ) != NULL, paritem( ctx, 2 ), &nil );
   size_t start = ( size_t )IIF( ARG_ISNUM( ctx, 3 ), parnint( ctx, 3 ), 1 );
   int64_t count = IIF( ARG_ISNUM( ctx, 4 ), parnint( ctx, 4 ), -1 );
   int exact = ARG_ISLOG( ctx, 5 ) && parl( ctx, 5 );

   retnint( ctx, ( int64_t )hashScan( ctx, paritem( ctx, 1 ), search, start, count, exact ) );
}

// Associate a value with a key in a hash
// HSet( hHash, xKey, xValue ) --> NIL
FUNC( HSET )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && hashIsKey( paritem( ctx, 2 ) ), "HSET" );

   hashAdd( ( ITEM * )paritem( ctx, 1 ), paritem( ctx, 2 ), paritem( ctx, 3 ) );
}

// Enable or disable associative array compatibility for an empty hash; a hash always keeps the order of
// adding, so it succeeds when it is turned on
// HSetAACompatibility( hHash, lToggle ) --> lSuccess
FUNC( HSETAACOMPATIBILITY )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISLOG( ctx, 2 ), "HSETAACOMPATIBILITY" );

   retl( ctx, parl( ctx, 2 ) );
}

// Change the AutoAdd attribute of a hash
// HSetAutoAdd( hHash, lOnOff ) --> hHash
FUNC( HSETAUTOADD )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISLOG( ctx, 2 ), "HSETAUTOADD" );

   hashSetFlags( ( ITEM * )paritem( ctx, 1 ), HASH_AUTOADD, parl( ctx, 2 ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Change the case sensitivity attribute of a hash
// HSetCaseMatch( hHash, lOnOff ) --> hHash
FUNC( HSETCASEMATCH )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISLOG( ctx, 2 ), "HSETCASEMATCH" );

   hashSetFlags( ( ITEM * )paritem( ctx, 1 ), HASH_CASEMATCH, parl( ctx, 2 ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Partition a linear hash for improved performance; the table of slots grows by itself, so nothing is needed
// HSetPartition( hHash, nPageSize, [nLevel] ) --> NIL
FUNC( HSETPARTITION )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ), "HSETPARTITION" );
}

// Change the value in a hash by its ordinal position
// HSetValueAt( hHash, nPos, xValue ) --> NIL
FUNC( HSETVALUEAT )
{
   ARGCHECK( ctx, ARG_ISHASH( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && pcount( ctx ) >= 3, "HSETVALUEAT" );

   hashHSetValueAt( ctx );
}

// Convert a xDev numeric to a 16-bit binary integer
// I2Bin( nInteger ) --> cBinaryInteger
FUNC( I2BIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "I2BIN" );

   char buffer[2];

   uint16_t value = ( uint16_t )parni( ctx, 1 );

   buffer[0] = ( char )( value & 0xFF );
   buffer[1] = ( char )( ( value >> 8 ) & 0xFF );

   retclen( ctx, buffer, sizeof( buffer ) );
}

// Halt idle task processing for a number of seconds
// IdleSleep( nSeconds ) --> NIL
FUNC( IDLESLEEP )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "IDLESLEEP" );
   sysSleep( parnd( ctx, 1 ) );
}

// Return the largest FLOAT64 number
// Infinity() --> nLargestNumber
FUNC_ALIAS( INFINITY, XDEV_INFINITY )
{
   retnd( ctx, DBL_MAX );
}

// Extract a character from the keyboard buffer or a mouse event
// Inkey( [nSeconds], [nEventMask] ) --> nInkeyCode
FUNC( INKEY )
{
   GTCHECK( ctx, "INKEY" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNUM( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "INKEY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNUM( ctx, 2 ), "INKEY" );

   int argc = pcount( ctx );
   int bWait = argc == 1 || ( argc > 1 && ARG_ISNUM( ctx, 1 ) );

   retni( ctx, inkey( bWait, parnd( ctx, 1 ), IIF( argc > 1, parni( ctx, 2 ), INKEY_ALL ) ) );
}

// Convert a numeric value to an integer
// Int( nExp ) --> nInteger
FUNC( INT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "INT" );

   mathInt( ctx );
}

// Convert an unsigned 16-bit or 32-bit integer to a signed one; 0 for an invalid argument
// IntNeg( nUnsigned | cHexUnsigned, [l32Bit] ) --> nSigned
FUNC( INTNEG )
{
   numSigned( ctx );
}

// Convert a signed 16-bit or 32-bit integer to an unsigned one; 0 for an invalid argument
// IntPos( nSigned | cHexSigned, [l32Bit] ) --> nUnsigned
FUNC( INTPOS )
{
   numUnsigned( ctx );
}

// Exchange the foreground and background color
// InvertAttr( xColor ) --> nInvertedAttribute
FUNC( INVERTATTR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "INVERTATTR" );

   retni( ctx, colorInvert( colorArg( ctx, 1, 0 ) ) );
}

// Exchange the foreground and background color on the screen
// InvertWin( [nTop], [nLeft], [nBottom], [nRight] ) --> cNull
FUNC( INVERTWIN )
{
   GTCHECK( ctx, "INVERTWIN" );

   screenInvertWin( ctx );
}

// Convert "Yes" in a national language to a logical value
// IsAffirm( cChar ) --> lIsYes
FUNC( ISAFFIRM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISAFFIRM" );

   sysNationAnswer( ctx, 0 );
}

// Check if the first character of a string is alpha-numeric
// IsAlNum( cString ) --> lIsAlphaNumeric
FUNC( ISALNUM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISALNUM" );

   retl( ctx, utf8IsAlnum( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Determine if the leftmost character in a string is alphabetic
// IsAlpha( cString ) --> lBoolean
FUNC( ISALPHA )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISALPHA" );

   retl( ctx, utf8IsAlpha( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Test if the value returned by an expression is an array
// IsArray( expression ) --> lIsArray
FUNC( ISARRAY )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_ARRAY( item ) && !IS_OBJECT( item ) );
}

// Check if the first character of a string is a 7-bit ASCII character
// IsAscii( cString ) --> lIs7BitChar
FUNC( ISASCII )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISASCII" );

   retl( ctx, parclen( ctx, 1 ) > 0 && ( unsigned char )parc( ctx, 1 )[0] < 128 );
}

// Test a bit of a number; nBitPos 1 is the lowest bit, .F. for an invalid argument
// IsBit( nLong | cHexLong, [nBitPos] ) --> lSet
FUNC( ISBIT )
{
   numIsBit( ctx );
}

// Test if the value returned by an expression is a Code block
// IsBlock( expression ) --> lIsCodeblock
FUNC( ISBLOCK )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_BLOCK( item ) );
}

// Test if the value returned by an expression is a character string
// IsCharacter( expression ) --> lIsCharacter
FUNC( ISCHARACTER )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_STRING( item ) );
}

// Check if the first character of a string is a control character
// IsCntrl( cString ) --> lIsCtrlChar
FUNC( ISCNTRL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISCNTRL" );

   unsigned char c = IIF( parclen( ctx, 1 ) > 0, ( unsigned char )parc( ctx, 1 )[0], 0 );

   retl( ctx, ( c >= 1 && c <= 31 ) || c == 127 );
}

// Determine if the current computer has color capability
// IsColor( ) --> lBoolean
FUNC( ISCOLOR )
{
   GTCHECK( ctx, "ISCOLOR" );

   retl( ctx, IsColor() );
}

// Determine if the current computer has color capability, as IsColor()
// IsColour( ) --> lBoolean
FUNC( ISCOLOUR )
{
   GTCHECK( ctx, "ISCOLOUR" );

   retl( ctx, IsColour() );
}

// Test if the value returned by an expression is a Date
// IsDate( expression ) --> lIsDate
FUNC( ISDATE )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_DATE( item ) );
}

// Check if the default color is set
// IsDefColor( ) --> lIsDefaultColor
FUNC( ISDEFCOLOR )
{
   GTCHECK( ctx, "ISDEFCOLOR" );

   unsigned char colors[CLRSTR_LEN + 1];

   gtGetColorStr( colors );
   retl( ctx, strcmp( ( const char * )colors, "W/N,N/W,N/N,N/N,N/W" ) == 0 );
}

// Determine if the leftmost character in a string is a digit
// IsDigit( cString ) --> lBoolean
FUNC( ISDIGIT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISDIGIT" );

   retl( ctx, parclen( ctx, 1 ) > 0 && isdigit( ( unsigned char )parc( ctx, 1 )[0] ) );
}

// Check whether a drive letter is a drive of the system; .F. on Linux, which has no drives
// IsDisk( cDrive ) --> lDriveExists
FUNC( ISDISK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISDISK" );

   fsIsDiskCall( ctx );
}

// Check if the first character of a string is a 7-bit graphical ASCII character
// IsGraph( cString ) --> lIs7BitGraphicalChar
FUNC( ISGRAPH )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISGRAPH" );

   retl( ctx, parclen( ctx, 1 ) > 0 && isgraph( ( unsigned char )parc( ctx, 1 )[0] ) );
}

// Test if the value returned by an expression is a Hash
// IsHash( expression ) --> lIsHash
FUNC( ISHASH )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_HASH( item ) );
}

// Check if a Date value belongs to a leap year
// IsLeap( [dDate] ) --> lIsLeapYear
FUNC( ISLEAP )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "ISLEAP" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retl( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retl( ctx, dateIsLeap( year ) );
}

// Test if the value returned by an expression is a logical value
// IsLogical( expression ) --> lIsLogical
FUNC( ISLOGICAL )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_LOGICAL( item ) );
}

// Determine if the leftmost character is a lowercase letter
// IsLower( cString ) --> lBoolean
FUNC( ISLOWER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISLOWER" );

   retl( ctx, utf8IsLower( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Test if the value returned by an expression is a Memo value
// IsMemo( expression ) --> lIsMemo
FUNC( ISMEMO )
{
   retl( ctx, 0 );
}

// Convert "No" in a national language to a logical value
// IsNegative( cChar ) --> lIsNo
FUNC( ISNEGATIVE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISNEGATIVE" );

   sysNationAnswer( ctx, 1 );
}

// Test if the value returned by an expression is NIL
// IsNIL( expression ) --> lIsNIL
FUNC( ISNIL )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item == NULL || IS_NIL( item ) );
}

// Test if the value returned by an expression is a numeric value
// IsNumber( expression ) --> lIsNumber
FUNC( ISNUMBER )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_NUMERIC( item ) );
}

// Test if the value returned by an expression is an object
// IsObject( expression ) --> lIsObject
FUNC( ISOBJECT )
{
   const ITEM *item = paritem( ctx, 1 );

   retl( ctx, item != NULL && IS_OBJECT( item ) );
}

// Check if the first character of a string is a printable 7-bit ASCII character
// IsPrint( cString ) --> lIs7BitPrintableChar
FUNC( ISPRINT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISPRINT" );

   retl( ctx, parclen( ctx, 1 ) > 0 && isprint( ( unsigned char )parc( ctx, 1 )[0] ) );
}

// Determine whether LPT1, or the given printer port, is ready
// IsPrinter( [cPort] ) --> lReady
FUNC( ISPRINTER )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "ISPRINTER" );

   retl( ctx, sysPrinterReady( IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), NULL ) ) );
}

// Check if the first character of a string is a punctuation character
// IsPunct( cString ) --> lIsPunctuationChar
FUNC( ISPUNCT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISPUNCT" );

   retl( ctx, parclen( ctx, 1 ) > 0 && ispunct( ( unsigned char )parc( ctx, 1 )[0] ) );
}

// Check if the first character of a string is a white-space character
// IsSpace( cString ) --> lIsWhiteSpaceChar
FUNC( ISSPACE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISSPACE" );

   retl( ctx, parclen( ctx, 1 ) > 0 && isspace( ( unsigned char )parc( ctx, 1 )[0] ) );
}

// Determine if the leftmost character in a string is uppercase
// IsUpper( cString ) --> lBoolean
FUNC( ISUPPER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISUPPER" );

   retl( ctx, utf8IsUpper( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Check if the first character of a string is a hexadecimal digit
// IsXDigit( cString ) --> lIsHexDigit
FUNC( ISXDIGIT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "ISXDIGIT" );

   retl( ctx, parclen( ctx, 1 ) > 0 && isxdigit( ( unsigned char )parc( ctx, 1 )[0] ) );
}

// Justify the characters of a string to the left
// JustLeft( cString, [xChar] ) --> cResult
FUNC( JUSTLEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "JUSTLEFT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "JUSTLEFT" );

   textJustLeft( ctx );
}

// Justify the characters of a string to the right
// JustRight( cString, [xChar] ) --> cResult
FUNC( JUSTRIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "JUSTRIGHT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "JUSTRIGHT" );

   textJustRight( ctx );
}

// Determine the state of special keys like Ctrl or Shift keys
// KbdStat( ) --> nKeyState
FUNC( KBDSTAT )
{
   GTCHECK( ctx, "KBDSTAT" );

   screenKbdStat( ctx );
}

// Stuff a string into the keyboard buffer, clearing any pending keystrokes
// hidden runtime target of the KEYBOARD <cString> command
// Keyboard( cString )
FUNC( KEYBOARD )
{
   GTCHECK( ctx, "KEYBOARD" );

   screenKeyboard( ctx );
}

// Put key codes or the characters of a string at the end of the keyboard buffer
// KeyPut( nInkeyCode | cText | aKeys ) --> NIL
FUNC( KEYPUT )
{
   GTCHECK( ctx, "KEYPUT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ) || ARG_ISARRAY( ctx, 1 ), "KEYPUT" );

   screenKeyPut( ctx );
}

// Query or change the status of the Caps lock key
// KSetCaps( [lNewMode] ) --> lOldMode
FUNC( KSETCAPS )
{
   GTCHECK( ctx, "KSETCAPS" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "KSETCAPS" );

   screenKSet( ctx, GT_KBD_CAPSLOCK );
}

// Query or change the status of the Insert/Overwrite key
// KSetIns( [lNewMode] ) --> lOldMode
FUNC( KSETINS )
{
   GTCHECK( ctx, "KSETINS" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "KSETINS" );

   screenKSet( ctx, GT_KBD_INSERT );
}

// Query or change the status of the Num lock key
// KSetNum( [lNewMode] ) --> lOldMode
FUNC( KSETNUM )
{
   GTCHECK( ctx, "KSETNUM" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "KSETNUM" );

   screenKSet( ctx, GT_KBD_NUMLOCK );
}

// Query or change the status of the Scroll lock key
// KSetScroll( [lNewMode] ) --> lOldMode
FUNC( KSETSCROLL )
{
   GTCHECK( ctx, "KSETSCROLL" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "KSETSCROLL" );

   screenKSet( ctx, GT_KBD_SCROLOCK );
}

// Convert a xDev numeric value to a 32-bit binary integer
// L2Bin( nExp ) --> cBinaryInteger
FUNC( L2BIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "L2BIN" );

   char buffer[4];
   size_t i;

   uint32_t value = ( uint32_t )parnint( ctx, 1 );

   for( i = 0; i < 4; ++i )
      buffer[i] = ( char )( ( value >> ( i * 8 ) ) & 0xFF );

   retclen( ctx, buffer, sizeof( buffer ) );
}

// Return the number of days in a month
// LastDayOM( dDate | nMonth ) --> nDaysInMonth
FUNC( LASTDAYOM )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "LASTDAYOM" );

   dateLastDayOM( ctx );
}

// Return INKEY( ) value of last key extracted from the keyboard
// LastKey( ) --> nInkeyCode
FUNC( LASTKEY )
{
   retni( ctx, inkeyLast( INKEY_ALLEVENTS ) );
}

// Extract substring beginning with first character in a string
// Left( cString, nCount ) --> cSubString
FUNC( LEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LEFT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "LEFT" );

   utf8Left( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parnint( ctx, 2 ) );
}

// Return the number of characters of a string or the number of array elements
// Len( cString | aTarget ) --> nCount
FUNC( LEN )
{
   textLen( ctx );
}

// Return the number of characters a numeric value needs for display
// LenNum( nNumber ) --> nLength
FUNC( LENNUM )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LENNUM" );

   retni( ctx, mathDisplayLength( paritem( ctx, 1 ) ) );
}

// Calculate the natural logarithm of a numeric value
// Log( nExp ) --> nNaturalLog
FUNC( LOG )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LOG" );

   retnd( ctx, log( parnd( ctx, 1 ) ) );
}

// Calculate the base-10 logarithm
// Log10( nValue ) --> nLogarithm
FUNC( LOG10 )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LOG10" );

   mathRetnd( ctx, log10( parnd( ctx, 1 ) ), "LOG10" );
}

// Convert uppercase characters to lowercase
// Lower( cString ) --> cLowerString
FUNC( LOWER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LOWER" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   char *result = ( char * )xgrab( length + 1 );

   length = utf8Case( result, text, length, 0 );
   result[length] = '\0';

   retclen_buffer( ctx, result, length );
}

// Convert a logical value to a character
// LToC( [lLogic] ) --> cChar
FUNC( LTOC )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "LTOC" );

   retc( ctx, IIF( parl( ctx, 1 ), "T", "F" ) );
}

// Convert a logical value to a numeric value
// LToN( [lLogic] ) --> nLogic
FUNC( LTON )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "LTON" );

   retni( ctx, IIF( parl( ctx, 1 ), 1, 0 ) );
}

// Remove leading spaces from a character string
// LTrim( cString ) --> cTrimString
FUNC( LTRIM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LTRIM" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );

   while( length > 0 && *text == ' ' )
   {
      ++text;
      --length;
   }

   retclen( ctx, text, length );
}

// Create a directory, as DirMake()
// MakeDir( cNewDir ) --> nSuccess
FUNC( MAKEDIR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MAKEDIR" );

   retni( ctx, IIF( fsDirMake( parc( ctx, 1 ) ), 0, fsError() ) );
}

// Calculate the mantissa of a floating point number
// Mantissa( nFloat ) --> nMantissa
FUNC( MANTISSA )
{
   int exponent;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MANTISSA" );

   retnd( ctx, frexp( parnd( ctx, 1 ), &exponent ) * 2.0 );
}

// Return the larger of two numeric or date values
// Max( nExp1, nExp2 ) --> nLarger
FUNC( MAX )
{
   ARGCHECK( ctx, ( ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) ) || ( ARG_ISDATE( ctx, 1 ) && ARG_ISDATE( ctx, 2 ) ), "MAX" );

   mathMax( ctx );
}

// Determine the maximum visible screen column
// MaxCol( ) --> nColumn
FUNC( MAXCOL )
{
   GTCHECK( ctx, "MAXCOL" );

   retni( ctx, MaxCol() );
}

// Return the longest line in an ASCII formatted character string
// MaxLine( cText ) --> nMaxLineLength
FUNC( MAXLINE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MAXLINE" );

   retnint( ctx, ( int64_t )textLines( parc( ctx, 1 ), parclen( ctx, 1 ), 80, 1 ) );
}

// Determine the maximum visible screen row
// MaxRow( ) --> nRow
FUNC( MAXROW )
{
   GTCHECK( ctx, "MAXROW" );

   retni( ctx, MaxRow() );
}

// Determine the mouse cursor's screen column position
// MCol( ) --> nCurrentMouseColumn
FUNC( MCOL )
{
   GTCHECK( ctx, "MCOL" );

   retni( ctx, MCol() );
}

// Calculate a message digest for a stream of data using the MD5 algorithm
// MD5( cString ) --> cMD5
FUNC( MD5 )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MD5" );

   MD5_STATE md5;
   char hex[33];

   md5Init( &md5 );
   md5Update( &md5, parc( ctx, 1 ), parclen( ctx, 1 ) );
   md5Final( &md5, hex );
   retclen( ctx, hex, 32 );
}

// Calculate a message digest for a file using the MD5 algorithm
// MD5File( cFileName ) --> cMD5
FUNC( MD5FILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MD5FILE" );

   fsMD5FileCall( ctx );
}

// Determine the double-click speed threshold of the mouse
// MDblClk( [nNewSpeed] ) --> nSpeed
FUNC( MDBLCLK )
{
   GTCHECK( ctx, "MDBLCLK" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "MDBLCLK" );

   retni( ctx, MDblClk( IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) ) );
}

// Format a date as "Month dd, yy"
// MDY( [dDate] ) --> cDate
FUNC( MDY )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "MDY" );

   dateMDY( ctx );
}

// Extract a line of text from a character string or memo field
// MemoLine( cString, [nLineLength], [nLineNumber], [nTabSize], [lWrap] ) --> cLine
FUNC( MEMOLINE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MEMOLINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "MEMOLINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parnd( ctx, 2 ) < 0x1p62, "MEMOLINE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "MEMOLINE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "MEMOLINE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "MEMOLINE" );

   textMemoLine( ctx );
}

// Return the contents of a disk file as a character string
// MemoRead( cFile, [lKeepEof] ) --> cString
FUNC( MEMOREAD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MEMOREAD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "MEMOREAD" );

   fsMemoReadCall( ctx );
}

// Determine the amount of available free pool memory
// Memory( nExp ) --> nKbytes
FUNC( MEMORY )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MEMORY" );

   /* xDev has no fixed pool: character values (0), the largest block (1) and RUN (2) can use
      the free physical memory */
   int pool = parni( ctx, 1 );

   retnint( ctx, IIF( pool >= 0 && pool <= 2, ( int64_t )( sysMemoryAvail() / 1024 ), 0 ) );
}

// Replace carriage return/linefeeds in character strings
// MemoTran( cString, [cReplaceHardCR], [cReplaceSoftCR] ) --> cNewString
FUNC( MEMOTRAN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MEMOTRAN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "MEMOTRAN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "MEMOTRAN" );

   textMemoTran( ctx );
}

// Write a character string or memo field to a disk file
// MemoWrit( cFile, cString, [lAddEof := .T.] ) --> lSuccess
FUNC( MEMOWRIT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MEMOWRIT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "MEMOWRIT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "MEMOWRIT" );

   fsMemoWritCall( ctx );
}

// Hide the mouse pointer, as MSetCursor( .F. )
// MHide( ) --> NIL
FUNC( MHIDE )
{
   GTCHECK( ctx, "MHIDE" );

   MHide();
}

// Define a time delay in milliseconds
// MilliSec( nMilliSeconds ) --> cNull
FUNC( MILLISEC )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MILLISEC" );

   sysSleep( parnd( ctx, 1 ) / 1000.0 );
   retc( ctx, "" );
}

// Return the current UTC time as a Julian timestamp in milliseconds
// MilliSeconds( ) --> nMilliSeconds
FUNC( MILLISECONDS )
{
   retnint( ctx, dateMilliSeconds() );
}

// Return the smaller of two numeric or date values
// Min( nExp1, nExp2 ) --> nSmaller
FUNC( MIN )
{
   ARGCHECK( ctx, ( ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) ) || ( ARG_ISDATE( ctx, 1 ) && ARG_ISDATE( ctx, 2 ) ), "MIN" );

   mathMin( ctx );
}

// Count the number of lines in a character string or memo field
// MLCount( cString, [nLineLength], [nTabSize], [lWrap] ) --> nLines
FUNC( MLCOUNT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MLCOUNT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "MLCOUNT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "MLCOUNT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "MLCOUNT" );

   textMLCount( ctx );
}

// Return position of a string based on line and column position
// MLCToPos( cText, nWidth, nLine, nCol, [nTabSize], [lWrap] ) --> nPosition
FUNC( MLCTOPOS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MLCTOPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "MLCTOPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "MLCTOPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ), "MLCTOPOS" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "MLCTOPOS" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISLOG( ctx, 6 ), "MLCTOPOS" );

   textMLCToPos( ctx );
}

// Determine the press status of the left mouse button
// MLeftDown( ) --> lIsPressed
FUNC( MLEFTDOWN )
{
   GTCHECK( ctx, "MLEFTDOWN" );

   retl( ctx, MLeftDown() );
}

// Determine the position of a line in a string or memo field
// MLPos( cString, nLineLength, nLine, [nTabSize], [lWrap] ) --> nPosition
FUNC( MLPOS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MLPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "MLPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "MLPOS" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "MLPOS" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "MLPOS" );

   textMLPos( ctx );
}

// Return the dBASE III PLUS modulus of two numbers
// Mod( nDividend, nDivisor ) --> nRemainder
FUNC( MOD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MOD" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "MOD" );

   mathMod( ctx );
}

// Call a public function of a module loaded by ModuleLoad()
// ModuleCall( nHandle, cFunction, [xArg1, ...] ) --> xResult
FUNC( MODULECALL )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MODULECALL" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "MODULECALL" );

   moduleCall( ctx );
}

// Load a DLL module built by xdev --shared and run its INIT procedures
// ModuleLoad( cFile ) --> nHandle
FUNC( MODULELOAD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MODULELOAD" );

   moduleLoad( ctx );
}

// Run the EXIT procedures of a module loaded by ModuleLoad() and free it
// ModuleUnload( nHandle ) --> lUnloaded
FUNC( MODULEUNLOAD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MODULEUNLOAD" );

   moduleUnload( ctx );
}

// Convert a date value to the number of the month
// Month( dDate ) --> nMonth
FUNC( MONTH )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "MONTH" );

   int year, month, day;

   long julian = pardl( ctx, 1 );

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retni( ctx, month );
}

// Return line/ column position of a string based on a position
// MPosToLC( cText, nWidth, nPos, [nTabSize], [lWrap] ) --> aLineColumn
FUNC( MPOSTOLC )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MPOSTOLC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "MPOSTOLC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "MPOSTOLC" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "MPOSTOLC" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "MPOSTOLC" );

   textMPosToLC( ctx );
}

// Determine if a mouse is present
// MPresent( ) --> lIsPresent
FUNC( MPRESENT )
{
   GTCHECK( ctx, "MPRESENT" );

   retl( ctx, MPresent() );
}

// Re-establish a state of the mouse saved by MSaveState(): the region, the visibility, then the position
// MRestState( aState ) --> NIL
FUNC( MRESTSTATE )
{
   GTCHECK( ctx, "MRESTSTATE" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ) && ArrayLen( param( ctx, 1, IT_ARRAY ) ) >= 7, "MRESTSTATE" );

   const ITEM *array = param( ctx, 1, IT_ARRAY );
   MouseSaveState state;

   /* An edge of the region that is not a number is the edge of the screen */
   state.row = ArrayGetNI( array, 1 );
   state.col = ArrayGetNI( array, 2 );
   state.visible = IIF( ArrayGetL( array, 3 ), T, F );
   state.region.top = IIF( ( ArrayGetType( array, 4 ) & IT_NUMERIC ) != 0, ArrayGetNI( array, 4 ), NIL );
   state.region.left = IIF( ( ArrayGetType( array, 5 ) & IT_NUMERIC ) != 0, ArrayGetNI( array, 5 ), NIL );
   state.region.bottom = IIF( ( ArrayGetType( array, 6 ) & IT_NUMERIC ) != 0, ArrayGetNI( array, 6 ), NIL );
   state.region.right = IIF( ( ArrayGetType( array, 7 ) & IT_NUMERIC ) != 0, ArrayGetNI( array, 7 ), NIL );
   MRestState( &state );
}

// Determine the status of the right mouse button
// MRightDown( ) --> lIsPressed
FUNC( MRIGHTDOWN )
{
   GTCHECK( ctx, "MRIGHTDOWN" );

   retl( ctx, MRightDown() );
}

// Determine a mouse cursor's screen row position
// MRow( ) --> nCurrentMouseRow
FUNC( MROW )
{
   GTCHECK( ctx, "MROW" );

   retni( ctx, MRow() );
}

// Save the state of the mouse for MRestState(): the position, the visibility and the region of MSetBounds();
// an edge of the region that is the edge of the screen is NIL
// MSaveState( ) --> { nRow, nCol, lVisible, nTop, nLeft, nBottom, nRight }
FUNC( MSAVESTATE )
{
   GTCHECK( ctx, "MSAVESTATE" );

   MouseSaveState state;

   MSaveState( &state );
   ArrayNew( ctx->result, 7 );
   ArraySetNI( ctx->result, 1, state.row );
   ArraySetNI( ctx->result, 2, state.col );
   ArraySetL( ctx->result, 3, state.visible == T );
   if( state.region.top != NIL )
      ArraySetNI( ctx->result, 4, state.region.top );

   if( state.region.left != NIL )
      ArraySetNI( ctx->result, 5, state.region.left );

   if( state.region.bottom != NIL )
      ArraySetNI( ctx->result, 6, state.region.bottom );

   if( state.region.right != NIL )
      ArraySetNI( ctx->result, 7, state.region.right );
}

// Set the region of the screen the mouse cursor is held in; an omitted edge is the edge of the screen
// MSetBounds( [nTop], [nLeft], [nBottom], [nRight] ) --> NIL
FUNC( MSETBOUNDS )
{
   GTCHECK( ctx, "MSETBOUNDS" );
   for( int index = 1; index <= 4; ++index )
      ARGCHECK_OPT( ctx, index, ARG_ISNIL( ctx, index ) || ARG_ISNUM( ctx, index ), "MSETBOUNDS" );

   int top = IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL );
   int left = IIF( ARG_ISNUM( ctx, 2 ), parni( ctx, 2 ), NIL );
   int bottom = IIF( ARG_ISNUM( ctx, 3 ), parni( ctx, 3 ), NIL );
   int right = IIF( ARG_ISNUM( ctx, 4 ), parni( ctx, 4 ), NIL );

   MSetBounds( top, left, bottom, right );
}

// Set the region the mouse pointer is held in, in rows and columns or with nMode LLM_COOR_GRAPH in pixels
// (x1, y1, x2, y2); an omitted edge is the edge of the screen. Return the region before: the elements LLM_CLIP_*
// MSetClip( [nTop], [nLeft], [nBottom], [nRight], [nMode] ) --> aOldRegion
FUNC( MSETCLIP )
{
   GTCHECK( ctx, "MSETCLIP" );
   for( int index = 1; index <= 5; ++index )
      ARGCHECK_OPT( ctx, index, ARG_ISNIL( ctx, index ) || ARG_ISNUM( ctx, index ), "MSETCLIP" );

   int top = IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL );
   int left = IIF( ARG_ISNUM( ctx, 2 ), parni( ctx, 2 ), NIL );
   int bottom = IIF( ARG_ISNUM( ctx, 3 ), parni( ctx, 3 ), NIL );
   int right = IIF( ARG_ISNUM( ctx, 4 ), parni( ctx, 4 ), NIL );
   MouseClip old = MSetClip( top, left, bottom, right, parni( ctx, 5 ) );

   ArrayNew( ctx->result, LLM_CLIP_LEN );
   ArraySetNI( ctx->result, LLM_CLIP_X1, old.x1 );
   ArraySetNI( ctx->result, LLM_CLIP_Y1, old.y1 );
   ArraySetNI( ctx->result, LLM_CLIP_X2, old.x2 );
   ArraySetNI( ctx->result, LLM_CLIP_Y2, old.y2 );
   ArraySetNI( ctx->result, LLM_CLIP_TOP, old.top );
   ArraySetNI( ctx->result, LLM_CLIP_LEFT, old.left );
   ArraySetNI( ctx->result, LLM_CLIP_BOTTOM, old.bottom );
   ArraySetNI( ctx->result, LLM_CLIP_RIGHT, old.right );
   ArraySetNI( ctx->result, LLM_CLIP_COOR_TYPE, old.coorType );
}

// Determine a mouse's visibility
// MSetCursor( [lVisible] ) --> lIsVisible
FUNC( MSETCURSOR )
{
   GTCHECK( ctx, "MSETCURSOR" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "MSETCURSOR" );

   retl( ctx, MSetCursor( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), NIL ) ) );
}

// Set a new position for the mouse cursor
// MSetPos( nRow, nCol ) --> NIL
FUNC( MSETPOS )
{
   GTCHECK( ctx, "MSETPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MSETPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "MSETPOS" );

   MSetPos( parni( ctx, 1 ), parni( ctx, 2 ) );
}

// Display the mouse pointer, as MSetCursor( .T. )
// MShow( ) --> NIL
FUNC( MSHOW )
{
   GTCHECK( ctx, "MSHOW" );

   MShow();
}

// Return the state of the mouse: the elements LLM_STATE_*; all zeros and .F. when there is no mouse.
// The presses of the buttons are counted since the last MState()
// MState( ) --> aState
FUNC( MSTATE )
{
   GTCHECK( ctx, "MSTATE" );

   MouseState state;

   MState( &state );
   ArrayNew( ctx->result, LLM_STATE_LEN );
   ArraySetNI( ctx->result, LLM_STATE_X, state.x );
   ArraySetNI( ctx->result, LLM_STATE_Y, state.y );
   ArraySetNI( ctx->result, LLM_STATE_ROW, state.row );
   ArraySetNI( ctx->result, LLM_STATE_COL, state.col );
   ArraySetNI( ctx->result, LLM_STATE_LEFT, state.left );
   ArraySetNI( ctx->result, LLM_STATE_RIGHT, state.right );
   ArraySetL( ctx->result, LLM_STATE_VISIBLE, state.visible == T );
   ArraySetNI( ctx->result, LLM_STATE_DRIVER, state.driver );
   ArraySetNI( ctx->result, LLM_STATE_SHAPE, state.shape );
   ArraySetNI( ctx->result, LLM_STATE_CLICKS_LEFT, state.clicksLeft );
   ArraySetNI( ctx->result, LLM_STATE_CLICKS_RIGHT, state.clicksRight );
}

// Return a message of the national language by its number from 1 to 13
// NationMsg( nMessageID ) --> cMessage
FUNC( NATIONMSG )
{
   sysNationMsg( ctx );
}

// Return the current workstation identification
// NetName( ) --> cWorkstationName
FUNC( NETNAME )
{
   char *name = sysNetName();

   retc( ctx, name );
   xfree( name );
}

// Read the pending key in the keyboard buffer
// NextKey( ) --> nInkeyCode
FUNC( NEXTKEY )
{
   GTCHECK( ctx, "NEXTKEY" );

   retni( ctx, inkeyNext( INKEY_ALL ) );
}

// Toggle snow suppression
// NoSnow( lToggle ) --> NIL
FUNC( NOSNOW )
{
   ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "NOSNOW" );

   NoSnow( IIF( parl( ctx, 1 ), T, F ) );
   ret( ctx );
}

// Convert an integer to a string of digits for a specified number base
// NToC( nInteger, [nBase], [nLength], [cPad] ) --> cString
FUNC( NTOC )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "NTOC" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "NTOC" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ( ARG_ISNUM( ctx, 3 ) && parnint( ctx, 3 ) >= 0 ), "NTOC" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "NTOC" );

   mathNToC( ctx );
}

// Convert a numeric week day to its name
// NToCDoW( nDayOfWeek ) --> cDayName
FUNC( NTOCDOW )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "NTOCDOW" );

   int64_t number = parnint( ctx, 1 );

   retc( ctx, IIF( number >= 1 && number <= 7, dateCDOW( ( int )number ), "" ) );
}

// Convert a numeric month to its name
// NToCMonth( nMonth ) --> cMonthName
FUNC( NTOCMONTH )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "NTOCMONTH" );

   int64_t number = parnint( ctx, 1 );

   retc( ctx, IIF( number >= 1 && number <= 12, dateCMonth( ( int )number ), "" ) );
}

// Convert a numeric color attribute to a color string
// NToColor( nColor, [lAsChar] ) --> cColor
FUNC( NTOCOLOR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "NTOCOLOR" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "NTOCOLOR" );

   screenNToColor( ctx );
}

// Return a null string ("")
// Nul( [xValue] ) --> cNullString
FUNC( NUL )
{
   retc( ctx, "" );
}

// Join numbers with a bitwise AND; -1 for an invalid argument
// NumAnd( nWord1 | cHexWord1, nWord2 | cHexWord2, [nWordN | cHexWordN, ...] ) --> nWordAnd
FUNC( NUMAND )
{
   numLogic( ctx, '&' );
}

// Count multiple occurrences of a substring within a string
// NumAt( cSearch, cString, [nSkipChars] ) --> nCount
FUNC( NUMAT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "NUMAT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "NUMAT" );

   textNumAt( ctx );
}

// Return the number of mouse buttons
// NumButtons( ) --> nButtonCount
FUNC( NUMBUTTONS )
{
   GTCHECK( ctx, "NUMBUTTONS" );

   retni( ctx, mouseCountButton() );
}

// Install and/or increments an internal counter value
// NumCount( [nValue], [lIsStart] ) --> nCounter
FUNC( NUMCOUNT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "NUMCOUNT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "NUMCOUNT" );

   mathCounter( ctx );
}

// Return the high byte of a 16-bit integer; -1 for an invalid argument
// NumHigh( nInteger | cHex ) --> nHighByte
FUNC( NUMHIGH )
{
   numByte( ctx, 1 );
}

// Return the number of lines in an ASCII formatted character string
// NumLine( cText, [nLineLength] ) --> nLineCount
FUNC( NUMLINE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "NUMLINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnd( ctx, 2 ) >= 1 ), "NUMLINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parnd( ctx, 2 ) < 0x1p63, "NUMLINE" );

   size_t width = ( size_t )parnintdef( ctx, 2, 80 );

   retnint( ctx, ( int64_t )textLines( parc( ctx, 1 ), parclen( ctx, 1 ), width, 0 ) );
}

// Return the low byte of a 16-bit integer; -1 for an invalid argument
// NumLow( nInteger | cHex ) --> nLowByte
FUNC( NUMLOW )
{
   numByte( ctx, 0 );
}

// Mirror 8 or 16 bits of a 16-bit integer; -1 for an invalid argument
// NumMirr( nInteger | cHex, [lEightBits] ) --> nInteger
FUNC( NUMMIRR )
{
   numMirror( ctx, 1, IIF( parl( ctx, 2 ), 8, 16 ), 0xFFFF );
}

// Mirror bits of a numeric integer value; -1 for an invalid argument
// NumMirrX( nMaxBits, nInteger | cHex ) --> nInteger
FUNC( NUMMIRRX )
{
   numMirror( ctx, 2, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), 0 ), UINT32_MAX );
}

// Return the 16-bit complement of a number; -1 for an invalid argument
// NumNot( nWord | cHexWord ) --> nNegatedWord
FUNC( NUMNOT )
{
   numNot( ctx );
}

// Join numbers with a bitwise OR; -1 for an invalid argument
// NumOr( nWord1 | cHexWord1, nWord2 | cHexWord2, [nWordN | cHexWordN, ...] ) --> nWordOr
FUNC( NUMOR )
{
   numLogic( ctx, '|' );
}

// Rotate the bits of a 16-bit value, or of its low byte, to the left; -1 for an invalid argument
// NumRol( nWord | cHexWord, nCount | cHexCount, [lLowByte] ) --> nWordRotated
FUNC( NUMROL )
{
   numRol( ctx );
}

// Convert a numeric value or a pointer to a Hex string
// NumToHex( nNum | pPointer, [nLen] ) --> cHexString
FUNC( NUMTOHEX )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISPOINTER( ctx, 1 ), "NUMTOHEX" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNUM( ctx, 2 ) || ARG_ISNIL( ctx, 2 ), "NUMTOHEX" );

   uint64_t value;
   size_t length = 0;
   char *result;

   if( ARG_ISPOINTER( ctx, 1 ) )
      value = ( uint64_t )( uintptr_t )parptr( ctx, 1 );
   else
      value = ( uint64_t )parnint( ctx, 1 );

   result = numToHex( value, parnidef( ctx, 2, 0 ), &length );
   retclen_buffer( ctx, result, length );
}

// Return the number of tokens in a string
// NumToken( cString, [cDelimiter], [nSkipWidth] ) --> nCount
FUNC( NUMTOKEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "NUMTOKEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "NUMTOKEN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "NUMTOKEN" );

   /* A number as the second argument is already nSkipWidth: NumToken( cString, 1 ) */
   size_t skip = ( size_t )parnintdef( ctx, IIF( ARG_ISNUM( ctx, 2 ), 2, 3 ), 0 );
   unsigned char isDelimiter[256];

   tokenDelimiters( IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL ), parclen( ctx, 2 ), isDelimiter );
   retnint( ctx, ( int64_t )tokenScan( parc( ctx, 1 ), parclen( ctx, 1 ), isDelimiter, skip, NULL ) );
}

// Join numbers with a bitwise exclusive OR; -1 for an invalid argument
// NumXor( nWord1 | cHexWord1, nWord2 | cHexWord2 ) --> nWordXor
FUNC( NUMXOR )
{
   numLogic( ctx, '^' );
}

// Count the occurrences of a substring in a character string, also those that overlap
// Occurs( cSubStr, cString ) --> nCount
FUNC( OCCURS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "OCCURS" );

   textOccurs( ctx );
}

// Return the operating system name
// OS( ) --> cOsName
FUNC( OS )
{
   retc( ctx, VER_PLATFORM );
}

// Return the operating specific drive separator character
// OsDriveSeparator( ) --> cDriveSeparator
FUNC( OSDRIVESEPARATOR )
{
   retc( ctx, OS_DRIVE_SEPARATOR );
}

// Return the mask that matches all files of the operating system
// OsFileMask( ) --> cMask
FUNC( OSFILEMASK )
{
   retc( ctx, "*" );
}

// Return the end-of-line character(s) to use with the current operating system
// OsNewLine( ) --> cEndOfLine
FUNC( OSNEWLINE )
{
   retc( ctx, eol() );
}

// Return the operating specific characters for paths
// OsPathDelimiters( ) --> cDelimiters
FUNC( OSPATHDELIMITERS )
{
   retc( ctx, OS_PATH_DELIMITERS );
}

// Return the operating specific separator character for a path list
// OsPathListSeparator( ) --> cSeparator
FUNC( OSPATHLISTSEPARATOR )
{
   retc( ctx, OS_PATH_LIST_SEPARATOR );
}

// Return the operating specific separator character for a path
// OsPathSeparator( ) --> cDelimiter
FUNC( OSPATHSEPARATOR )
{
   const char separator = OS_PATH_SEPARATOR;

   retclen( ctx, &separator, 1 );
}

// Write a list of values to the standard error device
// OutErr( exp list ) --> NIL
FUNC( OUTERR )
{
   consoleOut( ctx, 0, 2 );
   ret( ctx );
}

// Write a list of values to the standard output device
// OutStd( exp list ) --> NIL
FUNC( OUTSTD )
{
   consoleOut( ctx, 0, 1 );
   ret( ctx );
}

// Pad character, date, and numeric values with a fill character on the right, like PadR()
// Pad( exp, nLength, [cFillChar] ) --> cPaddedString
FUNC( PAD )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "PAD" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "PAD" );
   ARGCHECK_OPT( ctx, 3, ARG_ISCHAR( ctx, 3 ), "PAD" );

   int64_t width = parnint( ctx, 2 );

   /* Pad() is PadR(), nLength counts characters and the fill character may be any UTF-8 character */
   utf8Pad( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), width, parc( ctx, 3 ), parclen( ctx, 3 ), 0, 1, "PAD" );
}

// PadC character, date, and numeric values with a fill character
// PadC( exp, nLength, [cFillChar] ) --> cPaddedString
FUNC( PADC )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "PADC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "PADC" );
   ARGCHECK_OPT( ctx, 3, ARG_ISCHAR( ctx, 3 ), "PADC" );

   int64_t width = parnint( ctx, 2 );

   /* nLength counts characters, the fill character may be any UTF-8 character */
   utf8Pad( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), width, parc( ctx, 3 ), parclen( ctx, 3 ), 1, 1, "PADC" );
}

// PadL character, date, and numeric values with a fill character
// PadL( exp, nLength, [cFillChar] ) --> cPaddedString
FUNC( PADL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "PADL" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "PADL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISCHAR( ctx, 3 ), "PADL" );

   int64_t width = parnint( ctx, 2 );

   /* nLength counts characters, the fill character may be any UTF-8 character */
   utf8Pad( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), width, parc( ctx, 3 ), parclen( ctx, 3 ), 1, 0, "PADL" );
}

// Pad a character string on the left
// PadLeft( cString, nLength, [xChar] ) --> cResult
FUNC( PADLEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "PADLEFT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "PADLEFT" );

   textPadLeft( ctx );
}

// PadR character, date, and numeric values with a fill character
// PadR( exp, nLength, [cFillChar] ) --> cPaddedString
FUNC( PADR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "PADR" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "PADR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISCHAR( ctx, 3 ), "PADR" );

   int64_t width = parnint( ctx, 2 );

   /* nLength counts characters, the fill character may be any UTF-8 character */
   utf8Pad( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), width, parc( ctx, 3 ), parclen( ctx, 3 ), 0, 1, "PADR" );
}

// Pad a character string on the right
// PadRight( cString, nLength, [xChar] ) --> cResult
FUNC( PADRIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "PADRIGHT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "PADRIGHT" );

   UTF8_CHAR c;

   ucharArg( ctx, 3, &c );

   /* nLength counts characters: a shorter one keeps the first characters, a negative one gives "" */
   utf8Pad( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parnint( ctx, 2 ), c.bytes, c.size, 0, 1, "PADRIGHT" );
}

// Calculate a periodical payment for loans
// Payment( nLoan, nInterestRate, nPeriods ) --> nPayment
FUNC( PAYMENT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "PAYMENT" );

   double loan = parnd( ctx, 1 ), rate = parnd( ctx, 2 ), periods = parnd( ctx, 3 );

   double value = IIF( rate == 0.0, loan / periods, loan * rate / ( 1.0 - pow( 1.0 + rate, -periods ) ) );

   mathRetnd( ctx, value, "PAYMENT" );
}

// Return the current column position of the printhead
// PCol( ) --> nColumn
FUNC( PCOL )
{
   retni( ctx, prnCol );
}

// Calculate the duration for paying back a loan at fixed interest rate and payments
// Periods( nLoan, nPayBack, nInterestRate ) --> nDuration
FUNC( PERIODS )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "PERIODS" );

   mathPeriods( ctx );
}

// Return the mathematical constant pi
// Pi( ) --> nPi
FUNC( PI )
{
   retnd( ctx, MATH_PI );
}

// Return the position of the first alphabetic characters in a character string
// PosAlpha( cString, [lNoAlpha], [nSkipChars] ) --> nPos
FUNC( POSALPHA )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "POSALPHA" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "POSALPHA" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSALPHA" );

   int64_t ignored = parnintdef( ctx, 3, 0 );
   int negate = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );

   retnint( ctx, posFind( parc( ctx, 1 ), parclen( ctx, 1 ), ignored, utf8IsAlpha, negate ) );
}

// Replace a single character at a specified position in a string
// PosChar( cString, xChar, [nPos] ) --> cResult
FUNC( POSCHAR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ( ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) ), "POSCHAR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSCHAR" );

   textPosChar( ctx );
}

// Delete character(s) at a specified position in a string
// PosDel( cString, [nPos], [nCount] ) --> cResult
FUNC( POSDEL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "POSDEL" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "POSDEL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSDEL" );

   textPosDel( ctx );
}

// Search the first position where two character strings differ
// PosDiff( cString1, cString2, [nSkipChars] ) --> nPos
FUNC( POSDIFF )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "POSDIFF" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSDIFF" );

   textPosDiff( ctx );
}

// Search the first position where two character strings are equal
// PosEqual( cString1, cString2, [nCompare], [nSkipChars] ) --> nPos
FUNC( POSEQUAL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "POSEQUAL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSEQUAL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "POSEQUAL" );

   textPosEqual( ctx );
}

// Insert character(s) at a specified position in a string
// PosIns( cString, cInsert, [nPos] ) --> cResult
FUNC( POSINS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "POSINS" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSINS" );

   textPosIns( ctx );
}

// Return the position of the first lower case letter in a character string
// PosLower( cString, [lNoLower], [nSkipChars] ) --> nPos
FUNC( POSLOWER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "POSLOWER" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "POSLOWER" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSLOWER" );

   int64_t ignored = parnintdef( ctx, 3, 0 );
   int negate = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );

   retnint( ctx, posFind( parc( ctx, 1 ), parclen( ctx, 1 ), ignored, utf8IsLower, negate ) );
}

// Retrieve the position of the first character out of a range found in a string
// PosRange( cRangeStart, cRangeEnd, cString, [lNotInRange], [nSkipChars] ) --> nPos
FUNC( POSRANGE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "POSRANGE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "POSRANGE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ), "POSRANGE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "POSRANGE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "POSRANGE" );

   textPosRange( ctx );
}

// Replace characters in a string beginning at a specified position
// PosRepl( cString, cReplace, [nPos] ) --> cResult
FUNC( POSREPL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "POSREPL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSREPL" );

   textPosRepl( ctx );
}

// Return the position of the first upper case letter in a character string
// PosUpper( cString, [lNoUpper], [nSkipChars] ) --> nPos
FUNC( POSUPPER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "POSUPPER" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "POSUPPER" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "POSUPPER" );

   int64_t ignored = parnintdef( ctx, 3, 0 );
   int negate = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );

   retnint( ctx, posFind( parc( ctx, 1 ), parclen( ctx, 1 ), ignored, utf8IsUpper, negate ) );
}

// Return the line of the call that a function in the call stack makes; 0 is the current function
// ProcLine( [nLevel] ) --> nLine
FUNC( PROCLINE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "PROCLINE" );

   procLine( ctx );
}

// Return the name of a function in the call stack; 0 is the current function
// ProcName( [nLevel] ) --> cName
FUNC( PROCNAME )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "PROCNAME" );

   procName( ctx );
}

// Return the current row position of the printhead
// PRow( ) --> nRow
FUNC( PROW )
{
   retni( ctx, prnRow );
}

// Return the operating specific separator character for a path, a short name of OsPathSeparator()
// PS( ) --> cDelimiter
FUNC( PS )
{
   const char separator = OS_PATH_SEPARATOR;

   retclen( ctx, &separator, 1 );
}

// Calculate the present value of future capital, based on periodic investments
// PV( nInvestment, nInterestRate, nPeriods ) --> nPresentValue
FUNC( PV )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "PV" );

   double payment = parnd( ctx, 1 ), rate = parnd( ctx, 2 ), periods = parnd( ctx, 3 );

   double value = IIF( rate == 0.0, payment * periods, payment * ( 1.0 - pow( 1.0 + rate, -periods ) ) / rate );

   mathRetnd( ctx, value, "PV" );
}

// Display a list of expressions to the console
// QOut( [exp list] ) --> NIL
FUNC( QOUT )
{
   consoleOut( ctx, 1, 0 );
   ret( ctx );
}

// Display a list of expressions to the console
// QQOut( [exp list] ) --> NIL
FUNC( QQOUT )
{
   consoleOut( ctx, 0, 0 );
   ret( ctx );
}

// Return the quarter a date belongs to
// Quarter( [dDate] ) --> nQuarter
FUNC( QUARTER )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "QUARTER" );

   long julian = dateParam( ctx, 1 );
   int year, month, day;

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retni( ctx, ( month - 1 ) / 3 + 1 );
}

// Terminate the program and run EXIT procedures, target of QUIT and CANCEL
// Quit( ) --> NIL
FUNC( QUIT )
{
   quitRaise();
}

// Generate a random number between two boundaries
// Random( [nMaxLimit] ) --> nRandomNumber or Random( nMinLimit, nMaxLimit ) --> nRandomNumber
FUNC( RANDOM )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "RANDOM" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "RANDOM" );

   mathRandom( ctx );
}

// Generate a random integer number between two boundaries
// RandomInt( [nMaxLimit] ) --> nRandomInteger or RandomInt( nMinLimit, nMaxLimit ) --> nRandomInteger
FUNC( RANDOMINT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "RANDOMINT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "RANDOMINT" );

   mathRandomInt( ctx );
}

// Set the seed for generating random numbers
// RandomSeed( [nSeed] ) --> NIL
FUNC( RANDOMSEED )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNUM( ctx, 1 ), "RANDOMSEED" );

   if( ARG_ISNUM( ctx, 1 ) )
      randomSeed( ( uint64_t )parnint( ctx, 1 ) );
   else
      randomSeedTime();

   ret( ctx );
}

// Delete character(s) within a specified range of characters
// RangeRem( xRangeStart, xRangeEnd, cString ) --> cResult
FUNC( RANGEREM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "RANGEREM" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "RANGEREM" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ), "RANGEREM" );

   textRangeRem( ctx );
}

// Replace character(s) within a specified range of characters
// RangeRepl( xRangeStart, xRangeEnd, cString, cReplace ) --> cResult
FUNC( RANGEREPL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "RANGEREPL" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "RANGEREPL" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ), "RANGEREPL" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 4 ) && parclen( ctx, 4 ) > 0, "RANGEREPL" );

   textRangeRepl( ctx );
}

// Search a value in an array beginning with the last element
// RAScan( aArray, xbSearch, [nStart], [nCount], [lExact], [lASCII] ) --> nElement
FUNC( RASCAN )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ) && pcount( ctx ) >= 2, "RASCAN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "RASCAN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "RASCAN" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "RASCAN" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISLOG( ctx, 6 ), "RASCAN" );

   ArrayReverseScanCall( ctx );
}

// Return the position of the last occurrence of a substring
// RAt( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
FUNC( RAT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RAT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "RAT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "RAT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ), "RAT" );

   const char *search = parc( ctx, 1 );
   size_t searchLength = parclen( ctx, 1 );
   const char *text = parc( ctx, 2 );
   size_t length = parclen( ctx, 2 );
   int64_t start = parnint( ctx, 3 );
   int64_t end = parnint( ctx, 4 );
   int hasStart = pcount( ctx ) >= 3;
   int hasEnd = pcount( ctx ) >= 4;

   utf8RAt( ctx, search, searchLength, text, length, start, hasStart, end, hasEnd );
}

// Calculate the interest rate for a loan
// Rate( nLoan, nPayment, nPeriods ) --> nInterestRate
FUNC( RATE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "RATE" );

   retnd( ctx, mathRate( parnd( ctx, 1 ), parnd( ctx, 2 ), parnd( ctx, 3 ) ) );
}

// Scan a formatted character string or memo field for text lines
// ReadLine( cText, [cDelim | aDelim], nLineLen, [nTabWidth], lWrap, [nStartOffset], @lFound, @lEOF, @nEndOffSet, @nEndOfLine ) --> NIL
FUNC( READLINE )
{
   int i, whole;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "READLINE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISARRAY( ctx, 2 ), "READLINE" );
   ARGCHECK_OPT( ctx, 2, !ARG_ISCHAR( ctx, 2 ) || parclen( ctx, 2 ) > 0, "READLINE" );
   ARGCHECK_OPT( ctx, 2, !ARG_ISARRAY( ctx, 2 ) || ArrayLen( paritem( ctx, 2 ) ) > 0, "READLINE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && parnd( ctx, 3 ) >= 1 && parnd( ctx, 3 ) < 0x1p63, "READLINE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ( ARG_ISNUM( ctx, 4 ) && parnd( ctx, 4 ) >= 1 ), "READLINE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || parnd( ctx, 4 ) < 0x1p63, "READLINE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "READLINE" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "READLINE" );

   whole = ARG_ISNIL( ctx, 6 ) || !IS_DOUBLE( paritem( ctx, 6 ) );
   ARGCHECK_OPT( ctx, 6, whole || parnd( ctx, 6 ) >= -0x1p63, "READLINE" );
   ARGCHECK_OPT( ctx, 6, whole || parnd( ctx, 6 ) < 0x1p63, "READLINE" );
   for( i = 7; i <= 10; ++i )
      ARGCHECK( ctx, ARG_ISBYREF( ctx, i ), "READLINE" );

   textReadLineCall( ctx );
}

// Delete a specified character from both sides of a string
// RemAll( cString, [xChar] ) --> cResult
FUNC( REMALL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "REMALL" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "REMALL" );

   charRemove( ctx, 1, 1 );
}

// Delete a specified character from the left side of a string
// RemLeft( cString, [xChar] ) --> cResult
FUNC( REMLEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "REMLEFT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "REMLEFT" );

   charRemove( ctx, 1, 0 );
}

// Delete a specified character from the right side of a string
// RemRight( cString, [xChar] ) --> cResult
FUNC( REMRIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "REMRIGHT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "REMRIGHT" );

   charRemove( ctx, 0, 1 );
}

// Replace a specified character on both sides of a string
// ReplAll( cString, xReplace, [xSearch] ) --> cResult
FUNC( REPLALL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ( ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) ), "REPLALL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "REPLALL" );

   charReplaceSides( ctx, 1, 1 );
}

// Return a string repeated a specified number of times
// Replicate( cString, nCount ) --> cRepeatedString
FUNC( REPLICATE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "REPLICATE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "REPLICATE" );

   textReplicate( ctx );
}

// Replace a specified character on the left side of a string
// ReplLeft( cString, xReplace, [xSearch] ) --> cResult
FUNC( REPLLEFT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ( ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) ), "REPLLEFT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "REPLLEFT" );

   charReplaceSides( ctx, 1, 0 );
}

// Replace a specified character on the right side of a string
// ReplRight( cString, xReplace, [xSearch] ) --> cResult
FUNC( REPLRIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ( ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) ), "REPLRIGHT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "REPLRIGHT" );

   charReplaceSides( ctx, 0, 1 );
}

// Restore shape and position of the screen cursor
// RestCursor( nSaved ) --> cNull
FUNC( RESTCURSOR )
{
   GTCHECK( ctx, "RESTCURSOR" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RESTCURSOR" );

   screenRestCursor( ctx );
}

// Display a saved screen region to a specified location
// RestScreen( [nTop], [nLeft], [nBottom], [nRight], cScreen ) --> NIL
FUNC( RESTSCREEN )
{
   GTCHECK( ctx, "RESTSCREEN" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "RESTSCREEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "RESTSCREEN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "RESTSCREEN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "RESTSCREEN" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 5 ), "RESTSCREEN" );

   screenRestScreen( ctx );
}

// Restore SetKey() settings and associated code blocks
// RestSetKey( aSavedSetKey ) --> lRestored
FUNC( RESTSETKEY )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "RESTSETKEY" );

   screenRestSetKey( ctx );
}

// Restore the global environment of the incremental tokenizer
// RestToken( cSavedTokenEnv ) --> cNullString
FUNC( RESTTOKEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RESTTOKEN" );

   tokenRestToken( ctx );
}

// Return a substring beginning with the rightmost character
// Right( cString, nCount ) --> cSubString
FUNC( RIGHT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RIGHT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "RIGHT" );

   utf8Right( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parnint( ctx, 2 ) );
}

// Return a numeric value rounded to a specified number of digits
// Round( nNumber, nDecimals ) --> nRounded
FUNC( ROUND )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "ROUND" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "ROUND" );

   mathRound( ctx );
}

// Return the screen row position of the cursor
// Row( ) --> nRow
FUNC( ROW )
{
   GTCHECK( ctx, "ROW" );

   retni( ctx, Row() );
}

// Convert radians to degrees
// RToD( nRadians ) --> nDegrees
FUNC( RTOD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RTOD" );

   mathRetnd( ctx, mathRadToDeg( parnd( ctx, 1 ) ), "RTOD" );
}

// Remove trailing spaces from a character string
// RTrim( cString ) --> cTrimString
FUNC( RTRIM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RTRIM" );

   const char *text = parc( ctx, 1 );
   size_t length = strRTrimLen( text, parclen( ctx, 1 ), 0 );

   retclen( ctx, text, length );
}

// Execute an operating system command, target of the RUN command
// Run( cCommand ) --> NIL
FUNC( RUN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RUN" );

   sysRun( ctx );
}

// Execute an operating system command and capture its standard output and error output
// RunCapture( cCommand, [@nExitCode] ) --> cOutput
FUNC( RUNCAPTURE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RUNCAPTURE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "RUNCAPTURE" );

   sysRunCapture( ctx );
}

// Save the current cursor shape and position
// SaveCursor( ) --> nSaved
FUNC( SAVECURSOR )
{
   GTCHECK( ctx, "SAVECURSOR" );

   screenSaveCursor( ctx );
}

// Save a screen region for later display
// SaveScreen( [nTop], [nLeft], [nBottom], [nRight] ) --> cScreen
FUNC( SAVESCREEN )
{
   GTCHECK( ctx, "SAVESCREEN" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "SAVESCREEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SAVESCREEN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SAVESCREEN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "SAVESCREEN" );

   screenSaveScreen( ctx );
}

// Save SetKey() settings and associated code blocks
// SaveSetKey( ) --> aSavedSetKeys
FUNC( SAVESETKEY )
{
   screenSetKeySave( ctx, 0 );
}

// Save the global environment of the incremental tokenizer
// SaveToken( ) --> cGlobalTokenEnv
FUNC( SAVETOKEN )
{
   size_t length;
   const char *env = tokenEnvGlobal( &length );

   if( env != NULL )
      retclen( ctx, env, length );
   else
      retc( ctx, "" );
}

// Display a value at a screen position, optionally formatted by a picture and in a color
// Say( nRow, nCol, exp, [cPicture], [cColorString] ) --> NIL
FUNC( SAY )
{
   GTCHECK( ctx, "SAY" );

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SAY" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "SAY" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ) || ARG_ISDATE( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "SAY" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "SAY" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "SAY" );

   gtSetPos( ( unsigned short )parni( ctx, 1 ), ( unsigned short )parni( ctx, 2 ) );
   dispOut( ctx, 3, IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), "" ), parclen( ctx, 4 ), 5 );
}

// Output a string vertically to the bottom of the screen
// SayDown( cString, [nDelay], [nRow], [nCol] ) --> cNull
FUNC( SAYDOWN )
{
   GTCHECK( ctx, "SAYDOWN" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SAYDOWN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SAYDOWN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SAYDOWN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "SAYDOWN" );

   screenSayDown( ctx );
}

// Output a string on the screen using a "move in" effect
// SayMoveIn( cString [nDelay], [nRow], [nCol], [lRight] ) --> cNull
FUNC( SAYMOVEIN )
{
   GTCHECK( ctx, "SAYMOVEIN" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SAYMOVEIN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SAYMOVEIN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SAYMOVEIN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "SAYMOVEIN" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "SAYMOVEIN" );

   screenSayMoveIn( ctx );
}

// Display a string on screen keeping existing color attributes
// SayScreen( cString, [nRow], [nCol] ) --> cNull
FUNC( SAYSCREEN )
{
   GTCHECK( ctx, "SAYSCREEN" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SAYSCREEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SAYSCREEN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SAYSCREEN" );

   screenSayScreen( ctx );
}

// Output a string on the screen using a "spread" effect
// SaySpread( cString, [nMilliSecondsDelay], [nRow], [nCol] ) --> cNull
FUNC( SAYSPREAD )
{
   GTCHECK( ctx, "SAYSPREAD" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SAYSPREAD" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SAYSPREAD" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SAYSPREAD" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "SAYSPREAD" );

   screenSaySpread( ctx );
}

// Duplicate a structure: nested structures and arrays are copied, texts, hashes and objects are shared
// SClone( stSource ) --> stDuplicate
FUNC( SCLONE )
{
   ARGCHECK( ctx, ARG_ISSTRUCT( ctx, 1 ), "SCLONE" );

   structSClone( ctx );
}

// Return the numeric color attribute for a specified coordinate on the screen
// ScreenAttr( [nRow], [nCol] ) --> nAttribute
FUNC( SCREENATTR )
{
   GTCHECK( ctx, "SCREENATTR" );

   unsigned short row, col;
   int color = 0;
   uint8_t attr;
   uint16_t character;

   gtGetPos( &row, &col );
   gtGetCell( ( int )parnintdef( ctx, 1, row ), ( int )parnintdef( ctx, 2, col ), &color, &attr, &character );
   retni( ctx, color );
}

// Search strings on the screen and change their color
// ScreenMark( cSearch, xColor, lCase, [lAll], [cPre], [cPost] ) --> lFound
FUNC( SCREENMARK )
{
   GTCHECK( ctx, "SCREENMARK" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SCREENMARK" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "SCREENMARK" );
   ARGCHECK( ctx, ARG_ISLOG( ctx, 3 ), "SCREENMARK" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "SCREENMARK" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "SCREENMARK" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ), "SCREENMARK" );

   screenScreenMark( ctx );
}

// Scroll a screen region up or down, right or left
// Scroll( [nTop], [nLeft], [nBottom], [nRight], [nVert], [nHoriz], [xColor], [xChar] ) --> NIL
FUNC( SCROLL )
{
   GTCHECK( ctx, "SCROLL" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "SCROLL" );

   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISCHAR( ctx, 7 ) || ARG_ISNUM( ctx, 7 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 7, !ARG_ISNUM( ctx, 7 ) || ( parnd( ctx, 7 ) >= -1 && parnd( ctx, 7 ) <= 255 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 8, ARG_ISNIL( ctx, 8 ) || ARG_ISCHAR( ctx, 8 ) || ARG_ISNUM( ctx, 8 ), "SCROLL" );
   ARGCHECK_OPT( ctx, 8, !ARG_ISNUM( ctx, 8 ) || ( parnd( ctx, 8 ) >= -1 && parnd( ctx, 8 ) <= 65535 ), "SCROLL" );

   screenScroll( ctx );
}

// Return the number of seconds elapsed since midnight
// Seconds( ) --> nSeconds
FUNC( SECONDS )
{
   struct timespec now;

   timespec_get( &now, TIME_UTC );

   struct tm *local = localtime( &now.tv_sec );

   retnd( ctx, local->tm_hour * 3600 + local->tm_min * 60 + local->tm_sec + ( now.tv_nsec / 10000000 ) / 100.0 );
}

// Return the CPU time used by the current process
// SecondsCPU( [nWhichTime] ) --> nSeconds
FUNC( SECONDSCPU )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "SECONDSCPU" );

   retnd( ctx, sysCpuTime( ( int )parnintdef( ctx, 1, 3 ) ) );
}

// Suspend thread execution for a number of seconds
// SecondsSleep( nSeconds ) --> NIL
FUNC( SECONDSSLEEP )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SECONDSSLEEP" );

   sysSleep( parnd( ctx, 1 ) );
}

// Calculate the number of seconds from a time string
// Secs( cTime | dDateTime ) --> nSeconds
FUNC( SECS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "SECS" );

   double seconds = IIF( ARG_ISCHAR( ctx, 1 ), timeToSeconds( parc( ctx, 1 ), parclen( ctx, 1 ) ), 0 );

   retnint( ctx, IIF( seconds < 0, 0, ( int64_t )seconds ) );
}

// Convert numeric seconds into a time formatted character string
// SecToTime( [nSeconds], [lHundredth] ) --> cTime
FUNC( SECTOTIME )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "SECTOTIME" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "SECTOTIME" );

   timeSecToTime( ctx );
}

// Inspect or change a system setting
// Set( nSpecifier, [expNewSetting], [lOpenMode] ) --> CurrentSetting
FUNC( SET )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SET" );

   setSet( ctx );
}

// Set bits of a number; nBitPos 1 is the lowest bit, -1 for an invalid argument
// SetBit( nLong | cHexLong, nBitPos1, [nBitPosN, ...] ) --> nNewValue
FUNC( SETBIT )
{
   numBit( ctx, 1 );
}

// Toggle * interpretation between blinking/background intensity
// SetBlink( [lToggle] ) --> lCurrentSetting
FUNC( SETBLINK )
{
   GTCHECK( ctx, "SETBLINK" );

   retl( ctx, SetBlink( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), NIL ) ) );
}

// Toggle Alt+C and Ctrl+Break as program termination keys
// SetCancel( [lToggle] ) --> lCurrentSetting
FUNC( SETCANCEL )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "SETCANCEL" );

   retl( ctx, SetCancel( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), NIL ) ) );
}

// Show or hide the century digits of dates
// SetCentury( [lToggle | cOnOff] ) --> lPreviousSetting
FUNC( SETCENTURY )
{
   int on = ARG_ISCHAR( ctx, 1 ) && xstricmp( parc( ctx, 1 ), "ON" ) == 0;
   int off = ARG_ISCHAR( ctx, 1 ) && xstricmp( parc( ctx, 1 ), "OFF" ) == 0;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ) || on || off, "SETCENTURY" );

   dateSetCentury( ctx );
}

// Set the default color attribute for clearing the screen
// SetClearA( [xColor] ) --> cNull
FUNC( SETCLEARA )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "SETCLEARA" );

   const char *text = IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), NULL );

   /* Without a valid color Cls() clears in the current color again. An empty string or one of spaces is
      no color, it would be read as black on black */
   clearColor = colorArg( ctx, 1, -1 );
   clearColorSet = clearColor >= 0 && ( text == NULL || text[strspn( text, " " )] != '\0' );
   if( !clearColorSet )
      clearColor = 7;

   retc( ctx, "" );
}

// Set the default character attribute for clearing the screen
// SetClearB( [xChar] ) --> cNull
FUNC( SETCLEARB )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "SETCLEARB" );

   clearChar = cellChar( ctx, 1, ' ' );
   retc( ctx, "" );
}

// Replace a color value in a color string
// SetClrPair( cColorString, nPos, cColor ) --> cNewColorString
FUNC( SETCLRPAIR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ), "SETCLRPAIR" );

   screenSetClrPair( ctx );
}

// Return the current colors and optionally set new colors
// SetColor( [cColorString] ) --> cColorString
FUNC( SETCOLOR )
{
   GTCHECK( ctx, "SETCOLOR" );

   retc( ctx, SetColor( IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), NULL ) ) );
}

// Return the current 24-bit colors and optionally set a new foreground and background pair
// SetColorExt( [nForeground], [nBackground] ) --> aPrevious
FUNC( SETCOLOREXT )
{
   uint32_t foreground = 0, background = 0;

   if( !trueColorCheck( ctx, "SETCOLOREXT" ) )
      return;

   ARGCHECK( ctx, pcount( ctx ) == 0 || pcount( ctx ) == 2, "SETCOLOREXT" );
   if( pcount( ctx ) == 2 && !rgbArg( ctx, 1, "SETCOLOREXT", &foreground ) )
      return;

   if( pcount( ctx ) == 2 && !rgbArg( ctx, 2, "SETCOLOREXT", &background ) )
      return;

   screenSetColorExt( ctx, foreground, background );
}

// Set the cursor shape
// SetCursor( [nCursorShape] ) --> nCurrentSetting
FUNC( SETCURSOR )
{
   GTCHECK( ctx, "SETCURSOR" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "SETCURSOR" );

   retni( ctx, SetCursorShape( IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) ) );
}

// Change the system date from a Date value
// SetDate( dDate ) --> lSuccess
FUNC( SETDATE )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "SETDATE" );

   dateSetDate( ctx );
}

// Set file attributes
// SetFAttr( cFileName, [nAttributes] ) --> nErrorCode
FUNC( SETFATTR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SETFATTR" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SETFATTR" );

   fsSetFAttrCall( ctx );
}

// Set the last change date and time of a file
// SetFDaTi( cFileName, [dFileDate], [cFileTime] ) --> lSuccess
FUNC( SETFDATI )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SETFDATI" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISDATE( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "SETFDATI" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "SETFDATI" );

   fsSetFDaTiCall( ctx );
}

// Assign an action block to a key
// SetKey( nInkeyCode, [bAction], [bCondition] ) --> bCurrentAction
FUNC( SETKEY )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETKEY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISBLOCK( ctx, 2 ), "SETKEY" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISBLOCK( ctx, 3 ), "SETKEY" );

   screenSetKey( ctx );
}

// Associate a code block with multiple keys
// SetKeyArray( aInkey, bAction, [bCondition] ) --> NIL
FUNC( SETKEYARRAY )
{
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 1 ), "SETKEYARRAY" );
   ARGCHECK( ctx, ARG_ISBLOCK( ctx, 2 ), "SETKEYARRAY" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISBLOCK( ctx, 3 ), "SETKEYARRAY" );

   screenSetKeyArray( ctx );
}

// Evaluate a code block associated with a key
// SetKeyCheck( nInkey, [param1], [param2], [param3] ) --> lIsSetkeyBlock
FUNC( SETKEYCHECK )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETKEYCHECK" );

   screenSetKeyCheck( ctx );
}

// Retrieve code blocks associated with a key
// SetKeyGet( nInkeyCode, [@bCondition] ) --> bCodeblock
FUNC( SETKEYGET )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETKEYGET" );

   screenSetKeyGet( ctx );
}

// Query or change all SetKey() code blocks
// SetKeySave( [aNewKeyBlock] ) --> aOldKeyBlock
FUNC( SETKEYSAVE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISARRAY( ctx, 1 ), "SETKEYSAVE" );

   screenSetKeySave( ctx, 1 );
}

// Change the return value of function LastKey()
// SetLastKey( nKey ) --> cNullString
FUNC( SETLASTKEY )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETLASTKEY" );

   inkeySetLast( parni( ctx, 1 ) );
   retc( ctx, "" );
}

// Change display mode to a specified number of rows and columns
// SetMode( nRows, nCols ) --> lSuccess
FUNC( SETMODE )
{
   GTCHECK( ctx, "SETMODE" );

   int rows = NIL, cols = NIL;

   /* A number outside 1 - 65535 goes as 0, which SetMode() refuses */
   if( ARG_ISNUM( ctx, 1 ) )
      rows = IIF( parnd( ctx, 1 ) >= 1.0 && parnd( ctx, 1 ) <= USHRT_MAX, parni( ctx, 1 ), 0 );

   if( ARG_ISNUM( ctx, 2 ) )
      cols = IIF( parnd( ctx, 2 ) >= 1.0 && parnd( ctx, 2 ) <= USHRT_MAX, parni( ctx, 2 ), 0 );

   retl( ctx, SetMode( rows, cols ) );
}

// Move the cursor to a new position
// SetPos( nRow, nCol ) --> nRow
FUNC( SETPOS )
{
   GTCHECK( ctx, "SETPOS" );

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETPOS" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "SETPOS" );

   int row = parni( ctx, 1 );

   SetPos( row, parni( ctx, 2 ) );
   retni( ctx, row );
}

// Move the screen cursor (text mode) one column to the right
// SetPosBS( ) --> NIL
FUNC( SETPOSBS )
{
   GTCHECK( ctx, "SETPOSBS" );

   screenSetPosBS( ctx );
}

// Set PROW( ) and PCOL( ) values
// SetPRC( nRow, nCol ) --> NIL
FUNC( SETPRC )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETPRC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "SETPRC" );

   prnRow = parni( ctx, 1 );
   prnCol = parni( ctx, 2 );
}

// Specify the computing precision for trigonometric functions
// SetPrec( nDecimalPlaces ) --> cNullString
// To be checked whether SetPrec() stays; the precision could be handled by the compiler.
FUNC( SETPREC )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SETPREC" );

   if( parnint( ctx, 1 ) >= 1 && parnint( ctx, 1 ) <= 16 )
      mathSetPrecision( ( int )parnint( ctx, 1 ) );

   retc( ctx, "" );
}

// Change the system time from a Time string
// SetTime( cTime ) --> lSuccess
FUNC( SETTIME )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SETTIME" );

   dateSetTime( ctx );
}

// Display a shadow around a rectangular area on the screen
// Shadow( nTop, nLeft, nBottom, nRight, [nColorAttr] ) --> NIL
FUNC( SHADOW )
{
   GTCHECK( ctx, "SHADOW" );

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "SHADOW" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && fabs( parnd( ctx, 2 ) ) <= USHRT_MAX, "SHADOW" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && fabs( parnd( ctx, 3 ) ) <= USHRT_MAX, "SHADOW" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && fabs( parnd( ctx, 4 ) ) <= USHRT_MAX, "SHADOW" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ( ARG_ISNUM( ctx, 5 ) && parnd( ctx, 5 ) >= 0 ), "SHADOW" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || parnd( ctx, 5 ) <= 255, "SHADOW" );

   int color = parnidef( ctx, 5, 7 );

   screenShadow( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), parni( ctx, 4 ), color );
   ret( ctx );
}

// Convert the sign of a number to a numeric value
// Sign( nNumber ) --> nSign
FUNC( SIGN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SIGN" );

   mathSign( ctx );
}

// Calculate the sine of an angle in radians
// Sin( nRadians ) --> nSine
FUNC( SIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SIN" );

   mathRetnd( ctx, sin( parnd( ctx, 1 ) ), "SIN" );
}

// Calculate the hyperbolic sine
// SinH( nValue ) --> nHyperbolicSine
FUNC( SINH )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SINH" );

   mathRetnd( ctx, sinh( parnd( ctx, 1 ) ), "SINH" );
}

// Convert a character string to "soundex" form
// SoundEx( cString ) --> cSoundexString
FUNC( SOUNDEX )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SOUNDEX" );

   textSoundEx( ctx );
}

// Return a string of spaces
// Space( nCount ) --> cSpaces
FUNC( SPACE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SPACE" );

   int64_t count = parnint( ctx, 1 );

   if( count < 0 )
      count = 0;

   char *buffer = ( char * )xgrab( ( size_t )count + 1 );

   memset( buffer, ' ', ( size_t )count );
   buffer[count] = '\0';

   retclen_buffer( ctx, buffer, ( size_t )count );
}

// Return the square root of a positive number
// Sqrt( nNumber ) --> nRoot
FUNC( SQRT )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SQRT" );

   retnd( ctx, sqrt( parnd( ctx, 1 ) ) );
}

// Select the standard color of SetColor()
// Standard( ) --> cNull
FUNC( STANDARD )
{
   GTCHECK( ctx, "STANDARD" );

   gtColorSelect( 0 );
   retc( ctx, "" );
}

// Convert a "yyyymmdd" formatted string to a Date value
// SToD( [cDate] ) --> dDate
FUNC( STOD )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "STOD" );

   dateSToD( ctx );
}

// Convert a numeric expression to a character string
// Str( nNumber, [nLength], [nDecimals] ) --> cNumber
FUNC( STR )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "STR" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNUM( ctx, 2 ), "STR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "STR" );

   mathStr( ctx );
}

// Delete characters from a string based on a mask string
// StrDel( cString, cMask ) --> cNewString
FUNC( STRDEL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "STRDEL" );

   strDelete( ctx );
}

// Calculate the similarity of two strings
// StrDiff( cString1, cString2, [nReplace], [nDelete], [nInsert] ) --> nSimilarity
FUNC( STRDIFF )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "STRDIFF" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "STRDIFF" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "STRDIFF" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "STRDIFF" );

   textStrDiff( ctx );
}

// Write a string to a file starting at a specified position
// StrFile( cString, cFileName, [lUseExisting], [nOffset], [lTruncate] ) --> nBytesWritten
FUNC( STRFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "STRFILE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "STRFILE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ( ARG_ISNUM( ctx, 4 ) && parnint( ctx, 4 ) >= 0 ), "STRFILE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "STRFILE" );

   fsStrFileCall( ctx );
}

// Create a literal character string from a string
// StringToLiteral( cString ) --> cLiteralString
FUNC( STRINGTOLITERAL )
{
   size_t length;
   char *result;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "STRINGTOLITERAL" );

   result = valToPrgExp( paritem( ctx, 1 ), &length );
   retclen_buffer( ctx, result, length );
}

// Check whether a string is valid UTF-8
// StrIsUtf8( cString ) --> lValid
FUNC( STRISUTF8 )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "STRISUTF8" );

   retl( ctx, utf8Validate( parc( ctx, 1 ), parclen( ctx, 1 ) ) );
}

// Return the code (Unicode) of the character at a position of a string; 0 outside the string
// StrPeek( cString, nPos ) --> nCode
FUNC( STRPEEK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "STRPEEK" );

   utf8Peek( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parnd( ctx, 2 ) );
}

// Replace the character at a position of a string with the character of a code (Unicode)
// StrPoke( cString, nPos, nCode ) --> cString
FUNC( STRPOKE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "STRPOKE" );

   utf8Poke( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parnd( ctx, 2 ), parnd( ctx, 3 ) );
}

// Exchange characters between two strings
// StrSwap( [@]cString1, [@]cString2 ) --> cNull
FUNC( STRSWAP )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "STRSWAP" );

   textStrSwap( ctx );
}

// Convert a character string to a Hex string
// StrToHex( cString, [cSeparator] ) --> cHexString
FUNC( STRTOHEX )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "STRTOHEX" );

   const char *separator = IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), "" );
   size_t separatorLength = IIF( ARG_ISCHAR( ctx, 2 ), parclen( ctx, 2 ), 0 );
   size_t length = 0;

   char *result = hexEncode( parc( ctx, 1 ), parclen( ctx, 1 ), separator, separatorLength, &length );
   retclen_buffer( ctx, result, length );
}

// Search and replace characters within a string or memo field
// StrTran( cString, cSearch, [cReplace], [nStart], [nCount] ) --> cNewString
FUNC( STRTRAN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "STRTRAN" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "STRTRAN" );
   ARGCHECK_OPT( ctx, 3, ARG_ISCHAR( ctx, 3 ), "STRTRAN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 4 ), "STRTRAN" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNUM( ctx, 5 ), "STRTRAN" );

   textStrTran( ctx );
}

// Convert a numeric value to a character string, padded with zeros
// StrZero( nNumber, [nLength], [nDecimals] ) --> cString
FUNC( STRZERO )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "STRZERO" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNUM( ctx, 2 ), "STRZERO" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "STRZERO" );

   mathStrZero( ctx );
}

// Delete and insert characters in a string
// Stuff( cString, nStart, nDelete, cInsert ) --> cNewString
FUNC( STUFF )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "STUFF" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "STUFF" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ), "STUFF" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 4 ), "STUFF" );

   int64_t start = parnint( ctx, 2 );
   int64_t count = parnint( ctx, 3 );

   utf8Stuff( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), start, count, parc( ctx, 4 ), parclen( ctx, 4 ) );
}

// Extract a substring from a character string
// SubStr( cString, nStart, [nCount] ) --> cSubstring
FUNC( SUBSTR )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SUBSTR" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "SUBSTR" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNUM( ctx, 3 ), "SUBSTR" );

   int hasCount = pcount( ctx ) >= 3;

   utf8SubStr( ctx, parc( ctx, 1 ), parclen( ctx, 1 ), parnint( ctx, 2 ), hasCount, parnint( ctx, 3 ) );
}

// Replace a tab with a specified number of another character
// TabExpand( cString, [nTabWidth], [xFillChar] ) --> cResultString
FUNC( TABEXPAND )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TABEXPAND" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TABEXPAND" );
   ARGCHECK_OPT( ctx, 2, !ARG_ISNUM( ctx, 2 ) || parnint( ctx, 2 ) >= 1, "TABEXPAND" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "TABEXPAND" );

   textTabExpand( ctx );
}

// Insert a Tab (Chr(9)) for multiple occurrences of a character
// TabPack( cString, [nTabWidth], [xFillChar] ) --> cResult
FUNC( TABPACK )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TABPACK" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TABPACK" );
   ARGCHECK_OPT( ctx, 2, !ARG_ISNUM( ctx, 2 ) || parnint( ctx, 2 ) >= 1, "TABPACK" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "TABPACK" );

   textTabPack( ctx );
}

// Calculate the tangent of an angle in radians
// Tan( nRadians ) --> nTangent
FUNC( TAN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TAN" );

   mathRetnd( ctx, tan( parnd( ctx, 1 ) ), "TAN" );
}

// Calculate the hyperbolic tangent
// TanH( nValue ) --> nHyperbolicTangent
FUNC( TANH )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TANH" );

   mathRetnd( ctx, tanh( parnd( ctx, 1 ) ), "TANH" );
}

// Raise an Error object as a runtime error: the block of ErrorBlock() receives this object
// Throw( oError ) --> NIL
FUNC( THROW )
{
   ARGCHECK( ctx, ARG_ISOBJECT( ctx, 1 ) && objIsKindOf( paritem( ctx, 1 ), "ERROR" ), "THROW" );

   errorRaiseObject( ctx->result, paritem( ctx, 1 ) );
}

// Return the system time
// Time( ) --> cTimeString
FUNC( TIME )
{
   time_t now = time( NULL );
   char text[9];

   strftime( text, sizeof( text ), "%H:%M:%S", localtime( &now ) );
   retclen( ctx, text, 8 );
}

// Calculate the number of seconds since midnight
// TimeToSec( [cTime] ) --> nSeconds
FUNC( TIMETOSEC )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "TIMETOSEC" );

   if( ARG_ISCHAR( ctx, 1 ) )
   {
      double seconds = timeToSeconds( parc( ctx, 1 ), parclen( ctx, 1 ) );

      retnd( ctx, IIF( seconds < 0, 0, seconds ) );
   }
   else
   {
      time_t now = time( NULL );
      struct tm *local = localtime( &now );

      retnd( ctx, local->tm_hour * 3600 + local->tm_min * 60 + local->tm_sec );
   }
}

// Check if a character string is a valid time string
// TimeValid( cTime ) --> lIsTimeString
FUNC( TIMEVALID )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TIMEVALID" );

   retl( ctx, timeToSeconds( parc( ctx, 1 ), parclen( ctx, 1 ) ) >= 0 );
}

// Retrieve the n-th token from a string
// Token( cString, [cDelimiter], [nTokenPos], [nSkipWidth], [@cPreTokenSep], [@cPostTokenSep] ) --> cToken
FUNC( TOKEN )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TOKEN" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TOKEN" );

   /* A number as the second argument is already nTokenPos: Token( cString, 1 ) */
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "TOKEN" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNUM( ctx, 2 ) || ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "TOKEN" );

   tokenToken( ctx );
}

// Return the start and end position of a token
// TokenAt( [lNextDelimiter], [nCount], [@cTokenEnv] ) --> nPosition
FUNC( TOKENAT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "TOKENAT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TOKENAT" );

   tokenTokenAt( ctx );
}

// Test if tokens can still be found with TokenNext()
// TokenEnd( [@cTokenEnv] ) --> lTokenEnd
FUNC( TOKENEND )
{
   tokenTokenEnd( ctx );
}

// Release memory resources of the global tokenizer environment
// TokenExit( ) --> lSuccess
FUNC( TOKENEXIT )
{
   tokenEnvSetGlobal( NULL, 0 );
   retl( ctx, 1 );
}

// Initialize the environment for the incremental tokenizer
// TokenInit( [@cString], [cDelimiter], [nSkipWidth], [@cTokenEnv] ) --> lSuccess
FUNC( TOKENINIT )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "TOKENINIT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "TOKENINIT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "TOKENINIT" );

   tokenTokenInit( ctx );
}

// Change the first character of tokens to lower case
// TokenLower( cString, [cDelimiter], [nTokenPos], [nSkipWidth] ) --> cResult
FUNC( TOKENLOWER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TOKENLOWER" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TOKENLOWER" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "TOKENLOWER" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "TOKENLOWER" );

   tokenTokenLower( ctx );
}

// Retrieve the next token from a string
// TokenNext( [@]cString, [nTokenPos], [@cTokenEnv] ) --> cToken
FUNC( TOKENNEXT )
{
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TOKENNEXT" );

   tokenTokenNext( ctx );
}

// Return the number of tokens in a tokenizer environment
// TokenNum( [@cTokenEnv] ) --> nTokenCount
FUNC( TOKENNUM )
{
   size_t length;
   int owned;
   char *env = tokenEnvLoad( ctx, 1, &length, &owned );

   retnint( ctx, IIF( env != NULL, ( int64_t )tokenEnvCount( env ), 0 ) );
   tokenEnvRelease( env, owned );
}

// Retrieve the separating characters of a token
// TokenSep( [lRightSeparator] ) --> cSeparator
FUNC( TOKENSEP )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "TOKENSEP" );

   const char *separator;
   size_t length = tokenSep( parl( ctx, 1 ), &separator );

   retclen( ctx, separator, length );
}

// Change the first character of tokens to upper case
// TokenUpper( cString, [cDelimiter], [nTokenPos], [nSkipWidth] ) --> cResult
FUNC( TOKENUPPER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TOKENUPPER" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TOKENUPPER" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "TOKENUPPER" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "TOKENUPPER" );

   tokenTokenUpper( ctx );
}

// Sound a speaker tone for a specified frequency and duration
// Tone( nFrequency, [nDuration] ) --> NIL
FUNC( TONE )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TONE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "TONE" );

   /* Both values are truncated, the duration is in 1/18 second, 1 by default */
   sysTone( trunc( parnd( ctx, 1 ) ), IIF( ARG_ISNUM( ctx, 2 ), trunc( parnd( ctx, 2 ) ), 1.0 ) );
   ret( ctx );
}

// Convert any value into a formatted character string
// Transform( exp, cSayPicture ) --> cFormatString
FUNC( TRANSFORM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "TRANSFORM" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "TRANSFORM" );

   transform( ctx->result, paritem( ctx, 1 ), parc( ctx, 2 ), parclen( ctx, 2 ) );
}

// Remove trailing spaces from a character string
// Trim( cString ) --> cTrimString
FUNC( TRIM )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TRIM" );

   const char *text = parc( ctx, 1 );
   size_t length = strRTrimLen( text, parclen( ctx, 1 ), 0 );

   retclen( ctx, text, length );
}

// Complete a relative path to include the root directory
// TrueName( cPath ) --> cRoot
FUNC( TRUENAME )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TRUENAME" );

   fsTrueNameCall( ctx );
}

// Convert numeric seconds into a time formatted character string
// TString( nSeconds ) --> cTimeString
FUNC( TSTRING )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TSTRING" );

   double seconds = fmod( parnd( ctx, 1 ), 86400.0 );

   timeReturn( ctx, IIF( seconds < 0, seconds + 86400.0, seconds ), 0 );
}

// Convert a time in milliseconds since the Unix epoch, as FileTimeGet() gives it, to the local
// "date hh:mm:ss"; the date in the SET DATE format. xDev has no DateTime type, so the time is a number.
// TToC( nTimeMs ) --> cDateTimeString
FUNC( TTOC )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TTOC" );

   char buffer[32];

   retc( ctx, IIF( fsTimeText( parnint( ctx, 1 ), buffer, sizeof( buffer ) ), buffer, "" ) );
}

// Display the contents of a file, target of the TYPE command
// TypeFile( cFile, [lPrint] ) --> NIL
FUNC( TYPEFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TYPEFILE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "TYPEFILE" );

   fsTypeCommandCall( ctx );
}

// Convert a numeric value to an unsigned long binary integer (4 bytes)
// U2bin( nNumber ) --> cInteger
FUNC( U2BIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "U2BIN" );

   binRetUInt32( ctx, ( uint32_t )parnint( ctx, 1 ) );
}

// Select the unselected color of SetColor()
// Unselected( ) --> cNull
FUNC( UNSELECTED )
{
   GTCHECK( ctx, "UNSELECTED" );

   gtColorSelect( 4 );
   retc( ctx, "" );
}

// Convert lowercase characters to uppercase
// Upper( cString ) --> cUpperString
FUNC( UPPER )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "UPPER" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   char *result = ( char * )xgrab( length + 1 );

   length = utf8Case( result, text, length, 1 );
   result[length] = '\0';

   retclen_buffer( ctx, result, length );
}

// Return the name of the user who runs the program; "" when the system does not give it
// UserName( ) --> cUserName
FUNC( USERNAME )
{
   retc_buffer( ctx, sysUserName() );
}

// Decode a UUEncoded character string
// UUDecode( cUUEncode ) --> cString
FUNC( UUDECODE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "UUDECODE" );

   uuResult( ctx, 1 );
}

// Decode a UUEncoded file
// UUDecodeFile( cUUEFile, cTargetFile ) --> NIL
FUNC( UUDECODEFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "UUDECODEFILE" );

   fsUuCall( ctx, 1 );
}

// UUEncode a character string
// UUEncode( cString, [nBytes] ) --> cUUEncoded
FUNC( UUENCODE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "UUENCODE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnd( ctx, 2 ) >= 0 ), "UUENCODE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parnd( ctx, 2 ) <= ( double )parclen( ctx, 1 ), "UUENCODE" );

   uuResult( ctx, 0 );
}

// UUEncode a file
// UUEncodeFile( cFilename, cUUEFile ) --> NIL
FUNC( UUENCODEFILE )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "UUENCODEFILE" );

   fsUuCall( ctx, 0 );
}

// Convert a character number to numeric type
// Val( cNumber ) --> nNumber
FUNC( VAL )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "VAL" );

   mathVal( ctx );
}

// Return the numeric value of a digit at a specified position in a string
// ValPos( cString, [nPos] ) --> nValue
FUNC( VALPOS )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "VALPOS" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "VALPOS" );

   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   size_t chars = utf8Length( text, length );
   int64_t position = parnintdef( ctx, 2, ( int64_t )chars );
   size_t offset = 0;
   int digit = 0;

   /* The digit at nPos, the last character without it, 0 for any other character, nPos counts UTF-8 characters */
   if( position >= 1 && ( size_t )position <= chars )
   {
      offset = utf8Offset( text, length, ( size_t )position - 1 );
      if( isdigit( ( unsigned char )text[offset] ) )
         digit = text[offset] - '0';
   }

   retni( ctx, digit );
}

// Convert a value to a character string holding a macro-expression
// ValToPrgExp( xValue ) --> cMacroExpression
FUNC( VALTOPRGEXP )
{
   ARGCHECK( ctx, pcount( ctx ) >= 1, "VALTOPRGEXP" );

   size_t length;
   char *text = valToPrgExp( paritem( ctx, 1 ), &length );

   retclen_buffer( ctx, text, length );
}

// Determine the data type returned by an expression
// ValType( exp ) --> cType
FUNC( VALTYPE )
{
   ItemValType( ctx );
}

// Return xDev version information
// Version( [nSelector := VERSION_XDEV] ) --> xVersion
FUNC( VERSION )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "VERSION" );

   sysVersion( ctx );
}

// Convert a numeric value to an unsigned short binary integer (2 bytes)
// W2bin( nNumber ) --> cInteger
FUNC( W2BIN )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && parnd( ctx, 1 ) >= 0 && parnd( ctx, 1 ) <= 65535, "W2BIN" );

   binRetUInt16( ctx, ( uint16_t )parnint( ctx, 1 ) );
}

// Close all windows
// WAClose( ) --> nErrorCode
FUNC( WACLOSE )
{
   GTCHECK( ctx, "WACLOSE" );

   retni( ctx, ctCloseAll() );
}

// Wait for a keypress, target of the WAIT command
// Wait( [xPrompt] ) --> cKey
FUNC( WAIT )
{
   GTCHECK( ctx, "WAIT" );

   screenWait( ctx );
}

// Define a wait period and allow for time controlled loops
// WaitPeriod( [nTime] ) --> lPeriodIsActive
FUNC( WAITPERIOD )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "WAITPERIOD" );

   dateWaitPeriod( ctx );
}

// Determine the area that can be used for displaying windows
// WBoard( [nTop], [nLeft], [nBottom], [nRight] ) --> nErrorCode
FUNC( WBOARD )
{
   GTCHECK( ctx, "WBOARD" );

   if( pcount( ctx ) == 0 )
   {
      retni( ctx, ctBoard( 0, 0, 0, 0, 0 ) );
      return;
   }

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "WBOARD" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && fabs( parnd( ctx, 2 ) ) <= USHRT_MAX, "WBOARD" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && fabs( parnd( ctx, 3 ) ) <= USHRT_MAX, "WBOARD" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && fabs( parnd( ctx, 4 ) ) <= USHRT_MAX, "WBOARD" );

   retni( ctx, ctBoard( 1, parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), parni( ctx, 4 ) ) );
}

// Draw a frame around the current window
// WBox( [cBoxChars | nBoxType] ) --> nWindowID
FUNC( WBOX )
{
   GTCHECK( ctx, "WBOX" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "WBOX" );

   if( ARG_ISCHAR( ctx, 1 ) && parclen( ctx, 1 ) > 0 )
      retni( ctx, ctBox( parc( ctx, 1 ) ) );
   else
      retni( ctx, ctBoxType( parni( ctx, 1 ) ) );
}

// Center a window on the screen or make it entirely visible
// WCenter( [lCenter] ) --> nWindowID
FUNC( WCENTER )
{
   GTCHECK( ctx, "WCENTER" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WCENTER" );

   retni( ctx, ctCenter( parl( ctx, 1 ) ) );
}

// Close the current window and select the open window with the highest ID
// WClose( ) --> nNextWindowID
FUNC( WCLOSE )
{
   GTCHECK( ctx, "WCLOSE" );

   retni( ctx, ctClose() );
}

// Return the left column position of the selected window
// WCol( [lCentered] ) --> nLeftColumn
FUNC( WCOL )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WCOL" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WCOL" );

   ctCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, left );
}

// Calculate the numeric calendar week from a date
// Week( [dDate] ) --> nWeekOfYear
FUNC( WEEK )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "WEEK" );

   dateWeek( ctx );
}

// Return the left column position of the usable area in a formatted window
// WFCol( [lRelative] ) --> nLeftColumn
FUNC( WFCOL )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WFCOL" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WFCOL" );

   ctFormatCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, left );
}

// Return the right column position of the usable area in a formatted window
// WFLastCol( [lRelative] ) --> nRightColumn
FUNC( WFLASTCOL )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WFLASTCOL" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WFLASTCOL" );

   ctFormatCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, right );
}

// Return the bottom row position of the usable area in a formatted window
// WFLastRow( [lRelative] ) --> nBottomRow
FUNC( WFLASTROW )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WFLASTROW" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WFLASTROW" );

   ctFormatCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, bottom );
}

// Define the usable display area inside the current window; without parameters remove all margins
// WFormat( [nTop], [nLeft], [nBottom], [nRight] ) --> nWindowID
FUNC( WFORMAT )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WFORMAT" );

   if( pcount( ctx ) == 0 )
   {
      ctFormatCoords( 1, &top, &left, &bottom, &right );
      retni( ctx, ctFormat( -top, -left, -bottom, -right ) );
      return;
   }

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "WFORMAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && fabs( parnd( ctx, 2 ) ) <= USHRT_MAX, "WFORMAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && fabs( parnd( ctx, 3 ) ) <= USHRT_MAX, "WFORMAT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && fabs( parnd( ctx, 4 ) ) <= USHRT_MAX, "WFORMAT" );

   retni( ctx, ctFormat( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), parni( ctx, 4 ) ) );
}

// Return the top row position of the usable area in a formatted window
// WFRow( [lRelative] ) --> nTopRow
FUNC( WFROW )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WFROW" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WFROW" );

   ctFormatCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, top );
}

// Test if a string begins with a search pattern
// WildMatch( cPattern, cString, [lFullMatch] ) --> lFound
FUNC( WILDMATCH )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "WILDMATCH" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "WILDMATCH" );

   int full = parl( ctx, 3 );

   retl( ctx, wildMatch( parc( ctx, 1 ), parclen( ctx, 1 ), parc( ctx, 2 ), parclen( ctx, 2 ), full ) );
}

// Return the right column position of the selected window
// WLastCol( [lCentered] ) --> nRightColumn
FUNC( WLASTCOL )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WLASTCOL" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WLASTCOL" );

   ctCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, right );
}

// Return the bottom row position of the selected window
// WLastRow( [lCentered] ) --> nBottomRow
FUNC( WLASTROW )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WLASTROW" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WLASTROW" );

   ctCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, bottom );
}

// Determine on which side windows are allowed to be moved off the screen; NIL keeps a side
// WMode( [lTop], [lLeft], [lBottom], [lRight] ) --> Zero
FUNC( WMODE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WMODE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "WMODE" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "WMODE" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "WMODE" );

   int top = IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), -1 );
   int left = IIF( ARG_ISLOG( ctx, 2 ), parl( ctx, 2 ), -1 );
   int bottom = IIF( ARG_ISLOG( ctx, 3 ), parl( ctx, 3 ), -1 );
   int right = IIF( ARG_ISLOG( ctx, 4 ), parl( ctx, 4 ), -1 );

   retni( ctx, ctMode( top, left, bottom, right ) );
}

// Change the upper left coordinate for the current window within WBoard() and WMode()
// WMove( nTop, nLeft ) --> nWindowID
FUNC( WMOVE )
{
   GTCHECK( ctx, "WMOVE" );

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "WMOVE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && fabs( parnd( ctx, 2 ) ) <= USHRT_MAX, "WMOVE" );

   retni( ctx, ctMove( parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

// Return the largest window ID of all windows
// WNum( ) --> nMaxWindowID
FUNC( WNUM )
{
   retni( ctx, ctMaxWindow() );
}

// Calculate the week number in a month
// WoM( [dDate] ) --> nWeekOfMonth
FUNC( WOM )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "WOM" );

   dateWoM( ctx );
}

// Create a new window and select it
// WOpen( nTop, nLeft, nBottom, nRight, [lClear] ) --> nWindowID
FUNC( WOPEN )
{
   GTCHECK( ctx, "WOPEN" );

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "WOPEN" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && fabs( parnd( ctx, 2 ) ) <= USHRT_MAX, "WOPEN" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 3 ) && fabs( parnd( ctx, 3 ) ) <= USHRT_MAX, "WOPEN" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && fabs( parnd( ctx, 4 ) ) <= USHRT_MAX, "WOPEN" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "WOPEN" );

   int top = parni( ctx, 1 );
   int left = parni( ctx, 2 );
   int bottom = parni( ctx, 3 );
   int right = parni( ctx, 4 );

   retni( ctx, ctOpen( top, left, bottom, right, parl( ctx, 5 ) ) );
}

// Convert CALL command numeric parameters from double to int
// Word( nNumber ) --> nInteger
FUNC( WORD )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "WORD" );

   retni( ctx, parni( ctx, 1 ) );
}

// Return the top row position of the selected window
// WRow( [lCentered] ) --> nTopRow
FUNC( WROW )
{
   int top, left, bottom, right;

   GTCHECK( ctx, "WROW" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WROW" );

   ctCoords( parl( ctx, 1 ), &top, &left, &bottom, &right );
   retni( ctx, top );
}

// Return and/or select an open window as the current window; -1 for a window that is not open
// WSelect( [nWindowID] ) --> nCurrentWindow
FUNC( WSELECT )
{
   GTCHECK( ctx, "WSELECT" );

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "WSELECT" );
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "WSELECT" );

   retni( ctx, IIF( ARG_ISNUM( ctx, 1 ), ctSelect( parni( ctx, 1 ) ), ctCurrent() ) );
}

// Toggle the setting for moving windows interactively
// WSetMove( [lNewMoveMode] ) --> lOldMoveMode
FUNC( WSETMOVE )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "WSETMOVE" );

   retl( ctx, ctSetMove( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), -1 ) ) );
}

// Define the shadow color for windows opened later; -1 turns the shadow off
// WSetShadow( [cColor | nColor] ) --> nOldColor
FUNC( WSETSHADOW )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "WSETSHADOW" );
   ARGCHECK_OPT( ctx, 1, !ARG_ISNUM( ctx, 1 ) || parnd( ctx, 1 ) >= -1, "WSETSHADOW" );
   ARGCHECK_OPT( ctx, 1, !ARG_ISNUM( ctx, 1 ) || parnd( ctx, 1 ) <= 255, "WSETSHADOW" );

   if( ARG_ISCHAR( ctx, 1 ) )
      retni( ctx, ctSetShadow( gtColorToN( parc( ctx, 1 ) ) ) );
   else if( ARG_ISNUM( ctx, 1 ) )
      retni( ctx, ctSetShadow( parni( ctx, 1 ) ) );
   else
      retni( ctx, ctShadow() );
}

// Set the increments for vertical and horizontal interactive window movement; only without open windows
// WStep( nVertical, nHorizontal ) --> nErrorCode
FUNC( WSTEP )
{
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && fabs( parnd( ctx, 1 ) ) <= USHRT_MAX, "WSTEP" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && fabs( parnd( ctx, 2 ) ) <= USHRT_MAX, "WSTEP" );

   retni( ctx, ctStep( parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

// Convert values of data type C, D, L, M, N to a string
// XToC( xValue ) --> cValue
FUNC( XTOC )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISLOG( ctx, 1 ) || ARG_ISNUM( ctx, 1 ) || ARG_ISDATE( ctx, 1 ), "XTOC" );

   textXToC( ctx );
}

// Convert a date value to the year as a numeric value
// Year( dDate ) --> nYear
FUNC( YEAR )
{
   ARGCHECK( ctx, ARG_ISDATE( ctx, 1 ), "YEAR" );

   int year, month, day;

   long julian = pardl( ctx, 1 );

   if( julian == 0 )
   {
      retni( ctx, 0 );
      return;
   }

   dateDecode( julian, &year, &month, &day );
   retni( ctx, year );
}

// Start a new page on the printer and set PRow() and PCol() to 0: the command EJECT
// __Eject( ) --> NIL
FUNC( __EJECT )
{
   printerEjectCall( ctx );
}
