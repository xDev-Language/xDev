/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CT
 * File......: internal-ct-screen.c
 *
 */

#include "classes.h"
#include "gtinfo.h"
#include "internal-ct.h"
#include "operators.h"
#include "platform.h"
#include "statements.h"
#include "terminal.h"

#include "xdev/fileio.ch"
#include "xdev/inkey.ch"
#include "xdev/set.ch"
#include "xdev/setcurs.ch"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* KbdStat(): a shift state of the GT and its bit in the keyboard status */
static const struct
{
   int shift;
   int bit;
} s_kbdStatBits[] = {
   { X_GTI_KBD_RSHIFT, 0x01 }, { X_GTI_KBD_LSHIFT, 0x02 }, { X_GTI_KBD_CTRL, 0x04 }, { X_GTI_KBD_ALT, 0x08 },
   { X_GTI_KBD_SCROLOCK, 0x10 }, { X_GTI_KBD_NUMLOCK, 0x20 }, { X_GTI_KBD_CAPSLOCK, 0x40 }, { X_GTI_KBD_INSERT, 0x80 }
};

/* ---------------------------------------------------------------------------------------------
   Screen
   --------------------------------------------------------------------------------------------- */

/* The next UTF-8 character of a string for a screen cell; U+FFFD for an invalid byte or above U+FFFF */
static uint16_t s_screenCellChar( const char *text, size_t length, size_t *offset )
{
   uint32_t code;

   if( !x_utf8Decode( text, length, offset, &code ) || code > 0xFFFF )
      return 0xFFFD;

   return ( uint16_t )code;
}

/* A code of x_ucodes() for a screen cell; an invalid byte or a character above U+FFFF becomes U+FFFD */
static uint16_t s_screenCellCode( uint32_t code )
{
   return ( uint16_t )IIF( code > 0xFFFF, 0xFFFD, code );
}

/* The standard color of SetColor() */
static int s_screenStdColor( void )
{
   unsigned char colors[X_CLRSTR_LEN];

   x_gtGetColorStr( colors );

   return x_gtColorToN( ( const char * )colors );
}

/* Do the screen characters match the searched codes, with or without the case of letters? */
static int s_screenMatch( const uint16_t *cells, const uint32_t *search, size_t count, int exact )
{
   size_t i;

   for( i = 0; i < count; ++i )
   {
      if( exact && cells[i] != search[i] )
         return 0;

      if( !exact && x_utf8UpperChar( cells[i] ) != x_utf8UpperChar( search[i] ) )
         return 0;
   }

   return 1;
}

/* Is a screen character one of the codes? */
static int s_screenInSet( uint16_t character, const uint32_t *codes, size_t count )
{
   size_t i;

   for( i = 0; i < count; ++i )
   {
      if( codes[i] == character )
         return 1;
   }

   return 0;
}

/* The start of an output: arguments rowArg and rowArg + 1, else the cursor; 0 when outside the screen */
static int s_screenStart( X_CALL_CTX *ctx, int rowArg, int *row, int *col )
{
   unsigned short cursorRow = 0, cursorCol = 0;

   x_gtGetPos( &cursorRow, &cursorCol );
   *row = ( int )x_parnintdef( ctx, rowArg, cursorRow );
   *col = ( int )x_parnintdef( ctx, rowArg + 1, cursorCol );

   return *row >= 0 && *col >= 0 && *row <= x_gtMaxRow() && *col <= x_gtMaxCol();
}

/* CharWin(): replace characters in a screen area */
void x_screenCharWin( X_CALL_CTX *ctx )
{
   unsigned short rect[4];
   int newChar = x_cellChar( ctx, 5, x_clearChar );
   int oldChar = IIF( X_ISNIL( ctx, 6 ), -1, x_cellChar( ctx, 6, ' ' ) );
   int row, col, color;
   uint8_t attr;
   uint16_t character;

   x_screenRange( ctx, rect, 1, 1 );
   for( row = rect[0]; row <= rect[2]; ++row )
   {
      for( col = rect[1]; col <= rect[3]; ++col )
      {
         if( x_gtGetCell( row, col, &color, &attr, &character ) && ( oldChar < 0 || character == oldChar ) )
            x_gtPutCell( row, col, color, attr, ( uint16_t )newChar );
      }
   }

   x_gtFlush();
   x_retc( ctx, "" );
}

