/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: error.c
 *
 */

#include "classes.h"

/* The instance variables of Error in the order of ERR_ARGS .. ERR_TRIES */
static const struct
{
   const char *name;
   OO_VALUE_TYPE type;
} errorData[] = {
   { "ARGS",          OO_VALUE_ARRAY },
   { "CANDEFAULT",    OO_VALUE_LOGIC },
   { "CANRETRY",      OO_VALUE_LOGIC },
   { "CANSUBSTITUTE", OO_VALUE_LOGIC },
   { "CARGO",         OO_VALUE_ANY },
   { "DESCRIPTION",   OO_VALUE_STRING },
   { "FILENAME",      OO_VALUE_STRING },
   { "GENCODE",       OO_VALUE_INT64 },
   { "OPERATION",     OO_VALUE_STRING },
   { "OSCODE",        OO_VALUE_INT64 },
   { "SEVERITY",      OO_VALUE_INT64 },
   { "SUBCODE",       OO_VALUE_INT64 },
   { "SUBSYSTEM",     OO_VALUE_STRING },
   { "TRIES",         OO_VALUE_INT64 }
};

/* The class handle of Error, created on the first call */
static CLASS_HANDLE errorClass( void )
{
   static CLASS_HANDLE class = 0;
   size_t count = sizeof( errorData ) / sizeof( errorData[0] );
   size_t i;

   if( class == 0 )
   {
      class = clsCreate( count, "ERROR" );
      for( i = 0; i < count; ++i )
      {
         clsAddData( class, errorData[i].name, i + 1 );
         if( errorData[i].type != OO_VALUE_ANY )
            clsSetDataType( class, errorData[i].name, errorData[i].type );
      }

      clsAssociate( class );
   }

   return class;
}

/* The values of a new Error, args and cargo stay NIL */
static void errorDefaults( ITEM *object )
{
   ArraySetL(    object, ERR_CANDEFAULT, 0 );
   ArraySetL(    object, ERR_CANRETRY, 0 );
   ArraySetL(    object, ERR_CANSUBSTITUTE, 0 );
   ArraySetC(    object, ERR_DESCRIPTION, "" );
   ArraySetC(    object, ERR_FILENAME, "" );
   ArraySetNI(   object, ERR_GENCODE, 0 );
   ArraySetC(    object, ERR_OPERATION, "" );
   ArraySetNI(   object, ERR_OSCODE, 0 );
   ArraySetNI( object, ERR_SEVERITY, 0 );
   ArraySetNI(   object, ERR_SUBCODE, 0 );
   ArraySetC(    object, ERR_SUBSYSTEM, "" );
   ArraySetNI(   object, ERR_TRIES, 0 );
}

/* A new Error object for the runtime, 0 when it cannot be created */
int errorNew( CALL_CTX *ctx, ITEM *result )
{
   if( !objCreate( ctx, result, errorClass() ) )
      return 0;

   errorDefaults( result );

   return 1;
}

// Create a new Error object and optionally fill it with data
// ErrorNew( [cSubSystem], [nGenCode], [nSubCode], [cOperation], [cDescription], [aArgs] ) --> oError
FUNC( ERRORNEW )
{
   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "ERRORNEW" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "ERRORNEW" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "ERRORNEW" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "ERRORNEW" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "ERRORNEW" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISARRAY( ctx, 6 ), "ERRORNEW" );

   if( !errorNew( ctx, ctx->result ) )
   {
      errorRaiseNamed( ctx->result, 3000, "ERRORNEW" );
      return;
   }

   if( ARG_ISCHAR( ctx, 1 ) )
      ArraySet( ctx->result, ERR_SUBSYSTEM, paritem( ctx, 1 ) );

   if( ARG_ISNUM( ctx, 2 ) )
      ArraySetNI( ctx->result, ERR_GENCODE, parni( ctx, 2 ) );

   if( ARG_ISNUM( ctx, 3 ) )
      ArraySetNI( ctx->result, ERR_SUBCODE, parni( ctx, 3 ) );

   if( ARG_ISCHAR( ctx, 4 ) )
      ArraySet( ctx->result, ERR_OPERATION, paritem( ctx, 4 ) );

   if( ARG_ISCHAR( ctx, 5 ) )
      ArraySet( ctx->result, ERR_DESCRIPTION, paritem( ctx, 5 ) );

   if( ARG_ISARRAY( ctx, 6 ) )
      ArraySet( ctx->result, ERR_ARGS, paritem( ctx, 6 ) );
}
