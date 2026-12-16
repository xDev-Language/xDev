/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTWVT
 * File......: gtwvt.c
 *
 */

#include "gtwvt.h"

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define GT_WVT_KF_ALTGR 0x10

#define GT_WVT_WS_DEF ( WS_OVERLAPPEDWINDOW )
#define GT_WVT_WS_NORESIZE ( WS_OVERLAPPEDWINDOW & ~( WS_THICKFRAME ) )

#define GT_WVT_GET( gt ) ( ( GT_WVT * )( gt )->driverData[gt_wvt_id] )

#define GT_WVT_IS( item, type ) ( ( item ) != NULL && ( ITEM_TYPERAW( item ) & ( type ) ) != 0 )

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

typedef struct _GTWVT_MENU
{
   int                 key;
   int                 event;
   wchar_t            *name;
   struct _GTWVT_MENU *next;
} GTWVT_MENU;

/* GT_MSGBOX dialog: the dialog procedure builds the controls from this description */
typedef struct
{
   const wchar_t *title;
   const wchar_t *text;
   wchar_t      **buttons;
   int            count;
   HFONT          font;
} GTWVT_MSGBOX;

typedef struct
{
   GT_BASE *gt;
   int      number; /* window number */

   HINSTANCE instance; /* parent window instance */
   int       showCommand;

   int rows;
   int cols;

   uint8_t colors[16][3]; /* palette */
   RECT    caretRect;     /* cursor drawn on the window, empty when hidden */
   int     caretOn;       /* blink phase: the cursor is drawn */
   int     caretFocus;    /* the window has the keyboard focus */
   int     caretBlink;    /* GT_CURSORBLINKRATE: ms shown, then hidden; 0 does not blink */

   POINT mousePos;

   int keys[GT_WVT_KEY_QUEUE_SIZE]; /* characters and events */
   int keyIn;                    /* offset of the next free slot */
   int keyOut;                   /* offset of the next character to read */
   int keyLast;                  /* last inkey code position in buffer */
   int keyFlags;                 /* keyboard modifiers */

   int     dpi;      /* dots per inch of the monitor; program pixels are 1/96 inch */
   POINT   cellSize; /* size of one character cell in pixels of the window */
   int     fontHeight;
   int     fontWidth;
   int     fontWeight; /* bold level */
   int     fontQuality;
   int     fontAttribute; /* font attribute: GT_FONTA_* */
   wchar_t fontFace[LF_FACESIZE];
   HFONT   font;

   HWND window;
   int  openRequested; /* the window should be opened */
   int  quitRequested; /* a quit was requested inside the window procedure */

   HICON icon;      /* title bar and task list icon */
   HICON ownedIcon; /* icon loaded by this driver */

   wchar_t *title;

   int centred; /* centre the window on the work area */
   int ignoreSysChar;

   int resizable;
   int maximized; /* the window has been maximized */
   int fullScreen;
   int altEnter; /* Alt+Enter switches full screen mode */
   int marginTop;
   int marginLeft;

   int newX;
   int newY;

   int marking; /* console like mark and copy operation */
   int markStarted;

   int      selectCopy; /* GT_SELECTCOPY: "Mark" and Shift with the left button select */
   int      skipUp;     /* the button release of a cancelled selection is skipped */
   wchar_t *selectCopyText;

   GTWVT_MENU *menu;

   RECT selectionNew;
   RECT selectionOld;

   int closeMode;
   int resizeMode; /* resizing by FONT or by rows */

   int resizing;
   int sizing;

   RECT lastClient; /* client area at the last WM_SIZE */

   int   mouseOn;     /* GT_MOUSESTATUS: mouse events are reported */
   int   mouseHidden; /* MSetCursor(): the pointer is hidden with ShowCursor() */
   int   mouseX;  /* the last mouse position in canvas pixels */
   int   mouseY;
   int   sizeStep; /* GT_RESIZESTEP: the window size follows whole cells */
   int   msgAlert; /* GT_MSGBOX: Alert() uses the message box */
   float opacity;  /* GT_WINDOWOPACITY */

   HDC       canvasDc; /* canvas shared by text cells and gfx*() */
   HBITMAP   canvasBitmap;
   HGDIOBJ   canvasOld;
   uint32_t *pixels; /* 0x00RRGGBB pixels, top-down */
   int       canvasWidth;
   int       canvasHeight;
   int       resized; /* the canvas was recreated and needs the text again */

   int clipTop; /* inclusive gfx*() clip rectangle */
   int clipLeft;
   int clipBottom;
   int clipRight;
   int clipOn;
   int gfxDepth;
} GT_WVT;

static int      gt_wvt_id;
static GT_FUNCS gt_wvt_super;

static GT_WVT *gt_wvt_windows[GT_WVT_MAX_WINDOWS];
static int    gt_wvt_windowCount = 0;

static const wchar_t gt_wvt_className[] = L"XDEV_WVT_Class";

/* Alt+<key> arrives as WM_SYSCHAR; the scan code gives the key independently of the layout. */
static const char gt_wvt_scanKeys[] = "\0\0"
                               "1234567890\0=\0\0"
                               "QWERTYUIOP\0\0\0\0"
                               "ASDFGHJKL\0\0\0\0\0"
                               "ZXCVBNM";

/* GT_KBDSHIFTS: pressed keys are tested with 0x8000, lock states with 0x01. */
static const struct
{
   int vk;
   int flag;
   int mask;
} gt_wvt_kbdKeys[] = { { VK_SHIFT, GT_KBD_SHIFT, 0x8000 },    { VK_CONTROL, GT_KBD_CTRL, 0x8000 },
                { VK_MENU, GT_KBD_ALT, 0x8000 },       { VK_LSHIFT, GT_KBD_LSHIFT, 0x8000 },
                { VK_RSHIFT, GT_KBD_RSHIFT, 0x8000 },  { VK_LCONTROL, GT_KBD_LCTRL, 0x8000 },
                { VK_RCONTROL, GT_KBD_RCTRL, 0x8000 }, { VK_LMENU, GT_KBD_LALT, 0x8000 },
                { VK_RMENU, GT_KBD_RALT, 0x8000 },     { VK_LWIN, GT_KBD_LWIN, 0x8000 },
                { VK_RWIN, GT_KBD_RWIN, 0x8000 },      { VK_APPS, GT_KBD_MENU, 0x8000 },
                { VK_SCROLL, GT_KBD_SCROLOCK, 0x01 },  { VK_NUMLOCK, GT_KBD_NUMLOCK, 0x01 },
                { VK_CAPITAL, GT_KBD_CAPSLOCK, 0x01 }, { VK_INSERT, GT_KBD_INSERT, 0x01 } };

/* GT_DISPIMAGE colors of 1 bit pixels 0 and 1 */
static const uint32_t gt_wvt_monoColors[2] = { 0xFFFFFFFFu, 0xFF000000u };

static LRESULT CALLBACK gt_wvt_WndProc( HWND window, UINT message, WPARAM wParam, LPARAM lParam );
static int              gt_wvt_SetFullscreen( GT_BASE *gt );
static void             gt_wvt_BeginGfx( GT_BASE *gt, GT_WVT *wvt );

/* ---------------------------------------------------------------------------------------------
   UTF-8 and UTF-16 text, clipboard
   --------------------------------------------------------------------------------------------- */

/* Returns an xgrab() buffer terminated by zero. */
static wchar_t *gt_wvt_ToWide( const char *text, size_t length, int *wideLen )
{
   size_t   count;
   wchar_t *wide;

   _Static_assert( sizeof( wchar_t ) == sizeof( uint16_t ), "GTWVT requires 16-bit wchar_t" );
   wide = ( wchar_t * )utf8ToUtf16Alloc( text, length, &count );
   if( count > INT_MAX )
   {
      xfree( wide );
      fputs( "xDev: converted text is too long\n", stderr );
      quitRaise();
   }
   if( wideLen )
      *wideLen = ( int )count;

   return wide;
}

static wchar_t *gt_wvt_ItemToWide( ITEM *item )
{
   return gt_wvt_ToWide( ItemGetCPtr( item ), ItemGetCLen( item ), NULL );
}

static ITEM *gt_wvt_PutWide( ITEM *item, const wchar_t *text, int length )
{
   size_t count;
   char  *utf8 = utf16ToUtf8Alloc( ( const uint16_t * )text, ( size_t )MAX( length, 0 ), &count );

   return ItemPutCLPtr( item, utf8, count );
}

/* Puts the UTF-8 text on the clipboard; returns whether it was put. */
static int gt_wvt_SetClipboard( const char *text, size_t length )
{
   int      done = 0;
   int      wideLength;
   wchar_t *wide;

   if( !text )
      return 0;

   wide = gt_wvt_ToWide( text, length, &wideLength );
   if( OpenClipboard( NULL ) )
   {
      HGLOBAL memory = GlobalAlloc( GMEM_MOVEABLE, ( ( size_t )wideLength + 1 ) * sizeof( wchar_t ) );

      EmptyClipboard();
      if( memory )
      {
         wchar_t *target = ( wchar_t * )GlobalLock( memory );

         memcpy( target, wide, ( size_t )wideLength * sizeof( wchar_t ) );
         target[wideLength] = L'\0';
         GlobalUnlock( memory );
         if( SetClipboardData( CF_UNICODETEXT, memory ) )
            done = 1;
         else
            GlobalFree( memory );
      }
      CloseClipboard();
   }
   xfree( wide );

   return done;
}

/* Puts the clipboard text into item, an empty string without text; returns whether text was read. */
static int gt_wvt_GetClipboard( ITEM *item )
{
   int read = 0;

   ItemPutC( item, "" );
   if( IsClipboardFormatAvailable( CF_UNICODETEXT ) && OpenClipboard( NULL ) )
   {
      HGLOBAL memory = GetClipboardData( CF_UNICODETEXT );

      if( memory )
      {
         const wchar_t *text = ( const wchar_t * )GlobalLock( memory );

         if( text )
         {
            gt_wvt_PutWide( item, text, ( int )wcslen( text ) );
            GlobalUnlock( memory );
            read = 1;
         }
      }
      CloseClipboard();
   }

   return read;
}

/* ---------------------------------------------------------------------------------------------
   Canvas: one bitmap shared by text cells and gfx*()
   --------------------------------------------------------------------------------------------- */

static COLORREF gt_wvt_Color( GT_WVT *wvt, int index )
{
   const uint8_t *rgb = wvt->colors[index & 0x0F];

   return RGB( rgb[0], rgb[1], rgb[2] );
}

/* the window rarely holds whole cells (maximized, full screen, before the grid follows the window):
   the area outside the grid takes the SetColorExt() background, otherwise the background of the
   SetColor() standard colour, as the margin of a terminal */
static void gt_wvt_FillEdges( GT_WVT *wvt, HDC hdc, const RECT *paint )
{
   uint32_t back = wvt->gt->background;
   COLORREF color = gt_wvt_Color( wvt, wvt->gt->colors[0] >> 4 );

   if( back != GT_RGB_DEFAULT )
      color = RGB( ( back >> 16 ) & 0xFF, ( back >> 8 ) & 0xFF, back & 0xFF );
   SetDCBrushColor( hdc, color );
   FillRect( hdc, paint, ( HBRUSH )GetStockObject( DC_BRUSH ) );
}

/* Programs use logical pixels of 1/96 inch, while the window and the
   canvas have the pixels of the monitor, so text stays sharp on a scaled display. */
static int gt_wvt_ToPixel( GT_WVT *wvt, double logical )
{
   return ( int )floor( logical * wvt->dpi / 96.0 );
}

/* sizes in pixels of the window to logical sizes, rounded */
static int gt_wvt_ToLogical( GT_WVT *wvt, double pixel )
{
   return ( int )floor( pixel * 96.0 / wvt->dpi + 0.5 );
}

/* The canvas (graphics, the clip, GfxText and the screen size) is measured in logical cells: a cell
   has GT_FONTWIDTH x GT_FONTSIZE logical pixels, so graphics meet the
   text cells exactly also on a scaled display. */
static int gt_wvt_CellLogical( GT_WVT *wvt, int vertical )
{
   return MAX( gt_wvt_ToLogical( wvt, IIF( vertical, wvt->cellSize.y, wvt->cellSize.x ) ), 1 );
}

static int gt_wvt_CanvasToPixel( GT_WVT *wvt, double logical, int vertical )
{
   int cell = IIF( vertical, wvt->cellSize.y, wvt->cellSize.x );

   return ( int )floor( logical * cell / gt_wvt_CellLogical( wvt, vertical ) );
}

static int gt_wvt_CanvasToLogical( GT_WVT *wvt, double pixel, int vertical )
{
   int cell = IIF( vertical, wvt->cellSize.y, wvt->cellSize.x );

   return ( int )floor( pixel * gt_wvt_CellLogical( wvt, vertical ) / cell + 0.5 );
}

static void gt_wvt_DestroyCanvas( GT_WVT *wvt )
{
   if( wvt->canvasDc )
   {
      SelectObject( wvt->canvasDc, wvt->canvasOld );
      SelectObject( wvt->canvasDc, GetStockObject( SYSTEM_FONT ) );
      DeleteDC( wvt->canvasDc );
      DeleteObject( wvt->canvasBitmap );
      wvt->canvasDc = NULL;
      wvt->canvasBitmap = NULL;
      wvt->pixels = NULL;
   }
}

/* Replaces the cell font; the canvas holding the old font is released first. */
static void gt_wvt_SetFont( GT_WVT *wvt, HFONT font )
{
   if( font != wvt->font )
   {
      gt_wvt_DestroyCanvas( wvt );
      if( wvt->font )
         DeleteObject( wvt->font );
      wvt->font = font;
   }
}

/* A new canvas has the current grid size and an empty screen; text is repainted, graphics are lost. */
static void gt_wvt_CreateCanvas( GT_WVT *wvt )
{
   BITMAPINFO bmi;
   HDC        hdc;
   void      *bits = NULL;
   int        width = wvt->cols * wvt->cellSize.x;
   int        height = wvt->rows * wvt->cellSize.y;
   uint32_t   bg;
   size_t     i, count;

   gt_wvt_DestroyCanvas( wvt );

   memset( &bmi, 0, sizeof( bmi ) );
   bmi.bmiHeader.biSize = sizeof( BITMAPINFOHEADER );
   bmi.bmiHeader.biWidth = width;
   bmi.bmiHeader.biHeight = -height;
   bmi.bmiHeader.biPlanes = 1;
   bmi.bmiHeader.biBitCount = 32;
   bmi.bmiHeader.biCompression = BI_RGB;

   hdc = GetDC( wvt->window );
   wvt->canvasDc = CreateCompatibleDC( hdc );
   wvt->canvasBitmap = CreateDIBSection( hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0 );
   ReleaseDC( wvt->window, hdc );

   wvt->canvasOld = SelectObject( wvt->canvasDc, wvt->canvasBitmap );
   wvt->pixels = ( uint32_t * )bits;
   wvt->canvasWidth = width;
   wvt->canvasHeight = height;
   SelectObject( wvt->canvasDc, wvt->font );
   SetTextAlign( wvt->canvasDc, TA_LEFT );
   SetTextCharacterExtra( wvt->canvasDc, 0 );

   bg = ( ( uint32_t )wvt->colors[0][0] << 16 ) | ( ( uint32_t )wvt->colors[0][1] << 8 ) | wvt->colors[0][2];
   count = ( size_t )width * height;
   for( i = 0; i < count; ++i )
      wvt->pixels[i] = bg;

   wvt->clipTop = 0;
   wvt->clipLeft = 0;
   wvt->clipBottom = gt_wvt_CanvasToLogical( wvt, height, 1 ) - 1; /* the clip is in logical pixels */
   wvt->clipRight = gt_wvt_CanvasToLogical( wvt, width, 0 ) - 1;
   wvt->clipOn = 1;
   wvt->resized = 1;
   GTSELF_EXPOSEAREA( wvt->gt, 0, 0, wvt->rows - 1, wvt->cols - 1 );
   InvalidateRect( wvt->window, NULL, FALSE );
}

static void gt_wvt_InvalidateCanvas( GT_WVT *wvt )
{
   RECT rect = { wvt->marginLeft, wvt->marginTop, wvt->marginLeft + wvt->canvasWidth,
                 wvt->marginTop + wvt->canvasHeight };

   InvalidateRect( wvt->window, &rect, FALSE );
}

/* ---------------------------------------------------------------------------------------------
   Font, coordinates and caret
   --------------------------------------------------------------------------------------------- */

static HFONT gt_wvt_GetFont( const wchar_t *face, int height, int width, int weight, int quality )
{
   if( height > 0 )
   {
      LOGFONTW logfont;

      memset( &logfont, 0, sizeof( logfont ) );
      logfont.lfWeight = weight;
      logfont.lfCharSet = DEFAULT_CHARSET;
      logfont.lfQuality = ( BYTE )quality;
      logfont.lfPitchAndFamily = FIXED_PITCH | FF_MODERN; /* all mapping depends on fixed width fonts */
      logfont.lfHeight = height;
      logfont.lfWidth = IIF( width < 0, -width, width );
      wcsncpy( logfont.lfFaceName, face, LF_FACESIZE - 1 );
      return CreateFontIndirectW( &logfont );
   }

   return ( HFONT )GetStockObject( OEM_FIXED_FONT );
}

static RECT gt_wvt_GetXYFromColRowRect( GT_WVT *wvt, RECT colrow )
{
   RECT xy;

   xy.left = colrow.left * wvt->cellSize.x + wvt->marginLeft;
   xy.top = colrow.top * wvt->cellSize.y + wvt->marginTop;
   xy.right = ( colrow.right + 1 ) * wvt->cellSize.x + wvt->marginLeft;
   xy.bottom = ( colrow.bottom + 1 ) * wvt->cellSize.y + wvt->marginTop;

   return xy;
}

static RECT gt_wvt_GetColRowFromXYRect( GT_WVT *wvt, RECT xy )
{
   RECT colrow;

   if( wvt->maximized )
   {
      xy.left = MAX( xy.left - wvt->marginLeft, 0 );
      xy.right = MAX( xy.right - wvt->marginLeft, 0 );
      xy.top = MAX( xy.top - wvt->marginTop, 0 );
      xy.bottom = MAX( xy.bottom - wvt->marginTop, 0 );
   }

   colrow.left = xy.left / wvt->cellSize.x;
   colrow.top = xy.top / wvt->cellSize.y;
   /* a rectangle exactly overlapping characters ends in the previous cell */
   colrow.right = xy.right / wvt->cellSize.x - IIF( xy.right % wvt->cellSize.x, 0, 1 );
   colrow.bottom = xy.bottom / wvt->cellSize.y - IIF( xy.bottom % wvt->cellSize.y, 0, 1 );

   return colrow;
}

static void gt_wvt_UpdateCursor( GT_WVT *wvt )
{
   int  row, col, style, caretSize;
   RECT rect;

   if( !wvt->window )
      return;

   GTSELF_GETSCRCURSOR( wvt->gt, &row, &col, &style );

   if( row < 0 || col < 0 || row >= wvt->rows || col >= wvt->cols )
      caretSize = 0;
   else
   {
      switch( style )
      {
         case SC_INSERT: caretSize = wvt->cellSize.y >> 1; break;
         case SC_SPECIAL1: caretSize = wvt->cellSize.y; break;
         case SC_SPECIAL2: caretSize = -( wvt->cellSize.y >> 1 ); break;
         case SC_NORMAL: caretSize = MAX( ( wvt->cellSize.y >> 2 ) - 1, 1 ); break;
         default: caretSize = 0; break;
      }
   }

   if( caretSize == 0 || !wvt->caretFocus )
      SetRectEmpty( &rect );
   else
   {
      rect.left = col * wvt->cellSize.x + wvt->marginLeft;
      rect.top = row * wvt->cellSize.y + wvt->marginTop + IIF( caretSize > 0, wvt->cellSize.y - caretSize, 0 );
      rect.right = rect.left + wvt->cellSize.x;
      rect.bottom = rect.top + IIF( caretSize > 0, caretSize, -caretSize );
   }

   if( EqualRect( &rect, &wvt->caretRect ) )
      return;

   /* a moved or changed cursor is shown at once and blinks again from the start */
   if( !IsRectEmpty( &wvt->caretRect ) )
      InvalidateRect( wvt->window, &wvt->caretRect, FALSE );
   wvt->caretRect = rect;
   wvt->caretOn = 1;
   if( IsRectEmpty( &rect ) )
      KillTimer( wvt->window, GT_WVT_CARET_TIMER );
   else
   {
      InvalidateRect( wvt->window, &rect, FALSE );
      if( wvt->caretBlink == 0 )
         KillTimer( wvt->window, GT_WVT_CARET_TIMER );
      else
         SetTimer( wvt->window, GT_WVT_CARET_TIMER, ( UINT )wvt->caretBlink, NULL );
   }
}

