/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-terminal.c
 *
 */

#if defined( _WIN32 )
   #define WIN32_LEAN_AND_MEAN
   #include <windows.h>
#else
   #define _POSIX_C_SOURCE 200809L
#endif

#include "terminal.h"
#include "xdev-ct.h"

/* The bytes of one cell in a saved screen: character, color, attribute, foreground and background */
enum
{
   GT_SAVED_CELL = 12,
   GT_SAVED_LAST = 0x80
};

/* Alert(): the text in UTF-16, the layout for the current screen size and the saved screen */
typedef struct
{
   uint16_t *text; /* message, '\n' separates lines */
   int textLength;
   uint16_t **options;
   int *optionLength;
   int *optionCol; /* screen column of each option */
   int optionCount;
   int optionWidth; /* all options with their spaces */
   const uint16_t **lines; /* wrapped message lines */
   int *lineLength;
   int lineCount;
   int top, left, bottom, right;
   unsigned char *saved; /* screen under the box */
   int colorNormal;
   int colorHigh;
   int choice; /* selected option, from 0 */
} GT_ALERT;

/* The registered drivers and the current screen */
static const GT_INIT *gtRegistry[32];
static int gtCount;
static GT_BASE *currentGt;

/* The character that clears the screen and fills a window of WBox() (SetClearB()) and the color of
   clearing (SetClearA()). Cls() takes the color only when the program has set it */
int clearChar = ' ';
int clearColor = 7;
int clearColorSet = 0;

/* The last key of a program without GT, e.g. set by Read of the GUI */
static int inkeyLastNoGt;

/* A special key and its codes with Alt, Ctrl and Shift, the position is the value of the extended key */
typedef struct
{
   int plain;
   int alt;
   int ctrl;
   int shift;
} INKEY_TRANSLATION;

static const INKEY_TRANSLATION inkeySpecial[29] = {
   { K_F1, K_ALT_F1, K_CTRL_F1, K_SH_F1 },
   { K_F2, K_ALT_F2, K_CTRL_F2, K_SH_F2 },
   { K_F3, K_ALT_F3, K_CTRL_F3, K_SH_F3 },
   { K_F4, K_ALT_F4, K_CTRL_F4, K_SH_F4 },
   { K_F5, K_ALT_F5, K_CTRL_F5, K_SH_F5 },
   { K_F6, K_ALT_F6, K_CTRL_F6, K_SH_F6 },
   { K_F7, K_ALT_F7, K_CTRL_F7, K_SH_F7 },
   { K_F8, K_ALT_F8, K_CTRL_F8, K_SH_F8 },
   { K_F9, K_ALT_F9, K_CTRL_F9, K_SH_F9 },
   { K_F10, K_ALT_F10, K_CTRL_F10, K_SH_F10 },
   { K_F11, K_ALT_F11, K_CTRL_F11, K_SH_F11 },
   { K_F12, K_ALT_F12, K_CTRL_F12, K_SH_F12 },
   { K_UP, K_ALT_UP, K_CTRL_UP, K_UP },
   { K_DOWN, K_ALT_DOWN, K_CTRL_DOWN, K_DOWN },
   { K_LEFT, K_ALT_LEFT, K_CTRL_LEFT, K_LEFT },
   { K_RIGHT, K_ALT_RIGHT, K_CTRL_RIGHT, K_RIGHT },
   { K_HOME, K_ALT_HOME, K_CTRL_HOME, K_HOME },
   { K_END, K_ALT_END, K_CTRL_END, K_END },
   { K_PGUP, K_ALT_PGUP, K_CTRL_PGUP, K_PGUP },
   { K_PGDN, K_ALT_PGDN, K_CTRL_PGDN, K_PGDN },
   { K_INS, K_ALT_INS, K_CTRL_INS, K_INS },
   { K_DEL, K_ALT_DEL, K_CTRL_DEL, K_DEL },
   { K_BS, K_ALT_BS, K_CTRL_BS, K_SH_BS },
   { K_TAB, K_ALT_TAB, K_CTRL_TAB, K_SH_TAB },
   { K_ESC, K_ALT_ESC, K_ESC, K_ESC },
   { K_ENTER, K_ALT_ENTER, K_CTRL_ENTER, K_ENTER },
   { KP_CENTER, 0, KP_CTRL_5, '5' },
   { 0, 0, K_CTRL_PRTSCR, 0 },
   { 0, 0, 0, 0 }
};

/* Alt + A to Alt + Z */
static const int inkeyAltLetter[26] = {
   K_ALT_A, K_ALT_B, K_ALT_C, K_ALT_D, K_ALT_E, K_ALT_F, K_ALT_G, K_ALT_H, K_ALT_I,
   K_ALT_J, K_ALT_K, K_ALT_L, K_ALT_M, K_ALT_N, K_ALT_O, K_ALT_P, K_ALT_Q, K_ALT_R,
   K_ALT_S, K_ALT_T, K_ALT_U, K_ALT_V, K_ALT_W, K_ALT_X, K_ALT_Y, K_ALT_Z
};

static uint16_t gtNextCharacter( const GT_BASE *gt, const unsigned char *text, size_t length, size_t *offset );

/* ---------------------------------------------------------------------------------------------
   Blocks of the program and the end of the program
   --------------------------------------------------------------------------------------------- */

/* Evaluate the key reader or the key filter, the filter gets the key */
static int gtBlockKey( ITEM *code, int key, int filter )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM value = { IT_INTEGER, { .integer = key } };
   ARG argument = { &value, 0 };
   CALL_CTX context = { 0 };
   double number;

   ItemCopy( &block, code );
   evalBlock( &context, &result, &block, IIF( filter, 1, 0 ), IIF( filter, &argument, NULL ) );
   number = ItemGetND( &result );

   return IIF( isfinite( number ) && number >= INT_MIN && number <= INT_MAX, ( int )number, 0 );
}

static void gtResizeCall( CALL_CTX *ctx )
{
   evalBlock( ctx, ctx->result, ( const ITEM * )ctx->args[0].value, 0, NULL );
}

/* Evaluate the resize block inside the driver, its error waits for callbackRaisePending() */
static void gtBlockResize( ITEM *code )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG argument = { &block, 0 };

   ItemCopy( &block, code );
   callbackEnterDll();
   callbackInvoke( gtResizeCall, &result, 1, &argument );
   callbackLeaveDll();
}

static void gtModuleNone( CALL_CTX *ctx )
{
   UNUSED( ctx );
}

/* The end of the program releases the blocks while the runtime still works */
static void gtModuleExit( CALL_CTX *ctx )
{
   GT_BASE *gt;

   UNUSED( ctx );
   ctExit();
   gt = gtCurrent();
   if( gt )
      gtReleaseItems( gt );
}

__attribute__( ( constructor ) ) static void gtModuleRegister( void )
{
   moduleRegister( gtModuleNone, gtModuleNone, gtModuleExit, gtModuleNone );
}

/* ---------------------------------------------------------------------------------------------
   The base driver: the screen buffer that every GT draws from
   --------------------------------------------------------------------------------------------- */

/* The screens held by the inkey() calls in progress, the innermost first. exit() in inkey() (Alt+C,
   the close button, Ctrl+Break) skips their release, so gtExit() takes them back and the driver
   ends and gives the terminal back */
typedef struct GtHeld
{
   GT_BASE       *gt;
   struct GtHeld *next;
} GtHeld;

static GtHeld *gtHeldList;

static void gtReleaseHeld( GtHeld *held )
{
   gtHeldList = held->next;
   if( held->gt )
      gtRelease( held->gt );
}

/* A new screen buffer of rows x cols, the old cells are kept where they fit */
static int gt_base_Resize( GT_BASE *gt, int rows, int cols )
{
   GT_CELL *screen, *previous;
   uint8_t *dirty;
   size_t count, i;
   int row, copyRows, copyCols;

   if( rows <= 0 || cols <= 0 || ( size_t )rows > SIZE_MAX / sizeof( GT_CELL ) / ( size_t )cols )
      return 0;

   if( gt->screenBuffer && rows == gt->rows && cols == gt->cols )
      return 1;

   count = ( size_t )rows * cols;
   screen = ( GT_CELL * )xgrabArray( count, sizeof( GT_CELL ) );
   previous = ( GT_CELL * )xgrabArray( count, sizeof( GT_CELL ) );
   dirty = ( uint8_t * )xgrab( ( size_t )rows );

   for( i = 0; i < count; ++i )
   {
      screen[i].character = ' ';
      screen[i].color = ( uint8_t )gt->colors[0]; /* new cells take the standard SetColor() color */
      screen[i].attr = 0;
      screen[i].foreground = gt->foreground; /* and the SetColorExt() colors, when they are set */
      screen[i].background = gt->background;
   }

   memset( previous, 0xFF, count * sizeof( GT_CELL ) );
   memset( dirty, IIF( gt->screenActive, 1, 0 ), ( size_t )rows );

   if( gt->screenBuffer )
   {
      copyRows = IIF( rows < gt->rows, rows, gt->rows );
      copyCols = IIF( cols < gt->cols, cols, gt->cols );
      for( row = 0; row < copyRows; ++row )
      {
         GT_CELL *target = screen + ( size_t )row * cols;
         const GT_CELL *source = gt->screenBuffer + ( size_t )row * gt->cols;

         memcpy( target, source, ( size_t )copyCols * sizeof( GT_CELL ) );
      }

      xfree( gt->screenBuffer );
      xfree( gt->prevBuffer );
      xfree( gt->dirtyLines );
   }

   gt->screenBuffer = screen;
   gt->prevBuffer = previous;
   gt->dirtyLines = dirty;
   gt->rows = rows;
   gt->cols = cols;
   gt->cursorDirty = 1;

   return 1;
}

/* The start of a screen: the standard handles, the colors of SetColor() and 25 x 80 cells */
static void gt_base_Init( GT_BASE *gt, int inputHandle, int outputHandle, int errorHandle )
{
   gt->inputHandle = inputHandle;
   gt->outputHandle = outputHandle;
   gt->errorHandle = errorHandle;
   gt->cursorStyle = 1;
   gt->blink = 1;
   gt->colors[0] = 7;
   gt->colors[1] = 0x70;
   gt->colors[2] = 0;
   gt->colors[3] = 0;
   gt->colors[4] = 0x70;
   gt->colorCount = 5;
   gt->foreground = GT_RGB_DEFAULT;
   gt->background = GT_RGB_DEFAULT;
   gt->funcs->Resize( gt, 25, 80 );
}

/* Release the blocks and the cargo of gtInfo() */
void gtReleaseItems( GT_BASE *gt )
{
   ITEM *filter = gt->inkeyFilterBlock;
   ITEM *reader = gt->inkeyReadBlock;
   ITEM *resize = gt->resizeBlock;
   ITEM *cargo = gt->cargo;

   gt->inkeyFilterBlock = NULL;
   gt->inkeyReadBlock = NULL;
   gt->resizeBlock = NULL;
   gt->cargo = NULL;

   ItemRelease( filter );
   ItemRelease( reader );
   ItemRelease( resize );
   ItemRelease( cargo );
}

/* Release a screen */
static void gt_base_Exit( GT_BASE *gt )
{
   gtReleaseItems( gt );
   if( gt->inkeyText )
      xfree( gt->inkeyText );

   if( gt->screenBuffer )
   {
      xfree( gt->screenBuffer );
      xfree( gt->prevBuffer );
      xfree( gt->dirtyLines );
   }

   xfree( gt->funcs );
   xfree( gt );
}

/* Do two cells look the same? */
static int gtCellEqual( const GT_CELL *a, const GT_CELL *b )
{
   if( a->character != b->character || a->color != b->color || a->attr != b->attr )
      return 0;

   return a->foreground == b->foreground && a->background == b->background;
}

/* Draw the changed parts of the dirty lines, gaps up to redrawMax equal cells are drawn with them */
static void gt_base_RedrawDiff( GT_BASE *gt )
{
   int row, col, first, last;
   size_t offset, size;

   for( row = 0; row < gt->rows; ++row )
   {
      if( !gt->dirtyLines[row] )
         continue;

      offset = ( size_t )row * gt->cols;
      col = 0;
      while( col < gt->cols )
      {
         if( gtCellEqual( &gt->screenBuffer[offset + col], &gt->prevBuffer[offset + col] ) )
         {
            ++col;
            continue;
         }

         first = col++;
         last = col;
         while( col < gt->cols )
         {
            if( !gtCellEqual( &gt->screenBuffer[offset + col], &gt->prevBuffer[offset + col] ) )
               last = col + 1;
            else if( col - last >= gt->redrawMax )
               break;

            ++col;
         }

         col = last;
         gt->funcs->Redraw( gt, row, first, col - first );
         if( gt->outputError )
            return;

         size = ( size_t )( col - first ) * sizeof( GT_CELL );
         memcpy( &gt->prevBuffer[offset + first], &gt->screenBuffer[offset + first], size );
      }

      gt->dirtyLines[row] = 0;
   }
}

/* Show the changes */
static void gt_base_Refresh( GT_BASE *gt )
{
   gt->funcs->RedrawDiff( gt );
}

/* The base driver has no device to draw on */
static void gt_base_Redraw( GT_BASE *gt, int row, int col, int count )
{
   UNUSED( gt );
   UNUSED( row );
   UNUSED( col );
   UNUSED( count );
}

/* Show the changes unless DispBegin() holds them */
static void gt_base_Flush( GT_BASE *gt )
{
   if( gt->dispCount == 0 )
      gt->funcs->Refresh( gt );
}

