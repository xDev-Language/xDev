/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-browse.c
 *
 */

#include <string.h>
#include "internal-gui.h"

static const wchar_t gridProperty[] = L"xDev.GUI.Grid";
static ATOM browseClassAtom;

/* Operations of GUI_EVENT_NAVIGATE of a browse */
enum
{
   GUI_GO_TOP = 1,
   GUI_GO_BOTTOM,
   GUI_SKIP,
   GUI_POSITION,
   GUI_EMPTY
};

/* Kinds of GUI_EVENT_BROWSE of a browse */
enum
{
   GUI_BROWSE_CHANGE = 1,
   GUI_BROWSE_CHOOSE
};

/* ---------------------------------------------------------------------------------------------
   Browses
   --------------------------------------------------------------------------------------------- */

/* The xDev colors of a browse; the program may change them */
#define GUI_BROWSE_HEAD 0x264D73
#define GUI_BROWSE_HEADTEXT 0xF2F2F2
#define GUI_BROWSE_HEADLINE 0x1A3550
#define GUI_BROWSE_ROW 0xFFFFFF
#define GUI_BROWSE_ROW2 0xE9EDF1
#define GUI_BROWSE_TEXT 0x111111
#define GUI_BROWSE_LINE 0xD3DBE3
#define GUI_BROWSE_CURSOR 0x1A3550
#define GUI_BROWSE_CURSORTXT 0xF2F2F2
#define GUI_BROWSE_INACTIVE 0xD3DBE3

static const int gridColors[GUI_GRID_COLORS] = { GUI_BROWSE_HEAD, GUI_BROWSE_HEADTEXT, GUI_BROWSE_HEADLINE,
                                                     GUI_BROWSE_ROW, GUI_BROWSE_ROW2, GUI_BROWSE_TEXT,
                                                     GUI_BROWSE_LINE, GUI_BROWSE_CURSOR, GUI_BROWSE_CURSORTXT,
                                                     GUI_BROWSE_INACTIVE, GUI_BROWSE_TEXT };

/* The grid data of a browse, or NULL */
GUI_GRID *guiGridOf( HWND browse )
{
   return ( GUI_GRID * )GetPropW( browse, gridProperty );
}

/* Release the texts of the rows on the screen */
static void gridCellsFree( GUI_GRID *grid )
{
   size_t i;

   for( i = 0; grid->cells != NULL && i < ( size_t )grid->cellRows * grid->columnCount; ++i )
      xfree( grid->cells[i] );

   xfree( grid->cells );
   grid->cells = NULL;
   grid->cellRows = 0;
   grid->rows = 0;
}

/* Release the grid data of a browse */
static void gridRelease( HWND browse )
{
   GUI_GRID *grid = ( GUI_GRID * )RemovePropW( browse, gridProperty );
   size_t i;

   if( grid == NULL )
      return;

   gridCellsFree( grid );
   for( i = 0; i < grid->columnCount; ++i )
      xfree( grid->columns[i].title );

   xfree( grid->columns );
   xfree( grid );
}

/* Height of a row and of the heading in pixels of the screen */
static int browseRowHeight( HWND browse )
{
   UINT dpi = GetDpiForWindow( browse );
   HDC dc = GetDC( browse );
   HGDIOBJ old = SelectObject( dc, guiFontOf( browse, dpi ) );
   TEXTMETRIC metrics;

   GetTextMetricsW( dc, &metrics );
   SelectObject( dc, old );
   ReleaseDC( browse, dc );

   return metrics.tmHeight + guiScale( 6, dpi );
}

/* The number of rows below the heading, at least one */
static int browseRowCount( HWND browse )
{
   RECT client;
   int height = browseRowHeight( browse );
   int rows;

   GetClientRect( browse, &client );
   rows = ( client.bottom - height ) / height;

   return IIF( rows > 1, rows, 1 );
}

/* A column is as wide as its characters in the font of the table, with a margin on both sides */
static int browseColumnWidth( HWND browse, const GUI_GRID *grid, size_t column )
{
   UINT dpi = GetDpiForWindow( browse );
   HDC dc = GetDC( browse );
   HGDIOBJ old = SelectObject( dc, guiFontOf( browse, dpi ) );
   TEXTMETRIC metrics;

   GetTextMetricsW( dc, &metrics );
   SelectObject( dc, old );
   ReleaseDC( browse, dc );

   return grid->columns[column].width * metrics.tmAveCharWidth + 2 * guiScale( 4, dpi );
}

/* The left side of a column in the whole width of the table */
static int browseColumnLeft( HWND browse, const GUI_GRID *grid, size_t column )
{
   int left = 0;
   size_t i;

   for( i = 0; i < column; ++i )
      left += browseColumnWidth( browse, grid, i );

   return left;
}

/* The width of all columns */
static int browseWidth( HWND browse, const GUI_GRID *grid )
{
   return browseColumnLeft( browse, grid, grid->columnCount );
}

/* The first columns frozen as TBrowse:freeze stand at the left and do not scroll */
static size_t browseFrozen( const GUI_GRID *grid )
{
   return IIF( ( size_t )grid->freeze > grid->columnCount, grid->columnCount, ( size_t )grid->freeze );
}

