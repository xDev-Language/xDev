/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev JSON
 * File......: internal-json.c
 *
 */

#include "internal-json.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char errorText[256];

/* Remember the error of the last call; position ( size_t )-1 is no position */
static void setError( const char *message, size_t position )
{
   if( position == ( size_t )-1 )
      snprintf( errorText, sizeof( errorText ), "%s", message );
   else
      snprintf( errorText, sizeof( errorText ), "%s at position %zu", message, position + 1 );
}

/* The error of the last json_Encode() or json_Decode(), "" when there was none */
const char *jsonError( void )
{
   return errorText;
}

/* ---------------------------------------------------------------------------------------------
   Encoding
   --------------------------------------------------------------------------------------------- */

/* A growing text, always ended with '\0'; pretty adds new lines and indents */
typedef struct
{
   char *data;
   size_t len;
   size_t cap;
   int pretty;
} JSON_BUF;

/* Append bytes; the buffer doubles when it is full */
static void putLen( JSON_BUF *buf, const char *text, size_t length )
{
   if( buf->len + length + 1 > buf->cap )
   {
      size_t cap = IIF( buf->cap == 0, 256, buf->cap );

      while( buf->len + length + 1 > cap )
         cap *= 2;

      buf->data = ( char * )xrealloc( buf->data, cap );
      buf->cap = cap;
   }

   memcpy( buf->data + buf->len, text, length );

   buf->len += length;
   buf->data[buf->len] = '\0';
}

/* Append a text ended with '\0' */
static void put( JSON_BUF *buf, const char *text )
{
   putLen( buf, text, strlen( text ) );
}

/* A new line and the indent of depth, only in the pretty form */
static void newLine( JSON_BUF *buf, int depth )
{
   int i;

   if( !buf->pretty )
      return;

   put( buf, "\n" );

   for( i = 0; i < depth; ++i )
      put( buf, "  " );
}

/* Control characters, the quote and the backslash are escaped; the UTF-8 bytes go as they are */
static void writeString( JSON_BUF *buf, const char *text, size_t length )
{
   size_t i;

   put( buf, "\"" );

   for( i = 0; i < length; ++i )
   {
      unsigned char c = ( unsigned char )text[i];
      char escape[8];

      switch( c )
      {
      case '"': put( buf, "\\\"" ); break;
      case '\\': put( buf, "\\\\" ); break;
      case '\b': put( buf, "\\b" ); break;
      case '\f': put( buf, "\\f" ); break;
      case '\n': put( buf, "\\n" ); break;
      case '\r': put( buf, "\\r" ); break;
      case '\t': put( buf, "\\t" ); break;
      default:
         if( c < 0x20 )
         {
            snprintf( escape, sizeof( escape ), "\\u%04x", c );
            put( buf, escape );
         }
         else
            putLen( buf, text + i, 1 );
      }
   }

   put( buf, "\"" );
}

/* The shortest text that gives the same number back */
static void writeDouble( JSON_BUF *buf, double value )
{
   char text[40];
   int precision;

   if( !isfinite( value ) )
   {
      put( buf, "null" );
      return;
   }

   for( precision = 1; precision <= 17; ++precision )
   {
      snprintf( text, sizeof( text ), "%.*g", precision, value );

      if( strtod( text, NULL ) == value )
         break;
   }

   put( buf, text );
}

/* A date as YYYY-MM-DD, "" for the empty date */
static void writeDate( char *text, size_t size, const ITEM *value )
{
   int year, month, day;

   if( value->u.integer == 0 )
   {
      text[0] = '\0';
      return;
   }

   dateDecode( ( long )value->u.integer, &year, &month, &day );
   snprintf( text, size, "%04d-%02d-%02d", year, month, day );
}

static int encode( JSON_BUF *buf, const ITEM *value, int depth );

/* A key of a hash becomes a text: a number as written, a date as YYYY-MM-DD, a logical value as true/false */
static void writeKey( JSON_BUF *buf, const ITEM *key )
{
   char text[40];

   if( IS_STRING( key ) )
      writeString( buf, key->u.string.data, key->u.string.len );
   else if( IS_DATE( key ) )
   {
      writeDate( text, sizeof( text ), key );
      writeString( buf, text, strlen( text ) );
   }
   else if( IS_LOGICAL( key ) )
      put( buf, IIF( key->u.logical, "\"true\"", "\"false\"" ) );
   else
   {
      JSON_BUF number = { NULL, 0, 0, 0 };

      if( IS_DOUBLE( key ) )
         writeDouble( &number, key->u.dbl );
      else if( IS_UINT64( key ) )
      {
         snprintf( text, sizeof( text ), "%llu", ( unsigned long long )key->u.unsignedInteger );
         put( &number, text );
      }
      else
      {
         snprintf( text, sizeof( text ), "%lld", ( long long )key->u.integer );
         put( &number, text );
      }

      writeString( buf, number.data, number.len );
      xfree( number.data );
   }
}