/* The base driver has no bell */
static void gt_base_Bell( GT_BASE *gt )
{
   UNUSED( gt );
}

/* Before the program gives the screen to another program */
static int gt_base_Suspend( GT_BASE *gt )
{
   gt->funcs->Refresh( gt );

   return 1;
}

/* After another program used the screen: everything is drawn again */
static int gt_base_Resume( GT_BASE *gt )
{
   memset( gt->prevBuffer, 0xFF, ( size_t )gt->rows * gt->cols * sizeof( GT_CELL ) );
   memset( gt->dirtyLines, 1, ( size_t )gt->rows );
   gt->screenActive = 1;
   gt->cursorDirty = 1;
   gt->funcs->Refresh( gt );

   return !gt->outputError;
}

/* The base driver cannot change the screen size */
static int gt_base_SetMode( GT_BASE *gt, int rows, int cols )
{
   return rows == gt->rows && cols == gt->cols;
}

/* The name of the base driver */
static const char *gt_base_Version( GT_BASE *gt, int type )
{
   UNUSED( gt );
   UNUSED( type );

   return "NUL";
}

/* The base driver has no keyboard */
static int gt_base_ReadKey( GT_BASE *gt, int eventMask )
{
   UNUSED( gt );
   UNUSED( eventMask );

   return 0;
}

/* The screen size */
static void gt_base_GetSize( GT_BASE *gt, int *rows, int *cols )
{
   *rows = gt->rows;
   *cols = gt->cols;
}

/* Move the cursor */
static void gt_base_SetPos( GT_BASE *gt, int row, int col )
{
   gt->cursorDirty = 1;
   gt->row = row;
   gt->col = col;
}

/* Set the cursor shape */
static void gt_base_SetCursorStyle( GT_BASE *gt, int style )
{
   gt->cursorDirty = 1;
   gt->cursorStyle = style;
}

/* Forget the changes that were not shown */
static void gt_base_SemiCold( GT_BASE *gt )
{
   memset( gt->dirtyLines, 0, ( size_t )gt->rows );
}

/* Draw an area again, for example after another window covered it */
static void gt_base_ExposeArea( GT_BASE *gt, int top, int left, int bottom, int right )
{
   int row, col, swap;

   if( top > bottom )
   {
      swap = top;
      top = bottom;
      bottom = swap;
   }

   if( left > right )
   {
      swap = left;
      left = right;
      right = swap;
   }

   top = IIF( top < 0, 0, top );
   left = IIF( left < 0, 0, left );
   bottom = IIF( bottom >= gt->rows, gt->rows - 1, bottom );
   right = IIF( right >= gt->cols, gt->cols - 1, right );
   for( row = top; row <= bottom; ++row )
   {
      for( col = left; col <= right; ++col )
         memset( &gt->prevBuffer[( size_t )row * gt->cols + col], 0xFF, sizeof( GT_CELL ) );

      gt->dirtyLines[row] = 1;
   }
}

/* The cursor, its shape is 0 when it is outside the screen */
static void gt_base_GetScrCursor( GT_BASE *gt, int *row, int *col, int *style )
{
   *row = gt->row;
   *col = gt->col;
   *style = IIF( *row < 0 || *col < 0 || *row >= gt->rows || *col >= gt->cols, 0, gt->cursorStyle );
}

/* The color, attribute and character of a cell, 0 outside the screen */
static int gt_base_GetScrChar( GT_BASE *gt, int row, int col, int *color, uint8_t *attr, uint16_t *character )
{
   const GT_CELL *cell;

   if( row < 0 || row >= gt->rows || col < 0 || col >= gt->cols )
      return 0;

   cell = &gt->screenBuffer[( size_t )row * gt->cols + col];
   *color = cell->color;
   *attr = cell->attr;
   *character = cell->character;

   return 1;
}

/* DispBegin(): hold the changes */
static void gt_base_DispBegin( GT_BASE *gt )
{
   if( gt->dispCount < UINT_MAX )
      ++gt->dispCount;
}

/* DispEnd(): show the changes after the last DispEnd() */
static void gt_base_DispEnd( GT_BASE *gt )
{
   if( gt->dispCount )
      --gt->dispCount;

   gt->funcs->Flush( gt );
}

/* DispCount() */
static int gt_base_DispCount( GT_BASE *gt )
{
   return ( int )gt->dispCount;
}

/* SaveScreen(): the cells of an area, GT_SAVED_CELL bytes each, cells outside the screen are spaces */
static void gtSaveBuffer( GT_BASE *gt, int top, int left, int bottom, int right, unsigned char *buffer )
{
   GT_CELL cell;
   int row, col;

   for( row = top; row <= bottom; ++row )
   {
      for( col = left; col <= right; ++col )
      {
         cell.character = ' ';
         cell.color = 7;
         cell.attr = 0;
         cell.foreground = GT_RGB_DEFAULT;
         cell.background = GT_RGB_DEFAULT;
         if( row < gt->rows && col < gt->cols )
            cell = gt->screenBuffer[( size_t )row * gt->cols + col];

         *buffer++ = ( unsigned char )cell.character;
         *buffer++ = ( unsigned char )( cell.character >> 8 );
         *buffer++ = cell.color;
         *buffer++ = ( unsigned char )( cell.attr & ~GT_SAVED_LAST );
         *buffer++ = ( unsigned char )cell.foreground;
         *buffer++ = ( unsigned char )( cell.foreground >> 8 );
         *buffer++ = ( unsigned char )( cell.foreground >> 16 );
         *buffer++ = ( unsigned char )( cell.foreground >> 24 );
         *buffer++ = ( unsigned char )cell.background;
         *buffer++ = ( unsigned char )( cell.background >> 8 );
         *buffer++ = ( unsigned char )( cell.background >> 16 );
         *buffer++ = ( unsigned char )( cell.background >> 24 );
      }
   }
}

/* A color of a saved cell: 4 bytes, low byte first */
static uint32_t gtSavedRgb( const unsigned char *bytes )
{
   uint32_t value = ( uint32_t )bytes[0] | ( ( uint32_t )bytes[1] << 8 );

   return value | ( ( uint32_t )bytes[2] << 16 ) | ( ( uint32_t )bytes[3] << 24 );
}

/* RestScreen(): put saved cells back, cells outside the screen are skipped */
static void gtRestBuffer( GT_BASE *gt, int top, int left, int bottom, int right, const unsigned char *buffer,
                          int marked )
{
   int row, col;
   int lastRow = IIF( bottom < gt->rows, bottom, gt->rows - 1 );
   int lastCol = IIF( right < gt->cols, right, gt->cols - 1 );

   for( row = top; row <= lastRow; ++row )
   {
      for( col = left; col <= right; ++col, buffer += GT_SAVED_CELL )
      {
         uint16_t character = ( uint16_t )( buffer[0] | ( ( unsigned int )buffer[1] << 8 ) );
         uint32_t foreground = gtSavedRgb( buffer + 4 );
         uint32_t background = gtSavedRgb( buffer + 8 );

         if( col <= lastCol )
         {
            gt->funcs->PutChar( gt, row, col, buffer[2], ( uint8_t )( buffer[3] & ~GT_SAVED_LAST ), character );
            if( foreground != GT_RGB_DEFAULT || background != GT_RGB_DEFAULT )
            {
               GT_CELL *target = &gt->screenBuffer[( size_t )row * gt->cols + col];

               target->foreground = foreground;
               target->background = background;
            }
         }

         if( marked && ( buffer[3] & GT_SAVED_LAST ) )
            return;
      }
   }
}

/* GT_INKEYFILTER, GT_INKEYREAD and GT_RESIZEBLOCK: the old block, a new block or NIL replaces it */
static int gtInfoBlock( GT_INFO *info, ITEM **slot )
{
   if( !info->result )
      info->result = ItemNew( NULL );

   if( *slot )
      ItemCopy( info->result, *slot );
   else
      ItemClear( info->result );

   if( info->newValue && ( IS_BLOCK( info->newValue ) || IS_NIL( info->newValue ) ) )
   {
      ITEM *previous = *slot;

      *slot = IIF( IS_BLOCK( info->newValue ), ItemNew( info->newValue ), NULL );
      ItemRelease( previous );
   }

   return 1;
}

/* GT_CARGO: the old value, a new value replaces it */
static int gtInfoCargo( GT_BASE *gt, GT_INFO *info )
{
   if( !info->result )
      info->result = ItemNew( NULL );

   if( gt->cargo )
      ItemCopy( info->result, gt->cargo );
   else
      ItemClear( info->result );

   if( info->newValue )
   {
      if( !gt->cargo )
         gt->cargo = ItemNew( info->newValue );
      else
         ItemCopy( gt->cargo, info->newValue );
   }

   return 1;
}

/* GT_EXPOSEAREA: { nTop, nLeft, nBottom, nRight } is drawn again */
static int gtInfoArea( GT_BASE *gt, GT_INFO *info )
{
   ITEM *area = info->newValue;
   int64_t values[4];
   size_t index;

   info->result = ItemPutL( info->result, 0 );
   if( !area || !IS_ARRAY( area ) || ArrayLen( area ) != 4 )
      return 1;

   for( index = 0; index < 4; ++index )
   {
      ITEM *item = ArrayGetItemPtr( area, index + 1 );

      if( !IS_NUMERIC( item ) || ItemGetNInt( item ) < INT_MIN || ItemGetNInt( item ) > INT_MAX )
         return 1;

      values[index] = ItemGetNInt( item );
   }

   gt->funcs->ExposeArea( gt, ( int )values[0], ( int )values[1], ( int )values[2], ( int )values[3] );
   info->result = ItemPutL( info->result, 1 );

   return 1;
}

/* GT_GETWIN: { nRow, nCol, nCursor, nMaxRow, nMaxCol, cScreen, NIL } of the whole screen
   GT_NEWWIN clears the screen first */
static int gtInfoGetWin( GT_BASE *gt, int type, GT_INFO *info )
{
   size_t length;
   char *buffer;

   if( type == GT_NEWWIN )
   {
      gt->funcs->DispBegin( gt );
      gt->funcs->Scroll( gt, 0, 0, gt->rows - 1, gt->cols - 1, gt->colors[gt->colorIndex], ' ', 0, 0 );
      gt->funcs->SetPos( gt, 0, 0 );
      gt->funcs->SetCursorStyle( gt, SC_NORMAL );
      gt->funcs->DispEnd( gt );
   }

   length = ( size_t )gt->rows * gt->cols * GT_SAVED_CELL;
   buffer = ( char * )xgrab( length + 1 );

   gtSaveBuffer( gt, 0, 0, gt->rows - 1, gt->cols - 1, ( unsigned char * )buffer );
   buffer[length] = '\0';
   if( !info->result )
      info->result = ItemNew( NULL );

   ArrayNew( info->result, 7 );
   ArraySetNI( info->result, 1, gt->row );
   ArraySetNI( info->result, 2, gt->col );
   ArraySetNI( info->result, 3, gt->cursorStyle );
   ArraySetNI( info->result, 4, gt->rows - 1 );
   ArraySetNI( info->result, 5, gt->cols - 1 );
   ItemPutCLPtr( ArrayGetItemPtr( info->result, 6 ), buffer, length );

   return 1;
}

/* GT_SETWIN: the screen of GT_GETWIN back, .F. for an array that is not one */
static int gtInfoSetWin( GT_BASE *gt, GT_INFO *info )
{
   ITEM *state = info->newValue;
   int64_t values[5];
   size_t index, rows, cols;
   ITEM *buffer;
   const unsigned char *cells;

   info->result = ItemPutL( info->result, 0 );
   if( !state || !IS_ARRAY( state ) || ArrayLen( state ) != 7 )
      return 1;

   for( index = 0; index < 5; ++index )
   {
      ITEM *item = ArrayGetItemPtr( state, index + 1 );

      if( !IS_NUMERIC( item ) )
         return 1;

      values[index] = ItemGetNInt( item );
   }

   if( values[0] < INT_MIN || values[0] > INT_MAX || values[1] < INT_MIN || values[1] > INT_MAX )
      return 1;

   if( values[2] < SC_NONE || values[2] > SC_SPECIAL2 )
      return 1;

   if( values[3] < 0 || values[3] >= INT_MAX || values[4] < 0 || values[4] >= INT_MAX )
      return 1;

   rows = ( size_t )values[3] + 1;
   cols = ( size_t )values[4] + 1;
   buffer = ArrayGetItemPtr( state, 6 );
   if( rows > SIZE_MAX / GT_SAVED_CELL / cols || !IS_STRING( buffer ) )
      return 1;

   if( ItemGetCLen( buffer ) != rows * cols * GT_SAVED_CELL )
      return 1;

   cells = ( const unsigned char * )ItemGetCPtr( buffer );
   gt->funcs->DispBegin( gt );
   gtRestBuffer( gt, 0, 0, ( int )values[3], ( int )values[4], cells, 0 );
   gt->funcs->SetPos( gt, ( int )values[0], ( int )values[1] );
   gt->funcs->SetCursorStyle( gt, ( int )values[2] );
   gt->funcs->DispEnd( gt );
   info->result = ItemPutL( info->result, gt->outputError == 0 );

   return 1;
}

