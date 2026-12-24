/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: controls.c
 *
 */

#include "controls.h"

/* Evaluate a block of a control without arguments, its value is not used. Another value does nothing */
void controlEval( const ITEM *code )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CALL_CTX context = { 0 };

   if( !IS_BLOCK( code ) )
      return;

   ItemCopy( &block, code );
   evalBlock( &context, &result, &block, 0, NULL );
}

/* Evaluate a block with arguments into result, another value leaves result NIL */
void controlEvalInto( const ITEM *code, ITEM *result, int32_t argc, const ARG *args )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CALL_CTX context = { 0 };

   ItemClear( result );
   if( !IS_BLOCK( code ) )
      return;

   ItemCopy( &block, code );
   evalBlock( &context, result, &block, argc, args );
}

/* Return a text of a C object NIL for NULL, a text that the object takes from its owner */
void controlRetText( CALL_CTX *ctx, const char *text )
{
   if( text == NULL )
      ret( ctx );
   else
      retc( ctx, text );
}

/* The colors of SetColor() when the program did not change them */
#define CLASSES_SETCOLOR "W/N,N/W,N/N,N/N,N/W"

// A new colorSpec of an object: standard when SetColor() has its first colors, otherwise the
// colors of SetColor() at parts (from 1 a missing one is the first one), count of them
char *classesDefaultColor( const char *standard, const int *parts, int count )
{
   char   spec[ CLRSTR_LEN ];
   char   color[ CLRSTR_LEN * 4 ] = "";
   size_t used = 0;

   snprintf( spec, sizeof( spec ), "%s", SetColor( NULL ) );
   if( standard && strcmp( spec, CLASSES_SETCOLOR ) == 0 )
      return xstrdup( standard );

   for( int i = 0; i < count; ++i )
   {
      const char *p = spec;
      size_t      length;

      for( int part = 1; part < parts[ i ] && p; ++part )
      {
         p = strchr( p, ',' );
         if( p )
            ++p;
      }

      if( !p || *p == ',' || *p == 0 )
         p = spec;

      length = strcspn( p, "," );
      if( used + length + 2 > sizeof( color ) )
         break;

      if( used > 0 )
         color[ used++ ] = ',';

      memcpy( color + used, p, length );
      used += length;
      color[ used ] = 0;
   }

   return xstrdup( color );
}

// The number of characters of a UTF-8 text
int classesLength( const char *text )
{
   int length = 0;

   for( const unsigned char *p = ( const unsigned char * )text; *p; ++p )
      length += ( *p & 0xC0 ) != 0x80;

   return length;
}

// The number of characters of a caption, without the '&' of the accelerator key
int classesCaptionLength( const char *caption )
{
   const char *accel = strchr( caption, '&' );

   return classesLength( caption ) - IIF( accel && accel[ 1 ], 1, 0 );
}

// T: row, col is on the caption at capRow, capCol
xBool classesCaptionHit( const char *caption, int capRow, int capCol, int row, int col )
{
   return *caption && row == capRow && col >= capCol && col < capCol + classesCaptionLength( caption );
}

// T: a box string of "" (no box), 8 characters or 9 characters (with the fill character)
xBool classesBoxValid( const char *box )
{
   int length = classesLength( box );

   return length == 0 || length == 8 || length == 9;
}

// Where row, col is on the border of the box top, left, bottom, right: HTTOPLEFT, HTTOP...
// HTLEFT, HTNOWHERE inside the box or outside it
int classesFrameHit( int top, int left, int bottom, int right, int row, int col )
{
   if( row < top || row > bottom || col < left || col > right )
      return HTNOWHERE;

   if( row == top )
      return IIF( col == left, HTTOPLEFT, IIF( col == right, HTTOPRIGHT, HTTOP ) );

   if( row == bottom )
      return IIF( col == left, HTBOTTOMLEFT, IIF( col == right, HTBOTTOMRIGHT, HTBOTTOM ) );

   if( col == left )
      return HTLEFT;

   if( col == right )
      return HTRIGHT;

   return HTNOWHERE;
}

