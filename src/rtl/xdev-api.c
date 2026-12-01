/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-api.c
 *
 */

/* The functions of the API are weak, so a library can replace them; a DLL cannot replace them, so they stay strong there */
#ifndef X_BUILDING_DLL
#define X_RTL_DEFAULT_API
#endif

#include "classes.h"
#include "gtinfo.h"
#include "internal.h"
#include "platform.h"
#include "terminal.h"
#include "version.h"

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
X_FUNC( AADD )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "AADD" );
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 2, "AADD" );

   if( !x_arrayAdd( ( X_ITEM * )x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) ) )
   {
      x_errorRaiseNamed( ctx->result, 1102, "AADD" );
      return;
   }

   x_itemReturn( ctx, x_paritem( ctx, 2 ) );
}

// Return the absolute value of a numeric expression
// Abs( nExp ) --> nPositive
X_FUNC( ABS )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ABS" );

   x_mathAbs( ctx );
}

// Read a line of keyboard input, target of the ACCEPT command
// Accept( [xPrompt] ) --> cString
X_FUNC( ACCEPT )
{
   X_GTCHECK( ctx, "ACCEPT" );

   x_screenAccept( ctx );
}

// Execute a pop-up menu
// AChoice( nTop, nLeft, nBottom, nRight, acMenuItems, [alSelectableItems | lSelectableItems], [bUserBlock], [nInitialItem], [nWindowRow] ) --> nPosition
X_FUNC( ACHOICE )
{
   X_GTCHECK( ctx, "ACHOICE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ) && X_ISNUM( ctx, 4 ), "ACHOICE" );
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 5 ), "ACHOICE" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISLOG( ctx, 6 ) || X_ISARRAY( ctx, 6 ), "ACHOICE" );
   X_ARGCHECK_OPT( ctx, 7, X_ISNIL( ctx, 7 ) || X_ISBLOCK( ctx, 7 ), "ACHOICE" );
   X_ARGCHECK_OPT( ctx, 8, X_ISNIL( ctx, 8 ) || X_ISNUM( ctx, 8 ), "ACHOICE" );
   X_ARGCHECK_OPT( ctx, 9, X_ISNIL( ctx, 9 ) || X_ISNUM( ctx, 9 ), "ACHOICE" );

   x_screenAChoice( ctx );
}

// Duplicate a nested or multidimensional array
// AClone( aSource ) --> aDuplicate
X_FUNC( ACLONE )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ACLONE" );

   x_arrayClone( ctx->result, x_paritem( ctx, 1 ) );
}

// Copy elements from one array to another
// ACopy( aSource, aTarget, [nStart], [nCount], [nTargetPos] ) --> aTarget
X_FUNC( ACOPY )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ACOPY" );
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 2 ), "ACOPY" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "ACOPY" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "ACOPY" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "ACOPY" );

   x_arrayACopy( ctx );
}

// Delete an array element
// ADel( aTarget, nPosition, [lAutoSize] ) --> aTarget
X_FUNC( ADEL )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ADEL" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "ADEL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISLOG( ctx, 3 ), "ADEL" );

   x_arrayADel( ctx );
}

// Fill a series of arrays with directory information
// ADir( [cFilespec], [aFilenames], [aSizes], [aDates], [aTimes], [aAttributes] ) --> nFiles
X_FUNC( ADIR )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "ADIR" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISARRAY( ctx, 2 ), "ADIR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISARRAY( ctx, 3 ), "ADIR" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISARRAY( ctx, 4 ), "ADIR" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISARRAY( ctx, 5 ), "ADIR" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISARRAY( ctx, 6 ), "ADIR" );

   x_fsADirCall( ctx );
}

// Execute a code block for each element in an array
// AEval( aArray, bBlock, [nStart], [nCount] ) --> aArray
X_FUNC( AEVAL )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "AEVAL" );
   X_ARGCHECK( ctx, X_ISBLOCK( ctx, 2 ), "AEVAL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "AEVAL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "AEVAL" );

   x_arrayAEval( ctx );
}

// Fill an array with a specified value
// AFill( aTarget, expValue, [nStart], [nCount] ) --> aTarget
X_FUNC( AFILL )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "AFILL" );
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 2, "AFILL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "AFILL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ), "AFILL" );

   x_arrayAFill( ctx );
}

// Insert a NIL element into an array
// AIns( aTarget, nPosition, [xValue], [lAutoSize] ) --> aTarget
X_FUNC( AINS )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "AINS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "AINS" );
   X_ARGCHECK_OPT( ctx, 4, X_ISLOG( ctx, 4 ), "AINS" );

   x_arrayAIns( ctx );
}

// Return the automatically managed array pre-allocation step
// ALenAlloc( aArray ) --> nStep
X_FUNC( ALENALLOC )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ALENALLOC" );

   x_retnint( ctx, ( x_arrayLen( x_paritem( ctx, 1 ) ) >> 1 ) + 1 );
}

// Display a simple modal dialog box
// Alert( xMessage, [aOptions], [cColorNorm], [nDelay] ) --> nChoice
// Alert( xMessage, aOptions, nNormal, nHigh, [nDelay] ) --> nChoice
X_FUNC( ALERT )
{
   X_GTCHECK( ctx, "ALERT" );
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 1, "ALERT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISARRAY( ctx, 2 ) || X_ISNIL( ctx, 2 ), "ALERT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ) || X_ISNIL( ctx, 3 ), "ALERT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ) || X_ISNIL( ctx, 4 ), "ALERT" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNUM( ctx, 5 ) || X_ISNIL( ctx, 5 ), "ALERT" );

   x_screenAlert( ctx );
}

// Remove leading and trailing spaces from a character string
// AllTrim( cString ) --> cTrimString
X_FUNC( ALLTRIM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ALLTRIM" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );

   while( length > 0 && *text == ' ' )
   {
      ++text;
      --length;
   }

   length = x_strRTrimLen( text, length, 0 );

   x_retclen( ctx, text, length );
}

// Invoke the xDev debugger
// AltD( [nAction] ) --> NIL
X_FUNC( ALTD )
{
   /* xDev has no debugger yet: the call is accepted and does nothing */
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "ALTD" );
   x_ret( ctx );
}

// Convert a 24-hour time string to 12-hour form with an am/pm suffix
// AmPm( cTime ) --> cTime
X_FUNC( AMPM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "AMPM" );

   x_timeAmPm( ctx );
}

// Escape HTML markup characters in a UTF-8 string while preserving existing entities
// AnsiToHtml( cText ) --> cHtml
X_FUNC( ANSITOHTML )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ANSITOHTML" );

   x_textAnsiToHtml( ctx );
}

// Return the values of all parameters passed to a function, method or procedure
// AParams( ) --> aValues
X_FUNC( APARAMS )
{
   x_arrayParams( ctx->result, ctx->argc, ctx->args );
}

// Return the number of command line arguments
// ArgC( ) --> nArgCount
X_FUNC( ARGC )
{
   x_commandArgCount( ctx );
}

// Return the value of a command line argument
// ArgV( nPos ) --> cArgValue
X_FUNC( ARGV )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ARGV" );

   x_commandArgValue( ctx, x_parnint( ctx, 1 ) );
}

// Create an uninitialized array of specified length
// Array( nElements [, nElements...] ) --> aArray
X_FUNC( ARRAY )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ARRAY" );

   int32_t i;

   for( i = 2; i <= x_pcount( ctx ); ++i )
      X_ARGCHECK_OPT( ctx, i, X_ISNUM( ctx, i ), "ARRAY" );

   x_arrayArray( ctx );
}

// Create a set/get code block for an array element
// ArrayBlock( aArray, nIndex ) --> bCodeblock
X_FUNC( ARRAYBLOCK )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ) && X_ISNUM( ctx, 2 ), "ARRAYBLOCK" );

   x_arrayBlock( ctx, x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) );
}

// Return a unique identifier of an array or an object
// ArrayId( aArray | oObject ) --> pID
X_FUNC( ARRAYID )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ARRAYID" );

   x_retptr( ctx, x_arrayId( x_paritem( ctx, 1 ) ) );
}

// Convert a character to its ASCII value
// Asc( cExp ) --> nCode
X_FUNC( ASC )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ASC" );

   size_t length = x_parclen( ctx, 1 );

   x_retni( ctx, IIF( length > 0, ( unsigned char )x_parc( ctx, 1 )[0], 0 ) );
}

// Scan an array for a value or until a block returns true ( .T. )
// AScan( aTarget, expSearch, [nStart], [nCount], [lExact] ) --> nStoppedAt
X_FUNC( ASCAN )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ASCAN" );
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 2, "ASCAN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "ASCAN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "ASCAN" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "ASCAN" );

   int64_t start, count;

   start = x_parnintdef( ctx, 3, 1 );
   count = x_parnintdef( ctx, 4, x_arrayLen( x_paritem( ctx, 1 ) ) );
   x_retnint( ctx, x_arrayScan( ctx, x_paritem( ctx, 1 ), x_paritem( ctx, 2 ), start, count, x_parl( ctx, 5 ) ) );
}

// Grow or shrink an array
// ASize( aTarget, nLength ) --> aTarget
X_FUNC( ASIZE )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ASIZE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "ASIZE" );

   int64_t length = x_parnint( ctx, 2 );

   x_arraySize( ( X_ITEM * )x_paritem( ctx, 1 ), ( size_t )IIF( length < 0, 0, length ) );
   x_itemReturn( ctx, x_paritem( ctx, 1 ) );
}

// Accept an array pre-allocation hint; xDev manages array capacity automatically
// ASizeAlloc( aArray, nStep ) --> aArray
X_FUNC( ASIZEALLOC )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ASIZEALLOC" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnint( ctx, 2 ) >= 0, "ASIZEALLOC" );

   x_itemReturn( ctx, x_paritem( ctx, 1 ) );
}

// Sort an array
// ASort( aTarget, [nStart], [nCount], [bOrder] ) --> aTarget
X_FUNC( ASORT )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ASORT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "ASORT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "ASORT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISBLOCK( ctx, 4 ), "ASORT" );

   x_arrayASort( ctx );
}

// Return the position of a substring within a character string
// At( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
X_FUNC( AT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "AT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "AT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "AT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ), "AT" );

   x_textAt( ctx );
}

// Return the highest numbered element of an array
// ATail( aArray ) --> Element
X_FUNC( ATAIL )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "ATAIL" );

   const X_ITEM *array = x_paritem( ctx, 1 );

   x_itemReturn( ctx, x_arrayGetItemPtr( array, ( size_t )x_arrayLen( array ) ) );
}

// Split a string into tokens based on a delimiter
// ATokens( cString, [cDelimiter], [lSkipQuotes], [lDoubleQuotesOnly] ) --> aTokens
X_FUNC( ATOKENS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ATOKENS" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISLOG( ctx, 2 ), "ATOKENS" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "ATOKENS" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "ATOKENS" );

   x_textATokens( ctx );
}

// Locate the position of a substring within a character string
// AtSkipStrings( cSearch, cString ) --> nPos
X_FUNC( ATSKIPSTRINGS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "ATSKIPSTRINGS" );

   size_t found = x_atSkipStrings( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parc( ctx, 2 ), x_parclen( ctx, 2 ) );

   x_retnint( ctx, ( int64_t )found );
}

// Decode a base 64 encoded string
// Base64Decode( cBase64 ) --> cString
X_FUNC( BASE64DECODE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BASE64DECODE" );

   size_t length = 0;
   char *result = x_base64Decode( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );

   x_retclen_buffer( ctx, result, length );
}

// Decode a base 64 encoded file
// Base64DecodeFile( cBase64File, cTargetFile ) --> NIL
X_FUNC( BASE64DECODEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "BASE64DECODEFILE" );

   x_fsBase64DecodeFileCall( ctx );
}

// Encode a string in base 64
// Base64Encode( cString, [nBytes] ) --> cBase64
X_FUNC( BASE64ENCODE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BASE64ENCODE" );

   size_t length = x_parclen( ctx, 1 );

   if( X_ISNUM( ctx, 2 ) && x_parnl( ctx, 2 ) >= 0 && ( size_t )x_parnl( ctx, 2 ) < length )
      length = ( size_t )x_parnl( ctx, 2 );

   char *result = x_base64Encode( x_parc( ctx, 1 ), length, &length );

   x_retclen_buffer( ctx, result, length );
}

// Encode a file in base 64
// Base64EncodeFile( cFilename, cBase64File ) --> NIL
X_FUNC( BASE64ENCODEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "BASE64ENCODEFILE" );

   x_fsBase64EncodeFileCall( ctx );
}

// Convert a 4 byte IEEE single precision float to a numeric value
// Bin2F( cFloat ) --> nNumber
X_FUNC( BIN2F )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BIN2F" );

   x_retnd( ctx, x_binFloat32( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Convert a 16-bit signed integer to a numeric value
// Bin2I( cSignedInt ) --> nNumber
X_FUNC( BIN2I )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BIN2I" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   unsigned char b0 = IIF( length > 0, ( unsigned char )text[0], 0 );
   unsigned char b1 = IIF( length > 1, ( unsigned char )text[1], 0 );

   x_retni( ctx, ( int16_t )( ( uint16_t )b0 | ( ( uint16_t )b1 << 8 ) ) );
}

// Convert a 32-bit signed integer to a numeric value
// Bin2L( cSignedInt ) --> nNumber
X_FUNC( BIN2L )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BIN2L" );

   size_t i;
   uint32_t value = 0;

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );

   for( i = 0; i < 4; ++i )
      value |= ( uint32_t )( IIF( i < length, ( unsigned char )text[i], 0 ) ) << ( i * 8 );

   x_retnint( ctx, ( int32_t )value );
}

// Convert an unsigned long binary integer (4 bytes) into a numeric value
// Bin2U( cInteger ) --> nNumber
X_FUNC( BIN2U )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BIN2U" );

   x_retnint( ctx, x_binUInt32( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Convert a 16-bit unsigned integer to a numeric value
// Bin2W( cUnsignedInt ) --> nNumber
X_FUNC( BIN2W )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "BIN2W" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   unsigned char b0 = IIF( length > 0, ( unsigned char )text[0], 0 );
   unsigned char b1 = IIF( length > 1, ( unsigned char )text[1], 0 );

   x_retni( ctx, ( uint16_t )b0 | ( ( uint16_t )b1 << 8 ) );
}

// Perform a bitwise AND of integer values
// BitAnd( nInteger1, nInteger2 ) --> nResult
X_FUNC( BITAND )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) == ( double )x_parnint( ctx, 1 ), "BITAND" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) == ( double )x_parnint( ctx, 2 ), "BITAND" );

   x_retnint( ctx, x_parnint( ctx, 1 ) & x_parnint( ctx, 2 ) );
}

// Check if a bit is set in an integer value; nPosition 0 is the lowest bit
// BitIsSet( nInteger, nPosition ) --> lBitIsSet
X_FUNC( BITISSET )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ), "BITISSET" );
   X_ARGCHECK( ctx, x_parnint( ctx, 2 ) >= 0 && x_parnint( ctx, 2 ) < 64, "BITISSET" );

   x_retl( ctx, ( int )( ( ( uint64_t )x_parnint( ctx, 1 ) >> x_parnint( ctx, 2 ) ) & 1 ) );
}

// Perform a bitwise NOT of an integer value
// BitNot( nInteger ) --> nResult
X_FUNC( BITNOT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) == ( double )x_parnint( ctx, 1 ), "BITNOT" );

   x_retnint( ctx, ~x_parnint( ctx, 1 ) );
}

// Perform a bitwise OR of integer values
// BitOr( nInteger1, nInteger2 ) --> nResult
X_FUNC( BITOR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) == ( double )x_parnint( ctx, 1 ), "BITOR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) == ( double )x_parnint( ctx, 2 ), "BITOR" );

   x_retnint( ctx, x_parnint( ctx, 1 ) | x_parnint( ctx, 2 ) );
}

// Set a bit of an integer value to 0; nPosition 0 is the lowest bit
// BitReset( nInteger, nPosition ) --> nResult
X_FUNC( BITRESET )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ), "BITRESET" );
   X_ARGCHECK( ctx, x_parnint( ctx, 2 ) >= 0 && x_parnint( ctx, 2 ) < 64, "BITRESET" );

   x_retnint( ctx, ( int64_t )( ( uint64_t )x_parnint( ctx, 1 ) & ~( ( uint64_t )1 << x_parnint( ctx, 2 ) ) ) );
}

// Rotate the bits of an integer; a positive nRotate rotates to the left, a negative one to the right
// BitRotate( nInteger, nRotate, [nBits] ) --> nResult
X_FUNC( BITROTATE )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ), "BITROTATE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "BITROTATE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || x_parnint( ctx, 3 ) >= 1, "BITROTATE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || x_parnint( ctx, 3 ) <= 64, "BITROTATE" );

   int bits;

   bits = ( int )x_parnintdef( ctx, 3, 64 );
   x_retnint( ctx, ( int64_t )x_mathRotateLeft( ( uint64_t )x_parnint( ctx, 1 ), bits, x_parnint( ctx, 2 ) ) );
}

// Set a bit in a numeric integer value to 1; nPosition 0 is the lowest bit
// BitSet( nInteger, nPosition ) --> nResult
X_FUNC( BITSET )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ), "BITSET" );
   X_ARGCHECK( ctx, x_parnint( ctx, 2 ) >= 0 && x_parnint( ctx, 2 ) < 64, "BITSET" );

   x_retnint( ctx, ( int64_t )( ( uint64_t )x_parnint( ctx, 1 ) | ( ( uint64_t )1 << x_parnint( ctx, 2 ) ) ) );
}

// Shift bits; a positive nShift shifts to the left, a negative one to the right filling with 0
// BitShift( nInteger, nShift ) --> nResult
X_FUNC( BITSHIFT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ), "BITSHIFT" );

   x_mathBitShift( ctx );
}

// Perform a bitwise XOR operation with numeric integer values
// BitXOr( nInteger1, nInteger2 ) --> nResult
X_FUNC( BITXOR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) == ( double )x_parnint( ctx, 1 ), "BITXOR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) == ( double )x_parnint( ctx, 2 ), "BITXOR" );

   x_retnint( ctx, x_parnint( ctx, 1 ) ^ x_parnint( ctx, 2 ) );
}

// Branch out of a BEGIN SEQUENCE...END construct
// Break( exp ) --> NIL
X_FUNC( BREAK )
{
   if( x_pcount( ctx ) > 1 )
      x_errorRaiseNamed( ctx->result, 3003, "BREAK" );
   else
      x_breakRaise( x_paritem( ctx, 1 ) );
}