/* gtInfo() questions every driver answers the same way, 0 for a question the base driver does not know */
static int gt_base_Info( GT_BASE *gt, int type, GT_INFO *info )
{
   int console;

   switch( type )
   {
   case GT_INKEYFILTER:
      return gtInfoBlock( info, &gt->inkeyFilterBlock );

   case GT_INKEYREAD:
      return gtInfoBlock( info, &gt->inkeyReadBlock );

   case GT_RESIZEBLOCK:
      return gtInfoBlock( info, &gt->resizeBlock );

   case GT_CARGO:
      return gtInfoCargo( gt, info );

   case GT_COMPATBUFFER:
      info->result = ItemPutL( info->result, gt->compatBuffer );
      if( info->newValue && IS_LOGICAL( info->newValue ) )
         gt->funcs->SetFlag( gt, type, ItemGetL( info->newValue ) );

      return 1;

   case GT_REDRAWMAX:
      info->result = ItemPutNI( info->result, gt->redrawMax );
      if( info->newValue && IS_NUMERIC( info->newValue ) )
      {
         double number = ItemGetND( info->newValue );

         if( isfinite( number ) && number >= 0 && number <= INT_MAX )
            gt->funcs->SetFlag( gt, type, ( int )number );
      }

      return 1;

   case GT_STDOUTCON:
   case GT_STDERRCON:
      console = IIF( type == GT_STDOUTCON, gt->stdoutConsole, gt->stderrConsole );
      info->result = ItemPutL( info->result, console );
      if( info->newValue && IS_LOGICAL( info->newValue ) )
         gt->funcs->SetFlag( gt, type, ItemGetL( info->newValue ) );

      return 1;

   case GT_EXPOSEAREA:
      return gtInfoArea( gt, info );

   case GT_NEWWIN:
   case GT_GETWIN:
      return gtInfoGetWin( gt, type, info );

   case GT_SETWIN:
      return gtInfoSetWin( gt, info );

   default:
      return 0;
   }
}

/* Parses one color of a color string ("W+/B") up to a comma or the end, the result is -1 for an
   invalid character, otherwise whether a color was given */
static int gtColorParse( const unsigned char **text, int *color )
{
   const unsigned char *p = *text;
   int part = 0;
   int seen = 0;
   int ch, value;

   *color = 0;
   while( *p && *p != ',' )
   {
      ch = toupper( *p++ );
      if( isspace( ch ) )
         continue;

      seen = 1;
      switch( ch )
      {
      case '/':
         part = 1;
         break;

      case '*':
         *color |= 128;
         break;

      case '+':
         *color |= 8;
         break;

      case 'N':
         *color &= IIF( part, ~0x70, ~7 );
         break;

      case 'B':
         *color |= IIF( part, 0x10, 1 );
         break;

      case 'G':
         *color |= IIF( part, 0x20, 2 );
         break;

      case 'R':
         *color |= IIF( part, 0x40, 4 );
         break;

      case 'W':
         *color |= IIF( part, 0x70, 7 );
         break;

      case 'I':
         *color = ( *color & 0x88 ) | 0x70;
         part = 1;
         break;

      case 'X':
         *color &= 0x88;
         break;

      default:
         if( ch < '0' || ch > '9' )
            return -1;

         /* A color number: the background after '/', else the foreground */
         value = ch - '0';
         while( *p >= '0' && *p <= '9' )
            value = ( value * 10 + *p++ - '0' ) & 15;

         if( part )
            *color = ( *color & 0x0F ) | ( ( value & 15 ) << 4 );
         else
            *color = ( *color & 0xF0 ) | ( value & 15 );
      }
   }

   *text = p;

   return seen;
}

/* UTF-8 text of an item as UTF-16 cells, in an xgrab() buffer */
static uint16_t *gtAlertText( const GT_BASE *gt, const ITEM *item, int *length )
{
   const unsigned char *source = ( const unsigned char * )ItemGetCPtr( item );
   size_t size = ItemGetCLen( item );
   size_t offset = 0;
   uint16_t *text = ( uint16_t * )xgrab( ( size + 1 ) * sizeof( uint16_t ) );

   *length = 0;
   while( offset < size )
      text[( *length )++] = gtNextCharacter( gt, source, size, &offset );

   return text;
}

/* Lays the box out for the current screen size and saves the screen under it. Lines are split
   at '\n' and wrapped at a space when they are wider than the screen. */
static void gtAlertLayout( GT_BASE *gt, GT_ALERT *alert )
{
   int maxWidth = IIF( gt->cols > 5, gt->cols - 4, 1 );
   int maxLines = IIF( gt->rows > 5, gt->rows - 4, 1 );
   int start = 0;
   int width = alert->optionWidth;
   int height, index, first;

   alert->lineCount = 0;
   while( start <= alert->textLength && alert->lineCount < maxLines )
   {
      int end = start;
      int length;

      while( end < alert->textLength && alert->text[end] != '\n' )
         ++end;

      length = end - start;
      if( length > maxWidth )
      {
         for( length = maxWidth; length > 0 && alert->text[start + length] != ' '; --length )
            ;

         if( length == 0 )
            length = maxWidth;

         end = start + length - IIF( alert->text[start + length] == ' ', 0, 1 );
      }

      alert->lines[alert->lineCount] = alert->text + start;
      alert->lineLength[alert->lineCount++] = length;
      width = IIF( length > width, length, width );
      start = end + 1;
   }

   width = IIF( width > maxWidth, maxWidth, width );
   height = alert->lineCount + 4;
   alert->top = IIF( gt->rows > height, ( gt->rows - height ) / 2, 0 );
   alert->left = IIF( gt->cols > width + 4, ( gt->cols - width - 4 ) / 2, 0 );
   alert->bottom = alert->top + height - 1;
   alert->right = alert->left + width + 3;

   /* The options are centred in the box, two spaces apart */
   first = alert->left + 2 + IIF( width > alert->optionWidth, ( width - alert->optionWidth ) / 2, 0 );
   for( index = 0; index < alert->optionCount; ++index )
   {
      if( index == 0 )
         alert->optionCol[index] = first;
      else
         alert->optionCol[index] = alert->optionCol[index - 1] + alert->optionLength[index - 1] + 4;
   }

   xfree( alert->saved );
   alert->saved = ( unsigned char * )xgrab( ( size_t )height * ( width + 4 ) * GT_SAVED_CELL );
   gtSaveBuffer( gt, alert->top, alert->left, alert->bottom, alert->right, alert->saved );
}

/* The frame character of a cell of a box: 0 to 7 clockwise from the top left corner, 8 inside */
static int gtFrameIndex( int row, int col, int top, int left, int bottom, int right )
{
   if( row == top )
   {
      if( col == left )
         return 0;

      return IIF( col == right, 2, 1 );
   }

   if( row == bottom )
   {
      if( col == left )
         return 6;

      return IIF( col == right, 4, 5 );
   }

   if( col == left )
      return 7;

   return IIF( col == right, 3, 8 );
}

/* Draw the box, the message lines and the options, the chosen option is highlighted */
static void gtAlertDraw( GT_BASE *gt, const GT_ALERT *alert )
{
   static const uint16_t frame[9] = { 0x250C, 0x2500, 0x2510, 0x2502, 0x2518, 0x2500, 0x2514, 0x2502, ' ' };
   int row, col, index, i;

   gt->funcs->DispBegin( gt );
   for( row = alert->top; row <= alert->bottom; ++row )
   {
      for( col = alert->left; col <= alert->right; ++col )
      {
         index = gtFrameIndex( row, col, alert->top, alert->left, alert->bottom, alert->right );
         gt->funcs->PutChar( gt, row, col, alert->colorNormal, ( uint8_t )IIF( index == 8, 0, 1 ), frame[index] );
      }
   }

   /* Centred lines, then the options below an empty line */
   for( i = 0; i < alert->lineCount; ++i )
   {
      int first = alert->left + 2 + ( alert->right - alert->left - 3 - alert->lineLength[i] ) / 2;

      for( col = 0; col < alert->lineLength[i]; ++col )
         gt->funcs->PutChar( gt, alert->top + 1 + i, first + col, alert->colorNormal, 0, alert->lines[i][col] );
   }

   for( i = 0; i < alert->optionCount; ++i )
   {
      int color = IIF( i == alert->choice, alert->colorHigh, alert->colorNormal );

      for( col = 0; col < alert->optionLength[i] + 2 && alert->optionCol[i] + col < alert->right - 1; ++col )
      {
         uint16_t character = IIF( col == 0 || col > alert->optionLength[i], ' ', alert->options[i][col - 1] );

         gt->funcs->PutChar( gt, alert->bottom - 1, alert->optionCol[i] + col, color, 0, character );
      }
   }

   gt->funcs->DispEnd( gt );
}

/* The option under the mouse (from 1), 0 when there is none */
static int gtAlertClicked( GT_BASE *gt, const GT_ALERT *alert )
{
   int row, col, index;

   gt->funcs->MouseGetPos( gt, &row, &col );
   mouseHold( &row, &col );
   if( row != alert->bottom - 1 )
      return 0;

   for( index = 0; index < alert->optionCount; ++index )
   {
      if( col >= alert->optionCol[index] && col < alert->optionCol[index] + alert->optionLength[index] + 2 )
         return index + 1;
   }

   return 0;
}

/* The option whose first letter is the key, without case and the same with every locale (from
   1), 0 when there is none. A letter beyond ASCII comes as a Unicode key, as in GtKeyChar(). */
static int gtAlertLetter( const GT_ALERT *alert, int key )
{
   uint32_t letter = 0;
   int      index;

   if( key >= 32 && key < 127 )
      letter = ( uint32_t )key;
   else if( INKEY_ISUNICODE( key ) )
      letter = ( uint32_t )INKEY_VALUE( key );

   if( !letter )
      return 0;

   letter = transformUpper( letter );
   for( index = 0; index < alert->optionCount; ++index )
   {
      if( alert->optionLength[index] == 0 )
         continue;

      if( transformUpper( alert->options[index][0] ) == letter )
         return index + 1;
   }

   return 0;
}

/* Alert(): a box in the centre of the screen. After K_RESIZE the old screen comes back and the
   box is laid out again for the new size, so it stays in the centre of a resized window. */
static int gt_base_Alert( GT_BASE *gt, ITEM *message, ITEM *options, int colorNormal, int colorHigh, double delay )
{
   static const uint16_t okText[] = { 'O', 'k' };
   GT_ALERT alert;
   int cursorRow, cursorCol, cursorStyle, key, index;
   int result = -1;

   memset( &alert, 0, sizeof( alert ) );
   alert.colorNormal = colorNormal;
   alert.colorHigh = colorHigh;
   alert.text = gtAlertText( gt, message, &alert.textLength );
   alert.lines = ( const uint16_t ** )xgrab( ( ( size_t )alert.textLength + 1 ) * sizeof( uint16_t * ) );
   alert.lineLength = ( int * )xgrab( ( ( size_t )alert.textLength + 1 ) * sizeof( int ) );

   alert.optionCount = IIF( options && IS_ARRAY( options ), ( int )ArrayLen( options ), 0 );
   index = IIF( alert.optionCount, alert.optionCount, 1 );
   alert.options = ( uint16_t ** )xgrab( ( size_t )index * sizeof( uint16_t * ) );
   alert.optionLength = ( int * )xgrab( ( size_t )index * sizeof( int ) );
   alert.optionCol = ( int * )xgrab( ( size_t )index * sizeof( int ) );
   for( index = 0; index < alert.optionCount; ++index )
   {
      const ITEM *option = ArrayGetItemPtr( options, ( size_t )index + 1 );

      alert.options[index] = gtAlertText( gt, option, &alert.optionLength[index] );
   }

   if( alert.optionCount == 0 )
   {
      alert.options[0] = ( uint16_t * )okText;
      alert.optionLength[0] = 2;
      alert.optionCount = 1;
   }

   for( index = 0; index < alert.optionCount; ++index )
      alert.optionWidth += alert.optionLength[index] + 2 + IIF( index, 2, 0 );

   gt->funcs->GetScrCursor( gt, &cursorRow, &cursorCol, &cursorStyle );
   gt->funcs->SetCursorStyle( gt, SC_NONE );
   gtAlertLayout( gt, &alert );
   gtAlertDraw( gt, &alert );

   while( result < 0 )
   {
      /* The timeout and Escape give 0 */
      key = gt->funcs->InkeyGet( gt, 1, delay, INKEY_KEYBOARD | INKEY_LDOWN | INKEY_GTEVENT );
      switch( key )
      {
      case 0:
      case K_ESC:
         result = 0;
         break;

      case K_ENTER:
      case K_SPACE:
         result = alert.choice + 1;
         break;

      case K_LEFT:
      case K_SH_TAB:
         alert.choice = IIF( alert.choice > 0, alert.choice - 1, alert.optionCount - 1 );
         gtAlertDraw( gt, &alert );
         break;

      case K_RIGHT:
      case K_TAB:
         alert.choice = IIF( alert.choice < alert.optionCount - 1, alert.choice + 1, 0 );
         gtAlertDraw( gt, &alert );
         break;

      case K_LBUTTONDOWN:
         index = gtAlertClicked( gt, &alert );
         if( index > 0 )
            result = index;
         break;

      case K_RESIZE:
         gtRestBuffer( gt, alert.top, alert.left, alert.bottom, alert.right, alert.saved, 0 );
         gtAlertLayout( gt, &alert );
         gtAlertDraw( gt, &alert );
         break;

      default:
         /* The first letter of an option chooses it */
         index = gtAlertLetter( &alert, key );
         if( index > 0 )
            result = index;
         break;
      }
   }

   gtRestBuffer( gt, alert.top, alert.left, alert.bottom, alert.right, alert.saved, 0 );
   gt->funcs->SetCursorStyle( gt, cursorStyle );
   gt->funcs->SetPos( gt, cursorRow, cursorCol );
   gt->funcs->Flush( gt );

   for( index = 0; index < alert.optionCount && alert.options[0] != okText; ++index )
      xfree( alert.options[index] );

   xfree( alert.options );
   xfree( alert.optionLength );
   xfree( alert.optionCol );
   xfree( alert.lines );
   xfree( alert.lineLength );
   xfree( alert.text );
   xfree( alert.saved );

   return result;
}