static void gt_wvt_AddKey( GT_WVT *wvt, int key )
{
   int pos = wvt->keyIn;

   if( wvt->keyIn != wvt->keyOut && INKEY_ISMOUSEPOS( key ) && INKEY_ISMOUSEPOS( wvt->keys[wvt->keyLast] ) )
   {
      wvt->keys[wvt->keyLast] = key;
      return;
   }

   /* when the buffer is full a new event overwrites the last one */
   wvt->keys[wvt->keyLast = pos] = key;
   if( ++pos >= GT_WVT_KEY_QUEUE_SIZE )
      pos = 0;
   if( pos != wvt->keyOut )
      wvt->keyIn = pos;
}

/* ---------------------------------------------------------------------------------------------
   Window size
   --------------------------------------------------------------------------------------------- */

static void gt_wvt_ResizeFromWindow( GT_WVT *wvt )
{
   RECT ci;

   wvt->maximized = IsZoomed( wvt->window );

   GetClientRect( wvt->window, &ci );

   if( ci.bottom > 0 )
   {
      int oldCentred = wvt->centred;

      wvt->centred = 0;
      wvt->gt->funcs->SetMode( wvt->gt, ci.bottom / wvt->cellSize.y, ci.right / wvt->cellSize.x );
      wvt->centred = oldCentred;
   }
}

static void gt_wvt_FitSize( GT_WVT *wvt )
{
   RECT wi, ci;
   int  maxWidth, maxHeight, borderWidth, borderHeight, left, top;
   int  fontHeight, fontWidth;
   int  i = 0, j = 0, calcWidth = 0, calcHeight = 0;

   wvt->maximized = IsZoomed( wvt->window );

   GetClientRect( wvt->window, &ci );
   GetWindowRect( wvt->window, &wi );

   borderWidth = ( wi.right - wi.left ) - ci.right;
   borderHeight = ( wi.bottom - wi.top ) - ci.bottom;

   maxWidth = ci.right;
   maxHeight = ci.bottom;

   left = wi.left;
   top = wi.top;

   fontHeight = maxHeight / wvt->rows;
   fontWidth = maxWidth / wvt->cols;

   for( ;; )
   {
      HFONT font = gt_wvt_GetFont( wvt->fontFace, fontHeight, fontWidth, wvt->fontWeight, wvt->fontQuality );

      if( font )
      {
         HDC        hdc;
         HFONT      oldFont;
         int        width, height;
         TEXTMETRIC tm;

         hdc = GetDC( wvt->window );
         oldFont = ( HFONT )SelectObject( hdc, font );
         SetTextCharacterExtra( hdc, 0 );
         GetTextMetrics( hdc, &tm );
         SelectObject( hdc, oldFont );
         ReleaseDC( wvt->window, hdc );

         width = tm.tmAveCharWidth * wvt->cols;
         height = tm.tmHeight * wvt->rows;

         if( width <= maxWidth && height <= maxHeight && tm.tmAveCharWidth >= 4 && tm.tmHeight >= 8 )
         {
            gt_wvt_SetFont( wvt, font );
            wvt->fontHeight = tm.tmHeight;
            wvt->fontWidth = tm.tmAveCharWidth;
            wvt->cellSize.x = tm.tmAveCharWidth;
            wvt->cellSize.y = tm.tmHeight;

            width = wvt->cellSize.x * wvt->cols + borderWidth;
            height = wvt->cellSize.y * wvt->rows + borderHeight;

            if( wvt->maximized )
            {
               /* the grid stays in the top left corner, as in every GT */
               wvt->marginLeft = 0;
               wvt->marginTop = 0;
            }
            else
            {
               wvt->marginLeft = 0;
               wvt->marginTop = 0;
               if( wvt->sizeStep && ( wi.right - wi.left != width || wi.bottom - wi.top != height ) )
                  SetWindowPos( wvt->window, NULL, left, top, width, height, SWP_NOZORDER );
            }

            gt_wvt_UpdateCursor( wvt );

            gt_wvt_CreateCanvas( wvt );
         }
         else
         {
            /* "Courier New" does not scale linearly: some heights work only with a slightly
               smaller width, so the font size is adjusted and the font is created again */
            DeleteObject( font );

            if( calcWidth == 0 && calcHeight == 0 )
            {
               calcWidth = fontWidth;
               calcHeight = fontHeight;
            }

            if( i == j )
            {
               j = 0;
               i++;
            }
            else if( i > j )
            {
               j++;
               if( j == i )
                  i = 0;
            }
            else
               i++;

            fontWidth = calcWidth - i;
            fontHeight = calcHeight - j;

            if( fontWidth < 4 || fontHeight < 8 )
            {
               width = wvt->cellSize.x * wvt->cols + borderWidth;
               height = wvt->cellSize.y * wvt->rows + borderHeight;
               SetWindowPos( wvt->window, NULL, left, top, width, height, SWP_NOZORDER );
               break;
            }

            continue;
         }
      }

      break;
   }
}

static void gt_wvt_ResetWindowSize( GT_WVT *wvt, HFONT font )
{
   HDC        hdc;
   HFONT      oldFont;
   int        height, width;
   RECT       wi, ci;
   TEXTMETRIC tm;

   if( !wvt->font || font )
   {
      if( !font )
         font = gt_wvt_GetFont( wvt->fontFace, wvt->fontHeight, wvt->fontWidth, wvt->fontWeight, wvt->fontQuality );
      gt_wvt_SetFont( wvt, font );
   }

   hdc = GetDC( wvt->window );
   oldFont = ( HFONT )SelectObject( hdc, wvt->font );
   GetTextMetrics( hdc, &tm );
   SetTextCharacterExtra( hdc, 0 ); /* no extra char spacing even if bold */
   SelectObject( hdc, oldFont );
   ReleaseDC( wvt->window, hdc );

   wvt->cellSize.x = IIF( wvt->fontWidth < 0, -wvt->fontWidth, tm.tmAveCharWidth );
   wvt->cellSize.y = tm.tmHeight;

   /* resize the window to get the specified number of rows and columns */
   GetWindowRect( wvt->window, &wi );
   GetClientRect( wvt->window, &ci );

   height = wvt->cellSize.y * wvt->rows + ( wi.bottom - wi.top - ci.bottom );
   width = wvt->cellSize.x * wvt->cols + ( wi.right - wi.left - ci.right );

   if( wvt->maximized )
   {
      /* the grid stays in the top left corner, as in every GT */
      wvt->marginLeft = 0;
      wvt->marginTop = 0;
   }
   else
   {
      RECT workArea;

      wvt->marginLeft = 0;
      wvt->marginTop = 0;

      if( wvt->centred && SystemParametersInfoW( SPI_GETWORKAREA, 0, &workArea, 0 ) )
      {
         int recenter = 0;
         int move;

         if( width > workArea.right - workArea.left )
         {
            /* the window is wider than the work area: fit it */
            width = workArea.right - workArea.left;
            recenter = 1;
         }

         if( height > workArea.bottom - workArea.top )
         {
            height = workArea.bottom - workArea.top;
            recenter = 1;
         }

         move = recenter || wi.left != wvt->newX || wi.top != wvt->newY;
         if( workArea.left + width > workArea.right || workArea.top + height > workArea.bottom )
            move = 1;
         if( move )
         {
            wi.left = workArea.left + ( ( workArea.right - workArea.left - width ) / 2 );
            wi.top = workArea.top + ( ( workArea.bottom - workArea.top - height ) / 2 );
         }

         if( wvt->resizeMode == GT_RESIZEMODE_ROWS )
         {
            wvt->resizeMode = GT_RESIZEMODE_FONT;
            SetWindowPos( wvt->window, NULL, wi.left, wi.top, width, height, SWP_NOZORDER );
            wvt->resizeMode = GT_RESIZEMODE_ROWS;
         }
         else
            SetWindowPos( wvt->window, NULL, wi.left, wi.top, width, height, SWP_NOZORDER );

         if( recenter )
         {
            GetWindowRect( wvt->window, &wi );
            width = wi.right - wi.left;
            height = wi.bottom - wi.top;
            wi.left = workArea.left + ( ( workArea.right - workArea.left - width ) / 2 );
            wi.top = workArea.top + ( ( workArea.bottom - workArea.top - height ) / 2 );
            SetWindowPos( wvt->window, NULL, wi.left, wi.top, width, height, SWP_NOSIZE | SWP_NOZORDER );
         }
      }
      else if( wvt->sizeStep )
         /* the user resized the window: it follows whole cells without moving its left top origin */
         SetWindowPos( wvt->window, NULL, wi.left, wi.top, width, height, SWP_NOZORDER );
   }

   gt_wvt_CreateCanvas( wvt );

   gt_wvt_UpdateCursor( wvt );
}

static int gt_wvt_SetWindowSize( GT_WVT *wvt, int rows, int cols )
{
   if( !GTSELF_RESIZE( wvt->gt, rows, cols ) )
      return 0;

   if( wvt->window && ( rows != wvt->rows || cols != wvt->cols ) )
      gt_wvt_AddKey( wvt, K_RESIZE );

   wvt->rows = rows;
   wvt->cols = cols;

   return 1;
}

static int gt_wvt_InitWindow( GT_WVT *wvt, int row, int col, HFONT font )
{
   int result = gt_wvt_SetWindowSize( wvt, row, col );

   gt_wvt_ResetWindowSize( wvt, font );

   return result;
}

static void gt_wvt_SetMousePos( GT_WVT *wvt, int row, int col )
{
   wvt->mousePos.y = row;
   wvt->mousePos.x = col;
}

static int gt_wvt_KeyFlags( void )
{
   int flags = 0;

   if( GetKeyState( VK_SHIFT ) & 0x8000 )
      flags |= KF_SHIFT;
   if( GetKeyState( VK_CONTROL ) & 0x8000 )
      flags |= KF_CTRL;
   if( GetKeyState( VK_LMENU ) & 0x8000 )
      flags |= KF_ALT;
   if( GetKeyState( VK_RMENU ) & 0x8000 )
      flags |= GT_WVT_KF_ALTGR;

   return flags;
}

static int gt_wvt_UpdateKeyFlags( int flags )
{
   if( flags & GT_WVT_KF_ALTGR )
   {
      flags |= KF_ALT;
      flags &= ~GT_WVT_KF_ALTGR;
   }

   return flags;
}

static void gt_wvt_SetCloseButton( GT_WVT *wvt )
{
   HMENU sysMenu = GetSystemMenu( wvt->window, FALSE );
   UINT  state = IIF( wvt->closeMode < 2, MF_ENABLED, MF_GRAYED );

   if( sysMenu )
      EnableMenuItem( sysMenu, SC_CLOSE, MF_BYCOMMAND | state );
}

/* ---------------------------------------------------------------------------------------------
   Window procedure and window creation
   --------------------------------------------------------------------------------------------- */

