/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: screen.c
 *
 */

#include "classes.h"
#include "private.h"
#include "operators.h"
#include "platform.h"
#include "screen.h"
#include "statements.h"
#include "terminal.h"

#include "../../include/xdev/fileio.ch"
#include "../../include/xdev/inkey.ch"
#include "../../include/xdev/set.ch"
#include "../../include/xdev/setcurs.ch"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* SetKey(): the action and the condition of one key */
typedef struct
{
   int key;
   ITEM action;
   ITEM condition;
} SETKEY;

/* The keys of SetKey() */
static SETKEY *setKeys;
static size_t setKeyCount;

/* ---------------------------------------------------------------------------------------------
   AChoice()
   --------------------------------------------------------------------------------------------- */

/* Is item index available? A logical value or a block in alSelectableItems decides, anything
   else, or no such element, means available */
int achoiceSelectable( CALL_CTX *ctx, const ITEM *selectable, int64_t index )
{
   const ITEM *element;

   if( selectable == NULL || IS_NIL( selectable ) )
      return 1;

   if( IS_LOGICAL( selectable ) )
      return ItemGetL( selectable );

   if( !IS_ARRAY( selectable ) || index > ArrayLen( selectable ) )
      return 1;

   element = ArrayGetItemPtr( selectable, ( size_t )index );
   if( IS_LOGICAL( element ) )
      return ItemGetL( element );

   if( IS_BLOCK( element ) )
   {
      ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      ItemCopy( &block, element );
      evalBlock( ctx, &result, &block, 0, NULL );

      return IS_LOGICAL( &result ) && ItemGetL( &result );
   }

   return 1;
}

/* The first available item from index on, moving by step, 0 when there is none */
int64_t achoiceFind( CALL_CTX *ctx, const ITEM *selectable, int64_t count, int64_t index, int step )
{
   for( ; index >= 1 && index <= count; index += step )
   {
      if( achoiceSelectable( ctx, selectable, index ) )
         return index;
   }

   return 0;
}

/* Release the line buffer of achoiceDraw(), also when a block of alSelectableItems fails */
static void achoiceLineFree( char **line )
{
   xfree( *line );
}

/* The window rows, items from first on, the current item in the enhanced color, unavailable
   items in the unselected color */
void achoiceDraw( CALL_CTX *ctx, const ITEM *items, const ITEM *selectable, int64_t count, int64_t first,
                  int64_t current, const unsigned short rect[4] )
{
   int width = rect[3] - rect[1] + 1;
   int rows = rect[2] - rect[0] + 1;
   char *line __attribute__( ( cleanup( achoiceLineFree ) ) ) = ( char * )xgrab( ( size_t )width * 4 + 1 + ( size_t )rows );
   char *unavailable = line + ( size_t )width * 4 + 1;
   int row;

   /* The blocks of alSelectableItems run before the display is held: an error in a block must not skip gtDispEnd() */
   for( row = 0; row < rows; ++row )
   {
      int64_t index = first + row;

      unavailable[row] = index <= count && index != current && !achoiceSelectable( ctx, selectable, index );
   }

   gtDispBegin();
   for( row = 0; row < rows; ++row )
   {
      int64_t index = first + row;
      const ITEM *item = ArrayGetItemPtr( items, ( size_t )index );
      size_t size = 0;
      size_t chars = 0;
      int color = 0;

      /* A block may have changed the array: only an element that is still a string is drawn */
      if( index <= count && item != NULL && IS_STRING( item ) )
      {
         size = utf8Offset( item->u.string.data, item->u.string.len, ( size_t )width );
         chars = utf8Length( item->u.string.data, size );
         memcpy( line, item->u.string.data, size );

         if( index == current )
            color = 1;
         else if( unavailable[row] )
            color = 4;
      }

      memset( line + size, ' ', ( size_t )width - chars );
      size += ( size_t )width - chars;
      gtColorSelect( ( unsigned short )color );
      gtWriteAt( ( unsigned short )( rect[0] + row ), rect[1], ( unsigned char * )line, ( unsigned short )size );
   }

   gtColorSelect( 0 );
   gtDispEnd();
}

/* Call the user block with the mode, the current item and its window row, the result is its answer */
int achoiceUser( CALL_CTX *ctx, const ITEM *userBlock, int mode, int64_t current, int64_t first )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM modeItem = { IT_INTEGER, { .integer = mode } };
   ITEM currentItem = { IT_INTEGER, { .integer = current } };
   ITEM rowItem = { IT_INTEGER, { .integer = current - first } };
   ARG args[3] = { { &modeItem, 0 }, { &currentItem, 0 }, { &rowItem, 0 } };

   ItemCopy( &block, userBlock );
   evalBlock( ctx, &result, &block, 3, args );

   return IIF( IS_NUMERIC( &result ), ItemGetNI( &result ), 2 );
}

/* ---------------------------------------------------------------------------------------------
   Colors and screen areas
   --------------------------------------------------------------------------------------------- */

/* The color argument n: a color attribute or a color string such as "W+/B", def without it */
int colorArg( CALL_CTX *ctx, int n, int def )
{
   int color;

   if( ARG_ISNUM( ctx, n ) )
      return parni( ctx, n ) & 0xFF;

   if( ARG_ISCHAR( ctx, n ) )
   {
      color = gtColorToN( parc( ctx, n ) );
      return IIF( color < 0, def, color );
   }

   return def;
}

/* The area from arguments 1 to 4, the top left corner defaults to 0, 0 or, with fromCursor, to the
   cursor, the bottom right corner to the end of the screen */
void screenRange( CALL_CTX *ctx, unsigned short rect[4], int ordered, int fromCursor )
{
   unsigned short max[2] = { gtMaxRow(), gtMaxCol() };
   unsigned short start[2] = { 0, 0 };
   int i;

   if( fromCursor )
      gtGetPos( &start[0], &start[1] );

   for( i = 0; i < 4; ++i )
   {
      int64_t limit = max[i % 2];
      int64_t value = parnintdef( ctx, i + 1, IIF( i < 2, start[i], limit ) );

      if( value < 0 )
         value = 0;
      else if( value > limit )
         value = limit;

      rect[i] = ( unsigned short )value;
   }

   if( ordered )
   {
      for( i = 0; i < 2; ++i )
      {
         if( rect[i] > rect[i + 2] )
         {
            unsigned short swap = rect[i];

            rect[i] = rect[i + 2];
            rect[i + 2] = swap;
         }
      }
   }
}

/* A screen cell character argument: the first UTF-8 character of a string or a code point, a cell holds
   16 bits, so a character above U+FFFF becomes U+FFFD */
int cellChar( CALL_CTX *ctx, int n, int def )
{
   uint32_t code = ucodeArg( ctx, n, ( uint32_t )def );

   return IIF( code > 0xFFFF, 0xFFFD, ( int )code );
}

/* Fill a screen area with one color and one character */
void screenFill( int top, int left, int bottom, int right, int color, int character )
{
   int row, col;

   for( row = top; row <= bottom; ++row )
   {
      for( col = left; col <= right; ++col )
         gtPutCell( row, col, color, 0, ( uint16_t )character );
   }

   gtFlush();
}

/* The shadow of a box: two columns on the right and one row below, moved by one row and two columns
   the cells keep their characters and take the color */
void screenShadow( int top, int left, int bottom, int right, int color )
{
   int row, col, cellColor;
   uint8_t attr;
   uint16_t character;

   for( row = top + 1; row <= bottom + 1; ++row )
   {
      for( col = IIF( row > bottom, left + 2, right + 1 ); col <= right + 2; ++col )
      {
         if( gtGetCell( row, col, &cellColor, &attr, &character ) )
            gtPutCell( row, col, color, attr, character );
      }
   }

   gtFlush();
}

/* The cells of an area with oldColor, or all of them when oldColor is -1, take newColor */
static void screenRecolor( int top, int left, int bottom, int right, int newColor, int oldColor )
{
   int row, col, color;
   uint8_t attr;
   uint16_t character;

   for( row = top; row <= bottom; ++row )
   {
      for( col = left; col <= right; ++col )
      {
         if( gtGetCell( row, col, &color, &attr, &character ) && ( oldColor < 0 || color == oldColor ) )
            gtPutCell( row, col, newColor, attr, character );
      }
   }

   gtFlush();
}

/* A key code or the characters of a string put at the end of the keyboard buffer */
static void screenKeyPutValue( const ITEM *value )
{
   uint32_t *codes;
   size_t count, i;

   if( IS_NUMERIC( value ) )
      inkeyPut( ItemGetNI( value ) );

   if( !IS_STRING( value ) )
      return;

   codes = ucodes( value->u.string.data, value->u.string.len, &count );
   for( i = 0; i < count; ++i )
   {
      if( codes[i] >= UCODE_BYTE )
         codes[i] = 0xFFFD;

      inkeyPut( IIF( codes[i] < 128, ( int )codes[i], ( int )INKEY_NEW_UNICODE( codes[i] ) ) );
   }

   xfree( codes );
}

/* The index of a key in the SetKey() list, setKeyCount when the key has no action */
static size_t setKeyFind( int key )
{
   size_t index;

   for( index = 0; index < setKeyCount && setKeys[index].key != key; ++index )
      ;

   return index;
}