/* GT_COMPATBUFFER, GT_REDRAWMAX, GT_STDOUTCON and GT_STDERRCON, returns the previous value */
static int gt_base_SetFlag( GT_BASE *gt, int type, int value )
{
   int previous = 0;

   if( type == GT_COMPATBUFFER )
   {
      previous = gt->compatBuffer;
      gt->compatBuffer = value != 0;
   }
   else if( type == GT_REDRAWMAX )
   {
      previous = gt->redrawMax;
      gt->redrawMax = value;
   }
   else if( type == GT_STDOUTCON )
   {
      previous = gt->stdoutConsole;
      gt->stdoutConsole = value != 0;
   }
   else if( type == GT_STDERRCON )
   {
      previous = gt->stderrConsole;
      gt->stderrConsole = value != 0;
   }

   return previous;
}

/* Is there a mouse? */
static int gt_base_mouse_IsPresent( GT_BASE *gt )
{
   return gt->mousePresent;
}

/* The mouse position */
static void gt_base_mouse_GetPos( GT_BASE *gt, int *row, int *col )
{
   *row = gt->mouseRow;
   *col = gt->mouseCol;
}

/* Move the mouse */
static void gt_base_mouse_SetPos( GT_BASE *gt, int row, int col )
{
   gt->mouseRow = row;
   gt->mouseCol = col;
}

/* The double click time in milliseconds */
static int gt_base_mouse_GetDoubleClickSpeed( GT_BASE *gt )
{
   return gt->mouseDoubleClickSpeed;
}

/* The number of mouse buttons */
static int gt_base_mouse_CountButton( GT_BASE *gt )
{
   return gt->mouseButtonCount;
}

/* Is mouse button 0 (left), 1 (right) or 2 (middle) down? */
static int gt_base_mouse_ButtonState( GT_BASE *gt, int button )
{
   return button >= 0 && button < 3 && ( gt->mouseButtons & ( 1u << button ) ) != 0;
}

/* The base driver has no mouse pointer to show or hide */
static void gt_base_mouse_SetCursor( GT_BASE *gt, int visible )
{
   UNUSED( gt );
   UNUSED( visible );
}

/* The base driver draws no graphics */
static int gt_base_gfPrimitive( GT_BASE *gt, int type, int top, int left, int bottom, int right, int color )
{
   UNUSED( gt );
   UNUSED( type );
   UNUSED( top );
   UNUSED( left );
   UNUSED( bottom );
   UNUSED( right );
   UNUSED( color );

   return 0;
}

/* The base driver draws no text in graphics */
static void gt_base_gfText( GT_BASE *gt, int top, int left, const char *text, int color, int size, int width )
{
   UNUSED( gt );
   UNUSED( top );
   UNUSED( left );
   UNUSED( text );
   UNUSED( color );
   UNUSED( size );
   UNUSED( width );
}

/* The base driver has only the 16 colors of the palette */
static int gt_base_TrueColor( GT_BASE *gt )
{
   UNUSED( gt );

   return 0;
}

/* Put a character in a palette color, a 24-bit color of the cell is cleared */
static int gt_base_PutChar( GT_BASE *gt, int row, int col, int color, uint8_t attr, uint16_t character )
{
   GT_CELL *cell;
   int same;

   if( row < 0 || row >= gt->rows || col < 0 || col >= gt->cols )
      return 0;

   cell = &gt->screenBuffer[( size_t )row * gt->cols + col];
   gt->screenActive = 1;
   gt->dirtyLines[row] = 1;

   same = cell->character == character && cell->color == color && cell->attr == attr;
   if( !same || cell->foreground != GT_RGB_DEFAULT || cell->background != GT_RGB_DEFAULT )
   {
      cell->character = character;
      cell->color = ( uint8_t )color;
      cell->attr = attr;
      cell->foreground = GT_RGB_DEFAULT;
      cell->background = GT_RGB_DEFAULT;
   }

   return 1;
}

/* Put a character in 24-bit colors */
static int gtPutCharExt( GT_BASE *gt, int row, int col, uint8_t attr, uint16_t character,
                           uint32_t foreground, uint32_t background )
{
   GT_CELL *cell;

   if( row < 0 || row >= gt->rows || col < 0 || col >= gt->cols )
      return 0;

   cell = &gt->screenBuffer[( size_t )row * gt->cols + col];
   gt->screenActive = 1;
   gt->dirtyLines[row] = 1;
   cell->character = character;
   cell->color = ( uint8_t )gt->colors[gt->colorIndex];
   cell->attr = attr;
   cell->foreground = foreground;
   cell->background = background;

   return 1;
}

/* Put a character in the current color: SetColorExt() when it is set, else SetColor() */
static int gtPutCurrent( GT_BASE *gt, int row, int col, uint8_t attr, uint16_t character )
{
   if( gt->foreground != GT_RGB_DEFAULT )
      return gtPutCharExt( gt, row, col, attr, character, gt->foreground, gt->background );

   return gt->funcs->PutChar( gt, row, col, gt->colors[gt->colorIndex], attr, character );
}

/* Scroll an area by rows and cols, the cells that come in get the character and the color */
static void gt_base_Scroll( GT_BASE *gt, int top, int left, int bottom, int right, int color, uint16_t character,
                        int rows, int cols )
{
   int row, col, first, last, step, sourceRow, sourceCol;
   int inside;
   GT_CELL cell;

   top = IIF( top < 0, 0, top );
   left = IIF( left < 0, 0, left );
   bottom = IIF( bottom >= gt->rows, gt->rows - 1, bottom );
   right = IIF( right >= gt->cols, gt->cols - 1, right );
   if( top > bottom || left > right )
      return;

   first = IIF( rows < 0, bottom, top );
   last = IIF( rows < 0, top - 1, bottom + 1 );
   step = IIF( rows < 0, -1, 1 );
   for( row = first; row != last; row += step )
   {
      col = IIF( cols < 0, right, left );
      while( col >= left && col <= right )
      {
         sourceRow = row + rows;
         sourceCol = col + cols;
         cell.character = character;
         cell.color = ( uint8_t )color;
         cell.attr = 0;
         cell.foreground = gt->foreground;
         cell.background = gt->background;

         inside = sourceRow >= top && sourceRow <= bottom && sourceCol >= left && sourceCol <= right;
         if( ( rows || cols ) && inside )
            cell = gt->screenBuffer[( size_t )sourceRow * gt->cols + sourceCol];

         gt->screenBuffer[( size_t )row * gt->cols + col] = cell;
         gt->screenActive = 1;
         gt->dirtyLines[row] = 1;
         col += IIF( cols < 0, -1, 1 );
      }
   }
}

/* The next character of a UTF-8 text as a screen cell, a character above U+FFFF becomes U+FFFD */
static uint16_t gtNextCharacter( const GT_BASE *gt, const unsigned char *text, size_t length, size_t *offset )
{
   uint32_t codepoint;

   UNUSED( gt );
   utf8Decode( ( const char * )text, length, offset, &codepoint );

   return ( uint16_t )IIF( codepoint <= 0xFFFF, codepoint, 0xFFFD );
}

/* A box of frame characters 0 to 7, frame[8] fills the inside when it is not 0 */
static int gt_base_Box( GT_BASE *gt, int top, int left, int bottom, int right, const uint16_t *frame,
                    uint32_t foreground, uint32_t background )
{
   int row, col, swap, maxRow, maxCol, index, cursorRow, cursorCol;

   if( top > bottom )
   {
      swap = top;
      top = bottom;
      bottom = swap;
   }

   if( left > right )
   {
      swap = left;
      left = right;
      right = swap;
   }

   /* the cursor goes inside the box, also when the corners were given in the other order */
   cursorRow = IIF( top < 0, 0, top + 1 );
   cursorCol = IIF( left < 0, 0, left + 1 );

   maxRow = IIF( bottom < gt->rows, bottom, gt->rows - 1 );
   maxCol = IIF( right < gt->cols, right, gt->cols - 1 );
   /* a box partly above or left of the screen is cut, the loops start on the screen */
   for( row = MAX( top, 0 ); row <= maxRow; ++row )
   {
      for( col = MAX( left, 0 ); col <= maxCol; ++col )
      {
         /* A box of one row or one column is a line */
         if( top == bottom )
            index = 1;
         else if( left == right )
            index = 3;
         else
            index = gtFrameIndex( row, col, top, left, bottom, right );

         if( index == 8 && !frame[8] )
            continue;

         if( foreground == GT_RGB_DEFAULT )
            gtPutCurrent( gt, row, col, 1, frame[index] );
         else
            gtPutCharExt( gt, row, col, 1, frame[index], foreground, background );
      }
   }

   gt->funcs->SetPos( gt, cursorRow, cursorCol );
   gt->funcs->Flush( gt );

   return gt->outputError;
}

/* Scroll the whole screen up by one line in the current color */
static void gtScrollUp( GT_BASE *gt )
{
   gt->funcs->Scroll( gt, 0, 0, gt->rows - 1, gt->cols - 1, gt->colors[gt->colorIndex], ' ', 1, 0 );
}

/* Console output at the cursor: CR, LF, backspace, bell and tab work, the screen scrolls at the bottom */
static void gt_base_WriteCon( GT_BASE *gt, const char *text, size_t length )
{
   size_t i;
   int row = gt->row;
   int col = gt->col;
   int repeat;
   uint16_t ch;

   if( row < 0 )
      row = 0;
   else if( row >= gt->rows )
      row = gt->rows - 1;

   if( col < 0 )
      col = 0;
   else if( col >= gt->cols )
      col = gt->cols - 1;

   for( i = 0; i < length; )
   {
      ch = gtNextCharacter( gt, ( const unsigned char * )text, length, &i );
      repeat = 1;
      if( ch == '\r' )
         col = 0;
      else if( ch == '\n' )
      {
         col = 0;
         ++row;
      }
      else if( ch == '\b' )
      {
         if( col > 0 )
            --col;
         else if( row > 0 )
         {
            --row;
            col = gt->cols - 1;
         }

         gtPutCurrent( gt, row, col, 0, ' ' );
      }
      else if( ch == 7 )
         gt->funcs->Bell( gt );
      else
      {
         if( ch == '\t' )
         {
            repeat = 8 - col % 8;
            ch = ' ';
         }

         while( repeat-- )
         {
            gtPutCurrent( gt, row, col, 0, ch );
            if( ++col >= gt->cols )
            {
               col = 0;
               ++row;
            }

            if( row >= gt->rows )
            {
               gtScrollUp( gt );
               row = gt->rows - 1;
            }
         }
      }

      if( row >= gt->rows )
      {
         gtScrollUp( gt );
         row = gt->rows - 1;
      }
   }

   gt->funcs->SetPos( gt, row, col );
}

/* Add a key at the end of the keyboard buffer, a full buffer drops its last key */
static void gt_base_InkeyPut( GT_BASE *gt, int key )
{
   size_t position;

   if( !key )
      return;

   position = ( gt->inkeyHead + gt->inkeyCount ) % DEFAULT_INKEY_BUFSIZE;
   if( gt->inkeyCount == DEFAULT_INKEY_BUFSIZE )
      position = ( position + DEFAULT_INKEY_BUFSIZE - 1 ) % DEFAULT_INKEY_BUFSIZE;
   else
      ++gt->inkeyCount;

   gt->inkeyBuffer[position] = key;
}

/* Put a key in front of the keyboard buffer */
static void gt_base_InkeyIns( GT_BASE *gt, int key )
{
   if( !key )
      return;

   gt->inkeyHead = ( gt->inkeyHead + DEFAULT_INKEY_BUFSIZE - 1 ) % DEFAULT_INKEY_BUFSIZE;
   gt->inkeyBuffer[gt->inkeyHead] = key;
   if( gt->inkeyCount < DEFAULT_INKEY_BUFSIZE )
      ++gt->inkeyCount;
}

/* ---------------------------------------------------------------------------------------------
   Key codes: extended keys to the key codes of inkey.ch
   --------------------------------------------------------------------------------------------- */

/* Alt + a printable character */
static int inkeyAltCharacter( int key )
{
   int upper = IIF( key >= 'a' && key <= 'z', key - ( 'a' - 'A' ), key );

   if( upper >= 'A' && upper <= 'Z' )
      return inkeyAltLetter[upper - 'A'];

   if( key >= '1' && key <= '9' )
      return K_ALT_1 + key - '1';

   if( key == '0' )
      return K_ALT_0;

   switch( key )
   {
   case '-':
   case '_':
      return K_ALT_MINUS;

   case '=':
      return K_ALT_EQUALS;

   case '[':
   case '{':
      return K_ALT_OSB;

   case ']':
   case '}':
      return K_ALT_CSB;

   case '\\':
   case '|':
      return K_ALT_BACKSLASH;

   case ';':
      return K_ALT_SC;

   case '\'':
      return K_ALT_QUOTE;

   case ',':
      return K_ALT_COMMA;

   case '.':
      return K_ALT_PERIOD;

   case '/':
      return K_ALT_SLASH;

   case '`':
   case '~':
      return K_ALT_BACKQUOTE;

   default:
      return 0;
   }
}