static LRESULT CALLBACK gt_wvt_WndProc( HWND window, UINT message, WPARAM wParam, LPARAM lParam )
{
   GT_WVT *wvt = NULL;
   int    remaining = gt_wvt_windowCount, pos;

   for( pos = 0; remaining && pos < GT_WVT_MAX_WINDOWS; ++pos )
   {
      if( gt_wvt_windows[pos] )
      {
         if( gt_wvt_windows[pos]->window == window )
         {
            wvt = gt_wvt_windows[pos];
            break;
         }
         --remaining;
      }
   }

   if( !wvt && message == WM_CREATE )
   {
      wvt = ( GT_WVT * )( ( LPCREATESTRUCT )lParam )->lpCreateParams;
      if( wvt && gt_wvt_windows[wvt->number] == wvt )
         wvt->window = window;
      else
         wvt = NULL;
   }

   if( wvt )
   {
      switch( message )
      {
         case WM_CREATE:
         {
            /* the window may open on a monitor with another DPI than the system */
            int dpi = ( int )GetDpiForWindow( window );

            wvt->fontHeight = MulDiv( wvt->fontHeight, dpi, wvt->dpi );
            wvt->fontWidth = MulDiv( wvt->fontWidth, dpi, wvt->dpi );
            wvt->dpi = dpi;
            return IIF( gt_wvt_InitWindow( wvt, wvt->rows, wvt->cols, NULL ), 0, -1 );
         }

         case WM_DPICHANGED:
         {
            /* moved to a monitor with another DPI: the font follows the monitor and the window
            keeps its rows and columns at the position Windows suggests; a new canvas is made
            for the new font, as for GT_FONTSIZE */
            const RECT    *suggested = ( const RECT * )lParam;
            const wchar_t *face = wvt->fontFace;
            int            centre = wvt->centred, sizeStep = wvt->sizeStep;
            UINT           flags = SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE;
            HFONT          font;

            wvt->fontHeight = MulDiv( wvt->fontHeight, HIWORD( wParam ), wvt->dpi );
            wvt->fontWidth = MulDiv( wvt->fontWidth, HIWORD( wParam ), wvt->dpi );
            wvt->dpi = HIWORD( wParam );
            wvt->centred = 0;
            wvt->sizeStep = 1;
            SetWindowPos( window, NULL, suggested->left, suggested->top, 0, 0, flags );
            font = gt_wvt_GetFont( face, wvt->fontHeight, wvt->fontWidth, wvt->fontWeight, wvt->fontQuality );
            gt_wvt_ResetWindowSize( wvt, font );
            wvt->centred = centre;
            wvt->sizeStep = sizeStep;
            return 0;
         }

         case WM_PAINT:
         {
            /* the canvas is copied to the window; the area outside the canvas takes the program background */
            PAINTSTRUCT ps;
            HDC         hdc = BeginPaint( window, &ps );
            int         saved = SaveDC( hdc );
            int         right = wvt->marginLeft + wvt->canvasWidth;
            int         bottom = wvt->marginTop + wvt->canvasHeight;

            if( wvt->canvasDc )
               ExcludeClipRect( hdc, wvt->marginLeft, wvt->marginTop, right, bottom );
            gt_wvt_FillEdges( wvt, hdc, &ps.rcPaint );
            RestoreDC( hdc, saved );

            if( wvt->canvasDc )
            {
               int width = ps.rcPaint.right - ps.rcPaint.left;
               int height = ps.rcPaint.bottom - ps.rcPaint.top;
               int sourceX = ps.rcPaint.left - wvt->marginLeft;
               int sourceY = ps.rcPaint.top - wvt->marginTop;

               GdiFlush();
               BitBlt( hdc, ps.rcPaint.left, ps.rcPaint.top, width, height, wvt->canvasDc, sourceX, sourceY, SRCCOPY );
            }

            /* the cursor inverts the cell part it covers, like the Windows caret did */
            if( wvt->caretOn && !IsRectEmpty( &wvt->caretRect ) )
            {
               const RECT *caret = &wvt->caretRect;
               int         width = caret->right - caret->left;
               int         height = caret->bottom - caret->top;

               PatBlt( hdc, caret->left, caret->top, width, height, DSTINVERT );
            }

            EndPaint( window, &ps );
            return 0;
         }

         case WM_ERASEBKGND: return 1;

         case WM_SETFOCUS:
            wvt->caretFocus = 1;
            gt_wvt_UpdateCursor( wvt );
            return 0;

         case WM_KILLFOCUS:
            wvt->caretFocus = 0;
            gt_wvt_UpdateCursor( wvt );
            return 0;

         case WM_CAPTURECHANGED:
            if( wvt->marking && ( HWND )lParam != window )
            {
               wvt->markStarted = 0;
               wvt->marking = 0;
               wvt->skipUp = 1;
               RedrawWindow( window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW );
            }
            return 0;

         case WM_TIMER:
            if( wParam == GT_WVT_CARET_TIMER )
            {
               wvt->caretOn = !wvt->caretOn;
               InvalidateRect( window, &wvt->caretRect, FALSE );
               return 0;
            }
            break;

         case WM_KEYDOWN:
         case WM_SYSKEYDOWN:
         {
            int key = 0, flags = gt_wvt_KeyFlags(), keypad = 0;

            wvt->ignoreSysChar = 0;
            switch( wParam )
            {
               case VK_BACK:
                  wvt->ignoreSysChar = 1;
                  key = KX_BS;
                  break;
               case VK_TAB:
                  wvt->ignoreSysChar = 1;
                  key = KX_TAB;
                  break;
               case VK_RETURN:
                  wvt->ignoreSysChar = 1;
                  if( wvt->altEnter && ( flags & KF_ALT ) != 0 )
                     gt_wvt_SetFullscreen( wvt->gt );
                  else
                  {
                     key = KX_ENTER;
                     if( lParam & GT_WVT_EXTKEY_FLAG )
                        flags |= KF_KEYPAD;
                  }
                  break;
               case VK_ESCAPE:
                  wvt->ignoreSysChar = 1;
                  key = KX_ESC;
                  break;

               case VK_PRIOR: keypad = KX_PGUP; break;
               case VK_NEXT: keypad = KX_PGDN; break;
               case VK_END: keypad = KX_END; break;
               case VK_HOME: keypad = KX_HOME; break;
               case VK_LEFT: keypad = KX_LEFT; break;
               case VK_UP: keypad = KX_UP; break;
               case VK_RIGHT: keypad = KX_RIGHT; break;
               case VK_DOWN: keypad = KX_DOWN; break;
               case VK_INSERT: keypad = KX_INS; break;
               case VK_DELETE:
                  key = KX_DEL;
                  if( ( lParam & GT_WVT_EXTKEY_FLAG ) == 0 )
                     flags |= KF_KEYPAD;
                  break;

               case VK_F1:
               case VK_F2:
               case VK_F3:
               case VK_F4:
               case VK_F5:
               case VK_F6:
               case VK_F7:
               case VK_F8:
               case VK_F9:
               case VK_F10:
               case VK_F11:
               case VK_F12: key = KX_F1 + ( int )( wParam - VK_F1 ); break;

               case VK_SNAPSHOT: key = KX_PRTSCR; break;
               case VK_CANCEL:
                  if( ( lParam & GT_WVT_EXTKEY_FLAG ) == 0 )
                     break;
                  flags |= KF_CTRL;
                  /* fallthrough */
               case VK_PAUSE:
                  wvt->ignoreSysChar = 1;
                  key = KX_PAUSE;
                  break;

               case VK_CLEAR: keypad = KX_CENTER; break;

               case VK_NUMPAD0:
               case VK_NUMPAD1:
               case VK_NUMPAD2:
               case VK_NUMPAD3:
               case VK_NUMPAD4:
               case VK_NUMPAD5:
               case VK_NUMPAD6:
               case VK_NUMPAD7:
               case VK_NUMPAD8:
               case VK_NUMPAD9:
                  if( flags & KF_CTRL )
                  {
                     wvt->ignoreSysChar = 1;
                     key = ( int )wParam - VK_NUMPAD0 + '0';
                  }
                  else if( flags == KF_ALT || flags == GT_WVT_KF_ALTGR )
                     flags = 0; /* for ALT + <ASCII_VALUE_FROM_KEYPAD> */
                  flags |= KF_KEYPAD;
                  break;
               case VK_DECIMAL:
               case VK_SEPARATOR:
                  flags |= KF_KEYPAD;
                  if( flags & KF_CTRL )
                  {
                     wvt->ignoreSysChar = 1;
                     key = '.';
                  }
                  break;

               case VK_DIVIDE:
                  flags |= KF_KEYPAD;
                  if( flags & KF_CTRL )
                     key = '/';
                  break;
               case VK_MULTIPLY:
                  flags |= KF_KEYPAD;
                  if( flags & KF_CTRL )
                     key = '*';
                  break;
               case VK_SUBTRACT:
                  flags |= KF_KEYPAD;
                  if( flags & KF_CTRL )
                     key = '-';
                  break;
               case VK_ADD:
                  flags |= KF_KEYPAD;
                  if( flags & KF_CTRL )
                     key = '+';
                  break;
               case VK_OEM_2:
                  if( ( flags & KF_CTRL ) != 0 && ( flags & KF_SHIFT ) != 0 )
                     key = '?';
                  break;
               case VK_APPS: key = K_MENU; break;
            }
            if( keypad != 0 )
            {
               key = keypad;
               if( ( lParam & GT_WVT_EXTKEY_FLAG ) == 0 )
               {
                  if( flags == KF_ALT || flags == GT_WVT_KF_ALTGR )
                     flags = key = 0; /* for ALT + <ASCII_VALUE_FROM_KEYPAD> */
                  else
                     flags |= KF_KEYPAD;
               }
            }
            wvt->keyFlags = flags;
            if( key != 0 && key != K_MENU )
               key = INKEY_NEW_KEY( key, gt_wvt_UpdateKeyFlags( flags ) );
            if( key != 0 )
               gt_wvt_AddKey( wvt, key );
            return 0;
         }

         case WM_CHAR:
         case WM_SYSCHAR:
         {
            int key = 0, flags = wvt->keyFlags;
            int altGr;

            altGr = ( ( flags & KF_CTRL ) != 0 && ( flags & KF_ALT ) != 0 ) || ( flags & GT_WVT_KF_ALTGR ) != 0;
            if( message == WM_CHAR && altGr )
               /* workaround for AltGr and some German and Italian keyboards */
               flags &= ~( KF_CTRL | KF_ALT | GT_WVT_KF_ALTGR );
            flags = gt_wvt_UpdateKeyFlags( flags );

            if( !wvt->ignoreSysChar )
            {
               key = ( int )wParam;

               if( ( flags & KF_CTRL ) != 0 && key >= 0 && key < 32 )
                  key = INKEY_NEW_KEY( key + 'A' - 1, flags );
               else if( key >= 0xDC00 && key <= 0xDFFF )
                  /* the low surrogate follows a high surrogate reported as U+FFFD */
                  key = 0;
               else
               {
                  if( message == WM_SYSCHAR && ( flags & KF_ALT ) != 0 )
                  {
                     int scan = HIWORD( lParam ) & 0xFF;
                     int lower = key | 0x20;
                     int swapped = ( scan == 21 || scan == 44 ) && ( lower == 'y' || lower == 'z' );

                     /* Y and Z swap places on some keyboards, so the typed letter is kept */
                     if( scan < ( int )sizeof( gt_wvt_scanKeys ) && gt_wvt_scanKeys[scan] && !swapped )
                        key = gt_wvt_scanKeys[scan];
                  }

                  /* extended input stores one Unicode value in 16 bits */
                  if( key >= 0xD800 && key <= 0xDBFF )
                     key = 0xFFFD;

                  if( key < 127 && ( flags & ( KF_CTRL | KF_ALT ) ) )
                     key = INKEY_NEW_KEY( key, flags );
                  else
                     key = INKEY_NEW_UNICODEF( key, flags );
               }
            }
            wvt->ignoreSysChar = 0;
            if( key != 0 )
               gt_wvt_AddKey( wvt, key );
            return 0;
         }

         case WM_RBUTTONDOWN:
         case WM_LBUTTONDOWN:
         case WM_RBUTTONUP:
         case WM_LBUTTONUP:
         case WM_RBUTTONDBLCLK:
         case WM_LBUTTONDBLCLK:
         case WM_MBUTTONDOWN:
         case WM_MBUTTONUP:
         case WM_MBUTTONDBLCLK:
         case WM_MOUSEMOVE:
         case WM_MOUSEWHEEL:
         {
            int   keyCode = 0;
            POINT xy;

            xy.x = ( short )LOWORD( lParam );
            xy.y = ( short )HIWORD( lParam );

            if( message == WM_MOUSEWHEEL )
               ScreenToClient( window, &xy );

            /* cells stay inside the screen and every change of the pixel position
            wakes pixel consumers; the queue merges consecutive position events */
            if( !wvt->marking && wvt->mouseOn )
            {
               int mouseX = xy.x - wvt->marginLeft;
               int mouseY = xy.y - wvt->marginTop;
               int pixelChg = mouseX != wvt->mouseX || mouseY != wvt->mouseY;
               int row = MAX( 0, MIN( mouseY / wvt->cellSize.y, wvt->rows - 1 ) );
               int col = MAX( 0, MIN( mouseX / wvt->cellSize.x, wvt->cols - 1 ) );

               wvt->mouseX = mouseX;
               wvt->mouseY = mouseY;
               gt_wvt_SetMousePos( wvt, row, col );
               if( pixelChg )
                  gt_wvt_AddKey( wvt, INKEY_NEW_MPOS( wvt->mousePos.x, wvt->mousePos.y ) );
            }

            switch( message )
            {
               case WM_LBUTTONDBLCLK: keyCode = K_LDBLCLK; break;

               case WM_RBUTTONDBLCLK: keyCode = K_RDBLCLK; break;

               case WM_LBUTTONDOWN:
                  /* "Mark" from the system menu, or Shift and the left button when GT_SELECTCOPY is
               on starts a selection that is copied when the button is released */
                  wvt->skipUp = 0;
                  if( wvt->markStarted || ( wvt->selectCopy && ( GetKeyState( VK_SHIFT ) & 0x8000 ) != 0 ) )
                  {
                     wvt->marking = 1;
                     SetCapture( window );

                     wvt->selectionNew.left = xy.x;
                     wvt->selectionNew.top = xy.y;
                     wvt->selectionNew.right = xy.x;
                     wvt->selectionNew.bottom = xy.y;

                     SetRectEmpty( &wvt->selectionOld );
                     return 0;
                  }
                  keyCode = K_LBUTTONDOWN;
                  break;

               case WM_RBUTTONDOWN: keyCode = K_RBUTTONDOWN; break;

               case WM_RBUTTONUP: keyCode = K_RBUTTONUP; break;

               case WM_LBUTTONUP:
                  if( wvt->marking )
                  {
                     wchar_t *buffer;
                     size_t   n = 0;
                     size_t   count;
                     int      row, col;
                     RECT     rect;

                     wvt->markStarted = 0;
                     wvt->marking = 0;
                     ReleaseCapture();

                     RedrawWindow( window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW );

                     /* the marked cells go to the clipboard, one line per row */
                     rect.left = MIN( wvt->selectionNew.left, wvt->selectionNew.right );
                     rect.top = MIN( wvt->selectionNew.top, wvt->selectionNew.bottom );
                     rect.right = MAX( wvt->selectionNew.left, wvt->selectionNew.right );
                     rect.bottom = MAX( wvt->selectionNew.top, wvt->selectionNew.bottom );
                     rect = gt_wvt_GetColRowFromXYRect( wvt, rect );

                     count = ( size_t )( rect.bottom - rect.top + 1 ) * ( rect.right - rect.left + 1 + 2 ) + 1;
                     buffer = ( wchar_t * )xgrab( count * sizeof( wchar_t ) );

                     for( row = rect.top; row <= rect.bottom; row++ )
                     {
                        for( col = rect.left; col <= rect.right; col++ )
                        {
                           int      color;
                           uint8_t  attr;
                           uint16_t character;

                           if( !GTSELF_GETSCRCHAR( wvt->gt, row, col, &color, &attr, &character ) )
                              break;
                           buffer[n++] = ( wchar_t )character;
                        }
                        if( rect.top < rect.bottom )
                        {
                           buffer[n++] = L'\r';
                           buffer[n++] = L'\n';
                        }
                     }

                     if( n > 0 )
                     {
                        size_t utf8Length;
                        char  *utf8 = utf16ToUtf8Alloc( ( const uint16_t * )buffer, n, &utf8Length );

                        gt_wvt_SetClipboard( utf8, utf8Length );
                        xfree( utf8 );
                     }
                     xfree( buffer );
                     return 0;
                  }
                  if( wvt->skipUp )
                  {
                     /* the release of a selection cancelled by GT_SELECTCOPY */
                     wvt->skipUp = 0;
                     return 0;
                  }
                  keyCode = K_LBUTTONUP;
                  break;

               case WM_MBUTTONDOWN: keyCode = K_MBUTTONDOWN; break;

               case WM_MBUTTONUP: keyCode = K_MBUTTONUP; break;

               case WM_MBUTTONDBLCLK: keyCode = K_MDBLCLK; break;

               case WM_MOUSEMOVE:
                  if( wvt->marking )
                  {
                     RECT rect;

                     wvt->selectionNew.right = xy.x;
                     wvt->selectionNew.bottom = xy.y;

                     rect.left = MIN( wvt->selectionNew.left, wvt->selectionNew.right );
                     rect.top = MIN( wvt->selectionNew.top, wvt->selectionNew.bottom );
                     rect.right = MAX( wvt->selectionNew.left, wvt->selectionNew.right );
                     rect.bottom = MAX( wvt->selectionNew.top, wvt->selectionNew.bottom );
                     /* out of band coordinates may appear due to margins in maximized mode */
                     rect.left = MAX( rect.left, 0 );
                     rect.top = MAX( rect.top, 0 );
                     rect.right = MIN( rect.right, wvt->cols * wvt->cellSize.x );
                     rect.bottom = MIN( rect.bottom, wvt->rows * wvt->cellSize.y );

                     rect = gt_wvt_GetXYFromColRowRect( wvt, gt_wvt_GetColRowFromXYRect( wvt, rect ) );

                     if( !EqualRect( &rect, &wvt->selectionOld ) )
                     {
                        /* the marked area is inverted on the window only, the canvas keeps the screen */
                        const RECT *old = &wvt->selectionOld;
                        HRGN        rgn1 = CreateRectRgn( old->left, old->top, old->right, old->bottom );
                        HRGN        rgn2 = CreateRectRgn( rect.left, rect.top, rect.right, rect.bottom );
                        HRGN        rgn3 = CreateRectRgn( 0, 0, 0, 0 );

                        if( CombineRgn( rgn3, rgn1, rgn2, RGN_XOR ) != 0 )
                        {
                           HDC hdc = GetDC( window );

                           InvertRgn( hdc, rgn3 );
                           ReleaseDC( window, hdc );
                        }

                        DeleteObject( rgn1 );
                        DeleteObject( rgn2 );
                        DeleteObject( rgn3 );

                        wvt->selectionOld = rect;
                     }
                     return 0;
                  }
                  break;

               case WM_MOUSEWHEEL: keyCode = IIF( ( short )HIWORD( wParam ) > 0, K_MWFORWARD, K_MWBACKWARD ); break;
            }

            if( keyCode != 0 && wvt->mouseOn )
               gt_wvt_AddKey( wvt, INKEY_NEW_MKEY( keyCode, gt_wvt_UpdateKeyFlags( gt_wvt_KeyFlags() ) ) );
            return 0;
         }

         case WM_QUERYENDSESSION: /* we can shut down or log off */ return 1;

         case WM_ENDSESSION: /* shutdown started */
            /* a quit cannot unwind through the window procedure; it is raised by the message loop */
            if( wParam )
               wvt->quitRequested = 1;
            return 0;

         case WM_CLOSE: /* the close button or the system menu */
            if( wvt->closeMode == 0 )
               wvt->quitRequested = 1;
            else if( wvt->closeMode == 1 )
               gt_wvt_AddKey( wvt, K_CLOSE );
            return 0;

         case WM_ACTIVATE:
            gt_wvt_AddKey( wvt, IIF( LOWORD( wParam ) == WA_INACTIVE, K_LOSTFOCUS, K_GOTFOCUS ) );
            return 0;

         case WM_ENTERSIZEMOVE: wvt->resizing = 1; return 0;

         case WM_EXITSIZEMOVE:
            wvt->resizing = 0;
            if( wvt->sizing )
            {
               /* the user was resizing, not moving, the window */
               gt_wvt_ResizeFromWindow( wvt );
               wvt->sizing = 0;
            }
            return 0;

         case WM_SIZE:
            /* a frame change that keeps the client area (GT_WINDOWBORDERED) keeps the canvas */
            if( wvt->fullScreen || wParam == SIZE_MINIMIZED )
               return 0;

            if( LOWORD( lParam ) == wvt->lastClient.right && HIWORD( lParam ) == wvt->lastClient.bottom )
               return 0;

            wvt->lastClient.right = LOWORD( lParam );
            wvt->lastClient.bottom = HIWORD( lParam );
            if( wvt->resizing && wvt->resizeMode == GT_RESIZEMODE_ROWS )
            {
               wvt->sizing = 1;
               if( wvt->gt->resizeBlock )
               {
                  int sizeStep = wvt->sizeStep;

                  wvt->sizeStep = 0;
                  gt_wvt_ResizeFromWindow( wvt );
                  wvt->sizeStep = sizeStep;
                  gtResizeNotify( wvt->gt );
               }
            }
            else if( wvt->resizeMode == GT_RESIZEMODE_FONT )
            {
               if( !wvt->sizing )
                  gt_wvt_FitSize( wvt );
            }
            else
            {
               /* the resize came from maximize, restore or another non mouse operation */
               gt_wvt_ResizeFromWindow( wvt );
               gtResizeNotify( wvt->gt );
            }
            return 0;

         case WM_SYSCOMMAND:
            if( wParam == GT_WVT_SYS_EV_MARK )
            {
               wvt->markStarted = 1;
               return 0;
            }
            else if( wParam > GT_WVT_SYS_EV_MARK )
            {
               GTWVT_MENU *menu;

               for( menu = wvt->menu; menu; menu = menu->next )
               {
                  if( ( WPARAM )menu->event == wParam )
                  {
                     gt_wvt_AddKey( wvt, menu->key );
                     return 0;
                  }
               }
            }
            break;
      }
   }

   return DefWindowProcW( window, message, wParam, lParam );
}

static void gt_wvt_PumpEvents( GT_WVT *wvt )
{
   MSG msg;

   while( PeekMessageW( &msg, NULL, 0, 0, PM_REMOVE ) )
   {
      TranslateMessage( &msg );
      DispatchMessageW( &msg );
   }

   if( wvt->quitRequested )
   {
      wvt->quitRequested = 0;
      quitRaise();
   }
}

static void gt_wvt_CreateConsoleWindow( GT_WVT *wvt )
{
   HMENU sysMenu;
   DWORD style = IIF( wvt->resizable, GT_WVT_WS_DEF, GT_WVT_WS_NORESIZE );
   UINT  closeState = IIF( wvt->closeMode < 2, MF_ENABLED, MF_GRAYED );
   int   show;

   if( wvt->window )
      return;

   CreateWindowW( gt_wvt_className, wvt->title, style, 0, 0, CW_USEDEFAULT, CW_USEDEFAULT, NULL, NULL, wvt->instance,
                  wvt );
   if( !wvt->window )
   {
      fputs( "xDev: failed to create WVT window\n", stderr );
      quitRaise();
   }

   if( wvt->icon )
   {
      SendNotifyMessage( wvt->window, WM_SETICON, ICON_SMALL, ( LPARAM )wvt->icon ); /* title bar icon */
      SendNotifyMessage( wvt->window, WM_SETICON, ICON_BIG, ( LPARAM )wvt->icon );   /* task list icon */
   }

   sysMenu = GetSystemMenu( wvt->window, FALSE );
   if( sysMenu )
   {
      GTWVT_MENU *menu;

      /* "Mark" in the system menu starts a console like copy operation */
      AppendMenuW( sysMenu, MF_STRING, GT_WVT_SYS_EV_MARK, wvt->selectCopyText );
      if( !wvt->selectCopy )
         EnableMenuItem( sysMenu, GT_WVT_SYS_EV_MARK, MF_BYCOMMAND | MF_GRAYED );
      EnableMenuItem( sysMenu, SC_CLOSE, MF_BYCOMMAND | closeState );

      for( menu = wvt->menu; menu; menu = menu->next )
         AppendMenuW( sysMenu, MF_STRING, menu->event, menu->name );
   }

   if( wvt->fullScreen )
   {
      wvt->maximized = 0;
      wvt->fullScreen = 0;
      gt_wvt_SetFullscreen( wvt->gt );
   }
   else
   {
      if( wvt->newX >= 0 && wvt->newY >= 0 )
      {
         RECT wi = { 0, 0, 0, 0 };
         int  width, height;

         GetWindowRect( wvt->window, &wi );
         width = wi.right - wi.left;
         height = wi.bottom - wi.top;
         SetWindowPos( wvt->window, NULL, wvt->newX, wvt->newY, width, height, SWP_NOSIZE | SWP_NOZORDER );
      }
      show = IIF( wvt->maximized, SW_SHOWMAXIMIZED, wvt->showCommand );
      ShowWindow( wvt->window, show );
      UpdateWindow( wvt->window );
   }
}

