/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev JSON
 * File......: json-api.c
 *
 */

#include "internal-json.h"

/* ---------------------------------------------------------------------------------------------
   JSON
   --------------------------------------------------------------------------------------------- */

// Text of a value: a hash becomes an object, an array an array, a date "YYYY-MM-DD", NIL null; objects,
// code blocks and pointers become null; with lPretty the text has new lines and indents; NIL on a cycle
// (see json_Error())
// json_Encode( xValue, [lPretty] ) --> cJson | NIL
FUNC( JSON_ENCODE )
{
   int pretty = ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 );
   size_t length = 0;
   char *text = jsonEncode( paritem( ctx, 1 ), pretty, &length );

   if( text != NULL )
      retclen_buffer( ctx, text, length );
}

// Value of a UTF-8 text: an object becomes a hash with the order of its keys, an array an array, a number
// an integer when it is whole and fits, true/false a logical value, null NIL; NIL on error (see json_Error())
// json_Decode( cJson ) --> xValue | NIL
FUNC( JSON_DECODE )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "JSON_DECODE" );

   if( jsonDecode( parc( ctx, 1 ), parclen( ctx, 1 ), &value ) )
      ItemReturn( ctx, &value );
}

// Description of the error of the last json_Encode() or json_Decode(), "" when there was none
// json_Error( ) --> cMessage
FUNC( JSON_ERROR )
{
   retc( ctx, jsonError() );
}