/* Ctrl + a printable character */
static int inkeyCtrlCharacter( int key )
{
   int upper = IIF( key >= 'a' && key <= 'z', key - ( 'a' - 'A' ), key );

   if( upper >= 'A' && upper <= 'Z' )
      return upper - 'A' + K_CTRL_A;

   switch( key )
   {
   case '\'':
      return K_CTRL_G;

   case '-':
   case '_':
      return K_CTRL_PGUP;

   case '/':
      return K_CTRL_BS;

   case '?':
      return K_CTRL_QUESTION;

   case '2':
   case '@':
      return 259;

   case '3':
   case '[':
   case '{':
      return K_ESC;

   case '4':
   case '\\':
   case '|':
      return 28;

   case '5':
   case ']':
   case '}':
      return 29;

   case '6':
   case '^':
      return 30;

   case '7':
      return 31;

   case '8':
   case 127:
      return K_CTRL_BS;

   case '`':
   case '~':
      return K_ALT_BACKQUOTE;

   default:
      return 0;
   }
}

/* Alt or Ctrl + a key of the keypad, 0 for another key */
static int inkeyKeypad( int key, int flags )
{
   static const int ctrlDigit[10] = {
      K_CTRL_INS, K_CTRL_END, K_CTRL_DOWN, K_CTRL_PGDN, K_CTRL_LEFT,
      KP_CTRL_5, K_CTRL_RIGHT, K_CTRL_HOME, K_CTRL_UP, K_CTRL_PGUP
   };

   if( !( flags & KF_KEYPAD ) || !( flags & ( KF_ALT | KF_CTRL ) ) )
      return 0;

   if( key == KX_ENTER && ( flags & KF_ALT ) )
      return KP_ALT_ENTER;

   if( key == '+' )
      return IIF( flags & KF_ALT, KP_ALT_PLUS, KP_CTRL_PLUS );

   if( key == '-' )
      return IIF( flags & KF_ALT, KP_ALT_MINUS, KP_CTRL_MINUS );

   if( key == '*' )
      return IIF( flags & KF_ALT, KP_ALT_ASTERISK, KP_CTRL_ASTERISK );

   if( key == '/' )
      return IIF( flags & KF_ALT, KP_ALT_SLASH, KP_CTRL_SLASH );

   if( ( key == '.' || key == ',' ) && ( flags & KF_CTRL ) )
      return K_CTRL_DEL;

   if( key >= '0' && key <= '9' && ( flags & KF_CTRL ) )
      return ctrlDigit[key - '0'];

   return 0;
}

/* Alt or Ctrl + a character from 32 to 127, 0 when the character has no such key */
static int inkeyModified( int value, int flags )
{
   int translated = 0;

   if( value < 32 || value > 127 )
      return 0;

   if( flags & KF_ALT )
      translated = inkeyAltCharacter( value );

   if( translated == 0 && ( flags & KF_CTRL ) )
      translated = inkeyCtrlCharacter( value );

   return translated;
}

/* The key code of an extended key */
int inkeyKeyStd( int key )
{
   int flags, value, translated;

   if( !INKEY_ISEXT( key ) )
      return key;

   if( INKEY_ISMOUSEPOS( key ) )
      return K_MOUSEMOVE;

   if( INKEY_ISMOUSEKEY( key ) || INKEY_ISEVENT( key ) )
      return INKEY_VALUE( key );

   flags = INKEY_FLAGS( key );
   value = INKEY_VALUE( key );
   if( INKEY_ISKEY( key ) )
   {
      translated = inkeyKeypad( value, flags );
      if( translated )
         return translated;

      if( value > 0 && value <= ( int )( sizeof( inkeySpecial ) / sizeof( inkeySpecial[0] ) ) )
      {
         const INKEY_TRANSLATION *entry = &inkeySpecial[value - 1];

         if( ( flags & KF_ALT ) && entry->alt )
            return entry->alt;

         if( ( flags & KF_CTRL ) && entry->ctrl )
            return entry->ctrl;

         if( ( flags & KF_SHIFT ) && entry->shift )
            return entry->shift;

         return entry->plain;
      }

      translated = inkeyModified( value, flags );

      return IIF( translated, translated, value );
   }

   if( INKEY_ISCHAR( key ) || INKEY_ISUNICODE( key ) )
   {
      translated = inkeyModified( value, flags );
      if( translated )
         return translated;

      return IIF( value < 128, value, key );
   }

   return value;
}

/* The event kind of a key */
static int gtInkeyEvent( int key )
{
   int value = IIF( INKEY_ISEXT( key ), INKEY_VALUE( key ), key );

   if( INKEY_ISMOUSEPOS( key ) )
      return INKEY_MOVE;

   if( INKEY_ISEXT( key ) && !INKEY_ISMOUSEKEY( key ) && !INKEY_ISEVENT( key ) )
      return INKEY_KEYBOARD;

   switch( value )
   {
   case K_MOUSEMOVE:
   case K_NCMOUSEMOVE:
      return INKEY_MOVE;

   case K_LBUTTONDOWN:
   case K_LDBLCLK:
      return INKEY_LDOWN;

   case K_LBUTTONUP:
      return INKEY_LUP;

   case K_RBUTTONDOWN:
   case K_RDBLCLK:
      return INKEY_RDOWN;

   case K_RBUTTONUP:
      return INKEY_RUP;

   case K_MBUTTONDOWN:
   case K_MBUTTONUP:
   case K_MDBLCLK:
      return INKEY_MMIDDLE;

   case K_MWFORWARD:
   case K_MWBACKWARD:
   case K_MWLEFT:
   case K_MWRIGHT:
      return INKEY_MWHEEL;

   case K_RESIZE:
   case K_CLOSE:
   case K_GOTFOCUS:
   case K_LOSTFOCUS:
   case K_CONNECT:
   case K_DISCONNECT:
   case K_TERMINATE:
   case K_MENU:
      return INKEY_GTEVENT;

   default:
      return INKEY_KEYBOARD;
   }
}

/* The key when the event mask lets it through, as a key without INKEY_EXT, 0 otherwise */
static int gtInkeyFilter( int key, int mask )
{
   if( !( mask & gtInkeyEvent( key ) ) )
      return 0;

   return IIF( INKEY_ISEXT( key ) && !( mask & INKEY_EXT ), inkeyKeyStd( key ), key );
}

/* ---------------------------------------------------------------------------------------------
   Keyboard buffer
   --------------------------------------------------------------------------------------------- */

/* The presses of the left and the right button read from the driver since the last
   mouseTakeClicks(), for MState() */
static int mouseClicks[ 2 ];

/* Read a key from the driver into the buffer */
static void gt_base_InkeyPoll( GT_BASE *gt )
{
   int key = gt->funcs->ReadKey( gt, INKEY_ALLEVENTS | INKEY_EXT );
   int standard = IIF( key, inkeyKeyStd( key ), 0 );

   /* an error of a block that ran inside the driver */
   callbackRaisePending();

   if( key == K_RESIZE )
      gt->funcs->Flush( gt );

   /* SET CANCEL ON: Alt+C ends the program */
   if( setCancel && standard == K_ALT_C )
      quitRaise();

   if( standard == K_LBUTTONDOWN || standard == K_LDBLCLK )
      ++mouseClicks[ 0 ];
   else if( standard == K_RBUTTONDOWN || standard == K_RDBLCLK )
      ++mouseClicks[ 1 ];

   /* an arrow key that moved a window with Scroll Lock on does not reach the program */
   if( key && !ctMoveKey( key ) )
      gt->funcs->InkeyPut( gt, key );
}

/* Drop the first key: of the text of KEYBOARD, else of the buffer */
static void gtInkeyPop( GT_BASE *gt )
{
   if( gt->inkeyText )
   {
      if( ++gt->inkeyTextPos == gt->inkeyTextLength )
      {
         xfree( gt->inkeyText );
         gt->inkeyText = NULL;
         gt->inkeyTextLength = 0;
         gt->inkeyTextPos = 0;
      }
   }
   else
   {
      gt->inkeyHead = ( gt->inkeyHead + 1 ) % DEFAULT_INKEY_BUFSIZE;
      --gt->inkeyCount;
   }
}

/* The number of characters of the text of KEYBOARD that still wait */
static size_t gtInkeyTextWaiting( GT_BASE *gt )
{
   return IIF( gt->inkeyText, gt->inkeyTextLength - gt->inkeyTextPos, 0 );
}

/* A waiting key, index 0 is the first: the text of KEYBOARD comes before the buffer. 0 when the mask stops it */
static int gtInkeyAt( GT_BASE *gt, size_t index, int mask )
{
   size_t textCount = gtInkeyTextWaiting( gt );
   int key;

   if( index < textCount )
   {
      key = ( int )gt->inkeyText[gt->inkeyTextPos + index];
      if( key >= 128 )
         key = INKEY_NEW_UNICODE( key );
   }
   else
      key = gt->inkeyBuffer[( gt->inkeyHead + index - textCount ) % DEFAULT_INKEY_BUFSIZE];

   return gtInkeyFilter( key, mask );
}

/* Take the first key that the mask lets through, the keys before it are dropped, 0 when there is none */
static int gtInkeyTake( GT_BASE *gt, int mask )
{
   int key = 0;

   while( !key && gtInkeyTextWaiting( gt ) + gt->inkeyCount > 0 )
   {
      key = gtInkeyAt( gt, 0, mask );
      gtInkeyPop( gt );
   }

   return key;
}

/* NextKey(): the first key that the mask lets through, every key stays in the buffer */
static int gt_base_InkeyNext( GT_BASE *gt, int mask )
{
   size_t count, i;
   int key = 0;

   gt->funcs->InkeyPoll( gt );

   count = gtInkeyTextWaiting( gt ) + gt->inkeyCount;
   for( i = 0; i < count && !key; ++i )
      key = gtInkeyAt( gt, i, mask );

   return key;
}

/* LastKey() */
static int gt_base_InkeyLast( GT_BASE *gt, int mask )
{
   gt->funcs->InkeyPoll( gt );

   return gtInkeyFilter( gt->inkeyLast, mask );
}

/* Set LastKey(), returns the previous key */
static int gt_base_InkeySetLast( GT_BASE *gt, int key )
{
   int previous = gt->inkeyLast;

   gt->inkeyLast = key;

   return previous;
}

/* CLEAR TYPEAHEAD: the buffer and the text of KEYBOARD are emptied */
static void gt_base_InkeyReset( GT_BASE *gt )
{
   gt->inkeyHead = 0;
   gt->inkeyCount = 0;
   if( gt->inkeyText )
   {
      xfree( gt->inkeyText );
      gt->inkeyText = NULL;
   }

   gt->inkeyTextLength = 0;
   gt->inkeyTextPos = 0;
}

/* The characters of a UTF-8 text after the waiting ones (from pending, count of them) in a new buffer
   with eol a line end is Enter. *total gets the length, NULL when there is nothing. */
static uint32_t *gtInkeyText( const uint32_t *pending, size_t waiting, const char *text, size_t length, int eol,
                              size_t *total )
{
   uint32_t *buffer;
   uint32_t previous = 0;
   uint32_t character;
   size_t offset = 0;
   size_t count = waiting;

   *total = 0;
   if( !text )
      length = 0;

   if( length > SIZE_MAX / sizeof( uint32_t ) - waiting || waiting + length == 0 )
      return NULL;

   buffer = ( uint32_t * )xgrabArray( waiting + length, sizeof( uint32_t ) );
   if( waiting )
      memcpy( buffer, pending, waiting * sizeof( uint32_t ) );

   while( offset < length )
   {
      /* a wrong byte is skipped as U+FFFD and the rest of the text still comes */
      utf8Decode( text, length, &offset, &character );

      if( eol && character == '\n' )
      {
         /* CR LF is one Enter */
         if( previous == '\r' )
         {
            previous = 0;
            continue;
         }

         character = '\r';
      }

      buffer[count++] = character;
      previous = character;
   }

   if( count == 0 )
   {
      xfree( buffer );
      return NULL;
   }

   *total = count;

   return buffer;
}

/* The text of the keyboard is now buffer, of length characters */
static void gtInkeyTextSet( GT_BASE *gt, uint32_t *buffer, size_t length )
{
   if( gt->inkeyText )
      xfree( gt->inkeyText );

   gt->inkeyText = buffer;
   gt->inkeyTextLength = length;
   gt->inkeyTextPos = 0;
}

/* KEYBOARD: the characters of a UTF-8 text come as keys in place of the text still waiting, with eol
   a line end is Enter */
static void gt_base_InkeySetText( GT_BASE *gt, const char *text, size_t length, int eol )
{
   size_t    total;
   uint32_t *buffer = gtInkeyText( NULL, 0, text, length, eol, &total );

   gtInkeyTextSet( gt, buffer, total );
}

/* Paste: the characters of a UTF-8 text come as keys after the text still waiting, so a second paste
   does not replace the first, with eol a line end is Enter */
static void gt_base_InkeyAddText( GT_BASE *gt, const char *text, size_t length, int eol )
{
   size_t    waiting = IIF( gt->inkeyText, gt->inkeyTextLength - gt->inkeyTextPos, 0 );
   size_t    total;
   uint32_t *buffer;

   if( !text || !length )
      return;

   buffer = gtInkeyText( IIF( waiting, gt->inkeyText + gt->inkeyTextPos, NULL ), waiting, text, length, eol, &total );
   if( buffer )
      gtInkeyTextSet( gt, buffer, total );
}