static int gt_wvt_SetFullscreen( GT_BASE *gt )
{
   GT_WVT   *wvt = GT_WVT_GET( gt );
   LONG_PTR style = GetWindowLongPtrW( wvt->window, GWL_STYLE );
   RECT     rt;

   /* full screen does not change GT_WINDOWALWAYSONTOP */
   if( wvt->fullScreen )
   {
      style |= WS_CAPTION | WS_BORDER;

      if( wvt->resizable )
         style |= WS_THICKFRAME;

      wvt->marginLeft = 0;
      wvt->marginTop = 0;
      wvt->fullScreen = 0;
   }
   else
   {
      style &= ~( WS_CAPTION | WS_BORDER | WS_THICKFRAME );
      wvt->fullScreen = 1;
   }

   SetWindowLongPtrW( wvt->window, GWL_STYLE, style );

   if( !wvt->fullScreen )
   {
      ShowWindow( wvt->window, SW_RESTORE );
      return 0;
   }

   if( !wvt->maximized )
      ShowWindow( wvt->window, SW_SHOWMAXIMIZED );

   /* Windows maximizes to the nearest monitor as long as its RECT is kept */
   GetClientRect( GetDesktopWindow(), &rt );
   SetWindowPos( wvt->window, HWND_TOP, rt.left, rt.top, rt.right - rt.left, rt.bottom - rt.top, SWP_FRAMECHANGED );

   if( wvt->resizeMode == GT_RESIZEMODE_FONT )
      gt_wvt_FitSize( wvt );
   else
      gt_wvt_ResizeFromWindow( wvt );

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   GT functions
   --------------------------------------------------------------------------------------------- */

static void gt_wvt_Init( GT_BASE *gt, int stdinHandle, int stdoutHandle, int stderrHandle )
{
   STARTUPINFOW si;
   GT_WVT       *wvt;
   wchar_t      path[MAX_PATH];
   wchar_t     *name, *dot;
   DWORD        length;
   int          pos;

   if( gt_wvt_windowCount >= GT_WVT_MAX_WINDOWS )
   {
      fputs( "xDev: maximum number of WVT windows reached, cannot create another one\n", stderr );
      quitRaise();
   }

   wvt = ( GT_WVT * )xgrabz( sizeof( GT_WVT ) );
   wvt->gt = gt;
   wvt->instance = GetModuleHandleW( NULL );

   for( pos = 0; gt_wvt_windows[pos] != NULL; ++pos )
      ;
   gt_wvt_windows[pos] = wvt;
   wvt->number = pos;
   if( ++gt_wvt_windowCount == 1 )
   {
      WNDCLASSW wndclass;

      memset( &wndclass, 0, sizeof( wndclass ) );
      wndclass.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
      wndclass.lpfnWndProc = gt_wvt_WndProc;
      wndclass.hInstance = wvt->instance;
      wndclass.hCursor = LoadCursor( NULL, IDC_ARROW );
      wndclass.lpszClassName = gt_wvt_className;

      if( !RegisterClassW( &wndclass ) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS )
         fputs( "xDev: failed to register WVT window class\n", stderr );
   }

   GetStartupInfoW( &si );
   wvt->showCommand = IIF( si.dwFlags & STARTF_USESHOWWINDOW, si.wShowWindow, SW_SHOWNORMAL );
   wvt->rows = GT_DEFAULT_ROWS;
   wvt->cols = GT_DEFAULT_COLS;

   memcpy( wvt->colors, gtDefaultColors, sizeof( wvt->colors ) );

   /* the process draws in the pixels of the monitor; when another part of
      the program has set the DPI awareness already, the call fails and that one stays */
   SetProcessDpiAwarenessContext( DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 );
   wvt->dpi = ( int )GetDpiForSystem();

   /* default font parameters, if not changed by the program */
   wvt->cellSize.x = gt_wvt_ToPixel( wvt, GT_WVT_DEFAULT_FONT_WIDTH );
   wvt->cellSize.y = gt_wvt_ToPixel( wvt, GT_WVT_DEFAULT_FONT_HEIGHT );
   wvt->fontWidth = wvt->cellSize.x;
   wvt->fontHeight = wvt->cellSize.y;
   wvt->fontWeight = FW_NORMAL;
   wvt->fontQuality = DEFAULT_QUALITY;
   wvt->fontAttribute = GT_WVT_DEFAULT_FONT_ATTR;
   wcsncpy( wvt->fontFace, GT_WVT_DEFAULT_FONT_NAME, LF_FACESIZE - 1 );

   wvt->caretBlink = GT_CURSOR_BLINK;
   wvt->centred = 1;
   wvt->newX = -1;
   wvt->newY = -1;

   wvt->selectCopyText = ( wchar_t * )xgrab( sizeof( L"Mark and Copy" ) );
   wcscpy( wvt->selectCopyText, L"Mark and Copy" );
   wvt->selectCopy = 0; /* off; "Mark" in the system menu is grayed until it is on */

   /* the default window title is the program name without its directory and extension */
   length = GetModuleFileNameW( NULL, path, MAX_PATH );
   path[IIF( length < MAX_PATH, length, MAX_PATH - 1 )] = L'\0';
   name = wcsrchr( path, L'\\' );
   name = IIF( name, name + 1, path );
   dot = wcsrchr( name, L'.' );
   if( dot )
      *dot = L'\0';
   wvt->title = ( wchar_t * )xgrabArray( wcslen( name ) + 1, sizeof( wchar_t ) );
   wcscpy( wvt->title, name );

   wvt->resizable = 1;
   wvt->resizeMode = GT_RESIZEMODE_ROWS;
   wvt->mouseOn = 1;
   wvt->sizeStep = 1;
   wvt->opacity = 1.0f;

   gt->driverData[gt_wvt_id] = wvt;
   gt_wvt_super.Init( gt, stdinHandle, stdoutHandle, stderrHandle );
   GTSELF_SETFLAG( gt, GT_COMPATBUFFER, 0 );
   GTSELF_RESIZE( gt, wvt->rows, wvt->cols );
   GTSELF_SETFLAG( gt, GT_REDRAWMAX, 1 );
   GTSELF_SEMICOLD( gt );
}

static void gt_wvt_Exit( GT_BASE *gt )
{
   GT_WVT *wvt = GT_WVT_GET( gt );

   if( wvt->mouseHidden )
      ShowCursor( TRUE );

   gt_wvt_windows[wvt->number] = NULL;
   if( --gt_wvt_windowCount == 0 )
      UnregisterClassW( gt_wvt_className, wvt->instance );

   while( wvt->menu )
   {
      GTWVT_MENU *menu = wvt->menu;

      wvt->menu = menu->next;
      xfree( menu->name );
      xfree( menu );
   }

   xfree( wvt->selectCopyText );
   xfree( wvt->title );

   gt_wvt_DestroyCanvas( wvt );
   if( wvt->font )
      DeleteObject( wvt->font );

   if( wvt->window )
      DestroyWindow( wvt->window );

   if( wvt->ownedIcon )
      DestroyIcon( wvt->ownedIcon );

   xfree( wvt );

   gt->driverData[gt_wvt_id] = NULL;
   gt_wvt_super.Exit( gt );
}

static int gt_wvt_SetMode( GT_BASE *gt, int row, int col )
{
   GT_WVT *wvt = GT_WVT_GET( gt );
   int    result = 0;

   if( wvt->window )
   {
      if( wvt->resizable && !wvt->maximized )
      {
         result = gt_wvt_InitWindow( wvt, row, col, NULL );
         gt->funcs->Refresh( gt );
      }
      else
      {
         /* maximized, full screen or not resizable: the font size changes to fit the new mode */
         int   height = ( wvt->fontHeight * wvt->rows ) / row;
         int   width = ( wvt->fontWidth * wvt->cols ) / col;
         HFONT font = gt_wvt_GetFont( wvt->fontFace, height, width, wvt->fontWeight, wvt->fontQuality );

         if( font )
         {
            result = gt_wvt_InitWindow( wvt, row, col, font );
            gt_wvt_FitSize( wvt );
            if( wvt->maximized )
            {
               /* the window size is the same, but the margins may have changed */
               InvalidateRect( wvt->window, NULL, TRUE );
               UpdateWindow( wvt->window );
            }

            gt->funcs->Refresh( gt );
         }
      }
   }
   else
   {
      result = gt_wvt_SetWindowSize( wvt, row, col );
      GTSELF_SEMICOLD( gt );
   }

   return result;
}

static const char *gt_wvt_Version( GT_BASE *gt, int type )
{
   UNUSED( gt );

   if( type == 0 )
      return "WVT";

   return "xDev: Windows GUI console (WVT)";
}

/* cells keep the 24-bit colors of DispOutAtExt() and DispBoxExt(), see gtCellColors() */
static int gt_wvt_TrueColor( GT_BASE *gt )
{
   UNUSED( gt );

   return 1;
}

static int gt_wvt_ReadKey( GT_BASE *gt, int eventMask )
{
   GT_WVT *wvt = GT_WVT_GET( gt );
   int    key = 0;

   UNUSED( eventMask );

   /* the window is open while the program waits for input */
   gt_wvt_CreateConsoleWindow( wvt );
   gt_wvt_PumpEvents( wvt );

   if( wvt->resized )
   {
      wvt->resized = 0;
      gt_wvt_super.Refresh( gt );
   }

   if( wvt->keyOut != wvt->keyIn )
   {
      key = wvt->keys[wvt->keyOut];
      if( ++wvt->keyOut >= GT_WVT_KEY_QUEUE_SIZE )
         wvt->keyOut = 0;
   }

   return key;
}

static int gt_wvt_mouse_IsPresent( GT_BASE *gt )
{
   return GT_WVT_GET( gt )->mouseOn;
}

static void gt_wvt_mouse_GetPos( GT_BASE *gt, int *row, int *col )
{
   GT_WVT *wvt = GT_WVT_GET( gt );

   *row = wvt->mousePos.y;
   *col = wvt->mousePos.x;
}

static void gt_wvt_mouse_SetPos( GT_BASE *gt, int row, int col )
{
   gt_wvt_SetMousePos( GT_WVT_GET( gt ), row, col );
}

/* ShowCursor() counts its calls, so it is called only when the state changes */
static void gt_wvt_mouse_SetCursor( GT_BASE *gt, int visible )
{
   GT_WVT *wvt = GT_WVT_GET( gt );

   if( visible && wvt->mouseHidden )
   {
      ShowCursor( TRUE );
      wvt->mouseHidden = 0;
   }
   else if( !visible && !wvt->mouseHidden )
   {
      ShowCursor( FALSE );
      wvt->mouseHidden = 1;
   }
}

static int gt_wvt_mouse_ButtonState( GT_BASE *gt, int button )
{
   if( !GT_WVT_GET( gt )->mouseOn )
      return 0;

   switch( button )
   {
      case MBUTTON_LEFT: return ( GetKeyState( VK_LBUTTON ) & 0x8000 ) != 0;
      case MBUTTON_RIGHT: return ( GetKeyState( VK_RBUTTON ) & 0x8000 ) != 0;
      case MBUTTON_MIDDLE: return ( GetKeyState( VK_MBUTTON ) & 0x8000 ) != 0;
   }

   return 0;
}

static int gt_wvt_mouse_CountButton( GT_BASE *gt )
{
   UNUSED( gt );

   return GetSystemMetrics( SM_CMOUSEBUTTONS );
}

/* ---------------------------------------------------------------------------------------------
   GT_MSGBOX: a modal dialog with any buttons
   --------------------------------------------------------------------------------------------- */

static INT_PTR CALLBACK gt_wvt_MsgBoxProc( HWND dlg, UINT message, WPARAM wParam, LPARAM lParam )
{
   switch( message )
   {
      case WM_INITDIALOG:
      {
         GTWVT_MSGBOX *box = ( GTWVT_MSGBOX * )lParam;
         HWND          ownerWindow = GetWindow( dlg, GW_OWNER );
         HDC           hdc = GetDC( dlg );
         HGDIOBJ       oldFont = SelectObject( hdc, box->font );
         int           iconSize = GetSystemMetrics( SM_CXICON );
         int          *widths = ( int * )xgrab( ( size_t )box->count * sizeof( int ) );
         int           unit, gap, buttonH, buttonsW = 0, clientW, clientH, frameW, frameH, x, y, i;
         DWORD         style, exStyle;
         TEXTMETRICW   tm;
         RECT          text = { 0, 0, 0, 0 }, frame, owner;
         HWND          child;

         /* sizes follow the message font: margins of one line height, buttons as in MessageBox() */
         GetTextMetricsW( hdc, &tm );
         unit = tm.tmHeight;
         gap = unit / 2;
         buttonH = unit * 7 / 4;
         text.right = unit * 30;
         DrawTextW( hdc, box->text, -1, &text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EXPANDTABS );
         for( i = 0; i < box->count; ++i )
         {
            SIZE size;

            GetTextExtentPoint32W( hdc, box->buttons[i], ( int )wcslen( box->buttons[i] ), &size );
            widths[i] = MAX( size.cx + unit * 2, unit * 5 );
            buttonsW += widths[i] + IIF( i > 0, gap, 0 );
         }
         SelectObject( hdc, oldFont );
         ReleaseDC( dlg, hdc );

         clientW = MAX( unit + iconSize + unit + text.right + unit, unit + buttonsW + unit );
         y = unit + MAX( iconSize, text.bottom ) + unit;
         clientH = y + buttonH + unit;

         SetWindowTextW( dlg, box->title );
         SendMessageW( dlg, WM_SETFONT, ( WPARAM )box->font, FALSE );

         style = WS_CHILD | WS_VISIBLE | SS_ICON;
         child = CreateWindowW( L"STATIC", NULL, style, unit, unit, iconSize, iconSize, dlg, NULL, NULL, NULL );
         SendMessageW( child, STM_SETICON, ( WPARAM )LoadIconW( NULL, IDI_INFORMATION ), 0 );

         style = WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX;
         x = unit + iconSize + unit;
         child = CreateWindowW( L"STATIC", box->text, style, x, unit, text.right, text.bottom, dlg, NULL, NULL, NULL );
         SendMessageW( child, WM_SETFONT, ( WPARAM )box->font, FALSE );

         /* buttons in the given order, aligned to the right; the first one is the default */
         x = clientW - unit - buttonsW;
         for( i = 0; i < box->count; ++i )
         {
            HMENU id = ( HMENU )( INT_PTR )( GT_WVT_MSGBOX_FIRST_ID + i );

            style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | IIF( i == 0, BS_DEFPUSHBUTTON, BS_PUSHBUTTON );
            child = CreateWindowW( L"BUTTON", box->buttons[i], style, x, y, widths[i], buttonH, dlg, id, NULL, NULL );
            SendMessageW( child, WM_SETFONT, ( WPARAM )box->font, FALSE );
            if( i == 0 )
               SetFocus( child );
            x += widths[i] + gap;
         }
         xfree( widths );
         SendMessageW( dlg, DM_SETDEFID, GT_WVT_MSGBOX_FIRST_ID, 0 );

         /* the dialog is centred on the terminal window, or on the work area */
         SetRect( &frame, 0, 0, clientW, clientH );
         style = ( DWORD )GetWindowLongW( dlg, GWL_STYLE );
         exStyle = ( DWORD )GetWindowLongW( dlg, GWL_EXSTYLE );
         AdjustWindowRectEx( &frame, style, FALSE, exStyle );
         if( !ownerWindow || IsIconic( ownerWindow ) || !GetWindowRect( ownerWindow, &owner ) )
            SystemParametersInfoW( SPI_GETWORKAREA, 0, &owner, 0 );
         frameW = frame.right - frame.left;
         frameH = frame.bottom - frame.top;
         x = owner.left + ( owner.right - owner.left - frameW ) / 2;
         y = owner.top + ( owner.bottom - owner.top - frameH ) / 2;
         SetWindowPos( dlg, NULL, x, y, frameW, frameH, SWP_NOZORDER );
         return FALSE;
      }

      case WM_COMMAND:
         /* Escape and the close button give 0, as a message box closed without a button */
         if( LOWORD( wParam ) == IDCANCEL )
            EndDialog( dlg, 0 );
         else if( LOWORD( wParam ) >= GT_WVT_MSGBOX_FIRST_ID )
            EndDialog( dlg, LOWORD( wParam ) - GT_WVT_MSGBOX_FIRST_ID + 1 );
         return TRUE;
   }

   return FALSE;
}

/* text is the message or the descriptor { cTitle, cText, cInfo, cDetail, aButtons };
   the result is the number of the chosen button or 0 */
static int gt_wvt_MessageBox( GT_WVT *wvt, ITEM *text, ITEM *buttons )
{
   ITEM             *items[3] = { text, NULL, NULL };
   ITEM             *titleItem = NULL;
   wchar_t          *parts[3], *message, *dest, *title;
   wchar_t          *defButton = L"OK";
   size_t            lengths[3], total = 0;
   NONCLIENTMETRICSW ncm;
   GTWVT_MSGBOX      box;
   INT_PTR           result;
   int               index;

   union
   {
      DLGTEMPLATE tpl;
      WORD        words[12]; /* the template, then empty menu, class and title */
   } dlg;

   if( GT_WVT_IS( text, IT_ARRAY ) )
   {
      if( !buttons )
         buttons = ArrayGetItemPtr( text, 5 );

      titleItem = ArrayGetItemPtr( text, 1 );
      items[0] = ArrayGetItemPtr( text, 2 );
      items[1] = ArrayGetItemPtr( text, 3 );
      items[2] = ArrayGetItemPtr( text, 4 );
   }

   /* non-empty parts are separated by an empty line */
   for( index = 0; index < 3; ++index )
   {
      parts[index] = gt_wvt_ItemToWide( items[index] );
      lengths[index] = wcslen( parts[index] );
      total += lengths[index];
   }
   message = dest = ( wchar_t * )xgrab( ( total + 5 ) * sizeof( wchar_t ) );
   for( index = 0; index < 3; ++index )
   {
      if( lengths[index] )
      {
         if( dest != message )
         {
            *dest++ = L'\n';
            *dest++ = L'\n';
         }
         memcpy( dest, parts[index], lengths[index] * sizeof( wchar_t ) );
         dest += lengths[index];
      }
      xfree( parts[index] );
   }
   *dest = L'\0';

   title = IIF( titleItem, gt_wvt_ItemToWide( titleItem ), NULL );
   box.title = IIF( title, title, wvt->title );
   box.text = message;
   box.count = IIF( GT_WVT_IS( buttons, IT_ARRAY ), ( int )ArrayLen( buttons ), 0 );
   if( box.count )
   {
      box.buttons = ( wchar_t ** )xgrab( ( size_t )box.count * sizeof( wchar_t * ) );
      for( index = 0; index < box.count; ++index )
         box.buttons[index] = gt_wvt_ItemToWide( ArrayGetItemPtr( buttons, ( size_t )index + 1 ) );
   }
   else
   {
      box.buttons = &defButton;
      box.count = 1;
   }

   ncm.cbSize = sizeof( ncm );
   SystemParametersInfoW( SPI_GETNONCLIENTMETRICS, sizeof( ncm ), &ncm, 0 );
   box.font = CreateFontIndirectW( &ncm.lfMessageFont );

   memset( &dlg, 0, sizeof( dlg ) );
   dlg.tpl.style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;

   gt_wvt_CreateConsoleWindow( wvt );
   result = DialogBoxIndirectParamW( wvt->instance, &dlg.tpl, wvt->window, gt_wvt_MsgBoxProc, ( LPARAM )&box );

   DeleteObject( box.font );
   if( box.buttons != &defButton )
   {
      for( index = 0; index < box.count; ++index )
         xfree( box.buttons[index] );
      xfree( box.buttons );
   }
   xfree( title );
   xfree( message );

   return ( int )MAX( result, 0 );
}

static int gt_wvt_Alert( GT_BASE *gt, ITEM *message, ITEM *options, int colorNormal, int colorHigh, double delay )
{
   GT_WVT *wvt = GT_WVT_GET( gt );

   /* the message box has no timeout, so a timed Alert() keeps the base implementation */
   if( wvt->msgAlert && delay * 100 < 1 )
      return gt_wvt_MessageBox( wvt, message, options );

   return gt_wvt_super.Alert( gt, message, options, colorNormal, colorHigh, delay );
}

static int gt_wvt_Info( GT_BASE *gt, int type, GT_INFO *info )
{
   GT_WVT *wvt = GT_WVT_GET( gt );
   int    number;
   int    change;
   int    valid;

   switch( type )
   {
      case GT_MAXIMIZED:
         info->result = ItemPutL( info->result, wvt->maximized );
         change = GT_WVT_IS( info->newValue, IT_LOGICAL ) && ItemGetL( info->newValue ) != wvt->maximized;
         if( change && !wvt->fullScreen )
         {
            if( !wvt->window )
               wvt->maximized = ItemGetL( info->newValue );
            else
               ShowWindow( wvt->window, IIF( wvt->maximized, SW_RESTORE, SW_SHOWMAXIMIZED ) );
         }
         break;

      case GT_ISFULLSCREEN:
         info->result = ItemPutL( info->result, wvt->fullScreen );
         if( GT_WVT_IS( info->newValue, IT_LOGICAL ) && ItemGetL( info->newValue ) != wvt->fullScreen )
         {
            if( wvt->window )
               gt_wvt_SetFullscreen( gt );
            else
               wvt->fullScreen = ItemGetL( info->newValue );
         }
         break;

      case GT_ALTENTER:
         info->result = ItemPutL( info->result, wvt->altEnter );
         if( GT_WVT_IS( info->newValue, IT_LOGICAL ) )
            wvt->altEnter = ItemGetL( info->newValue );
         break;

      case GT_ISSCREENPOS:
      case GT_KBDSUPPORT:
      case GT_ISGRAPHIC:
      case GT_ISUNICODE: info->result = ItemPutL( info->result, 1 ); break;

      case GT_ONLINE: info->result = ItemPutL( info->result, wvt->window != NULL ); break;

      case GT_VERSION:
         info->result = ItemPutC( info->result, gt_wvt_Version( gt, ItemGetNI( info->newValue ) ) );
         break;

      case GT_FONTSIZE:
         /* font sizes are logical pixels, as all pixel values of the program */
         info->result = ItemPutNI( info->result, gt_wvt_ToLogical( wvt, wvt->cellSize.y ) );
         number = gt_wvt_ToPixel( wvt, ItemGetNI( info->newValue ) );
         if( number > 0 )
         {
            HFONT font = gt_wvt_GetFont( wvt->fontFace, number, wvt->fontWidth, wvt->fontWeight, wvt->fontQuality );
            if( font )
            {
               wvt->fontHeight = number;
               if( wvt->window )
               {
                  gt_wvt_ResetWindowSize( wvt, font );
                  gt->funcs->Refresh( gt );
               }
               else
               {
                  TEXTMETRIC tm;
                  HWND       desktop = GetDesktopWindow();
                  HDC        hdc = GetDC( desktop );
                  HFONT      oldFont = ( HFONT )SelectObject( hdc, font );

                  SetTextCharacterExtra( hdc, 0 );
                  GetTextMetrics( hdc, &tm );
                  SelectObject( hdc, oldFont );
                  ReleaseDC( desktop, hdc );

                  wvt->cellSize.x = tm.tmAveCharWidth;
                  wvt->cellSize.y = tm.tmHeight;

                  DeleteObject( font );
               }
            }
         }
         break;

      case GT_FONTWIDTH:
         info->result = ItemPutNI( info->result, gt_wvt_ToLogical( wvt, wvt->cellSize.x ) );
         number = gt_wvt_ToPixel( wvt, ItemGetNI( info->newValue ) );
         if( number > 0 )
            wvt->fontWidth = number; /* used by the next font size change */
         break;

      case GT_FONTNAME:
         info->result = gt_wvt_PutWide( info->result, wvt->fontFace, ( int )wcslen( wvt->fontFace ) );
         if( GT_WVT_IS( info->newValue, IT_STRING ) )
         {
            wchar_t *face = gt_wvt_ItemToWide( info->newValue );

            wcsncpy( wvt->fontFace, face, LF_FACESIZE - 1 );
            wvt->fontFace[LF_FACESIZE - 1] = L'\0';
            xfree( face );
         }
         break;

      case GT_FONTWEIGHT:
         switch( wvt->fontWeight )
         {
            case FW_THIN:
            case FW_EXTRALIGHT:
            case FW_LIGHT: number = GT_FONTW_THIN; break;
            case FW_DONTCARE:
            case FW_NORMAL:
            case FW_MEDIUM: number = GT_FONTW_NORMAL; break;
            case FW_SEMIBOLD:
            case FW_BOLD:
            case FW_EXTRABOLD:
            case FW_HEAVY: number = GT_FONTW_BOLD; break;
            default: number = 0; break;
         }
         info->result = ItemPutNI( info->result, number );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            /* used by the next font size change */
            switch( ItemGetNI( info->newValue ) )
            {
               case GT_FONTW_THIN: wvt->fontWeight = FW_LIGHT; break;
               case GT_FONTW_NORMAL: wvt->fontWeight = FW_NORMAL; break;
               case GT_FONTW_BOLD: wvt->fontWeight = FW_BOLD; break;
            }
         }
         break;

      case GT_FONTQUALITY:
         switch( wvt->fontQuality )
         {
            case ANTIALIASED_QUALITY: number = GT_FONTQ_HIGH; break;
            case DEFAULT_QUALITY: number = GT_FONTQ_NORMAL; break;
            case DRAFT_QUALITY:
            case NONANTIALIASED_QUALITY:
            case PROOF_QUALITY: number = GT_FONTQ_DRAFT; break;
            default: number = 0; break;
         }
         info->result = ItemPutNI( info->result, number );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            switch( ItemGetNI( info->newValue ) )
            {
               case GT_FONTQ_HIGH: wvt->fontQuality = ANTIALIASED_QUALITY; break;
               case GT_FONTQ_NORMAL: wvt->fontQuality = DEFAULT_QUALITY; break;
               case GT_FONTQ_DRAFT: wvt->fontQuality = DRAFT_QUALITY; break;
            }
         }
         break;

      case GT_FONTATTRIBUTE:
         info->result = ItemPutNI( info->result, wvt->fontAttribute );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            /* FIXMETRIC and CLRBKG are kept for compatibility; every cell is already drawn
            on its own with a filled background. DRAWBOX draws box characters and blocks. */
            int mask = GT_FONTA_FIXMETRIC | GT_FONTA_CLRBKG | GT_FONTA_DRAWBOX | GT_FONTA_CTRLCHARS;

            wvt->fontAttribute = ItemGetNI( info->newValue ) & mask;
            if( wvt->window )
               GTSELF_EXPOSEAREA( gt, 0, 0, wvt->rows - 1, wvt->cols - 1 );
         }
         break;

      case GT_FONTSEL: info->result = ItemPutC( info->result, "" ); break;

      /* GtSetGlyph(): the pictures are kept by the core and drawn by gt_wvt_Redraw() */
      case GT_FONTGLYPH: info->result = ItemPutL( info->result, 1 ); break;

      case GT_SCREENHEIGHT:
         info->result = ItemPutNI( info->result, gt_wvt_CellLogical( wvt, 1 ) * wvt->rows );
         number = gt_wvt_ToPixel( wvt, ItemGetNI( info->newValue ) );
         /* not allowed when maximized or in full screen; follows the resize mode */
         if( number > 0 && !wvt->maximized && !wvt->fullScreen && wvt->window )
         {
            RECT ci;

            GetClientRect( wvt->window, &ci );
            if( ci.bottom != number )
            {
               RECT wi;

               GetWindowRect( wvt->window, &wi );
               number += wi.bottom - wi.top - ci.bottom;
               SetWindowPos( wvt->window, NULL, wi.left, wi.top, wi.right - wi.left, number, SWP_NOZORDER );
            }
         }
         break;

      case GT_SCREENWIDTH:
         info->result = ItemPutNI( info->result, gt_wvt_CellLogical( wvt, 0 ) * wvt->cols );
         number = gt_wvt_ToPixel( wvt, ItemGetNI( info->newValue ) );
         if( number > 0 && !wvt->maximized && !wvt->fullScreen && wvt->window )
         {
            RECT ci;

            GetClientRect( wvt->window, &ci );
            if( ci.right != number )
            {
               RECT wi;

               GetWindowRect( wvt->window, &wi );
               number += wi.right - wi.left - ci.right;
               SetWindowPos( wvt->window, NULL, wi.left, wi.top, number, wi.bottom - wi.top, SWP_NOZORDER );
            }
         }
         break;

      case GT_DESKTOPWIDTH:
      case GT_DESKTOPHEIGHT:
      {
         RECT desktopRect;

         GetWindowRect( GetDesktopWindow(), &desktopRect );
         if( type == GT_DESKTOPWIDTH )
            info->result = ItemPutNI( info->result, desktopRect.right - desktopRect.left );
         else
            info->result = ItemPutNI( info->result, desktopRect.bottom - desktopRect.top );
         break;
      }

      case GT_DESKTOPCOLS:
      case GT_DESKTOPROWS:
      {
         RECT desktopRect;

         GetClientRect( GetDesktopWindow(), &desktopRect );
         if( type == GT_DESKTOPCOLS )
            info->result = ItemPutNI( info->result, ( desktopRect.right - desktopRect.left ) / wvt->cellSize.x );
         else
            info->result = ItemPutNI( info->result, ( desktopRect.bottom - desktopRect.top ) / wvt->cellSize.y );
         break;
      }

      case GT_WINTITLE:
         info->result = gt_wvt_PutWide( info->result, wvt->title, ( int )wcslen( wvt->title ) );
         if( GT_WVT_IS( info->newValue, IT_STRING ) )
         {
            xfree( wvt->title );
            wvt->title = gt_wvt_ItemToWide( info->newValue );
            if( wvt->window )
               SetWindowTextW( wvt->window, wvt->title );
         }
         break;

      case GT_ICONFILE:
      case GT_ICONRES:
      {
         HICON icon = NULL, iconToFree = NULL;

         if( GT_WVT_IS( info->newValue, IT_STRING ) )
         {
            wchar_t *name = gt_wvt_ItemToWide( info->newValue );

            if( type == GT_ICONFILE )
            {
               icon = ( HICON )LoadImageW( NULL, name, IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE );
               iconToFree = icon;
            }
            else
               icon = LoadIconW( wvt->instance, name );
            xfree( name );
         }
         else if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
            icon = LoadIconW( wvt->instance, MAKEINTRESOURCEW( ItemGetNI( info->newValue ) ) );

         if( GT_WVT_IS( info->newValue, IT_STRING | IT_NUMERIC ) && icon != wvt->icon )
         {
            if( wvt->window )
            {
               SendNotifyMessage( wvt->window, WM_SETICON, ICON_SMALL, ( LPARAM )icon ); /* title bar icon */
               SendNotifyMessage( wvt->window, WM_SETICON, ICON_BIG, ( LPARAM )icon );   /* task list icon */
            }
            if( wvt->ownedIcon )
               DestroyIcon( wvt->ownedIcon );
            wvt->ownedIcon = iconToFree;
            wvt->icon = icon;
         }
         info->result = ItemPutPtr( info->result, ( void * )wvt->icon );
         break;
      }

      case GT_VIEWPORTWIDTH:
      case GT_VIEWMAXWIDTH: info->result = ItemPutNI( info->result, wvt->cols ); break;

      case GT_VIEWPORTHEIGHT:
      case GT_VIEWMAXHEIGHT: info->result = ItemPutNI( info->result, wvt->rows ); break;

      case GT_KBDSHIFTS:
      {
         size_t i;
         int    shifts = 0;

         for( i = 0; i < sizeof( gt_wvt_kbdKeys ) / sizeof( gt_wvt_kbdKeys[0] ); ++i )
         {
            if( GetKeyState( gt_wvt_kbdKeys[i].vk ) & gt_wvt_kbdKeys[i].mask )
               shifts |= gt_wvt_kbdKeys[i].flag;
         }
         info->result = ItemPutNI( info->result, shifts );

         /* only the lock keys can be changed; Windows toggles them by a key press */
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            number = ItemGetNI( info->newValue );
            for( i = 0; i < sizeof( gt_wvt_kbdKeys ) / sizeof( gt_wvt_kbdKeys[0] ); ++i )
            {
               if( gt_wvt_kbdKeys[i].mask == 0x01 && ( ( shifts ^ number ) & gt_wvt_kbdKeys[i].flag ) != 0 )
               {
                  /* Num Lock and Insert are extended keys, Caps Lock and Scroll Lock are not */
                  int   vk = gt_wvt_kbdKeys[i].vk;
                  DWORD extended = IIF( vk == VK_NUMLOCK || vk == VK_INSERT, KEYEVENTF_EXTENDEDKEY, 0 );

                  keybd_event( ( BYTE )vk, 0, extended, 0 );
                  keybd_event( ( BYTE )vk, 0, extended | KEYEVENTF_KEYUP, 0 );
               }
            }
         }
         break;
      }

      case GT_CLIPBOARDDATA:
         if( GT_WVT_IS( info->newValue, IT_STRING ) )
            gt_wvt_SetClipboard( ItemGetCPtr( info->newValue ), ItemGetCLen( info->newValue ) );
         else
         {
            if( !info->result )
               info->result = ItemNew( NULL );
            gt_wvt_GetClipboard( info->result );
         }
         break;

      case GT_CLIPBOARDPASTE:
      {
         ITEM *text = ItemNew( NULL );
         int   read = gt_wvt_GetClipboard( text );

         if( read )
            gt->funcs->InkeyAddText( gt, ItemGetCPtr( text ), ItemGetCLen( text ), 1 );
         ItemRelease( text );
         info->result = ItemPutL( info->result, read );
         break;
      }

      case GT_SOUND:
         valid = GT_WVT_IS( info->newValue, IT_STRING );
         if( valid && ItemGetCLen( info->newValue ) != strlen( ItemGetCPtr( info->newValue ) ) )
            valid = 0;
         if( valid )
         {
            wchar_t *filename = gt_wvt_ItemToWide( info->newValue );
            int      played = PlaySoundW( filename, NULL, SND_ASYNC | SND_FILENAME | SND_NODEFAULT ) != FALSE;

            info->result = ItemPutL( info->result, played );
            xfree( filename );
         }
         else
            info->result = ItemPutL( info->result, 0 );
         break;

      case GT_CURSORBLINKRATE:
         info->result = ItemPutNI( info->result, wvt->caretBlink );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            /* the new rate starts with the cursor shown */
            wvt->caretBlink = MAX( ItemGetNI( info->newValue ), 0 );
            if( wvt->window && !IsRectEmpty( &wvt->caretRect ) )
               InvalidateRect( wvt->window, &wvt->caretRect, FALSE );
            SetRectEmpty( &wvt->caretRect );
            gt_wvt_UpdateCursor( wvt );
         }
         break;

      case GT_SCREENSIZE:
         if( !info->result )
            info->result = ItemNew( NULL );

         ArrayNew( info->result, 2 );
         ArraySetNI( info->result, 2, gt_wvt_CellLogical( wvt, 1 ) * wvt->rows );
         ArraySetNI( info->result, 1, gt_wvt_CellLogical( wvt, 0 ) * wvt->cols );

         if( GT_WVT_IS( info->newValue, IT_ARRAY ) && ArrayLen( info->newValue ) == 2 )
         {
            int y = gt_wvt_ToPixel( wvt, ArrayGetNI( info->newValue, 2 ) );
            int x = gt_wvt_ToPixel( wvt, ArrayGetNI( info->newValue, 1 ) );

            /* not allowed when maximized or in full screen; follows the resize mode */
            if( y > 0 && x > 0 && !wvt->maximized && !wvt->fullScreen && wvt->window )
            {
               RECT ci;

               GetClientRect( wvt->window, &ci );
               if( ci.right != x || ci.bottom != y )
               {
                  RECT wi;

                  GetWindowRect( wvt->window, &wi );
                  x += wi.right - wi.left - ci.right;
                  y += wi.bottom - wi.top - ci.bottom;
                  SetWindowPos( wvt->window, NULL, wi.left, wi.top, x, y, SWP_NOZORDER );
               }
            }
         }
         break;

      case GT_RESIZABLE:
         info->result = ItemPutL( info->result, wvt->resizable );
         if( info->newValue )
         {
            int newValue = ItemGetL( info->newValue );

            if( newValue != wvt->resizable )
            {
               wvt->resizable = newValue;
               if( wvt->window )
               {
                  LONG_PTR style = IIF( wvt->resizable, GT_WVT_WS_DEF, GT_WVT_WS_NORESIZE );
                  UINT     flags = SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_DEFERERASE;

                  SetWindowLongPtrW( wvt->window, GWL_STYLE, style );
                  SetWindowPos( wvt->window, NULL, 0, 0, 0, 0, flags );
                  ShowWindow( wvt->window, SW_HIDE );
                  ShowWindow( wvt->window, SW_NORMAL );
               }
            }
         }
         break;

      case GT_SYSMENUADD:
         info->result = ItemPutL( info->result, 0 );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            number = ItemGetNI( info->newValue );
            if( number != 0 )
            {
               int          add = GT_WVT_IS( info->newValue2, IT_STRING );
               GTWVT_MENU **menu = &wvt->menu;
               int          event = GT_WVT_SYS_EV_MARK;

               while( *menu )
               {
                  if( ( *menu )->key == number )
                     break;
                  event = MAX( event, ( *menu )->event );
                  menu = &( *menu )->next;
               }
               if( *menu )
               {
                  xfree( ( *menu )->name );
                  ( *menu )->name = NULL;
                  event = ( *menu )->event;
                  if( !add )
                  {
                     GTWVT_MENU *freed = *menu;

                     *menu = ( *menu )->next;
                     xfree( freed );
                  }
               }
               else
               {
                  if( add )
                  {
                     *menu = ( GTWVT_MENU * )xgrab( sizeof( GTWVT_MENU ) );
                     ( *menu )->key = number;
                     ( *menu )->event = event + 1;
                     ( *menu )->next = NULL;
                  }
                  event = 0;
               }
               if( add )
                  ( *menu )->name = gt_wvt_ItemToWide( info->newValue2 );
               if( wvt->window )
               {
                  HMENU sysMenu = GetSystemMenu( wvt->window, FALSE );

                  if( sysMenu )
                  {
                     if( event != 0 )
                        DeleteMenu( sysMenu, event, MF_BYCOMMAND );
                     if( add )
                        AppendMenuW( sysMenu, MF_STRING, ( *menu )->event, ( *menu )->name );
                  }
               }
               info->result = ItemPutL( info->result, add || event != 0 );
            }
         }
         break;

      case GT_SELECTCOPY:
         if( GT_WVT_IS( info->newValue, IT_STRING ) )
         {
            const wchar_t *copyText = wvt->selectCopyText;

            info->result = gt_wvt_PutWide( info->result, copyText, ( int )wcslen( copyText ) );

            if( ItemGetCLen( info->newValue ) )
            {
               HMENU sysMenu = IIF( wvt->window, GetSystemMenu( wvt->window, FALSE ), NULL );

               if( sysMenu || !wvt->window )
               {
                  UINT flags = MF_BYCOMMAND | MF_STRING | MF_ENABLED;

                  xfree( wvt->selectCopyText );
                  wvt->selectCopyText = gt_wvt_ItemToWide( info->newValue );
                  wvt->selectCopy = 1;
                  if( sysMenu )
                     ModifyMenuW( sysMenu, GT_WVT_SYS_EV_MARK, flags, GT_WVT_SYS_EV_MARK, wvt->selectCopyText );
               }
            }
         }
         else
         {
            info->result = ItemPutL( info->result, wvt->selectCopy );
            if( info->newValue )
            {
               HMENU sysMenu = IIF( wvt->window, GetSystemMenu( wvt->window, FALSE ), NULL );
               UINT  state;

               wvt->selectCopy = ItemGetL( info->newValue );
               state = IIF( wvt->selectCopy, MF_ENABLED, MF_GRAYED );
               if( sysMenu )
                  EnableMenuItem( sysMenu, GT_WVT_SYS_EV_MARK, MF_BYCOMMAND | state );

               /* switching the copy off cancels a selection; its release is skipped */
               if( !wvt->selectCopy )
               {
                  wvt->markStarted = 0;
                  if( wvt->marking )
                  {
                     wvt->marking = 0;
                     wvt->skipUp = 1;
                     ReleaseCapture();
                     RedrawWindow( wvt->window, NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW );
                  }
               }
            }
         }
         break;

      case GT_CLOSABLE:
         info->result = ItemPutL( info->result, wvt->closeMode == 0 );
         change = GT_WVT_IS( info->newValue, IT_LOGICAL ) && ItemGetL( info->newValue ) != ( wvt->closeMode == 0 );
         if( change )
         {
            wvt->closeMode = IIF( wvt->closeMode == 0, 1, 0 );
            if( wvt->window )
               gt_wvt_SetCloseButton( wvt );
         }
         break;

      case GT_CLOSEMODE:
         info->result = ItemPutNI( info->result, wvt->closeMode );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) )
         {
            number = ItemGetNI( info->newValue );
            if( number >= 0 && number <= 2 && wvt->closeMode != number )
            {
               wvt->closeMode = number;
               if( wvt->window )
                  gt_wvt_SetCloseButton( wvt );
            }
         }
         break;

      case GT_PALETTE:
      {
         int changed = gtInfoPalette( info, wvt->colors );

         if( changed < 0 )
            return 0;
         if( changed )
            GTSELF_EXPOSEAREA( gt, 0, 0, wvt->rows - 1, wvt->cols - 1 );
         break;
      }

      case GT_RESIZEFONT:
         info->result = ItemPutL( info->result, wvt->resizeMode == GT_RESIZEMODE_FONT );
         if( GT_WVT_IS( info->newValue, IT_LOGICAL ) )
            wvt->resizeMode = IIF( ItemGetL( info->newValue ), GT_RESIZEMODE_FONT, GT_RESIZEMODE_ROWS );
         break;

      case GT_SETPOS_XY:
      case GT_SETPOS_ROWCOL:
      {
         RECT wi = { 0, 0, 0, 0 };
         int  x = 0, y = 0;

         if( wvt->window )
         {
            GetWindowRect( wvt->window, &wi );
            if( type == GT_SETPOS_ROWCOL )
            {
               y = wi.left / wvt->cellSize.x;
               x = wi.top / wvt->cellSize.y;
            }
            else
            {
               x = wi.left;
               y = wi.top;
            }
         }

         if( !info->result )
            info->result = ItemNew( NULL );
         ArrayNew( info->result, 2 );
         ArraySetNI( info->result, 1, x );
         ArraySetNI( info->result, 2, y );

         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) && GT_WVT_IS( info->newValue2, IT_NUMERIC ) )
         {
            x = ItemGetNI( info->newValue );
            y = ItemGetNI( info->newValue2 );
         }
         else if( GT_WVT_IS( info->newValue, IT_ARRAY ) && ArrayLen( info->newValue ) == 2 )
         {
            x = ArrayGetNI( info->newValue, 1 );
            y = ArrayGetNI( info->newValue, 2 );
         }
         else
            break;

         if( type == GT_SETPOS_ROWCOL )
         {
            int c = y;

            y = x * wvt->cellSize.y;
            x = c * wvt->cellSize.x;
         }
         if( wvt->window )
            SetWindowPos( wvt->window, NULL, x, y, wi.right - wi.left, wi.bottom - wi.top, SWP_NOSIZE | SWP_NOZORDER );
         else
         {
            wvt->newX = x;
            wvt->newY = y;
         }
         break;
      }

      case GT_WINHANDLE:
         info->result = ItemPutPtr( info->result, wvt->window );
         break;

         /* the selectors below */

      case GT_ISCT:
      case GT_ISMULTIWIN: info->result = ItemPutL( info->result, 0 ); break;

      case GT_SCREENDEPTH: info->result = ItemPutNI( info->result, 32 ); break;

      case GT_DESKTOPDEPTH:
      {
         HDC hdc = GetDC( NULL );

         info->result = ItemPutNI( info->result, GetDeviceCaps( hdc, BITSPIXEL ) );
         ReleaseDC( NULL, hdc );
         break;
      }

      /* the scale of the monitor of the window; window pixels are logical pixels times the scale */
      case GT_DISPLAYSCALE:
      case GT_CONTENTSCALE: info->result = ItemPutND( info->result, wvt->dpi / 96.0 ); break;

      /* GDI draws in window pixels: the client area is both the window and the output size;
      the canvas in logical pixels is the logical screen */
      case GT_WINDOWWIDTH:
      case GT_WINDOWHEIGHT:
      case GT_OUTPUTWIDTH:
      case GT_OUTPUTHEIGHT:
      {
         RECT ci = { 0, 0, wvt->cellSize.x * wvt->cols, wvt->cellSize.y * wvt->rows };

         if( wvt->window )
            GetClientRect( wvt->window, &ci );
         if( type == GT_WINDOWWIDTH || type == GT_OUTPUTWIDTH )
            info->result = ItemPutNI( info->result, ci.right );
         else
            info->result = ItemPutNI( info->result, ci.bottom );
         break;
      }

      case GT_LOGICALWIDTH: info->result = ItemPutNI( info->result, gt_wvt_CellLogical( wvt, 0 ) * wvt->cols ); break;

      case GT_LOGICALHEIGHT: info->result = ItemPutNI( info->result, gt_wvt_CellLogical( wvt, 1 ) * wvt->rows ); break;

      case GT_PIXELDENSITY: info->result = ItemPutND( info->result, 1.0 ); break;

      case GT_RENDERERNAME: info->result = ItemPutC( info->result, "WVT/GDI" ); break;

      case GT_MINIMIZED:
      {
         int mined = wvt->window && IsIconic( wvt->window );

         info->result = ItemPutL( info->result, mined );
         if( info->newValue )
         {
            if( ItemGetL( info->newValue ) )
            {
               gt_wvt_CreateConsoleWindow( wvt );
               ShowWindow( wvt->window, SW_MINIMIZE );
            }
            else if( mined )
               ShowWindow( wvt->window, SW_RESTORE );
         }
         break;
      }

      case GT_MOUSESTATUS:
         info->result = ItemPutL( info->result, wvt->mouseOn );
         if( info->newValue )
            wvt->mouseOn = ItemGetL( info->newValue );
         break;

      case GT_MOUSEPOS_XY:
      {
         int x = ( int )floor( ( double )wvt->mouseX * gt_wvt_CellLogical( wvt, 0 ) / wvt->cellSize.x );
         int y = ( int )floor( ( double )wvt->mouseY * gt_wvt_CellLogical( wvt, 1 ) / wvt->cellSize.y );

         if( !info->result )
            info->result = ItemNew( NULL );
         ArrayNew( info->result, 2 );
         ArraySetNI( info->result, 1, x );
         ArraySetNI( info->result, 2, y );
         break;
      }

      case GT_SYSTEMTHEME:
      {
         const wchar_t *key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
         DWORD          value, size = sizeof( value );
         LONG           status;

         status = RegGetValueW( HKEY_CURRENT_USER, key, L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &value, &size );
         if( status == ERROR_SUCCESS )
            info->result = ItemPutC( info->result, IIF( value, "LIGHT", "DARK" ) );
         else
            info->result = ItemPutC( info->result, "UNKNOWN" );
         break;
      }

      case GT_OPENURL:
      {
         int opened = 0;

         if( info->newValue )
         {
            wchar_t *url = gt_wvt_ItemToWide( info->newValue );
            HRESULT  comInit = CoInitializeEx( NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );

            opened = ( INT_PTR )ShellExecuteW( NULL, L"open", url, NULL, NULL, SW_SHOWNORMAL ) > 32;
            if( SUCCEEDED( comInit ) )
               CoUninitialize();
            xfree( url );
         }
         info->result = ItemPutL( info->result, opened );
         break;
      }

      case GT_FILEDIALOG:
      {
         /* options { cType, cTitle, cDirectory, aFilters, lMany }, filters { cName, cPattern } with
         patterns such as "png;jpg" or "*"; the result is { lOk, aFiles, nFilter, cError } */
         int                isArray = GT_WVT_IS( info->newValue, IT_ARRAY );
         ITEM              *typeItem = IIF( isArray, ArrayGetItemPtr( info->newValue, 1 ), NULL );
         ITEM              *title = IIF( isArray, ArrayGetItemPtr( info->newValue, 2 ), NULL );
         ITEM              *dir = IIF( isArray, ArrayGetItemPtr( info->newValue, 3 ), NULL );
         ITEM              *filters = IIF( isArray, ArrayGetItemPtr( info->newValue, 4 ), NULL );
         ITEM              *many = IIF( isArray, ArrayGetItemPtr( info->newValue, 5 ), NULL );
         int                isSave = _stricmp( ItemGetCPtr( typeItem ), "SAVE" ) == 0;
         int                isFolder = _stricmp( ItemGetCPtr( typeItem ), "FOLDER" ) == 0;
         const CLSID       *dialogClass = IIF( isSave, &CLSID_FileSaveDialog, &CLSID_FileOpenDialog );
         const IID         *dialogInterface = IIF( isSave, &IID_IFileSaveDialog, &IID_IFileOpenDialog );
         HRESULT            comInit = CoInitializeEx( NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );
         IFileDialog       *dialog = NULL;
         COMDLG_FILTERSPEC *specs = NULL;
         ITEM              *files = ItemArrayNew( 0 );
         ITEM               value = ITEM_NIL_INIT;
         ITEM               error = ITEM_NIL_INIT;
         int                count = 0, filter = -1, index;
         HRESULT            hr;
         int                failed;

         gt_wvt_CreateConsoleWindow( wvt );
         hr = CoCreateInstance( dialogClass, NULL, CLSCTX_INPROC_SERVER, dialogInterface, ( void ** )&dialog );
         if( SUCCEEDED( hr ) )
         {
            FILEOPENDIALOGOPTIONS options;

            dialog->lpVtbl->GetOptions( dialog, &options );
            options |= FOS_FORCEFILESYSTEM;
            if( isFolder )
               options |= FOS_PICKFOLDERS;
            else if( ItemGetL( many ) && !isSave )
               options |= FOS_ALLOWMULTISELECT;
            dialog->lpVtbl->SetOptions( dialog, options );

            if( title )
            {
               wchar_t *text = gt_wvt_ItemToWide( title );

               dialog->lpVtbl->SetTitle( dialog, text );
               xfree( text );
            }

            /* the location is a folder to start in, or a file name */
            if( dir )
            {
               wchar_t    *path = gt_wvt_ItemToWide( dir );
               DWORD       attributes = GetFileAttributesW( path );
               IShellItem *folder;

               if( attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY ) != 0 )
               {
                  if( SUCCEEDED( SHCreateItemFromParsingName( path, NULL, &IID_IShellItem, ( void ** )&folder ) ) )
                  {
                     dialog->lpVtbl->SetFolder( dialog, folder );
                     folder->lpVtbl->Release( folder );
                  }
               }
               else if( *path )
                  dialog->lpVtbl->SetFileName( dialog, path );
               xfree( path );
            }

            if( !isFolder && GT_WVT_IS( filters, IT_ARRAY ) )
               count = ( int )ArrayLen( filters );
            if( count )
            {
               specs = ( COMDLG_FILTERSPEC * )xgrab( ( size_t )count * sizeof( COMDLG_FILTERSPEC ) );
               for( index = 0; index < count; ++index )
               {
                  ITEM          *filterItem = ArrayGetItemPtr( filters, ( size_t )index + 1 );
                  wchar_t       *pattern = gt_wvt_ItemToWide( ArrayGetItemPtr( filterItem, 2 ) );
                  wchar_t       *spec = ( wchar_t * )xgrab( ( wcslen( pattern ) * 3 + 4 ) * sizeof( wchar_t ) );
                  const wchar_t *part = pattern;
                  size_t         length = 0;

                  /* "png;jpg" becomes "*.png;*.jpg" and "*" becomes "*.*" */
                  while( *part )
                  {
                     const wchar_t *end = wcschr( part, L';' );
                     size_t         size = IIF( end, ( size_t )( end - part ), wcslen( part ) );

                     if( length )
                        spec[length++] = L';';
                     spec[length++] = L'*';
                     spec[length++] = L'.';
                     if( size == 1 && *part == L'*' )
                        spec[length++] = L'*';
                     else
                     {
                        memcpy( spec + length, part, size * sizeof( wchar_t ) );
                        length += size;
                     }
                     part += size;
                     if( *part )
                        ++part;
                  }
                  spec[length] = L'\0';
                  xfree( pattern );

                  specs[index].pszName = gt_wvt_ItemToWide( ArrayGetItemPtr( filterItem, 1 ) );
                  specs[index].pszSpec = spec;
               }
               dialog->lpVtbl->SetFileTypes( dialog, ( UINT )count, specs );
               dialog->lpVtbl->SetFileTypeIndex( dialog, 1 );
            }

            hr = dialog->lpVtbl->Show( dialog, wvt->window );
            if( SUCCEEDED( hr ) )
            {
               IShellItemArray *items = NULL;
               IShellItem      *item = NULL;
               DWORD            total = 1, position;

               if( isSave )
                  hr = dialog->lpVtbl->GetResult( dialog, &item );
               else
               {
                  hr = ( ( IFileOpenDialog * )dialog )->lpVtbl->GetResults( ( IFileOpenDialog * )dialog, &items );
                  if( SUCCEEDED( hr ) )
                     items->lpVtbl->GetCount( items, &total );
               }

               for( position = 0; SUCCEEDED( hr ) && position < total; ++position )
               {
                  wchar_t *path;

                  if( items )
                     hr = items->lpVtbl->GetItemAt( items, position, &item );
                  if( SUCCEEDED( hr ) )
                     hr = item->lpVtbl->GetDisplayName( item, SIGDN_FILESYSPATH, &path );
                  if( SUCCEEDED( hr ) )
                  {
                     ArrayAdd( files, gt_wvt_PutWide( &value, path, ( int )wcslen( path ) ) );
                     CoTaskMemFree( path );
                  }
                  if( item )
                  {
                     item->lpVtbl->Release( item );
                     item = NULL;
                  }
               }
               if( items )
                  items->lpVtbl->Release( items );
            }

            /* the chosen filter is reported also for a cancelled dialog */
            if( count )
            {
               UINT typeIndex;

               dialog->lpVtbl->GetFileTypeIndex( dialog, &typeIndex );
               filter = ( int )typeIndex - 1;
            }
            dialog->lpVtbl->Release( dialog );

            for( index = 0; index < count; ++index )
            {
               xfree( ( void * )specs[index].pszName );
               xfree( ( void * )specs[index].pszSpec );
            }
            xfree( specs );
         }
         if( SUCCEEDED( comInit ) )
            CoUninitialize();

         /* cancelling the dialog is not an error */
         failed = FAILED( hr ) && hr != HRESULT_FROM_WIN32( ERROR_CANCELLED );
         if( failed )
         {
            wchar_t *text = NULL;
            DWORD flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
            DWORD length = FormatMessageW( flags, NULL, ( DWORD )hr, 0, ( LPWSTR )&text, 0, NULL );

            while( length > 0 && ( text[length - 1] == L'\r' || text[length - 1] == L'\n' ) )
               --length;
            gt_wvt_PutWide( &error, text, ( int )length );
            LocalFree( text );
         }
         else
            ItemPutStrUTF8( &error, NULL );

         if( info->result == NULL )
            info->result = ItemArrayNew( 4 );
         else
            ArrayNew( info->result, 4 );
         ItemPutL( &value, !failed && ArrayLen( files ) > 0 );
         ArraySet( info->result, 1, &value );
         ArraySet( info->result, 2, files );
         ItemPutNI( &value, filter + 1 );
         ArraySet( info->result, 3, &value );
         ArraySet( info->result, 4, &error );
         ItemRelease( files );
         ItemClear( &value );
         ItemClear( &error );
         break;
      }

      case GT_WINDOWOPACITY:
         info->result = ItemPutND( info->result, wvt->opacity );
         if( GT_WVT_IS( info->newValue, IT_NUMERIC ) && isfinite( ItemGetND( info->newValue ) ) )
         {
            float    opacity = ( float )ItemGetND( info->newValue );
            LONG_PTR exStyle;

            gt_wvt_CreateConsoleWindow( wvt );
            exStyle = GetWindowLongPtrW( wvt->window, GWL_EXSTYLE );
            if( opacity < 0.0f )
               opacity = 0.0f;
            if( opacity > 1.0f )
               opacity = 1.0f;
            wvt->opacity = opacity;
            if( wvt->opacity == 1.0f )
               SetWindowLongPtrW( wvt->window, GWL_EXSTYLE, exStyle & ~WS_EX_LAYERED );
            else
            {
               SetWindowLongPtrW( wvt->window, GWL_EXSTYLE, exStyle | WS_EX_LAYERED );
               SetLayeredWindowAttributes( wvt->window, 0, ( BYTE )( int )( wvt->opacity * 255.0f ), LWA_ALPHA );
            }
         }
         break;

      case GT_WINDOWALWAYSONTOP:
      {
         int onTop = wvt->window && ( GetWindowLongPtrW( wvt->window, GWL_EXSTYLE ) & WS_EX_TOPMOST ) != 0;

         info->result = ItemPutL( info->result, onTop );
         if( info->newValue && ItemGetL( info->newValue ) != onTop )
         {
            HWND insertAfter = IIF( onTop, HWND_NOTOPMOST, HWND_TOPMOST );

            gt_wvt_CreateConsoleWindow( wvt );
            SetWindowPos( wvt->window, insertAfter, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
         }
         break;
      }

      case GT_WINDOWBORDERED:
      {
         int bordered = !wvt->window || ( GetWindowLongPtrW( wvt->window, GWL_STYLE ) & WS_CAPTION ) != 0;

         info->result = ItemPutL( info->result, bordered );
         if( info->newValue && ItemGetL( info->newValue ) != bordered )
         {
            LONG_PTR style;
            POINT    origin = { 0, 0 };
            RECT     frame;
            UINT     flags = SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED;
            int      width, height;

            gt_wvt_CreateConsoleWindow( wvt );
            style = GetWindowLongPtrW( wvt->window, GWL_STYLE );
            if( bordered )
               style &= ~( WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX );
            else
               style |= IIF( wvt->resizable, GT_WVT_WS_DEF, GT_WVT_WS_NORESIZE );

            /* the client area keeps its place and size, so the canvas is kept */
            GetClientRect( wvt->window, &frame );
            ClientToScreen( wvt->window, &origin );
            OffsetRect( &frame, origin.x, origin.y );
            SetWindowLongPtrW( wvt->window, GWL_STYLE, style );
            AdjustWindowRectEx( &frame, ( DWORD )style, FALSE, ( DWORD )GetWindowLongPtrW( wvt->window, GWL_EXSTYLE ) );
            width = frame.right - frame.left;
            height = frame.bottom - frame.top;
            SetWindowPos( wvt->window, NULL, frame.left, frame.top, width, height, flags );
         }
         break;
      }

      case GT_RESIZESTEP:
         info->result = ItemPutL( info->result, wvt->sizeStep );
         if( info->newValue )
         {
            int sizeStep = ItemGetL( info->newValue );

            if( sizeStep != wvt->sizeStep )
            {
               wvt->sizeStep = sizeStep;

               /* the window follows whole cells again at once */
               if( sizeStep && wvt->window && !wvt->maximized && !wvt->fullScreen )
               {
                  RECT  frame = { 0, 0, wvt->cellSize.x * wvt->cols, wvt->cellSize.y * wvt->rows };
                  DWORD style = ( DWORD )GetWindowLongPtrW( wvt->window, GWL_STYLE );
                  DWORD exStyle = ( DWORD )GetWindowLongPtrW( wvt->window, GWL_EXSTYLE );
                  UINT  flags = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE;

                  AdjustWindowRectEx( &frame, style, FALSE, exStyle );
                  SetWindowPos( wvt->window, NULL, 0, 0, frame.right - frame.left, frame.bottom - frame.top, flags );
               }
            }
         }
         break;

      case GT_MSGBOX:
         if( !info->newValue || IS_LOGICAL( info->newValue ) || IS_NIL( info->newValue ) )
         {
            info->result = ItemPutL( info->result, wvt->msgAlert );
            if( info->newValue && IS_LOGICAL( info->newValue ) )
               wvt->msgAlert = ItemGetL( info->newValue );
         }
         else
            info->result = ItemPutNI( info->result, gt_wvt_MessageBox( wvt, info->newValue, info->newValue2 ) );
         break;

      case GT_DISPIMAGE:
      {
         /* the image is a BMP or PNG file name or raw
         pixels { data, nWidth, nHeight, [nDepth] } with 1, 16, 24 or 32 bits; an empty file name
         restores the text in the area. The area is { nLeft, nTop } for the natural size,
         { nLeft, nTop, nRight, nBottom } to stretch, .T. to fit centred, or NIL for the screen */
         ITEM     *image = info->newValue;
         ITEM     *areaItem = info->newValue2;
         int       restore = GT_WVT_IS( image, IT_STRING ) && ItemGetCLen( image ) == 0;
         int       result = 0;
         uint32_t *source = NULL; /* 0xAARRGGBB with straight alpha */
         int       srcW = 0, srcH = 0, scrW, scrH;
         double    destX = 0.0, destY = 0.0, destW, destH;

         gt_wvt_BeginGfx( gt, wvt );
         scrW = gt_wvt_CanvasToLogical( wvt, wvt->canvasWidth, 0 );
         scrH = gt_wvt_CanvasToLogical( wvt, wvt->canvasHeight, 1 );
         destW = scrW;
         destH = scrH;

         if( GT_WVT_IS( image, IT_STRING ) && !restore )
         {
            HRESULT                comInit = CoInitializeEx( NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );
            wchar_t               *fileName = gt_wvt_ItemToWide( image );
            IWICImagingFactory    *factory = NULL;
            IWICBitmapDecoder     *decoder = NULL;
            IWICBitmapFrameDecode *frame = NULL;
            IWICFormatConverter   *converter = NULL;
            IWICBitmapSource      *bitmap;
            const GUID            *format = &GUID_WICPixelFormat32bppBGRA;
            DWORD                  context = CLSCTX_INPROC_SERVER;
            DWORD                  access = GENERIC_READ;
            WICDecodeOptions       options = WICDecodeMetadataCacheOnDemand;
            WICBitmapDitherType    dither = WICBitmapDitherTypeNone;
            WICBitmapPaletteType   palette = WICBitmapPaletteTypeCustom;
            void                  *object = NULL;
            GUID                   container;
            UINT                   width = 0, height = 0;
            int                    supported = 0;
            HRESULT                hr;

            hr = CoCreateInstance( &CLSID_WICImagingFactory, NULL, context, &IID_IWICImagingFactory, &object );
            factory = ( IWICImagingFactory * )object;
            if( SUCCEEDED( hr ) )
               hr = factory->lpVtbl->CreateDecoderFromFilename( factory, fileName, NULL, access, options, &decoder );
            if( SUCCEEDED( hr ) )
               hr = decoder->lpVtbl->GetContainerFormat( decoder, &container );
            if( SUCCEEDED( hr ) )
            {
               if( IsEqualGUID( &container, &GUID_ContainerFormatBmp ) )
                  supported = 1;
               if( IsEqualGUID( &container, &GUID_ContainerFormatPng ) )
                  supported = 1;
               if( !supported )
                  hr = E_FAIL;
            }
            if( SUCCEEDED( hr ) )
               hr = decoder->lpVtbl->GetFrame( decoder, 0, &frame );
            if( SUCCEEDED( hr ) )
               hr = factory->lpVtbl->CreateFormatConverter( factory, &converter );
            if( SUCCEEDED( hr ) )
            {
               bitmap = ( IWICBitmapSource * )frame;
               hr = converter->lpVtbl->Initialize( converter, bitmap, format, dither, NULL, 0.0, palette );
            }
            if( SUCCEEDED( hr ) )
               hr = converter->lpVtbl->GetSize( converter, &width, &height );
            if( SUCCEEDED( hr ) && ( width == 0 || height == 0 || width > INT_MAX || height > INT_MAX ) )
               hr = E_FAIL;
            if( SUCCEEDED( hr ) && ( uint64_t )width * height * 4 > UINT_MAX )
               hr = E_FAIL;
            if( SUCCEEDED( hr ) )
            {
               source = ( uint32_t * )xgrab( ( size_t )width * height * 4 );
               hr = converter->lpVtbl->CopyPixels( converter, NULL, width * 4, width * height * 4, ( BYTE * )source );
               if( SUCCEEDED( hr ) )
               {
                  srcW = ( int )width;
                  srcH = ( int )height;
               }
               else
               {
                  xfree( source );
                  source = NULL;
               }
            }
            if( converter )
               converter->lpVtbl->Release( converter );
            if( frame )
               frame->lpVtbl->Release( frame );
            if( decoder )
               decoder->lpVtbl->Release( decoder );
            if( factory )
               factory->lpVtbl->Release( factory );
            if( SUCCEEDED( comInit ) )
               CoUninitialize();
            xfree( fileName );
         }
         else if( GT_WVT_IS( image, IT_ARRAY ) && ArrayLen( image ) >= 3 )
         {
            ITEM          *data = ArrayGetItemPtr( image, 1 );
            int            width = ArrayGetNI( image, 2 );
            int            height = ArrayGetNI( image, 3 );
            int            depth = IIF( ArrayLen( image ) == 4, ArrayGetNI( image, 4 ), 32 );
            int            tight = 0, pitch = 0, x, y;
            int            accepted;
            const uint8_t *pixels = NULL;

            if( depth == 0 )
               depth = 32;
            accepted = width > 0 && height > 0 && ( depth == 1 || depth == 16 || depth == 24 || depth == 32 );
            if( accepted && ( ( int64_t )width * depth > INT_MAX - 7 || ( uint64_t )width * height > SIZE_MAX / 4 ) )
               accepted = 0;
            if( accepted )
            {
               /* rows are aligned to 4 bytes, unless a string holds exactly the tight rows */
               tight = ( width * depth + 7 ) / 8;
               pitch = ( tight + 3 ) & ~3;
               if( GT_WVT_IS( data, IT_STRING ) )
               {
                  if( ItemGetCLen( data ) == ( size_t )height * tight )
                     pitch = tight;
                  if( ItemGetCLen( data ) >= ( size_t )height * pitch )
                     pixels = ( const uint8_t * )ItemGetCPtr( data );
               }
               else
                  pixels = ( const uint8_t * )ItemGetPtr( data );
            }

            if( pixels )
            {
               srcW = width;
               srcH = height;
               source = ( uint32_t * )xgrab( ( size_t )width * height * 4 );
               for( y = 0; y < height; ++y )
               {
                  const uint8_t *row = pixels + ( size_t )y * pitch;
                  uint32_t      *target = source + ( size_t )y * width;

                  for( x = 0; x < width; ++x )
                  {
                     switch( depth )
                     {
                        case 1: target[x] = gt_wvt_monoColors[( row[x >> 3] >> ( 7 - ( x & 7 ) ) ) & 1]; break;
                        case 16:
                        {
                           /* RGB565, each channel widened by repeating its high bits */
                           unsigned value = row[x * 2] | ( unsigned )row[x * 2 + 1] << 8;
                           unsigned red = value >> 11, green = ( value >> 5 ) & 0x3F, blue = value & 0x1F;

                           red = red << 3 | red >> 2;
                           green = green << 2 | green >> 4;
                           blue = blue << 3 | blue >> 2;
                           target[x] = 0xFF000000u | red << 16 | green << 8 | blue;
                           break;
                        }
                        case 24: /* bytes R, G, B */
                        {
                           const uint8_t *pixel = row + x * 3;

                           target[x] = 0xFF000000u | ( uint32_t )pixel[0] << 16 | ( uint32_t )pixel[1] << 8 | pixel[2];
                           break;
                        }
                        default: /* XRGB8888: bytes B, G, R, unused */
                        {
                           const uint8_t *pixel = row + x * 4;

                           target[x] = 0xFF000000u | ( uint32_t )pixel[2] << 16 | ( uint32_t )pixel[1] << 8 | pixel[0];
                           break;
                        }
                     }
                  }
               }
            }
         }

         if( restore || source )
         {
            int valid = 1;

            if( GT_WVT_IS( areaItem, IT_ARRAY ) )
            {
               int     left = ArrayGetNI( areaItem, 1 );
               int     top = ArrayGetNI( areaItem, 2 );
               int64_t width, height;

               destX = left;
               destY = top;
               if( ArrayLen( areaItem ) == 2 )
               {
                  width = IIF( source, srcW, ( int64_t )scrW - left );
                  height = IIF( source, srcH, ( int64_t )scrH - top );
               }
               else
               {
                  width = ( int64_t )ArrayGetNI( areaItem, 3 ) - left + 1;
                  height = ( int64_t )ArrayGetNI( areaItem, 4 ) - top + 1;
               }
               valid = width > 0 && height > 0 && width <= INT_MAX && height <= INT_MAX;
               destW = ( double )width;
               destH = ( double )height;
            }
            else if( source && ItemGetL( areaItem ) )
            {
               double fitX = ( double )scrW / srcW;
               double fitY = ( double )scrH / srcH;
               double scale = MIN( fitX, fitY );
               int    width = MAX( ( int )floor( srcW * scale + 0.5 ), 1 );
               int    height = MAX( ( int )floor( srcH * scale + 0.5 ), 1 );

               destX = ( scrW - width ) / 2;
               destY = ( scrH - height ) / 2;
               destW = width;
               destH = height;
            }

            if( valid && destX < scrW && destY < scrH && destX + destW > 0.0 && destY + destH > 0.0 )
            {
               /* the logical area in window pixels */
               double scaleX = ( double )wvt->cellSize.x / gt_wvt_CellLogical( wvt, 0 );
               double scaleY = ( double )wvt->cellSize.y / gt_wvt_CellLogical( wvt, 1 );
               int    left = ( int )floor( MAX( destX, 0.0 ) * scaleX );
               int    top = ( int )floor( MAX( destY, 0.0 ) * scaleY );
               double areaRight = MIN( destX + destW, ( double )scrW );
               double areaBottom = MIN( destY + destH, ( double )scrH );
               int    right = MIN( ( int )ceil( areaRight * scaleX ), wvt->canvasWidth ) - 1;
               int    bottom = MIN( ( int )ceil( areaBottom * scaleY ), wvt->canvasHeight ) - 1;
               int    x, y;

               if( restore )
               {
                  int rowTop = top / wvt->cellSize.y;
                  int colLeft = left / wvt->cellSize.x;
                  int rowBottom = bottom / wvt->cellSize.y;
                  int colRight = right / wvt->cellSize.x;

                  GTSELF_EXPOSEAREA( gt, rowTop, colLeft, rowBottom, colRight );
                  gt_wvt_super.Refresh( gt );
               }
               else
               {
                  /* linear filtering and alpha blending of the image;
                  a pixel belongs to the image when its centre is inside the area */
                  for( y = top; y <= bottom; ++y )
                  {
                     double v = ( ( y + 0.5 ) / scaleY - destY ) / destH * srcH - 0.5;
                     int    v0 = ( int )floor( v );
                     double fy = v - v0;
                     int    r0 = MAX( 0, MIN( v0, srcH - 1 ) ), r1 = MAX( 0, MIN( v0 + 1, srcH - 1 ) );
                     uint32_t *dst = wvt->pixels + ( size_t )y * wvt->canvasWidth;

                     if( ( y + 0.5 ) / scaleY < destY || ( y + 0.5 ) / scaleY >= destY + destH )
                        continue;
                     for( x = left; x <= right; ++x )
                     {
                        double u = ( ( x + 0.5 ) / scaleX - destX ) / destW * srcW - 0.5;
                        int    u0 = ( int )floor( u );
                        double fx = u - u0;
                        int    c0 = MAX( 0, MIN( u0, srcW - 1 ) ), c1 = MAX( 0, MIN( u0 + 1, srcW - 1 ) );
                        uint32_t p00 = source[( size_t )r0 * srcW + c0], p01 = source[( size_t )r0 * srcW + c1];
                        uint32_t p10 = source[( size_t )r1 * srcW + c0], p11 = source[( size_t )r1 * srcW + c1];
                        double   channel[4], alpha;
                        uint32_t red, green, blue;
                        int      shift;

                        if( ( x + 0.5 ) / scaleX < destX || ( x + 0.5 ) / scaleX >= destX + destW )
                           continue;
                        for( shift = 0; shift < 4; ++shift )
                        {
                           int    bits = shift * 8;
                           double upper = ( p00 >> bits & 0xFF ) * ( 1.0 - fx ) + ( p01 >> bits & 0xFF ) * fx;
                           double lower = ( p10 >> bits & 0xFF ) * ( 1.0 - fx ) + ( p11 >> bits & 0xFF ) * fx;

                           channel[shift] = upper * ( 1.0 - fy ) + lower * fy;
                        }
                        alpha = channel[3] / 255.0;
                        red = ( uint32_t )( channel[2] * alpha + ( dst[x] >> 16 & 0xFF ) * ( 1.0 - alpha ) + 0.5 );
                        green = ( uint32_t )( channel[1] * alpha + ( dst[x] >> 8 & 0xFF ) * ( 1.0 - alpha ) + 0.5 );
                        blue = ( uint32_t )( channel[0] * alpha + ( dst[x] & 0xFF ) * ( 1.0 - alpha ) + 0.5 );
                        dst[x] = red << 16 | green << 8 | blue;
                     }
                  }
                  gt_wvt_InvalidateCanvas( wvt );
               }
               result = 1;
            }
         }

         xfree( source );
         info->result = ItemPutL( info->result, result );
         break;
      }

      default: return gt_wvt_super.Info( gt, type, info );
   }

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Graphics on the canvas

   GfxPrimitive() parameters may have different meanings: the color is bottom for PUTPIXEL
   and FLOODFILL. Red is top, green left and blue bottom for MAKECOLOR.
   Colors are 0xRRGGBB, which is also the canvas pixel format.
   --------------------------------------------------------------------------------------------- */

