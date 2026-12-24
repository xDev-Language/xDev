/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-ct.c
 *
 */

#include "xdev-ct.h"
#include "xdev-gt-common.h"

#include <string.h>

/* ---------------------------------------------------------------------------------------------
   CT windows
   --------------------------------------------------------------------------------------------- */

enum
{
   CT_MAXWINDOW  = 255,
   CT_SHADOWROWS = 1,
   CT_SHADOWCOLS = 2,
   CT_FARTHEST   = INT_MAX / 2
};

/* One window */
typedef struct
{
   GT_BASE *gt;    /* formatted area: the output of the window goes here */
   GT_CELL *image; /* the whole window, holds the cells outside the formatted area */
   int handle;
   int top;        /* screen position, also outside the screen */
   int left;
   int height;
   int width;
   int marginTop;
   int marginLeft;
   int marginBottom;
   int marginRight;
   int shadow;     /* shadow color, -1 without a shadow */
} CT_WINDOW;

/* The driver of the windows */
static GT_FUNCS ctSuper;
static int ctGtId;
static int ctRegistered;

/* The real GT while windows are open, otherwise NULL */
static GT_BASE *ctScreenGt;

/* The windows, [0] is the screen, the open windows from the bottom to the top */
static CT_WINDOW *ctWindows[CT_MAXWINDOW + 1];
static int ctStack[CT_MAXWINDOW];
static int ctStackCount;
static int ctHandle;

/* The window map: the window visible in each screen cell and the window whose shadow lies on it (0 none) */
static int *ctOwner;
static int *ctShade;

/* WBoard() */
static int ctBoardSet;
static int ctBoardTop;
static int ctBoardLeft;
static int ctBoardBottom;
static int ctBoardRight;

/* WMode() */
static int ctModeTop;
static int ctModeLeft;
static int ctModeBottom;
static int ctModeRight;

/* WSetShadow() and WSetMove() */
static int ctShadowColor = -1;
static int ctMoveMode = 1;

/* WStep(): the step of the interactive moving */
static int ctStepRows = 2;
static int ctStepCols = 5;

/* Interactive moving: the last arrow key and the axes moved by 1 after two opposite keys */
static int ctMoveLast;
static int ctFineRows;
static int ctFineCols;

/* The window of a GT */
static CT_WINDOW *ctWindowOf( GT_BASE *gt )
{
   return ( CT_WINDOW * )gt->driverData[ctGtId];
}

static int ctBound( int64_t value, int64_t limit )
{
   if( value > limit )
      return ( int )limit;

   return ( int )IIF( value < -limit, -limit, value );
}

/* The area allowed for windows: WBoard() or the whole screen */
static void ctBoardArea( int *top, int *left, int *bottom, int *right )
{
   GT_BASE *screen = IIF( ctScreenGt, ctScreenGt, gtCurrent() );

   if( ctBoardSet )
   {
      *top    = ctBoardTop;
      *left   = ctBoardLeft;
      *bottom = ctBoardBottom;
      *right  = ctBoardRight;
   }
   else
   {
      *top    = 0;
      *left   = 0;
      *bottom = screen->rows - 1;
      *right  = screen->cols - 1;
   }
}

/* ---------------------------------------------------------------------------------------------
   Composing the screen
   --------------------------------------------------------------------------------------------- */

/* One screen cell from the window that owns it, in the shadow color under a shadow */
static void ctComposeCell( int row, int col )
{
   size_t index = ( size_t )row * ctScreenGt->cols + col;

   CT_WINDOW *window = ctWindows[ctOwner[index]];
   int windowRow = row - window->top;
   int windowCol = col - window->left;
   int formatRow = windowRow - window->marginTop;
   int formatCol = windowCol - window->marginLeft;
   int inFormat  = formatRow >= 0 && formatCol >= 0 && formatRow < window->gt->rows && formatCol < window->gt->cols;
   GT_CELL cell;

   if( inFormat )
      cell = window->gt->screenBuffer[( size_t )formatRow * window->gt->cols + formatCol];
   else
      cell = window->image[( size_t )windowRow * window->width + windowCol];

   if( ctShade[index] )
   {
      cell.color = ( uint8_t )ctWindows[ctShade[index]]->shadow;
      cell.foreground = GT_RGB_DEFAULT;
      cell.background = GT_RGB_DEFAULT;
   }

   ctScreenGt->screenBuffer[index] = cell;
   ctScreenGt->dirtyLines[row] = 1;
   ctScreenGt->screenActive = 1;
}

/* Mark a rectangle of the map, clipped to the board and the screen */
static void ctMark( int top, int left, int bottom, int right, int handle, int shadow )
{
   int boardTop, boardLeft, boardBottom, boardRight, row, col;
   size_t index;

   ctBoardArea( &boardTop, &boardLeft, &boardBottom, &boardRight );
   boardBottom = IIF( boardBottom < ctScreenGt->rows, boardBottom, ctScreenGt->rows - 1 );
   boardRight  = IIF( boardRight < ctScreenGt->cols, boardRight, ctScreenGt->cols - 1 );
   top         = IIF( top > boardTop, top, boardTop );
   left        = IIF( left > boardLeft, left, boardLeft );
   bottom      = IIF( bottom < boardBottom, bottom, boardBottom );
   right       = IIF( right < boardRight, right, boardRight );

   for( row = top; row <= bottom; ++row )
   {
      for( col = left; col <= right; ++col )
      {
         index = ( size_t )row * ctScreenGt->cols + col;
         if( shadow )
            ctShade[index] = handle;
         else
         {
            ctOwner[index] = handle;
            ctShade[index] = 0;
         }
      }
   }
}

