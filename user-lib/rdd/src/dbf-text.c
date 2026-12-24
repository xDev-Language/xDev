/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-text.c
 *
 */

#include "dbf-core.h"

#include <string.h>

void dbfTextClear( DBF_TEXT *text )
{
   xfree( text->data );
   text->data = NULL;
   text->length = 0;
}

DBF_STATUS dbfTextValidateUTF8( const char *text, size_t length )
{
   return IIF( utf8Validate( text, length ), DBF_OK, DBF_INVALID_TEXT );
}

DBF_STATUS dbfTextCopy( const char *text, size_t length, DBF_TEXT *result )
{
   char *data;

   if( !utf8Validate( text, length ) )
      return DBF_INVALID_TEXT;
   data = ( char * )xgrab( length + 1 );
   if( length != 0 )
      memcpy( data, text, length );
   data[length] = '\0';
   dbfTextClear( result );
   result->data = data;
   result->length = length;
   return DBF_OK;
}

/* How many UTF-8 bytes fit in limit bytes without cutting a character in two */
size_t dbfTextFit( const char *text, size_t length, size_t limit )
{
   if( length <= limit )
      return length;
   while( limit > 0 && ( ( unsigned char )text[limit] & 0xC0 ) == 0x80 )
      --limit;
   return limit;
}