/* The clip in logical pixels, inside the canvas. */
static int gt_wvt_GetGfxClip( GT_WVT *wvt, RECT *clip )
{
   int width = gt_wvt_CanvasToLogical( wvt, wvt->canvasWidth, 0 );
   int height = gt_wvt_CanvasToLogical( wvt, wvt->canvasHeight, 1 );

   if( wvt->clipOn )
   {
      clip->left = MAX( wvt->clipLeft, 0 );
      clip->top = MAX( wvt->clipTop, 0 );
      clip->right = MIN( wvt->clipRight, width - 1 );
      clip->bottom = MIN( wvt->clipBottom, height - 1 );
   }
   else
   {
      clip->left = clip->top = 0;
      clip->right = width - 1;
      clip->bottom = height - 1;
   }

   return clip->left <= clip->right && clip->top <= clip->bottom;
}

/* Fills the window pixels of the logical rectangle left..right, top..bottom (inclusive), as the
   logical canvas is stretched to the window. */
static void gt_wvt_FillLogical( GT_WVT *wvt, int64_t left, int64_t top, int64_t right, int64_t bottom, uint32_t color )
{
   int x0 = MAX( gt_wvt_CanvasToPixel( wvt, ( double )left, 0 ), 0 );
   int y0 = MAX( gt_wvt_CanvasToPixel( wvt, ( double )top, 1 ), 0 );
   int x1 = MIN( gt_wvt_CanvasToPixel( wvt, ( double )right + 1, 0 ), wvt->canvasWidth );
   int y1 = MIN( gt_wvt_CanvasToPixel( wvt, ( double )bottom + 1, 1 ), wvt->canvasHeight );
   int x, y;

   for( y = y0; y < y1; ++y )
   {
      uint32_t *row = wvt->pixels + ( size_t )y * wvt->canvasWidth;

      for( x = x0; x < x1; ++x )
         row[x] = color;
   }
}