/* Seconds of a monotonic clock, -1 when there is none */
static double gtInkeyTime( void )
{
#if OS_WINDOWS
   return ( double )GetTickCount64() / 1000.0;
#else
   struct timespec now;

   if( clock_gettime( CLOCK_MONOTONIC, &now ) != 0 )
      return -1.0;

   return ( double )now.tv_sec + ( double )now.tv_nsec / 1000000000.0;
#endif
}

/* Wait less than a second */
static void gtInkeySleep( double seconds )
{
#if OS_WINDOWS
   DWORD milliseconds = ( DWORD )( seconds * 1000.0 );

   Sleep( IIF( milliseconds > 0, milliseconds, 1 ) );
#else
   struct timespec pause;

   pause.tv_sec = 0;
   pause.tv_nsec = ( long )( seconds * 1000000000.0 );
   nanosleep( &pause, NULL );
#endif
}

/* The block ended, also with an error: the next key goes to it again */
static void gtInkeyBlockEnd( int **active )
{
   **active = 0;
}

/* Call the block of GT_INKEYREAD (with 0) or GT_INKEYFILTER (with the key), its result is the key */
static int gtInkeyBlock( ITEM *code, int *active, int key, int filter )
{
   int *guard __attribute__( ( cleanup( gtInkeyBlockEnd ) ) ) = active;

   *guard = 1;

   return gtBlockKey( code, IIF( filter, key, 0 ), filter );
}

/* Inkey(): the next key, waiting with wait (seconds 0 waits for ever, a negative time does not wait) */
static int gt_base_InkeyGet( GT_BASE *gt, int wait, double seconds, int mask )
{
   int timed;
   int key;
   double started = 0.0;
   double now, remaining, pause;

   if( wait && !isfinite( seconds ) )
      return 0;

   if( wait && seconds < 0 )
      wait = 0;

   timed = wait && seconds > 0;

   gt->funcs->Flush( gt );
   if( gt->inkeyReadBlock && !gt->inkeyReadActive )
   {
      key = gtInkeyBlock( gt->inkeyReadBlock, &gt->inkeyReadActive, 0, 0 );
      if( gt != ctScreen( currentGt ) )
         return 0;

      key = gtInkeyFilter( key, mask );
      if( key )
      {
         gt->inkeyLast = key;
         return key;
      }
   }

   if( timed )
   {
      started = gtInkeyTime();
      if( started < 0 )
         return 0;
   }

   for( ;; )
   {
      gt->funcs->InkeyPoll( gt );
      key = gtInkeyTake( gt, mask );
      if( key )
      {
         gt->inkeyLast = key;
         if( gt->inkeyFilterBlock && !gt->inkeyFilterActive )
         {
            key = gtInkeyBlock( gt->inkeyFilterBlock, &gt->inkeyFilterActive, key, 1 );
            if( gt != ctScreen( currentGt ) )
               return 0;

            gt->inkeyLast = key;
         }

         if( key )
            return key;
      }

      if( !wait )
         return 0;

      pause = 0.005;
      if( timed )
      {
         now = gtInkeyTime();
         if( now < 0 )
            return 0;

         remaining = seconds - ( now - started );
         if( remaining <= 0 )
            return 0;

         pause = IIF( remaining < pause, remaining, pause );
      }

      gtInkeySleep( pause );
   }
}

/* Are two driver names equal, ignoring case? */
static int gtNameEqual( const char *left, const char *right )
{
   while( *left && toupper( ( unsigned char )*left ) == toupper( ( unsigned char )*right ) )
   {
      ++left;
      ++right;
   }

   return *left == *right;
}

/* --------------------------------------------------------------------------------------------
   General Terminal
   -------------------------------------------------------------------------------------------- */

/* Register a driver, 0 when the name is taken or the table is full */
int gtRegister( const GT_INIT *init )
{
   int i;

   for( i = 0; i < gtCount; ++i )
   {
      if( gtNameEqual( gtRegistry[i]->id, init->id ) )
         return 0;
   }

   if( gtCount == ( int )( sizeof( gtRegistry ) / sizeof( gtRegistry[0] ) ) )
      return 0;

   if( init->driverId )
      *init->driverId = gtCount;

   gtRegistry[gtCount++] = init;

   return 1;
}

/* A screen with the functions of a driver over the base driver, or a driver added to a screen */
GT_BASE *gtLoad( const char *gtName, GT_BASE *gt, GT_FUNCS *superTable )
{
   GT_FUNCS core = {
      .Init = gt_base_Init,
      .Exit = gt_base_Exit,
      .Resize = gt_base_Resize,
      .SetMode = gt_base_SetMode,
      .GetSize = gt_base_GetSize,
      .SemiCold = gt_base_SemiCold,
      .ExposeArea = gt_base_ExposeArea,
      .Redraw = gt_base_Redraw,
      .RedrawDiff = gt_base_RedrawDiff,
      .Refresh = gt_base_Refresh,
      .Flush = gt_base_Flush,
      .SetPos = gt_base_SetPos,
      .SetCursorStyle = gt_base_SetCursorStyle,
      .GetScrCursor = gt_base_GetScrCursor,
      .GetScrChar = gt_base_GetScrChar,
      .DispBegin = gt_base_DispBegin,
      .DispEnd = gt_base_DispEnd,
      .DispCount = gt_base_DispCount,
      .PutChar = gt_base_PutChar,
      .WriteCon = gt_base_WriteCon,
      .Scroll = gt_base_Scroll,
      .Version = gt_base_Version,
      .Suspend = gt_base_Suspend,
      .Resume = gt_base_Resume,
      .Bell = gt_base_Bell,
      .Info = gt_base_Info,
      .Alert = gt_base_Alert,
      .SetFlag = gt_base_SetFlag,
      .ReadKey = gt_base_ReadKey,
      .InkeyGet = gt_base_InkeyGet,
      .InkeyPut = gt_base_InkeyPut,
      .InkeyIns = gt_base_InkeyIns,
      .InkeyLast = gt_base_InkeyLast,
      .InkeyNext = gt_base_InkeyNext,
      .InkeyPoll = gt_base_InkeyPoll,
      .InkeyReset = gt_base_InkeyReset,
      .InkeySetText = gt_base_InkeySetText,
      .InkeyAddText = gt_base_InkeyAddText,
      .InkeySetLast = gt_base_InkeySetLast,
      .MouseIsPresent = gt_base_mouse_IsPresent,
      .MouseGetPos = gt_base_mouse_GetPos,
      .MouseSetPos = gt_base_mouse_SetPos,
      .MouseGetDoubleClickSpeed = gt_base_mouse_GetDoubleClickSpeed,
      .MouseCountButton = gt_base_mouse_CountButton,
      .MouseButtonState = gt_base_mouse_ButtonState,
      .MouseSetCursor = gt_base_mouse_SetCursor,
      .GfxPrimitive = gt_base_gfPrimitive,
      .GfxText = gt_base_gfText,
      .TrueColor = gt_base_TrueColor
   };
   GT_FUNCS previous;
   const GT_INIT *driver;
   int i;
   int isNew;

   if( !gtName )
      return NULL;

   for( i = 0; i < gtCount; ++i )
   {
      if( gtNameEqual( gtRegistry[i]->id, gtName ) )
         break;
   }

   if( i == gtCount )
      return NULL;

   driver = gtRegistry[i];
   isNew = gt == NULL;
   if( !isNew && ( gt->drivers & ( 1u << i ) ) )
      return NULL;

   if( isNew )
   {
      gt = ( GT_BASE * )xgrabz( sizeof( GT_BASE ) );
      gt->references = 1;
      gt->mouseDoubleClickSpeed = 500;
      gt->funcs = ( GT_FUNCS * )xgrab( sizeof( GT_FUNCS ) );
      *gt->funcs = core;
   }

   previous = *gt->funcs;
   if( !superTable )
      superTable = driver->superFuncs;

   if( superTable )
      *superTable = previous;

   if( driver->init( gt->funcs ) )
   {
      gt->drivers |= 1u << i;
      return gt;
   }

   *gt->funcs = previous;
   if( isNew )
      gt_base_Exit( gt );

   return NULL;
}

/* A new screen of a driver */
static void *gtCreate( const char *gtName, int inputHandle, int outputHandle, int errorHandle )
{
   GT_BASE *gt = gtLoad( gtName, NULL, NULL );

   if( gt )
      gt->funcs->Init( gt, inputHandle, outputHandle, errorHandle );

   return gt;
}

/* Make a screen current, returns the previous one */
void *gtSwap( void *handle )
{
   GT_BASE *previous = currentGt;

   currentGt = ( GT_BASE * )handle;

   return previous;
}

/* Hold a screen, the current one for NULL */
static void *gtAlloc( void *handle )
{
   GT_BASE *gt = IIF( handle, ( GT_BASE * )handle, currentGt );

   if( gt )
      ++gt->references;

   return gt;
}

/* Release a screen, the current one for NULL, the last release ends it */
void gtRelease( void *handle )
{
   GT_BASE *gt = IIF( handle, ( GT_BASE * )handle, currentGt );

   if( gt && --gt->references == 0 )
   {
      if( gt == currentGt )
         currentGt = NULL;

      gt->dispCount = 0;
      gt->funcs->Flush( gt );
      gt->funcs->Exit( gt );
   }
}

/* Start the screen of the driver named in XDEV_GT, without a name of the first registered driver,
   a program without a driver has no screen. 1 when the screen cannot start */
int gtInit( int inputHandle, int outputHandle, int errorHandle )
{
   const char *name;

   if( currentGt )
      return 0;

   name = getenv( "XDEV_GT" );
   if( !name || !*name )
   {
      if( gtCount == 0 )
         return 0;

      name = gtRegistry[0]->id;
   }

   currentGt = ( GT_BASE * )gtCreate( name, inputHandle, outputHandle, errorHandle );
   if( !currentGt )
      fprintf( stderr, "cannot load GT %s\n", name );

   return IIF( currentGt, 0, 1 );
}

/* The current GT, while CT windows are open it is the GT of the current window */
GT_BASE *gtCurrent( void )
{
   return currentGt;
}

/* End the screen */
int gtExit( void )
{
   ctExit();
   for( GtHeld *held = gtHeldList; held; held = held->next )
   {
      if( held->gt )
      {
         gtRelease( held->gt );
         held->gt = NULL;
      }
   }

   gtRelease( NULL );
   currentGt = NULL;

   return 0;
}

/* Inkey() */
int inkey( int wait, double seconds, int eventMask )
{
   GtHeld held __attribute__( ( cleanup( gtReleaseHeld ) ) ) = { ( GT_BASE * )gtAlloc( NULL ), gtHeldList };

   gtHeldList = &held;

   return IIF( held.gt, held.gt->funcs->InkeyGet( held.gt, wait, seconds, eventMask ), 0 );
}

/* Add a key at the end of the keyboard buffer */
void inkeyPut( int key )
{
   if( currentGt )
      currentGt->funcs->InkeyPut( currentGt, key );
}

/* Put a key in front of the keyboard buffer */
void inkeyIns( int key )
{
   if( currentGt )
      currentGt->funcs->InkeyIns( currentGt, key );
}

/* LastKey() */
int inkeyLast( int eventMask )
{
   if( !currentGt )
      return inkeyLastNoGt;

   return currentGt->funcs->InkeyLast( currentGt, eventMask );
}

/* NextKey() */
int inkeyNext( int eventMask )
{
   if( !currentGt )
      return 0;

   return currentGt->funcs->InkeyNext( currentGt, eventMask );
}

/* Read a key from the driver into the buffer */
void inkeyPoll( void )
{
   if( currentGt )
      currentGt->funcs->InkeyPoll( currentGt );
}

/* CLEAR TYPEAHEAD */
void inkeyReset( void )
{
   if( currentGt )
      currentGt->funcs->InkeyReset( currentGt );
}

/* KEYBOARD */
void inkeySetText( const char *text, size_t length, int eol )
{
   if( currentGt )
      currentGt->funcs->InkeySetText( currentGt, text, length, eol );
}

/* Set LastKey(), returns the previous key */
int inkeySetLast( int key )
{
   if( !currentGt )
   {
      int previous = inkeyLastNoGt;

      inkeyLastNoGt = key;
      return previous;
   }

   return currentGt->funcs->InkeySetLast( currentGt, key );
}

/* The 9 frame characters of a UTF-8 box string: missing sides repeat the last character given
   an empty string gives a frame of spaces that clears the inside */
static void gtFrameFromText( uint16_t frame[9], const unsigned char *boxString )
{
   size_t length = IIF( boxString, strlen( ( const char * )boxString ), 0 );
   size_t offset = 0;
   int count = 0;
   uint16_t pad = ' ';

   while( offset < length && count < 9 )
   {
      frame[count] = gtNextCharacter( currentGt, boxString, length, &offset );
      pad = frame[count++];
   }

   if( count == 0 )
      frame[8] = ' ';

   while( count < 8 )
      frame[count++] = pad;
}

/* Draw a box on the screen */
int gtBox( int top, int left, int bottom, int right,
             unsigned char *boxString )
{
   uint16_t frame[9] = { 0 };

   if( !currentGt )
      return 1;

   gtFrameFromText( frame, boxString );

   return gt_base_Box( currentGt, top, left, bottom, right, frame, GT_RGB_DEFAULT, GT_RGB_DEFAULT );
}