/* The driver can change the screen size (window border, SetMode(), font), window 0 and the map
   follow it. Returns whether the size changed. */
static int ctFit( void )
{
   CT_WINDOW *window = ctWindows[0];
   size_t count = ( size_t )ctScreenGt->rows * ctScreenGt->cols;

   if( window->height == ctScreenGt->rows && window->width == ctScreenGt->cols )
      return 0;

   window->height = ctScreenGt->rows;
   window->width  = ctScreenGt->cols;
   window->gt->funcs->Resize( window->gt, window->height, window->width );

   xfree( ctOwner );
   xfree( ctShade );
   ctOwner = ( int * )xgrabArray( count, sizeof( int ) );
   ctShade = ( int * )xgrabArray( count, sizeof( int ) );

   return 1;
}

/* Rebuild the map after the window layout changed and compose the whole screen */
static void ctRemap( void )
{
   size_t count, index;
   int i, bottom, right;
   CT_WINDOW *window;

   ctFit();
   count = ( size_t )ctScreenGt->rows * ctScreenGt->cols;
   memset( ctOwner, 0, count * sizeof( int ) );
   memset( ctShade, 0, count * sizeof( int ) );

   for( i = 0; i < ctStackCount; ++i )
   {
      window = ctWindows[ctStack[i]];
      bottom = window->top + window->height - 1;
      right  = window->left + window->width - 1;
      ctMark( window->top, window->left, bottom, right, window->handle, 0 );
      if( window->shadow >= 0 )
      {
         ctMark( window->top + 1, right + 1, bottom + CT_SHADOWROWS, right + CT_SHADOWCOLS, window->handle, 1 );
         ctMark( bottom + 1, window->left + CT_SHADOWCOLS, bottom + CT_SHADOWROWS, right, window->handle, 1 );
      }
   }

   for( index = 0; index < count; ++index )
      ctComposeCell( ( int )( index / ctScreenGt->cols ), ( int )( index % ctScreenGt->cols ) );
}

/* Is the cursor of the window inside its formatted area and on a screen cell the window owns? */
static int ctCursorVisible( const CT_WINDOW *window, int64_t row, int64_t col )
{
   const GT_BASE *gt = window->gt;

   if( gt->row < 0 || gt->col < 0 || gt->row >= gt->rows || gt->col >= gt->cols )
      return 0;

   if( row < 0 || col < 0 || row >= ctScreenGt->rows || col >= ctScreenGt->cols )
      return 0;

   return ctOwner[( size_t )row * ctScreenGt->cols + col] == window->handle;
}

/* The real cursor follows the cursor of the current window and hides under other windows */
static void ctCursor( void )
{
   CT_WINDOW *window = ctWindows[ctHandle];
   GT_BASE *gt = window->gt;
   int64_t row = ( int64_t )window->top + window->marginTop + gt->row;
   int64_t col = ( int64_t )window->left + window->marginLeft + gt->col;
   int style = gt->cursorStyle;

   if( !ctCursorVisible( window, row, col ) )
      style = SC_NONE;
   else if( row != ctScreenGt->row || col != ctScreenGt->col )
      ctScreenGt->funcs->SetPos( ctScreenGt, ( int )row, ( int )col );

   if( style != ctScreenGt->cursorStyle )
      ctScreenGt->funcs->SetCursorStyle( ctScreenGt, style );
}

/* Show the composed screen */
static void ctShow( void )
{
   if( ctFit() )
      ctRemap();

   ctCursor();
   ctScreenGt->funcs->Flush( ctScreenGt );
}

/* The screen size changed outside of the window functions */
static void ctFollow( void )
{
   if( ctFit() )
   {
      ctRemap();
      ctShow();
   }
}

/* Compose the output of the windows that is not on the screen yet */
static void ctCompose( GT_BASE *gt )
{
   int handle;

   if( ctFit() )
      ctRemap();
   else if( gt )
      ctSuper.RedrawDiff( gt );
   else
   {
      for( handle = 0; handle <= CT_MAXWINDOW; ++handle )
      {
         if( ctWindows[handle] )
            ctSuper.RedrawDiff( ctWindows[handle]->gt );
      }
   }
}

/* ---------------------------------------------------------------------------------------------
   GT of a window: output stays in the window, the rest goes to the real GT
   --------------------------------------------------------------------------------------------- */