static void gt_wvt_GfxPlot( GT_WVT *wvt, const RECT *clip, int64_t x, int64_t y, uint32_t color )
{
   if( x >= clip->left && x <= clip->right && y >= clip->top && y <= clip->bottom )
      gt_wvt_FillLogical( wvt, x, y, x, y, color );
}

static int gt_wvt_OutCode( const RECT *clip, int64_t x, int64_t y )
{
   int code = 0;

   if( x < clip->left )
      code |= 1;
   if( x > clip->right )
      code |= 2;
   if( y < clip->top )
      code |= 4;
   if( y > clip->bottom )
      code |= 8;

   return code;
}

/* Cohen-Sutherland clipping of the end points, then Bresenham. */
static void gt_wvt_GfxLine( GT_WVT *wvt, const RECT *clip, int64_t top, int64_t left, int64_t bottom, int64_t right,
                            uint32_t color )
{
   int     code1 = gt_wvt_OutCode( clip, left, top ), code2 = gt_wvt_OutCode( clip, right, bottom );
   int64_t dx, dy, error;
   int     sx, sy;

   while( code1 | code2 )
   {
      int     code;
      int64_t x = 0, y = 0;

      if( code1 & code2 )
         return;

      code = IIF( code1, code1, code2 );
      if( code & 4 )
      {
         y = clip->top;
         x = left + ( right - left ) * ( y - top ) / ( bottom - top );
      }
      else if( code & 8 )
      {
         y = clip->bottom;
         x = left + ( right - left ) * ( y - top ) / ( bottom - top );
      }
      else if( code & 1 )
      {
         x = clip->left;
         y = top + ( bottom - top ) * ( x - left ) / ( right - left );
      }
      else
      {
         x = clip->right;
         y = top + ( bottom - top ) * ( x - left ) / ( right - left );
      }

      if( code == code1 )
      {
         left = x;
         top = y;
         code1 = gt_wvt_OutCode( clip, left, top );
      }
      else
      {
         right = x;
         bottom = y;
         code2 = gt_wvt_OutCode( clip, right, bottom );
      }
   }

   dx = IIF( left < right, right - left, left - right );
   dy = IIF( top < bottom, bottom - top, top - bottom );
   sx = IIF( left < right, 1, -1 );
   sy = IIF( top < bottom, 1, -1 );
   error = dx - dy;

   for( ;; )
   {
      int64_t twice;

      gt_wvt_GfxPlot( wvt, clip, left, top, color );

      if( left == right && top == bottom )
         break;

      twice = error * 2;

      if( twice > -dy )
      {
         error -= dy;
         left += sx;
      }

      if( twice < dx )
      {
         error += dx;
         top += sy;
      }
   }
}