/* Draw a double-line box on the screen */
int gtBoxD( int top, int left, int bottom, int right )
{
   static const uint16_t frame[9] = { 0x2554, 0x2550, 0x2557, 0x2551, 0x255D, 0x2550, 0x255A, 0x2551, 0 };

   if( !currentGt )
      return 1;

   return gt_base_Box( currentGt, top, left, bottom, right, frame, GT_RGB_DEFAULT, GT_RGB_DEFAULT );
}

/* Draw a single-line box on the screen */
int gtBoxS( int top, int left, int bottom, int right )
{
   static const uint16_t frame[9] = { 0x250C, 0x2500, 0x2510, 0x2502, 0x2518, 0x2500, 0x2514, 0x2502, 0 };

   if( !currentGt )
      return 1;

   return gt_base_Box( currentGt, top, left, bottom, right, frame, GT_RGB_DEFAULT, GT_RGB_DEFAULT );
}

/* Draw a box in 24-bit colors */
int gtBoxExt( int top, int left, int bottom, int right,
                unsigned char *boxString, uint32_t foreground, uint32_t background )
{
   uint16_t frame[9] = { 0 };

   if( !currentGt || !currentGt->funcs->TrueColor( currentGt ) )
      return 1;

   gtFrameFromText( frame, boxString );

   return gt_base_Box( currentGt, top, left, bottom, right, frame, foreground, background );
}

/* Draw a double-line box in 24-bit colors */
int gtBoxDExt( int top, int left, int bottom, int right,
                 uint32_t foreground, uint32_t background )
{
   static const uint16_t frame[9] = { 0x2554, 0x2550, 0x2557, 0x2551, 0x255D, 0x2550, 0x255A, 0x2551, 0 };

   if( !currentGt || !currentGt->funcs->TrueColor( currentGt ) )
      return 1;

   return gt_base_Box( currentGt, top, left, bottom, right, frame, foreground, background );
}

/* Draw a single-line box in 24-bit colors */
int gtBoxSExt( int top, int left, int bottom, int right,
                 uint32_t foreground, uint32_t background )
{
   static const uint16_t frame[9] = { 0x250C, 0x2500, 0x2510, 0x2502, 0x2518, 0x2500, 0x2514, 0x2502, 0 };

   if( !currentGt || !currentGt->funcs->TrueColor( currentGt ) )
      return 1;

   return gt_base_Box( currentGt, top, left, bottom, right, frame, foreground, background );
}

/* Activate an attribute in the current color setting */
int gtColorSelect( unsigned short colorIndex )
{
   if( !currentGt || colorIndex >= currentGt->colorCount )
      return 1;

   currentGt->colorIndex = colorIndex;

   return 0;
}

/* Begin buffering screen output */
int gtDispBegin( void )
{
   if( !currentGt || currentGt->dispCount == UINT_MAX )
      return 1;

   currentGt->funcs->DispBegin( currentGt );

   return 0;
}

/* Return the number of pending gtDispEnd() requests */
int gtDispCount( void )
{
   return IIF( currentGt, currentGt->funcs->DispCount( currentGt ), 0 );
}

/* Release the display buffer */
int gtDispEnd( void )
{
   if( !currentGt )
      return 1;

   currentGt->funcs->DispEnd( currentGt );

   return currentGt->outputError;
}

/* Is '*' in a color blinking? */
int gtGetBlink( int *blink )
{
   *blink = ctScreen( currentGt )->blink;

   return 0;
}

/* A color attribute as a color pair, e.g. 31 as "W+/B" and 159 as "W+/B*": the "+" after the
   foreground, the "*" (blinking, or a bright background without blinking) after the background
   returns like snprintf() */
int gtColorName( int color, char *buffer, size_t size )
{
   static const char *names[8] = { "N", "B", "G", "BG", "R", "RB", "GR", "W" };

   const char *bright = IIF( color & 8, "+", "" );
   const char *blink = IIF( color & 128, "*", "" );

   return snprintf( buffer, size, "%s%s/%s%s", names[color & 7], bright, names[( color >> 4 ) & 7], blink );
}

/* Get the color attributes setting */
int gtGetColorStr( unsigned char *colorString )
{
   char *text = ( char * )colorString;
   unsigned int i;
   int written;
   size_t remaining = CLRSTR_LEN;

   if( !currentGt )
      return 1;

   for( i = 0; i < currentGt->colorCount; ++i )
   {
      written = IIF( i, snprintf( text, remaining, "," ), 0 );
      if( written >= 0 && ( size_t )written < remaining )
         written += gtColorName( currentGt->colors[i], text + written, remaining - ( size_t )written );

      if( written < 0 || ( size_t )written >= remaining )
      {
         *text = '\0';
         break;
      }

      text += written;
      remaining -= ( size_t )written;
   }

   return 0;
}

/* Get the current cursor shape */
int gtGetCursor( unsigned short *cursorShape )
{
   if( !currentGt )
      return 1;

   *cursorShape = ( unsigned short )currentGt->cursorStyle;

   return 0;
}

/* Get the cursor location */
int gtGetPos( unsigned short *row, unsigned short *col )
{
   if( !currentGt )
      return 1;

   *row = ( unsigned short )currentGt->row;
   *col = ( unsigned short )currentGt->col;

   return 0;
}

/* Determine if current screen display has color capability */
int gtIsColor( void )
{
   return currentGt != NULL;
}

/* Determine the maximum screen column */
unsigned short gtMaxCol( void )
{
   unsigned short rows, cols;

   return IIF( gtScrDim( &rows, &cols ) == 0, cols - 1, 0 );
}

/* Determine the maximum screen row */
unsigned short gtMaxRow( void )
{
   unsigned short rows, cols;

   return IIF( gtScrDim( &rows, &cols ) == 0, rows - 1, 0 );
}

/* Draw the whole real screen again, also while CT windows are open (the current GT
   is then a window, whose Flush() shows the real screen) */
static int gtRedrawAll( void )
{
   GT_BASE *screen;
   size_t   count;

   if( !currentGt )
      return 1;

   screen = ctScreen( currentGt );
   count = ( size_t )screen->rows * screen->cols;
   memset( screen->prevBuffer, 0xFF, count * sizeof( GT_CELL ) );
   memset( screen->dirtyLines, 1, ( size_t )screen->rows );
   screen->cursorDirty = 1;
   currentGt->funcs->Flush( currentGt );

   return screen->outputError;
}

/* Determine the buffer size needed to save a screen region */
int gtRectSize( unsigned short top, unsigned short left, unsigned short bottom, unsigned short right,
                  size_t *bufferSize )
{
   size_t rows, cols;

   *bufferSize = 0;
   if( top > bottom || left > right )
      return 1;

   rows = ( size_t )bottom - top + 1;
   cols = ( size_t )right - left + 1;
   if( rows > SIZE_MAX / GT_SAVED_CELL / cols )
      return 1;

   *bufferSize = rows * cols * GT_SAVED_CELL;

   return 0;
}

/* The color attribute, the frame flag and the character of one screen cell, 0 outside the screen */
int gtGetCell( int row, int col, int *color, uint8_t *attr, uint16_t *character )
{
   if( !currentGt || row < 0 || col < 0 || row >= currentGt->rows || col >= currentGt->cols )
      return 0;

   return currentGt->funcs->GetScrChar( currentGt, row, col, color, attr, character );
}

/* Writes one screen cell, the change shows after gtFlush() */
void gtPutCell( int row, int col, int color, uint8_t attr, uint16_t character )
{
   if( currentGt && row >= 0 && col >= 0 && row < currentGt->rows && col < currentGt->cols )
      currentGt->funcs->PutChar( currentGt, row, col, color, attr, character );
}

/* Show the changes */
void gtFlush( void )
{
   if( currentGt )
      currentGt->funcs->Flush( currentGt );
}