/* Called by RedrawDiff() of the core with a changed part of a formatted area row */
static void ctRedraw( GT_BASE *gt, int row, int col, int count )
{
   CT_WINDOW *window = ctWindowOf( gt );
   int screenRow, screenCol;
   size_t index;

   if( !window )
      return;

   screenRow = window->top + window->marginTop + row;
   if( screenRow < 0 || screenRow >= ctScreenGt->rows )
      return;

   for( screenCol = window->left + window->marginLeft + col; count > 0; --count, ++screenCol )
   {
      if( screenCol < 0 || screenCol >= ctScreenGt->cols )
         continue;

      index = ( size_t )screenRow * ctScreenGt->cols + screenCol;
      if( ctOwner[index] == window->handle )
         ctComposeCell( screenRow, screenCol );
   }
}

/* A closed window can still be held by inkey(), its last Flush() has nothing to show */
static void ctFlush( GT_BASE *gt )
{
   if( !ctWindowOf( gt ) )
      return;

   ctCompose( gt );
   ctShow();
}

static void ctDispBegin( GT_BASE *gt )
{
   UNUSED( gt );
   ctScreenGt->funcs->DispBegin( ctScreenGt );
}

static void ctDispEnd( GT_BASE *gt )
{
   UNUSED( gt );
   ctCompose( NULL );
   ctCursor();
   ctScreenGt->funcs->DispEnd( ctScreenGt );
}

static int ctDispCount( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->DispCount( ctScreenGt );
}

static int ctSetMode( GT_BASE *gt, int rows, int cols )
{
   int result = ctScreenGt->funcs->SetMode( ctScreenGt, rows, cols );

   UNUSED( gt );
   ctFollow();

   return result;
}

static int ctInfo( GT_BASE *gt, int type, GT_INFO *info )
{
   int result = ctScreenGt->funcs->Info( ctScreenGt, type, info );

   UNUSED( gt );
   ctFollow();

   return result;
}

static const char *ctVersion( GT_BASE *gt, int type )
{
   UNUSED( gt );
   return ctScreenGt->funcs->Version( ctScreenGt, type );
}

static int ctSuspend( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->Suspend( ctScreenGt );
}

static int ctResume( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->Resume( ctScreenGt );
}

static void ctBell( GT_BASE *gt )
{
   UNUSED( gt );
   ctScreenGt->funcs->Bell( ctScreenGt );
}

static int ctAlert( GT_BASE *gt, ITEM *message, ITEM *options, int colorNormal, int colorHigh, double delay )
{
   UNUSED( gt );
   return ctScreenGt->funcs->Alert( ctScreenGt, message, options, colorNormal, colorHigh, delay );
}

static int ctSetFlag( GT_BASE *gt, int type, int value )
{
   UNUSED( gt );
   return ctScreenGt->funcs->SetFlag( ctScreenGt, type, value );
}

static int ctReadKey( GT_BASE *gt, int eventMask )
{
   UNUSED( gt );
   return ctScreenGt->funcs->ReadKey( ctScreenGt, eventMask );
}

static int ctInkeyGet( GT_BASE *gt, int wait, double seconds, int mask )
{
   UNUSED( gt );
   return ctScreenGt->funcs->InkeyGet( ctScreenGt, wait, seconds, mask );
}

static void ctInkeyPut( GT_BASE *gt, int key )
{
   UNUSED( gt );
   ctScreenGt->funcs->InkeyPut( ctScreenGt, key );
}

static void ctInkeyIns( GT_BASE *gt, int key )
{
   UNUSED( gt );
   ctScreenGt->funcs->InkeyIns( ctScreenGt, key );
}

static int ctInkeyLast( GT_BASE *gt, int mask )
{
   UNUSED( gt );
   return ctScreenGt->funcs->InkeyLast( ctScreenGt, mask );
}

static int ctInkeyNext( GT_BASE *gt, int mask )
{
   UNUSED( gt );
   return ctScreenGt->funcs->InkeyNext( ctScreenGt, mask );
}

static void ctInkeyPoll( GT_BASE *gt )
{
   UNUSED( gt );
   ctScreenGt->funcs->InkeyPoll( ctScreenGt );
}

static void ctInkeyReset( GT_BASE *gt )
{
   UNUSED( gt );
   ctScreenGt->funcs->InkeyReset( ctScreenGt );
}

static void ctInkeySetText( GT_BASE *gt, const char *text, size_t length, int eol )
{
   UNUSED( gt );
   ctScreenGt->funcs->InkeySetText( ctScreenGt, text, length, eol );
}

static int ctInkeySetLast( GT_BASE *gt, int key )
{
   UNUSED( gt );
   return ctScreenGt->funcs->InkeySetLast( ctScreenGt, key );
}

static int ctMouseIsPresent( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->MouseIsPresent( ctScreenGt );
}

/* The mouse position is relative to the formatted area of the window, like the output */
static void ctMouseGetPos( GT_BASE *gt, int *row, int *col )
{
   CT_WINDOW *window = ctWindowOf( gt );

   ctScreenGt->funcs->MouseGetPos( ctScreenGt, row, col );
   *row -= window->top + window->marginTop;
   *col -= window->left + window->marginLeft;
}