/* ClearEol(): clear a row on the screen from a specified position */
void x_screenClearEol( X_CALL_CTX *ctx )
{
   unsigned short row, col;
   int top, left;

   x_gtGetPos( &row, &col );
   top = ( int )x_parnintdef( ctx, 1, row );
   left = ( int )x_parnintdef( ctx, 2, col );
   x_screenFill( top, left, top, x_gtMaxCol(), x_colorArg( ctx, 3, x_clearColor ), x_cellChar( ctx, 4, x_clearChar ) );
   x_retc( ctx, "" );
}

/* ClearSlow(): an area cleared frame by frame to the middle with SetClearA() and SetClearB() */
void x_screenClearSlow( X_CALL_CTX *ctx )
{
   double delay = x_parnd( ctx, 1 ) / 1000.0;
   int top = ( int )x_parnintdef( ctx, 2, 0 );
   int left = ( int )x_parnintdef( ctx, 3, 0 );
   int bottom = ( int )x_parnintdef( ctx, 4, x_gtMaxRow() );
   int right = ( int )x_parnintdef( ctx, 5, x_gtMaxCol() );
   int character = x_cellChar( ctx, 6, x_clearChar );
   int rowSteps, colSteps, steps, step, rowIn, colIn, row, col;

   top = IIF( top < 0, 0, top );
   left = IIF( left < 0, 0, left );
   bottom = IIF( bottom > x_gtMaxRow(), x_gtMaxRow(), bottom );
   right = IIF( right > x_gtMaxCol(), x_gtMaxCol(), right );
   rowSteps = ( bottom - top + 2 ) / 2;
   colSteps = ( right - left + 2 ) / 2;
   steps = IIF( rowSteps > colSteps, rowSteps, colSteps );

   for( step = 0; top <= bottom && left <= right && step < steps; ++step )
   {
      rowIn = step * rowSteps / steps;
      colIn = step * colSteps / steps;
      for( col = left + colIn; col <= right - colIn; ++col )
      {
         x_gtPutCell( top + rowIn, col, x_clearColor, 0, ( uint16_t )character );
         x_gtPutCell( bottom - rowIn, col, x_clearColor, 0, ( uint16_t )character );
      }

      for( row = top + rowIn; row <= bottom - rowIn; ++row )
      {
         x_gtPutCell( row, left + colIn, x_clearColor, 0, ( uint16_t )character );
         x_gtPutCell( row, right - colIn, x_clearColor, 0, ( uint16_t )character );
      }

      x_gtFlush();
      x_sysSleep( delay );
   }

   x_retc( ctx, "" );
}

/* ClearWin(): clear all or part of the screen */
void x_screenClearWin( X_CALL_CTX *ctx )
{
   unsigned short rect[4];
   int color;

   x_screenRange( ctx, rect, 1, 1 );
   color = x_colorArg( ctx, 5, x_clearColor );
   x_screenFill( rect[0], rect[1], rect[2], rect[3], color, x_cellChar( ctx, 6, x_clearChar ) );
   x_retc( ctx, "" );
}

/* CSetCurs(): .T. when the cursor is visible; lNewMode shows or hides it */
void x_screenCSetCurs( X_CALL_CTX *ctx )
{
   unsigned short shape = SC_NONE;

   x_gtGetCursor( &shape );
   if( X_ISLOG( ctx, 1 ) )
      x_gtSetCursor( IIF( x_parl( ctx, 1 ), SC_NORMAL, SC_NONE ) );

   x_retl( ctx, shape != SC_NONE );
}

/* InvertWin(): exchange the foreground and background color on the screen */
void x_screenInvertWin( X_CALL_CTX *ctx )
{
   unsigned short rect[4];
   int row, col, color;
   uint8_t attr;
   uint16_t character;

   x_screenRange( ctx, rect, 1, 1 );
   for( row = rect[0]; row <= rect[2]; ++row )
   {
      for( col = rect[1]; col <= rect[3]; ++col )
      {
         if( x_gtGetCell( row, col, &color, &attr, &character ) )
            x_gtPutCell( row, col, x_colorInvert( color ), attr, character );
      }
   }

   x_gtFlush();
   x_retc( ctx, "" );
}

/* KbdStat(): the shift keys and the lock keys as bits; 0 when the GT does not report them */
void x_screenKbdStat( X_CALL_CTX *ctx )
{
   X_ITEM shifts __attribute__( ( cleanup( x_itemClear ) ) ) = X_ITEM_NIL_INIT;
   int state, status = 0;
   size_t i;

   x_gtInfo( X_GTI_KBDSHIFTS, NULL, NULL, &shifts );
   state = x_itemGetNI( &shifts );

   for( i = 0; i < sizeof( s_kbdStatBits ) / sizeof( s_kbdStatBits[0] ); ++i )
   {
      if( state & s_kbdStatBits[i].shift )
         status |= s_kbdStatBits[i].bit;
   }

   x_retni( ctx, status );
}