// The lower case letter or digit of an Alt key (K_ALT_A... K_ALT_Z, K_ALT_1... K_ALT_0); 0 for
// another key
char classesAltLetter( int key )
{
   if( key >= K_ALT_Q && key <= K_ALT_P )
      return "qwertyuiop"[ key - K_ALT_Q ];

   if( key >= K_ALT_A && key <= K_ALT_L )
      return "asdfghjkl"[ key - K_ALT_A ];

   if( key >= K_ALT_Z && key <= K_ALT_M )
      return "zxcvbnm"[ key - K_ALT_Z ];

   if( key >= K_ALT_1 && key <= K_ALT_0 )
      return "1234567890"[ key - K_ALT_1 ];

   return 0;
}

// T: the key is the character after '&' in the caption, upper or lower case
xBool classesIsAccel( const char *caption, int key )
{
   const char *accel = strchr( caption, '&' );
   const char *text = GtKeyChar( key );
   size_t      offset = 0;
   uint32_t    letter;
   uint32_t    wanted;

   if( !accel || !accel[ 1 ] || !*text )
      return F;

   utf8Decode( text, strlen( text ), &offset, &wanted );
   offset = 0;
   utf8Decode( accel + 1, strlen( accel + 1 ), &offset, &letter );

   return transformUpper( letter ) == transformUpper( wanted );
}

// The character index (from 0) of a UTF-8 text into out, which has room for 5 bytes "" past the
// end
void classesCharAt( const char *text, int index, char *out )
{
   const unsigned char *p = ( const unsigned char * )text;
   int                  size = 0;

   for( ; *p && index > 0; --index )
   {
      ++p;
      while( ( *p & 0xC0 ) == 0x80 )
         ++p;
   }

   if( *p )
   {
      out[ size++ ] = ( char )*p;
      while( size < 4 && ( p[ size ] & 0xC0 ) == 0x80 )
      {
         out[ size ] = ( char )p[ size ];
         ++size;
      }
   }

   out[ size ] = 0;
}

// The color index (from 1) of spec into color, or the first one when there is no such color
const char *classesColor( const char *spec, int index, char *color, size_t size )
{
   const char *p = spec;
   size_t      length;

   for( int i = 1; i < index && p; ++i )
   {
      p = strchr( p, ',' );
      if( p )
         ++p;
   }

   if( !p || *p == ',' || *p == 0 )
      p = spec;

   length = strcspn( p, "," );
   length = IIF( length < size - 1, length, size - 1 );
   memcpy( color, p, length );
   color[ length ] = 0;

   return color;
}

// Write text at row, col in color
void classesWrite( int row, int col, const char *text, const char *color )
{
   SetPos( row, col );
   DispOut( text, color );
}

// Write a caption at row, col in color without its '&' the accelerator letter in accelColor,
// or in color when accelColor is NULL
void classesDrawCaption( int row, int col, const char *caption, const char *color, const char *accelColor )
{
   const char *accel = strchr( caption, '&' );
   char       *plain;
   size_t      before;
   char        letter[ 5 ];

   if( !accel || !accel[ 1 ] )
   {
      classesWrite( row, col, caption, color );
      return;
   }

   before = ( size_t )( accel - caption );
   plain = xgrab( strlen( caption ) );
   memcpy( plain, caption, before );
   strcpy( plain + before, accel + 1 );
   classesWrite( row, col, plain, color );
   if( accelColor )
   {
      classesCharAt( accel + 1, 0, letter );
      plain[ before ] = 0;
      classesWrite( row, col + classesLength( plain ), letter, accelColor );
   }

   xfree( plain );
}

// Replace the text of field with a copy of text, or of standard when text is NULL the copy is
// made first, so text may be the old value
void classesText( char **field, const char *text, const char *standard )
{
   const char *source = IIF( text, text, standard );
   char       *copy = source ? xstrdup( source ) : NULL;

   xfree( *field );
   *field = copy;
}