static void ctMouseSetPos( GT_BASE *gt, int row, int col )
{
   CT_WINDOW *window = ctWindowOf( gt );
   int screenRow = ctBound( ( int64_t )row + window->top + window->marginTop, INT_MAX );
   int screenCol = ctBound( ( int64_t )col + window->left + window->marginLeft, INT_MAX );

   ctScreenGt->funcs->MouseSetPos( ctScreenGt, screenRow, screenCol );
}

static int ctMouseGetDoubleClickSpeed( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->MouseGetDoubleClickSpeed( ctScreenGt );
}

static int ctMouseCountButton( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->MouseCountButton( ctScreenGt );
}

static int ctMouseButtonState( GT_BASE *gt, int button )
{
   UNUSED( gt );
   return ctScreenGt->funcs->MouseButtonState( ctScreenGt, button );
}

static void ctMouseSetCursor( GT_BASE *gt, int visible )
{
   UNUSED( gt );
   ctScreenGt->funcs->MouseSetCursor( ctScreenGt, visible );
}

static int ctGfxPrimitive( GT_BASE *gt, int type, int top, int left, int bottom, int right, int color )
{
   UNUSED( gt );
   return ctScreenGt->funcs->GfxPrimitive( ctScreenGt, type, top, left, bottom, right, color );
}

static void ctGfxText( GT_BASE *gt, int top, int left, const char *text, int color, int size, int width )
{
   UNUSED( gt );
   ctScreenGt->funcs->GfxText( ctScreenGt, top, left, text, color, size, width );
}

static int ctTrueColor( GT_BASE *gt )
{
   UNUSED( gt );
   return ctScreenGt->funcs->TrueColor( ctScreenGt );
}

/* The functions of the window driver */
static int ctFuncInit( GT_FUNCS *funcs )
{
   funcs->SetMode                  = ctSetMode;
   funcs->Redraw                   = ctRedraw;
   funcs->Flush                    = ctFlush;
   funcs->DispBegin                = ctDispBegin;
   funcs->DispEnd                  = ctDispEnd;
   funcs->DispCount                = ctDispCount;
   funcs->Version                  = ctVersion;
   funcs->Suspend                  = ctSuspend;
   funcs->Resume                   = ctResume;
   funcs->Bell                     = ctBell;
   funcs->Info                     = ctInfo;
   funcs->Alert                    = ctAlert;
   funcs->SetFlag                  = ctSetFlag;
   funcs->ReadKey                  = ctReadKey;
   funcs->InkeyGet                 = ctInkeyGet;
   funcs->InkeyPut                 = ctInkeyPut;
   funcs->InkeyIns                 = ctInkeyIns;
   funcs->InkeyLast                = ctInkeyLast;
   funcs->InkeyNext                = ctInkeyNext;
   funcs->InkeyPoll                = ctInkeyPoll;
   funcs->InkeyReset               = ctInkeyReset;
   funcs->InkeySetText             = ctInkeySetText;
   funcs->InkeySetLast             = ctInkeySetLast;
   funcs->MouseIsPresent           = ctMouseIsPresent;
   funcs->MouseGetPos              = ctMouseGetPos;
   funcs->MouseSetPos              = ctMouseSetPos;
   funcs->MouseGetDoubleClickSpeed = ctMouseGetDoubleClickSpeed;
   funcs->MouseCountButton         = ctMouseCountButton;
   funcs->MouseButtonState         = ctMouseButtonState;
   funcs->MouseSetCursor           = ctMouseSetCursor;
   funcs->GfxPrimitive             = ctGfxPrimitive;
   funcs->GfxText                  = ctGfxText;
   funcs->TrueColor                = ctTrueColor;

   return 1;
}

static const GT_INIT ctInit = { "CTW", ctFuncInit, &ctSuper, &ctGtId };

/* ---------------------------------------------------------------------------------------------
   Windows
   --------------------------------------------------------------------------------------------- */

/* A new window takes the colors and the cursor shape of the window it is opened from */
static CT_WINDOW *ctWindowNew( int handle, int top, int left, int height, int width, const GT_BASE *from )
{
   CT_WINDOW *window = ( CT_WINDOW * )xgrabz( sizeof( CT_WINDOW ) );
   GT_BASE *gt = gtLoad( "CTW", NULL, NULL );

   gt->inputHandle  = from->inputHandle;
   gt->outputHandle = from->outputHandle;
   gt->errorHandle  = from->errorHandle;
   gt->cursorStyle  = from->cursorStyle;
   gt->blink        = from->blink;
   gt->colorCount   = from->colorCount;
   gt->colorIndex   = from->colorIndex;
   gt->foreground   = from->foreground;
   gt->background   = from->background;
   gt->redrawMax    = from->redrawMax;

   memcpy( gt->colors, from->colors, sizeof( gt->colors ) );
   gt->funcs->Resize( gt, height, width );
   gt->driverData[ctGtId] = window;

   window->gt     = gt;
   window->handle = handle;
   window->top    = top;
   window->left   = left;
   window->height = height;
   window->width  = width;
   window->shadow = -1;

   if( handle )
      window->image = ( GT_CELL * )xgrabArray( ( size_t )height * width, sizeof( GT_CELL ) );

   return window;
}