/* A key gets an action and a condition, an action that is not a block releases the key */
static void setKeyPut( int key, const ITEM *action, const ITEM *condition )
{
   ITEM nil = ITEM_NIL_INIT;
   size_t index = setKeyFind( key );

   if( action == NULL || !IS_BLOCK( action ) )
   {
      if( index < setKeyCount )
      {
         ItemClear( &setKeys[index].action );
         ItemClear( &setKeys[index].condition );
         setKeys[index] = setKeys[--setKeyCount];
      }

      return;
   }

   if( index == setKeyCount )
   {
      setKeys = ( SETKEY * )xrealloc( setKeys, ( setKeyCount + 1 ) * sizeof( SETKEY ) );
      setKeys[index].key = key;
      setKeys[index].action = nil;
      setKeys[index].condition = nil;
      ++setKeyCount;
   }

   ItemCopy( &setKeys[index].action, action );
   if( condition != NULL && IS_BLOCK( condition ) )
      ItemCopy( &setKeys[index].condition, condition );
   else
      ItemClear( &setKeys[index].condition );
}

/* All keys released */
static void setKeyRelease( void )
{
   while( setKeyCount > 0 )
   {
      --setKeyCount;
      ItemClear( &setKeys[setKeyCount].action );
      ItemClear( &setKeys[setKeyCount].condition );
   }
}

/* The SetKey() list as an array of { nKey, bAction, bCondition | NIL } */
static void setKeyList( ITEM *result )
{
   size_t i;

   ArrayNew( result, ( int64_t )setKeyCount );
   for( i = 0; i < setKeyCount; ++i )
   {
      ITEM entry __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      ArrayNew( &entry, 3 );
      ArraySetNInt( &entry, 1, setKeys[i].key );
      ArraySet( &entry, 2, &setKeys[i].action );
      ArraySet( &entry, 3, &setKeys[i].condition );
      ArraySet( result, i + 1, &entry );
   }
}