// Retrieve the formatted build date of the xDev compiler
// BuildDate( ) --> cDateTime
X_FUNC( BUILDDATE )
{
   x_sysBuildDate( ctx );
}

// Convert a date value to a character day of the week
// CDoW( dExp ) --> cDayName
X_FUNC( CDOW )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "CDOW" );

   long julian = x_pardl( ctx, 1 );

   x_retc( ctx, IIF( julian != 0, x_dateCDOW( x_dateJulianDOW( julian ) ), "" ) );
}

// Convert a byte value to a one-byte string
// Chr( nCode ) --> cChar
X_FUNC( CHR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "CHR" );

   /* A byte for control codes and binary data: above 127 it is no UTF-8 character on its own;
      UTF8Chr() gives the character of a code point */
   char value = ( char )( x_parni( ctx, 1 ) & 0xFF );

   x_retclen( ctx, &value, 1 );
}

// Replace a color attribute in a screen region
// ClrArea( nTop, nLeft, nBottom, nRight, nColorAttr ) --> NIL
X_FUNC( CLRAREA )
{
   X_GTCHECK( ctx, "CLRAREA" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ) && X_ISNUM( ctx, 4 ), "CLRAREA" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 5 ) || X_ISCHAR( ctx, 5 ), "CLRAREA" );

   x_screenClrArea( ctx );
}

// Clear the screen and move the cursor to the top left corner
// Cls( ) --> NIL
X_FUNC( CLS )
{
   X_GTCHECK( ctx, "CLS" );

   x_screenCls( ctx );
}

// Return the first command line argument (EXE file name)
// CmdArgArgV( ) --> cExeFile
X_FUNC( CMDARGARGV )
{
   x_commandArgValue( ctx, 0 );
}

// Convert a date to a character month name
// CMonth( dDate ) --> cMonth
X_FUNC( CMONTH )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "CMONTH" );

   int year, month, day;

   long julian = x_pardl( ctx, 1 );

   if( julian == 0 )
   {
      x_retc( ctx, "" );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retc( ctx, x_dateCMonth( month ) );
}

// Return the screen cursor column position
// Col( ) --> nCol
X_FUNC( COL )
{
   X_GTCHECK( ctx, "COL" );

   unsigned short row = 0, col = 0;

   x_gtGetPos( &row, &col );
   x_retni( ctx, col );
}

// Extract a color value from a color string; nColorIndex 0 is the first value
// ColorIndex( cColorString, nColorIndex ) --> cColorValue
X_FUNC( COLORINDEX )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "COLORINDEX" );

   x_screenColorIndex( ctx );
}

// Activate attribute in current color settings
// ColorSelect( nColorIndex ) --> NIL
X_FUNC( COLORSELECT )
{
   X_GTCHECK( ctx, "COLORSELECT" );

   if( X_ISNUM( ctx, 1 ) )
      x_gtColorSelect( ( unsigned short )x_parni( ctx, 1 ) );

   x_ret( ctx );
}

// Retrieve the version of the C compiler that built the xDev runtime
// Compiler( ) --> cCompilerVersion
X_FUNC( COMPILER )
{
   x_sysVersionOf( ctx, X_VERSION_COMPILER );
}

// Calculate the checksum for a stream of data using the CRC 32 algorithm
// CRC32( cString ) --> nCRC32
X_FUNC( CRC32 )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CRC32" );

   x_retnint( ctx, x_textCheckSum( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), 1 ) );
}

// Convert a value to a character string
// CStr( xValue ) --> cString
X_FUNC( CSTR )
{
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 1, "CSTR" );

   size_t length;
   char *text = x_valToCStr( x_paritem( ctx, 1 ), &length );

   x_retclen_buffer( ctx, text, length );
}

// Convert a date string to a date value
// CToD( cDate, [cFormat] ) --> dDate
X_FUNC( CTOD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "CTOD" );
   X_ARGCHECK_OPT( ctx, 2, X_ISCHAR( ctx, 2 ), "CTOD" );

   const char *format = IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), x_setDateFormat( NULL ) );

   x_retdl( ctx, x_dateUnformat( x_parc( ctx, 1 ), format ) );
}

// Return the current DOS directory
// CurDir( [cDrivespec] ) --> cDirectory
X_FUNC( CURDIR )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "CURDIR" );

   x_fsCurDirCall( ctx );
}

// Return the current directory of a drive including directory separators
// CurDirX( [cDrive] ) --> cDirPath
X_FUNC( CURDIRX )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "CURDIRX" );

   x_fsCurDirXCall( ctx );
}

// (Windows only) Determine or change the current disk drive; Linux has no drives and gives ""
// CurDrive( [cNewDrive] ) --> cOldDrive
X_FUNC( CURDRIVE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "CURDRIVE" );

   x_fsCurDriveCall( ctx );
}

// Return the current directory with the drive and a trailing separator
// Cwd( ) --> cDirectory
X_FUNC( CWD )
{
   x_fsCwdCall( ctx );
}

// Return the system date as a date value
// Date( [nYear, nMonth, nDay] ) --> dDate
X_FUNC( DATE )
{
   if( x_pcount( ctx ) == 0 )
   {
      int year, month, day;

      x_dateToday( &year, &month, &day );
      x_retd( ctx, year, month, day );
   }
   else
   {
      X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "DATE" );
      X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "DATE" );
      X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "DATE" );
      x_retd( ctx, x_parni( ctx, 1 ), x_parni( ctx, 2 ), x_parni( ctx, 3 ) );
   }
}

// Return the day of the month as a numeric value
// Day( dDate ) --> nDay
X_FUNC( DAY )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "DAY" );

   int year, month, day;

   long julian = x_pardl( ctx, 1 );

   if( julian == 0 )
   {
      x_retni( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retni( ctx, day );
}

// Calculate the number of days from elapsed seconds
// Days( nSeconds ) --> nDays
X_FUNC( DAYS )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "DAYS" );

   x_retnint( ctx, ( int64_t )( x_parnd( ctx, 1 ) / 86400.0 ) );
}

// Assign a default value to a variable
// Default( @varName, xDefaultValue ) --> NIL
X_FUNC( DEFAULT )
{
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 2, "DEFAULT" );

   x_sysDefault( ctx );
}

// Return a value, or the default when the value is NIL
// DefaultValue( xValue, xDefault ) --> xResult
X_FUNC( DEFAULTVALUE )
{
   x_itemReturn( ctx, x_paritem( ctx, IIF( X_ISNIL( ctx, 1 ), 2, 1 ) ) );
}

// Return the SET DEFAULT directory
// DefPath( ) --> cDefaultPath
X_FUNC( DEFPATH )
{
   x_fsDefPathCall( ctx );
}

// Create a descending index key value
// Descend( exp ) --> ValueInverted
X_FUNC( DESCEND )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ), "DESCEND" );

   x_textDescend( ctx );
}

// Write a value to the current device
// DevOut( exp, [cColorString] ) --> NIL
X_FUNC( DEVOUT )
{
   X_GTCHECK( ctx, "DEVOUT" );

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DEVOUT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "DEVOUT" );

   x_dispOut( ctx, 1, "", 0, 2 );
}

// Write a value to the current device with 24-bit foreground and background colors
// DevOutExt( exp, nForeground, nBackground ) --> NIL
X_FUNC( DEVOUTEXT )
{
   if( !x_trueColorCheck( ctx, "DEVOUTEXT" ) )
      return;

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DEVOUTEXT" );
   x_dispOutExt( ctx, "", 0, 2, 3, "DEVOUTEXT" );
}

// Write a value to the current device using a picture clause
// DevOutPict( exp, cPicture, [cColorString] ) --> NIL
X_FUNC( DEVOUTPICT )
{
   X_GTCHECK( ctx, "DEVOUTPICT" );

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DEVOUTPICT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "DEVOUTPICT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ), "DEVOUTPICT" );

   x_dispOut( ctx, 1, x_parc( ctx, 2 ), x_parclen( ctx, 2 ), 3 );
}

// Write a value using a picture clause and 24-bit foreground and background colors
// DevOutPictExt( exp, cPicture, nForeground, nBackground ) --> NIL
X_FUNC( DEVOUTPICTEXT )
{
   int simple;

   if( !x_trueColorCheck( ctx, "DEVOUTPICTEXT" ) )
      return;

   simple = X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 );
   X_ARGCHECK( ctx, simple, "DEVOUTPICTEXT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "DEVOUTPICTEXT" );

   x_dispOutExt( ctx, x_parc( ctx, 2 ), x_parclen( ctx, 2 ), 3, 4, "DEVOUTPICTEXT" );
}

// Move the cursor or printhead to a new position
// DevPos( nRow, nCol ) --> NIL
X_FUNC( DEVPOS )
{
   X_GTCHECK( ctx, "DEVPOS" );

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "DEVPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "DEVPOS" );

   x_gtSetPos( ( unsigned short )x_parni( ctx, 1 ), ( unsigned short )x_parni( ctx, 2 ) );
   x_ret( ctx );
}

// Create missing directories in a path.
// DirBuild( cDir ) --> lOK
X_FUNC( DIRBUILD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRBUILD" );

   x_retl( ctx, x_fsDirBuild( x_parc( ctx, 1 ) ) );
}

// Change the current DOS directory
// DirChange( cDir ) --> nSuccess
X_FUNC( DIRCHANGE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRCHANGE" );

   x_retni( ctx, IIF( x_fsDirChange( x_parc( ctx, 1 ) ), 0, x_fsError() ) );
}

// Create an array of directory and file information
// Directory( cDirSpec, [cAttributes] ) --> aDirectory
X_FUNC( DIRECTORY )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRECTORY" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "DIRECTORY" );

   x_fileDirectory( ctx->result, x_parc( ctx, 1 ), IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), "" ) );
}

// Load file information recursively into a two-dimensional array
// DirectoryRecurse( [cDirSpec], [cAttributes] ) --> aDirectory
X_FUNC( DIRECTORYRECURSE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "DIRECTORYRECURSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "DIRECTORYRECURSE" );

   const char *spec = IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), "*" );
   const char *attr = IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), "" );

   x_fileDirectoryRecurse( ctx->result, spec, attr );
}

// Check whether a directory exists.
// DirExists( cDir ) --> lExists
X_FUNC( DIREXISTS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIREXISTS" );

   x_fsDirExistsCall( ctx );
}

// Create a directory
// DIRMAKE( cNewDir ) --> nSuccess
X_FUNC( DIRMAKE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRMAKE" );

   x_retni( ctx, IIF( x_fsDirMake( x_parc( ctx, 1 ) ), 0, x_fsError() ) );
}

// Remove a directory
// DirRemove( cDirName ) --> nSuccess
X_FUNC( DIRREMOVE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRREMOVE" );

   x_retni( ctx, IIF( x_fsDirRemove( x_parc( ctx, 1 ) ), 0, x_fsError() ) );
}

// Remove a directory with all its files and subdirectories; a link to a directory is removed, not
// followed. An empty name is an error, so the current directory is never emptied by mistake.
// DirRemoveAll( cDirName ) --> lSuccess
X_FUNC( DIRREMOVEALL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && x_parclen( ctx, 1 ) > 0, "DIRREMOVEALL" );

   x_retl( ctx, x_fsDirRemoveAll( x_parc( ctx, 1 ) ) );
}

// Change every / and \ of a path to the directory separator of the operating system
// DirSepToOS( cPath ) --> cPath
X_FUNC( DIRSEPTOOS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRSEPTOOS" );

   x_fsDirSepToOS( ctx );
}

// Return available, free, used or total disk space in bytes.
// DirSpace( cDir, [nInfoType := DISK_AVAIL] ) --> nBytes | -1
X_FUNC( DIRSPACE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRSPACE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "DIRSPACE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parni( ctx, 2 ) >= DISK_AVAIL, "DIRSPACE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parni( ctx, 2 ) <= DISK_TOTAL, "DIRSPACE" );

   x_retnint( ctx, x_fsDirSpace( x_parc( ctx, 1 ), x_parnidef( ctx, 2, DISK_AVAIL ) ) );
}

// Remove empty directories upwards without crossing the path root.
// DirUnbuild( cDir ) --> lOK
X_FUNC( DIRUNBUILD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DIRUNBUILD" );

   x_retl( ctx, x_fsDirUnbuild( x_parc( ctx, 1 ) ) );
}

// Change the current DOS disk drive
// DiskChange( cDrive ) --> lSuccess
X_FUNC( DISKCHANGE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "DISKCHANGE" );

   x_fsDiskChangeCall( ctx );
}

// Return the current DOS drive
// DiskName( ) --> cDrive
X_FUNC( DISKNAME )
{
   x_fsDiskNameCall( ctx );
}

// Return the space available on a specified disk
// DiskSpace( [nDrive] ) --> nBytes
X_FUNC( DISKSPACE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "DISKSPACE" );

   x_fsDiskSpaceCall( ctx );
}

// Return the used storage space of a disk drive in bytes
// DiskUsed( [cDrive] ) --> nUsedDiskSpace
X_FUNC( DISKUSED )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "DISKUSED" );

   x_fsDiskUsedCall( ctx );
}

// Begin buffering screen output
// DispBegin( ) --> NIL
X_FUNC( DISPBEGIN )
{
   X_GTCHECK( ctx, "DISPBEGIN" );

   x_gtDispBegin();
}

// Display a box on the screen
// DispBox( nTop, nLeft, nBottom, nRight, [cnBoxString], [cColorString] ) --> NIL
X_FUNC( DISPBOX )
{
   X_GTCHECK( ctx, "DISPBOX" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) >= 0 && x_parnd( ctx, 1 ) <= USHRT_MAX, "DISPBOX" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) >= 0 && x_parnd( ctx, 2 ) <= USHRT_MAX, "DISPBOX" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && x_parnd( ctx, 3 ) >= 0 && x_parnd( ctx, 3 ) <= USHRT_MAX, "DISPBOX" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ) && x_parnd( ctx, 4 ) >= 0 && x_parnd( ctx, 4 ) <= USHRT_MAX, "DISPBOX" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ) || X_ISCHAR( ctx, 5 ), "DISPBOX" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISCHAR( ctx, 6 ), "DISPBOX" );

   x_screenDispBox( ctx );
}

// Display a box with 24-bit foreground and background colors
// DispBoxExt( nTop, nLeft, nBottom, nRight, [cnBoxString], nForeground, nBackground ) --> NIL
X_FUNC( DISPBOXEXT )
{
   uint32_t foreground, background;

   if( !x_trueColorCheck( ctx, "DISPBOXEXT" ) )
      return;

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) >= 0 && x_parnd( ctx, 1 ) <= USHRT_MAX, "DISPBOXEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) >= 0 && x_parnd( ctx, 2 ) <= USHRT_MAX, "DISPBOXEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && x_parnd( ctx, 3 ) >= 0 && x_parnd( ctx, 3 ) <= USHRT_MAX, "DISPBOXEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ) && x_parnd( ctx, 4 ) >= 0 && x_parnd( ctx, 4 ) <= USHRT_MAX, "DISPBOXEXT" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ) || X_ISCHAR( ctx, 5 ), "DISPBOXEXT" );
   if( !x_rgb( ctx, 6, "DISPBOXEXT", &foreground ) || !x_rgb( ctx, 7, "DISPBOXEXT", &background ) )
      return;

   x_screenDispBoxExt( ctx, foreground, background );
}

// Return the number of pending DISPEND( ) requests
// DispCount( ) --> nDispCount
X_FUNC( DISPCOUNT )
{
   X_GTCHECK( ctx, "DISPCOUNT" );

   x_retni( ctx, x_gtDispCount() );
}

// Display buffered screen updates
// DispEnd( ) --> NIL
X_FUNC( DISPEND )
{
   X_GTCHECK( ctx, "DISPEND" );

   x_gtDispEnd();
}

// Write a value to the display
// DispOut( exp, [cColorString] ) --> NIL
X_FUNC( DISPOUT )
{
   X_GTCHECK( ctx, "DISPOUT" );

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DISPOUT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "DISPOUT" );

   x_dispOut( ctx, 1, "", 0, 2 );
}

// Display a value on the screen at a certain position
// DispOutAt( nRow, nCol, expression, [cColor], [lSetPos] ) --> NIL
X_FUNC( DISPOUTAT )
{
   X_GTCHECK( ctx, "DISPOUTAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) >= 0 && x_parnd( ctx, 1 ) <= USHRT_MAX, "DISPOUTAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) >= 0 && x_parnd( ctx, 2 ) <= USHRT_MAX, "DISPOUTAT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ) || X_ISDATE( ctx, 3 ) || X_ISLOG( ctx, 3 ), "DISPOUTAT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISCHAR( ctx, 4 ), "DISPOUTAT" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "DISPOUTAT" );

   x_screenDispOutAt( ctx );
}

// Display a value at a position with 24-bit foreground and background colors
// DispOutAtExt( nRow, nCol, exp, nForeground, nBackground, [lSetPos] ) --> NIL
X_FUNC( DISPOUTATEXT )
{
   uint32_t foreground, background;
   int simple;

   if( !x_trueColorCheck( ctx, "DISPOUTATEXT" ) )
      return;

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) >= 0 && x_parnd( ctx, 1 ) <= USHRT_MAX, "DISPOUTATEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) >= 0 && x_parnd( ctx, 2 ) <= USHRT_MAX, "DISPOUTATEXT" );
   simple = X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ) || X_ISDATE( ctx, 3 ) || X_ISLOG( ctx, 3 );
   X_ARGCHECK( ctx, simple, "DISPOUTATEXT" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISLOG( ctx, 6 ), "DISPOUTATEXT" );

   if( !x_rgb( ctx, 4, "DISPOUTATEXT", &foreground ) || !x_rgb( ctx, 5, "DISPOUTATEXT", &background ) )
      return;

   x_screenDispOutAtExt( ctx, foreground, background );
}

// Toggle the update of the screen cursor by DispOutAt()
// DispOutAtSetPos( [lNewSetting] ) --> lOldSetting
X_FUNC( DISPOUTATSETPOS )
{
   X_GTCHECK( ctx, "DISPOUTATSETPOS" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DISPOUTATSETPOS" );
   x_retl( ctx, x_dispOutAtSetPos );
   if( X_ISLOG( ctx, 1 ) )
      x_dispOutAtSetPos = x_parl( ctx, 1 );
}

// Write a value with 24-bit foreground and background colors
// DispOutExt( exp, nForeground, nBackground ) --> NIL
X_FUNC( DISPOUTEXT )
{
   if( !x_trueColorCheck( ctx, "DISPOUTEXT" ) )
      return;

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "DISPOUTEXT" );
   x_dispOutExt( ctx, "", 0, 2, 3, "DISPOUTEXT" );
}