/* Display a saved screen region at a specified location */
int gtRest( unsigned short top, unsigned short left, unsigned short bottom, unsigned short right,
              void *buffer )
{
   if( !currentGt || top > bottom || left > right )
      return 1;

   gtRestBuffer( currentGt, top, left, bottom, right, ( const unsigned char * )buffer, 0 );
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Save a screen region for later display */
int gtSave( unsigned short top, unsigned short left, unsigned short bottom, unsigned short right,
              void *buffer )
{
   if( !currentGt || top > bottom || left > right )
      return 1;

   gtSaveBuffer( currentGt, top, left, bottom, right, ( unsigned char * )buffer );

   return 0;
}

/* gtRest() of a buffer from gtSaveMarked(), it stops after the marked last cell when the region is
   larger than the saved one */
int gtRestMarked( unsigned short top, unsigned short left, unsigned short bottom, unsigned short right,
                  const void *buffer )
{
   if( !currentGt || top > bottom || left > right )
      return 1;

   gtRestBuffer( currentGt, top, left, bottom, right, ( const unsigned char * )buffer, 1 );
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* gtSave() with the last cell marked, for a buffer whose length is not kept */
int gtSaveMarked( unsigned short top, unsigned short left, unsigned short bottom, unsigned short right,
                  void *buffer )
{
   unsigned char *last;

   if( !currentGt || top > bottom || left > right )
      return 1;

   gtSaveBuffer( currentGt, top, left, bottom, right, ( unsigned char * )buffer );
   last = ( unsigned char * )buffer + ( ( size_t )( bottom - top + 1 ) * ( right - left + 1 ) - 1 ) * GT_SAVED_CELL;
   last[3] = ( unsigned char )( last[3] | GT_SAVED_LAST );

   return 0;
}

/* Get the current screen dimensions */
int gtScrDim( unsigned short *height, unsigned short *width )
{
   int rows, cols;

   if( !currentGt )
      return 1;

   currentGt->funcs->GetSize( currentGt, &rows, &cols );
   *height = ( unsigned short )rows;
   *width = ( unsigned short )cols;

   return 0;
}

/* Scroll() with a color (a color string or an attribute) and a fill character (a string or a code) */
int gtScrollEx( unsigned short top, unsigned short left, unsigned short bottom, unsigned short right,
                  int rows, int cols, const ITEM *color, const ITEM *fill )
{
   int attr;
   int given = 1;
   uint16_t ch = ' ';
   uint32_t foreground, background;

   if( !currentGt || top > bottom || left > right )
      return 1;

   foreground = currentGt->foreground;
   background = currentGt->background;
   attr = currentGt->colors[currentGt->colorIndex];
   if( color != NULL && IS_STRING( color ) )
   {
      /* The color string is parsed by SetColor() and the colors are set back */
      int colors[16];
      unsigned int count = currentGt->colorCount;
      unsigned int index = currentGt->colorIndex;
      int result;

      memcpy( colors, currentGt->colors, sizeof( colors ) );
      result = gtSetColorStr( ( unsigned char * )ItemGetCPtr( color ) );

      attr = currentGt->colors[0];
      memcpy( currentGt->colors, colors, sizeof( colors ) );
      currentGt->colorCount = count;
      currentGt->colorIndex = index;
      currentGt->foreground = foreground;
      currentGt->background = background;
      if( result != 0 )
         return result;
   }
   else if( color != NULL && IS_NUMERIC( color ) )
      attr = ItemGetNI( color );
   else
      given = 0;

   if( attr < 0 )
   {
      attr = currentGt->colors[currentGt->colorIndex];
      given = 0;
   }

   if( fill != NULL && IS_STRING( fill ) && ItemGetCLen( fill ) )
   {
      const unsigned char *text = ( const unsigned char * )ItemGetCPtr( fill );
      size_t pos = 0;

      ch = gtNextCharacter( currentGt, text, ItemGetCLen( fill ), &pos );
   }
   else if( fill != NULL && IS_NUMERIC( fill ) && ItemGetND( fill ) >= 0 )
      ch = ( uint16_t )ItemGetNI( fill );

   /* A given color stands for the 24-bit colors in the cells that come in, which stay set afterwards */
   if( given )
   {
      currentGt->foreground = GT_RGB_DEFAULT;
      currentGt->background = GT_RGB_DEFAULT;
   }

   currentGt->funcs->Scroll( currentGt, top, left, bottom, right, attr, ch, rows, cols );
   currentGt->foreground = foreground;
   currentGt->background = background;
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Toggle asterisk (*) interpretation in color strings */
int gtSetBlink( int blink )
{
   GT_BASE *screen;

   if( !currentGt )
      return 1;

   /* the driver draws from the real screen, so with CT windows open it changes too and keeps the
      setting after the last window closes */
   screen = ctScreen( currentGt );
   if( screen->blink != ( blink != 0 ) )
   {
      screen->blink = blink != 0;
      currentGt->blink = screen->blink;
      return gtRedrawAll();
   }

   return 0;
}

/* Convert the first color of a color string, such as "W+/B", to a color attribute, -1 when invalid */
int gtColorToN( const char *colorString )
{
   const unsigned char *text = ( const unsigned char * )colorString;
   int color;

   return IIF( gtColorParse( &text, &color ) < 0, -1, color );
}

/* Change the color attributes setting. With exact the number of colors becomes the number in
   colorString, otherwise it only grows (a color not given keeps the old one) */
static int gtColorStrApply( const unsigned char *colorString, int exact )
{
   const unsigned char *text = colorString;
   int colors[16], color, seen;
   unsigned int count = 0;

   if( !currentGt )
      return 1;

   memcpy( colors, currentGt->colors, sizeof( colors ) );
   if( !text || !*text )
      text = ( const unsigned char * )"W/N,N/W,N/N,N/N,N/W";

   /* A missing color keeps the old one, the enhanced color is also the unselected one */
   for( ;; )
   {
      if( count == 16 )
         return 1;

      seen = gtColorParse( &text, &color );
      if( seen < 0 )
         return 1;

      if( seen )
      {
         colors[count] = color;
         if( count == 1 )
            colors[4] = color;
      }

      ++count;
      if( !*text )
         break;

      ++text;
   }

   memcpy( currentGt->colors, colors, sizeof( colors ) );
   currentGt->colorCount = IIF( exact || count > currentGt->colorCount, count, currentGt->colorCount );
   currentGt->colorIndex = 0;
   currentGt->foreground = GT_RGB_DEFAULT;
   currentGt->background = GT_RGB_DEFAULT;

   return 0;
}

/* Change the color attributes setting */
int gtSetColorStr( unsigned char *colorString )
{
   return gtColorStrApply( colorString, 0 );
}

/* Put back the colors that gtGetColorStr() gave, with their number, so the colors of a call with its
   own color string (DispOut(), DispBox()) do not stay after it */
int gtRestoreColorStr( unsigned char *colorString )
{
   return gtColorStrApply( colorString, 1 );
}

/* SetColorExt(): 24-bit colors for the output */
int gtSetColorRGB( uint32_t foreground, uint32_t background )
{
   if( !currentGt || !currentGt->funcs->TrueColor( currentGt ) )
      return 1;

   currentGt->foreground = foreground;
   currentGt->background = background;

   return 0;
}

/* The 24-bit colors of the output, 1 when they are not set */
int gtGetColorRGB( uint32_t *foreground, uint32_t *background )
{
   if( !currentGt || currentGt->foreground == GT_RGB_DEFAULT )
      return 1;

   *foreground = currentGt->foreground;
   *background = currentGt->background;

   return 0;
}

/* Set the cursor shape */
int gtSetCursor( unsigned short cursorShape )
{
   if( !currentGt || cursorShape > 4 )
      return 1;

   currentGt->funcs->SetCursorStyle( currentGt, cursorShape );
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Change display mode to specified number of rows & columns */
int gtSetMode( unsigned short rows, unsigned short cols )
{
   if( !currentGt || !rows || !cols )
      return 1;

   return IIF( currentGt->funcs->SetMode( currentGt, rows, cols ), 0, 1 );
}

/* Call the GT_RESIZEBLOCK block after the window changed the screen size, also while the user
   drags the window border */
void gtResizeNotify( GT_BASE *gt )
{
   ctScreenResize( gt );
   if( !gt->resizeBlock || gt->resizeActive )
      return;

   gt->resizeActive = 1;
   gtBlockResize( gt->resizeBlock );
   gt->resizeActive = 0;
}

/* Move the cursor to a new position */
int gtSetPos( unsigned short row, unsigned short column )
{
   if( !currentGt )
      return 1;

   currentGt->funcs->SetPos( currentGt, row, column );
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Toggle snow suppression */
int gtSetSnowFlag( int noSnow )
{
   UNUSED( noSnow );

   return 0;
}

/* Write a string to the current screen location */
int gtWrite( unsigned char *text, unsigned short length )
{
   if( !currentGt )
      return 1;

   return gtWriteAt( ( unsigned short )currentGt->row, ( unsigned short )currentGt->col, text, length );
}

/* Write a string at the specified screen location */
int gtWriteAt( unsigned short row, unsigned short column, unsigned char *text, unsigned short length )
{
   size_t i = 0;
   int col = column;
   uint16_t character;

   if( !currentGt )
      return 1;

   while( i < length && col < currentGt->cols )
   {
      character = gtNextCharacter( currentGt, text, length, &i );
      gtPutCurrent( currentGt, row, col++, 0, character );
   }

   currentGt->funcs->SetPos( currentGt, row, IIF( col > currentGt->cols, currentGt->cols, col ) );
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Write a string at the cursor in 24-bit colors */
int gtWriteExt( unsigned char *text, unsigned short length, uint32_t foreground, uint32_t background )
{
   unsigned short row, col;

   if( !currentGt )
      return 1;

   row = ( unsigned short )currentGt->row;
   col = ( unsigned short )currentGt->col;

   return gtWriteAtExt( row, col, text, length, foreground, background, 1 );
}

/* Write a string at a position in 24-bit colors */
int gtWriteAtExt( unsigned short row, unsigned short column, unsigned char *text, unsigned short length,
                    uint32_t foreground, uint32_t background, int setPos )
{
   size_t i = 0;
   int col = column;
   uint16_t character;

   if( !currentGt || !currentGt->funcs->TrueColor( currentGt ) )
      return 1;

   while( i < length && col < currentGt->cols )
   {
      character = gtNextCharacter( currentGt, text, length, &i );
      gtPutCharExt( currentGt, row, col++, 0, character, foreground, background );
   }

   if( setPos )
      currentGt->funcs->SetPos( currentGt, row, IIF( col > currentGt->cols, currentGt->cols, col ) );

   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Perform a console style write to the screen */
int gtWriteCon( const char *text, size_t length )
{
   if( !currentGt )
      return 1;

   currentGt->funcs->WriteCon( currentGt, text, length );
   currentGt->funcs->Flush( currentGt );

   return currentGt->outputError;
}

/* Before the program gives the screen to another program */
int gtSuspend( void )
{
   return IIF( currentGt && currentGt->funcs->Suspend( currentGt ), 0, 1 );
}

/* After another program used the screen */
int gtResume( void )
{
   return IIF( currentGt && currentGt->funcs->Resume( currentGt ), 0, 1 );
}

/* Whether a GT driver is running. This is the availability contract. */
int gtActive( void )
{
   return currentGt != NULL;
}

/* Does the screen show 24-bit colors? */
int gtHasTrueColor( void )
{
   return currentGt && currentGt->funcs->TrueColor( currentGt );
}

/* Does the stream (0 input, 1 output, 2 error) go to the screen? */
int gtIsConsole( int stream )
{
   if( !currentGt )
      return 0;

   if( stream == 1 )
      return currentGt->stdoutConsole;

   if( stream == 2 )
      return currentGt->stderrConsole;

   return stream == 0;
}

/* gtInfo() */
int gtInfo( int type, ITEM *newValue, ITEM *newValue2, ITEM *result )
{
   GT_INFO info = { newValue, newValue2, result };

   return currentGt && currentGt->funcs->Info( currentGt, type, &info );
}

/* Alert(): a delay below 0.01, also a negative one, waits without a limit, so the box is never closed
   before it can be read */
int gtAlert( ITEM *message, ITEM *options, int colorNormal, int colorHigh, double delay )
{
   if( !currentGt )
      return 0;

   if( delay < 0.01 )
      delay = 0.0;

   return currentGt->funcs->Alert( currentGt, message, options, colorNormal, colorHigh, delay );
}

/* A drawing operation GFX_... of the active driver */
int gtGfxPrimitive( int type, int top, int left, int bottom, int right, int color )
{
   if( !currentGt )
      return 0;

   return currentGt->funcs->GfxPrimitive( currentGt, type, top, left, bottom, right, color );
}

/* GWriteAt() */
void gtGfxText( int top, int left, const char *text, int color, int size, int width )
{
   if( currentGt )
      currentGt->funcs->GfxText( currentGt, top, left, text, color, size, width );
}

/* MPresent() */
int mouseIsPresent( void )
{
   return currentGt && currentGt->funcs->MouseIsPresent( currentGt );
}

/* NumButtons() */
int mouseCountButton( void )
{
   return IIF( currentGt, currentGt->funcs->MouseCountButton( currentGt ), 0 );
}

/* MLeftDown() and MRightDown() */
int mouseButtonState( int button )
{
   return currentGt && currentGt->funcs->MouseButtonState( currentGt, button );
}

// A screen region: omitted coordinates are the screen borders, values outside are moved inside
void gtRange( int top, int left, int bottom, int right, unsigned short rect[ 4 ], int ordered )
{
   int value[ 4 ] = { top, left, bottom, right };
   int limit[ 2 ] = { gtMaxRow(), gtMaxCol() };

   for( int i = 0; i < 4; ++i )
   {
      if( value[ i ] == NIL )
         value[ i ] = IIF( i < 2, 0, limit[ i % 2 ] );

      if( value[ i ] < 0 )
         value[ i ] = 0;
      else if( value[ i ] > limit[ i % 2 ] )
         value[ i ] = limit[ i % 2 ];

      rect[ i ] = ( unsigned short )value[ i ];
   }

   for( int i = 0; ordered && i < 2; ++i )
   {
      if( rect[ i ] > rect[ i + 2 ] )
      {
         unsigned short swap = rect[ i ];

         rect[ i ] = rect[ i + 2 ];
         rect[ i + 2 ] = swap;
      }
   }
}

/* MSetBounds(): the region the mouse is held in, a NIL bottom or right is the
   edge of the screen, so the region follows the size of the screen */
static int mouseBounds[ 4 ] = { 0, 0, NIL, NIL };

/* The region of MSetBounds() on the screen as it is now */
void mouseGetBounds( int *top, int *left, int *bottom, int *right )
{
   *bottom = IIF( mouseBounds[ 2 ] == NIL, gtMaxRow(), MIN( mouseBounds[ 2 ], gtMaxRow() ) );
   *right = IIF( mouseBounds[ 3 ] == NIL, gtMaxCol(), MIN( mouseBounds[ 3 ], gtMaxCol() ) );
   *top = MIN( mouseBounds[ 0 ], *bottom );
   *left = MIN( mouseBounds[ 1 ], *right );
}

/* MSaveState(): the region as it was set, a NIL bottom or right is the edge of the screen */
void mouseKeptBounds( int *top, int *left, int *bottom, int *right )
{
   *top = mouseBounds[ 0 ];
   *left = mouseBounds[ 1 ];
   *bottom = mouseBounds[ 2 ];
   *right = mouseBounds[ 3 ];
}

/* MState(): the presses of the left and the right button since the last call, which starts
   counting them anew */
void mouseTakeClicks( int *left, int *right )
{
   *left = mouseClicks[ 0 ];
   *right = mouseClicks[ 1 ];
   mouseClicks[ 0 ] = mouseClicks[ 1 ] = 0;
}

/* MSetBounds(): NIL is the edge of the screen, a bottom or right on the edge is kept as NIL */
void mouseSetBounds( int top, int left, int bottom, int right )
{
   unsigned short rect[ 4 ];
   int            limit[ 2 ] = { gtMaxRow(), gtMaxCol() };

   gtRange( top, left, bottom, right, rect, 1 );
   for( int i = 0; i < 2; ++i )
   {
      mouseBounds[ i ] = rect[ i ];
      mouseBounds[ i + 2 ] = IIF( rect[ i + 2 ] == limit[ i ], NIL, rect[ i + 2 ] );
   }
}

/* Holds row and col in the region of MSetBounds(), the whole screen holds nothing, so a driver
   may still give a position off the screen as before */
void mouseHold( int *row, int *col )
{
   int top, left, bottom, right;

   if( mouseBounds[ 0 ] == 0 && mouseBounds[ 1 ] == 0 && mouseBounds[ 2 ] == NIL && mouseBounds[ 3 ] == NIL )
      return;

   mouseGetBounds( &top, &left, &bottom, &right );
   *row = MIN( MAX( *row, top ), bottom );
   *col = MIN( MAX( *col, left ), right );
}

/* The mouse position, held in the region of MSetBounds(), 0, 0 without a screen */
void mouseGetPos( int *row, int *col )
{
   if( currentGt )
   {
      currentGt->funcs->MouseGetPos( currentGt, row, col );
      mouseHold( row, col );
   }
   else
   {
      *row = 0;
      *col = 0;
   }
}

/* SetMouse(): the position is held in the region of MSetBounds() */
void mouseSetPos( int row, int col )
{
   if( currentGt )
   {
      mouseHold( &row, &col );
      currentGt->funcs->MouseSetPos( currentGt, row, col );
   }
}

/* MSetCursor(): shows or hides the mouse pointer over the window */
void mouseSetCursor( int visible )
{
   if( currentGt )
      currentGt->funcs->MouseSetCursor( currentGt, visible != 0 );
}

/* MDblClk() */
int mouseGetDoubleClickSpeed( void )
{
   return IIF( currentGt, currentGt->funcs->MouseGetDoubleClickSpeed( currentGt ), 0 );
}

/* MDblClk( nNew ): returns the previous time */
int mouseSetDoubleClickSpeed( int speed )
{
   GT_BASE *screen;
   int previous;

   if( !currentGt )
      return 0;

   /* the driver reads the time of the real screen, also with CT windows open */
   screen = ctScreen( currentGt );
   previous = screen->mouseDoubleClickSpeed;
   screen->mouseDoubleClickSpeed = IIF( speed >= 0, speed, 0 );

   return previous;
}

/* MRow() */
int mouseRow( void )
{
   int row, col;

   mouseGetPos( &row, &col );

   return row;
}

/* MCol() */
int mouseCol( void )
{
   int row, col;

   mouseGetPos( &row, &col );

   return col;
}

/* The character of a key as UTF-8 text, "" for a key without a character */
const char *GtKeyChar( int key )
{
   static char text[5];

   text[inkeyKeyText( key, text )] = '\0';

   return text;
}

/* Inkey(): NIL seconds do not wait, 0 waits for a key */
int Inkey( double seconds, int mask )
{
   int wait = seconds != NIL;

   return inkey( wait, IIF( wait, seconds, 0.0 ), IIF( mask == NIL, INKEY_ALL, mask ) );
}