static void gt_wvt_GfxEllipse( GT_WVT *wvt, const RECT *clip, int centerY, int centerX, int radiusY, int radiusX,
                               int filled, uint32_t color )
{
   int64_t start, end, position;

   if( radiusY < 0 || radiusX < 0 )
      return;

   if( radiusY == 0 )
   {
      int64_t left = ( int64_t )centerX - radiusX, right = ( int64_t )centerX + radiusX;

      gt_wvt_GfxLine( wvt, clip, centerY, left, centerY, right, color );
      return;
   }

   if( radiusX == 0 )
   {
      int64_t top = ( int64_t )centerY - radiusY, bottom = ( int64_t )centerY + radiusY;

      gt_wvt_GfxLine( wvt, clip, top, centerX, bottom, centerX, color );
      return;
   }

   start = MAX( ( int64_t )clip->top, ( int64_t )centerY - radiusY );
   end = MIN( ( int64_t )clip->bottom, ( int64_t )centerY + radiusY );

   for( position = start; position <= end; ++position )
   {
      double  ratio = ( ( double )position - centerY ) / radiusY;
      double  value = 1.0 - ratio * ratio;
      int64_t offset = ( int64_t )floor( radiusX * sqrt( MAX( value, 0.0 ) ) + 0.5 );
      int64_t left = ( int64_t )centerX - offset;
      int64_t right = ( int64_t )centerX + offset;

      if( filled )
         gt_wvt_GfxLine( wvt, clip, position, left, position, right, color );
      else
      {
         gt_wvt_GfxPlot( wvt, clip, left, position, color );
         gt_wvt_GfxPlot( wvt, clip, right, position, color );
      }
   }

   if( !filled )
   {
      start = MAX( ( int64_t )clip->left, ( int64_t )centerX - radiusX );
      end = MIN( ( int64_t )clip->right, ( int64_t )centerX + radiusX );

      for( position = start; position <= end; ++position )
      {
         double  ratio = ( ( double )position - centerX ) / radiusX;
         double  value = 1.0 - ratio * ratio;
         int64_t offset = ( int64_t )floor( radiusY * sqrt( MAX( value, 0.0 ) ) + 0.5 );

         gt_wvt_GfxPlot( wvt, clip, position, ( int64_t )centerY - offset, color );
         gt_wvt_GfxPlot( wvt, clip, position, ( int64_t )centerY + offset, color );
      }
   }
}

/* Graphics need the window and the current text on the canvas. */
static void gt_wvt_BeginGfx( GT_BASE *gt, GT_WVT *wvt )
{
   gt_wvt_CreateConsoleWindow( wvt );
   gt_wvt_super.Refresh( gt );
   GdiFlush();
}

static int gt_wvt_gfPrimitive( GT_BASE *gt, int type, int top, int left, int bottom, int right, int color )
{
   GT_WVT *wvt = GT_WVT_GET( gt );
   int    result = 0;

   switch( type )
   {
      case GFX_ACQUIRESCREEN:
         gt_wvt_super.Refresh( gt );
         ++wvt->gfxDepth;
         GTSELF_DISPBEGIN( gt );
         result = 1;
         break;
      case GFX_RELEASESCREEN:
         if( wvt->gfxDepth > 0 )
            --wvt->gfxDepth;
         result = 1;
         GTSELF_DISPEND( gt );
         break;

      case GFX_MAKECOLOR:
      {
         int red = MIN( MAX( top, 0 ), 255 );
         int green = MIN( MAX( left, 0 ), 255 );
         int blue = MIN( MAX( bottom, 0 ), 255 );

         result = ( red << 16 ) | ( green << 8 ) | blue;
         break;
      }

      case GFX_CLIPTOP: result = wvt->clipTop; break;
      case GFX_CLIPLEFT: result = wvt->clipLeft; break;
      case GFX_CLIPBOTTOM: result = wvt->clipBottom; break;
      case GFX_CLIPRIGHT: result = wvt->clipRight; break;
      case GFX_SETCLIP:
         /* inclusive top, left, bottom and right coordinates; all zeros remove the clip */
         if( top == 0 && left == 0 && bottom == 0 && right == 0 )
         {
            wvt->clipTop = 0;
            wvt->clipLeft = 0;
            wvt->clipBottom = 0;
            wvt->clipRight = 0;
            wvt->clipOn = 0;
         }
         else
         {
            wvt->clipTop = MIN( top, bottom );
            wvt->clipLeft = MIN( left, right );
            wvt->clipBottom = MAX( top, bottom );
            wvt->clipRight = MAX( left, right );
            wvt->clipOn = 1;
         }
         result = 1;
         break;

      /* the portable SOLID drawing mode */
      case GFX_DRAWINGMODE: result = GFX_MODE_SOLID; break;

      case GFX_GETPIXEL:
      {
         int screenHeight, screenWidth;

         gt_wvt_BeginGfx( gt, wvt );
         screenHeight = gt_wvt_CanvasToLogical( wvt, wvt->canvasHeight, 1 );
         screenWidth = gt_wvt_CanvasToLogical( wvt, wvt->canvasWidth, 0 );
         if( top >= 0 && left >= 0 && top < screenHeight && left < screenWidth )
         {
            /* the first window pixel of the logical pixel */
            int y = MIN( gt_wvt_CanvasToPixel( wvt, top, 1 ), wvt->canvasHeight - 1 );
            int x = MIN( gt_wvt_CanvasToPixel( wvt, left, 0 ), wvt->canvasWidth - 1 );

            result = ( int )( wvt->pixels[( size_t )y * wvt->canvasWidth + x] & 0xFFFFFF );
         }
         break;
      }

      case GFX_PUTPIXEL:
      case GFX_LINE:
      case GFX_RECT:
      case GFX_FILLEDRECT:
      case GFX_ELLIPSE:
      case GFX_FILLEDELLIPSE:
      case GFX_FLOODFILL:
      {
         RECT     clip;
         uint32_t rgb;

         if( type == GFX_PUTPIXEL || type == GFX_FLOODFILL )
            color = bottom;
         rgb = ( uint32_t )color & 0xFFFFFF;

         gt_wvt_BeginGfx( gt, wvt );

         if( gt_wvt_GetGfxClip( wvt, &clip ) )
         {
            switch( type )
            {
               case GFX_PUTPIXEL: gt_wvt_GfxPlot( wvt, &clip, left, top, rgb ); break;
               case GFX_LINE: gt_wvt_GfxLine( wvt, &clip, top, left, bottom, right, rgb ); break;
               case GFX_RECT:
                  gt_wvt_GfxLine( wvt, &clip, top, left, top, right, rgb );
                  gt_wvt_GfxLine( wvt, &clip, bottom, left, bottom, right, rgb );
                  gt_wvt_GfxLine( wvt, &clip, top, left, bottom, left, rgb );
                  gt_wvt_GfxLine( wvt, &clip, top, right, bottom, right, rgb );
                  break;
               case GFX_FILLEDRECT:
               {
                  int boxTop = MAX( MIN( top, bottom ), ( int )clip.top );
                  int boxLeft = MAX( MIN( left, right ), ( int )clip.left );
                  int boxBottom = MIN( MAX( top, bottom ), ( int )clip.bottom );
                  int boxRight = MIN( MAX( left, right ), ( int )clip.right );

                  if( boxTop <= boxBottom && boxLeft <= boxRight )
                     gt_wvt_FillLogical( wvt, boxLeft, boxTop, boxRight, boxBottom, rgb );
                  break;
               }
               case GFX_ELLIPSE: gt_wvt_GfxEllipse( wvt, &clip, top, left, bottom, right, 0, rgb ); break;
               case GFX_FILLEDELLIPSE: gt_wvt_GfxEllipse( wvt, &clip, top, left, bottom, right, 1, rgb ); break;
               case GFX_FLOODFILL:
                  /* the 4-connected area of the start pixel color inside the clip gets the new color;
               it is filled in window pixels, inside the window pixels of the logical clip */
                  if( left >= clip.left && left <= clip.right && top >= clip.top && top <= clip.bottom )
                  {
                     uint32_t *pixels = wvt->pixels;
                     int       width = wvt->canvasWidth;
                     int       startX = gt_wvt_CanvasToPixel( wvt, left, 0 );
                     int       startY = gt_wvt_CanvasToPixel( wvt, top, 1 );
                     uint32_t  srcColor = pixels[( size_t )startY * width + startX];

                     clip.left = gt_wvt_CanvasToPixel( wvt, clip.left, 0 );
                     clip.top = gt_wvt_CanvasToPixel( wvt, clip.top, 1 );
                     clip.right = MIN( gt_wvt_CanvasToPixel( wvt, clip.right + 1, 0 ), wvt->canvasWidth ) - 1;
                     clip.bottom = MIN( gt_wvt_CanvasToPixel( wvt, clip.bottom + 1, 1 ), wvt->canvasHeight ) - 1;
                     if( srcColor != rgb )
                     {
                        size_t  used = 0;
                        size_t  count = ( size_t )width * wvt->canvasHeight;
                        size_t *stack = ( size_t * )xgrabArray( count, sizeof( size_t ) );

                        pixels[( size_t )startY * width + startX] = rgb;
                        stack[used++] = ( size_t )startY * width + startX;

                        while( used > 0 )
                        {
                           size_t index = stack[--used];
                           int    x = ( int )( index % width );
                           int    y = ( int )( index / width );
                           int    k;

                           for( k = 0; k < 4; ++k )
                           {
                              int nx = x + gtFloodDX[k];
                              int ny = y + gtFloodDY[k];

                              if( nx >= clip.left && nx <= clip.right && ny >= clip.top && ny <= clip.bottom )
                              {
                                 size_t next = ( size_t )ny * width + nx;

                                 if( pixels[next] == srcColor )
                                 {
                                    pixels[next] = rgb;
                                    stack[used++] = next;
                                 }
                              }
                           }
                        }

                        xfree( stack );
                     }
                  }
                  break;
            }
            gt_wvt_InvalidateCanvas( wvt );
         }

         result = 1;
         break;
      }

      default: return gt_wvt_super.GfxPrimitive( gt, type, top, left, bottom, right, color );
   }

   return result;
}