/* The width of the frozen columns */
static int browseFrozenWidth( HWND browse, const GUI_GRID *grid )
{
   return browseColumnLeft( browse, grid, browseFrozen( grid ) );
}

/* One call of the data blocks through the object; *ok is 0 when the call failed */
static int64_t browseCall( HWND browse, int operation, int64_t argument, int *ok )
{
   ITEM *object = ( ITEM * )GetWindowLongPtrW( browse, GWLP_USERDATA );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t values[2] = { operation, argument };

   *ok = *ok && object != NULL && guiNotifyEvent( object, GUI_EVENT_NAVIGATE, &result, 2, values );

   return IIF( *ok && IS_NUMERIC( &result ), ItemGetNInt( &result ), 0 );
}

/* Tell the object of a browse that the record changed or was chosen */
static void browseEvent( HWND browse, int event )
{
   ITEM *object = ( ITEM * )GetWindowLongPtrW( browse, GWLP_USERDATA );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t values[1] = { event };

   if( object != NULL )
      guiNotifyEvent( object, GUI_EVENT_BROWSE, &result, 1, values );
}

/* The texts of the current record into row number row; the type of each value decides the alignment
   of a column without its own one */
static int browseRead( HWND browse, GUI_GRID *grid, int row )
{
   ITEM *object = ( ITEM * )GetWindowLongPtrW( browse, GWLP_USERDATA );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t i, size;
   wchar_t **cell;
   const char *type, *value;

   if( object == NULL || !guiNotifyEvent( object, GUI_EVENT_ROW, &result, 0, NULL ) || !IS_ARRAY( &result ) )
      return 0;

   if( ( size_t )ArrayLen( &result ) != grid->columnCount * 2 )
      return 0;

   for( i = 0; i < grid->columnCount; ++i )
   {
      cell = &grid->cells[( size_t )( row - 1 ) * grid->columnCount + i];
      xfree( *cell );
      value = ArrayGetCPtr( &result, i * 2 + 1 );
      *cell = ( wchar_t * )utf8ToUtf16Alloc( value, ArrayGetCLen( &result, i * 2 + 1 ), &size );
      type = ArrayGetCPtr( &result, i * 2 + 2 );
      if( type != NULL && type[0] == 'L' )
         grid->columns[i].logical = 1;

      if( grid->columns[i].align >= 0 || type == NULL || type[0] == 'U' )
         continue;

      if( type[0] == 'N' )
         grid->columns[i].shown = 1;
      else if( type[0] == 'L' )
         grid->columns[i].shown = 2;
      else
         grid->columns[i].shown = 0;
   }

   return 1;
}

/* Set the scroll bars: the horizontal one by the columns, the vertical one by the position in the data */
static void browseScrollBars( HWND browse, GUI_GRID *grid )
{
   SCROLLINFO info;
   RECT client;
   int width = browseWidth( browse, grid );
   int frozen = browseFrozenWidth( browse, grid );

   GetClientRect( browse, &client );
   grid->offset = IIF( grid->offset > width - client.right, width - client.right, grid->offset );
   grid->offset = IIF( grid->offset < 0, 0, grid->offset );

   /* Only the columns behind the frozen ones scroll */
   memset( &info, 0, sizeof( info ) );
   info.cbSize = sizeof( info );
   info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
   info.nMax = IIF( width - frozen > 0, width - frozen - 1, 0 );
   info.nPage = ( UINT )IIF( client.right > frozen, client.right - frozen, 0 );
   info.nPos = grid->offset;
   SetScrollInfo( browse, SB_HORZ, &info, TRUE );

   /* Without a position block only the top, the middle and the bottom of the data are known */
   info.nPage = 0;
   if( grid->position >= 0 )
   {
      info.nMax = 1000;
      info.nPos = grid->position;
   }
   else if( grid->hitTop && grid->hitBottom )
   {
      info.nMax = 0;
      info.nPos = 0;
   }
   else
   {
      info.nMax = 2;
      if( grid->hitTop )
         info.nPos = 0;
      else if( grid->hitBottom )
         info.nPos = 2;
      else
         info.nPos = 1;
   }

   SetScrollInfo( browse, SB_VERT, &info, TRUE );
}

/* Room for the texts of rows rows */
static void browseCells( GUI_GRID *grid, int rows )
{
   if( grid->cells != NULL && grid->cellRows == rows )
      return;

   gridCellsFree( grid );
   if( grid->columnCount == 0 )
      return;

   grid->cells = ( wchar_t ** )xgrabArray( ( size_t )rows * grid->columnCount, sizeof( wchar_t * ) );
   grid->cellRows = rows;
   memset( grid->cells, 0, ( size_t )rows * grid->columnCount * sizeof( wchar_t * ) );
}

/* Reads the rows of the screen around the current record: the cursor keeps its row unless there are
   not enough records below it, then the page ends with the last record; the current record is the
   cursor row again at the end */