/* Append the JSON text of a value; 0 when the nesting is too deep */
static int encode( JSON_BUF *buf, const ITEM *value, int depth )
{
   char text[40];
   size_t i, count;

   if( depth > JSON_DEPTH )
   {
      setError( "nesting too deep or a cycle", ( size_t )-1 );
      return 0;
   }

   if( value == NULL || IS_NIL( value ) )
      put( buf, "null" );
   else if( IS_LOGICAL( value ) )
      put( buf, IIF( value->u.logical, "true", "false" ) );
   else if( IS_DOUBLE( value ) )
      writeDouble( buf, value->u.dbl );
   else if( IS_UINT64( value ) )
   {
      snprintf( text, sizeof( text ), "%llu", ( unsigned long long )value->u.unsignedInteger );
      put( buf, text );
   }
   else if( IS_NUMERIC( value ) )
   {
      snprintf( text, sizeof( text ), "%lld", ( long long )value->u.integer );
      put( buf, text );
   }
   else if( IS_STRING( value ) )
      writeString( buf, value->u.string.data, value->u.string.len );
   else if( IS_DATE( value ) )
   {
      writeDate( text, sizeof( text ), value );
      if( text[0] == '\0' )
         put( buf, "null" );
      else
         writeString( buf, text, strlen( text ) );
   }
   else if( IS_HASH( value ) )
   {
      count = hashLen( value );

      put( buf, "{" );
      for( i = 1; i <= count; ++i )
      {
         if( i > 1 )
            put( buf, "," );

         newLine( buf, depth + 1 );
         writeKey( buf, hashKeyAt( value, i ) );
         put( buf, IIF( buf->pretty, ": ", ":" ) );

         if( !encode( buf, hashValueAt( value, i ), depth + 1 ) )
            return 0;
      }

      if( count > 0 )
         newLine( buf, depth );

      put( buf, "}" );
   }
   else if( value->type == IT_ARRAY && !ArrayIsObject( value ) )
   {
      count = ( size_t )ArrayLen( value );

      put( buf, "[" );
      for( i = 1; i <= count; ++i )
      {
         if( i > 1 )
            put( buf, "," );

         newLine( buf, depth + 1 );
         if( !encode( buf, ArrayGetItemPtr( value, i ), depth + 1 ) )
            return 0;
      }

      if( count > 0 )
         newLine( buf, depth );

      put( buf, "]" );
   }
   else
   {
      /* Objects, code blocks and pointers have no JSON form */
      put( buf, "null" );
   }

   return 1;
}

/* The JSON text of a value, NULL on error (see jsonError()) */
char *jsonEncode( const ITEM *value, int pretty, size_t *length )
{
   JSON_BUF buf = { NULL, 0, 0, pretty };

   errorText[0] = '\0';
   if( !encode( &buf, value, 0 ) )
   {
      xfree( buf.data );
      return NULL;
   }

   if( buf.data == NULL )
      put( &buf, "" );

   *length = buf.len;

   return buf.data;
}

/* ---------------------------------------------------------------------------------------------
   Decoding
   --------------------------------------------------------------------------------------------- */

/* The text being read and the position in it */
typedef struct
{
   const char *start;
   const char *pos;
   const char *end;
} JSON_READ;

/* Remember an error at the current position; returns 0 */
static int fail( JSON_READ *read, const char *message )
{
   setError( message, ( size_t )( read->pos - read->start ) );

   return 0;
}

/* Skip the white space of JSON: space, tab, line feed and carriage return */
static void space( JSON_READ *read )
{
   while( read->pos < read->end )
   {
      char c = *read->pos;

      if( c != ' ' && c != '\t' && c != '\n' && c != '\r' )
         break;

      ++read->pos;
   }
}

/* Read the word true, false or null */
static int readWord( JSON_READ *read, const char *word )
{
   size_t length = strlen( word );

   if( ( size_t )( read->end - read->pos ) < length || memcmp( read->pos, word, length ) != 0 )
      return fail( read, "unexpected character" );

   read->pos += length;

   return 1;
}

/* Read the four hex digits of a \u escape */
static int hex4( JSON_READ *read, unsigned int *code )
{
   int i;

   *code = 0;

   if( read->end - read->pos < 4 )
      return fail( read, "short \\u escape" );

   for( i = 0; i < 4; ++i )
   {
      char c = *read->pos++;

      *code <<= 4;
      if( c >= '0' && c <= '9' )
         *code |= ( unsigned int )( c - '0' );
      else if( c >= 'a' && c <= 'f' )
         *code |= ( unsigned int )( c - 'a' + 10 );
      else if( c >= 'A' && c <= 'F' )
         *code |= ( unsigned int )( c - 'A' + 10 );
      else
      {
         --read->pos;
         return fail( read, "bad \\u escape" );
      }
   }

   return 1;
}