// Convert a date value to a numeric day of the week
// DoW( dDate ) --> nDay
X_FUNC( DOW )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "DOW" );

   long julian = x_pardl( ctx, 1 );

   x_retni( ctx, IIF( julian != 0, x_dateJulianDOW( julian ), 0 ) );
}

// Convert a date value to a character string
// DToC( dDate ) --> cDate
X_FUNC( DTOC )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "DTOC" );

   char buffer[13];

   x_dateFormat( x_pards( ctx, 1 ), buffer, x_setDateFormat( NULL ) );
   x_retc( ctx, buffer );
}

// Convert a date value to a string formatted as yyyymmdd
// DToS( dDate ) --> cDate
X_FUNC( DTOS )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "DTOS" );

   x_retclen( ctx, x_pards( ctx, 1 ), 8 );
}

// Calculate the time elapsed between a start and an end time
// ElapTime( cStartTime, cEndTime ) --> cElapsedTime
X_FUNC( ELAPTIME )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "ELAPTIME" );

   double start = x_timeToSeconds( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) );
   double end = x_timeToSeconds( x_parc( ctx, 2 ), x_parclen( ctx, 2 ) );

   if( start < 0 || end < 0 )
   {
      x_retc( ctx, "" );
      return;
   }

   x_timeReturn( ctx, IIF( end < start, end + 86400 - start, end - start ), 0 );
}

// Determine if the result of an expression is empty
// Empty( exp ) --> lEmpty
X_FUNC( EMPTY )
{
   x_itemEmpty( ctx );
}

// Return the platform end-of-line sequence, or the one used in cText
// (CRLF before LF before CR; the platform one when cText has none)
// Eol( [cText] ) --> cEol
X_FUNC( EOL )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISCHAR( ctx, 1 ), "EOL" );

   x_retc( ctx, IIF( x_pcount( ctx ) >= 1, x_eolDetect( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ), x_eol() ) );
}

// Post a code block to execute when a runtime error occurs
// ErrorBlock( [bErrorHandler] ) --> bCurrentErrorHandler
X_FUNC( ERRORBLOCK )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISBLOCK( ctx, 1 ), "ERRORBLOCK" );

   x_errorErrorBlock( ctx );
}

// Set the xDev return code
// ErrorLevel( [nNewReturnCode] ) --> nCurrentReturnCode
X_FUNC( ERRORLEVEL )
{
   int previous = x_errorLevelGet();

   X_ARGCHECK_OPT( ctx, 1, X_ISNUM( ctx, 1 ), "ERRORLEVEL" );

   if( x_pcount( ctx ) >= 1 )
      x_errorLevelSet( x_parni( ctx, 1 ) );

   x_retni( ctx, previous );
}

// Evaluate a code block
// Eval( bBlock, [BlockArg list] ) --> LastBlockValue
X_FUNC( EVAL )
{
   X_ARGCHECK( ctx, X_ISBLOCK( ctx, 1 ), "EVAL" );

   const X_ARG *args = IIF( x_pcount( ctx ) > 1, ctx->args + 1, NULL );

   x_evalBlock( ctx, ctx->result, x_paritem( ctx, 1 ), x_pcount( ctx ) - 1, args );
}

// Calculate e**x
// Exp( nExponent ) --> nAntilogarithm
X_FUNC( EXP )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "EXP" );

   x_retnd( ctx, exp( x_parnd( ctx, 1 ) ) );
}

// Convert a numeric value to a 4 byte IEEE single precision float
// F2Bin( nNumber ) --> cFloat
X_FUNC( F2BIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "F2BIN" );

   x_binRetFloat32( ctx, x_parnd( ctx, 1 ) );
}

// Count the characters in a text file, ignoring white space characters
// FCharCount( cFileName ) --> nCharCount
X_FUNC( FCHARCOUNT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FCHARCOUNT" );

   x_fsCountCall( ctx, 1 );
}

// Close an open binary file and write DOS buffers to disk
// FClose( nHandle ) --> lError
X_FUNC( FCLOSE )
{
   x_retl( ctx, x_fsClose( x_parnint( ctx, 1 ) ) );
}

// Force a disk write
// FCommit( nFileHandle ) --> NIL
X_FUNC( FCOMMIT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FCOMMIT" );

   x_fsCommitCall( ctx );
}

// Create and/or truncate a binary file to zero-length
// FCreate( cFile, [nAttribute] ) --> nHandle
X_FUNC( FCREATE )
{
   x_retnint( ctx, x_fsCreate( x_parc( ctx, 1 ), x_parnidef( ctx, 2, FC_NORMAL ) ) );
}

// Delete a file from disk
// FErase( cFile ) --> nSuccess
X_FUNC( FERASE )
{
   x_retni( ctx, IIF( x_fsDelete( x_parc( ctx, 1 ) ), 0, F_ERROR ) );
}

// Test for errors after a binary file operation
// FError( ) --> nErrorCode
X_FUNC( FERROR )
{
   x_retni( ctx, x_fsError() );
}

// Determine if files exist in the default directory or path
// File( cFilespec ) --> lExists
X_FUNC_ALIAS( FILE, XDEV_FILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILE" );

   x_retl( ctx, x_fileFind( x_parc( ctx, 1 ) ) );
}

// Read file attributes.
// FileAttrGet( cFileName, @nAttr ) --> lOK
X_FUNC( FILEATTRGET )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEATTRGET" );
   X_ARGCHECK( ctx, X_ISBYREF( ctx, 2 ), "FILEATTRGET" );

   x_fileAttrGetCall( ctx );
}

// Set file attributes.
// FileAttrSet( cFileName, nAttr ) --> lOK
X_FUNC( FILEATTRSET )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEATTRSET" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILEATTRSET" );

   x_retl( ctx, x_fsAttrSet( x_parc( ctx, 1 ), ( uint32_t )x_parnint( ctx, 2 ) ) );
}

// Close the file handle shared by its references.
// FileClose( pHandle ) --> lOK
X_FUNC( FILECLOSE )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILECLOSE" );

   x_retl( ctx, x_fileClose( x_paritem( ctx, 1 ) ) );
}

// Synchronize file data with storage.
// FileCommit( pHandle ) --> lOK
X_FUNC( FILECOMMIT )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILECOMMIT" );

   x_retl( ctx, x_fileCommit( x_paritem( ctx, 1 ) ) );
}

// Query or configure the local file handle.
// FileConfig( pHandle, nSet, [xValue] ) --> xResult
X_FUNC( FILECONFIG )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILECONFIG" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILECONFIG" );

   x_fileConfigCall( ctx );
}

// Copy a file with optional progress reporting and timestamp preservation.
// FileCopyEx( cSource, cTarget, [nBufSize := 65536], [lKeepTime := .T.], [bProgress] ) --> nResult
X_FUNC( FILECOPYEX )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILECOPYEX" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILECOPYEX" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || ( X_ISNUM( ctx, 3 ) && x_parnint( ctx, 3 ) > 0 ), "FILECOPYEX" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || ( uint64_t )x_parnint( ctx, 3 ) <= SIZE_MAX, "FILECOPYEX" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "FILECOPYEX" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISBLOCK( ctx, 5 ), "FILECOPYEX" );

   x_fileCopyExCall( ctx );
}

// Check whether the file position has reached or passed the end.
// FileEof( pHandle ) --> lEOF
X_FUNC( FILEEOF )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEEOF" );

   x_retl( ctx, x_fileEof( x_paritem( ctx, 1 ) ) );
}

// Delete a file.
// FileErase( cFileName ) --> nResult
X_FUNC( FILEERASE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEERASE" );

   x_retni( ctx, IIF( x_fsDelete( x_parc( ctx, 1 ) ), 0, -1 ) );
}

// Return the last file-operation error without clearing it.
// FileError( ) --> nError
X_FUNC( FILEERROR )
{
   x_retni( ctx, x_fsError() );
}

// Check whether a regular file exists at the supplied path.
// FileExists( cFileName, [@cResolved] ) --> lExists
X_FUNC( FILEEXISTS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEEXISTS" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISBYREF( ctx, 2 ), "FILEEXISTS" );

   x_fileExistsCall( ctx );
}

// Flush the RTL buffer; the local driver has no buffered data.
// FileFlush( pHandle, [lDirtyOnly := .F.] ) --> lOK
X_FUNC( FILEFLUSH )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEFLUSH" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "FILEFLUSH" );

   x_retl( ctx, x_fileHandle( x_paritem( ctx, 1 ) ) != F_ERROR );
}

// Return the borrowed operating-system file handle.
// FileHandle( pHandle ) --> nOsHandle | -1
X_FUNC( FILEHANDLE )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEHANDLE" );

   x_retnint( ctx, x_fileHandle( x_paritem( ctx, 1 ) ) );
}

// Test EOF on a borrowed numeric file handle
// FileHandleEof( nHandle ) --> lEof
X_FUNC( FILEHANDLEEOF )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FILEHANDLEEOF" );

   x_fileHandleEofCall( ctx );
}

// Check whether the path uses the local file driver.
// FileIsLocal( cFileName ) --> lLocal
X_FUNC( FILEISLOCAL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEISLOCAL" );

   x_fileIsLocalCall( ctx );
}

// Create a hard link to an existing file.
// FileLink( cExisting, cNewName ) --> nResult
X_FUNC( FILELINK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILELINK" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILELINK" );

   x_retni( ctx, IIF( x_fsLink( x_parc( ctx, 1 ), x_parc( ctx, 2 ) ), 0, -1 ) );
}

// Read the target stored in a symbolic link.
// FileLinkRead( cFileName ) --> cTarget | ""
X_FUNC( FILELINKREAD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILELINKREAD" );

   x_fileLinkReadCall( ctx );
}

// Create a symbolic link to a file or directory.
// FileLinkSym( cTarget, cNewName, [lDir := .F.] ) --> nResult
X_FUNC( FILELINKSYM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILELINKSYM" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILELINKSYM" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "FILELINKSYM" );

   x_retni( ctx, IIF( x_fsLinkSym( x_parc( ctx, 1 ), x_parc( ctx, 2 ), x_parldef( ctx, 3, 0 ) ), 0, -1 ) );
}

// Load file bytes into a string, optionally limiting the size.
// FileLoad( cFileName, [nMaxSize] ) --> cData | NIL
X_FUNC( FILELOAD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILELOAD" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( X_ISNUM( ctx, 2 ) && x_parnint( ctx, 2 ) >= 0 ), "FILELOAD" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( uint64_t )x_parnint( ctx, 2 ) < SIZE_MAX, "FILELOAD" );

   x_fileLoadCall( ctx );
}

// Lock a byte range for exclusive or shared access.
// FileLock( pHandle, nStart, nLen, [nType := FLX_EXCLUSIVE + FLX_NO_WAIT] ) --> lOK
X_FUNC( FILELOCK )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILELOCK" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILELOCK" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "FILELOCK" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "FILELOCK" );

   int type = x_parnidef( ctx, 4, FLX_EXCLUSIVE | FLX_NO_WAIT );

   x_retl( ctx, x_fileLock( x_paritem( ctx, 1 ), x_parnint( ctx, 2 ), x_parnint( ctx, 3 ), type, 0 ) );
}

// Check a byte range for a conflicting lock.
// FileLockTest( pHandle, nStart, nLen, [nType := FLX_EXCLUSIVE] ) --> nPID | 0 | -1
X_FUNC( FILELOCKTEST )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILELOCKTEST" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILELOCKTEST" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "FILELOCKTEST" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "FILELOCKTEST" );

   int type = x_parnidef( ctx, 4, FLX_EXCLUSIVE );

   x_retnint( ctx, x_fileLockTest( x_paritem( ctx, 1 ), x_parnint( ctx, 2 ), x_parnint( ctx, 3 ), type ) );
}

// Check whether a filesystem entry exists.
// FileNameExists( cName ) --> lExists
X_FUNC( FILENAMEEXISTS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILENAMEEXISTS" );

   x_fileNameExistsCall( ctx );
}

// Open an existing file and return a managed handle.
// FileOpen( cFileName, [nMode := FO_READ + FO_COMPAT] ) --> pHandle | NIL
X_FUNC( FILEOPEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEOPEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "FILEOPEN" );

   x_fileOpenCall( ctx );
}

// Parse a CSV file into an array of records
// FileParse( cFileName, [cDelimiter] ) --> aRecords
X_FUNC( FILEPARSE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEPARSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ) == 1 ), "FILEPARSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parc( ctx, 2 )[0] != '"', "FILEPARSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parc( ctx, 2 )[0] != '\r', "FILEPARSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parc( ctx, 2 )[0] != '\n', "FILEPARSE" );

   x_fileParseCall( ctx );
}

// Read bytes into a string passed by reference.
// FileRead( pHandle, @cBuffer, [nToRead], [nTimeOut := -1] ) --> nRead | -1
X_FUNC( FILEREAD )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEREAD" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILEREAD" );
   X_ARGCHECK( ctx, X_ISBYREF( ctx, 2 ), "FILEREAD" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FILEREAD" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "FILEREAD" );

   x_fileReadCall( ctx );
}

// Read bytes at an offset and preserve the file position.
// FileReadAt( pHandle, @cBuffer, nToRead, nOffset ) --> nRead | -1
X_FUNC( FILEREADAT )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEREADAT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILEREADAT" );
   X_ARGCHECK( ctx, X_ISBYREF( ctx, 2 ), "FILEREADAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "FILEREADAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ), "FILEREADAT" );

   x_fileReadAtCall( ctx );
}

// Read an INI file into nested hashes
// FileReadIni( cFileName, [lCaseSens], [cDelimiters], [lAutoMain] ) --> hData | NIL
X_FUNC( FILEREADINI )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILEREADINI" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "FILEREADINI" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || ( X_ISCHAR( ctx, 3 ) && x_parclen( ctx, 3 ) > 0 ), "FILEREADINI" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "FILEREADINI" );

   x_fileReadIniCall( ctx );
}

// Read up to the requested number of bytes into a new string.
// FileReadLen( pHandle, nToRead, [nTimeOut := -1] ) --> cBuffer
X_FUNC( FILEREADLEN )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEREADLEN" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILEREADLEN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FILEREADLEN" );

   x_fileReadLenCall( ctx );
}

// Rename a file without replacing an existing destination.
// FileRename( cSource, cTarget ) --> nResult
X_FUNC( FILERENAME )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILERENAME" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILERENAME" );

   x_retni( ctx, IIF( x_fileRename( x_parc( ctx, 1 ), x_parc( ctx, 2 ) ), 0, -1 ) );
}

// Write a string to a file, replacing its contents.
// FileSave( cFileName, cData ) --> lOK
X_FUNC( FILESAVE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILESAVE" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILESAVE" );

   x_retl( ctx, x_fileSave( x_parc( ctx, 1 ), x_parc( ctx, 2 ), x_parclen( ctx, 2 ) ) );
}

// Set INI line and inline comment markers
// FileSetIniComment( cLineComment, cInlineComment ) --> NIL
X_FUNC( FILESETINICOMMENT )
{
   int i;

   for( i = 1; i <= 2; ++i )
   {
      X_ARGCHECK( ctx, X_ISCHAR( ctx, i ) && x_parclen( ctx, i ) <= 1, "FILESETINICOMMENT" );
      X_ARGCHECK( ctx, x_parclen( ctx, i ) == 0 || x_parc( ctx, i )[0] != '\0', "FILESETINICOMMENT" );
      X_ARGCHECK( ctx, x_parclen( ctx, i ) == 0 || x_parc( ctx, i )[0] != '\r', "FILESETINICOMMENT" );
      X_ARGCHECK( ctx, x_parclen( ctx, i ) == 0 || x_parc( ctx, i )[0] != '\n', "FILESETINICOMMENT" );
      X_ARGCHECK( ctx, x_parclen( ctx, i ) == 0 || x_parc( ctx, i )[0] != '"', "FILESETINICOMMENT" );
   }

   x_fileIniCommentsCall( ctx );
}

// Retrieve information about a single file
// FileStats( cFileName, [@cFileAttr], [@nFileSize], [@dCreateDate], [@nCreateTime], [@dChangeDate], [@nChangeTime] ) --> lSuccess
X_FUNC( FILESTATS )
{
   int i;

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILESTATS" );
   for( i = 2; i <= 7; ++i )
      X_ARGCHECK_OPT( ctx, i, X_ISNIL( ctx, i ) || X_ISBYREF( ctx, i ), "FILESTATS" );

   x_fsStatsCall( ctx );
}

// Create and open a temporary file, returning its name by reference.
// FileTemp( @cFileName, [cDir], [cPrefix], [cExt], [nAttr := FC_NORMAL] ) --> pHandle | NIL
X_FUNC( FILETEMP )
{
   X_ARGCHECK( ctx, X_ISBYREF( ctx, 1 ), "FILETEMP" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "FILETEMP" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ), "FILETEMP" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISCHAR( ctx, 4 ), "FILETEMP" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "FILETEMP" );

   x_fileTempCall( ctx );
}

// Operate on the selected text file area
// FileTextEof( ) --> lEof
X_FUNC( FILETEXTEOF )
{
   x_fileTextCall( ctx, 2 );
}

// Operate on the selected text file area
// FileTextGoBottom( ) --> NIL
X_FUNC( FILETEXTGOBOTTOM )
{
   x_fileTextCall( ctx, 4 );
}

// Operate on the selected text file area
// FileTextGoto( nLine ) --> NIL
X_FUNC( FILETEXTGOTO )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FILETEXTGOTO" );
   X_ARGCHECK( ctx, !X_IS_DOUBLE( x_paritem( ctx, 1 ) ) || x_parnd( ctx, 1 ) >= -0x1p63, "FILETEXTGOTO" );
   X_ARGCHECK( ctx, !X_IS_DOUBLE( x_paritem( ctx, 1 ) ) || x_parnd( ctx, 1 ) < 0x1p63, "FILETEXTGOTO" );

   x_fileTextCall( ctx, 5 );
}

// Operate on the selected text file area
// FileTextGoTop( ) --> NIL
X_FUNC( FILETEXTGOTOP )
{
   x_fileTextCall( ctx, 3 );
}