static void browseRefill( HWND browse, GUI_GRID *grid )
{
   int rowCount = browseRowCount( browse );
   int ok = 1;
   int empty = 1;
   int want, below, above, target, total, filled = 0, extend, i;

   grid->valid = 1;
   browseCells( grid, rowCount );
   if( grid->columnCount == 0 || GetWindowLongPtrW( browse, GWLP_USERDATA ) == 0 )
   {
      grid->rows = 0;
      return;
   }

   /* emptyBlock gives .T. when there is no record: the table shows no row instead of the one past the end */
   if( browseCall( browse, GUI_EMPTY, 0, &empty ) != 0 )
   {
      grid->rows = 0;
      grid->rowPos = 1;
      grid->hitTop = 1;
      grid->hitBottom = 1;
      grid->position = -1;
      browseScrollBars( browse, grid );
      InvalidateRect( browse, NULL, FALSE );
      return;
   }

   if( grid->rowPos < 1 )
      grid->rowPos = 1;
   else if( grid->rowPos > rowCount )
      grid->rowPos = rowCount;

   /* One record more than needed in each direction tells whether the data ends there */
   want = rowCount - grid->rowPos;
   below = ( int )browseCall( browse, GUI_SKIP, want + 1, &ok );
   if( below > 0 )
      browseCall( browse, GUI_SKIP, -below, &ok );

   grid->hitBottom = below <= want;
   below = IIF( below > want, want, below );
   target = IIF( below >= want, grid->rowPos - 1, rowCount - 1 - below );
   above = -( int )browseCall( browse, GUI_SKIP, -( target + 1 ), &ok );
   grid->hitTop = above <= target;
   if( above > target )
   {
      browseCall( browse, GUI_SKIP, 1, &ok );
      above = target;
   }

   total = above + 1 + below;
   grid->rowPos = above + 1;
   /* At the top of the data the page goes on downwards as far as there are records */
   extend = grid->hitTop && !grid->hitBottom && total < rowCount;
   if( extend )
      total = rowCount;

   for( i = 1; ok && i <= total; ++i )
   {
      if( !browseRead( browse, grid, i ) )
         break;

      filled = i;
      if( i < total && browseCall( browse, GUI_SKIP, 1, &ok ) != 1 )
         break;
   }

   if( extend )
   {
      grid->hitBottom = filled < total || browseCall( browse, GUI_SKIP, 1, &ok ) != 1;
      if( !grid->hitBottom )
         browseCall( browse, GUI_SKIP, -1, &ok );
   }

   if( filled > grid->rowPos )
      browseCall( browse, GUI_SKIP, grid->rowPos - filled, &ok );

   grid->rows = filled;
   grid->rowPos = IIF( grid->rowPos > filled && filled > 0, filled, grid->rowPos );
   grid->position = ( int )browseCall( browse, GUI_POSITION, 0, &ok );
   if( !ok )
      grid->position = -1;

   browseScrollBars( browse, grid );
   InvalidateRect( browse, NULL, FALSE );
}

/* Moves the current record by delta and the cursor row with it when lFollow; a move off the data
   moves as far as it can */
static void browseMove( HWND browse, GUI_GRID *grid, int delta, int follow )
{
   int ok = 1;
   int moved;

   if( delta == 0 || grid->rows == 0 )
      return;

   moved = ( int )browseCall( browse, GUI_SKIP, delta, &ok );
   if( !ok || moved == 0 )
      return;

   if( follow )
      grid->rowPos += moved;

   browseRefill( browse, grid );
   browseEvent( browse, GUI_BROWSE_CHANGE );
}

/* Go to the first or, with bottom, to the last record */
static void browseEdge( HWND browse, GUI_GRID *grid, int bottom )
{
   int ok = 1;

   if( grid->rows == 0 )
      return;

   browseCall( browse, IIF( bottom, GUI_GO_BOTTOM, GUI_GO_TOP ), 0, &ok );
   if( !ok )
      return;

   grid->rowPos = IIF( bottom, browseRowCount( browse ), 1 );
   browseRefill( browse, grid );
   browseEvent( browse, GUI_BROWSE_CHANGE );
}

/* Scroll the columns behind the frozen ones to offset */
static void browseScroll( HWND browse, GUI_GRID *grid, int offset )
{
   grid->offset = offset;
   browseScrollBars( browse, grid );
   InvalidateRect( browse, NULL, FALSE );
}

/* The cursor goes to another column, as in TBrowse; the table scrolls so that the column is seen */
static void browseColumn( HWND browse, GUI_GRID *grid, int column )
{
   RECT client;
   int left, width, frozen, area;

   if( grid->columnCount == 0 )
      return;

   if( column < 0 )
      column = 0;
   else if( column >= ( int )grid->columnCount )
      column = ( int )grid->columnCount - 1;

   grid->colPos = column;
   /* A frozen column is always seen; another one is measured in the part of the table that scrolls */
   if( ( size_t )column < browseFrozen( grid ) )
   {
      InvalidateRect( browse, NULL, FALSE );
      return;
   }

   frozen = browseFrozenWidth( browse, grid );
   left = browseColumnLeft( browse, grid, ( size_t )column ) - frozen;
   width = browseColumnWidth( browse, grid, ( size_t )column );
   GetClientRect( browse, &client );
   area = client.right - frozen;
   if( left < grid->offset )
      browseScroll( browse, grid, left );
   else if( left + width > grid->offset + area )
      browseScroll( browse, grid, IIF( width > area, left, left + width - area ) );
   else
      InvalidateRect( browse, NULL, FALSE );
}

/* Space or a click changes the check box of the current record: the block of the column gets the opposite
   value, as the get/set block of TBColumn; column -1 is the first column with check boxes */