/* Append a code point as UTF-8 */
static void utf8( JSON_BUF *buf, unsigned int code )
{
   char bytes[4];

   if( code < 0x80 )
   {
      bytes[0] = ( char )code;
      putLen( buf, bytes, 1 );
   }
   else if( code < 0x800 )
   {
      bytes[0] = ( char )( 0xC0 | ( code >> 6 ) );
      bytes[1] = ( char )( 0x80 | ( code & 0x3F ) );
      putLen( buf, bytes, 2 );
   }
   else if( code < 0x10000 )
   {
      bytes[0] = ( char )( 0xE0 | ( code >> 12 ) );
      bytes[1] = ( char )( 0x80 | ( ( code >> 6 ) & 0x3F ) );
      bytes[2] = ( char )( 0x80 | ( code & 0x3F ) );
      putLen( buf, bytes, 3 );
   }
   else
   {
      bytes[0] = ( char )( 0xF0 | ( code >> 18 ) );
      bytes[1] = ( char )( 0x80 | ( ( code >> 12 ) & 0x3F ) );
      bytes[2] = ( char )( 0x80 | ( ( code >> 6 ) & 0x3F ) );
      bytes[3] = ( char )( 0x80 | ( code & 0x3F ) );
      putLen( buf, bytes, 4 );
   }
}

/* Read a string in quotes; the escapes become their characters */
static int readString( JSON_READ *read, ITEM *result )
{
   JSON_BUF buf = { NULL, 0, 0, 0 };

   ++read->pos; /* " */

   put( &buf, "" );

   while( read->pos < read->end && *read->pos != '"' )
   {
      unsigned char c = ( unsigned char )*read->pos;

      if( c < 0x20 )
      {
         xfree( buf.data );
         return fail( read, "control character in a string" );
      }

      /* A run of plain characters */
      if( c != '\\' )
      {
         const char *run = read->pos;

         while( read->pos < read->end && *read->pos != '"' && *read->pos != '\\' )
         {
            if( ( unsigned char )*read->pos < 0x20 )
               break;

            ++read->pos;
         }

         putLen( &buf, run, ( size_t )( read->pos - run ) );
         continue;
      }

      if( ++read->pos >= read->end )
         break;

      switch( *read->pos++ )
      {
      case '"': put( &buf, "\"" ); break;
      case '\\': put( &buf, "\\" ); break;
      case '/': put( &buf, "/" ); break;
      case 'b': put( &buf, "\b" ); break;
      case 'f': put( &buf, "\f" ); break;
      case 'n': put( &buf, "\n" ); break;
      case 'r': put( &buf, "\r" ); break;
      case 't': put( &buf, "\t" ); break;
      case 'u':
      {
         unsigned int code, low;
         int surrogate;

         if( !hex4( read, &code ) )
         {
            xfree( buf.data );
            return 0;
         }

         /* A pair of surrogates is one character */
         surrogate = code >= 0xD800 && code <= 0xDBFF && read->end - read->pos >= 6;
         if( surrogate && read->pos[0] == '\\' && read->pos[1] == 'u' )
         {
            read->pos += 2;
            if( !hex4( read, &low ) )
            {
               xfree( buf.data );
               return 0;
            }

            if( low >= 0xDC00 && low <= 0xDFFF )
               code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( low - 0xDC00 );
            else
            {
               utf8( &buf, 0xFFFD );
               code = low;
            }
         }

         if( code >= 0xD800 && code <= 0xDFFF )
            code = 0xFFFD;

         utf8( &buf, code );
         break;
      }
      default:
         --read->pos;
         xfree( buf.data );
         return fail( read, "bad escape in a string" );
      }
   }

   if( read->pos >= read->end )
   {
      xfree( buf.data );
      return fail( read, "unterminated string" );
   }

   ++read->pos; /* " */
   ItemPutCL( result, buf.data, buf.len );
   xfree( buf.data );

   return 1;
}

