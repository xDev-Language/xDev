/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: recovery.c
 *
 */

#include "classes.h"

/* The Error object of a runtime error, for the block of ErrorBlock() */
int errorObject( CALL_CTX *ctx, ITEM *result, const ERROR_INFO *error )
{
   ITEM arguments __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ERROR_DEF *definition = error->definition;
   size_t i;

   if( error->object.type != IT_NIL )
   {
      ItemCopy( result, &error->object );
      return 1;
   }

   if( !errorNew( ctx, result ) )
      return 0;

   if( !ArrayNew( &arguments, error->argumentCount ) )
      return 0;

   for( i = 0; i < ( size_t )error->argumentCount; ++i )
      ArraySet( &arguments, i + 1, &error->arguments[i] );

   ArraySet( result, ERR_ARGS, &arguments );
   ArraySetL( result, ERR_CANDEFAULT, error->canDefault );
   ArraySetL( result, ERR_CANSUBSTITUTE, definition->canSubstitute );
   ArraySetC( result, ERR_DESCRIPTION, definition->description );
   ArraySetNI( result, ERR_GENCODE, definition->genCode );
   ArraySetC( result, ERR_OPERATION, definition->operation );
   ArraySetNI( result, ERR_SEVERITY, definition->severity );
   ArraySetNI( result, ERR_SUBCODE, definition->subCode );
   ArraySetC( result, ERR_SUBSYSTEM, definition->subSystem );
   ItemClear( &arguments );

   return 1;
}