/* Text in pixels with a transparent background; the cell font face scaled to size x width. */
static void gt_wvt_gfText( GT_BASE *gt, int top, int left, const char *text, int color, int size, int charWidth )
{
   GT_WVT   *wvt = GT_WVT_GET( gt );
   int      height, width, length, count, index, saved, screenWidth, screenHeight;
   int      textX, textY;
   wchar_t *wideText;
   int     *advances;
   HFONT    font, oldFont;
   RECT     clip, area;

   gt_wvt_BeginGfx( gt, wvt );

   /* sizes and the position are logical pixels; the text is drawn with a font of the window */
   screenWidth = gt_wvt_CanvasToLogical( wvt, wvt->canvasWidth, 0 );
   screenHeight = gt_wvt_CanvasToLogical( wvt, wvt->canvasHeight, 1 );
   height = IIF( size == 0, gt_wvt_CellLogical( wvt, 1 ), MIN( size, screenHeight ) );
   width = IIF( charWidth == 0, MAX( height / 2, 1 ), MIN( charWidth, screenWidth ) );

   if( ( int64_t )top + height <= 0 || top >= screenHeight || !gt_wvt_GetGfxClip( wvt, &clip ) )
      return;

   height = IIF( size == 0, wvt->cellSize.y, MAX( gt_wvt_CanvasToPixel( wvt, height, 1 ), 1 ) );
   width = MAX( gt_wvt_CanvasToPixel( wvt, width, 0 ), 1 );

   wideText = gt_wvt_ToWide( text, strlen( text ), &length );
   for( count = 0; count < length && wideText[count] != L'\r' && wideText[count] != L'\n'; ++count )
      ;

   advances = ( int * )xgrabArray( ( size_t )count + 1, sizeof( int ) );
   for( index = 0; index < count; ++index )
      advances[index] = width;

   font = gt_wvt_GetFont( wvt->fontFace, height, width, wvt->fontWeight, wvt->fontQuality );
   saved = SaveDC( wvt->canvasDc );
   oldFont = ( HFONT )SelectObject( wvt->canvasDc, font );
   area.left = gt_wvt_CanvasToPixel( wvt, clip.left, 0 );
   area.top = gt_wvt_CanvasToPixel( wvt, clip.top, 1 );
   area.right = gt_wvt_CanvasToPixel( wvt, clip.right + 1, 0 );
   area.bottom = gt_wvt_CanvasToPixel( wvt, clip.bottom + 1, 1 );
   IntersectClipRect( wvt->canvasDc, area.left, area.top, area.right, area.bottom );
   SetBkMode( wvt->canvasDc, TRANSPARENT );
   SetTextColor( wvt->canvasDc, RGB( ( color >> 16 ) & 0xFF, ( color >> 8 ) & 0xFF, color & 0xFF ) );
   textX = gt_wvt_CanvasToPixel( wvt, left, 0 );
   textY = gt_wvt_CanvasToPixel( wvt, top, 1 );
   ExtTextOutW( wvt->canvasDc, textX, textY, 0, NULL, wideText, ( UINT )count, advances );
   SelectObject( wvt->canvasDc, oldFont );
   RestoreDC( wvt->canvasDc, saved );
   DeleteObject( font );

   xfree( advances );
   xfree( wideText );
   gt_wvt_InvalidateCanvas( wvt );
}

/* Fills x0..x1-1, y0..y1-1 of a cell on the canvas, clipped to the cell. */
static void gt_wvt_FillCell( GT_WVT *wvt, const RECT *cell, int x0, int y0, int x1, int y1, uint32_t color )
{
   int x, y;

   x0 = MAX( x0, 0 );
   y0 = MAX( y0, 0 );
   x1 = MIN( x1, ( int )( cell->right - cell->left ) );
   y1 = MIN( y1, ( int )( cell->bottom - cell->top ) );

   for( y = y0; y < y1; ++y )
   {
      uint32_t *row = wvt->pixels + ( size_t )( cell->top + y ) * wvt->canvasWidth + cell->left;

      for( x = x0; x < x1; ++x )
         row[x] = color;
   }
}

/* One arm of a box drawing character, from the edge of the cell towards its centre, across
   q0..q1-1 from the centre line. The arm reaches the centre and goes on for -start pixels;
   a positive start stops it before the centre. Arms: 0 up, 1 right, 2 down, 3 left. */
static void gt_wvt_BoxArm( GT_WVT *wvt, const RECT *cell, int arm, int start, int q0, int q1, uint32_t color )
{
   int width = cell->right - cell->left, height = cell->bottom - cell->top;
   int cx = width / 2, cy = height / 2;

   switch( arm )
   {
      case 0: gt_wvt_FillCell( wvt, cell, cx + q0, 0, cx + q1, cy - start + 1, color ); break;
      case 1: gt_wvt_FillCell( wvt, cell, cx + start, cy + q0, width, cy + q1, color ); break;
      case 2: gt_wvt_FillCell( wvt, cell, cx + q0, cy + start, cx + q1, height, color ); break;
      default: gt_wvt_FillCell( wvt, cell, 0, cy + q0, cx - start + 1, cy + q1, color ); break;
   }
}

/* Cells are painted on the canvas; the window gets them through WM_PAINT. Every cell is
   drawn and clipped on its own, so a glyph wider than its cell (for example
   "—" in Courier New) cannot leave pixels in a neighbouring cell that is not redrawn.

   GDI uses font fallback (Uniscribe) only for text that needs complex processing, and one
   character alone never does. A character outside ASCII is therefore followed by U+200B
   (zero width space), which is placed after the cell and clipped away, so glyphs missing
   from Courier New come from a fallback font instead of being drawn as boxes. */
static void gt_wvt_Redraw( GT_BASE *gt, int row, int startCol, int size )
{
   GT_WVT   *wvt = GT_WVT_GET( gt );
   int      drawBox = ( wvt->fontAttribute & GT_FONTA_DRAWBOX ) != 0;
   int      flushed = 0;
   int      col, color;
   int      fits;
   UINT     textLength;
   uint32_t fore, back;
   INT      advance[2];
   uint8_t  attr;
   uint16_t character;
   wchar_t  text[2];
   RECT     cell, rect;

   const GT_GLYPH *glyph;

   if( !wvt->canvasDc )
   {
      wvt->openRequested = 1;
      return;
   }

   SetBkMode( wvt->canvasDc, OPAQUE );
   cell.top = row * wvt->cellSize.y;
   cell.bottom = cell.top + wvt->cellSize.y;
   advance[0] = wvt->cellSize.x;
   advance[1] = 0;
   text[1] = 0x200B;

   for( col = startCol; col < startCol + size; ++col )
   {
      if( !GTSELF_GETSCRCHAR( gt, row, col, &color, &attr, &character ) )
         break;
      gtCellColors( wvt->gt, wvt->colors, row, col, color, &fore, &back );

      cell.left = col * wvt->cellSize.x;
      cell.right = cell.left + wvt->cellSize.x;

      /* GT_FONTA_DRAWBOX: box drawing characters and blocks fill the whole cell, as a
         bitmap font does, so frames join without gaps between rows. Pixels written
         directly are not clipped like GDI output, and the canvas gets a new grid size only
         when SetMode() creates it again, so the cell is checked against the canvas. */
      fits = cell.right <= wvt->canvasWidth && cell.bottom <= wvt->canvasHeight;

      /* GtSetGlyph(): the picture of the character in place of its glyph, stretched over the
         cell; where the picture covers a part of a pixel, the colors are mixed */
      glyph = gtGlyphFind( character );
      if( glyph && fits )
      {
         int width = wvt->cellSize.x, height = wvt->cellSize.y;
         int x, y;

         if( !flushed )
         {
            GdiFlush();
            flushed = 1;
         }

         for( y = 0; y < height; ++y )
         {
            uint32_t *line = wvt->pixels + ( size_t )( cell.top + y ) * wvt->canvasWidth + cell.left;

            for( x = 0; x < width; ++x )
            {
               uint32_t alpha = ( uint32_t )gtGlyphAlpha( glyph, x, y, width, height ), rest = 255 - alpha;

               if( alpha == 0 || alpha == 255 )
                  line[x] = IIF( alpha, fore, back );
               else
                  line[x] = ( ( ( fore >> 16 & 0xFF ) * alpha + ( back >> 16 & 0xFF ) * rest ) / 255 ) << 16 |
                            ( ( ( fore >> 8 & 0xFF ) * alpha + ( back >> 8 & 0xFF ) * rest ) / 255 ) << 8 |
                            ( ( fore & 0xFF ) * alpha + ( back & 0xFF ) * rest ) / 255;
            }
         }
         continue;
      }

      if( drawBox && character >= 0x2500 && character <= 0x259F && fits )
      {
         int width = wvt->cellSize.x, height = wvt->cellSize.y;
         int cx = width / 2, cy = height / 2;
         int light = MAX( 1, ( width + 4 ) / 10 ), heavy = light * 2;
         int x, y, k;

         if( !flushed )
         {
            /* text still waiting in the GDI batch must not cover the pixels written below */
            GdiFlush();
            flushed = 1;
         }
         gt_wvt_FillCell( wvt, &cell, 0, 0, width, height, back );

         if( character == 0x2580 ) /* upper half */
            gt_wvt_FillCell( wvt, &cell, 0, 0, width, height / 2, fore );
         else if( character >= 0x2581 && character <= 0x2588 ) /* lower eighths up to the full block */
         {
            int top = height - MAX( 1, height * ( character - 0x2580 ) / 8 );

            gt_wvt_FillCell( wvt, &cell, 0, top, width, height, fore );
         }
         else if( character >= 0x2589 && character <= 0x258F ) /* left eighths */
            gt_wvt_FillCell( wvt, &cell, 0, 0, MAX( 1, width * ( 0x2590 - character ) / 8 ), height, fore );
         else if( character == 0x2590 ) /* right half */
            gt_wvt_FillCell( wvt, &cell, width / 2, 0, width, height, fore );
         else if( character >= 0x2591 && character <= 0x2593 )
         {
            /* shades of 25, 50 and 75 percent; the pattern follows the canvas, so cells tile */
            for( y = 0; y < height; ++y )
               for( x = 0; x < width; ++x )
               {
                  int ax = cell.left + x, ay = cell.top + y;
                  int filled;

                  if( character == 0x2591 )
                     filled = ax % 2 == 0 && ay % 2 == 0;
                  else if( character == 0x2592 )
                     filled = ( ax + ay ) % 2 == 0;
                  else
                     filled = ax % 2 == 0 || ay % 2 == 0;
                  if( filled )
                     gt_wvt_FillCell( wvt, &cell, x, y, x + 1, y + 1, fore );
               }
         }
         else if( character == 0x2594 ) /* upper eighth */
            gt_wvt_FillCell( wvt, &cell, 0, 0, width, MAX( 1, height / 8 ), fore );
         else if( character == 0x2595 ) /* right eighth */
            gt_wvt_FillCell( wvt, &cell, width - MAX( 1, width / 8 ), 0, width, height, fore );
         else if( character >= 0x2596 )
         {
            int quadrants = gtBoxQuadrants[character - 0x2596];

            if( quadrants & 1 )
               gt_wvt_FillCell( wvt, &cell, 0, 0, cx, cy, fore );
            if( quadrants & 2 )
               gt_wvt_FillCell( wvt, &cell, cx, 0, width, cy, fore );
            if( quadrants & 4 )
               gt_wvt_FillCell( wvt, &cell, 0, cy, cx, height, fore );
            if( quadrants & 8 )
               gt_wvt_FillCell( wvt, &cell, cx, cy, width, height, fore );
         }
         else if( character >= 0x2571 && character <= 0x2573 )
         {
            /* diagonals from corner to corner */
            int steps = ( width + height ) * 2;

            for( k = 0; k <= steps; ++k )
            {
               int left, mirror;

               x = ( width - 1 ) * k / steps;
               y = ( height - 1 ) * k / steps - light / 2;
               left = x - light / 2;
               mirror = width - 1 - x - light / 2;
               if( character != 0x2571 )
                  gt_wvt_FillCell( wvt, &cell, left, y, left + light, y + light, fore );
               if( character != 0x2572 )
                  gt_wvt_FillCell( wvt, &cell, mirror, y, mirror + light, y + light, fore );
            }
         }
         else
         {
            int arms = gtBoxArms[character - 0x2500], weight[4], wide[4], arm;
            int dashes = 0;

            if( character >= 0x2504 && character <= 0x250B )
               dashes = IIF( character <= 0x2507, 3, 4 );
            else if( character >= 0x254C && character <= 0x254F )
               dashes = 2;

            /* a double arm is two light lines with a light gap between them */
            for( arm = 0; arm < 4; ++arm )
            {
               weight[arm] = arms >> ( arm * 2 ) & 3;
               if( weight[arm] == 3 )
                  wide[arm] = light * 3;
               else if( weight[arm] == 2 )
                  wide[arm] = heavy;
               else
                  wide[arm] = IIF( weight[arm], light, 0 );
            }

            if( dashes )
            {
               /* the line is cut into equal parts, each with a gap at its end */
               int horizontal = weight[1] != 0, length = IIF( horizontal, width, height );
               int line = wide[IIF( horizontal, 1, 0 )];

               for( k = 0; k < dashes; ++k )
               {
                  int from = length * k / dashes, to = from + MAX( 1, length * 2 / ( dashes * 3 ) );

                  if( horizontal )
                     gt_wvt_FillCell( wvt, &cell, from, cy - line / 2, to, cy - line / 2 + line, fore );
                  else
                     gt_wvt_FillCell( wvt, &cell, cx - line / 2, from, cx - line / 2 + line, to, fore );
               }
            }
            else if( character >= 0x256D && character <= 0x2570 )
            {
               /* arcs: a quarter circle joins the vertical and the horizontal arm */
               int sx = IIF( character == 0x256D || character == 0x2570, 1, -1 );
               int sy = IIF( character <= 0x256E, 1, -1 );
               int radius = MIN( cx, cy ), steps = radius * 8 + 8;

               gt_wvt_BoxArm( wvt, &cell, IIF( sy > 0, 2, 0 ), radius, -( light / 2 ), light - light / 2, fore );
               gt_wvt_BoxArm( wvt, &cell, IIF( sx > 0, 1, 3 ), radius, -( light / 2 ), light - light / 2, fore );
               for( k = 0; k <= steps; ++k )
               {
                  double angle = 1.5707963267948966 * k / steps;

                  x = cx + sx * radius - sx * ( int )floor( radius * cos( angle ) + 0.5 ) - light / 2;
                  y = cy + sy * radius - sy * ( int )floor( radius * sin( angle ) + 0.5 ) - light / 2;
                  gt_wvt_FillCell( wvt, &cell, x, y, x + light, y + light, fore );
               }
            }
            else
            {
               for( arm = 0; arm < 4; ++arm )
               {
                  int positive = arm == 1 || arm == 2, opposite = ( arm + 2 ) & 3;

                  if( weight[arm] == 3 )
                  {
                     int side;

                     /* each line of a double arm stops at the inner line of a double neighbour,
                        touches a single neighbour, goes on into the opposite arm, or turns the
                        outer corner of a double arm on its other side */
                     for( side = -1; side <= 1; side += 2 )
                     {
                        int neighbour;
                        int inset, start;
                        int q0 = side * light - light / 2;

                        if( arm == 0 || arm == 2 )
                           neighbour = IIF( side < 0, 3, 1 );
                        else
                           neighbour = IIF( side < 0, 0, 2 );
                        if( weight[neighbour] == 3 )
                           inset = light;
                        else if( weight[neighbour] || weight[opposite] )
                           inset = 0;
                        else
                           inset = IIF( weight[( neighbour + 2 ) & 3] == 3, -light, 0 );
                        start = IIF( positive, inset - light / 2, inset - ( light - 1 - light / 2 ) );
                        gt_wvt_BoxArm( wvt, &cell, arm, start, q0, q0 + light, fore );
                     }
                  }
                  else if( weight[arm] )
                  {
                     /* a single arm covers the widest neighbour, so corners and junctions close */
                     int across = MAX( wide[arm], MAX( wide[( arm + 1 ) & 3], wide[( arm + 3 ) & 3] ) );
                     int start = IIF( positive, -( across / 2 ), -( across - 1 - across / 2 ) );

                     gt_wvt_BoxArm( wvt, &cell, arm, start, -( wide[arm] / 2 ), wide[arm] - wide[arm] / 2, fore );
                  }
               }
            }
         }
         continue;
      }

      text[0] = ( wchar_t )character;
      SetBkColor( wvt->canvasDc, RGB( ( back >> 16 ) & 0xFF, ( back >> 8 ) & 0xFF, back & 0xFF ) );
      SetTextColor( wvt->canvasDc, RGB( ( fore >> 16 ) & 0xFF, ( fore >> 8 ) & 0xFF, fore & 0xFF ) );
      textLength = IIF( character < 0x80, 1, 2 );
      ExtTextOutW( wvt->canvasDc, cell.left, cell.top, ETO_CLIPPED | ETO_OPAQUE, &cell, text, textLength, advance );
   }

   rect.top = rect.bottom = row;
   rect.left = startCol;
   rect.right = startCol + size - 1;
   rect = gt_wvt_GetXYFromColRowRect( wvt, rect );

   /* writing the edge cells also repaints the strip outside the grid */
   if( startCol + size >= wvt->cols )
      rect.right = SHRT_MAX;
   if( row >= wvt->rows - 1 )
      rect.bottom = SHRT_MAX;

   InvalidateRect( wvt->window, &rect, FALSE );
}

static void gt_wvt_Refresh( GT_BASE *gt )
{
   GT_WVT *wvt = GT_WVT_GET( gt );

   gt_wvt_super.Refresh( gt );

   if( !wvt->window && wvt->openRequested )
      gt_wvt_CreateConsoleWindow( wvt );

   if( wvt->window )
   {
      if( wvt->resized )
      {
         wvt->resized = 0;
         gt_wvt_super.Refresh( gt );
      }
      gt_wvt_UpdateCursor( wvt );
      gt_wvt_PumpEvents( wvt );
   }
}

/* ---------------------------------------------------------------------------------------------
   Registration
   --------------------------------------------------------------------------------------------- */

static int gt_wvt_FuncInit( GT_FUNCS *funcs )
{
   funcs->Init             = gt_wvt_Init;
   funcs->Exit             = gt_wvt_Exit;
   funcs->SetMode          = gt_wvt_SetMode;
   funcs->Redraw           = gt_wvt_Redraw;
   funcs->Refresh          = gt_wvt_Refresh;
   funcs->Version          = gt_wvt_Version;
   funcs->Info             = gt_wvt_Info;
   funcs->Alert            = gt_wvt_Alert;
   funcs->ReadKey          = gt_wvt_ReadKey;
   funcs->TrueColor        = gt_wvt_TrueColor;
   funcs->MouseIsPresent   = gt_wvt_mouse_IsPresent;
   funcs->MouseGetPos      = gt_wvt_mouse_GetPos;
   funcs->MouseSetPos      = gt_wvt_mouse_SetPos;
   funcs->MouseButtonState = gt_wvt_mouse_ButtonState;
   funcs->MouseCountButton = gt_wvt_mouse_CountButton;
   funcs->MouseSetCursor   = gt_wvt_mouse_SetCursor;
   funcs->GfxPrimitive     = gt_wvt_gfPrimitive;
   funcs->GfxText          = gt_wvt_gfText;

   return 1;
}

static const GT_INIT gt_wvt_driverInit = { "WVT", gt_wvt_FuncInit, &gt_wvt_super, &gt_wvt_id };

static void __attribute__( ( constructor ) ) gt_wvt_Register( void )
{
   gtRegister( &gt_wvt_driverInit );
}

/* REQUEST GTWVT links the driver into the program */
FUNC( GTWVT )
{
   UNUSED( ctx );
}