// Operate on the selected text file area
// FileTextInfo( ) --> aInfo
X_FUNC( FILETEXTINFO )
{
   x_fileTextCall( ctx, 9 );
}

// Operate on the selected text file area
// FileTextLastRec( ) --> nLineCount
X_FUNC( FILETEXTLASTREC )
{
   x_fileTextCall( ctx, 8 );
}

// Operate on the selected text file area
// FileTextReadAndSkip( ) --> cRecord
X_FUNC( FILETEXTREADANDSKIP )
{
   x_fileTextCall( ctx, 11 );
}

// Operate on the selected text file area
// FileTextReadLn( ) --> cLine
X_FUNC( FILETEXTREADLN )
{
   x_fileTextCall( ctx, 10 );
}

// Operate on the selected text file area
// FileTextRecNo( ) --> nLineNumber
X_FUNC( FILETEXTRECNO )
{
   x_fileTextCall( ctx, 7 );
}

// Operate on the selected text file area
// FileTextSelect( [nNewArea] ) --> nOldArea
X_FUNC( FILETEXTSELECT )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || ( X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) >= 0 ), "FILETEXTSELECT" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || x_parnd( ctx, 1 ) <= 10, "FILETEXTSELECT" );

   x_fileTextCall( ctx, 1 );
}

// Operate on the selected text file area
// FileTextSkip( [nLines] ) --> NIL
X_FUNC( FILETEXTSKIP )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "FILETEXTSKIP" );

   int whole = X_ISNIL( ctx, 1 ) || !X_IS_DOUBLE( x_paritem( ctx, 1 ) );

   X_ARGCHECK_OPT( ctx, 1, whole || x_parnd( ctx, 1 ) >= -0x1p63, "FILETEXTSKIP" );
   X_ARGCHECK_OPT( ctx, 1, whole || x_parnd( ctx, 1 ) < 0x1p63, "FILETEXTSKIP" );

   x_fileTextCall( ctx, 6 );
}

// Operate on the selected text file area
// FileTextUse( [cFileName], [nMode] ) --> nBorrowedHandle
X_FUNC( FILETEXTUSE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "FILETEXTUSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "FILETEXTUSE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( x_parni( ctx, 2 ) & 3 ) != FO_WRITE, "FILETEXTUSE" );

   x_fileTextCall( ctx, 0 );
}

// Read the modification time in milliseconds since the Unix epoch.
// FileTimeGet( cFileName, @nTimeMs ) --> lOK
X_FUNC( FILETIMEGET )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILETIMEGET" );
   X_ARGCHECK( ctx, X_ISBYREF( ctx, 2 ), "FILETIMEGET" );

   x_fileTimeGetCall( ctx );
}

// Set the modification time in milliseconds since the Unix epoch.
// FileTimeSet( cFileName, nTimeMs ) --> lOK
X_FUNC( FILETIMESET )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FILETIMESET" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILETIMESET" );

   x_retl( ctx, x_fsTimeSet( x_parc( ctx, 1 ), x_parnint( ctx, 2 ) ) );
}

// Set the file length without changing its position.
// FileTrunc( pHandle, [nOffset := 0] ) --> lOK
X_FUNC( FILETRUNC )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILETRUNC" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "FILETRUNC" );

   x_retl( ctx, x_fileTrunc( x_paritem( ctx, 1 ), x_parnintdef( ctx, 2, 0 ) ) );
}

// Release a lock on a byte range.
// FileUnlock( pHandle, nStart, nLen ) --> lOK
X_FUNC( FILEUNLOCK )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEUNLOCK" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "FILEUNLOCK" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "FILEUNLOCK" );

   x_retl( ctx, x_fileLock( x_paritem( ctx, 1 ), x_parnint( ctx, 2 ), x_parnint( ctx, 3 ), 0, 1 ) );
}

// Write bytes from a string at the current file position.
// FileWrite( pHandle, cBuffer, [nToWrite], [nTimeOut := -1] ) --> nWritten | -1
X_FUNC( FILEWRITE )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEWRITE" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILEWRITE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FILEWRITE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "FILEWRITE" );

   x_fileWriteCall( ctx );
}

// Write bytes at an offset and preserve the file position.
// FileWriteAt( pHandle, cBuffer, nToWrite, nOffset ) --> nWritten | -1
X_FUNC( FILEWRITEAT )
{
   X_ARGCHECK( ctx, x_itemGetPtrGC( x_paritem( ctx, 1 ), &x_fileGC ) != NULL, "FILEWRITEAT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "FILEWRITEAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "FILEWRITEAT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ), "FILEWRITEAT" );

   x_fileWriteAtCall( ctx );
}

// Write INI configuration from a hash
// FileWriteIni( cFileName, hData, [cCommentBegin], [cCommentEnd], [lAutoMain] ) --> lSuccess
X_FUNC( FILEWRITEINI )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISHASH( ctx, 2 ), "FILEWRITEINI" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ), "FILEWRITEINI" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISCHAR( ctx, 4 ), "FILEWRITEINI" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "FILEWRITEINI" );

   x_fileWriteIniCall( ctx );
}

// Return function key name
// FKLabel( nFunctionKey ) --> cKeyLabel
X_FUNC( FKLABEL )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "FKLABEL" );

   int64_t key = x_parnint( ctx, 1 );
   char label[4];

   if( key >= 1 && key <= 40 )
   {
      snprintf( label, sizeof( label ), "F%d", ( int )key );
      x_retc( ctx, label );
   }
   else
      x_retc( ctx, "" );
}

// Return number of function keys as a constant
// FKMax( ) --> nFunctionKeys
X_FUNC( FKMAX )
{
   x_retni( ctx, 40 );
}

// Count the lines in a text file
// FLineCount( cFileName ) --> nLineCount
X_FUNC( FLINECOUNT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FLINECOUNT" );

   x_fsCountCall( ctx, 0 );
}

// Compose a file name from individual components
// FNameMerge( [cPath], [cFileName], [cExtension] ) --> cResult
X_FUNC( FNAMEMERGE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "FNAMEMERGE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "FNAMEMERGE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ), "FNAMEMERGE" );

   x_fsNameMergeCall( ctx );
}

// Split a file name into individual components
// FNameSplit( cString, [@cPath], [@cFileName], [@cExtension] ) --> NIL
X_FUNC( FNAMESPLIT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FNAMESPLIT" );

   x_fsFNameSplitCall( ctx );
}

// Open a binary file
// FOpen( cFile, [nMode] ) --> nHandle
X_FUNC( FOPEN )
{
   x_retnint( ctx, x_fsOpen( x_parc( ctx, 1 ), x_parnidef( ctx, 2, FO_READ | FO_COMPAT ) ) );
}

// Parse one line of delimited text into an array
// FParseLine( cTextLine, [cDelimiter] ) --> aTextFields
X_FUNC( FPARSELINE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FPARSELINE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( X_ISCHAR( ctx, 2 ) && x_parclen( ctx, 2 ) == 1 ), "FPARSELINE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parc( ctx, 2 )[0] != '"', "FPARSELINE" );

   x_fsParseLineCall( ctx );
}

// Read characters from a binary file into a buffer variable
// FRead( nHandle, @cBufferVar, nBytes ) --> nBytes
X_FUNC( FREAD )
{
   x_fsFReadCall( ctx );
}

// Extract the next line from a text file
// FReadLine( nFileHandle, @cLine, [caEndOfLine], [nLineLength] ) --> nReturn
X_FUNC( FREADLINE )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && X_ISBYREF( ctx, 2 ), "FREADLINE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISCHAR( ctx, 3 ) || X_ISARRAY( ctx, 3 ), "FREADLINE" );
   X_ARGCHECK_OPT( ctx, 3, !X_ISCHAR( ctx, 3 ) || x_parclen( ctx, 3 ) > 0, "FREADLINE" );
   X_ARGCHECK_OPT( ctx, 3, !X_ISARRAY( ctx, 3 ) || x_arrayLen( x_paritem( ctx, 3 ) ) > 0, "FREADLINE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || ( X_ISNUM( ctx, 4 ) && x_parnd( ctx, 4 ) >= 1 ), "FREADLINE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || x_parnd( ctx, 4 ) < 0x1p63, "FREADLINE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || x_parnd( ctx, 4 ) < ( double )SIZE_MAX, "FREADLINE" );

   x_fsReadLineCall( ctx );
}

// Read characters from a binary file
// FReadStr( nHandle, nBytes ) --> cString
X_FUNC( FREADSTR )
{
   x_fsFReadStrCall( ctx );
}

// Change the name of a file
// FRename( cOldFile, cNewFile ) --> nSuccess
X_FUNC( FRENAME )
{
   x_retni( ctx, IIF( x_fsRename( x_parc( ctx, 1 ), x_parc( ctx, 2 ) ), 0, F_ERROR ) );
}

// Set a binary file pointer to a new position
// FSeek( nHandle, nOffset, [nOrigin] ) --> nPosition
X_FUNC( FSEEK )
{
   x_retnint( ctx, x_fsSeek( x_parnint( ctx, 1 ), x_parnint( ctx, 2 ), x_parnidef( ctx, 3, FS_SET ) ) );
}

// Create and open a temporary file
// FTempCreate( [cTempDir], [cPrefix], [nFileAttr], [@cFileName] ) --> nFileHandle
X_FUNC( FTEMPCREATE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "FTEMPCREATE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "FTEMPCREATE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "FTEMPCREATE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISBYREF( ctx, 4 ), "FTEMPCREATE" );

   x_fsTempCreateCall( ctx );
}

// Count the words in a text file
// FWordCount( cFileName ) --> nWordCount
X_FUNC( FWORDCOUNT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "FWORDCOUNT" );

   x_fsCountCall( ctx, 2 );
}

// Write to an open binary file
// FWrite( nHandle, cBuffer, [nBytes] ) --> nBytesWritten
X_FUNC( FWRITE )
{
   x_fsFWriteCall( ctx );
}

// Return the background color of a color value
// GetClrBack( cColor ) --> cBackgroundColor
X_FUNC( GETCLRBACK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "GETCLRBACK" );

   const char *text = x_parc( ctx, 1 );
   const char *slash = strchr( text, '/' );

   x_retc( ctx, IIF( slash != NULL, slash + 1, "" ) );
}

// Return the foreground color of a color value
// GetClrFore( cColor ) --> cForegroundColor
X_FUNC( GETCLRFORE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "GETCLRFORE" );

   const char *text = x_parc( ctx, 1 );
   const char *slash = strchr( text, '/' );

   x_retclen( ctx, text, IIF( slash != NULL, ( size_t )( slash - text ), x_parclen( ctx, 1 ) ) );
}

// Extract a color value from a color string
// GetClrPair( cColorString, nPos ) --> cColorValue
X_FUNC( GETCLRPAIR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "GETCLRPAIR" );

   const char *text = x_parc( ctx, 1 );
   size_t start, length;

   if( x_colorPair( text, x_parclen( ctx, 1 ), x_parnint( ctx, 2 ), &start, &length ) )
      x_retclen( ctx, text + start, length );
   else
      x_retc( ctx, "" );
}

// Retrieve the contents of a DOS environment variable
// GetEnv( cEnvironmentVariable, [cDefault] ) --> cString
X_FUNC( GETENV )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "GETENV" );
   X_ARGCHECK_OPT( ctx, 2, X_ISCHAR( ctx, 2 ), "GETENV" );

   const char *value = getenv( x_parc( ctx, 1 ) );

   x_retc( ctx, IIF( value != NULL, value, x_parc( ctx, 2 ) ) );
}

// Return the length of a color value within a color string
// GetPairLen( cColorString, nPos ) --> nLength
X_FUNC( GETPAIRLEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "GETPAIRLEN" );

   size_t start, length;
   int found;

   found = x_colorPair( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnint( ctx, 2 ), &start, &length );
   x_retnint( ctx, IIF( found, ( int64_t )length, 0 ) );
}

// Return the absolute position of a color value in a color string
// GetPairPos( cColorString, nPos ) --> nAbsPos
X_FUNC( GETPAIRPOS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "GETPAIRPOS" );

   size_t start, length;
   int found;

   found = x_colorPair( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnint( ctx, 2 ), &start, &length );
   x_retnint( ctx, IIF( found, ( int64_t )start + 1, 0 ) );
}

// Draw a graphics primitive through the active GT driver
// GfxPrimitive( nType, [nTop], [nLeft], [nBottom], [nRight], [nColor] ) --> nResult
X_FUNC( GFXPRIMITIVE )
{
   X_GTCHECK( ctx, "GFXPRIMITIVE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "GFXPRIMITIVE" );
   for( int index = 2; index <= 6; ++index )
      X_ARGCHECK_OPT( ctx, index, X_ISNUM( ctx, index ), "GFXPRIMITIVE" );

   int top = x_parni( ctx, 2 );
   int left = x_parni( ctx, 3 );
   int bottom = x_parni( ctx, 4 );
   int right = x_parni( ctx, 5 );
   int color = x_parni( ctx, 6 );

   x_retni( ctx, x_gtGfxPrimitive( x_parni( ctx, 1 ), top, left, bottom, right, color ) );
}

// Draw UTF-8 text through the active GT graphics driver
// GfxText( nTop, nLeft, cText, nColor, nSize, nWidth ) --> NIL
X_FUNC( GFXTEXT )
{
   X_GTCHECK( ctx, "GFXTEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "GFXTEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "GFXTEXT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 3 ), "GFXTEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ), "GFXTEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 5 ), "GFXTEXT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 6 ), "GFXTEXT" );

   int top = x_parni( ctx, 1 );
   int left = x_parni( ctx, 2 );
   int color = x_parni( ctx, 4 );
   int size = x_parni( ctx, 5 );
   int width = x_parni( ctx, 6 );

   x_gtGfxText( top, left, x_parc( ctx, 3 ), color, size, width );
}

// Query or change an active GT driver property
// GtInfo( nSelector, [xValue], [xValue2] ) --> xResult
X_FUNC_ALIAS( GTINFO, XDEV_GTINFO )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "GTINFO" );

   X_GTCHECK( ctx, "GTINFO" );

   x_gtInfo( x_parni( ctx, 1 ), ( X_ITEM * )x_paritem( ctx, 2 ), ( X_ITEM * )x_paritem( ctx, 3 ), ctx->result );
}

// Return information about the active GT driver
// GtVersion( [nType] ) --> cVersion
X_FUNC( GTVERSION )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "GTVERSION" );

   x_retc( ctx, x_gtVersion( x_parnidef( ctx, 1, 0 ) ) );
}

// Remove a key/value pair from an associative array
// HaaDelAt( hArray, nPos ) --> NIL
X_FUNC( HAADELAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HAADELAT" );

   if( !x_hashDelAt( ( X_ITEM * )x_paritem( ctx, 1 ), ( size_t )x_parnint( ctx, 2 ) ) )
      ( void )x_errorRaise( ctx->result, 1187, x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) );
}

// Return the key of an associative array at an ordinal position
// HaaGetKeyAt( hArray, nPos ) --> xKey
X_FUNC( HAAGETKEYAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HAAGETKEYAT" );

   x_hashHGetKeyAt( ctx );
}

// Return the ordinal position of a key in an associative array
// HaaGetPos( hArray, xKey ) --> nPos
X_FUNC( HAAGETPOS )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_hashIsKey( x_paritem( ctx, 2 ) ), "HAAGETPOS" );

   x_retnint( ctx, ( int64_t )x_hashPos( x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) ) );
}

// Return the sort order of a key in an associative array; a hash keeps the order of adding, so it is nPos
// HaaGetRealPos( hArray, nPos ) --> nSortOrder
X_FUNC( HAAGETREALPOS )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HAAGETREALPOS" );

   size_t pos = ( size_t )x_parnint( ctx, 2 );

   x_retnint( ctx, ( int64_t )IIF( pos >= 1 && pos <= x_hashLen( x_paritem( ctx, 1 ) ), pos, 0 ) );
}

// Return the value of an associative array at an ordinal position
// HaaGetValueAt( hArray, nPos ) --> xValue
X_FUNC( HAAGETVALUEAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HAAGETVALUEAT" );

   x_hashHGetValueAt( ctx );
}

// Change the value of an associative array at an ordinal position
// HaaSetValueAt( hArray, nPos, xValue ) --> NIL
X_FUNC( HAASETVALUEAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HAASETVALUEAT" );

   x_hashHSetValueAt( ctx );
}

// Pre-allocate memory for a large hash; the hash grows by itself, so nothing is needed
// HAllocate( hHash, nCount ) --> NIL
X_FUNC( HALLOCATE )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HALLOCATE" );
}

// Create a new hash
// Hash( [xKey1, xValue1 [, xKeyN, xValueN]] ) --> hHash
X_FUNC( HASH )
{
   int count = x_pcount( ctx );
   int i;

   X_ARGCHECK( ctx, count % 2 == 0, "HASH" );
   for( i = 1; i < count; i += 2 )
      X_ARGCHECK( ctx, x_hashIsKey( x_paritem( ctx, i ) ), "HASH" );

   x_hashHash( ctx );
}

// Create an entire copy of a hash
// HClone( hHash ) --> hClone
X_FUNC( HCLONE )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HCLONE" );

   x_hashHClone( ctx );
}

// Copy key/value pairs from a hash into another hash; xMode is HASH_UNION (default), HASH_INTERSECT,
// HASH_DIFFERENCE, HASH_REMOVE from hash.ch or a block {| xKey, xValue, nPos | lCopy }
// HCopy( hSource, hTarget, [nStart], [nCount], [xMode] ) --> hTarget
X_FUNC( HCOPY )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISHASH( ctx, 2 ), "HCOPY" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ) || X_ISNIL( ctx, 3 ), "HCOPY" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ) || X_ISNIL( ctx, 4 ), "HCOPY" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNUM( ctx, 5 ) || X_ISBLOCK( ctx, 5 ) || X_ISNIL( ctx, 5 ), "HCOPY" );

   size_t start = ( size_t )IIF( X_ISNUM( ctx, 3 ), x_parnint( ctx, 3 ), 1 );
   int64_t count = IIF( X_ISNUM( ctx, 4 ), x_parnint( ctx, 4 ), -1 );
   int mode = IIF( X_ISNUM( ctx, 5 ), x_parni( ctx, 5 ), X_HASH_UNION );
   const X_ITEM *code = IIF( X_ISBLOCK( ctx, 5 ), x_paritem( ctx, 5 ), NULL );

   x_hashMerge( ctx, ( X_ITEM * )x_paritem( ctx, 2 ), x_paritem( ctx, 1 ), start, count, mode, code );
   x_itemReturn( ctx, x_paritem( ctx, 2 ) );
}