/* The SetKey() list replaced by an array of setKeyList(), 0 and no change when the array has another form */
static int setKeyRestore( const ITEM *list )
{
   int64_t count = ArrayLen( list );
   int64_t i;
   const ITEM *entry;
   const ITEM *condition;
   int valid;

   for( i = 1; i <= count; ++i )
   {
      entry = ArrayGetItemPtr( list, ( size_t )i );
      valid = IS_ARRAY( entry ) && ArrayLen( entry ) >= 2;
      if( !valid || !IS_NUMERIC( ArrayGetItemPtr( entry, 1 ) ) || !IS_BLOCK( ArrayGetItemPtr( entry, 2 ) ) )
         return 0;
   }

   setKeyRelease();
   for( i = 1; i <= count; ++i )
   {
      entry = ArrayGetItemPtr( list, ( size_t )i );
      condition = IIF( ArrayLen( entry ) >= 3, ArrayGetItemPtr( entry, 3 ), NULL );
      setKeyPut( ItemGetNI( ArrayGetItemPtr( entry, 1 ) ), ArrayGetItemPtr( entry, 2 ), condition );
   }

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   DispOut()
   --------------------------------------------------------------------------------------------- */

/* DispOut(): the value formatted with the picture, in the color of argument colorArg when given */
void dispOut( CALL_CTX *ctx, int valueArg, const char *pic, size_t picLen, int colorArg )
{
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   unsigned char colors[CLRSTR_LEN];
   uint32_t rgb[2];
   int colored = ARG_ISCHAR( ctx, colorArg );
   int extended = 0;
   size_t len;

   transform( &text, paritem( ctx, valueArg ), pic, picLen );

   if( colored )
      extended = colorEnter( parc( ctx, colorArg ), colors, rgb );

   len = IIF( text.u.string.len > USHRT_MAX, USHRT_MAX, text.u.string.len );
   gtWrite( ( unsigned char * )text.u.string.data, ( unsigned short )len );

   if( colored )
      colorLeave( colors, rgb, extended );

   ret( ctx );
}

/* 0 with error 1901 when the screen does not show 24-bit colors */
int trueColorCheck( CALL_CTX *ctx, const char *name )
{
   if( !gtActive() || !gtHasTrueColor() )
   {
      errorRaiseNamed( ctx->result, 1901, name );
      return 0;
   }

   return 1;
}

/* The 24-bit color 0xRRGGBB of an argument, 0 with error 1102 when it is not one */
int rgbArg( CALL_CTX *ctx, int argument, const char *name, uint32_t *rgb )
{
   if( !ARG_ISNUM( ctx, argument ) || parnd( ctx, argument ) < 0 || parnd( ctx, argument ) > 0xFFFFFF )
   {
      errorRaiseNamed( ctx->result, 1102, name );
      return 0;
   }

   *rgb = ( uint32_t )parnint( ctx, argument );

   return 1;
}

/* DispOutExt(): the first argument formatted with the picture, in 24-bit foreground and background colors */
void dispOutExt( CALL_CTX *ctx, const char *pic, size_t picLen, int foregroundArg, int backgroundArg,
                 const char *name )
{
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   uint32_t foreground, background;
   size_t len;

   if( !rgbArg( ctx, foregroundArg, name, &foreground ) || !rgbArg( ctx, backgroundArg, name, &background ) )
      return;

   transform( &text, paritem( ctx, 1 ), pic, picLen );
   len = IIF( text.u.string.len > USHRT_MAX, USHRT_MAX, text.u.string.len );
   gtWriteExt( ( unsigned char * )text.u.string.data, ( unsigned short )len, foreground, background );

   ret( ctx );
}

/* DevOutExt() and DevOutPictExt(): DispOutExt(), or the printer with SET DEVICE TO PRINTER. The colors are
   checked there too, the printer does not use them */
void devOutExt( CALL_CTX *ctx, const char *pic, size_t picLen, int foregroundArg, int backgroundArg,
                const char *name )
{
   uint32_t color;

   if( !printerDevice() )
      dispOutExt( ctx, pic, picLen, foregroundArg, backgroundArg, name );
   else if( rgbArg( ctx, foregroundArg, name, &color ) && rgbArg( ctx, backgroundArg, name, &color ) )
      printerOutCall( ctx, pic, picLen, name );
}

/* ---------------------------------------------------------------------------------------------
   Color strings
   --------------------------------------------------------------------------------------------- */

/* Find the nth color value of a comma separated color string, 0 when there is none */
int colorPair( const char *text, size_t length, int64_t n, size_t *start, size_t *pairLength )
{
   size_t offset = 0;
   int64_t pair = 1;

   if( n < 1 )
      return 0;

   while( pair < n )
   {
      const char *comma = ( const char * )memchr( text + offset, ',', length - offset );

      if( comma == NULL )
         return 0;

      offset = ( size_t )( comma - text ) + 1;
      ++pair;
   }

   *start = offset;
   *pairLength = 0;
   while( offset + *pairLength < length && text[offset + *pairLength] != ',' )
      ++*pairLength;

   return 1;
}

/* The foreground and background colors exchanged, high intensity and blinking stay where they are */
int colorInvert( int color )
{
   return ( ( color & 0x07 ) << 4 ) | ( ( color >> 4 ) & 0x07 ) | ( color & 0x88 );
}

/* ---------------------------------------------------------------------------------------------
   Screen functions of the API
   --------------------------------------------------------------------------------------------- */

/* Accept(): read a line of keyboard input, target of the ACCEPT command */
void screenAccept( CALL_CTX *ctx )
{
   char result[256];
   char text[4];
   size_t length = 0;
   size_t count;
   int key = 0;

   if( pcount( ctx ) >= 1 )
      consoleOut( ctx, 1, 0 );

   while( inkeyKeyStd( key ) != K_ENTER )
   {
      key = inkey( 1, 0.0, INKEY_KEYBOARD | INKEY_EXT );
      if( inkeyKeyStd( key ) == K_BS || inkeyKeyStd( key ) == K_LEFT )
      {
         if( length > 0 )
         {
            do
               --length;
            while( length > 0 && ( ( unsigned char )result[length] & 0xC0 ) == 0x80 );
            gtWriteCon( "\b", 1 );
         }
      }
      else if( ( count = inkeyKeyText( key, text ) ) > 0 && length + count < sizeof( result ) )
      {
         memcpy( result + length, text, count );
         length += count;
         gtWriteCon( text, count );
      }
   }

   retclen( ctx, result, length );
}

/* AChoice(): execute a pop-up menu */
void screenAChoice( CALL_CTX *ctx )
{
   const ITEM *items = paritem( ctx, 5 );
   const ITEM *selectable = IIF( ARG_ISNIL( ctx, 6 ), NULL, paritem( ctx, 6 ) );
   const ITEM *userBlock = IIF( ARG_ISBLOCK( ctx, 7 ), paritem( ctx, 7 ), NULL );
   unsigned short rect[4] = { 0, 0, 0, 0 };
   unsigned short max[2] = { gtMaxRow(), gtMaxCol() };
   int64_t count = 0;
   int64_t height, first, current, next, maxFirst, last;
   int i, key, action;

   for( i = 0; i < 4; ++i )
   {
      int64_t value = parnint( ctx, i + 1 );

      if( value < 0 )
         value = 0;
      else if( value > max[i % 2] )
         value = max[i % 2];

      rect[i] = ( unsigned short )value;
   }

   if( rect[0] > rect[2] || rect[1] > rect[3] )
   {
      retni( ctx, 0 );
      return;
   }

   height = rect[2] - rect[0] + 1;

   /* The menu ends at the first element that is not a string */
   while( count < ArrayLen( items ) && IS_STRING( ArrayGetItemPtr( items, ( size_t )count + 1 ) ) )
      ++count;

   current = parnintdef( ctx, 8, 1 );
   if( current < 1 || current > count || !achoiceSelectable( ctx, selectable, current ) )
      current = achoiceFind( ctx, selectable, count, 1, 1 );

   maxFirst = IIF( count - height + 1 > 1, count - height + 1, 1 );
   first = IIF( ARG_ISNUM( ctx, 9 ), current - parnint( ctx, 9 ), current );
   if( first < 1 )
      first = 1;
   else if( first > maxFirst )
      first = maxFirst;

   if( current == 0 )
   {
      achoiceDraw( ctx, items, selectable, count, first, 0, rect );
      if( userBlock != NULL )
         achoiceUser( ctx, userBlock, 4, 0, first );

      retni( ctx, 0 );
      return;
   }

   for( ;; )
   {
      /* Keep the current item inside the window */
      if( current < first )
         first = current;
      else if( current > first + height - 1 )
         first = current - height + 1;

      achoiceDraw( ctx, items, selectable, count, first, current, rect );

      action = 2;
      if( userBlock != NULL && inkeyNext( INKEY_KEYBOARD ) == 0 )
         action = achoiceUser( ctx, userBlock, 0, current, first );

      if( action == 2 )
      {
         int mode = -1;

         key = inkey( 1, 0, INKEY_KEYBOARD );
         switch( key )
         {
         case K_UP:
            next = achoiceFind( ctx, selectable, count, current - 1, -1 );
            if( next )
               current = next;
            else
               mode = 1;
            break;

         case K_DOWN:
            next = achoiceFind( ctx, selectable, count, current + 1, 1 );
            if( next )
               current = next;
            else
               mode = 2;
            break;

         case K_CTRL_HOME:
            next = achoiceFind( ctx, selectable, count, first, 1 );
            current = IIF( next && next < first + height, next, current );
            break;

         case K_CTRL_END:
            last = IIF( first + height - 1 < count, first + height - 1, count );
            next = achoiceFind( ctx, selectable, count, last, -1 );
            current = IIF( next >= first, next, current );
            break;

         case K_PGUP:
            next = achoiceFind( ctx, selectable, count, IIF( current - height > 1, current - height, 1 ), 1 );
            if( next && next < current )
            {
               first = IIF( first - height > 1, first - height, 1 );
               current = next;
            }
            else
               mode = 1;
            break;

         case K_PGDN:
            last = IIF( current + height < count, current + height, count );
            next = achoiceFind( ctx, selectable, count, last, -1 );
            if( next && next > current )
            {
               first = IIF( first + height < maxFirst, first + height, maxFirst );
               current = next;
            }
            else
               mode = 2;
            break;

         case K_CTRL_PGUP:
            current = achoiceFind( ctx, selectable, count, 1, 1 );
            break;

         case K_CTRL_PGDN:
            current = achoiceFind( ctx, selectable, count, count, -1 );
            break;

         default:
            if( userBlock != NULL )
               mode = 3;
            else if( key == K_HOME )
               current = achoiceFind( ctx, selectable, count, 1, 1 );
            else if( key == K_END )
               current = achoiceFind( ctx, selectable, count, count, -1 );
            else if( key == K_ENTER )
            {
               retnint( ctx, current );
               return;
            }
            else if( key == K_ESC || key == K_LEFT || key == K_RIGHT )
            {
               retni( ctx, 0 );
               return;
            }
            else
               action = 3;
            break;
         }

         if( mode >= 0 && userBlock != NULL )
            action = achoiceUser( ctx, userBlock, mode, current, first );
      }

      if( action == 0 )
      {
         retni( ctx, 0 );
         return;
      }

      if( action == 1 )
      {
         retnint( ctx, current );
         return;
      }

      if( action == 3 )
      {
         /* The next available item that starts with the last key, wrapping around */
         int lastKey = inkeyLast( INKEY_KEYBOARD );

         for( next = 1; next <= count; ++next )
         {
            int64_t index = ( current + next - 1 ) % count + 1;
            const ITEM *item = ArrayGetItemPtr( items, ( size_t )index );

            if( !inkeyStartsWith( lastKey, item->u.string.data, item->u.string.len ) )
               continue;

            if( achoiceSelectable( ctx, selectable, index ) )
            {
               current = index;
               break;
            }
         }
      }
   }
}

/* A copy of a text in which a semicolon is another character, as in xBase: a line end in Alert(), Enter in Keyboard() */
static char *screenSemicolon( const char *text, size_t length, char character )
{
   char *copy = ( char * )xgrab( length + 1 );

   for( size_t i = 0; i < length; ++i )
      copy[i] = IIF( text[i] == ';', character, text[i] );

   copy[length] = 0;

   return copy;
}

/* Alert(): display a simple modal dialog box, the result is the number of the chosen option */
void screenAlert( CALL_CTX *ctx )
{
   ITEM message __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM *text = ( ITEM * )paritem( ctx, 1 );
   ITEM *options = IIF( ARG_ISARRAY( ctx, 2 ), ( ITEM * )paritem( ctx, 2 ), NULL );
   int normal = IIF( ARG_ISCHAR( ctx, 3 ), gtColorToN( parc( ctx, 3 ) ), -1 );
   int high = ( ( normal & 0x07 ) << 4 ) | ( ( normal >> 4 ) & 0x07 );

   if( normal < 0 )
   {
      normal = 0x4F;
      high = 0x1F;
   }

   /* A semicolon separates the lines of the message, as in xBase, the core of the screen takes a line end */
   if( ARG_ISCHAR( ctx, 1 ) )
   {
      size_t length = parclen( ctx, 1 );

      text = ItemPutCLPtr( &message, screenSemicolon( parc( ctx, 1 ), length, '\n' ), length );
   }

   retni( ctx, gtAlert( text, options, normal, high, parnd( ctx, 4 ) ) );
}

/* Keyboard(): the text comes as keys in place of the waiting ones, a semicolon is Enter, as in xBase */
void screenKeyboard( CALL_CTX *ctx )
{
   inkeyReset();
   if( ARG_ISCHAR( ctx, 1 ) )
   {
      size_t length = parclen( ctx, 1 );
      char *text = screenSemicolon( parc( ctx, 1 ), length, '\r' );

      inkeySetText( text, length, 0 );
      xfree( text );
   }
}

/* ClrArea(): an area of the screen takes one color, the characters stay */
void screenClrArea( CALL_CTX *ctx )
{
   unsigned short rect[4];

   screenRange( ctx, rect, 1, 0 );
   screenRecolor( rect[0], rect[1], rect[2], rect[3], colorArg( ctx, 5, clearColor ), -1 );
   ret( ctx );
}

/* Cls(): clear the screen with the character of SetClearB() and move the cursor to the top left corner.
   The color is the one of SetClearA(), or the current color when the program has not set it */
void screenCls( CALL_CTX *ctx )
{
   ITEM color = ITEM_NIL_INIT;
   ITEM fill = ITEM_NIL_INIT;

   ItemPutNI( &color, clearColor );
   ItemPutNI( &fill, clearChar );
   gtScrollEx( 0, 0, gtMaxRow(), gtMaxCol(), 0, 0, IIF( clearColorSet, &color, NULL ), &fill );
   gtSetPos( 0, 0 );
   ret( ctx );
}

/* ColorIndex(): the color value at a position from 0 of a color string, without the spaces around it */
void screenColorIndex( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   int64_t index = parnint( ctx, 2 );
   size_t start, length;

   if( index < 0 || !colorPair( text, parclen( ctx, 1 ), index + 1, &start, &length ) )
   {
      retc( ctx, "" );
      return;
   }

   while( length > 0 && text[start] == ' ' )
   {
      ++start;
      --length;
   }

   while( length > 0 && text[start + length - 1] == ' ' )
      --length;

   retclen( ctx, text + start, length );
}

/* ColorRepl(): the cells of the whole screen with xOldAttr, or all of them, take xNewAttr */
void screenColorRepl( CALL_CTX *ctx )
{
   screenRecolor( 0, 0, gtMaxRow(), gtMaxCol(), colorArg( ctx, 1, clearColor ), colorArg( ctx, 2, -1 ) );
   retc( ctx, "" );
}

/* ColorWin(): replace a color attribute in a screen area */
void screenColorWin( CALL_CTX *ctx )
{
   unsigned short rect[4];

   screenRange( ctx, rect, 1, 1 );
   screenRecolor( rect[0], rect[1], rect[2], rect[3], colorArg( ctx, 5, clearColor ), colorArg( ctx, 6, -1 ) );
   retc( ctx, "" );
}

/* DispBox(): display a box on the screen */
void screenDispBox( CALL_CTX *ctx )
{
   unsigned short top = ( unsigned short )parni( ctx, 1 );
   unsigned short left = ( unsigned short )parni( ctx, 2 );
   unsigned short bottom = ( unsigned short )parni( ctx, 3 );
   unsigned short right = ( unsigned short )parni( ctx, 4 );
   unsigned char colors[CLRSTR_LEN];
   uint32_t rgb[2];
   int colored = ARG_ISCHAR( ctx, 6 );
   int extended = 0;

   if( colored )
      extended = colorEnter( parc( ctx, 6 ), colors, rgb );

   if( ARG_ISCHAR( ctx, 5 ) )
      gtBox( top, left, bottom, right, ( unsigned char * )parc( ctx, 5 ) );
   else if( parnidef( ctx, 5, 1 ) == 2 )
      gtBoxD( top, left, bottom, right );
   else
      gtBoxS( top, left, bottom, right );

   if( colored )
      colorLeave( colors, rgb, extended );

   ret( ctx );
}

/* DispBoxExt(): display a box on the screen in 24-bit foreground and background colors */
void screenDispBoxExt( CALL_CTX *ctx, uint32_t foreground, uint32_t background )
{
   unsigned short top, left, bottom, right;

   top = ( unsigned short )parni( ctx, 1 );
   left = ( unsigned short )parni( ctx, 2 );
   bottom = ( unsigned short )parni( ctx, 3 );
   right = ( unsigned short )parni( ctx, 4 );
   if( ARG_ISCHAR( ctx, 5 ) )
      gtBoxExt( top, left, bottom, right, ( unsigned char * )parc( ctx, 5 ), foreground, background );
   else if( parnidef( ctx, 5, 1 ) == 2 )
      gtBoxDExt( top, left, bottom, right, foreground, background );
   else
      gtBoxSExt( top, left, bottom, right, foreground, background );

   ret( ctx );
}

/* DispOutAt(): display a value on the screen at a certain position */
void screenDispOutAt( CALL_CTX *ctx )
{
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   unsigned char colors[CLRSTR_LEN];
   uint32_t rgb[2];
   unsigned short savedRow, savedCol;
   unsigned short row, col, length;
   int colored;
   int extended = 0;

   colored = ARG_ISCHAR( ctx, 4 );
   if( colored )
      extended = colorEnter( parc( ctx, 4 ), colors, rgb );

   transform( &text, paritem( ctx, 3 ), "", 0 );
   gtGetPos( &savedRow, &savedCol );
   row = ( unsigned short )parni( ctx, 1 );
   col = ( unsigned short )parni( ctx, 2 );
   length = ( unsigned short )IIF( text.u.string.len > USHRT_MAX, USHRT_MAX, text.u.string.len );
   gtWriteAt( row, col, ( unsigned char * )text.u.string.data, length );
   if( !parldef( ctx, 5, dispOutAtSetPos ) )
      gtSetPos( savedRow, savedCol );

   if( colored )
      colorLeave( colors, rgb, extended );

   ret( ctx );
}

/* DispOutAtExt(): display a value at a position in 24-bit foreground and background colors */
void screenDispOutAtExt( CALL_CTX *ctx, uint32_t foreground, uint32_t background )
{
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   unsigned short row, col, length;
   int setPos;

   transform( &text, paritem( ctx, 3 ), "", 0 );
   row = ( unsigned short )parni( ctx, 1 );
   col = ( unsigned short )parni( ctx, 2 );
   length = ( unsigned short )IIF( text.u.string.len > USHRT_MAX, USHRT_MAX, text.u.string.len );
   setPos = parldef( ctx, 6, dispOutAtSetPos );
   gtWriteAtExt( row, col, ( unsigned char * )text.u.string.data, length, foreground, background, setPos );
   ret( ctx );
}

/* GtSetKeyFilter(), GtSetKeyRead() and GtSetResizeCallback(): a new block of the setting, without a block the old one is removed */
void screenGtSetBlock( CALL_CTX *ctx, int type )
{
   ITEM block = ITEM_NIL_INIT;
   ITEM previous = ITEM_NIL_INIT;

   gtInfo( type, IIF( ARG_ISBLOCK( ctx, 1 ), ( ITEM * )paritem( ctx, 1 ), &block ), NULL, &previous );
   ItemClear( &previous );
   ret( ctx );
}

/* KeyPut(): a key code, the characters of a string or the values of an array put at the end of the buffer */
void screenKeyPut( CALL_CTX *ctx )
{
   const ITEM *keys = paritem( ctx, 1 );
   int64_t i;

   if( IS_ARRAY( keys ) )
   {
      for( i = 1; i <= ArrayLen( keys ); ++i )
         screenKeyPutValue( ArrayGetItemPtr( keys, ( size_t )i ) );
   }
   else
      screenKeyPutValue( keys );

   ret( ctx );
}

/* RestScreen(): display a saved screen region to a specified location */
void screenRestScreen( CALL_CTX *ctx )
{
   unsigned short rect[4];

   screenRange( ctx, rect, 1, 0 );
   size_t size;

   gtRectSize( rect[0], rect[1], rect[2], rect[3], &size );
   ARGCHECK( ctx, parclen( ctx, 5 ) >= size, "RESTSCREEN" );
   gtRest( rect[0], rect[1], rect[2], rect[3], ( void * )parc( ctx, 5 ) );
   ret( ctx );
}

/* RestSetKey(): the SetKey() list from an array of SaveSetKey(), .F. and no change for another form */
void screenRestSetKey( CALL_CTX *ctx )
{
   retl( ctx, setKeyRestore( paritem( ctx, 1 ) ) );
}

/* SaveScreen(): save a screen region for later display */
void screenSaveScreen( CALL_CTX *ctx )
{
   unsigned short rect[4];

   screenRange( ctx, rect, 1, 0 );
   size_t size;

   gtRectSize( rect[0], rect[1], rect[2], rect[3], &size );
   char *buffer = ( char * )xgrab( size + 1 );

   gtSave( rect[0], rect[1], rect[2], rect[3], buffer );
   buffer[size] = '\0';
   retclen_buffer( ctx, buffer, size );
}

/* Scroll(): scroll a screen region up or down, right or left */
void screenScroll( CALL_CTX *ctx )
{
   unsigned short rect[4];
   int64_t rows = parnintdef( ctx, 5, 0 );
   int64_t cols = parnintdef( ctx, 6, 0 );
   int height = ( int )gtMaxRow() + 1;
   int width = ( int )gtMaxCol() + 1;
   const ITEM *color = paritem( ctx, 7 );
   const ITEM *fill = paritem( ctx, 8 );

   screenRange( ctx, rect, 0, 0 );

   /* The shift is limited to the size of the screen */
   if( rows > height )
      rows = height;
   else if( rows < -height )
      rows = -height;

   if( cols > width )
      cols = width;
   else if( cols < -width )
      cols = -width;

   gtScrollEx( rect[0], rect[1], rect[2], rect[3], ( int )rows, ( int )cols, color, fill );
   ret( ctx );
}

/* SetClrPair(): replace a color value in a color string */
void screenSetClrPair( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 );
   const char *color = parc( ctx, 3 );
   size_t colorSize = parclen( ctx, 3 );
   size_t start, pairLength, size;
   char *result;

   /* A color string without the nth color value gives "" */
   if( !colorPair( text, length, parnint( ctx, 2 ), &start, &pairLength ) )
   {
      retc( ctx, "" );
      return;
   }

   size = length - pairLength + colorSize;
   result = ( char * )xgrab( size + 1 );
   memcpy( result, text, start );
   memcpy( result + start, color, colorSize );
   memcpy( result + start + colorSize, text + start + pairLength, length - start - pairLength );
   result[size] = '\0';
   retclen_buffer( ctx, result, size );
}