/* The GT of a window can still be held by inkey(), gtRelease() frees it with the last reference */
static void ctWindowFree( CT_WINDOW *window )
{
   window->gt->driverData[ctGtId] = NULL;
   gtRelease( window->gt );
   if( window->image )
      xfree( window->image );

   xfree( window );
}

/* Make a window the current GT */
static void ctSetCurrent( int handle )
{
   ctHandle = handle;
   gtSwap( ctWindows[handle]->gt );
}

/* The first window: window 0 takes over the screen contents and becomes the current GT */
static int ctActivate( void )
{
   GT_BASE *screen = gtCurrent();
   size_t count = ( size_t )screen->rows * screen->cols;
   CT_WINDOW *window;

   if( !ctRegistered )
   {
      if( !gtRegister( &ctInit ) )
         return 0;

      ctRegistered = 1;
   }

   ctScreenGt = screen;

   window = ctWindowNew( 0, 0, 0, screen->rows, screen->cols, screen );
   memcpy( window->gt->screenBuffer, screen->screenBuffer, count * sizeof( GT_CELL ) );
   window->gt->row = screen->row;
   window->gt->col = screen->col;

   ctOwner = ( int * )xgrabzArray( count, sizeof( int ) );
   ctShade = ( int * )xgrabzArray( count, sizeof( int ) );

   ctWindows[0] = window;
   ctSetCurrent( 0 );

   return 1;
}

/* The last window was closed: the real GT takes over window 0 */
static void ctDeactivate( void )
{
   GT_BASE *gt = ctWindows[0]->gt;
   GT_BASE *screen = ctScreenGt;

   screen->colorCount = gt->colorCount;
   screen->colorIndex = gt->colorIndex;
   screen->foreground = gt->foreground;
   screen->background = gt->background;
   memcpy( screen->colors, gt->colors, sizeof( screen->colors ) );
   screen->funcs->SetPos( screen, gt->row, gt->col );
   screen->funcs->SetCursorStyle( screen, gt->cursorStyle );
   gtSwap( screen );

   ctWindowFree( ctWindows[0] );
   ctWindows[0] = NULL;
   xfree( ctOwner );
   xfree( ctShade );

   ctOwner   = NULL;
   ctShade   = NULL;
   ctScreenGt  = NULL;
   ctHandle = 0;

   screen->funcs->Flush( screen );
}

/* The highest handle of an open window, 0 when none is open */
static int ctHighest( void )
{
   int handle = CT_MAXWINDOW;

   while( handle > 0 && !ctWindows[handle] )
      --handle;

   return handle;
}

/* Keep the cells outside the formatted area in the image and give the window new margins */
static void ctReformat( CT_WINDOW *window, int top, int left, int bottom, int right )
{
   GT_BASE *gt = window->gt;
   size_t rowSize;
   int row;

   rowSize = ( size_t )gt->cols * sizeof( GT_CELL );
   for( row = 0; row < gt->rows; ++row )
   {
      GT_CELL *image = window->image + ( size_t )( row + window->marginTop ) * window->width + window->marginLeft;

      memcpy( image, gt->screenBuffer + ( size_t )row * gt->cols, rowSize );
   }

   window->marginTop    = top;
   window->marginLeft   = left;
   window->marginBottom = bottom;
   window->marginRight  = right;
   gt->funcs->Resize( gt, window->height - top - bottom, window->width - left - right );

   rowSize = ( size_t )gt->cols * sizeof( GT_CELL );
   for( row = 0; row < gt->rows; ++row )
   {
      GT_CELL *image = window->image + ( size_t )( row + top ) * window->width + left;

      memcpy( gt->screenBuffer + ( size_t )row * gt->cols, image, rowSize );
   }

   gt->row = IIF( gt->row < gt->rows, gt->row, gt->rows - 1 );
   gt->col = IIF( gt->col < gt->cols, gt->col, gt->cols - 1 );
   ctRemap();
   ctShow();
}

/* The position allowed by WBoard() and WMode() */
static int ctClamp( int value, int size, int boardFirst, int boardLast, int overFirst, int overLast )
{
   int64_t first = ( int64_t )boardFirst - IIF( overFirst, size, 0 );
   int64_t last  = ( int64_t )boardLast + 1 - IIF( overLast, 0, size );
   int64_t place = IIF( value > last, last, value );

   return ctBound( IIF( place < first, first, place ), CT_FARTHEST );
}

/* The position of a window in the middle of the board */
static void ctCentered( const CT_WINDOW *window, int *top, int *left )
{
   int boardTop, boardLeft, boardBottom, boardRight;
   int64_t boardHeight, boardWidth;

   ctBoardArea( &boardTop, &boardLeft, &boardBottom, &boardRight );
   boardHeight = ( int64_t )boardBottom - boardTop + 1;
   boardWidth = ( int64_t )boardRight - boardLeft + 1;

   *top  = ctBound( boardTop + IIF( boardHeight > window->height, ( boardHeight - window->height ) / 2, 0 ), CT_FARTHEST );
   *left = ctBound( boardLeft + IIF( boardWidth > window->width, ( boardWidth - window->width ) / 2, 0 ), CT_FARTHEST );
}