/* KSetCaps(), KSetIns(), KSetNum(), KSetScroll(): the old state of one lock key; lNewSwitch sets it */
void x_screenKSet( X_CALL_CTX *ctx, int flag )
{
   X_ITEM shifts __attribute__( ( cleanup( x_itemClear ) ) ) = X_ITEM_NIL_INIT;
   X_ITEM newShifts __attribute__( ( cleanup( x_itemClear ) ) ) = X_ITEM_NIL_INIT;
   int state;

   x_gtInfo( X_GTI_KBDSHIFTS, NULL, NULL, &shifts );
   state = x_itemGetNI( &shifts );

   if( X_ISLOG( ctx, 1 ) )
   {
      x_itemPutNI( &newShifts, IIF( x_parl( ctx, 1 ), state | flag, state & ~flag ) );
      x_gtInfo( X_GTI_KBDSHIFTS, &newShifts, NULL, &shifts );
   }

   x_retl( ctx, ( state & flag ) != 0 );
}

/* NToColor(): convert a numeric color attribute to a color string */
void x_screenNToColor( X_CALL_CTX *ctx )
{
   int64_t color = x_parnint( ctx, 1 );
   char text[16];

   if( color < 0 || color > 255 )
   {
      x_retc( ctx, "" );
      return;
   }

   if( X_ISLOG( ctx, 2 ) && x_parl( ctx, 2 ) )
      x_gtColorName( ( int )color, text, sizeof( text ) );
   else
      snprintf( text, sizeof( text ), "%02d/%02d", ( int )( color & 0x0F ), ( int )( ( color >> 4 ) & 0x0F ) );

   x_retc( ctx, text );
}

/* RestCursor(): the cursor row, column and shape from a number of SaveCursor() */
void x_screenRestCursor( X_CALL_CTX *ctx )
{
   int64_t saved = x_parnint( ctx, 1 );

   x_gtSetPos( ( unsigned short )( ( saved >> 16 ) & 0xFFFF ), ( unsigned short )( saved & 0xFFFF ) );
   x_gtSetCursor( ( unsigned short )( ( saved >> 32 ) & 0xFFFF ) );
   x_retc( ctx, "" );
}

/* SaveCursor(): the cursor row, column and shape in one number for RestCursor(), 16 bits each */
void x_screenSaveCursor( X_CALL_CTX *ctx )
{
   unsigned short row = 0, col = 0, shape = SC_NONE;

   x_gtGetPos( &row, &col );
   x_gtGetCursor( &shape );
   x_retnint( ctx, ( int64_t )col | ( ( int64_t )row << 16 ) | ( ( int64_t )shape << 32 ) );
}

/* SayDown(): a string written downwards in the color of SetColor() with a delay; the cursor stays */
void x_screenSayDown( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 ), offset = 0;
   double delay = IIF( X_ISNUM( ctx, 2 ), x_parnd( ctx, 2 ), 4.0 ) / 1000.0;
   int color = s_screenStdColor();
   int row, col;

   if( s_screenStart( ctx, 3, &row, &col ) )
   {
      while( offset < length && row <= x_gtMaxRow() )
      {
         x_gtPutCell( row++, col, color, 0, s_screenCellChar( text, length, &offset ) );
         x_gtFlush();
         x_sysSleep( delay );
      }
   }

   x_retc( ctx, "" );
}

/* SayMoveIn(): a string moved in from the left or from the right with a delay; the cursor ends after it */
void x_screenSayMoveIn( X_CALL_CTX *ctx )
{
   size_t count, shown, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &count );
   double delay = IIF( X_ISNUM( ctx, 2 ), x_parnd( ctx, 2 ), 4.0 ) / 1000.0;
   int fromRight = x_parl( ctx, 5 );
   int color = s_screenStdColor();
   int row, col;

   if( s_screenStart( ctx, 3, &row, &col ) )
   {
      for( shown = 1; shown <= count; ++shown )
      {
         for( i = 0; i < shown; ++i )
         {
            if( fromRight )
               x_gtPutCell( row, col + ( int )( count - shown + i ), color, 0, s_screenCellCode( codes[i] ) );
            else
               x_gtPutCell( row, col + ( int )i, color, 0, s_screenCellCode( codes[count - shown + i] ) );
         }

         x_gtFlush();
         x_sysSleep( delay );
      }

      x_gtSetPos( ( unsigned short )row, ( unsigned short )( col + ( int )count ) );
   }

   x_xfree( codes );
   x_retc( ctx, "" );
}