/* SetColorExt(): the previous 24-bit colors as { nForeground, nBackground }, with two arguments the new colors */
void screenSetColorExt( CALL_CTX *ctx, uint32_t foreground, uint32_t background )
{
   uint32_t previousForeground, previousBackground;
   int hadColor;

   hadColor = gtGetColorRGB( &previousForeground, &previousBackground ) == 0;
   ArrayNew( ctx->result, 2 );
   if( hadColor )
   {
      ArraySetNInt( ctx->result, 1, previousForeground );
      ArraySetNInt( ctx->result, 2, previousBackground );
   }

   if( pcount( ctx ) == 2 )
      gtSetColorRGB( foreground, background );
}

/* SetKey(): the action of a key, with a block the new action and condition, with NIL the key is released */
void screenSetKey( CALL_CTX *ctx )
{
   size_t index = setKeyFind( parni( ctx, 1 ) );

   if( index < setKeyCount )
      ItemReturn( ctx, &setKeys[index].action );
   else
      ret( ctx );

   if( pcount( ctx ) >= 2 )
      setKeyPut( parni( ctx, 1 ), paritem( ctx, 2 ), paritem( ctx, 3 ) );
}

/* SetKeyArray(): one action and one condition for all keys of an array */
void screenSetKeyArray( CALL_CTX *ctx )
{
   const ITEM *keys = paritem( ctx, 1 );
   int64_t i;

   for( i = 1; i <= ArrayLen( keys ); ++i )
      setKeyPut( ItemGetNI( ArrayGetItemPtr( keys, ( size_t )i ) ), paritem( ctx, 2 ), paritem( ctx, 3 ) );

   ret( ctx );
}