/* Move a window */
static void ctPlace( CT_WINDOW *window, int top, int left )
{
   if( top != window->top || left != window->left )
   {
      window->top = top;
      window->left = left;
      ctRemap();
      ctShow();
   }
}

/* ---------------------------------------------------------------------------------------------
   Functions used by the core and the API
   --------------------------------------------------------------------------------------------- */

/* The real GT for the current GT: input goes there while windows are open */
GT_BASE *ctScreen( GT_BASE *current )
{
   return IIF( ctScreenGt, ctScreenGt, current );
}

/* The real GT changed its size: window 0 follows it before GT_RESIZEBLOCK is evaluated */
void ctScreenResize( GT_BASE *gt )
{
   if( ctScreenGt == gt )
      ctFollow();
}

/* Close all windows when the GT ends */
void ctExit( void )
{
   ctCloseAll();
}

/* WOpen(): a new window over the given area, cleared or with the screen contents under it, -1 on failure */
int ctOpen( int top, int left, int bottom, int right, int clear )
{
   int64_t rows = ( int64_t )bottom - top + 1;
   int64_t cols = ( int64_t )right - left + 1;
   int height, width;
   int handle, row, col, screenRow, screenCol;
   CT_WINDOW *window;
   GT_BASE *from;
   GT_CELL cell;
   size_t index;

   /* no larger than the largest screen, as the arithmetic in int needs it */
   if( rows < 1 || cols < 1 || rows > GT_MAX_ROWS || cols > GT_MAX_COLS )
      return -1;

   height = ( int )rows;
   width = ( int )cols;
   top = ctBound( top, CT_FARTHEST );
   left = ctBound( left, CT_FARTHEST );

   for( handle = 1; handle <= CT_MAXWINDOW && ctWindows[handle]; ++handle )
      ;

   if( handle > CT_MAXWINDOW || ( !ctScreenGt && !ctActivate() ) )
      return -1;

   from = ctWindows[ctHandle]->gt;

   window = ctWindowNew( handle, top, left, height, width, from );
   window->shadow = ctShadowColor;

   cell.character  = ( uint16_t )clearChar;
   cell.color      = ( uint8_t )from->colors[from->colorIndex];
   cell.attr       = 0;
   cell.foreground = from->foreground;
   cell.background = from->background;

   clear = clear || window->shadow >= 0;

   for( row = 0; row < height; ++row )
   {
      for( col = 0; col < width; ++col )
      {
         index     = ( size_t )row * width + col;
         screenRow = top + row;
         screenCol = left + col;
         window->image[index] = cell;
         if( clear || screenRow < 0 || screenCol < 0 )
            continue;

         if( screenRow < ctScreenGt->rows && screenCol < ctScreenGt->cols )
            window->image[index] = ctScreenGt->screenBuffer[( size_t )screenRow * ctScreenGt->cols + screenCol];
      }
   }

   memcpy( window->gt->screenBuffer, window->image, ( size_t )height * width * sizeof( GT_CELL ) );

   ctWindows[handle] = window;
   ctStack[ctStackCount++] = handle;
   ctSetCurrent( handle );
   ctRemap();
   ctShow();

   return handle;
}

/* Close the current window, the open window with the highest handle becomes current */
int ctClose( void )
{
   CT_WINDOW *window = ctWindows[ctHandle];
   int i;

   if( !ctHandle )
      return 0;

   for( i = 0; ctStack[i] != ctHandle; ++i )
      ;

   --ctStackCount;
   memmove( &ctStack[i], &ctStack[i + 1], ( size_t )( ctStackCount - i ) * sizeof( int ) );
   ctWindows[ctHandle] = NULL;
   ctSetCurrent( ctHighest() );
   ctWindowFree( window );

   ctRemap();
   if( ctStackCount )
      ctShow();
   else
      ctDeactivate();

   return ctHandle;
}

/* Close all windows, -1 when none is open */
int ctCloseAll( void )
{
   int handle;

   if( !ctScreenGt )
      return -1;

   ctSetCurrent( 0 );
   for( handle = 1; handle <= CT_MAXWINDOW; ++handle )
   {
      if( ctWindows[handle] )
      {
         ctWindowFree( ctWindows[handle] );
         ctWindows[handle] = NULL;
      }
   }

   ctStackCount = 0;
   ctRemap();
   ctDeactivate();

   return 0;
}

/* The handle of the current window */
int ctCurrent( void )
{
   return ctHandle;
}

/* Select a window and bring it to the top, window 0 stays under all windows */
int ctSelect( int handle )
{
   int i;

   if( handle < 0 || handle > CT_MAXWINDOW || ( handle && !ctWindows[handle] ) )
      return -1;

   if( !ctScreenGt )
      return 0;

   ctSetCurrent( handle );
   if( handle && ctStack[ctStackCount - 1] != handle )
   {
      for( i = 0; ctStack[i] != handle; ++i )
         ;

      memmove( &ctStack[i], &ctStack[i + 1], ( size_t )( ctStackCount - 1 - i ) * sizeof( int ) );
      ctStack[ctStackCount - 1] = handle;
      ctRemap();
   }

   ctShow();

   return handle;
}