// Remove a key/value pair from the hash by its key
// HDel( hHash, xKey ) --> NIL
X_FUNC( HDEL )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_hashIsKey( x_paritem( ctx, 2 ) ), "HDEL" );

   x_hashDel( ( X_ITEM * )x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) );
}

// Remove a key/value pair from the hash by its ordinal position
// HDelAt( hHash, nPos ) --> NIL
X_FUNC( HDELAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HDELAT" );

   if( !x_hashDelAt( ( X_ITEM * )x_paritem( ctx, 1 ), ( size_t )x_parnint( ctx, 2 ) ) )
      ( void )x_errorRaise( ctx->result, 1187, x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) );
}

// Evaluate a code block with each hash element; the block gets the key, the value and the position
// HEval( hHash, bBlock, [nStart], [nCount] ) --> hHash
X_FUNC( HEVAL )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISBLOCK( ctx, 2 ), "HEVAL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ) || X_ISNIL( ctx, 3 ), "HEVAL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ) || X_ISNIL( ctx, 4 ), "HEVAL" );

   x_hashHEval( ctx );
}

// Convert a Hex string to a numeric value
// HexToNum( cHexString ) --> nNumber
X_FUNC( HEXTONUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "HEXTONUM" );

   x_hexToNum( ctx );
}

// Convert a Hex encoded character string to an ASCII string
// HexToStr( cHexString ) --> cASCIIstring
X_FUNC( HEXTOSTR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "HEXTOSTR" );

   size_t length = 0;
   char *result = x_hexDecode( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &length );

   x_retclen_buffer( ctx, result, length );
}

// Copy the same value into all key/value pairs
// HFill( Hash, xValue ) --> NIL
X_FUNC( HFILL )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_pcount( ctx ) >= 2, "HFILL" );

   size_t i;

   for( i = 1; i <= x_hashLen( x_paritem( ctx, 1 ) ); ++i )
      x_itemCopy( x_hashValueAt( x_paritem( ctx, 1 ), i ), x_paritem( ctx, 2 ) );
}

// Retrieve the value associated with a specified key
// HGet( hHash, xKey ) --> xValue
X_FUNC( HGET )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_hashIsKey( x_paritem( ctx, 2 ) ), "HGET" );

   x_hashHGet( ctx );
}

// Check if a hash is compatible with an associative array; a hash always keeps the order of adding
// HGetAACompatibility( hHash ) --> lIsAssocArray
X_FUNC( HGETAACOMPATIBILITY )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETAACOMPATIBILITY" );

   x_retl( ctx, 1 );
}

// Retrieve the AutoAdd attribute of a hash
// HGetAutoAdd( hHash ) --> lIsAutoAdd
X_FUNC( HGETAUTOADD )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETAUTOADD" );

   x_retl( ctx, ( x_hashFlags( x_paritem( ctx, 1 ) ) & X_HASH_AUTOADD ) != 0 );
}

// Retrieve the case sensitivity attribute of a hash
// HGetCaseMatch( hHash ) --> lIsCaseSensitive
X_FUNC( HGETCASEMATCH )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETCASEMATCH" );

   x_retl( ctx, ( x_hashFlags( x_paritem( ctx, 1 ) ) & X_HASH_CASEMATCH ) != 0 );
}

// Retrieve the key from a hash by its ordinal position
// HGetKeyAt( hHash, nPos ) --> xKey
X_FUNC( HGETKEYAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HGETKEYAT" );

   x_hashHGetKeyAt( ctx );
}

// Collect all keys from a hash in an array
// HGetKeys( hHash ) --> aKeys
X_FUNC( HGETKEYS )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETKEYS" );

   x_hashHGetList( ctx, 0 );
}

// Retrieve a key/value pair from a hash by its ordinal position
// HGetPairAt( hHash, nPos ) --> { xKey, xValue }
X_FUNC( HGETPAIRAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HGETPAIRAT" );

   x_hashHGetPairAt( ctx );
}

// Check if a hash is partitioned; a hash is never partitioned, it has one table of slots
// HGetPartition( hHash, [@nPageSize], [@nLevel] ) --> lIsPartitioned
X_FUNC( HGETPARTITION )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETPARTITION" );

   x_retl( ctx, 0 );
}

// Retrieve the ordinal position of a key in a hash
// HGetPos( hHash, xKey ) --> nPos
X_FUNC( HGETPOS )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_hashIsKey( x_paritem( ctx, 2 ) ), "HGETPOS" );

   x_retnint( ctx, ( int64_t )x_hashPos( x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) ) );
}

// Retrieve the sort order of all keys in an associative array; it is the order of adding: 1, 2, 3...
// HGetVaaPos( hArray ) --> aSortOrder
X_FUNC( HGETVAAPOS )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETVAAPOS" );

   x_hashHGetVaaPos( ctx );
}

// Retrieve the value from a hash by its ordinal position
// HGetValueAt( hHash, nPos ) --> xValue
X_FUNC( HGETVALUEAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HGETVALUEAT" );

   x_hashHGetValueAt( ctx );
}

// Collect all values from a hash in an array
// HGetValues( hHash ) --> aValues
X_FUNC( HGETVALUES )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HGETVALUES" );

   x_hashHGetList( ctx, 1 );
}

// Determine if a key is present in a hash
// HHasKey( hHash, xKey ) --> lExists
X_FUNC( HHASKEY )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_hashIsKey( x_paritem( ctx, 2 ) ), "HHASKEY" );

   x_retl( ctx, x_hashPos( x_paritem( ctx, 1 ), x_paritem( ctx, 2 ) ) != 0 );
}

// Merge the contents of an entire hash into another hash; xMode as in HCopy()
// HMerge( hTarget, hSource, [xMode] ) --> hTarget
X_FUNC( HMERGE )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISHASH( ctx, 2 ), "HMERGE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ) || X_ISBLOCK( ctx, 3 ) || X_ISNIL( ctx, 3 ), "HMERGE" );

   int mode = IIF( X_ISNUM( ctx, 3 ), x_parni( ctx, 3 ), X_HASH_UNION );
   const X_ITEM *code = IIF( X_ISBLOCK( ctx, 3 ), x_paritem( ctx, 3 ), NULL );

   x_hashMerge( ctx, ( X_ITEM * )x_paritem( ctx, 1 ), x_paritem( ctx, 2 ), 1, -1, mode, code );
   x_itemReturn( ctx, x_paritem( ctx, 1 ) );
}

// Search a value in a hash, compared as in AScan(); a block gets the key, the value and the position
// HScan( hHash, xValue, [nStart], [nCount], [lExact], [lASCII] ) --> nPos
X_FUNC( HSCAN )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HSCAN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ) || X_ISNIL( ctx, 3 ), "HSCAN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ) || X_ISNIL( ctx, 4 ), "HSCAN" );

   X_ITEM nil = X_ITEM_NIL_INIT;
   const X_ITEM *search = IIF( x_paritem( ctx, 2 ) != NULL, x_paritem( ctx, 2 ), &nil );
   size_t start = ( size_t )IIF( X_ISNUM( ctx, 3 ), x_parnint( ctx, 3 ), 1 );
   int64_t count = IIF( X_ISNUM( ctx, 4 ), x_parnint( ctx, 4 ), -1 );
   int exact = X_ISLOG( ctx, 5 ) && x_parl( ctx, 5 );

   x_retnint( ctx, ( int64_t )x_hashScan( ctx, x_paritem( ctx, 1 ), search, start, count, exact ) );
}

// Associate a value with a key in a hash
// HSet( hHash, xKey, xValue ) --> NIL
X_FUNC( HSET )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && x_hashIsKey( x_paritem( ctx, 2 ) ), "HSET" );

   x_hashAdd( ( X_ITEM * )x_paritem( ctx, 1 ), x_paritem( ctx, 2 ), x_paritem( ctx, 3 ) );
}

// Enable or disable associative array compatibility for an empty hash; a hash always keeps the order of
// adding, so it succeeds when it is turned on
// HSetAACompatibility( hHash, lToggle ) --> lSuccess
X_FUNC( HSETAACOMPATIBILITY )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISLOG( ctx, 2 ), "HSETAACOMPATIBILITY" );

   x_retl( ctx, x_parl( ctx, 2 ) );
}

// Change the AutoAdd attribute of a hash
// HSetAutoAdd( hHash, lOnOff ) --> hHash
X_FUNC( HSETAUTOADD )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISLOG( ctx, 2 ), "HSETAUTOADD" );

   x_hashSetFlags( ( X_ITEM * )x_paritem( ctx, 1 ), X_HASH_AUTOADD, x_parl( ctx, 2 ) );
   x_itemReturn( ctx, x_paritem( ctx, 1 ) );
}

// Change the case sensitivity attribute of a hash
// HSetCaseMatch( hHash, lOnOff ) --> hHash
X_FUNC( HSETCASEMATCH )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISLOG( ctx, 2 ), "HSETCASEMATCH" );

   x_hashSetFlags( ( X_ITEM * )x_paritem( ctx, 1 ), X_HASH_CASEMATCH, x_parl( ctx, 2 ) );
   x_itemReturn( ctx, x_paritem( ctx, 1 ) );
}

// Partition a linear hash for improved performance; the table of slots grows by itself, so nothing is needed
// HSetPartition( hHash, nPageSize, [nLevel] ) --> NIL
X_FUNC( HSETPARTITION )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ), "HSETPARTITION" );
}

// Change the value in a hash by its ordinal position
// HSetValueAt( hHash, nPos, xValue ) --> NIL
X_FUNC( HSETVALUEAT )
{
   X_ARGCHECK( ctx, X_ISHASH( ctx, 1 ) && X_ISNUM( ctx, 2 ), "HSETVALUEAT" );

   x_hashHSetValueAt( ctx );
}

// Convert a xDev numeric to a 16-bit binary integer
// I2Bin( nInteger ) --> cBinaryInteger
X_FUNC( I2BIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "I2BIN" );

   char buffer[2];

   uint16_t value = ( uint16_t )x_parni( ctx, 1 );

   buffer[0] = ( char )( value & 0xFF );
   buffer[1] = ( char )( ( value >> 8 ) & 0xFF );

   x_retclen( ctx, buffer, sizeof( buffer ) );
}

// Halt idle task processing for a number of seconds
// IdleSleep( nSeconds ) --> NIL
X_FUNC( IDLESLEEP )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "IDLESLEEP" );
   x_sysSleep( x_parnd( ctx, 1 ) );
}

// Extract a character from the keyboard buffer or a mouse event
// Inkey( [nSeconds], [nEventMask] ) --> nInkeyCode
X_FUNC( INKEY )
{
   X_GTCHECK( ctx, "INKEY" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNUM( ctx, 1 ) || X_ISNIL( ctx, 1 ), "INKEY" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNUM( ctx, 2 ), "INKEY" );

   int argc = x_pcount( ctx );
   int bWait = argc == 1 || ( argc > 1 && X_ISNUM( ctx, 1 ) );

   x_retni( ctx, x_inkey( bWait, x_parnd( ctx, 1 ), IIF( argc > 1, x_parni( ctx, 2 ), INKEY_ALL ) ) );
}

// Convert a numeric value to an integer
// Int( nExp ) --> nInteger
X_FUNC( INT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "INT" );

   x_mathInt( ctx );
}

// Convert "Yes" in a national language to a logical value
// IsAffirm( cChar ) --> lIsYes
X_FUNC( ISAFFIRM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISAFFIRM" );

   x_sysNationAnswer( ctx, 0 );
}

// Check if the first character of a string is alpha-numeric
// IsAlNum( cString ) --> lIsAlphaNumeric
X_FUNC( ISALNUM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISALNUM" );

   x_retl( ctx, x_utf8IsAlnum( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Determine if the leftmost character in a string is alphabetic
// IsAlpha( cString ) --> lBoolean
X_FUNC( ISALPHA )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISALPHA" );

   x_retl( ctx, x_utf8IsAlpha( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Test if the value returned by an expression is an array
// IsArray( expression ) --> lIsArray
X_FUNC( ISARRAY )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_ARRAY( item ) && !X_IS_OBJECT( item ) );
}

// Check if the first character of a string is a 7-bit ASCII character
// IsAscii( cString ) --> lIs7BitChar
X_FUNC( ISASCII )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISASCII" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && ( unsigned char )x_parc( ctx, 1 )[0] < 128 );
}

// Test if the value returned by an expression is a Code block
// IsBlock( expression ) --> lIsCodeblock
X_FUNC( ISBLOCK )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_BLOCK( item ) );
}

// Test if the value returned by an expression is a character string
// IsCharacter( expression ) --> lIsCharacter
X_FUNC( ISCHARACTER )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_STRING( item ) );
}

// Check if the first character of a string is a control character
// IsCntrl( cString ) --> lIsCtrlChar
X_FUNC( ISCNTRL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISCNTRL" );

   unsigned char c = IIF( x_parclen( ctx, 1 ) > 0, ( unsigned char )x_parc( ctx, 1 )[0], 0 );

   x_retl( ctx, ( c >= 1 && c <= 31 ) || c == 127 );
}

// Determine if the current computer has color capability
// IsColor( ) --> lBoolean
X_FUNC( ISCOLOR )
{
   X_GTCHECK( ctx, "ISCOLOR" );

   x_retl( ctx, x_gtIsColor() );
}

// Test if the value returned by an expression is a Date
// IsDate( expression ) --> lIsDate
X_FUNC( ISDATE )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_DATE( item ) );
}

// Check if the default color is set
// IsDefColor( ) --> lIsDefaultColor
X_FUNC( ISDEFCOLOR )
{
   X_GTCHECK( ctx, "ISDEFCOLOR" );

   unsigned char colors[X_CLRSTR_LEN + 1];

   x_gtGetColorStr( colors );
   x_retl( ctx, strcmp( ( const char * )colors, "W/N,N/W,N/N,N/N,N/W" ) == 0 );
}

// Determine if the leftmost character in a string is a digit
// IsDigit( cString ) --> lBoolean
X_FUNC( ISDIGIT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISDIGIT" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && isdigit( ( unsigned char )x_parc( ctx, 1 )[0] ) );
}

// Check if a character string contains the name of an existing directory
// IsDir( cDirSpec ) --> lIsDirectory
X_FUNC( ISDIR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISDIR" );

   x_fsIsDirectoryCall( ctx );
}

// Check if a character string contains the name of an existing directory
// IsDirectory( cDirName ) --> lIsDirectory
X_FUNC( ISDIRECTORY )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISDIRECTORY" );

   x_fsIsDirectoryCall( ctx );
}

// Check whether a drive letter is a drive of the system; .F. on Linux, which has no drives
// IsDisk( cDrive ) --> lDriveExists
X_FUNC( ISDISK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISDISK" );

   x_fsIsDiskCall( ctx );
}

// Check if the first character of a string is a 7-bit graphical ASCII character
// IsGraph( cString ) --> lIs7BitGraphicalChar
X_FUNC( ISGRAPH )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISGRAPH" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && isgraph( ( unsigned char )x_parc( ctx, 1 )[0] ) );
}

// Test if the value returned by an expression is a Hash
// IsHash( expression ) --> lIsHash
X_FUNC( ISHASH )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_HASH( item ) );
}

// Test if the value returned by an expression is a logical value
// IsLogical( expression ) --> lIsLogical
X_FUNC( ISLOGICAL )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_LOGICAL( item ) );
}

// Determine if the leftmost character is a lowercase letter
// IsLower( cString ) --> lBoolean
X_FUNC( ISLOWER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISLOWER" );

   x_retl( ctx, x_utf8IsLower( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Test if the value returned by an expression is a Memo value
// IsMemo( expression ) --> lIsMemo
X_FUNC( ISMEMO )
{
   x_retl( ctx, 0 );
}

// Convert "No" in a national language to a logical value
// IsNegative( cChar ) --> lIsNo
X_FUNC( ISNEGATIVE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISNEGATIVE" );

   x_sysNationAnswer( ctx, 1 );
}

// Test if the value returned by an expression is NIL
// IsNIL( expression ) --> lIsNIL
X_FUNC( ISNIL )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item == NULL || X_IS_NIL( item ) );
}

// Test if the value returned by an expression is a numeric value
// IsNumber( expression ) --> lIsNumber
X_FUNC( ISNUMBER )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_NUMERIC( item ) );
}

// Test if the value returned by an expression is an object
// IsObject( expression ) --> lIsObject
X_FUNC( ISOBJECT )
{
   const X_ITEM *item = x_paritem( ctx, 1 );

   x_retl( ctx, item != NULL && X_IS_OBJECT( item ) );
}

// Check if the first character of a string is a printable 7-bit ASCII character
// IsPrint( cString ) --> lIs7BitPrintableChar
X_FUNC( ISPRINT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISPRINT" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && isprint( ( unsigned char )x_parc( ctx, 1 )[0] ) );
}

// Determine whether LPT1, or the given printer port, is ready
// IsPrinter( [cPort] ) --> lReady
X_FUNC( ISPRINTER )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "ISPRINTER" );

   x_retl( ctx, x_sysPrinterReady( IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), NULL ) ) );
}

// Check if the first character of a string is a punctuation character
// IsPunct( cString ) --> lIsPunctuationChar
X_FUNC( ISPUNCT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISPUNCT" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && ispunct( ( unsigned char )x_parc( ctx, 1 )[0] ) );
}

// Check if the first character of a string is a white-space character
// IsSpace( cString ) --> lIsWhiteSpaceChar
X_FUNC( ISSPACE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISSPACE" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && isspace( ( unsigned char )x_parc( ctx, 1 )[0] ) );
}