/* SetKeyCheck(): the action of a key run with the arguments and the key when its condition allows it */
void screenSetKeyCheck( CALL_CTX *ctx )
{
   ITEM action __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM condition __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM keyItem = ITEM_NIL_INIT;
   ARG args[4];
   int key = parni( ctx, 1 );
   size_t index = setKeyFind( key );
   int count = 0, i;

   if( index == setKeyCount && inkeyKeyStd( key ) != key )
   {
      key = inkeyKeyStd( key );
      index = setKeyFind( key );
   }

   if( key == 0 || index == setKeyCount )
   {
      retl( ctx, 0 );
      return;
   }

   /* the blocks are copied: an action may change the SetKey() list */
   ItemCopy( &action, &setKeys[index].action );
   ItemCopy( &condition, &setKeys[index].condition );
   ItemPutNI( &keyItem, key );

   if( IS_BLOCK( &condition ) )
   {
      args[0] = ( ARG ){ &keyItem, 0 };
      evalBlock( ctx, &result, &condition, 1, args );
      if( !IS_LOGICAL( &result ) || !result.u.logical )
      {
         retl( ctx, 0 );
         return;
      }
   }

   for( i = 2; i <= pcount( ctx ) && count < 3; ++i )
      args[count++] = ( ARG ){ paritem( ctx, i ), 0 };

   args[count++] = ( ARG ){ &keyItem, 0 };
   ItemClear( &result );
   evalBlock( ctx, &result, &action, count, args );
   retl( ctx, 1 );
}

/* SetKeyGet(): the action of a key, its condition goes into the second argument passed by reference */
void screenSetKeyGet( CALL_CTX *ctx )
{
   size_t index = setKeyFind( parni( ctx, 1 ) );

   if( index == setKeyCount )
   {
      ret( ctx );
      return;
   }

   ItemReturn( ctx, &setKeys[index].action );
   storitem( ctx, &setKeys[index].condition, 2 );
}

/* SaveSetKey() and SetKeySave(): the SetKey() list, SetKeySave() also replaces it or releases all keys */
void screenSetKeySave( CALL_CTX *ctx, int replace )
{
   setKeyList( ctx->result );

   if( replace && ARG_ISARRAY( ctx, 1 ) )
      setKeyRestore( paritem( ctx, 1 ) );
   else if( replace && pcount( ctx ) >= 1 )
      setKeyRelease();
}

/* SetPosBS(): the cursor one column to the right, without a check of the screen border */
void screenSetPosBS( CALL_CTX *ctx )
{
   unsigned short row = 0, col = 0;

   gtGetPos( &row, &col );
   gtSetPos( row, ( unsigned short )( col + 1 ) );
   ret( ctx );
}

/* Wait(): wait for a keypress, target of the WAIT command */
void screenWait( CALL_CTX *ctx )
{
   char text[4];
   size_t length;

   static const char prompt[] = "\r\nPress any key to continue...";

   if( pcount( ctx ) >= 1 && !ARG_ISNIL( ctx, 1 ) )
      consoleOut( ctx, 1, 0 );
   else
      gtWriteCon( prompt, sizeof( prompt ) - 1 );

   length = inkeyKeyText( inkey( 1, 0.0, INKEY_KEYBOARD | INKEY_EXT ), text );
   if( length > 0 )
      gtWriteCon( text, length );
   else
      text[length++] = '\0';

   retclen( ctx, text, length );
}

static const struct
{
   int shift;
   int bit;
} kbdStatBits[] = {
   { GT_KBD_RSHIFT, 0x01 }, { GT_KBD_LSHIFT, 0x02 }, { GT_KBD_CTRL, 0x04 }, { GT_KBD_ALT, 0x08 },
   { GT_KBD_SCROLOCK, 0x10 }, { GT_KBD_NUMLOCK, 0x20 }, { GT_KBD_CAPSLOCK, 0x40 }, { GT_KBD_INSERT, 0x80 }
};

/* ---------------------------------------------------------------------------------------------
   Screen
   --------------------------------------------------------------------------------------------- */

/* The next UTF-8 character of a string for a screen cell, U+FFFD for an invalid byte or above U+FFFF */
static uint16_t screenCellChar( const char *text, size_t length, size_t *offset )
{
   uint32_t code;

   if( !utf8Decode( text, length, offset, &code ) || code > 0xFFFF )
      return 0xFFFD;

   return ( uint16_t )code;
}

/* A code of ucodes() for a screen cell, an invalid byte or a character above U+FFFF becomes U+FFFD */
static uint16_t screenCellCode( uint32_t code )
{
   return ( uint16_t )IIF( code > 0xFFFF, 0xFFFD, code );
}

/* The standard color of SetColor() */
static int screenStdColor( void )
{
   unsigned char colors[CLRSTR_LEN];

   gtGetColorStr( colors );

   return gtColorToN( ( const char * )colors );
}

/* Do the screen characters match the searched codes, with or without the case of letters? */
static int screenMatch( const uint16_t *cells, const uint32_t *search, size_t count, int exact )
{
   size_t i;

   for( i = 0; i < count; ++i )
   {
      if( exact && cells[i] != search[i] )
         return 0;

      if( !exact && transformUpper( cells[i] ) != transformUpper( search[i] ) )
         return 0;
   }

   return 1;
}

/* Is a screen character one of the codes? */
static int screenInSet( uint16_t character, const uint32_t *codes, size_t count )
{
   size_t i;

   for( i = 0; i < count; ++i )
   {
      if( codes[i] == character )
         return 1;
   }

   return 0;
}

/* The start of an output: arguments rowArg and rowArg + 1, else the cursor, 0 when outside the screen */
static int screenStart( CALL_CTX *ctx, int rowArg, int *row, int *col )
{
   unsigned short cursorRow = 0, cursorCol = 0;

   gtGetPos( &cursorRow, &cursorCol );
   *row = ( int )parnintdef( ctx, rowArg, cursorRow );
   *col = ( int )parnintdef( ctx, rowArg + 1, cursorCol );

   return *row >= 0 && *col >= 0 && *row <= gtMaxRow() && *col <= gtMaxCol();
}

/* CharWin(): replace characters in a screen area */
void screenCharWin( CALL_CTX *ctx )
{
   unsigned short rect[4];
   int newChar = cellChar( ctx, 5, clearChar );
   int oldChar = IIF( ARG_ISNIL( ctx, 6 ), -1, cellChar( ctx, 6, ' ' ) );
   int row, col, color;
   uint8_t attr;
   uint16_t character;

   screenRange( ctx, rect, 1, 1 );
   for( row = rect[0]; row <= rect[2]; ++row )
   {
      for( col = rect[1]; col <= rect[3]; ++col )
      {
         if( gtGetCell( row, col, &color, &attr, &character ) && ( oldChar < 0 || character == oldChar ) )
            gtPutCell( row, col, color, attr, ( uint16_t )newChar );
      }
   }

   gtFlush();
   retc( ctx, "" );
}

/* ClearEol(): clear a row on the screen from a specified position */
void screenClearEol( CALL_CTX *ctx )
{
   unsigned short row, col;
   int top, left;

   gtGetPos( &row, &col );
   top = ( int )parnintdef( ctx, 1, row );
   left = ( int )parnintdef( ctx, 2, col );
   screenFill( top, IIF( left < 0, 0, left ), top, gtMaxCol(), colorArg( ctx, 3, clearColor ), cellChar( ctx, 4, clearChar ) );
   retc( ctx, "" );
}

/* ClearSlow(): an area cleared frame by frame to the middle with SetClearA() and SetClearB() */
void screenClearSlow( CALL_CTX *ctx )
{
   double delay = parnd( ctx, 1 ) / 1000.0;
   int top = ( int )parnintdef( ctx, 2, 0 );
   int left = ( int )parnintdef( ctx, 3, 0 );
   int bottom = ( int )parnintdef( ctx, 4, gtMaxRow() );
   int right = ( int )parnintdef( ctx, 5, gtMaxCol() );
   int character = cellChar( ctx, 6, clearChar );
   int rowSteps, colSteps, steps, step, rowIn, colIn, row, col;

   top = IIF( top < 0, 0, top );
   left = IIF( left < 0, 0, left );
   bottom = IIF( bottom > gtMaxRow(), gtMaxRow(), bottom );
   right = IIF( right > gtMaxCol(), gtMaxCol(), right );
   rowSteps = ( bottom - top + 2 ) / 2;
   colSteps = ( right - left + 2 ) / 2;
   steps = IIF( rowSteps > colSteps, rowSteps, colSteps );

   for( step = 0; top <= bottom && left <= right && step < steps; ++step )
   {
      rowIn = step * rowSteps / steps;
      colIn = step * colSteps / steps;
      for( col = left + colIn; col <= right - colIn; ++col )
      {
         gtPutCell( top + rowIn, col, clearColor, 0, ( uint16_t )character );
         gtPutCell( bottom - rowIn, col, clearColor, 0, ( uint16_t )character );
      }

      for( row = top + rowIn; row <= bottom - rowIn; ++row )
      {
         gtPutCell( row, left + colIn, clearColor, 0, ( uint16_t )character );
         gtPutCell( row, right - colIn, clearColor, 0, ( uint16_t )character );
      }

      gtFlush();
      sysSleep( delay );
   }

   retc( ctx, "" );
}