/* The highest handle of an open window */
int ctMaxWindow( void )
{
   return ctHighest();
}

/* WMove(): move the current window, kept inside the board as WMode() allows */
int ctMove( int top, int left )
{
   CT_WINDOW *window = ctWindows[ctHandle];
   int boardTop, boardLeft, boardBottom, boardRight;
   int newTop, newLeft;

   if( !ctHandle )
      return 0;

   ctBoardArea( &boardTop, &boardLeft, &boardBottom, &boardRight );
   newTop = ctClamp( top, window->height, boardTop, boardBottom, ctModeTop, ctModeBottom );
   newLeft = ctClamp( left, window->width, boardLeft, boardRight, ctModeLeft, ctModeRight );
   ctPlace( window, newTop, newLeft );

   return ctHandle;
}

/* WCenter(): center the current window, or only move it back inside the board */
int ctCenter( int center )
{
   CT_WINDOW *window = ctWindows[ctHandle];
   int boardTop, boardLeft, boardBottom, boardRight, top, left;

   if( !ctHandle )
      return 0;

   if( center )
      ctCentered( window, &top, &left );
   else
   {
      ctBoardArea( &boardTop, &boardLeft, &boardBottom, &boardRight );
      top = ctClamp( window->top, window->height, boardTop, boardBottom, 0, 0 );
      left = ctClamp( window->left, window->width, boardLeft, boardRight, 0, 0 );
   }

   ctPlace( window, top, left );

   return ctHandle;
}

/* The coordinates of the current window on the screen, window 0 is the screen */
void ctCoords( int center, int *top, int *left, int *bottom, int *right )
{
   CT_WINDOW *window = ctWindows[ctHandle];

   if( !ctHandle )
   {
      *top = 0;
      *left = 0;
      *bottom = gtMaxRow();
      *right = gtMaxCol();
      return;
   }

   *top = window->top;
   *left = window->left;
   if( center )
      ctCentered( window, top, left );

   *bottom = *top + window->height - 1;
   *right = *left + window->width - 1;
}

/* The coordinates of the formatted area, or the margins with relative, window 0 gives the board */
void ctFormatCoords( int relative, int *top, int *left, int *bottom, int *right )
{
   CT_WINDOW *window = ctWindows[ctHandle];

   if( !ctHandle )
   {
      ctBoardArea( top, left, bottom, right );
      if( relative )
      {
         *bottom = gtMaxRow() - *bottom;
         *right = gtMaxCol() - *right;
      }
   }
   else if( relative )
   {
      *top = window->marginTop;
      *left = window->marginLeft;
      *bottom = window->marginBottom;
      *right = window->marginRight;
   }
   else
   {
      *top = window->top + window->marginTop;
      *left = window->left + window->marginLeft;
      *bottom = window->top + window->height - 1 - window->marginBottom;
      *right = window->left + window->width - 1 - window->marginRight;
   }
}

/* Change the margins of the current window by the given values, at least one cell stays */
int ctFormat( int top, int left, int bottom, int right )
{
   CT_WINDOW *window = ctWindows[ctHandle];
   int64_t margins[4];
   int i;

   if( !ctHandle )
      return 0;

   margins[0] = ( int64_t )window->marginTop + top;
   margins[1] = ( int64_t )window->marginLeft + left;
   margins[2] = ( int64_t )window->marginBottom + bottom;
   margins[3] = ( int64_t )window->marginRight + right;
   for( i = 0; i < 4; ++i )
      margins[i] = IIF( margins[i] < 0, 0, margins[i] );

   if( margins[0] + margins[2] >= window->height || margins[1] + margins[3] >= window->width )
      return -1;

   ctReformat( window, ( int )margins[0], ( int )margins[1], ( int )margins[2], ( int )margins[3] );

   return ctHandle;
}

/* Frame the formatted area with a UTF-8 frame (8 characters, the 9th fills), the frame becomes margin */
int ctBox( const char *frame )
{
   GT_BASE *gt;
   unsigned short bottom, right;

   if( !ctHandle )
   {
      gtBox( 0, 0, gtMaxRow(), gtMaxCol(), ( unsigned char * )frame );
      return 0;
   }

   gt = ctWindows[ctHandle]->gt;
   if( gt->rows < 3 || gt->cols < 3 )
      return -1;

   bottom = ( unsigned short )( gt->rows - 1 );
   right = ( unsigned short )( gt->cols - 1 );
   gtBox( 0, 0, bottom, right, ( unsigned char * )frame );
   gt->row = 0;
   gt->col = 0;

   return ctFormat( 1, 1, 1, 1 );
}