static void browseToggle( HWND browse, GUI_GRID *grid, int column )
{
   ITEM *object = ( ITEM * )GetWindowLongPtrW( browse, GWLP_USERDATA );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int64_t values[1];

   if( grid->rows == 0 || object == NULL )
      return;

   if( column < 0 )
   {
      for( column = 0; ( size_t )column < grid->columnCount && !grid->columns[column].logical; ++column )
         ;
   }

   if( ( size_t )column >= grid->columnCount || !grid->columns[column].logical )
      return;

   values[0] = column + 1;
   guiNotifyEvent( object, GUI_EVENT_TOGGLE, &result, 1, values );
   browseRead( browse, grid, grid->rowPos );
   InvalidateRect( browse, NULL, FALSE );
}

/* Paint the heading, the rows and the cursor cell through a memory bitmap */
static void browsePaint( HWND browse, GUI_GRID *grid )
{
   PAINTSTRUCT state;
   HDC dc = BeginPaint( browse, &state );
   UINT dpi = GetDpiForWindow( browse );
   int height = browseRowHeight( browse );
   int padding = guiScale( 4, dpi );
   int focused = GetFocus() == browse;
   static const UINT formats[] = { DT_LEFT, DT_RIGHT, DT_CENTER };
   RECT client, area, text;
   HDC memory;
   HBITMAP bitmap;
   HGDIOBJ oldBitmap, oldFont;
   int row, x, width, cursor, cx, cy, back, fore;
   int cursorBack = grid->colors[IIF( focused, GUI_GRID_CURSORBACKGROUND, GUI_GRID_INACTIVECURSOR )];
   int *lefts, *widths;
   size_t column, order, frozen;
   const wchar_t *value;
   UINT format;

   GetClientRect( browse, &client );
   memory = CreateCompatibleDC( dc );
   cx = IIF( client.right > 0, client.right, 1 );
   cy = IIF( client.bottom > 0, client.bottom, 1 );
   bitmap = CreateCompatibleBitmap( dc, cx, cy );
   oldBitmap = SelectObject( memory, bitmap );
   oldFont = SelectObject( memory, guiFontOf( browse, dpi ) );
   SetBkMode( memory, TRANSPARENT );

   SetDCBrushColor( memory, guiColorRef( grid->colors[GUI_GRID_BACKGROUND] ) );
   FillRect( memory, &client, ( HBRUSH )GetStockObject( DC_BRUSH ) );

   area = ( RECT ){ 0, 0, client.right, height };
   SetDCBrushColor( memory, guiColorRef( grid->colors[GUI_GRID_HEADBACKGROUND] ) );
   FillRect( memory, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
   SetTextColor( memory, guiColorRef( grid->colors[GUI_GRID_HEADFOREGROUND] ) );
   /* The places of the columns; the scrolling columns are drawn first and the frozen ones over them */
   frozen = browseFrozen( grid );
   lefts = ( int * )xgrabArray( grid->columnCount + 1, sizeof( int ) );
   widths = ( int * )xgrabArray( grid->columnCount + 1, sizeof( int ) );
   for( column = 0, x = 0; column < grid->columnCount; ++column, x += widths[column - 1] )
   {
      widths[column] = browseColumnWidth( browse, grid, column );
      lefts[column] = x - IIF( column < frozen, 0, grid->offset );
   }

   for( order = 0; order < grid->columnCount; ++order )
   {
      column = IIF( order < grid->columnCount - frozen, order + frozen, order - ( grid->columnCount - frozen ) );
      x = lefts[column];
      width = widths[column];
      format = formats[grid->columns[column].shown] | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
      if( column < frozen )
      {
         area = ( RECT ){ x, 0, x + width, height };
         SetDCBrushColor( memory, guiColorRef( grid->colors[GUI_GRID_HEADBACKGROUND] ) );
         FillRect( memory, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
      }

      text = ( RECT ){ x + padding, 0, x + width - padding, height };
      DrawTextW( memory, grid->columns[column].title, -1, &text, format );
      area = ( RECT ){ x + width - 1, 0, x + width, height };
      SetDCBrushColor( memory, guiColorRef( grid->colors[GUI_GRID_HEADLINE] ) );
      FillRect( memory, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
   }

   for( row = 1; row <= grid->rows; ++row )
   {
      area = ( RECT ){ 0, height * row, client.right, height * ( row + 1 ) };
      back = grid->colors[IIF( row % 2 == 0, GUI_GRID_ALTERNATEBACKGROUND, GUI_GRID_BACKGROUND )];
      SetDCBrushColor( memory, guiColorRef( back ) );
      FillRect( memory, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
      for( order = 0; order < grid->columnCount; ++order )
      {
         column = IIF( order < grid->columnCount - frozen, order + frozen, order - ( grid->columnCount - frozen ) );
         x = lefts[column];
         width = widths[column];
         format = formats[grid->columns[column].shown] | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
         value = grid->cells[( size_t )( row - 1 ) * grid->columnCount + column];

         /* The cursor is one cell, the column colPos of the current record, as in TBrowse */
         cursor = row == grid->rowPos && ( int )column == grid->colPos;
         if( column < frozen && !cursor )
         {
            text = ( RECT ){ x, area.top, x + width, area.bottom };
            SetDCBrushColor( memory, guiColorRef( back ) );
            FillRect( memory, &text, ( HBRUSH )GetStockObject( DC_BRUSH ) );
         }

         if( cursor )
         {
            text = ( RECT ){ x, area.top, x + width, area.bottom };
            SetDCBrushColor( memory, guiColorRef( cursorBack ) );
            FillRect( memory, &text, ( HBRUSH )GetStockObject( DC_BRUSH ) );
         }

         fore = grid->colors[IIF( cursor && focused, GUI_GRID_CURSORFOREGROUND, GUI_GRID_FOREGROUND )];
         SetTextColor( memory, guiColorRef( fore ) );
         text = ( RECT ){ x + padding, area.top, x + width - padding, area.bottom };
         /* A logical cell shows the tick U+221A of the font of the table when it is true, nothing when false;
            the tick has its own color, on the cursor the color of the cursor text */
         if( grid->columns[column].logical )
         {
            if( !( cursor && focused ) )
               SetTextColor( memory, guiColorRef( grid->colors[GUI_GRID_CHECKFOREGROUND] ) );

            text = ( RECT ){ x, area.top, x + width, area.bottom };
            if( value != NULL && value[0] == L'T' )
               DrawTextW( memory, L"\x221A", 1, &text, DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX );
         }
         else if( value != NULL )
            DrawTextW( memory, value, -1, &text, format );

         text = ( RECT ){ x + width - 1, area.top, x + width, area.bottom };
         SetDCBrushColor( memory, guiColorRef( grid->colors[GUI_GRID_LINE] ) );
         FillRect( memory, &text, ( HBRUSH )GetStockObject( DC_BRUSH ) );
      }

      area.top = area.bottom - 1;
      SetDCBrushColor( memory, guiColorRef( grid->colors[GUI_GRID_LINE] ) );
      FillRect( memory, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
   }

   xfree( lefts );
   xfree( widths );
   BitBlt( dc, 0, 0, client.right, client.bottom, memory, 0, 0, SRCCOPY );
   SelectObject( memory, oldFont );
   SelectObject( memory, oldBitmap );
   DeleteObject( bitmap );
   DeleteDC( memory );
   EndPaint( browse, &state );
}

/* The window procedure of browses: painting, keys, the mouse and the scroll bars */
static LRESULT CALLBACK browseProc( HWND browse, UINT message, WPARAM wParam, LPARAM lParam )
{
   GUI_GRID *grid = guiGridOf( browse );
   int rows;

   switch( message )
   {
   case WM_NCCREATE:
      grid = ( GUI_GRID * )xgrab( sizeof( GUI_GRID ) );
      memset( grid, 0, sizeof( *grid ) );
      grid->rowPos = 1;
      grid->position = -1;
      memcpy( grid->colors, gridColors, sizeof( grid->colors ) );
      SetPropW( browse, gridProperty, grid );
      break;

   case WM_NCDESTROY:
      gridRelease( browse );
      break;

   case WM_ERASEBKGND:
      return 1;

   case WM_PAINT:
      if( grid == NULL )
         break;

      if( !grid->valid )
         browseRefill( browse, grid );

      browsePaint( browse, grid );
      return 0;

   case WM_SIZE:
      if( grid != NULL )
      {
         grid->valid = 0;
         browseScrollBars( browse, grid );
         InvalidateRect( browse, NULL, FALSE );
      }
      return 0;

   case WM_SETFOCUS:
   case WM_KILLFOCUS:
      InvalidateRect( browse, NULL, FALSE );
      return 0;

   case WM_GETDLGCODE:
   {
      const MSG *key = ( const MSG * )lParam;

      if( key != NULL && key->message == WM_KEYDOWN && key->wParam == VK_RETURN )
         return DLGC_WANTMESSAGE;

      return DLGC_WANTARROWS;
   }

   case WM_KEYDOWN:
      if( grid == NULL )
         break;

      rows = browseRowCount( browse );
      switch( wParam )
      {
      case VK_UP:
         browseMove( browse, grid, -1, 1 );
         return 0;
      case VK_DOWN:
         browseMove( browse, grid, 1, 1 );
         return 0;
      case VK_PRIOR:
         browseMove( browse, grid, -IIF( rows > 1, rows - 1, 1 ), 0 );
         return 0;
      case VK_NEXT:
         browseMove( browse, grid, IIF( rows > 1, rows - 1, 1 ), 0 );
         return 0;
      case VK_HOME:
         if( GetKeyState( VK_CONTROL ) < 0 )
            browseEdge( browse, grid, 0 );
         else
            browseColumn( browse, grid, 0 );
         return 0;
      case VK_END:
         if( GetKeyState( VK_CONTROL ) < 0 )
            browseEdge( browse, grid, 1 );
         else
            browseColumn( browse, grid, ( int )grid->columnCount - 1 );
         return 0;
      case VK_LEFT:
         browseColumn( browse, grid, grid->colPos - 1 );
         return 0;
      case VK_RIGHT:
         browseColumn( browse, grid, grid->colPos + 1 );
         return 0;
      case VK_RETURN:
         if( grid->rows > 0 )
            browseEvent( browse, GUI_BROWSE_CHOOSE );
         return 0;
      case VK_SPACE:
         browseToggle( browse, grid, -1 );
         return 0;
      }
      break;

   case WM_LBUTTONDOWN:
   case WM_LBUTTONDBLCLK:
      SetFocus( browse );
      if( grid != NULL )
      {
         int row = ( short )HIWORD( lParam ) / browseRowHeight( browse );

         if( row >= 1 && row <= grid->rows )
         {
            /* A click left of the frozen width hits a frozen column, otherwise a scrolled one */
            int x = ( short )LOWORD( lParam );
            size_t frozen = browseFrozen( grid );
            int inside = frozen > 0 && x < browseFrozenWidth( browse, grid );
            size_t last = IIF( inside, frozen, grid->columnCount );
            size_t column = IIF( inside, 0, frozen );

            x += IIF( inside, 0, grid->offset );
            for( ; column + 1 < last && x >= browseColumnLeft( browse, grid, column + 1 ); ++column )
               ;

            column = IIF( column >= grid->columnCount, grid->columnCount - 1, column );
            browseColumn( browse, grid, ( int )column );
            if( row != grid->rowPos )
            {
               int ok = 1;
               int moved = ( int )browseCall( browse, GUI_SKIP, row - grid->rowPos, &ok );

               if( ok && moved != 0 )
               {
                  grid->rowPos += moved;
                  InvalidateRect( browse, NULL, FALSE );
                  browseEvent( browse, GUI_BROWSE_CHANGE );
               }
            }

            if( grid->columns[column].logical )
               browseToggle( browse, grid, ( int )column );

            if( message == WM_LBUTTONDBLCLK )
               browseEvent( browse, GUI_BROWSE_CHOOSE );
         }
      }
      return 0;

   case WM_MOUSEWHEEL:
      if( grid != NULL )
         browseMove( browse, grid, IIF( GET_WHEEL_DELTA_WPARAM( wParam ) > 0, -3, 3 ), 0 );
      return 0;

   case WM_VSCROLL:
      if( grid == NULL )
         break;

      rows = browseRowCount( browse );
      switch( LOWORD( wParam ) )
      {
      case SB_LINEUP:
         browseMove( browse, grid, -1, 1 );
         break;
      case SB_LINEDOWN:
         browseMove( browse, grid, 1, 1 );
         break;
      case SB_PAGEUP:
         browseMove( browse, grid, -IIF( rows > 1, rows - 1, 1 ), 0 );
         break;
      case SB_PAGEDOWN:
         browseMove( browse, grid, IIF( rows > 1, rows - 1, 1 ), 0 );
         break;
      case SB_TOP:
         browseEdge( browse, grid, 0 );
         break;
      case SB_BOTTOM:
         browseEdge( browse, grid, 1 );
         break;
      case SB_THUMBPOSITION:
      {
         SCROLLINFO info = { sizeof( info ), SIF_RANGE | SIF_TRACKPOS, 0, 0, 0, 0, 0 };

         GetScrollInfo( browse, SB_VERT, &info );
         if( info.nTrackPos <= info.nMin )
            browseEdge( browse, grid, 0 );
         else if( info.nTrackPos >= info.nMax )
            browseEdge( browse, grid, 1 );
         else
            browseScrollBars( browse, grid );
         break;
      }
      }
      return 0;

   case WM_HSCROLL:
      if( grid == NULL )
         break;

      switch( LOWORD( wParam ) )
      {
      case SB_LINELEFT:
         browseScroll( browse, grid, grid->offset - guiScale( 20, GetDpiForWindow( browse ) ) );
         break;
      case SB_LINERIGHT:
         browseScroll( browse, grid, grid->offset + guiScale( 20, GetDpiForWindow( browse ) ) );
         break;
      case SB_PAGELEFT:
      case SB_PAGERIGHT:
      {
         RECT client;
         int page;

         GetClientRect( browse, &client );
         page = IIF( LOWORD( wParam ) == SB_PAGELEFT, -client.right, client.right );
         browseScroll( browse, grid, grid->offset + page );
         break;
      }
      case SB_THUMBTRACK:
      case SB_THUMBPOSITION:
      {
         SCROLLINFO info = { sizeof( info ), SIF_TRACKPOS, 0, 0, 0, 0, 0 };

         GetScrollInfo( browse, SB_HORZ, &info );
         browseScroll( browse, grid, info.nTrackPos );
         break;
      }
      }
      return 0;
   }

   return DefWindowProcW( browse, message, wParam, lParam );
}

/* Register the window class of browses once */
BOOL guiRegisterBrowseClass( HINSTANCE instance )
{
   WNDCLASSEXW browseClass;

   if( browseClassAtom != 0 )
      return TRUE;

   memset( &browseClass, 0, sizeof( browseClass ) );
   browseClass.cbSize = sizeof( browseClass );
   browseClass.style = CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
   browseClass.lpfnWndProc = browseProc;
   browseClass.hInstance = instance;
   browseClass.hCursor = LoadCursorW( NULL, IDC_ARROW );
   browseClass.lpszClassName = guiBrowseClassName;

   browseClassAtom = RegisterClassExW( &browseClass );

   return browseClassAtom != 0;
}

/* The number of characters of a UTF-8 text */
static int wideToUtf8Length( const char *text, size_t length )
{
   int count = 0;
   size_t i;

   for( i = 0; i < length; ++i )
      count += ( ( unsigned char )text[i] & 0xC0 ) != 0x80;

   return count;
}

/* The width of a column in characters, as TBColumn: the longer of the title and the value, whose length
   is the length of the field, of the picture or of the type */
int guiBrowseTextWidth( const ITEM *title, const ITEM *value, const char *picture )
{
   const char *space = IIF( picture != NULL && picture[0] == '@', strchr( picture, ' ' ), NULL );
   const char *mask = "";
   int width = 10;
   int titleWidth = 0;

   if( space != NULL )
      mask = space + 1;
   else if( picture != NULL && picture[0] != '@' )
      mask = picture;

   if( mask[0] != '\0' )
      width = wideToUtf8Length( mask, strlen( mask ) );
   else if( value != NULL && IS_STRING( value ) )
      width = wideToUtf8Length( ItemGetCPtr( value ), ItemGetCLen( value ) );
   else if( value != NULL && IS_LOGICAL( value ) )
      width = 2;

   if( title != NULL && IS_STRING( title ) )
      titleWidth = wideToUtf8Length( ItemGetCPtr( title ), ItemGetCLen( title ) );

   if( titleWidth > width )
      width = titleWidth;

   return IIF( width > 0, width, 1 );
}

/* Add a column; returns its number, 0 with an error raised */
int guiBrowseAddColumn( CALL_CTX *ctx, HWND browse, const ITEM *title, int width, int align )
{
   GUI_GRID *grid = guiGridOf( browse );
   wchar_t *text;

   if( grid == NULL || width <= 0 || align < -1 || align > 2 )
   {
      guiRaise( ctx, "GUIBROWSE:ADDCOLUMN" );
      return 0;
   }

   text = guiText( ctx, title, "GUIBROWSE:ADDCOLUMN" );
   if( text == NULL )
      return 0;

   gridCellsFree( grid );
   grid->columns = ( GUI_COLUMN * )xreallocArray( grid->columns, grid->columnCount + 1, sizeof( GUI_COLUMN ) );
   grid->columns[grid->columnCount++] = ( GUI_COLUMN ){ text, width, align, IIF( align < 0, 0, align ), 0 };
   grid->valid = 0;
   browseScrollBars( browse, grid );
   InvalidateRect( browse, NULL, FALSE );

   return ( int )grid->columnCount;
}

/* Return a color of a browse */
void guiBrowseColor( CALL_CTX *ctx, GUI_GRID_COLOR part )
{
   HWND browse = guiSelfHandle( ctx, "GUIBROWSE:COLOR" );
   const GUI_GRID *grid = IIF( browse != NULL, guiGridOf( browse ), NULL );

   if( grid != NULL )
      retni( ctx, grid->colors[part] );
}

/* Set a color of a browse */
void guiBrowseSetColor( CALL_CTX *ctx, GUI_GRID_COLOR part )
{
   HWND browse = guiSelfHandle( ctx, "GUIBROWSE:COLOR" );
   GUI_GRID *grid = IIF( browse != NULL, guiGridOf( browse ), NULL );

   if( grid == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parnint( ctx, 1 ) < 0 || parnint( ctx, 1 ) > 0xFFFFFF )
   {
      guiRaise( ctx, "GUIBROWSE:COLOR" );
      return;
   }

   grid->colors[part] = ( int )parnint( ctx, 1 );
   InvalidateRect( browse, NULL, FALSE );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

/* The column nColumn of logical values gets the opposite value of the current record through its block */
void guiBrowseToggle( CALL_CTX *ctx, const ITEM *columns, int number )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM *column = NULL;
   ARG args[1];

   if( columns != NULL && IS_ARRAY( columns ) && number >= 1 && number <= ( int )ArrayLen( columns ) )
      column = ArrayGetItemPtr( columns, ( size_t )number );

   if( column == NULL || !IS_ARRAY( column ) || !ArrayGet( column, 1, &block ) || !IS_BLOCK( &block ) )
      return;

   evalBlock( ctx, &value, &block, 0, NULL );
   if( !IS_LOGICAL( &value ) )
      return;

   ItemPutL( &value, !value.u.logical );
   args[0] = ( ARG ){ &value, 0 };
   evalBlock( ctx, &result, &block, 1, args );
}

/* Return the number of frozen columns */
void guiBrowseFreeze( CALL_CTX *ctx )
{
   HWND browse = guiSelfHandle( ctx, "GUIBROWSE:FREEZE" );
   const GUI_GRID *grid = IIF( browse != NULL, guiGridOf( browse ), NULL );

   if( grid != NULL )
      retni( ctx, grid->freeze );
}

/* Set the number of frozen columns, as TBrowse:freeze */
void guiBrowseSetFreeze( CALL_CTX *ctx )
{
   HWND browse = guiSelfHandle( ctx, "GUIBROWSE:FREEZE" );
   GUI_GRID *grid = IIF( browse != NULL, guiGridOf( browse ), NULL );

   if( grid == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < 0 )
   {
      guiRaise( ctx, "GUIBROWSE:FREEZE" );
      return;
   }

   grid->freeze = parni( ctx, 1 );
   grid->offset = 0;
   browseScrollBars( browse, grid );
   InvalidateRect( browse, NULL, FALSE );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

/* Return the column of the cursor, from 1 */
void guiBrowseColPos( CALL_CTX *ctx )
{
   HWND browse = guiSelfHandle( ctx, "GUIBROWSE:COLPOS" );
   const GUI_GRID *grid = IIF( browse != NULL, guiGridOf( browse ), NULL );

   if( grid != NULL )
      retni( ctx, grid->colPos + 1 );
}

/* Move the cursor to a column, as TBrowse:colPos */
void guiBrowseSetColPos( CALL_CTX *ctx )
{
   HWND browse = guiSelfHandle( ctx, "GUIBROWSE:COLPOS" );
   GUI_GRID *grid = IIF( browse != NULL, guiGridOf( browse ), NULL );

   if( grid == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < 1 || ( size_t )parni( ctx, 1 ) > grid->columnCount )
   {
      guiRaise( ctx, "GUIBROWSE:COLPOS" );
      return;
   }

   browseColumn( browse, grid, parni( ctx, 1 ) - 1 );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

/* Read the rows again around the current record */
void guiBrowseRefresh( HWND browse )
{
   GUI_GRID *grid = guiGridOf( browse );

   if( grid == NULL )
      return;

   callbackEnterDll();
   browseRefill( browse, grid );
   callbackLeaveDll();
   callbackRaisePending();
}

/* The blocks of the browse for GUI_EVENT_NAVIGATE( nOperation, nArgument ) */
void guiBrowseNavigate( CALL_CTX *ctx, const ITEM *goTop, const ITEM *goBottom, const ITEM *skip,
                        const ITEM *position, const ITEM *empty )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM count __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM *chosen;
   ARG args[1];
   double part;

   switch( parni( ctx, 1 ) )
   {
   case GUI_GO_TOP:
      chosen = goTop;
      break;
   case GUI_GO_BOTTOM:
      chosen = goBottom;
      break;
   case GUI_SKIP:
      chosen = skip;
      break;
   case GUI_POSITION:
      chosen = position;
      break;
   case GUI_EMPTY:
      chosen = empty;
      break;
   default:
      chosen = NULL;
   }

   retni( ctx, IIF( parni( ctx, 1 ) == GUI_POSITION, -1, 0 ) );
   if( chosen == NULL || !IS_BLOCK( chosen ) )
      return;

   ItemCopy( &block, chosen );
   ItemPutNInt( &count, parnint( ctx, 2 ) );
   args[0] = ( ARG ){ &count, 0 };
   evalBlock( ctx, &result, &block, IIF( parni( ctx, 1 ) == GUI_SKIP, 1, 0 ), args );
   if( parni( ctx, 1 ) == GUI_SKIP && IS_NUMERIC( &result ) )
      retnint( ctx, ItemGetNInt( &result ) );
   else if( parni( ctx, 1 ) == GUI_POSITION && IS_NUMERIC( &result ) )
   {
      part = ItemGetND( &result );
      if( part < 0 )
         part = 0;
      else if( part > 1 )
         part = 1;

      retni( ctx, ( int )( part * 1000 + 0.5 ) );
   }
   else if( parni( ctx, 1 ) == GUI_EMPTY && IS_LOGICAL( &result ) && result.u.logical )
      retni( ctx, 1 );
}

/* GUI_EVENT_ROW of a browse: for every column { bBlock, cPicture } the text of its value and its type */
void guiBrowseRow( CALL_CTX *ctx, const ITEM *columns )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM shown __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM *column;
   const char *picture, *text;
   size_t count = IIF( columns != NULL && IS_ARRAY( columns ), ( size_t )ArrayLen( columns ), 0 );
   size_t i, length;
   char type[2] = "U";

   if( !ArrayNew( ctx->result, ( int64_t )count * 2 ) )
      return;

   for( i = 1; i <= count; ++i )
   {
      column = ArrayGetItemPtr( columns, i );
      ItemClear( &value );
      ItemClear( &shown );
      type[0] = 'U';
      text = "";
      length = 0;
      if( column != NULL && IS_ARRAY( column ) && ArrayGet( column, 1, &block ) && IS_BLOCK( &block ) )
      {
         evalBlock( ctx, &value, &block, 0, NULL );
         if( IS_STRING( &value ) || IS_NUMERIC( &value ) || IS_DATE( &value ) || IS_LOGICAL( &value ) )
         {
            if( IS_STRING( &value ) )
               type[0] = 'C';
            else if( IS_NUMERIC( &value ) )
               type[0] = 'N';
            else if( IS_DATE( &value ) )
               type[0] = 'D';
            else
               type[0] = 'L';

            picture = ArrayGetCPtr( column, 2 );
            picture = IIF( picture != NULL, picture, "" );
            transform( &shown, &value, picture, strlen( picture ) );
            text = ItemGetCPtr( &shown );
            length = ItemGetCLen( &shown );
            /* A number stands on the right without the spaces of its width, a text without the spaces
               of its field */
            while( type[0] == 'N' && length > 0 && *text == ' ' )
            {
               ++text;
               --length;
            }

            while( length > 0 && text[length - 1] == ' ' )
               --length;
         }
      }

      ItemPutCL( ArrayGetItemPtr( ctx->result, i * 2 - 1 ), text, length );
      ItemPutC( ArrayGetItemPtr( ctx->result, i * 2 ), type );
   }
}