// Determine if the leftmost character in a string is uppercase
// IsUpper( cString ) --> lBoolean
X_FUNC( ISUPPER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISUPPER" );

   x_retl( ctx, x_utf8IsUpper( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Check if the first character of a string is a hexadecimal digit
// IsXDigit( cString ) --> lIsHexDigit
X_FUNC( ISXDIGIT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ISXDIGIT" );

   x_retl( ctx, x_parclen( ctx, 1 ) > 0 && isxdigit( ( unsigned char )x_parc( ctx, 1 )[0] ) );
}

// Stuff a string into the keyboard buffer, clearing any pending keystrokes
// hidden runtime target of the KEYBOARD <cString> command
// Keyboard( cString )
X_FUNC( KEYBOARD )
{
   X_GTCHECK( ctx, "KEYBOARD" );

   x_inkeyReset();
   if( X_ISCHAR( ctx, 1 ) )
      x_inkeySetText( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), 0 );
}

// Return the character of a key code as a UTF-8 string, "" when the key is not a character
// KeyChar( nKey ) --> cChar
X_FUNC( KEYCHAR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "KEYCHAR" );

   char text[4];

   x_retclen( ctx, text, x_inkeyKeyText( x_parni( ctx, 1 ), text ) );
}

// Return the KF_* flags of Shift, Ctrl, Alt and keypad of an extended key code, 0 for a classic code
// KeyMod( nKey ) --> nFlags
X_FUNC( KEYMOD )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "KEYMOD" );

   int key = x_parni( ctx, 1 );

   x_retni( ctx, IIF( X_INKEY_ISEXT( key ) && !X_INKEY_ISMOUSEPOS( key ), X_INKEY_FLAGS( key ), 0 ) );
}

// Put key codes or the characters of a string at the end of the keyboard buffer
// KeyPut( nInkeyCode | cText | aKeys ) --> NIL
X_FUNC( KEYPUT )
{
   X_GTCHECK( ctx, "KEYPUT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) || X_ISCHAR( ctx, 1 ) || X_ISARRAY( ctx, 1 ), "KEYPUT" );

   x_screenKeyPut( ctx );
}

// Convert an extended key code to the classic code of inkey.ch; a classic code is returned unchanged
// KeyStd( nKey ) --> nKey
X_FUNC( KEYSTD )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "KEYSTD" );

   x_retni( ctx, x_inkeyKeyStd( x_parni( ctx, 1 ) ) );
}

// Convert a xDev numeric value to a 32-bit binary integer
// L2Bin( nExp ) --> cBinaryInteger
X_FUNC( L2BIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "L2BIN" );

   char buffer[4];
   size_t i;

   uint32_t value = ( uint32_t )x_parnint( ctx, 1 );

   for( i = 0; i < 4; ++i )
      buffer[i] = ( char )( ( value >> ( i * 8 ) ) & 0xFF );

   x_retclen( ctx, buffer, sizeof( buffer ) );
}

// Return INKEY( ) value of last key extracted from the keyboard
// LastKey( ) --> nInkeyCode
X_FUNC( LASTKEY )
{
   x_retni( ctx, x_inkeyLast( INKEY_ALLEVENTS ) );
}

// Extract substring beginning with first character in a string
// Left( cString, nCount ) --> cSubString
X_FUNC( LEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "LEFT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "LEFT" );

   x_textLeft( ctx );
}

// Return the length of a string or number of array elements
// Len( cString | aTarget ) --> nCount
X_FUNC( LEN )
{
   x_textLen( ctx );
}

// Return the number of characters a numeric value needs for display
// LenNum( nNumber ) --> nLength
X_FUNC( LENNUM )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "LENNUM" );

   x_retni( ctx, x_mathDisplayLength( x_paritem( ctx, 1 ) ) );
}

// Calculate the natural logarithm of a numeric value
// Log( nExp ) --> nNaturalLog
X_FUNC( LOG )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "LOG" );

   x_retnd( ctx, log( x_parnd( ctx, 1 ) ) );
}

// Convert uppercase characters to lowercase
// Lower( cString ) --> cLowerString
X_FUNC( LOWER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "LOWER" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   char *result = ( char * )x_xgrab( length + 1 );

   length = x_utf8Case( result, text, length, 0 );
   result[length] = '\0';

   x_retclen_buffer( ctx, result, length );
}

// Remove leading spaces from a character string
// LTrim( cString ) --> cTrimString
X_FUNC( LTRIM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "LTRIM" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );

   while( length > 0 && *text == ' ' )
   {
      ++text;
      --length;
   }

   x_retclen( ctx, text, length );
}

// Create a new directory
// MakeDir( cDirectory ) --> nOSError
X_FUNC( MAKEDIR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MAKEDIR" );

   x_retni( ctx, IIF( x_fsDirMake( x_parc( ctx, 1 ) ), 0, x_fsError() ) );
}

// Return the larger of two numeric or date values
// Max( nExp1, nExp2 ) --> nLarger
X_FUNC( MAX )
{
   X_ARGCHECK( ctx, ( X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) ) || ( X_ISDATE( ctx, 1 ) && X_ISDATE( ctx, 2 ) ), "MAX" );

   x_mathMax( ctx );
}

// Determine the maximum visible screen column
// MaxCol( ) --> nColumn
X_FUNC( MAXCOL )
{
   X_GTCHECK( ctx, "MAXCOL" );

   x_retni( ctx, x_gtMaxCol() );
}

// Determine the maximum visible screen row
// MaxRow( ) --> nRow
X_FUNC( MAXROW )
{
   X_GTCHECK( ctx, "MAXROW" );

   x_retni( ctx, x_gtMaxRow() );
}

// Determine the mouse cursor's screen column position
// MCol( ) --> nCurrentMouseColumn
X_FUNC( MCOL )
{
   X_GTCHECK( ctx, "MCOL" );

   x_retni( ctx, x_mouseCol() );
}

// Calculate a message digest for a stream of data using the MD5 algorithm
// MD5( cString ) --> cMD5
X_FUNC( MD5 )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MD5" );

   X_MD5 md5;
   char hex[33];

   x_md5Init( &md5 );
   x_md5Update( &md5, x_parc( ctx, 1 ), x_parclen( ctx, 1 ) );
   x_md5Final( &md5, hex );
   x_retclen( ctx, hex, 32 );
}

// Calculate a message digest for a file using the MD5 algorithm
// MD5File( cFileName ) --> cMD5
X_FUNC( MD5FILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MD5FILE" );

   x_fsMD5FileCall( ctx );
}

// Determine the double-click speed threshold of the mouse
// MDblClk( [nNewSpeed] ) --> nSpeed
X_FUNC( MDBLCLK )
{
   X_GTCHECK( ctx, "MDBLCLK" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "MDBLCLK" );

   int previous = x_mouseGetDoubleClickSpeed();

   if( X_ISNUM( ctx, 1 ) )
      x_mouseSetDoubleClickSpeed( x_parni( ctx, 1 ) );

   x_retni( ctx, previous );
}

// Extract a line of text from a character string or memo field
// MemoLine( cString, [nLineLength], [nLineNumber], [nTabSize], [lWrap] ) --> cLine
X_FUNC( MEMOLINE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MEMOLINE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "MEMOLINE" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "MEMOLINE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "MEMOLINE" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "MEMOLINE" );

   x_textMemoLine( ctx );
}

// Return the contents of a disk file as a character string
// MemoRead( cFile, [lKeepEof] ) --> cString
X_FUNC( MEMOREAD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MEMOREAD" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "MEMOREAD" );

   x_fsMemoReadCall( ctx );
}

// Determine the amount of available free pool memory
// Memory( nExp ) --> nKbytes
X_FUNC( MEMORY )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MEMORY" );

   /* xDev has no fixed pool: character values (0), the largest block (1) and RUN (2) can use
      the free physical memory */
   int pool = x_parni( ctx, 1 );

   x_retnint( ctx, IIF( pool >= 0 && pool <= 2, ( int64_t )( x_sysMemoryAvail() / 1024 ), 0 ) );
}

// Replace carriage return/linefeeds in character strings
// MemoTran( cString, [cReplaceCRLF] ) --> cNewString
X_FUNC( MEMOTRAN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MEMOTRAN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ), "MEMOTRAN" );

   x_textMemoTran( ctx );
}

// Write a character string or memo field to a disk file
// MemoWrit( cFile, cString, [lAddEof := .T.] ) --> lSuccess
X_FUNC( MEMOWRIT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MEMOWRIT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "MEMOWRIT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "MEMOWRIT" );

   x_fsMemoWritCall( ctx );
}

// Return the current UTC time as a Julian timestamp in milliseconds
// MilliSeconds( ) --> nMilliSeconds
X_FUNC( MILLISECONDS )
{
   x_retnint( ctx, x_dateMilliSeconds() );
}

// Return the smaller of two numeric or date values
// Min( nExp1, nExp2 ) --> nSmaller
X_FUNC( MIN )
{
   X_ARGCHECK( ctx, ( X_ISNUM( ctx, 1 ) && X_ISNUM( ctx, 2 ) ) || ( X_ISDATE( ctx, 1 ) && X_ISDATE( ctx, 2 ) ), "MIN" );

   x_mathMin( ctx );
}

// Count the number of lines in a character string or memo field
// MLCount( cString, [nLineLength], [nTabSize], [lWrap] ) --> nLines
X_FUNC( MLCOUNT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MLCOUNT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "MLCOUNT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "MLCOUNT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISLOG( ctx, 4 ), "MLCOUNT" );

   x_textMLCount( ctx );
}

// Return position of a string based on line and column position
// MLCToPos( cText, nWidth, nLine, nCol, [nTabSize], [lWrap] ) --> nPosition
X_FUNC( MLCTOPOS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MLCTOPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "MLCTOPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "MLCTOPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ), "MLCTOPOS" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "MLCTOPOS" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISLOG( ctx, 6 ), "MLCTOPOS" );

   x_textMLCToPos( ctx );
}

// Determine the press status of the left mouse button
// MLeftDown( ) --> lIsPressed
X_FUNC( MLEFTDOWN )
{
   X_GTCHECK( ctx, "MLEFTDOWN" );

   x_retl( ctx, x_mouseButtonState( 0 ) );
}

// Determine the position of a line in a string or memo field
// MLPos( cString, nLineLength, nLine, [nTabSize], [lWrap] ) --> nPosition
X_FUNC( MLPOS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MLPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "MLPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "MLPOS" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "MLPOS" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "MLPOS" );

   x_textMLPos( ctx );
}

// Return the dBASE III PLUS modulus of two numbers
// Mod( nDividend, nDivisor ) --> nRemainder
X_FUNC( MOD )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MOD" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "MOD" );

   x_mathMod( ctx );
}

// Call a public function of a module loaded by ModuleLoad()
// ModuleCall( nHandle, cFunction, [xArg1, ...] ) --> xResult
X_FUNC( MODULECALL )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MODULECALL" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "MODULECALL" );

   x_moduleCall( ctx );
}

// Load a DLL module built by xdev --shared and run its INIT procedures
// ModuleLoad( cFile ) --> nHandle
X_FUNC( MODULELOAD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MODULELOAD" );

   x_moduleLoad( ctx );
}

// Run the EXIT procedures of a module loaded by ModuleLoad() and free it
// ModuleUnload( nHandle ) --> lUnloaded
X_FUNC( MODULEUNLOAD )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MODULEUNLOAD" );

   x_moduleUnload( ctx );
}

// Convert a date value to the number of the month
// Month( dDate ) --> nMonth
X_FUNC( MONTH )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "MONTH" );

   int year, month, day;

   long julian = x_pardl( ctx, 1 );

   if( julian == 0 )
   {
      x_retni( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retni( ctx, month );
}

// Return line/ column position of a string based on a position
// MPosToLC( cText, nWidth, nPos, [nTabSize], [lWrap] ) --> aLineColumn
X_FUNC( MPOSTOLC )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "MPOSTOLC" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "MPOSTOLC" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "MPOSTOLC" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "MPOSTOLC" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "MPOSTOLC" );

   x_textMPosToLC( ctx );
}

// Determine if a mouse is present
// MPresent( ) --> lIsPresent
X_FUNC( MPRESENT )
{
   X_GTCHECK( ctx, "MPRESENT" );

   x_retl( ctx, x_mouseIsPresent() );
}

// Determine the status of the right mouse button
// MRightDown( ) --> lIsPressed
X_FUNC( MRIGHTDOWN )
{
   X_GTCHECK( ctx, "MRIGHTDOWN" );

   x_retl( ctx, x_mouseButtonState( 1 ) );
}

// Determine a mouse cursor's screen row position
// MRow( ) --> nCurrentMouseRow
X_FUNC( MROW )
{
   X_GTCHECK( ctx, "MROW" );

   x_retni( ctx, x_mouseRow() );
}

// Determine a mouse's visibility
// MSetCursor( [lVisible] ) --> lIsVisible
X_FUNC( MSETCURSOR )
{
   static int visible = 1;

   X_GTCHECK( ctx, "MSETCURSOR" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "MSETCURSOR" );

   x_retl( ctx, visible );
   if( X_ISLOG( ctx, 1 ) )
   {
      visible = x_parl( ctx, 1 );
      x_mouseSetCursor( visible );
   }
}

// Set a new position for the mouse cursor
// MSetPos( nRow, nCol ) --> NIL
X_FUNC( MSETPOS )
{
   X_GTCHECK( ctx, "MSETPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "MSETPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "MSETPOS" );

   x_mouseSetPos( x_parni( ctx, 1 ), x_parni( ctx, 2 ) );
}

// Return a message of the national language by its number from 1 to 13
// NationMsg( nMessageID ) --> cMessage
X_FUNC( NATIONMSG )
{
   x_sysNationMsg( ctx );
}

// Return the current workstation identification
// NetName( ) --> cWorkstationName
X_FUNC( NETNAME )
{
   char *name = x_sysNetName();

   x_retc( ctx, name );
   x_xfree( name );
}

// Read the pending key in the keyboard buffer
// NextKey( ) --> nInkeyCode
X_FUNC( NEXTKEY )
{
   X_GTCHECK( ctx, "NEXTKEY" );

   x_retni( ctx, x_inkeyNext( INKEY_ALL ) );
}

// Toggle snow suppression
// NoSnow( lToggle ) --> NIL
X_FUNC( NOSNOW )
{
   X_ARGCHECK( ctx, X_ISLOG( ctx, 1 ), "NOSNOW" );

   x_gtSetSnowFlag( x_parl( ctx, 1 ) );
   x_ret( ctx );
}

// Return the number of mouse buttons
// NumButtons( ) --> nButtonCount
X_FUNC( NUMBUTTONS )
{
   X_GTCHECK( ctx, "NUMBUTTONS" );

   x_retni( ctx, x_mouseCountButton() );
}

// Mirror bits of a numeric integer value; -1 for an invalid argument
// NumMirrX( nMaxBits, nInteger | cHex ) --> nInteger
X_FUNC( NUMMIRRX )
{
   x_numMirror( ctx, 2, IIF( X_ISNUM( ctx, 1 ), x_parni( ctx, 1 ), 0 ), UINT32_MAX );
}

// Convert a numeric value or a pointer to a Hex string
// NumToHex( nNum | pPointer, [nLen] ) --> cHexString
X_FUNC( NUMTOHEX )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) || X_ISPOINTER( ctx, 1 ), "NUMTOHEX" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNUM( ctx, 2 ) || X_ISNIL( ctx, 2 ), "NUMTOHEX" );

   uint64_t value;
   size_t length = 0;
   char *result;

   if( X_ISPOINTER( ctx, 1 ) )
      value = ( uint64_t )( uintptr_t )x_parptr( ctx, 1 );
   else
      value = ( uint64_t )x_parnint( ctx, 1 );

   result = x_numToHex( value, x_parnidef( ctx, 2, 0 ), &length );
   x_retclen_buffer( ctx, result, length );
}

// Count the occurrences of a substring in a character string, also those that overlap
// Occurs( cSubStr, cString ) --> nCount
X_FUNC( OCCURS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "OCCURS" );

   x_textOccurs( ctx );
}

// Return the operating system name
// OS( ) --> cOsName
X_FUNC( OS )
{
   x_retc( ctx, X_VER_PLATFORM );
}

// Return the operating specific drive separator character
// OsDriveSeparator( ) --> cDriveSeparator
X_FUNC( OSDRIVESEPARATOR )
{
   x_retc( ctx, X_OS_DRIVE_SEPARATOR );
}

// Return the mask that matches all files of the operating system
// OsFileMask( ) --> cMask
X_FUNC( OSFILEMASK )
{
   x_retc( ctx, "*" );
}

// Return the end-of-line character(s) to use with the current operating system
// OsNewLine( ) --> cEndOfLine
X_FUNC( OSNEWLINE )
{
   x_retc( ctx, x_eol() );
}

// Return the operating specific characters for paths
// OsPathDelimiters( ) --> cDelimiters
X_FUNC( OSPATHDELIMITERS )
{
   x_retc( ctx, X_OS_PATH_DELIMITERS );
}

// Return the operating specific separator character for a path list
// OsPathListSeparator( ) --> cSeparator
X_FUNC( OSPATHLISTSEPARATOR )
{
   x_retc( ctx, X_OS_PATH_LIST_SEPARATOR );
}

// Return the operating specific separator character for a path
// OsPathSeparator( ) --> cDelimiter
X_FUNC( OSPATHSEPARATOR )
{
   const char separator = X_OS_PATH_SEPARATOR;

   x_retclen( ctx, &separator, 1 );
}

// Write a list of values to the standard error device
// OutErr( exp list ) --> NIL
X_FUNC( OUTERR )
{
   x_consoleOut( ctx, 0, 2 );
   x_ret( ctx );
}

// Write a list of values to the standard output device
// OutStd( exp list ) --> NIL
X_FUNC( OUTSTD )
{
   x_consoleOut( ctx, 0, 1 );
   x_ret( ctx );
}

// Pad character, date, and numeric values with a fill character on the right, like PadR()
// Pad( exp, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( PAD )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "PAD" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "PAD" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "PAD" );

   int64_t width = x_parnint( ctx, 2 );

   /* Pad() is PadR(); nLength counts characters and the fill character may be any UTF-8 character */
   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 0, 1, "PAD" );
}

// PadC character, date, and numeric values with a fill character
// PadC( exp, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( PADC )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "PADC" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "PADC" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "PADC" );

   int64_t width = x_parnint( ctx, 2 );

   /* nLength counts characters; the fill character may be any UTF-8 character */
   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 1, 1, "PADC" );
}

// PadL character, date, and numeric values with a fill character
// PadL( exp, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( PADL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "PADL" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "PADL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "PADL" );

   int64_t width = x_parnint( ctx, 2 );

   /* nLength counts characters; the fill character may be any UTF-8 character */
   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 1, 0, "PADL" );
}

// PadR character, date, and numeric values with a fill character
// PadR( exp, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( PADR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "PADR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "PADR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "PADR" );

   int64_t width = x_parnint( ctx, 2 );

   /* nLength counts characters; the fill character may be any UTF-8 character */
   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 0, 1, "PADR" );
}