/* ClearWin(): clear all or part of the screen */
void screenClearWin( CALL_CTX *ctx )
{
   unsigned short rect[4];
   int color;

   screenRange( ctx, rect, 1, 1 );
   color = colorArg( ctx, 5, clearColor );
   screenFill( rect[0], rect[1], rect[2], rect[3], color, cellChar( ctx, 6, clearChar ) );
   retc( ctx, "" );
}

/* CSetCurs(): .T. when the cursor is visible, lNewMode shows or hides it */
void screenCSetCurs( CALL_CTX *ctx )
{
   unsigned short shape = SC_NONE;

   gtGetCursor( &shape );
   if( ARG_ISLOG( ctx, 1 ) )
      gtSetCursor( IIF( parl( ctx, 1 ), SC_NORMAL, SC_NONE ) );

   retl( ctx, shape != SC_NONE );
}

/* InvertWin(): exchange the foreground and background color on the screen */
void screenInvertWin( CALL_CTX *ctx )
{
   unsigned short rect[4];
   int row, col, color;
   uint8_t attr;
   uint16_t character;

   screenRange( ctx, rect, 1, 1 );
   for( row = rect[0]; row <= rect[2]; ++row )
   {
      for( col = rect[1]; col <= rect[3]; ++col )
      {
         if( gtGetCell( row, col, &color, &attr, &character ) )
            gtPutCell( row, col, colorInvert( color ), attr, character );
      }
   }

   gtFlush();
   retc( ctx, "" );
}

/* KbdStat(): the shift keys and the lock keys as bits, 0 when the GT does not report them */
void screenKbdStat( CALL_CTX *ctx )
{
   ITEM shifts __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int state, status = 0;
   size_t i;

   gtInfo( GT_KBDSHIFTS, NULL, NULL, &shifts );
   state = ItemGetNI( &shifts );

   for( i = 0; i < sizeof( kbdStatBits ) / sizeof( kbdStatBits[0] ); ++i )
   {
      if( state & kbdStatBits[i].shift )
         status |= kbdStatBits[i].bit;
   }

   retni( ctx, status );
}

/* KSetCaps(), KSetIns(), KSetNum(), KSetScroll(): the old state of one lock key, lNewSwitch sets it */
void screenKSet( CALL_CTX *ctx, int flag )
{
   ITEM shifts __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM newShifts __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int state;

   gtInfo( GT_KBDSHIFTS, NULL, NULL, &shifts );
   state = ItemGetNI( &shifts );

   if( ARG_ISLOG( ctx, 1 ) )
   {
      ItemPutNI( &newShifts, IIF( parl( ctx, 1 ), state | flag, state & ~flag ) );
      gtInfo( GT_KBDSHIFTS, &newShifts, NULL, &shifts );
   }

   retl( ctx, ( state & flag ) != 0 );
}

/* NToColor(): convert a numeric color attribute to a color string */
void screenNToColor( CALL_CTX *ctx )
{
   int64_t color = parnint( ctx, 1 );
   char text[16];

   if( color < 0 || color > 255 )
   {
      retc( ctx, "" );
      return;
   }

   if( ARG_ISLOG( ctx, 2 ) && parl( ctx, 2 ) )
      gtColorName( ( int )color, text, sizeof( text ) );
   else
      snprintf( text, sizeof( text ), "%02d/%02d", ( int )( color & 0x0F ), ( int )( ( color >> 4 ) & 0x0F ) );

   retc( ctx, text );
}

/* RestCursor(): the cursor row, column and shape from a number of SaveCursor() */
void screenRestCursor( CALL_CTX *ctx )
{
   int64_t saved = parnint( ctx, 1 );

   gtSetPos( ( unsigned short )( ( saved >> 16 ) & 0xFFFF ), ( unsigned short )( saved & 0xFFFF ) );
   gtSetCursor( ( unsigned short )( ( saved >> 32 ) & 0xFFFF ) );
   retc( ctx, "" );
}

/* SaveCursor(): the cursor row, column and shape in one number for RestCursor(), 16 bits each */
void screenSaveCursor( CALL_CTX *ctx )
{
   unsigned short row = 0, col = 0, shape = SC_NONE;

   gtGetPos( &row, &col );
   gtGetCursor( &shape );
   retnint( ctx, ( int64_t )col | ( ( int64_t )row << 16 ) | ( ( int64_t )shape << 32 ) );
}

/* SayDown(): a string written downwards in the color of SetColor() with a delay, the cursor stays */
void screenSayDown( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 ), offset = 0;
   double delay = IIF( ARG_ISNUM( ctx, 2 ), parnd( ctx, 2 ), 4.0 ) / 1000.0;
   int color = screenStdColor();
   int row, col;

   if( screenStart( ctx, 3, &row, &col ) )
   {
      while( offset < length && row <= gtMaxRow() )
      {
         gtPutCell( row++, col, color, 0, screenCellChar( text, length, &offset ) );
         gtFlush();
         sysSleep( delay );
      }
   }

   retc( ctx, "" );
}

/* SayMoveIn(): a string moved in from the left or from the right with a delay, the cursor ends after it */
void screenSayMoveIn( CALL_CTX *ctx )
{
   size_t count, shown, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &count );
   double delay = IIF( ARG_ISNUM( ctx, 2 ), parnd( ctx, 2 ), 4.0 ) / 1000.0;
   int fromRight = parl( ctx, 5 );
   int color = screenStdColor();
   int row, col;

   if( screenStart( ctx, 3, &row, &col ) )
   {
      for( shown = 1; shown <= count; ++shown )
      {
         for( i = 0; i < shown; ++i )
         {
            if( fromRight )
               gtPutCell( row, col + ( int )( count - shown + i ), color, 0, screenCellCode( codes[i] ) );
            else
               gtPutCell( row, col + ( int )i, color, 0, screenCellCode( codes[count - shown + i] ) );
         }

         gtFlush();
         sysSleep( delay );
      }

      gtSetPos( ( unsigned short )row, ( unsigned short )( col + ( int )count ) );
   }

   xfree( codes );
   retc( ctx, "" );
}

/* SayScreen(): a string written with the screen colors kept, going on in the next row, the cursor stays */
void screenSayScreen( CALL_CTX *ctx )
{
   const char *text = parc( ctx, 1 );
   size_t length = parclen( ctx, 1 ), offset = 0;
   int row, col, start, color;
   uint8_t attr;
   uint16_t character;

   if( screenStart( ctx, 2, &row, &start ) )
   {
      col = start;
      while( offset < length && row <= gtMaxRow() )
      {
         if( gtGetCell( row, col, &color, &attr, &character ) )
            gtPutCell( row, col++, color, attr, screenCellChar( text, length, &offset ) );
         else
         {
            ++row;
            col = start;
         }
      }

      gtFlush();
   }

   retc( ctx, "" );
}

/* SaySpread(): a string spread from its middle to both sides with a delay, the cursor stays */
void screenSaySpread( CALL_CTX *ctx )
{
   size_t count, first, last, i;
   uint32_t *codes = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &count );
   double delay = IIF( ARG_ISNUM( ctx, 2 ), parnd( ctx, 2 ), 4.0 ) / 1000.0;
   int color = screenStdColor();
   unsigned short cursorRow = 0, cursorCol = 0;
   int row, center, left;

   gtGetPos( &cursorRow, &cursorCol );
   row = ( int )parnintdef( ctx, 3, cursorRow );
   center = ( int )parnintdef( ctx, 4, gtMaxCol() / 2 );
   left = center - ( int )( count / 2 );

   if( count > 0 && row >= 0 && row <= gtMaxRow() && center >= 0 && center <= gtMaxCol() )
   {
      first = ( count - 1 ) / 2;
      last = count / 2;
      for( ;; )
      {
         for( i = first; i <= last; ++i )
            gtPutCell( row, left + ( int )i, color, 0, screenCellCode( codes[i] ) );

         gtFlush();
         sysSleep( delay );
         if( first == 0 )
            break;

         --first;
         ++last;
      }
   }

   xfree( codes );
   retc( ctx, "" );
}