/* SayScreen(): a string written with the screen colors kept, going on in the next row; the cursor stays */
void x_screenSayScreen( X_CALL_CTX *ctx )
{
   const char *text = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 ), offset = 0;
   int row, col, start, color;
   uint8_t attr;
   uint16_t character;

   if( s_screenStart( ctx, 2, &row, &start ) )
   {
      col = start;
      while( offset < length && row <= x_gtMaxRow() )
      {
         if( x_gtGetCell( row, col, &color, &attr, &character ) )
            x_gtPutCell( row, col++, color, attr, s_screenCellChar( text, length, &offset ) );
         else
         {
            ++row;
            col = start;
         }
      }

      x_gtFlush();
   }

   x_retc( ctx, "" );
}

/* SaySpread(): a string spread from its middle to both sides with a delay; the cursor stays */
void x_screenSaySpread( X_CALL_CTX *ctx )
{
   size_t count, first, last, i;
   uint32_t *codes = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &count );
   double delay = IIF( X_ISNUM( ctx, 2 ), x_parnd( ctx, 2 ), 4.0 ) / 1000.0;
   int color = s_screenStdColor();
   unsigned short cursorRow = 0, cursorCol = 0;
   int row, center, left;

   x_gtGetPos( &cursorRow, &cursorCol );
   row = ( int )x_parnintdef( ctx, 3, cursorRow );
   center = ( int )x_parnintdef( ctx, 4, x_gtMaxCol() / 2 );
   left = center - ( int )( count / 2 );

   if( count > 0 && row >= 0 && row <= x_gtMaxRow() && center >= 0 && center <= x_gtMaxCol() )
   {
      first = ( count - 1 ) / 2;
      last = count / 2;
      for( ;; )
      {
         for( i = first; i <= last; ++i )
            x_gtPutCell( row, left + ( int )i, color, 0, s_screenCellCode( codes[i] ) );

         x_gtFlush();
         x_sysSleep( delay );
         if( first == 0 )
            break;

         --first;
         ++last;
      }
   }

   x_xfree( codes );
   x_retc( ctx, "" );
}

/* ScreenMark(): the occurrences of a string on the screen, between cPre and cPost, take a color */
void x_screenScreenMark( X_CALL_CTX *ctx )
{
   size_t count, preCount = 0, postCount = 0, total, pos, i;
   uint32_t *search = x_ucodes( x_parc( ctx, 1 ), x_parclen( ctx, 1 ), &count );
   uint32_t *pre = NULL;
   uint32_t *post = NULL;
   uint16_t *cells;
   int color = x_colorArg( ctx, 2, x_clearColor );
   int exact = x_parl( ctx, 3 );
   int all = x_parl( ctx, 4 );
   int cols = x_gtMaxCol() + 1;
   int found = 0, cellColor, row, col;
   uint8_t attr;
   uint16_t character;

   if( X_ISCHAR( ctx, 5 ) )
      pre = x_ucodes( x_parc( ctx, 5 ), x_parclen( ctx, 5 ), &preCount );

   if( X_ISCHAR( ctx, 6 ) )
      post = x_ucodes( x_parc( ctx, 6 ), x_parclen( ctx, 6 ), &postCount );

   total = ( size_t )( x_gtMaxRow() + 1 ) * ( size_t )cols;
   cells = ( uint16_t * )x_xgrab( ( total + 1 ) * sizeof( uint16_t ) );
   for( pos = 0; pos < total; ++pos )
   {
      if( !x_gtGetCell( ( int )( pos / ( size_t )cols ), ( int )( pos % ( size_t )cols ), &cellColor, &attr, &cells[pos] ) )
         cells[pos] = 0;
   }

   for( pos = 0; count > 0 && pos + count <= total; ++pos )
   {
      if( !s_screenMatch( cells + pos, search, count, exact ) )
         continue;

      if( pre != NULL && pos > 0 && !s_screenInSet( cells[pos - 1], pre, preCount ) )
         continue;

      if( post != NULL && pos + count < total && !s_screenInSet( cells[pos + count], post, postCount ) )
         continue;

      for( i = pos; i < pos + count; ++i )
      {
         row = ( int )( i / ( size_t )cols );
         col = ( int )( i % ( size_t )cols );
         if( x_gtGetCell( row, col, &cellColor, &attr, &character ) )
            x_gtPutCell( row, col, color, attr, character );
      }

      found = 1;
      if( !all )
         break;

      pos += count - 1;
   }

   x_gtFlush();
   x_xfree( cells );
   x_xfree( search );
   x_xfree( pre );
   x_xfree( post );
   x_retl( ctx, found );
}