// Return the current column position of the printhead
// PCol( ) --> nColumn
X_FUNC( PCOL )
{
   x_retni( ctx, x_prnCol );
}

// Return the line of the call that a function in the call stack makes; 0 is the current function
// ProcLine( [nLevel] ) --> nLine
X_FUNC( PROCLINE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "PROCLINE" );

   x_procLine( ctx );
}

// Return the name of a function in the call stack; 0 is the current function
// ProcName( [nLevel] ) --> cName
X_FUNC( PROCNAME )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "PROCNAME" );

   x_procName( ctx );
}

// Return the current row position of the printhead
// PRow( ) --> nRow
X_FUNC( PROW )
{
   x_retni( ctx, x_prnRow );
}

// Return the operating specific separator character for a path, a short name of OsPathSeparator()
// PS( ) --> cDelimiter
X_FUNC( PS )
{
   const char separator = X_OS_PATH_SEPARATOR;

   x_retclen( ctx, &separator, 1 );
}

// Display a list of expressions to the console
// QOut( [exp list] ) --> NIL
X_FUNC( QOUT )
{
   x_consoleOut( ctx, 1, 0 );
   x_ret( ctx );
}

// Display a list of expressions to the console
// QQOut( [exp list] ) --> NIL
X_FUNC( QQOUT )
{
   x_consoleOut( ctx, 0, 0 );
   x_ret( ctx );
}

// Terminate the program and run EXIT procedures, target of QUIT and CANCEL
// Quit( ) --> NIL
X_FUNC( QUIT )
{
   x_quitRaise();
}

// Generate a random integer number between two boundaries
// RandomInt( [nMaxLimit] ) --> nRandomInteger or RandomInt( nMinLimit, nMaxLimit ) --> nRandomInteger
X_FUNC( RANDOMINT )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNUM( ctx, 1 ), "RANDOMINT" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNUM( ctx, 2 ), "RANDOMINT" );

   x_mathRandomInt( ctx );
}

// Set the seed for generating random numbers
// RandomSeed( [nSeed] ) --> NIL
X_FUNC( RANDOMSEED )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNUM( ctx, 1 ), "RANDOMSEED" );

   if( X_ISNUM( ctx, 1 ) )
      x_randomSeed( ( uint64_t )x_parnint( ctx, 1 ) );
   else
      x_randomSeedTime();

   x_ret( ctx );
}

// Search a value in an array beginning with the last element
// RAScan( aArray, xbSearch, [nStart], [nCount], [lExact], [lASCII] ) --> nElement
X_FUNC( RASCAN )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ) && x_pcount( ctx ) >= 2, "RASCAN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "RASCAN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "RASCAN" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "RASCAN" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISLOG( ctx, 6 ), "RASCAN" );

   x_arrayReverseScanCall( ctx );
}

// Return the position of the last occurrence of a substring
// RAt( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
X_FUNC( RAT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "RAT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "RAT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "RAT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ), "RAT" );

   x_textRAt( ctx );
}

// Scan a formatted character string or memo field for text lines
// ReadLine( cText, [cDelim | aDelim], nLineLen, [nTabWidth], lWrap, [nStartOffset], @lFound, @lEOF, @nEndOffSet, @nEndOfLine ) --> NIL
X_FUNC( READLINE )
{
   int i, whole;

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "READLINE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISCHAR( ctx, 2 ) || X_ISARRAY( ctx, 2 ), "READLINE" );
   X_ARGCHECK_OPT( ctx, 2, !X_ISCHAR( ctx, 2 ) || x_parclen( ctx, 2 ) > 0, "READLINE" );
   X_ARGCHECK_OPT( ctx, 2, !X_ISARRAY( ctx, 2 ) || x_arrayLen( x_paritem( ctx, 2 ) ) > 0, "READLINE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && x_parnd( ctx, 3 ) >= 1 && x_parnd( ctx, 3 ) < 0x1p63, "READLINE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || ( X_ISNUM( ctx, 4 ) && x_parnd( ctx, 4 ) >= 1 ), "READLINE" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || x_parnd( ctx, 4 ) < 0x1p63, "READLINE" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISLOG( ctx, 5 ), "READLINE" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISNUM( ctx, 6 ), "READLINE" );

   whole = X_ISNIL( ctx, 6 ) || !X_IS_DOUBLE( x_paritem( ctx, 6 ) );
   X_ARGCHECK_OPT( ctx, 6, whole || x_parnd( ctx, 6 ) >= -0x1p63, "READLINE" );
   X_ARGCHECK_OPT( ctx, 6, whole || x_parnd( ctx, 6 ) < 0x1p63, "READLINE" );
   for( i = 7; i <= 10; ++i )
      X_ARGCHECK( ctx, X_ISBYREF( ctx, i ), "READLINE" );

   x_textReadLineCall( ctx );
}

// Rename a file and handle errors
// RenameFile( cOldFile, cNewFile ) --> nErrorCode
X_FUNC( RENAMEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "RENAMEFILE" );

   x_fsRenameFileCall( ctx );
}

// Return a string repeated a specified number of times
// Replicate( cString, nCount ) --> cRepeatedString
X_FUNC( REPLICATE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "REPLICATE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "REPLICATE" );

   x_textReplicate( ctx );
}

// Display a saved screen region to a specified location
// RestScreen( [nTop], [nLeft], [nBottom], [nRight], cScreen ) --> NIL
X_FUNC( RESTSCREEN )
{
   X_GTCHECK( ctx, "RESTSCREEN" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "RESTSCREEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "RESTSCREEN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "RESTSCREEN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "RESTSCREEN" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 5 ), "RESTSCREEN" );

   x_screenRestScreen( ctx );
}

// Return a substring beginning with the rightmost character
// Right( cString, nCount ) --> cSubString
X_FUNC( RIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "RIGHT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "RIGHT" );

   x_textRight( ctx );
}

// Return a numeric value rounded to a specified number of digits
// Round( nNumber, nDecimals ) --> nRounded
X_FUNC( ROUND )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "ROUND" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "ROUND" );

   x_mathRound( ctx );
}

// Return the screen row position of the cursor
// Row( ) --> nRow
X_FUNC( ROW )
{
   X_GTCHECK( ctx, "ROW" );

   unsigned short row = 0, col = 0;

   x_gtGetPos( &row, &col );
   x_retni( ctx, row );
}

// Remove trailing spaces from a character string
// RTrim( cString ) --> cTrimString
X_FUNC( RTRIM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "RTRIM" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_strRTrimLen( text, x_parclen( ctx, 1 ), 0 );

   x_retclen( ctx, text, length );
}

// Execute an operating system command, target of the RUN command
// Run( cCommand ) --> NIL
X_FUNC( RUN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "RUN" );

   x_sysRun( ctx );
}

// Execute an operating system command and capture its standard output and error output
// RunCapture( cCommand, [@nExitCode] ) --> cOutput
X_FUNC( RUNCAPTURE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "RUNCAPTURE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "RUNCAPTURE" );

   x_sysRunCapture( ctx );
}

// Save a screen region for later display
// SaveScreen( [nTop], [nLeft], [nBottom], [nRight] ) --> cScreen
X_FUNC( SAVESCREEN )
{
   X_GTCHECK( ctx, "SAVESCREEN" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "SAVESCREEN" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SAVESCREEN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "SAVESCREEN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "SAVESCREEN" );

   x_screenSaveScreen( ctx );
}

// Display a value at a screen position, optionally formatted by a picture and in a color
// Say( nRow, nCol, exp, [cPicture], [cColorString] ) --> NIL
X_FUNC( SAY )
{
   X_GTCHECK( ctx, "SAY" );

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SAY" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "SAY" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 3 ) || X_ISNUM( ctx, 3 ) || X_ISDATE( ctx, 3 ) || X_ISLOG( ctx, 3 ), "SAY" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISCHAR( ctx, 4 ), "SAY" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISCHAR( ctx, 5 ), "SAY" );

   x_gtSetPos( ( unsigned short )x_parni( ctx, 1 ), ( unsigned short )x_parni( ctx, 2 ) );
   x_dispOut( ctx, 3, IIF( X_ISCHAR( ctx, 4 ), x_parc( ctx, 4 ), "" ), x_parclen( ctx, 4 ), 5 );
}

// Duplicate a structure: nested structures and arrays are copied, texts, hashes and objects are shared
// SClone( stSource ) --> stDuplicate
X_FUNC( SCLONE )
{
   X_ARGCHECK( ctx, X_ISSTRUCT( ctx, 1 ), "SCLONE" );

   x_structSClone( ctx );
}

// Scroll a screen region up or down, right or left
// Scroll( [nTop], [nLeft], [nBottom], [nRight], [nVert], [nHoriz], [xColor], [xChar] ) --> NIL
X_FUNC( SCROLL )
{
   X_GTCHECK( ctx, "SCROLL" );
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISNUM( ctx, 3 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNIL( ctx, 4 ) || X_ISNUM( ctx, 4 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || X_ISNUM( ctx, 5 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 6, X_ISNIL( ctx, 6 ) || X_ISNUM( ctx, 6 ), "SCROLL" );

   X_ARGCHECK_OPT( ctx, 7, X_ISNIL( ctx, 7 ) || X_ISCHAR( ctx, 7 ) || X_ISNUM( ctx, 7 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 7, !X_ISNUM( ctx, 7 ) || ( x_parnd( ctx, 7 ) >= -1 && x_parnd( ctx, 7 ) <= 255 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 8, X_ISNIL( ctx, 8 ) || X_ISCHAR( ctx, 8 ) || X_ISNUM( ctx, 8 ), "SCROLL" );
   X_ARGCHECK_OPT( ctx, 8, !X_ISNUM( ctx, 8 ) || ( x_parnd( ctx, 8 ) >= -1 && x_parnd( ctx, 8 ) <= 65535 ), "SCROLL" );

   x_screenScroll( ctx );
}

// Return the number of seconds elapsed since midnight
// Seconds( ) --> nSeconds
X_FUNC( SECONDS )
{
   struct timespec now;

   timespec_get( &now, TIME_UTC );

   struct tm *local = localtime( &now.tv_sec );

   x_retnd( ctx, local->tm_hour * 3600 + local->tm_min * 60 + local->tm_sec + ( now.tv_nsec / 10000000 ) / 100.0 );
}

// Return the CPU time used by the current process
// SecondsCPU( [nWhichTime] ) --> nSeconds
X_FUNC( SECONDSCPU )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "SECONDSCPU" );

   x_retnd( ctx, x_sysCpuTime( ( int )x_parnintdef( ctx, 1, 3 ) ) );
}

// Suspend thread execution for a number of seconds
// SecondsSleep( nSeconds ) --> NIL
X_FUNC( SECONDSSLEEP )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SECONDSSLEEP" );

   x_sysSleep( x_parnd( ctx, 1 ) );
}

// Calculate the number of seconds from a time string
// Secs( cTime | dDateTime ) --> nSeconds
X_FUNC( SECS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISDATE( ctx, 1 ), "SECS" );

   double seconds = IIF( X_ISCHAR( ctx, 1 ), x_timeToSeconds( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ), 0 );

   x_retnint( ctx, IIF( seconds < 0, 0, ( int64_t )seconds ) );
}

// Inspect or change a system setting
// Set( nSpecifier, [expNewSetting], [lOpenMode] ) --> CurrentSetting
X_FUNC( SET )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SET" );

   x_setSet( ctx );
}

// Toggle * interpretation between blinking/background intensity
// SetBlink( [lToggle] ) --> lCurrentSetting
X_FUNC( SETBLINK )
{
   X_GTCHECK( ctx, "SETBLINK" );

   int blink;

   x_gtGetBlink( &blink );
   if( X_ISLOG( ctx, 1 ) )
      x_gtSetBlink( x_parl( ctx, 1 ) );

   x_retl( ctx, blink );
}

// Toggle Alt+C and Ctrl+Break as program termination keys
// SetCancel( [lToggle] ) --> lCurrentSetting
X_FUNC( SETCANCEL )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ), "SETCANCEL" );

   x_retl( ctx, x_setCancel );
   if( X_ISLOG( ctx, 1 ) )
      x_setCancel = x_parl( ctx, 1 );
}

// Show or hide the century digits of dates
// SetCentury( [lToggle | cOnOff] ) --> lPreviousSetting
X_FUNC( SETCENTURY )
{
   int on = X_ISCHAR( ctx, 1 ) && x_stricmp( x_parc( ctx, 1 ), "ON" ) == 0;
   int off = X_ISCHAR( ctx, 1 ) && x_stricmp( x_parc( ctx, 1 ), "OFF" ) == 0;

   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISLOG( ctx, 1 ) || on || off, "SETCENTURY" );

   x_dateSetCentury( ctx );
}

// Replace a color value in a color string
// SetClrPair( cColorString, nPos, cColor ) --> cNewColorString
X_FUNC( SETCLRPAIR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISCHAR( ctx, 3 ), "SETCLRPAIR" );

   x_screenSetClrPair( ctx );
}

// Return the current colors and optionally set new colors
// SetColor( [cColorString] ) --> cColorString
X_FUNC( SETCOLOR )
{
   X_GTCHECK( ctx, "SETCOLOR" );

   unsigned char colors[X_CLRSTR_LEN];

   x_gtGetColorStr( colors );
   if( X_ISCHAR( ctx, 1 ) )
      x_gtSetColorStr( ( unsigned char * )x_parc( ctx, 1 ) );

   x_retc( ctx, ( const char * )colors );
}

// Return the current 24-bit colors and optionally set a new foreground and background pair
// SetColorExt( [nForeground], [nBackground] ) --> aPrevious
X_FUNC( SETCOLOREXT )
{
   uint32_t foreground = 0, background = 0;

   if( !x_trueColorCheck( ctx, "SETCOLOREXT" ) )
      return;

   X_ARGCHECK( ctx, x_pcount( ctx ) == 0 || x_pcount( ctx ) == 2, "SETCOLOREXT" );
   if( x_pcount( ctx ) == 2 && !x_rgb( ctx, 1, "SETCOLOREXT", &foreground ) )
      return;

   if( x_pcount( ctx ) == 2 && !x_rgb( ctx, 2, "SETCOLOREXT", &background ) )
      return;

   x_screenSetColorExt( ctx, foreground, background );
}

// Set the cursor shape
// SetCursor( [nCursorShape] ) --> nCurrentSetting
X_FUNC( SETCURSOR )
{
   X_GTCHECK( ctx, "SETCURSOR" );

   X_ARGCHECK_OPT( ctx, 1, X_ISNUM( ctx, 1 ), "SETCURSOR" );

   unsigned short shape = 0;

   x_gtGetCursor( &shape );
   x_retni( ctx, shape );

   if( x_pcount( ctx ) >= 1 )
      x_gtSetCursor( ( unsigned short )x_parni( ctx, 1 ) );
}

// Assign an action block to a key
// SetKey( nInkeyCode, [bAction], [bCondition] ) --> bCurrentAction
X_FUNC( SETKEY )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETKEY" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISBLOCK( ctx, 2 ), "SETKEY" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISBLOCK( ctx, 3 ), "SETKEY" );

   x_screenSetKey( ctx );
}

// Associate a code block with multiple keys
// SetKeyArray( aInkey, bAction, [bCondition] ) --> NIL
X_FUNC( SETKEYARRAY )
{
   X_ARGCHECK( ctx, X_ISARRAY( ctx, 1 ), "SETKEYARRAY" );
   X_ARGCHECK( ctx, X_ISBLOCK( ctx, 2 ), "SETKEYARRAY" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISBLOCK( ctx, 3 ), "SETKEYARRAY" );

   x_screenSetKeyArray( ctx );
}

// Evaluate a code block associated with a key
// SetKeyCheck( nInkey, [param1], [param2], [param3] ) --> lIsSetkeyBlock
X_FUNC( SETKEYCHECK )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETKEYCHECK" );

   x_screenSetKeyCheck( ctx );
}

// Retrieve code blocks associated with a key
// SetKeyGet( nInkeyCode, [@bCondition] ) --> bCodeblock
X_FUNC( SETKEYGET )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETKEYGET" );

   x_screenSetKeyGet( ctx );
}

// Query or change all SetKey() code blocks
// SetKeySave( [aNewKeyBlock] ) --> aOldKeyBlock
X_FUNC( SETKEYSAVE )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISARRAY( ctx, 1 ), "SETKEYSAVE" );

   x_screenSetKeySave( ctx, 1 );
}

// Change display mode to a specified number of rows and columns
// SetMode( nRows, nCols ) --> lSuccess
X_FUNC( SETMODE )
{
   X_GTCHECK( ctx, "SETMODE" );

   x_screenSetMode( ctx );
}

// Move the cursor to a new position
// SetPos( nRow, nCol ) --> nRow
X_FUNC( SETPOS )
{
   X_GTCHECK( ctx, "SETPOS" );

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETPOS" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "SETPOS" );

   int row = x_parni( ctx, 1 );

   x_gtSetPos( ( unsigned short )row, ( unsigned short )x_parni( ctx, 2 ) );
   x_retni( ctx, row );
}

// Move the screen cursor (text mode) one column to the right
// SetPosBS( ) --> NIL
X_FUNC( SETPOSBS )
{
   X_GTCHECK( ctx, "SETPOSBS" );

   x_screenSetPosBS( ctx );
}

// Set PROW( ) and PCOL( ) values
// SetPRC( nRow, nCol ) --> NIL
X_FUNC( SETPRC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SETPRC" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "SETPRC" );

   x_prnRow = x_parni( ctx, 1 );
   x_prnCol = x_parni( ctx, 2 );
}

// Display a shadow around a rectangular area on the screen
// Shadow( nTop, nLeft, nBottom, nRight, [nColorAttr] ) --> NIL
X_FUNC( SHADOW )
{
   X_GTCHECK( ctx, "SHADOW" );

   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && fabs( x_parnd( ctx, 1 ) ) <= USHRT_MAX, "SHADOW" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ) && fabs( x_parnd( ctx, 2 ) ) <= USHRT_MAX, "SHADOW" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && fabs( x_parnd( ctx, 3 ) ) <= USHRT_MAX, "SHADOW" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 4 ) && fabs( x_parnd( ctx, 4 ) ) <= USHRT_MAX, "SHADOW" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || ( X_ISNUM( ctx, 5 ) && x_parnd( ctx, 5 ) >= 0 ), "SHADOW" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNIL( ctx, 5 ) || x_parnd( ctx, 5 ) <= 255, "SHADOW" );

   int color = x_parnidef( ctx, 5, 7 );

   x_screenShadow( x_parni( ctx, 1 ), x_parni( ctx, 2 ), x_parni( ctx, 3 ), x_parni( ctx, 4 ), color );
   x_ret( ctx );
}