/* ScreenMark(): the occurrences of a string on the screen, between cPre and cPost, take a color */
void screenScreenMark( CALL_CTX *ctx )
{
   size_t count, preCount = 0, postCount = 0, total, pos, i;
   uint32_t *search = ucodes( parc( ctx, 1 ), parclen( ctx, 1 ), &count );
   uint32_t *pre = NULL;
   uint32_t *post = NULL;
   uint16_t *cells;
   int color = colorArg( ctx, 2, clearColor );
   int exact = parl( ctx, 3 );
   int all = parl( ctx, 4 );
   int cols = gtMaxCol() + 1;
   int found = 0, cellColor, row, col;
   uint8_t attr;
   uint16_t character;

   if( ARG_ISCHAR( ctx, 5 ) )
      pre = ucodes( parc( ctx, 5 ), parclen( ctx, 5 ), &preCount );

   if( ARG_ISCHAR( ctx, 6 ) )
      post = ucodes( parc( ctx, 6 ), parclen( ctx, 6 ), &postCount );

   total = ( size_t )( gtMaxRow() + 1 ) * ( size_t )cols;
   cells = ( uint16_t * )xgrab( ( total + 1 ) * sizeof( uint16_t ) );
   for( pos = 0; pos < total; ++pos )
   {
      if( !gtGetCell( ( int )( pos / ( size_t )cols ), ( int )( pos % ( size_t )cols ), &cellColor, &attr, &cells[pos] ) )
         cells[pos] = 0;
   }

   for( pos = 0; count > 0 && pos + count <= total; ++pos )
   {
      if( !screenMatch( cells + pos, search, count, exact ) )
         continue;

      if( pre != NULL && pos > 0 && !screenInSet( cells[pos - 1], pre, preCount ) )
         continue;

      if( post != NULL && pos + count < total && !screenInSet( cells[pos + count], post, postCount ) )
         continue;

      for( i = pos; i < pos + count; ++i )
      {
         row = ( int )( i / ( size_t )cols );
         col = ( int )( i % ( size_t )cols );
         if( gtGetCell( row, col, &cellColor, &attr, &character ) )
            gtPutCell( row, col, color, attr, character );
      }

      found = 1;
      if( !all )
         break;

      pos += count - 1;
   }

   gtFlush();
   xfree( cells );
   xfree( search );
   xfree( pre );
   xfree( post );
   retl( ctx, found );
}

/* ---------------------------------------------------------------------------------------------
   Screen in C, for the classes and the .prg functions of the same names
   --------------------------------------------------------------------------------------------- */

// A color string for one call; the colors from before are kept in colors and rgb
int colorEnter( const char *color, unsigned char *colors, uint32_t *rgb )
{
   int extended = gtGetColorRGB( &rgb[ 0 ], &rgb[ 1 ] ) == 0;

   gtGetColorStr( colors );
   gtSetColorStr( ( unsigned char * )color );

   return extended;
}

// The colors from before the call come back
void colorLeave( unsigned char *colors, const uint32_t *rgb, int extended )
{
   gtRestoreColorStr( colors );

   if( extended )
      gtSetColorRGB( rgb[ 0 ], rgb[ 1 ] );
}

// Return the screen cursor column position
int Col( void )
{
   unsigned short row = 0, col = 0;

   gtGetPos( &row, &col );

   return col;
}

// Activate attribute in current color settings
void ColorSelect( int index )
{
   if( index >= 0 )
      gtColorSelect( ( unsigned short )index );
}

// Move the cursor or printhead to a new position
void DevPos( int row, int col )
{
   SetPos( row, col );
}

// Begin buffering screen output
void DispBegin( void )
{
   gtDispBegin();
}

// Display a box on the screen
void DispBox( int top, int left, int bottom, int right, const char *frame, const char *color )
{
   unsigned char colors[ CLRSTR_LEN ];
   uint32_t      rgb[ 2 ];
   int           extended = 0;

   if( color )
      extended = colorEnter( color, colors, rgb );

   if( frame )
      gtBox( top, left, bottom, right, ( unsigned char * )frame );
   else
      gtBoxS( top, left, bottom, right );

   if( color )
      colorLeave( colors, rgb, extended );
}

// Return the number of pending DISPEND() requests
int DispCount( void )
{
   return gtDispCount();
}

// Display buffered screen updates
void DispEnd( void )
{
   gtDispEnd();
}

// Write a value to the display
void DispOut( const char *text, const char *color )
{
   unsigned char colors[ CLRSTR_LEN ];
   uint32_t      rgb[ 2 ];
   int           extended = 0;
   size_t        length = IIF( text, strlen( text ), 0 );

   if( color )
      extended = colorEnter( color, colors, rgb );

   gtWrite( ( unsigned char * )IIF( text, text, "" ), ( unsigned short )IIF( length > USHRT_MAX, USHRT_MAX, length ) );

   if( color )
      colorLeave( colors, rgb, extended );
}

// Determine if the current computer has color capability
xBool IsColor( void )
{
   return IIF( gtIsColor(), T, F );
}

// Determine if the current computer has color capability
xBool IsColour( void )
{
   return IsColor();
}

// Determine the maximum visible screen column
int MaxCol( void )
{
   return gtMaxCol();
}

// Determine the maximum visible screen row
int MaxRow( void )
{
   return gtMaxRow();
}

// Toggle snow suppression
void NoSnow( xBool toggle )
{
   gtSetSnowFlag( toggle );
}

// Display a saved screen region to a specified location
void RestScreen( int top, int left, int bottom, int right, const char *screen )
{
   unsigned short rect[ 4 ];

   if( !screen )
      return;

   gtRange( top, left, bottom, right, rect, 1 );
   gtRestMarked( rect[ 0 ], rect[ 1 ], rect[ 2 ], rect[ 3 ], screen );
}

// Return the screen row position of the cursor
int Row( void )
{
   unsigned short row = 0, col = 0;

   gtGetPos( &row, &col );

   return row;
}

// Save a screen region for later display; the result is released with free()
char *SaveScreen( int top, int left, int bottom, int right )
{
   unsigned short rect[ 4 ];
   size_t         size = 0;
   char          *buffer;

   gtRange( top, left, bottom, right, rect, 1 );
   gtRectSize( rect[ 0 ], rect[ 1 ], rect[ 2 ], rect[ 3 ], &size );
   buffer = ( char * )xgrab( size + 1 );
   gtSaveMarked( rect[ 0 ], rect[ 1 ], rect[ 2 ], rect[ 3 ], buffer );
   buffer[ size ] = '\0';

   return buffer;
}

// Toggle * interpretation between blinking/background intensity
xBool SetBlink( int toggle )
{
   int old = 0;

   gtGetBlink( &old );
   if( toggle != NIL )
      gtSetBlink( toggle != 0 );

   return IIF( old, T, F );
}

// Return the current colors and optionally set new colors
const char *SetColor( const char *color )
{
   static char old[ CLRSTR_LEN ];
   static char now[ CLRSTR_LEN ];
   char       *next;

   if( !color )
   {
      gtGetColorStr( ( unsigned char * )now );
      return now;
   }

   next = xstrdup( color );
   gtGetColorStr( ( unsigned char * )old );
   gtSetColorStr( ( unsigned char * )next );
   xfree( next );

   return old;
}

// Set the cursor shape
int SetCursorShape( int shape )
{
   unsigned short old = SC_NONE;

   gtGetCursor( &old );
   if( shape >= SC_NONE && shape <= SC_SPECIAL2 )
      gtSetCursor( ( unsigned short )shape );

   return old;
}

// Change display mode to a specified number of rows and columns
xBool SetMode( int rows, int cols )
{
   unsigned short height = 0, width = 0;

   gtScrDim( &height, &width );
   if( rows != NIL )
   {
      if( rows < 1 || rows > USHRT_MAX )
         return F;

      height = ( unsigned short )rows;
   }

   if( cols != NIL )
   {
      if( cols < 1 || cols > USHRT_MAX )
         return F;

      width = ( unsigned short )cols;
   }

   return IIF( gtSetMode( height, width ) == 0, T, F );
}

// Move the cursor to a new position
void SetPos( int row, int col )
{
   /* Row() and Col() have no negative values: a negative position is 0 */
   row = IIF( row < 0, 0, MIN( row, USHRT_MAX ) );
   col = IIF( col < 0, 0, MIN( col, USHRT_MAX ) );
   gtSetPos( ( unsigned short )row, ( unsigned short )col );
}

/* ---------------------------------------------------------------------------------------------
   Keyboard and mouse
   --------------------------------------------------------------------------------------------- */

/* The mouse pointer is visible */
static int mouseVisible = 1;

// Return function key name
const char *FkLabel( int key )
{
   static char label[ 4 ];

   if( key <= 0 || key > 40 )
      return "";

   snprintf( label, sizeof( label ), "F%d", key );

   return label;
}

// Return number of function keys as a constant
int FkMax( void )
{
   return 40;
}

// The key of an extended key alone, without the keys held with it: KX_... for a key that is not
// a character, otherwise the character, a letter in either case; the key code K_... for the
// mouse and for an event. A key code stays as it is
int GtKeyVal( int key )
{
   if( !INKEY_ISEXT( key ) || INKEY_ISMOUSEPOS( key ) )
      return inkeyKeyStd( key );

   return INKEY_VALUE( key );
}

// Determine the mouse cursor's screen column position
int MCol( void )
{
   return mouseCol();
}

// Determine the double-click speed threshold of the mouse
int MDblClk( int speed )
{
   if( speed != NIL && speed > 0 )
      return mouseSetDoubleClickSpeed( speed );

   return mouseGetDoubleClickSpeed();
}