/* Frame type 0 - 15 of WBox(): 0 - 3 and 8 - 11 fill the window with SetClearB() */
int ctBoxType( int type )
{
   static const uint16_t frames[8][8] = {
      { 0x2554, 0x2550, 0x2557, 0x2551, 0x255D, 0x2550, 0x255A, 0x2551 }, /* double */
      { 0x250C, 0x2500, 0x2510, 0x2502, 0x2518, 0x2500, 0x2514, 0x2502 }, /* single */
      { 0x2552, 0x2550, 0x2555, 0x2502, 0x255B, 0x2550, 0x2558, 0x2502 }, /* double top, single side */
      { 0x2553, 0x2500, 0x2556, 0x2551, 0x255C, 0x2500, 0x2559, 0x2551 }, /* single top, double side */
      { 0x2588, 0x2580, 0x2588, 0x2588, 0x2588, 0x2584, 0x2588, 0x2588 }, /* half top, full side */
      { 0x2590, 0x2580, 0x258C, 0x258C, 0x258C, 0x2584, 0x2590, 0x2590 }, /* half */
      { 0x2590, 0x2588, 0x258C, 0x258C, 0x258C, 0x2588, 0x2590, 0x2590 }, /* full top, half side */
      { 0x2588, 0x2588, 0x2588, 0x2588, 0x2588, 0x2588, 0x2588, 0x2588 }  /* full */
   };
   char frame[9 * 4 + 1];
   size_t length = 0;
   int kind = IIF( type < 0 || type > 15, 0, type );
   const uint16_t *chars = frames[( kind & 3 ) + IIF( kind & 8, 4, 0 )];
   int i;

   for( i = 0; i < 8; ++i )
      length += utf8Encode( frame + length, chars[i] );

   if( !( kind & 4 ) )
      length += utf8Encode( frame + length, ( uint32_t )clearChar );

   frame[length] = '\0';

   return ctBox( frame );
}

/* The area allowed for windows, set only while no window is open */
int ctBoard( int set, int top, int left, int bottom, int right )
{
   if( ctScreenGt || ( set && ( top < 0 || left < 0 || top > bottom || left > right ) ) )
      return -1;

   ctBoardSet = set;
   ctBoardTop = top;
   ctBoardLeft = left;
   ctBoardBottom = bottom;
   ctBoardRight = right;

   return 0;
}

/* Which board borders windows may cross, -1 keeps a setting */
int ctMode( int top, int left, int bottom, int right )
{
   ctModeTop = IIF( top < 0, ctModeTop, top );
   ctModeLeft = IIF( left < 0, ctModeLeft, left );
   ctModeBottom = IIF( bottom < 0, ctModeBottom, bottom );
   ctModeRight = IIF( right < 0, ctModeRight, right );

   return 0;
}

/* The shadow color of the windows opened later, -1 without a shadow, returns the previous color */
int ctSetShadow( int color )
{
   int previous = ctShadowColor;

   ctShadowColor = color;

   return previous;
}

/* The shadow color of the windows opened later */
int ctShadow( void )
{
   return ctShadowColor;
}

/* The interactive moving setting, -1 only returns it */
int ctSetMove( int mode )
{
   int previous = ctMoveMode;

   if( mode >= 0 )
      ctMoveMode = mode;

   return previous;
}

/* WStep(): the step of the interactive moving, at most 6 rows and 20 columns, only without open windows */
int ctStep( int rows, int cols )
{
   if( ctScreenGt || rows < 1 || cols < 1 )
      return -1;

   ctStepRows = IIF( rows > 6, 6, rows );
   ctStepCols = IIF( cols > 20, 20, cols );

   return 0;
}

/* The end of the interactive moving: the next arrow keys use the step of WStep() again */
static void ctMoveEnd( void )
{
   ctMoveLast = 0;
   ctFineRows = 0;
   ctFineCols = 0;
}

/* Interactive moving: an arrow key with WSetMove() and Scroll Lock on moves the window, 1 when it was used */
int ctMoveKey( int key )
{
   ITEM shifts __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   GT_INFO info = { NULL, NULL, &shifts };
   CT_WINDOW *window;
   int rows = 0, cols = 0;

   key = inkeyKeyStd( key );
   if( key == K_UP || key == K_DOWN )
      rows = IIF( key == K_UP, -1, 1 );
   else if( key == K_LEFT || key == K_RIGHT )
      cols = IIF( key == K_LEFT, -1, 1 );

   if( !ctScreenGt || !ctMoveMode || !ctHandle || ( !rows && !cols ) )
   {
      ctMoveEnd();
      return 0;
   }

   ctScreenGt->funcs->Info( ctScreenGt, GT_KBDSHIFTS, &info );
   if( !( ItemGetNI( &shifts ) & GT_KBD_SCROLOCK ) )
   {
      ctMoveEnd();
      return 0;
   }

   if( rows && ( ctMoveLast == K_UP || ctMoveLast == K_DOWN ) && ctMoveLast != key )
      ctFineRows = 1;

   if( cols && ( ctMoveLast == K_LEFT || ctMoveLast == K_RIGHT ) && ctMoveLast != key )
      ctFineCols = 1;

   ctMoveLast = key;
   window = ctWindows[ctHandle];
   rows *= IIF( ctFineRows, 1, ctStepRows );
   cols *= IIF( ctFineCols, 1, ctStepCols );
   ctMove( window->top + rows, window->left + cols );

   return 1;
}