/* A whole number that fits is an integer, the others are double */
static int readNumber( JSON_READ *read, ITEM *result )
{
   const char *start = read->pos;
   int integer = 1;
   char text[64];
   size_t length;

   if( read->pos < read->end && *read->pos == '-' )
      ++read->pos;

   if( read->pos >= read->end || !( *read->pos >= '0' && *read->pos <= '9' ) )
      return fail( read, "bad number" );

   if( *read->pos == '0' )
      ++read->pos;
   else
   {
      while( read->pos < read->end && *read->pos >= '0' && *read->pos <= '9' )
         ++read->pos;
   }

   if( read->pos < read->end && *read->pos == '.' )
   {
      integer = 0;
      ++read->pos;
      if( read->pos >= read->end || !( *read->pos >= '0' && *read->pos <= '9' ) )
         return fail( read, "bad number" );

      while( read->pos < read->end && *read->pos >= '0' && *read->pos <= '9' )
         ++read->pos;
   }

   if( read->pos < read->end && ( *read->pos == 'e' || *read->pos == 'E' ) )
   {
      integer = 0;
      ++read->pos;
      if( read->pos < read->end && ( *read->pos == '+' || *read->pos == '-' ) )
         ++read->pos;

      if( read->pos >= read->end || !( *read->pos >= '0' && *read->pos <= '9' ) )
         return fail( read, "bad number" );

      while( read->pos < read->end && *read->pos >= '0' && *read->pos <= '9' )
         ++read->pos;
   }

   length = ( size_t )( read->pos - start );
   if( length >= sizeof( text ) )
      return fail( read, "number too long" );

   memcpy( text, start, length );
   text[length] = '\0';

   if( integer )
   {
      long long value;

      errno = 0;
      value = strtoll( text, NULL, 10 );
      if( errno == 0 )
      {
         ItemPutNInt( result, ( int64_t )value );
         return 1;
      }
   }

   ItemPutND( result, strtod( text, NULL ) );

   return 1;
}

static int readValue( JSON_READ *read, ITEM *result, int depth );

/* Read an array in brackets */
static int readArray( JSON_READ *read, ITEM *result, int depth )
{
   ++read->pos; /* [ */
   ArrayNew( result, 0 );
   space( read );

   if( read->pos < read->end && *read->pos == ']' )
   {
      ++read->pos;
      return 1;
   }

   while( 1 )
   {
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      if( !readValue( read, &value, depth + 1 ) )
         return 0;

      ArrayAdd( result, &value );

      space( read );
      if( read->pos < read->end && *read->pos == ',' )
      {
         ++read->pos;
         continue;
      }

      if( read->pos < read->end && *read->pos == ']' )
      {
         ++read->pos;
         return 1;
      }

      return fail( read, "expected , or ]" );
   }
}

/* Read an object in braces as a hash with the order of its keys */
static int readObject( JSON_READ *read, ITEM *result, int depth )
{
   ++read->pos; /* { */
   hashNew( result );
   space( read );

   if( read->pos < read->end && *read->pos == '}' )
   {
      ++read->pos;
      return 1;
   }

   while( 1 )
   {
      ITEM key __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      space( read );
      if( read->pos >= read->end || *read->pos != '"' )
         return fail( read, "expected a key in quotes" );

      if( !readString( read, &key ) )
         return 0;

      space( read );

      if( read->pos >= read->end || *read->pos != ':' )
         return fail( read, "expected :" );

      ++read->pos;
      if( !readValue( read, &value, depth + 1 ) )
         return 0;

      hashAdd( result, &key, &value );
      space( read );

      if( read->pos < read->end && *read->pos == ',' )
      {
         ++read->pos;
         continue;
      }

      if( read->pos < read->end && *read->pos == '}' )
      {
         ++read->pos;
         return 1;
      }

      return fail( read, "expected , or }" );
   }
}

/* Read any value */
static int readValue( JSON_READ *read, ITEM *result, int depth )
{
   if( depth > JSON_DEPTH )
      return fail( read, "nesting too deep" );

   space( read );
   if( read->pos >= read->end )
      return fail( read, "unexpected end" );

   switch( *read->pos )
   {
   case '{': return readObject( read, result, depth );
   case '[': return readArray( read, result, depth );
   case '"': return readString( read, result );
   case 't':
      if( !readWord( read, "true" ) )
         return 0;

      ItemPutL( result, 1 );
      return 1;
   case 'f':
      if( !readWord( read, "false" ) )
         return 0;

      ItemPutL( result, 0 );
      return 1;
   case 'n':
      if( !readWord( read, "null" ) )
         return 0;

      ItemClear( result );
      return 1;
   default:
      return readNumber( read, result );
   }
}

/* The value of a JSON text; 0 on error (see jsonError()) */
int jsonDecode( const char *text, size_t length, ITEM *result )
{
   JSON_READ read = { text, text, text + length };

   errorText[0] = '\0';

   /* A byte order mark before UTF-8 is skipped */
   if( length >= 3 && memcmp( text, "\xEF\xBB\xBF", 3 ) == 0 )
      read.pos += 3;

   if( !readValue( &read, result, 0 ) )
   {
      ItemClear( result );
      return 0;
   }

   space( &read );
   if( read.pos < read.end )
   {
      ItemClear( result );
      return fail( &read, "text after the value" );
   }

   return 1;
}