// Convert a character string to "soundex" form
// SoundEx( cString ) --> cSoundexString
X_FUNC( SOUNDEX )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SOUNDEX" );

   x_textSoundEx( ctx );
}

// Return a string of spaces
// Space( nCount ) --> cSpaces
X_FUNC( SPACE )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SPACE" );

   int64_t count = x_parnint( ctx, 1 );

   if( count < 0 )
      count = 0;

   char *buffer = ( char * )x_xgrab( ( size_t )count + 1 );

   memset( buffer, ' ', ( size_t )count );
   buffer[count] = '\0';

   x_retclen_buffer( ctx, buffer, ( size_t )count );
}

// Return the square root of a positive number
// Sqrt( nNumber ) --> nRoot
X_FUNC( SQRT )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "SQRT" );

   x_retnd( ctx, sqrt( x_parnd( ctx, 1 ) ) );
}

// Convert a "yyyymmdd" formatted string to a Date value
// SToD( [cDate] ) --> dDate
X_FUNC( STOD )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISCHAR( ctx, 1 ), "STOD" );

   x_dateSToD( ctx );
}

// Convert a numeric expression to a character string
// Str( nNumber, [nLength], [nDecimals] ) --> cNumber
X_FUNC( STR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "STR" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNUM( ctx, 2 ), "STR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "STR" );

   x_mathStr( ctx );
}

// Delete characters from a string based on a mask string
// StrDel( cString, cMask ) --> cNewString
X_FUNC( STRDEL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "STRDEL" );

   x_strDelete( ctx );
}

// Create a literal character string from a string
// StringToLiteral( cString ) --> cLiteralString
X_FUNC( STRINGTOLITERAL )
{
   size_t length;
   char *result;

   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "STRINGTOLITERAL" );

   result = x_valToPrgExp( x_paritem( ctx, 1 ), &length );
   x_retclen_buffer( ctx, result, length );
}

// Check whether a string is valid UTF-8
// StrIsUtf8( cString ) --> lValid
X_FUNC( STRISUTF8 )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "STRISUTF8" );

   x_retl( ctx, x_utf8Validate( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Determine the ASCII code of a specified character in a string
// StrPeek( cString, nPos ) --> nASCII
X_FUNC( STRPEEK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "STRPEEK" );

   x_stringByte( ctx, 0 );
}

// Change the ASCII code of a specified character in a string
// StrPoke( cString, nPos, nASCII ) --> cString
X_FUNC( STRPOKE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "STRPOKE" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ) && x_parnd( ctx, 3 ) >= 0 && x_parnd( ctx, 3 ) <= 255, "STRPOKE" );

   x_stringByte( ctx, 1 );
}

// Convert a character string to a Hex string
// StrToHex( cString, [cSeparator] ) --> cHexString
X_FUNC( STRTOHEX )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "STRTOHEX" );

   const char *separator = IIF( X_ISCHAR( ctx, 2 ), x_parc( ctx, 2 ), "" );
   size_t separatorLength = IIF( X_ISCHAR( ctx, 2 ), x_parclen( ctx, 2 ), 0 );
   size_t length = 0;

   char *result = x_hexEncode( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), separator, separatorLength, &length );
   x_retclen_buffer( ctx, result, length );
}

// Search and replace characters within a string or memo field
// StrTran( cString, cSearch, [cReplace], [nStart], [nCount] ) --> cNewString
X_FUNC( STRTRAN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "STRTRAN" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "STRTRAN" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "STRTRAN" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ), "STRTRAN" );
   X_ARGCHECK_OPT( ctx, 5, X_ISNUM( ctx, 5 ), "STRTRAN" );

   x_textStrTran( ctx );
}

// Convert a numeric value to a character string, padded with zeros
// StrZero( nNumber, [nLength], [nDecimals] ) --> cString
X_FUNC( STRZERO )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "STRZERO" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNUM( ctx, 2 ), "STRZERO" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "STRZERO" );

   x_mathStrZero( ctx );
}

// Delete and insert characters in a string
// Stuff( cString, nStart, nDelete, cInsert ) --> cNewString
X_FUNC( STUFF )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "STUFF" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "STUFF" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "STUFF" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 4 ), "STUFF" );

   x_textStuff( ctx );
}

// Extract a substring from a character string
// SubStr( cString, nStart, [nCount] ) --> cSubstring
X_FUNC( SUBSTR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "SUBSTR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "SUBSTR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "SUBSTR" );

   x_textSubStr( ctx );
}

// Raise an Error object as a runtime error: the block of ErrorBlock() receives this object
// Throw( oError ) --> NIL
X_FUNC( THROW )
{
   X_ARGCHECK( ctx, X_ISOBJECT( ctx, 1 ) && x_objIsKindOf( x_paritem( ctx, 1 ), "ERROR" ), "THROW" );

   x_errorRaiseObject( ctx->result, x_paritem( ctx, 1 ) );
}

// Return the system time
// Time( ) --> cTimeString
X_FUNC( TIME )
{
   time_t now = time( NULL );
   char text[9];

   strftime( text, sizeof( text ), "%H:%M:%S", localtime( &now ) );
   x_retclen( ctx, text, 8 );
}

// Sound a speaker tone for a specified frequency and duration
// Tone( nFrequency, [nDuration] ) --> NIL
X_FUNC( TONE )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "TONE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISNUM( ctx, 2 ), "TONE" );

   /* Both values are truncated; the duration is in 1/18 second, 1 by default */
   x_sysTone( trunc( x_parnd( ctx, 1 ) ), IIF( X_ISNUM( ctx, 2 ), trunc( x_parnd( ctx, 2 ) ), 1.0 ) );
   x_ret( ctx );
}

// Convert any value into a formatted character string
// Transform( exp, cSayPicture ) --> cFormatString
X_FUNC( TRANSFORM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) || X_ISNUM( ctx, 1 ) || X_ISDATE( ctx, 1 ) || X_ISLOG( ctx, 1 ), "TRANSFORM" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "TRANSFORM" );

   x_transform( ctx->result, x_paritem( ctx, 1 ), x_parc( ctx, 2 ), x_parclen( ctx, 2 ) );
}

// Remove trailing spaces from a character string
// Trim( cString ) --> cTrimString
X_FUNC( TRIM )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TRIM" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_strRTrimLen( text, x_parclen( ctx, 1 ), 0 );

   x_retclen( ctx, text, length );
}

// Convert numeric seconds into a time formatted character string
// TString( nSeconds ) --> cTimeString
X_FUNC( TSTRING )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "TSTRING" );

   double seconds = fmod( x_parnd( ctx, 1 ), 86400.0 );

   x_timeReturn( ctx, IIF( seconds < 0, seconds + 86400.0, seconds ), 0 );
}

// Convert a time in milliseconds since the Unix epoch, as FileTimeGet() gives it, to the local
// "date hh:mm:ss"; the date in the SET DATE format. xDev has no DateTime type, so the time is a number.
// TToC( nTimeMs ) --> cDateTimeString
X_FUNC( TTOC )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "TTOC" );

   char buffer[32];

   x_retc( ctx, IIF( x_fsTimeText( x_parnint( ctx, 1 ), buffer, sizeof( buffer ) ), buffer, "" ) );
}

// Display the contents of a file, target of the TYPE command
// TypeFile( cFile, [lPrint] ) --> NIL
X_FUNC( TYPEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "TYPEFILE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || X_ISLOG( ctx, 2 ), "TYPEFILE" );

   x_fsTypeCommandCall( ctx );
}

// Convert a numeric value to an unsigned long binary integer (4 bytes)
// U2bin( nNumber ) --> cInteger
X_FUNC( U2BIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "U2BIN" );

   x_binRetUInt32( ctx, ( uint32_t )x_parnint( ctx, 1 ) );
}

// Search a UTF-8 string for a substring; the positions are counted in characters
// UAt( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
X_FUNC( UAT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UAT" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 2 ), "UAT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "UAT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ), "UAT" );

   const char *search = x_parc( ctx, 1 );
   size_t searchLength = x_parclen( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   size_t length = x_parclen( ctx, 2 );
   int64_t start = x_parnint( ctx, 3 );
   int64_t end = x_parnint( ctx, 4 );
   int hasStart = x_pcount( ctx ) >= 3;
   int hasEnd = x_pcount( ctx ) >= 4;

   x_retnint( ctx, x_utf8At( search, searchLength, text, length, start, hasStart, end, hasEnd ) );
}

// Split a UTF-8 string into an array of code points, one string each; a combining mark is an element
// of its own, and so is every invalid byte, kept unchanged like in USubStr()
// UChars( cString ) --> aChars
X_FUNC( UCHARS )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UCHARS" );

   x_textUChars( ctx );
}

// Extract characters from the beginning of a UTF-8 string
// ULeft( cString, nCount ) --> cSubString
X_FUNC( ULEFT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ULEFT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "ULEFT" );

   x_utf8Left( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnint( ctx, 2 ) );
}

// Return the number of characters of a UTF-8 string
// ULen( cString ) --> nCount
X_FUNC( ULEN )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "ULEN" );

   x_retnint( ctx, ( int64_t )x_utf8Length( x_parc( ctx, 1 ), x_parclen( ctx, 1 ) ) );
}

// Pad a UTF-8 string on both sides with a fill character; the length is counted in characters
// UPadC( cString, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( UPADC )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UPADC" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "UPADC" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "UPADC" );

   int64_t width = x_parnint( ctx, 2 );

   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 1, 1, "UPADC" );
}

// Pad a UTF-8 string on the left with a fill character; the length is counted in characters
// UPadL( cString, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( UPADL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UPADL" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "UPADL" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "UPADL" );

   int64_t width = x_parnint( ctx, 2 );

   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 1, 0, "UPADL" );
}

// Pad a UTF-8 string on the right with a fill character; the length is counted in characters
// UPadR( cString, nLength, [cFillChar] ) --> cPaddedString
X_FUNC( UPADR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UPADR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "UPADR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISCHAR( ctx, 3 ), "UPADR" );

   int64_t width = x_parnint( ctx, 2 );

   x_utf8Pad( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), width, x_parc( ctx, 3 ), x_parclen( ctx, 3 ), 0, 1, "UPADR" );
}

// Return the code point of the UTF-8 character at a position; 0 outside the string
// UPeek( cString, nPos ) --> nCodePoint
X_FUNC( UPEEK )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ), "UPEEK" );

   x_utf8Peek( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnd( ctx, 2 ) );
}

// Replace the UTF-8 character at a position with the character of a code point
// UPoke( cString, nPos, nCodePoint ) --> cResult
X_FUNC( UPOKE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISNUM( ctx, 2 ) && X_ISNUM( ctx, 3 ), "UPOKE" );

   x_utf8Poke( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnd( ctx, 2 ), x_parnd( ctx, 3 ) );
}

// Convert lowercase characters to uppercase
// Upper( cString ) --> cUpperString
X_FUNC( UPPER )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UPPER" );

   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   char *result = ( char * )x_xgrab( length + 1 );

   length = x_utf8Case( result, text, length, 1 );
   result[length] = '\0';

   x_retclen_buffer( ctx, result, length );
}

// Return the position of the last occurrence of a UTF-8 string; the positions are counted in characters
// URAt( cSearch, cTarget, [nStart], [nEnd] ) --> nPosition
X_FUNC( URAT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "URAT" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "URAT" );
   X_ARGCHECK_OPT( ctx, 4, X_ISNUM( ctx, 4 ), "URAT" );

   const char *search = x_parc( ctx, 1 );
   size_t searchLength = x_parclen( ctx, 1 );
   const char *text = x_parc( ctx, 2 );
   size_t length = x_parclen( ctx, 2 );
   int64_t start = x_parnint( ctx, 3 );
   int64_t end = x_parnint( ctx, 4 );
   int hasStart = x_pcount( ctx ) >= 3;
   int hasEnd = x_pcount( ctx ) >= 4;

   x_utf8RAt( ctx, search, searchLength, text, length, start, hasStart, end, hasEnd );
}

// Extract characters from the end of a UTF-8 string
// URight( cString, nCount ) --> cSubString
X_FUNC( URIGHT )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "URIGHT" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "URIGHT" );

   x_utf8Right( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnint( ctx, 2 ) );
}

// Return the name of the user who runs the program; "" when the system does not give it
// UserName( ) --> cUserName
X_FUNC( USERNAME )
{
   x_retc_buffer( ctx, x_sysUserName() );
}

// Delete and insert characters in a UTF-8 string; the positions are counted in characters
// UStuff( cString, nStart, nDelete, cInsert ) --> cNewString
X_FUNC( USTUFF )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "USTUFF" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "USTUFF" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 3 ), "USTUFF" );
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 4 ), "USTUFF" );

   int64_t start = x_parnint( ctx, 2 );
   int64_t count = x_parnint( ctx, 3 );

   x_utf8Stuff( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), start, count, x_parc( ctx, 4 ), x_parclen( ctx, 4 ) );
}

// Extract a substring from a UTF-8 string; the positions are counted in characters
// USubStr( cString, nStart, [nCount] ) --> cSubstring
X_FUNC( USUBSTR )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "USUBSTR" );
   X_ARGCHECK( ctx, X_ISNUM( ctx, 2 ), "USUBSTR" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNUM( ctx, 3 ), "USUBSTR" );

   int hasCount = x_pcount( ctx ) >= 3;

   x_utf8SubStr( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parnint( ctx, 2 ), hasCount, x_parnint( ctx, 3 ) );
}

// Return the code point of the first UTF-8 character of a string
// UTF8Asc( cString ) --> nCodePoint
X_FUNC( UTF8ASC )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UTF8ASC" );

   x_utf8Asc( ctx, x_parc( ctx, 1 ), x_parclen( ctx, 1 ) );
}

// Convert a code point to a UTF-8 character
// UTF8Chr( nCodePoint ) --> cChar
X_FUNC( UTF8CHR )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "UTF8CHR" );

   x_utf8Chr( ctx, x_parnd( ctx, 1 ) );
}

// Decode a UUEncoded character string
// UUDecode( cUUEncode ) --> cString
X_FUNC( UUDECODE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UUDECODE" );

   x_uuResult( ctx, 1 );
}

// Decode a UUEncoded file
// UUDecodeFile( cUUEFile, cTargetFile ) --> NIL
X_FUNC( UUDECODEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "UUDECODEFILE" );

   x_fsUuCall( ctx, 1 );
}

// UUEncode a character string
// UUEncode( cString, [nBytes] ) --> cUUEncoded
X_FUNC( UUENCODE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "UUENCODE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || ( X_ISNUM( ctx, 2 ) && x_parnd( ctx, 2 ) >= 0 ), "UUENCODE" );
   X_ARGCHECK_OPT( ctx, 2, X_ISNIL( ctx, 2 ) || x_parnd( ctx, 2 ) <= ( double )x_parclen( ctx, 1 ), "UUENCODE" );

   x_uuResult( ctx, 0 );
}

// UUEncode a file
// UUEncodeFile( cFilename, cUUEFile ) --> NIL
X_FUNC( UUENCODEFILE )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "UUENCODEFILE" );

   x_fsUuCall( ctx, 0 );
}

// Convert a character number to numeric type
// Val( cNumber ) --> nNumber
X_FUNC( VAL )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ), "VAL" );

   x_mathVal( ctx );
}

// Convert a value to a character string holding a macro-expression
// ValToPrgExp( xValue ) --> cMacroExpression
X_FUNC( VALTOPRGEXP )
{
   X_ARGCHECK( ctx, x_pcount( ctx ) >= 1, "VALTOPRGEXP" );

   size_t length;
   char *text = x_valToPrgExp( x_paritem( ctx, 1 ), &length );

   x_retclen_buffer( ctx, text, length );
}

// Determine the data type returned by an expression
// ValType( exp ) --> cType
X_FUNC( VALTYPE )
{
   x_itemValType( ctx );
}

// Return xDev version information
// Version( [nSelector := VERSION_XDEV] ) --> xVersion
X_FUNC( VERSION )
{
   X_ARGCHECK_OPT( ctx, 1, X_ISNIL( ctx, 1 ) || X_ISNUM( ctx, 1 ), "VERSION" );

   x_sysVersion( ctx );
}

// Convert a numeric value to an unsigned short binary integer (2 bytes)
// W2bin( nNumber ) --> cInteger
X_FUNC( W2BIN )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ) && x_parnd( ctx, 1 ) >= 0 && x_parnd( ctx, 1 ) <= 65535, "W2BIN" );

   x_binRetUInt16( ctx, ( uint16_t )x_parnint( ctx, 1 ) );
}

// Wait for a keypress, target of the WAIT command
// Wait( [xPrompt] ) --> cKey
X_FUNC( WAIT )
{
   X_GTCHECK( ctx, "WAIT" );

   x_screenWait( ctx );
}

// Test if a string begins with a search pattern
// WildMatch( cPattern, cString, [lFullMatch] ) --> lFound
X_FUNC( WILDMATCH )
{
   X_ARGCHECK( ctx, X_ISCHAR( ctx, 1 ) && X_ISCHAR( ctx, 2 ), "WILDMATCH" );
   X_ARGCHECK_OPT( ctx, 3, X_ISNIL( ctx, 3 ) || X_ISLOG( ctx, 3 ), "WILDMATCH" );

   int full = x_parl( ctx, 3 );

   x_retl( ctx, x_wildMatch( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), x_parc( ctx, 2 ), x_parclen( ctx, 2 ), full ) );
}

// Convert CALL command numeric parameters from double to int
// Word( nNumber ) --> nInteger
X_FUNC( WORD )
{
   X_ARGCHECK( ctx, X_ISNUM( ctx, 1 ), "WORD" );

   x_retni( ctx, x_parni( ctx, 1 ) );
}

// Convert a date value to the year as a numeric value
// Year( dDate ) --> nYear
X_FUNC( YEAR )
{
   X_ARGCHECK( ctx, X_ISDATE( ctx, 1 ), "YEAR" );

   int year, month, day;

   long julian = x_pardl( ctx, 1 );

   if( julian == 0 )
   {
      x_retni( ctx, 0 );
      return;
   }

   x_dateDecode( julian, &year, &month, &day );
   x_retni( ctx, year );
}