// Hide the mouse pointer, as MSetCursor( F )
void MHide( void )
{
   mouseVisible = 0;
   mouseSetCursor( 0 );
}

// Determine the press status of the left mouse button
xBool MLeftDown( void )
{
   return IIF( mouseButtonState( 0 ), T, F );
}

// Determine if a mouse is present
xBool MPresent( void )
{
   return IIF( mouseIsPresent(), T, F );
}

// Re-establish a state of the mouse saved by MSaveState(): the region, the visibility, then
// the position (held in the region)
void MRestState( const MouseSaveState *state )
{
   mouseSetBounds( state->region.top, state->region.left, state->region.bottom, state->region.right );
   mouseVisible = IIF( state->visible, 1, 0 );
   mouseSetCursor( mouseVisible );
   mouseSetPos( state->row, state->col );
}

// Determine the status of the right mouse button
xBool MRightDown( void )
{
   return IIF( mouseButtonState( 1 ), T, F );
}

// Determine a mouse cursor's screen row position
int MRow( void )
{
   return mouseRow();
}

// Save the current state of the mouse: the position, the visibility and the region of
// MSetBounds()
void MSaveState( MouseSaveState *state )
{
   mouseGetPos( &state->row, &state->col );
   state->visible = IIF( mouseVisible, T, F );
   mouseKeptBounds( &state->region.top, &state->region.left, &state->region.bottom, &state->region.right );
}

// Set the region of the screen the mouse cursor is held in; NIL is the edge of the screen
void MSetBounds( int top, int left, int bottom, int right )
{
   mouseSetBounds( top, left, bottom, right );
}

/* How the region of the mouse was given to MSetClip() the last time: LLM_COOR_... */
static int mouseClipType = LLM_COOR_TEXT;

// The width and the height of a cell of the screen in pixels: of the font of the window; 8 and
// 16 when the driver has no pixels (a terminal)
static void mouseCell( int *width, int *height )
{
   *width = GtGetFontWidth();
   *height = GtGetFontSize();
   if( *width <= 0 )
      *width = 8;

   if( *height <= 0 )
      *height = 16;
}

// Define the inclusion region, where the mouse pointer is held, as MSetBounds() does: with mode
// LLM_COOR_TEXT (NIL) top, left, bottom and right are rows and columns, with LLM_COOR_GRAPH they
// are x1, y1, x2 and y2 in pixels (a cell is GtGetFontWidth() by GtGetFontSize() pixels, 8 by 16
// in a terminal). NIL is the edge of the screen, so four NIL take the region away. The region
// before, in pixels, in rows and columns and how it was given
MouseClip MSetClip( int top, int left, int bottom, int right, int mode )
{
   MouseClip old;
   int       width;
   int       height;

   mouseCell( &width, &height );
   mouseGetBounds( &old.top, &old.left, &old.bottom, &old.right );
   old.x1 = old.left * width;
   old.y1 = old.top * height;
   old.x2 = ( old.right + 1 ) * width - 1;
   old.y2 = ( old.bottom + 1 ) * height - 1;
   old.coorType = mouseClipType;

   if( mode == LLM_COOR_GRAPH )
   {
      int x1 = top;
      int y1 = left;
      int x2 = bottom;
      int y2 = right;

      top = IIF( y1 == NIL, NIL, y1 / height );
      left = IIF( x1 == NIL, NIL, x1 / width );
      bottom = IIF( y2 == NIL, NIL, y2 / height );
      right = IIF( x2 == NIL, NIL, x2 / width );
   }

   mouseSetBounds( top, left, bottom, right );
   mouseClipType = IIF( mode == LLM_COOR_GRAPH, LLM_COOR_GRAPH, LLM_COOR_TEXT );

   return old;
}

// Determine a mouse's visibility
xBool MSetCursor( int visible )
{
   int old = mouseVisible;

   if( visible != NIL )
   {
      mouseVisible = visible != 0;
      mouseSetCursor( mouseVisible );
   }

   return IIF( old, T, F );
}

// Set a new position for the mouse cursor
void MSetPos( int row, int col )
{
   mouseSetPos( row, col );
}

// Display the mouse pointer, as MSetCursor( T )
void MShow( void )
{
   mouseVisible = 1;
   mouseSetCursor( 1 );
}

// The current state of the mouse into state: the position in pixels (a cell as in MSetClip())
// and in rows and columns, the buttons (LLM_BUTTON_DOWN or LLM_BUTTON_UP), the visibility of the
// pointer, the driver (0), the shape (LLM_CURSOR_ARROW) and the presses of the left and the right
// button since the last MState(), which starts counting them anew. F, and state filled with 0,
// when there is no mouse
xBool MState( MouseState *state )
{
   int width;
   int height;

   memset( state, 0, sizeof( *state ) );
   if( !mouseIsPresent() )
      return F;

   inkeyPoll();
   mouseCell( &width, &height );
   mouseGetPos( &state->row, &state->col );
   state->x = state->col * width;
   state->y = state->row * height;
   state->left = IIF( mouseButtonState( 0 ), LLM_BUTTON_DOWN, LLM_BUTTON_UP );
   state->right = IIF( mouseButtonState( 1 ), LLM_BUTTON_DOWN, LLM_BUTTON_UP );
   state->visible = IIF( mouseVisible, T, F );
   state->driver = 0;
   state->shape = LLM_CURSOR_ARROW;
   mouseTakeClicks( &state->clicksLeft, &state->clicksRight );

   return T;
}

// Toggle Alt+C and Ctrl+Break as program termination keys
xBool SetCancel( int toggle )
{
   int old = setCancel;

   if( toggle != NIL )
      setCancel = toggle != 0;

   return IIF( old, T, F );
}

/* ---------------------------------------------------------------------------------------------
   Graphics: drawing on the window in pixels, the names as in xBase, the row (y) first, then the
   column (x)
   --------------------------------------------------------------------------------------------- */

// Start collecting drawing; the window shows it at GDispEnd()
void GDispBegin( void )
{
   gtGfxPrimitive( GFX_ACQUIRESCREEN, 0, 0, 0, 0, 0 );
}

// Show the drawing collected since GDispBegin()
void GDispEnd( void )
{
   gtGfxPrimitive( GFX_RELEASESCREEN, 0, 0, 0, 0, 0 );
}

// Set the drawing mode, return the mode from before the call. The mode 0 only reads
int GDrawMode( int mode )
{
   int old = gtGfxPrimitive( GFX_DRAWINGMODE, 0, 0, 0, 0, 0 );

   if( mode != 0 )
      gtGfxPrimitive( GFX_DRAWINGMODE, mode, 0, 0, 0, 0 );

   return old;
}

// Draw an ellipse or a circle
void GEllipse( int y, int x, int radiusY, int radiusX, int color, xBool filled )
{
   gtGfxPrimitive( IIF( filled, GFX_FILLEDELLIPSE, GFX_ELLIPSE ), y, x, radiusY, radiusX, color );
}

// Fill the area of one color around a pixel
void GFloodFill( int y, int x, int color )
{
   gtGfxPrimitive( GFX_FLOODFILL, y, x, color, 0, 0 );
}

// Get the rectangle of GSetClip(); all zeros when drawing is not limited. A NULL pointer is skipped
void GGetClip( int *top, int *left, int *bottom, int *right )
{
   if( top )
      *top = gtGfxPrimitive( GFX_CLIPTOP, 0, 0, 0, 0, 0 );
   if( left )
      *left = gtGfxPrimitive( GFX_CLIPLEFT, 0, 0, 0, 0, 0 );
   if( bottom )
      *bottom = gtGfxPrimitive( GFX_CLIPBOTTOM, 0, 0, 0, 0, 0 );
   if( right )
      *right = gtGfxPrimitive( GFX_CLIPRIGHT, 0, 0, 0, 0, 0 );
}

// Get the color of a pixel
int GGetPixel( int y, int x )
{
   return gtGfxPrimitive( GFX_GETPIXEL, y, x, 0, 0, 0 );
}

// Draw a line
void GLine( int top, int left, int bottom, int right, int color )
{
   gtGfxPrimitive( GFX_LINE, top, left, bottom, right, color );
}

// A color of red, green and blue, 0 to 255 each
int GMakeColor( int red, int green, int blue )
{
   return gtGfxPrimitive( GFX_MAKECOLOR, red, green, blue, 0, 0 );
}

// Draw a pixel
void GPutPixel( int y, int x, int color )
{
   gtGfxPrimitive( GFX_PUTPIXEL, y, x, color, 0, 0 );
}

// Draw a rectangle
void GRect( int top, int left, int bottom, int right, int color, xBool filled )
{
   gtGfxPrimitive( IIF( filled, GFX_FILLEDRECT, GFX_RECT ), top, left, bottom, right, color );
}

// Limit the drawing to a rectangle; all zeros draw on the whole window again
void GSetClip( int top, int left, int bottom, int right )
{
   gtGfxPrimitive( GFX_SETCLIP, top, left, bottom, right, 0 );
}

// Write a text in pixels; size and width 0 take the size of a cell of the window
void GWriteAt( int top, int left, const char *text, int color, int size, int width )
{
   gtGfxText( top, left, IIF( text, text, "" ), color, size, width );
}
