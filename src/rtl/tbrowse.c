/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: tbrowse.c
 *
 */

#include "controls.h"

#define TBROWSE_COLOR 64

/* ---------------------------------------------------------------------------------------------
   TBrowse: the object
   --------------------------------------------------------------------------------------------- */

/* A key of the dictionary of TBrowseSetKey() */
typedef struct
{
   int             key;
   TBrowseKeyBlock block;
} TBrowseKey;

/* A cell of the browse as read from the data source: the text and its two colors */
typedef struct
{
   char *text;
   int   standard;
   int   selected;
   xBool rect;
} TBrowseCell;

struct TBrowse
{
   int    nTop;
   int    nLeft;
   int    nBottom;
   int    nRight;
   char  *colorSpec;
   char  *border;
   char  *colSep;
   char  *headSep;
   char  *footSep;
   char  *message;
   int    freeze;
   void  *cargo;
   xBool  autoLite;
   int    rowPos;
   int    colPos;
   TBColumn **columns;  /* the TBrowse owns them, TBrowseFree() releases them */
   int    colCount;
   int    capacity;     /* the room in columns */
   TBrowseSkipBlock skipBlock;
   TBrowseGoBlock   goTopBlock;
   TBrowseGoBlock   goBottomBlock;
   xBool  stable;       /* from here on: the stabilization sets them */
   xBool  hitTop;
   xBool  hitBottom;
   int    rowCount;     /* read only, from here on */
   int    leftVisible;
   int    rightVisible;
   TBrowseKey *keys;    /* the dictionary of TBrowseSetKey() */
   int    keyCount;
   xBool *styles;       /* the dictionary of TBrowseSetStyle() */
   int    styleCount;

   xBool  configured;
   xBool  framesShown;
   xBool  reread;
   int    areaTop;
   int    areaLeft;
   int    areaBottom;
   int    areaRight;
   int    headRows;
   int    headSepRows;
   int    footSepRows;
   int    footRows;
   int    dataTop;
   int    layout;
   int   *colWidth;
   int   *cellWidth;
   int   *cellPos;
   int   *colX;
   int   *sepX;
   int    rows;
   TBrowseCell *cells;
   xBool *rowRead;
   xBool *rowShown;
   int    dataRows;
   int    bufPos;
   int    rowMove;
   xBool  rowPaging;
   int    jumpTo;
   int    panning;
   int    litRow;
   int    litCol;
   int    mColPos;      /* the assigned mouse position, valid with mColSet and mRowSet */
   int    mRowPos;
   xBool  mColSet;
   xBool  mRowSet;
};

/* ---------------------------------------------------------------------------------------------
   TBrowse: texts and colors
   --------------------------------------------------------------------------------------------- */

// The copy of a text of TBrowseInstance; NULL gives the default
static char *tbrowseText( const char *text, const char *standard )
{
   return xstrdup( IIF( text, text, standard ) );
}

// Replace a text of the browse by a copy of text; NULL gives standard; the copy comes first, so
// text may be the old text itself
static void tbrowseSetText( char **field, const char *text, const char *standard )
{
   char *copy = tbrowseText( text, standard );

   xfree( *field );
   *field = copy;
}

// The width of a text in characters
static int tbrowseLength( const char *text )
{
   int length = 0;

   for( const unsigned char *p = ( const unsigned char * )IIF( text, text, "" ); *p; ++p )
      length += ( *p & 0xC0 ) != 0x80;

   return length;
}

// T when the border has 0 or 8 characters
static xBool tbrowseBorderValid( const char *border )
{
   int length = tbrowseLength( border );

   return IIF( length == 0 || length == 8, T, F );
}

// A copy of text cut or filled with spaces to width characters
static char *tbrowseFit( const char *text, int width )
{
   char *fitted;
   char *p;
   int   count = 0;

   text = IIF( text, text, "" );
   width = IIF( width > 0, width, 0 );
   fitted = xgrab( strlen( text ) + ( size_t )width + 1 );
   p = fitted;

   while( *text && count < width )
   {
      *p++ = *text++;
      while( ( ( unsigned char )*text & 0xC0 ) == 0x80 )
         *p++ = *text++;

      ++count;
   }

   while( count++ < width )
      *p++ = ' ';

   *p = 0;

   return fitted;
}

// A copy of the line number line of text, from 1; the lines end with '\n'
static char *tbrowseLine( const char *text, int line )
{
   const char *start = IIF( text, text, "" );
   size_t      length;
   char       *copy;

   for( int i = 1; i < line; ++i )
   {
      start = strchr( start, '\n' );
      if( !start )
         return xstrdup( "" );

      ++start;
   }

   length = strcspn( start, "\n" );
   copy = xgrab( length + 1 );
   memcpy( copy, start, length );
   copy[ length ] = 0;

   return copy;
}

// The number of lines of text, and the width of the widest one into width; a '\n' at the end
// makes no new line
static int tbrowseLineCount( const char *text, int *width )
{
   size_t length = strlen( IIF( text, text, "" ) );
   int    count;

   *width = 0;
   if( length == 0 )
      return 0;

   if( text[ length - 1 ] == '\n' )
      --length;

   count = 1;
   for( size_t i = 0; i < length; ++i )
      count += text[ i ] == '\n';

   for( int i = 1; i <= count; ++i )
   {
      char *line = tbrowseLine( text, i );
      int   size = tbrowseLength( line );

      *width = IIF( size > *width, size, *width );
      xfree( line );
   }

   return count;
}

// A text made of count copies of text
static char *tbrowseRepeat( const char *text, int count )
{
   size_t length = strlen( text );
   char  *repeated;

   count = IIF( count > 0, count, 0 );
   repeated = xgrab( length * ( size_t )count + 1 );
   *repeated = 0;

   for( int i = 0; i < count; ++i )
      memcpy( repeated + length * ( size_t )i, text, length + 1 );

   return repeated;
}

// A copy of the last character of text; " " for an empty text
static char *tbrowseLastChar( const char *text )
{
   const char *p = text + strlen( text );

   if( p == text )
      return xstrdup( " " );

   do
      --p;
   while( p > text && ( ( unsigned char )*p & 0xC0 ) == 0x80 );

   return xstrdup( p );
}

// The color number index, from 1, of the colorSpec of the browse, into color; a missing color
// gives the first one; NULL: no colors at all, the current color
static const char *tbrowseColor( const TBrowse *browse, int index, char *color )
{
   const char *p = browse->colorSpec;
   size_t      length;

   for( int i = 1; i < index && p; ++i )
   {
      p = strchr( p, ',' );
      if( p )
         ++p;
   }

   if( !p || *p == ',' || *p == 0 )
      p = browse->colorSpec;

   length = strcspn( p, "," );
   length = IIF( length < TBROWSE_COLOR - 1, length, TBROWSE_COLOR - 1 );
   memcpy( color, p, length );
   color[ length ] = 0;

   return IIF( *color, color, NULL );
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: internals
   --------------------------------------------------------------------------------------------- */

// The column separator before column, from 1: its own or the one of the browse
static const char *tbrowseColSep( const TBrowse *browse, int column )
{
   const char *sep = browse->columns[ column - 1 ]->colSep;

   return IIF( sep, sep, browse->colSep );
}

// The heading separator under column, from 1: its own or the one of the browse
static const char *tbrowseHeadSep( const TBrowse *browse, int column )
{
   const char *sep = browse->columns[ column - 1 ]->headSep;

   return IIF( sep, sep, browse->headSep );
}

// The footing separator over column, from 1: its own or the one of the browse
static const char *tbrowseFootSep( const TBrowse *browse, int column )
{
   const char *sep = browse->columns[ column - 1 ]->footSep;

   return IIF( sep, sep, browse->footSep );
}

// The width of the column separator before column, from 1
static int tbrowseSepWidth( const TBrowse *browse, int column )
{
   return tbrowseLength( tbrowseColSep( browse, column ) );
}

// The cell at row and column, from 1
static TBrowseCell *tbrowseCell( const TBrowse *browse, int row, int column )
{
   return &browse->cells[ ( row - 1 ) * browse->layout + column - 1 ];
}

// The layout must be computed again: the coordinates, the separators, the colors or the columns
// have changed
static void tbrowseChanged( TBrowse *browse )
{
   browse->configured = F;
   browse->stable = F;
}

// The cursor moves: hitTop and hitBottom tell only about the stabilization of this move
static void tbrowseMoved( TBrowse *browse )
{
   browse->hitTop = F;
   browse->hitBottom = F;
   browse->stable = F;
}

// Move the data source rows forward (backward if negative) with the skip block; the rows really
// moved
static int tbrowseSkip( TBrowse *browse, int rows )
{
   int moved;

   if( rows == 0 || !browse->skipBlock )
      return 0;

   /* The answer of the program is kept between 0 and rows: a wrong sign must not move the rows out of the buffer */
   moved = browse->skipBlock( browse, rows );
   if( ( rows > 0 && moved < 0 ) || ( rows < 0 && moved > 0 ) )
      moved = 0;
   else if( ( rows > 0 && moved > rows ) || ( rows < 0 && moved < rows ) )
      moved = rows;

   return moved;
}

// Move the data source to the row of the cursor
static void tbrowseSync( TBrowse *browse )
{
   browse->bufPos += tbrowseSkip( browse, browse->rowPos - browse->bufPos );
   browse->rowPos = browse->bufPos;
}

// Release count cells
static void tbrowseFreeCells( TBrowseCell *cells, int count )
{
   if( cells )
   {
      for( int i = 0; i < count; ++i )
         xfree( cells[ i ].text );
   }

   xfree( cells );
}

// Write text at row and col with the color number colorIndex of the colorSpec, cut at the right
// edge of the browse
static void tbrowsePut( TBrowse *browse, int row, int col, const char *text, int colorIndex )
{
   char  color[ TBROWSE_COLOR ];
   char *fitted;
   int   width;

   if( col > browse->areaRight )
      return;

   width = tbrowseLength( text );
   width = IIF( width < browse->areaRight - col + 1, width, browse->areaRight - col + 1 );
   fitted = tbrowseFit( text, width );
   SetPos( row, col );
   DispOut( fitted, tbrowseColor( browse, colorIndex, color ) );
   xfree( fitted );
}

// Clear rows screen rows from top inside the border, with the first color
static void tbrowseClearRows( TBrowse *browse, int top, int rows )
{
   char *blank = tbrowseFit( "", browse->areaRight - browse->areaLeft + 1 );

   for( int i = 0; i < rows; ++i )
      tbrowsePut( browse, top + i, browse->areaLeft, blank, 1 );

   xfree( blank );
}

// The rows of the layout: the lines of the headings, the heading separator (0 or 1), the footing
// separator (0 or 1) and the lines of the footings; gives the number of data rows
static int tbrowseRowLayout( const TBrowse *browse, int *headRows, int *headSepRows, int *footSepRows, int *footRows )
{
   int   border = IIF( tbrowseLength( browse->border ) > 0, 1, 0 );
   xBool headSep = tbrowseLength( browse->headSep ) > 0;
   xBool footSep = tbrowseLength( browse->footSep ) > 0;
   int   width;
   int   rows;

   *headRows = 0;
   *footRows = 0;
   for( int i = 1; i <= browse->colCount; ++i )
   {
      const TBColumn *column = browse->columns[ i - 1 ];
      int             lines = tbrowseLineCount( column->heading, &width );

      *headRows = IIF( lines > *headRows, lines, *headRows );
      lines = tbrowseLineCount( column->footing, &width );
      *footRows = IIF( lines > *footRows, lines, *footRows );
      headSep = headSep || tbrowseLength( column->headSep ) > 0;
      footSep = footSep || tbrowseLength( column->footSep ) > 0;
   }

   *headSepRows = IIF( headSep, 1, 0 );
   *footSepRows = IIF( footSep, 1, 0 );
   rows = browse->nBottom - browse->nTop + 1 - 2 * border - *headRows - *headSepRows - *footSepRows - *footRows;

   return IIF( rows < 0, 0, rows );
}

// Compute the layout: the area inside the border, the lines of the headings and footings, the
// width of each column and the number of data rows; every row is read and drawn again; the
// colors of TBrowseColorRect() stay when the number of rows and columns does not change
static void tbrowseConfigure( TBrowse *browse )
{
   int          border = IIF( tbrowseLength( browse->border ) > 0, 1, 0 );
   int          count = browse->colCount;
   TBrowseCell *oldCells = browse->cells;
   int          oldRows = browse->rows;
   int          oldLayout = browse->layout;

   if( oldCells )
      tbrowseSync( browse );
   browse->areaTop = browse->nTop + border;
   browse->areaLeft = browse->nLeft + border;
   browse->areaBottom = browse->nBottom - border;
   browse->areaRight = browse->nRight - border;
   browse->rowCount = tbrowseRowLayout( browse, &browse->headRows, &browse->headSepRows, &browse->footSepRows, &browse->footRows );
   browse->colWidth = xrealloc( browse->colWidth, ( size_t )( count + 1 ) * sizeof( int ) );
   browse->cellWidth = xrealloc( browse->cellWidth, ( size_t )( count + 1 ) * sizeof( int ) );
   browse->cellPos = xrealloc( browse->cellPos, ( size_t )( count + 1 ) * sizeof( int ) );
   browse->colX = xrealloc( browse->colX, ( size_t )( count + 1 ) * sizeof( int ) );
   browse->sepX = xrealloc( browse->sepX, ( size_t )( count + 1 ) * sizeof( int ) );

   for( int i = 1; i <= count; ++i )
   {
      TBColumn *column = browse->columns[ i - 1 ];
      int       cell = tbrowseLength( column->block( column ) );
      int       width = cell;
      int       lineWidth;

      tbrowseLineCount( column->heading, &lineWidth );
      width = IIF( lineWidth > width, lineWidth, width );
      tbrowseLineCount( column->footing, &lineWidth );
      width = IIF( lineWidth > width, lineWidth, width );

      if( column->width != NIL )
      {
         if( column->width > 0 )
         {
            width = column->width;
            if( column->width < cell || column->type == 'C' )
               cell = column->width;
         }
         else
            cell = 0;
      }

      browse->colWidth[ i - 1 ] = width;
      browse->cellWidth[ i - 1 ] = cell;
      browse->cellPos[ i - 1 ] = 0;
      if( cell > 0 && width > cell )
      {
         if( column->type == 'N' )
            browse->cellPos[ i - 1 ] = width - cell;
         else if( column->type == 'L' )
            browse->cellPos[ i - 1 ] = ( width - cell ) / 2;
      }

      browse->colX[ i - 1 ] = -1;
      browse->sepX[ i - 1 ] = -1;
   }

   browse->dataTop = browse->areaTop + browse->headRows + browse->headSepRows;
   browse->rowPos = IIF( browse->rowPos > browse->rowCount, browse->rowCount, browse->rowPos );
   browse->rowPos = IIF( browse->rowPos < 1, 1, browse->rowPos );
   browse->bufPos = browse->rowPos;

   /* The layout changes only together with the cells: an error in a column block leaves both old */
   browse->layout = count;
   browse->rows = browse->rowCount;
   browse->cells = xgrabz( ( size_t )( browse->rows * browse->layout + 1 ) * sizeof( TBrowseCell ) );
   browse->rowRead = xrealloc( browse->rowRead, ( size_t )( browse->rows + 1 ) * sizeof( xBool ) );
   browse->rowShown = xrealloc( browse->rowShown, ( size_t )( browse->rows + 1 ) * sizeof( xBool ) );

   if( oldCells && oldRows == browse->rows && oldLayout == browse->layout )
   {
      for( int i = 0; i < browse->rows * browse->layout; ++i )
      {
         if( oldCells[ i ].rect )
         {
            browse->cells[ i ].standard = oldCells[ i ].standard;
            browse->cells[ i ].selected = oldCells[ i ].selected;
            browse->cells[ i ].rect = T;
         }
      }
   }

   tbrowseFreeCells( oldCells, oldRows * oldLayout );
   for( int i = 0; i < browse->rows; ++i )
      browse->rowRead[ i ] = browse->rowShown[ i ] = F;

   browse->configured = T;
   browse->reread = T;
   browse->framesShown = F;
   browse->litRow = 0;
   browse->stable = F;
}

// The free width of the browse with the frozen columns and the columns from first to last
static int tbrowseFreeWidth( const TBrowse *browse, int freeze, int first, int last )
{
   int   width = browse->areaRight - browse->areaLeft + 1;
   xBool start = T;

   for( int i = 1; i <= last; ++i )
   {
      if( i <= freeze || i >= first )
      {
         width -= browse->colWidth[ i - 1 ] + IIF( start, 0, tbrowseSepWidth( browse, i ) );
         start = F;
      }
   }

   return width;
}

// The last column that fits on the screen after the frozen columns, from first
static int tbrowseLastColumn( const TBrowse *browse, int freeze, int first )
{
   int last = first;

   if( first > browse->colCount )
      return browse->colCount;

   while( last < browse->colCount && tbrowseFreeWidth( browse, freeze, first, last + 1 ) >= 0 )
      ++last;

   return last;
}

// Choose the visible columns around the cursor column and their screen columns; leftVisible and
// rightVisible
static void tbrowseArrange( TBrowse *browse )
{
   int   count = browse->colCount;
   int   freeze = IIF( browse->freeze < 0, 0, IIF( browse->freeze > count, count, browse->freeze ) );
   xBool start = T;
   int   first;
   int   last;
   int   pad;
   int   x;

   if( count == 0 )
   {
      browse->leftVisible = 0;
      browse->rightVisible = 0;
      return;
   }

   browse->colPos = IIF( browse->colPos > count, count, browse->colPos );
   browse->colPos = IIF( browse->colPos < 1, 1, browse->colPos );
   first = IIF( browse->leftVisible < count, browse->leftVisible, count );
   first = IIF( first > freeze + 1, first, freeze + 1 );
   if( !browse->panning && browse->colPos > freeze && browse->colPos < first )
      first = browse->colPos;

   last = tbrowseLastColumn( browse, freeze, first );
   while( browse->panning > 0 && last <= browse->rightVisible && first < count )
   {
      ++first;
      last = tbrowseLastColumn( browse, freeze, first );
   }

   if( browse->panning )
   {
      if( browse->colPos > freeze )
      {
         browse->colPos = IIF( browse->colPos < last, browse->colPos, last );
         browse->colPos = IIF( browse->colPos > first, browse->colPos, first );
      }
   }
   else
   {
      while( browse->colPos > last && first < count )
      {
         ++first;
         last = tbrowseLastColumn( browse, freeze, first );
      }
   }

   browse->panning = 0;
   while( first > freeze + 1 && tbrowseFreeWidth( browse, freeze, first - 1, last ) >= 0 )
      --first;

   pad = tbrowseFreeWidth( browse, freeze, first, last ) / 2;
   pad = IIF( pad < 0, 0, pad );
   x = browse->areaLeft;

   for( int i = 1; i <= count; ++i )
   {
      int colX = -1;
      int sepX = -1;

      if( i <= freeze || ( i >= first && i <= last ) )
      {
         if( !start )
         {
            sepX = x;
            x += tbrowseSepWidth( browse, i );
         }

         if( i == first )
            x += pad;

         colX = x;
         x += browse->colWidth[ i - 1 ];
         start = F;
      }

      if( colX != browse->colX[ i - 1 ] || sepX != browse->sepX[ i - 1 ] )
      {
         browse->colX[ i - 1 ] = colX;
         browse->sepX[ i - 1 ] = sepX;
         browse->framesShown = F;
      }
   }

   browse->leftVisible = IIF( first <= count, first, 0 );
   browse->rightVisible = IIF( first <= count, last, 0 );
}

// Shift the read rows up (shift > 0) or down (shift < 0); the rows that come in must be read; the
// colors of TBrowseColorRect() go off the screen with their rows
static void tbrowseShiftRows( TBrowse *browse, int shift )
{
   int rows = browse->rows;
   int layout = browse->layout;
   int size = IIF( shift < 0, -shift, shift );

   if( size >= rows )
   {
      for( int i = 0; i < rows; ++i )
         browse->rowRead[ i ] = F;

      for( int i = 0; i < rows * layout; ++i )
         browse->cells[ i ].rect = F;
   }
   else if( shift > 0 )
   {
      for( int i = 0; i < shift * layout; ++i )
         xfree( browse->cells[ i ].text );

      memmove( browse->cells, &browse->cells[ shift * layout ], ( size_t )( ( rows - shift ) * layout ) * sizeof( TBrowseCell ) );
      memset( &browse->cells[ ( rows - shift ) * layout ], 0, ( size_t )( shift * layout ) * sizeof( TBrowseCell ) );
      memmove( browse->rowRead, &browse->rowRead[ shift ], ( size_t )( rows - shift ) * sizeof( xBool ) );
      for( int i = rows - shift; i < rows; ++i )
         browse->rowRead[ i ] = F;
   }
   else
   {
      for( int i = ( rows - size ) * layout; i < rows * layout; ++i )
         xfree( browse->cells[ i ].text );

      memmove( &browse->cells[ size * layout ], browse->cells, ( size_t )( ( rows - size ) * layout ) * sizeof( TBrowseCell ) );
      memset( browse->cells, 0, ( size_t )( size * layout ) * sizeof( TBrowseCell ) );
      memmove( &browse->rowRead[ size ], browse->rowRead, ( size_t )( rows - size ) * sizeof( xBool ) );
      for( int i = 0; i < size; ++i )
         browse->rowRead[ i ] = F;
   }

   for( int i = 0; i < rows; ++i )
      browse->rowShown[ i ] = F;
}

// Carry out the rows to move of TBrowseUp(), TBrowseDown(), TBrowsePageUp() and
// TBrowsePageDown(); hitTop and hitBottom. Several TBrowseUp() or TBrowseDown() before the
// stabilization act as many single moves: the cursor stops on the first or last row and the
// rows scroll by the rest
static void tbrowseMoveRows( TBrowse *browse )
{
   int   move = browse->rowMove + browse->rowPos - browse->bufPos;
   int   newPos = browse->rowPos + browse->rowMove;
   int   last = IIF( browse->rowCount < 1, 1, browse->rowCount );
   xBool paging = browse->rowPaging;
   xBool setPos = T;
   int   shift = 0;
   int   moved;

   browse->hitTop = F;
   browse->hitBottom = F;
   if( newPos < 1 )
   {
      if( paging )
         move -= browse->rowPos - 1;
   }
   else if( newPos > browse->dataRows )
   {
      if( paging )
         move += browse->dataRows - browse->rowPos;
   }
   else
      browse->rowPos = newPos;

   browse->rowMove = 0;
   browse->rowPaging = F;
   moved = tbrowseSkip( browse, move );
   if( moved > 0 )
   {
      int limit = IIF( browse->bufPos + moved < browse->rowCount, browse->bufPos + moved, browse->rowCount );

      for( int i = browse->dataRows + 1; i <= limit; ++i )
         browse->rowRead[ i - 1 ] = F;

      browse->bufPos += moved;
      if( browse->bufPos > last )
      {
         shift = browse->bufPos - last;
         browse->bufPos = last;
         setPos = F;
      }

      if( browse->bufPos > browse->dataRows )
      {
         browse->dataRows = browse->bufPos;
         if( moved != move )
            setPos = F;
      }
   }
   else if( moved < 0 )
   {
      browse->bufPos += moved;
      if( browse->bufPos < 1 )
      {
         browse->dataRows = IIF( browse->dataRows - browse->bufPos + 1 < browse->rowCount, browse->dataRows - browse->bufPos + 1, browse->rowCount );
         shift = browse->bufPos - 1;
         browse->bufPos = 1;
         setPos = F;
      }
   }
   else if( move > 0 )
   {
      browse->hitBottom = browse->bufPos == browse->rowPos;
      browse->dataRows = browse->bufPos;
      for( int i = browse->dataRows + 1; i <= browse->rowCount; ++i )
         browse->rowRead[ i - 1 ] = F;
   }
   else if( move < 0 )
   {
      browse->hitTop = browse->bufPos == browse->rowPos;
      if( browse->bufPos > 1 )
      {
         shift = browse->bufPos - 1;
         browse->bufPos = 1;
      }
   }

   if( !paging && moved != 0 && moved != move )
   {
      browse->hitTop = move < 0;
      browse->hitBottom = move > 0;
   }

   if( shift != 0 )
      tbrowseShiftRows( browse, shift );

   if( setPos || !paging )
      browse->rowPos = browse->bufPos;
}

// Read every row again: skipBlock( 0 ) first, which lets the data source refresh the current
// record (xBase does it so), then the data source goes back to the first row of the screen
static void tbrowseRefill( TBrowse *browse )
{
   if( browse->skipBlock )
      browse->skipBlock( browse, 0 );

   tbrowseSync( browse );
   browse->rowPos = 1 - tbrowseSkip( browse, 1 - browse->rowPos );
   browse->bufPos = 1;
   browse->dataRows = browse->rowCount;
   browse->reread = F;

   for( int i = 0; i < browse->rows; ++i )
      browse->rowRead[ i ] = F;
}

// Read the cells of row from the data source, with the blocks and the color blocks of the columns;
// the cells colored by TBrowseColorRect() keep their colors
static void tbrowseReadRow( TBrowse *browse, int row )
{
   xBool data = row <= browse->dataRows;

   if( data && row != browse->bufPos )
   {
      browse->bufPos += tbrowseSkip( browse, row - browse->bufPos );
      if( browse->bufPos != row )
      {
         browse->dataRows = browse->bufPos;
         data = F;
      }
   }

   for( int i = 1; i <= browse->colCount; ++i )
   {
      TBColumn    *column = browse->columns[ i - 1 ];
      TBrowseCell *cell = tbrowseCell( browse, row, i );

      if( !cell->rect )
      {
         cell->standard = column->defColor[ 0 ];
         cell->selected = column->defColor[ 1 ];
      }

      if( data )
      {
         /* The old text stays until the block returns: an error in the block must not leave a freed text */
         char *text = tbrowseFit( column->block( column ), browse->cellWidth[ i - 1 ] );

         xfree( cell->text );
         cell->text = text;

         if( column->colorBlock )
         {
            int colors[ 4 ];

            memcpy( colors, column->defColor, sizeof( colors ) );
            column->colorBlock( column, colors );
            if( !cell->rect )
            {
               cell->standard = colors[ 0 ];
               cell->selected = colors[ 1 ];
            }
         }
      }
      else
      {
         xfree( cell->text );
         cell->text = tbrowseFit( "", browse->cellWidth[ i - 1 ] );
      }
   }

   browse->rowRead[ row - 1 ] = T;
   browse->rowShown[ row - 1 ] = F;
}

// Draw a heading or a footing of column, rows lines from top
static void tbrowseDrawTitle( TBrowse *browse, int column, const char *text, int top, int rows, int colorIndex )
{
   int width;
   int count = tbrowseLineCount( text, &width );

   for( int i = 1; i <= rows; ++i )
   {
      char *line = IIF( i <= count, tbrowseLine( text, i ), xstrdup( "" ) );
      char *fitted = tbrowseFit( line, browse->colWidth[ column - 1 ] );

      tbrowsePut( browse, top + i - 1, browse->colX[ column - 1 ], fitted, colorIndex );
      xfree( fitted );
      xfree( line );
   }
}

// Draw the heading separator (head T) or the footing separator line at row
static void tbrowseDrawSeparator( TBrowse *browse, int row, xBool head )
{
   int   last = 0;
   xBool start = T;

   for( int i = 1; i <= browse->colCount; ++i )
   {
      if( browse->colX[ i - 1 ] >= 0 )
         last = i;
   }

   for( int i = 1; i <= browse->colCount; ++i )
   {
      const char *sep;
      char       *fill;
      char       *text;
      int         end;

      if( browse->colX[ i - 1 ] < 0 )
         continue;

      sep = IIF( head, tbrowseHeadSep( browse, i ), tbrowseFootSep( browse, i ) );
      fill = tbrowseLastChar( sep );
      end = browse->colX[ i - 1 ] + browse->colWidth[ i - 1 ];

      if( start )
      {
         text = tbrowseRepeat( fill, end - browse->areaLeft );
         tbrowsePut( browse, row, browse->areaLeft, text, 1 );
         xfree( text );
      }
      else
      {
         int   gap = browse->colX[ i - 1 ] - browse->sepX[ i - 1 ];
         char *front = tbrowseFit( sep, IIF( tbrowseSepWidth( browse, i ) < gap, tbrowseSepWidth( browse, i ), gap ) );
         char *rest = tbrowseRepeat( fill, gap - tbrowseLength( front ) + browse->colWidth[ i - 1 ] );

         tbrowsePut( browse, row, browse->sepX[ i - 1 ], front, 1 );
         tbrowsePut( browse, row, browse->sepX[ i - 1 ] + tbrowseLength( front ), rest, 1 );
         xfree( front );
         xfree( rest );
      }

      if( i == last )
      {
         text = tbrowseRepeat( fill, browse->areaRight - end + 1 );
         tbrowsePut( browse, row, end, text, 1 );
         xfree( text );
      }

      xfree( fill );
      start = F;
   }
}

// Draw the border, the headings, the footings and their separators
static void tbrowseDrawFrames( TBrowse *browse )
{
   int footTop = browse->areaBottom - browse->footRows + 1;

   if( tbrowseLength( browse->border ) > 0 )
   {
      char color[ TBROWSE_COLOR ];

      DispBox( browse->nTop, browse->nLeft, browse->nBottom, browse->nRight, browse->border, tbrowseColor( browse, 1, color ) );
   }

   tbrowseClearRows( browse, browse->areaTop, browse->headRows + browse->headSepRows );
   tbrowseClearRows( browse, browse->areaBottom - browse->footRows - browse->footSepRows + 1, browse->footRows + browse->footSepRows );

   for( int i = 1; i <= browse->colCount; ++i )
   {
      if( browse->colX[ i - 1 ] >= 0 )
      {
         TBColumn *column = browse->columns[ i - 1 ];

         tbrowseDrawTitle( browse, i, column->heading, browse->areaTop, browse->headRows, column->defColor[ 2 ] );
         tbrowseDrawTitle( browse, i, column->footing, footTop, browse->footRows, column->defColor[ 3 ] );
      }
   }

   if( browse->headSepRows > 0 )
      tbrowseDrawSeparator( browse, browse->areaTop + browse->headRows, T );

   if( browse->footSepRows > 0 )
      tbrowseDrawSeparator( browse, browse->areaBottom - browse->footRows, F );

   browse->framesShown = T;
   for( int i = 0; i < browse->rows; ++i )
      browse->rowShown[ i ] = F;
}

// Draw the cell at row and column, from 1, standard or selected
static void tbrowseDrawCell( TBrowse *browse, int row, int column, xBool selected )
{
   TBrowseCell *cell = tbrowseCell( browse, row, column );
   int          screenRow = browse->dataTop + row - 1;
   int          x = browse->colX[ column - 1 ];

   if( !selected )
   {
      char *blank = tbrowseFit( "", browse->colWidth[ column - 1 ] );

      tbrowsePut( browse, screenRow, x, blank, cell->standard );
      xfree( blank );
   }

   if( cell->text && browse->cellWidth[ column - 1 ] > 0 )
      tbrowsePut( browse, screenRow, x + browse->cellPos[ column - 1 ], cell->text, IIF( selected, cell->selected, cell->standard ) );
}

// Draw the data row row, from 1, with its column separators
static void tbrowseDrawRow( TBrowse *browse, int row )
{
   tbrowseClearRows( browse, browse->dataTop + row - 1, 1 );

   for( int i = 1; i <= browse->colCount; ++i )
   {
      if( browse->sepX[ i - 1 ] >= 0 )
         tbrowsePut( browse, browse->dataTop + row - 1, browse->sepX[ i - 1 ], tbrowseColSep( browse, i ), 1 );

      if( browse->colX[ i - 1 ] >= 0 )
         tbrowseDrawCell( browse, row, i, F );
   }

   browse->rowShown[ row - 1 ] = T;
   if( row == browse->litRow )
      browse->litRow = 0;
}

// T: the cursor is on a cell that was read and is on the screen
static xBool tbrowseOnCell( const TBrowse *browse )
{
   if( !browse->configured || browse->rowPos < 1 || browse->rowPos > browse->rows || browse->colPos < 1 || browse->colPos > browse->layout )
      return F;

   return browse->rowRead[ browse->rowPos - 1 ] && browse->colX[ browse->colPos - 1 ] >= 0;
}

// The place of key in the dictionary of TBrowseSetKey(); -1: not there
static int tbrowseKeyIndex( const TBrowse *browse, int key )
{
   for( int i = 0; i < browse->keyCount; ++i )
   {
      if( browse->keys[ i ].key == key )
         return i;
   }

   return -1;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: the default keys of TBrowseSetKey()
   --------------------------------------------------------------------------------------------- */

static int tbrowseKeyDown( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseDown( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyEnd( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseEnd( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyGoBottom( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseGoBottom( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyGoTop( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseGoTop( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyHome( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseHome( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyLeft( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseLeft( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyPageDown( TBrowse *browse, int key )
{
   ( void )key;
   TBrowsePageDown( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyPageUp( TBrowse *browse, int key )
{
   ( void )key;
   TBrowsePageUp( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyPanEnd( TBrowse *browse, int key )
{
   ( void )key;
   TBrowsePanEnd( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyPanHome( TBrowse *browse, int key )
{
   ( void )key;
   TBrowsePanHome( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyPanLeft( TBrowse *browse, int key )
{
   ( void )key;
   TBrowsePanLeft( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyPanRight( TBrowse *browse, int key )
{
   ( void )key;
   TBrowsePanRight( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyRight( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseRight( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyUp( TBrowse *browse, int key )
{
   ( void )key;
   TBrowseUp( browse );

   return TBR_CONTINUE;
}

static int tbrowseKeyExit( TBrowse *browse, int key )
{
   ( void )browse;
   ( void )key;

   return TBR_EXIT;
}

// The left mouse button: the cursor goes to the cell under the mouse; TBR_EXCEPTION outside the
// cells
static int tbrowseKeyMouse( TBrowse *browse, int key )
{
   int count;

   ( void )key;
   if( TBrowseHitTest( browse, MRow(), MCol() ) != HTCELL )
      return TBR_EXCEPTION;

   for( count = TBrowseGetMRowPos( browse ) - browse->rowPos; count < 0; ++count )
      TBrowseUp( browse );

   for( ; count > 0; --count )
      TBrowseDown( browse );

   for( count = TBrowseGetMColPos( browse ) - browse->colPos; count < 0; ++count )
      TBrowseLeft( browse );

   for( ; count > 0; --count )
      TBrowseRight( browse );

   return TBR_CONTINUE;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: creating and freeing
   --------------------------------------------------------------------------------------------- */

// Release a TBrowse object, its texts and its columns
void TBrowseFree( TBrowse *browse )
{
   if( !browse )
      return;

   for( int i = 0; i < browse->colCount; ++i )
      TBColumnFree( browse->columns[ i ] );

   tbrowseFreeCells( browse->cells, browse->rows * browse->layout );
   xfree( browse->colWidth );
   xfree( browse->cellWidth );
   xfree( browse->cellPos );
   xfree( browse->colX );
   xfree( browse->sepX );
   xfree( browse->rowRead );
   xfree( browse->rowShown );
   xfree( browse->keys );
   xfree( browse->styles );
   xfree( browse->columns );
   xfree( browse->colorSpec );
   xfree( browse->border );
   xfree( browse->colSep );
   xfree( browse->headSep );
   xfree( browse->footSep );
   xfree( browse->message );
   xfree( browse );
}

// Create a new TBrowse object; NIL coordinates give the whole screen; instance NULL, or its NULL
// texts and blocks and zero numbers, keep the defaults (rowPos and colPos below 1 give 1, a
// border not of 0 or 8 characters gives the default, no border); TBrowseFree() releases it
TBrowse *TBrowseNew( int top, int left, int bottom, int right, const TBrowseInstance *instance )
{
   static const TBrowseInstance standard;
   static const TBrowseKey      keys[] = {
      { K_DOWN,        tbrowseKeyDown },
      { K_END,         tbrowseKeyEnd },
      { K_CTRL_PGDN,   tbrowseKeyGoBottom },
      { K_CTRL_PGUP,   tbrowseKeyGoTop },
      { K_HOME,        tbrowseKeyHome },
      { K_LEFT,        tbrowseKeyLeft },
      { K_PGDN,        tbrowseKeyPageDown },
      { K_PGUP,        tbrowseKeyPageUp },
      { K_CTRL_END,    tbrowseKeyPanEnd },
      { K_CTRL_HOME,   tbrowseKeyPanHome },
      { K_CTRL_LEFT,   tbrowseKeyPanLeft },
      { K_CTRL_RIGHT,  tbrowseKeyPanRight },
      { K_RIGHT,       tbrowseKeyRight },
      { K_UP,          tbrowseKeyUp },
      { K_ESC,         tbrowseKeyExit },
      { K_LBUTTONDOWN, tbrowseKeyMouse }
   };
   TBrowse *browse = xgrabz( sizeof( TBrowse ) );

   if( !instance )
      instance = &standard;

   browse->nTop = IIF( top == NIL, 0, top );
   browse->nLeft = IIF( left == NIL, 0, left );
   browse->nBottom = IIF( bottom == NIL, MaxRow(), bottom );
   browse->nRight = IIF( right == NIL, MaxCol(), right );
   browse->colorSpec = tbrowseText( instance->colorSpec, SetColor( NULL ) );
   browse->border = xstrdup( IIF( instance->border && tbrowseBorderValid( instance->border ), instance->border, "" ) );
   browse->colSep = tbrowseText( instance->colSep, " " );
   browse->headSep = tbrowseText( instance->headSep, "" );
   browse->footSep = tbrowseText( instance->footSep, "" );
   browse->message = tbrowseText( instance->message, "" );
   browse->freeze = instance->freeze;
   browse->rowPos = IIF( instance->rowPos < 1, 1, instance->rowPos );
   browse->colPos = IIF( instance->colPos < 1, 1, instance->colPos );
   browse->goTopBlock = instance->goTopBlock;
   browse->goBottomBlock = instance->goBottomBlock;
   browse->skipBlock = instance->skipBlock;
   browse->cargo = instance->cargo;
   browse->autoLite = T;
   browse->bufPos = 1;
   browse->keyCount = ( int )( sizeof( keys ) / sizeof( keys[ 0 ] ) );
   browse->keys = xgrab( sizeof( keys ) );
   memcpy( browse->keys, keys, sizeof( keys ) );

   return browse;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: columns
   --------------------------------------------------------------------------------------------- */

// Add a column at the end of the browse; the browse owns it from now on and TBrowseFree()
// releases it; F with no browse or no column
xBool TBrowseAddColumn( TBrowse *browse, TBColumn *column )
{
   return TBrowseInsColumn( browse, TBrowseGetColCount( browse ) + 1, column ) != NULL;
}

// Remove the column at position, from 1, and give it back: the caller owns it again and
// releases it with TBColumnFree(); NULL with no browse or a position out of range
TBColumn *TBrowseDelColumn( TBrowse *browse, int position )
{
   TBColumn *column = TBrowseGetColumn( browse, position );

   if( !column )
      return NULL;

   memmove( &browse->columns[ position - 1 ], &browse->columns[ position ], ( size_t )( browse->colCount - position ) * sizeof( TBColumn * ) );
   --browse->colCount;
   tbrowseChanged( browse );

   return column;
}

// The number of columns of the browse; 0 with no browse
int TBrowseGetColCount( const TBrowse *browse )
{
   return IIF( browse, browse->colCount, 0 );
}

// The column at position, from 1; NULL with no browse or a position out of range; the column
// stays owned by the browse
TBColumn *TBrowseGetColumn( const TBrowse *browse, int position )
{
   if( !browse || position < 1 || position > browse->colCount )
      return NULL;

   return browse->columns[ position - 1 ];
}

// Insert a column at position, from 1 to the number of columns + 1, and give it back, as xBase
// does; the browse owns it from now on and TBrowseFree() releases it; NULL with no browse, no
// column or a position out of range, and then the caller still owns the column
TBColumn *TBrowseInsColumn( TBrowse *browse, int position, TBColumn *column )
{
   if( !browse || !column || position < 1 || position > browse->colCount + 1 )
      return NULL;

   if( browse->colCount >= browse->capacity )
   {
      browse->capacity += 8;
      browse->columns = xrealloc( browse->columns, ( size_t )browse->capacity * sizeof( TBColumn * ) );
   }

   memmove( &browse->columns[ position ], &browse->columns[ position - 1 ], ( size_t )( browse->colCount - position + 1 ) * sizeof( TBColumn * ) );
   browse->columns[ position - 1 ] = column;
   ++browse->colCount;
   tbrowseChanged( browse );

   return column;
}

// Replace the column at position, from 1, and give back the old one: the browse owns the new
// column, the caller owns the old one and releases it with TBColumnFree(); NULL with no browse,
// no column or a position out of range, and then the caller still owns the new column
TBColumn *TBrowseSetColumn( TBrowse *browse, int position, TBColumn *column )
{
   TBColumn *old = TBrowseGetColumn( browse, position );

   if( !old || !column )
      return NULL;

   browse->columns[ position - 1 ] = column;
   tbrowseChanged( browse );

   return old;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: instance variables
   --------------------------------------------------------------------------------------------- */

// T: the current cell is highlighted; F with no browse
xBool TBrowseGetAutoLite( const TBrowse *browse )
{
   return IIF( browse, browse->autoLite, F );
}

// The characters drawn around the browse; "": none; NULL with no browse
const char *TBrowseGetBorder( const TBrowse *browse )
{
   return IIF( browse, browse->border, NULL );
}

// The cargo of the browse, the data of its blocks; NULL with no browse
void *TBrowseGetCargo( const TBrowse *browse )
{
   return IIF( browse, browse->cargo, NULL );
}

// The color table of the browse; NULL with no browse
const char *TBrowseGetColorSpec( const TBrowse *browse )
{
   return IIF( browse, browse->colorSpec, NULL );
}

// The column of the cursor, from 1; 0 with no browse
int TBrowseGetColPos( const TBrowse *browse )
{
   return IIF( browse, browse->colPos, 0 );
}

// The column separator of the browse; NULL with no browse
const char *TBrowseGetColSep( const TBrowse *browse )
{
   return IIF( browse, browse->colSep, NULL );
}

// The footing separator of the browse; NULL with no browse
const char *TBrowseGetFootSep( const TBrowse *browse )
{
   return IIF( browse, browse->footSep, NULL );
}

// The number of frozen columns on the left; 0 with no browse
int TBrowseGetFreeze( const TBrowse *browse )
{
   return IIF( browse, browse->freeze, 0 );
}

// The heading separator of the browse; NULL with no browse
const char *TBrowseGetHeadSep( const TBrowse *browse )
{
   return IIF( browse, browse->headSep, NULL );
}

// T: the end of the data was reached; F with no browse
xBool TBrowseGetHitBottom( const TBrowse *browse )
{
   return IIF( browse, browse->hitBottom, F );
}

// T: the beginning of the data was reached; F with no browse
xBool TBrowseGetHitTop( const TBrowse *browse )
{
   return IIF( browse, browse->hitTop, F );
}

// The leftmost unfrozen column on the screen; 0: every column is frozen, or no browse
int TBrowseGetLeftVisible( const TBrowse *browse )
{
   return IIF( browse, browse->leftVisible, 0 );
}

// The data column under the mouse now (MRow(), MCol()), from 1; 0 when the mouse is not on a
// column of the browse, before the first stabilization, or with no browse
int TBrowseGetMColPos( const TBrowse *browse )
{
   int row = MRow();
   int col = MCol();

   if( browse && browse->mColSet )
      return browse->mColPos;

   if( !browse || !browse->configured || row < browse->areaTop || row > browse->areaBottom )
      return 0;

   for( int i = 1; i <= browse->layout; ++i )
   {
      if( browse->colX[ i - 1 ] >= 0 && col >= browse->colX[ i - 1 ] && col < browse->colX[ i - 1 ] + browse->colWidth[ i - 1 ] && col <= browse->areaRight )
         return i;
   }

   return 0;
}

// The text for the status bar; NULL with no browse
const char *TBrowseGetMessage( const TBrowse *browse )
{
   return IIF( browse, browse->message, NULL );
}

// The data row under the mouse now (MRow(), MCol()), from 1; the headings, footings and separators
// are not data rows; 0 when the mouse is not on a data row, before the first stabilization, or
// with no browse
int TBrowseGetMRowPos( const TBrowse *browse )
{
   int row = MRow();
   int col = MCol();

   if( browse && browse->mRowSet )
      return browse->mRowPos;

   if( !browse || !browse->configured || col < browse->areaLeft || col > browse->areaRight || row < browse->dataTop || row >= browse->dataTop + browse->rowCount )
      return 0;

   return row - browse->dataTop + 1;
}

// The bottom row of the browse; 0 with no browse
int TBrowseGetNBottom( const TBrowse *browse )
{
   return IIF( browse, browse->nBottom, 0 );
}

// The left column of the browse; 0 with no browse
int TBrowseGetNLeft( const TBrowse *browse )
{
   return IIF( browse, browse->nLeft, 0 );
}

// The right column of the browse; 0 with no browse
int TBrowseGetNRight( const TBrowse *browse )
{
   return IIF( browse, browse->nRight, 0 );
}

// The top row of the browse; 0 with no browse
int TBrowseGetNTop( const TBrowse *browse )
{
   return IIF( browse, browse->nTop, 0 );
}

// The rightmost unfrozen column on the screen; 0: every visible column is frozen, or no browse
int TBrowseGetRightVisible( const TBrowse *browse )
{
   return IIF( browse, browse->rightVisible, 0 );
}

// The number of data rows on the screen, without the headings, footings and separators; known
// also before the first stabilization; 0 with no browse
int TBrowseGetRowCount( const TBrowse *browse )
{
   int headRows;
   int headSepRows;
   int footSepRows;
   int footRows;

   if( !browse )
      return 0;

   return IIF( browse->configured, browse->rowCount, tbrowseRowLayout( browse, &headRows, &headSepRows, &footSepRows, &footRows ) );
}

// The data row of the cursor, from 1; 0 with no browse
int TBrowseGetRowPos( const TBrowse *browse )
{
   return IIF( browse, browse->rowPos, 0 );
}

// T: the browse is stable, everything is on the screen; F with no browse
xBool TBrowseGetStable( const TBrowse *browse )
{
   return IIF( browse, browse->stable, F );
}

// Set the highlighting of the current cell
xBool TBrowseSetAutoLite( TBrowse *browse, xBool autoLite )
{
   if( !browse )
      return F;

   browse->autoLite = autoLite;
   browse->stable = F;

   return T;
}

// Set the characters drawn around the browse: "" none or 8 characters; NULL: ""; F with another
// length
xBool TBrowseSetBorder( TBrowse *browse, const char *border )
{
   if( !browse || ( border && !tbrowseBorderValid( border ) ) )
      return F;

   tbrowseSetText( &browse->border, border, "" );
   tbrowseChanged( browse );

   return T;
}

// Set the cargo of the browse, the data of its blocks; the library does not own it
xBool TBrowseSetCargo( TBrowse *browse, void *cargo )
{
   if( !browse )
      return F;

   browse->cargo = cargo;

   return T;
}

// Set the color table of the browse; NULL: SetColor()
xBool TBrowseSetColorSpec( TBrowse *browse, const char *colorSpec )
{
   if( !browse )
      return F;

   tbrowseSetText( &browse->colorSpec, colorSpec, SetColor( NULL ) );
   tbrowseChanged( browse );

   return T;
}

// Set the column of the cursor, from 1
xBool TBrowseSetColPos( TBrowse *browse, int colPos )
{
   if( !browse )
      return F;

   browse->colPos = colPos;
   browse->stable = F;

   return T;
}

// Set the column separator of the browse; NULL: " "
xBool TBrowseSetColSep( TBrowse *browse, const char *colSep )
{
   if( !browse )
      return F;

   tbrowseSetText( &browse->colSep, colSep, " " );
   tbrowseChanged( browse );

   return T;
}

// Set the footing separator of the browse; NULL: ""
xBool TBrowseSetFootSep( TBrowse *browse, const char *footSep )
{
   if( !browse )
      return F;

   tbrowseSetText( &browse->footSep, footSep, "" );
   tbrowseChanged( browse );

   return T;
}

// Set the number of frozen columns on the left
xBool TBrowseSetFreeze( TBrowse *browse, int freeze )
{
   if( !browse )
      return F;

   browse->freeze = freeze;
   browse->stable = F;

   return T;
}

// Set the block of TBrowseGoBottom(); NULL: none
xBool TBrowseSetGoBottomBlock( TBrowse *browse, TBrowseGoBlock block )
{
   if( !browse )
      return F;

   browse->goBottomBlock = block;

   return T;
}

// Set the block of TBrowseGoTop(); NULL: none
xBool TBrowseSetGoTopBlock( TBrowse *browse, TBrowseGoBlock block )
{
   if( !browse )
      return F;

   browse->goTopBlock = block;

   return T;
}

// Set the heading separator of the browse; NULL: ""
xBool TBrowseSetHeadSep( TBrowse *browse, const char *headSep )
{
   if( !browse )
      return F;

   tbrowseSetText( &browse->headSep, headSep, "" );
   tbrowseChanged( browse );

   return T;
}

// Set the flag of the end of the data; the stabilization sets it again (xBase: assignable)
xBool TBrowseSetHitBottom( TBrowse *browse, xBool hitBottom )
{
   if( !browse )
      return F;

   browse->hitBottom = hitBottom;

   return T;
}

// Set the flag of the beginning of the data; the stabilization sets it again (xBase: assignable)
xBool TBrowseSetHitTop( TBrowse *browse, xBool hitTop )
{
   if( !browse )
      return F;

   browse->hitTop = hitTop;

   return T;
}

// Set the data column of the mouse until the next TBrowseHitTest()
xBool TBrowseSetMColPos( TBrowse *browse, int mColPos )
{
   if( !browse )
      return F;

   browse->mColPos = mColPos;
   browse->mColSet = T;

   return T;
}

// Set the data row of the mouse until the next TBrowseHitTest()
xBool TBrowseSetMRowPos( TBrowse *browse, int mRowPos )
{
   if( !browse )
      return F;

   browse->mRowPos = mRowPos;
   browse->mRowSet = T;

   return T;
}

// Set the text for the status bar; NULL: ""
xBool TBrowseSetMessage( TBrowse *browse, const char *message )
{
   if( !browse )
      return F;

   tbrowseSetText( &browse->message, message, "" );

   return T;
}

// Set the bottom row of the browse
xBool TBrowseSetNBottom( TBrowse *browse, int nBottom )
{
   if( !browse )
      return F;

   browse->nBottom = nBottom;
   tbrowseChanged( browse );

   return T;
}

// Set the left column of the browse
xBool TBrowseSetNLeft( TBrowse *browse, int nLeft )
{
   if( !browse )
      return F;

   browse->nLeft = nLeft;
   tbrowseChanged( browse );

   return T;
}

// Set the right column of the browse
xBool TBrowseSetNRight( TBrowse *browse, int nRight )
{
   if( !browse )
      return F;

   browse->nRight = nRight;
   tbrowseChanged( browse );

   return T;
}

// Set the top row of the browse
xBool TBrowseSetNTop( TBrowse *browse, int nTop )
{
   if( !browse )
      return F;

   browse->nTop = nTop;
   tbrowseChanged( browse );

   return T;
}

// Set the data row of the cursor, from 1
xBool TBrowseSetRowPos( TBrowse *browse, int rowPos )
{
   int rowCount;

   if( !browse )
      return F;

   rowCount = TBrowseGetRowCount( browse );
   rowPos = IIF( rowPos > rowCount, rowCount, rowPos );
   browse->rowPos = IIF( rowPos < 1, 1, rowPos );
   browse->stable = F;

   return T;
}

// Set the block that moves the data source; NULL: none
xBool TBrowseSetSkipBlock( TBrowse *browse, TBrowseSkipBlock block )
{
   if( !browse )
      return F;

   browse->skipBlock = block;

   return T;
}

// Set the flag of a stable browse; F makes the next stabilization draw the current cell again;
// the stabilization and the moves set it again (xBase: assignable)
xBool TBrowseSetStable( TBrowse *browse, xBool stable )
{
   if( !browse )
      return F;

   browse->stable = stable;

   return T;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: stabilization and drawing
   --------------------------------------------------------------------------------------------- */

// Change the two colors, standard and selected, of the cells from rect[ 0 ], rect[ 1 ] to
// rect[ 2 ], rect[ 3 ] (top row, left column, bottom row, right column, from 1, in the data area,
// the columns off the screen too); the cells keep these colors until their row scrolls off the
// screen up or down, as xBase says; they are drawn again by the next stabilization; F with no
// browse
xBool TBrowseColorRect( TBrowse *browse, const int rect[ 4 ], const int colors[ 2 ] )
{
   if( !browse || !rect || !colors )
      return F;

   if( !browse->configured )
      tbrowseConfigure( browse );

   for( int row = IIF( rect[ 0 ] > 1, rect[ 0 ], 1 ); row <= rect[ 2 ] && row <= browse->rows; ++row )
   {
      for( int column = IIF( rect[ 1 ] > 1, rect[ 1 ], 1 ); column <= rect[ 3 ] && column <= browse->layout; ++column )
      {
         TBrowseCell *cell = tbrowseCell( browse, row, column );

         cell->standard = colors[ 0 ];
         cell->selected = colors[ 1 ];
         cell->rect = T;
      }

      browse->rowShown[ row - 1 ] = F;
   }

   browse->stable = F;

   return T;
}

// The width of column, from 1, on the screen; 0 with no browse or a column out of range
int TBrowseColWidth( TBrowse *browse, int column )
{
   if( !browse )
      return 0;

   if( !browse->configured )
      tbrowseConfigure( browse );

   return IIF( column >= 1 && column <= browse->layout, browse->colWidth[ column - 1 ], 0 );
}

// Compute the layout again now; needed after a change of a column that is already in the browse
// (TBColumnSet...); every row is read and drawn again; F with no browse
xBool TBrowseConfigure( TBrowse *browse )
{
   if( !browse )
      return F;

   tbrowseConfigure( browse );

   return T;
}

// Draw the current cell without the highlight; F with no browse or no cell on the screen
xBool TBrowseDeHilite( TBrowse *browse )
{
   if( !browse || !tbrowseOnCell( browse ) )
      return F;

   tbrowseDrawCell( browse, browse->rowPos, browse->colPos, F );
   browse->litRow = 0;

   return T;
}

// Stabilize the browse to the end: everything is on the screen; F with no browse
xBool TBrowseForceStable( TBrowse *browse )
{
   if( !browse )
      return F;

   while( !TBrowseStabilize( browse ) )
      ;

   return T;
}

// Draw the current cell highlighted and put the cursor on it; F with no browse or no cell on the
// screen
xBool TBrowseHilite( TBrowse *browse )
{
   if( !browse || !tbrowseOnCell( browse ) )
      return F;

   tbrowseDrawCell( browse, browse->rowPos, browse->colPos, T );
   SetPos( browse->dataTop + browse->rowPos - 1, browse->colX[ browse->colPos - 1 ] + browse->cellPos[ browse->colPos - 1 ] );
   browse->litRow = browse->rowPos;
   browse->litCol = browse->colPos;

   return T;
}

// Draw everything again by the next stabilization, without reading the data again; F with no
// browse
xBool TBrowseInvalidate( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->framesShown = F;
   browse->stable = F;

   return T;
}

// Read and draw every row again by the next stabilization; F with no browse
xBool TBrowseRefreshAll( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->reread = T;
   browse->stable = F;

   return T;
}

// Read and draw the current row again by the next stabilization; F with no browse
xBool TBrowseRefreshCurrent( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->configured && browse->rowPos >= 1 && browse->rowPos <= browse->rows )
      browse->rowRead[ browse->rowPos - 1 ] = F;

   browse->stable = F;

   return T;
}

// Release the display held by TBrowseStabilize(), also when a block of the data source fails
static void tbrowseDispEnd( xBool *held )
{
   ( void )held;

   DispEnd();
}

// Do one step of the stabilization: compute the layout if needed, carry out the moves, draw the
// frames, then read and draw one row; T when the browse is stable, with the current cell
// highlighted if autoLite is T and the screen cursor on it; F while there is still work, or with
// no browse
xBool TBrowseStabilize( TBrowse *browse )
{
   if( !browse )
      return F;

   if( !browse->configured )
      tbrowseConfigure( browse );

   DispBegin();
   xBool held __attribute__( ( cleanup( tbrowseDispEnd ) ) ) = T;

   tbrowseArrange( browse );
   if( browse->litRow > 0 && ( !browse->stable || browse->litRow != browse->rowPos || browse->litCol != browse->colPos ) )
   {
      browse->rowShown[ browse->litRow - 1 ] = F;
      browse->litRow = 0;
   }

   if( browse->jumpTo != 0 )
   {
      browse->hitTop = F;
      browse->hitBottom = F;
      browse->rowPos = IIF( browse->jumpTo < 0, 1, browse->rowCount );
      browse->bufPos = browse->rowPos;
      browse->jumpTo = 0;
      browse->rowMove = 0;
      browse->rowPaging = F;
      browse->reread = T;
   }
   else if( browse->rowMove != 0 )
      tbrowseMoveRows( browse );

   if( browse->reread )
      tbrowseRefill( browse );

   if( !browse->framesShown )
      tbrowseDrawFrames( browse );

   for( int row = 1; row <= browse->rowCount; ++row )
   {
      if( !browse->rowRead[ row - 1 ] || !browse->rowShown[ row - 1 ] )
      {
         if( !browse->rowRead[ row - 1 ] )
            tbrowseReadRow( browse, row );

         tbrowseDrawRow( browse, row );
         browse->stable = F;

         return F;
      }
   }

   browse->rowPos = IIF( browse->rowPos > browse->dataRows, browse->dataRows, browse->rowPos );
   browse->rowPos = IIF( browse->rowPos < 1, 1, browse->rowPos );
   tbrowseSync( browse );
   if( browse->autoLite && browse->litRow == 0 )
      TBrowseHilite( browse );
   else if( !browse->autoLite && tbrowseOnCell( browse ) )
      SetPos( browse->dataTop + browse->rowPos - 1, browse->colX[ browse->colPos - 1 ] + browse->cellPos[ browse->colPos - 1 ] );

   browse->stable = T;

   return T;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: cursor movement, the next stabilization carries it out
   --------------------------------------------------------------------------------------------- */

// Move the cursor down one row; F with no browse
xBool TBrowseDown( TBrowse *browse )
{
   if( !browse )
      return F;

   ++browse->rowMove;
   tbrowseMoved( browse );

   return T;
}

// Move the cursor to the rightmost visible column; when every column is frozen, rightVisible is 0
// and the cursor goes to the last column; F with no browse
xBool TBrowseEnd( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->colCount > 0 && browse->freeze >= browse->colCount )
      browse->colPos = browse->colCount;
   else
      browse->colPos = browse->rightVisible;
   tbrowseMoved( browse );

   return T;
}

// Move the data source to its last row with goBottomBlock at once, as xBase does; the next
// stabilization fills the screen from the bottom; F with no browse
xBool TBrowseGoBottom( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->goBottomBlock )
      browse->goBottomBlock( browse );

   browse->jumpTo = 1;
   tbrowseMoved( browse );

   return T;
}

// Move the data source to its first row with goTopBlock at once, as xBase does; the next
// stabilization fills the screen from the top; F with no browse
xBool TBrowseGoTop( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->goTopBlock )
      browse->goTopBlock( browse );

   browse->jumpTo = -1;
   tbrowseMoved( browse );

   return T;
}

// Move the cursor to the leftmost visible column; F with no browse
xBool TBrowseHome( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->colPos = browse->leftVisible;
   tbrowseMoved( browse );

   return T;
}

// Move the cursor left one column; F with no browse
xBool TBrowseLeft( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->colPos > 1 )
      --browse->colPos;

   tbrowseMoved( browse );

   return T;
}

// Move the data source down one screen of rows; F with no browse
xBool TBrowsePageDown( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->rowMove += browse->rowCount;
   browse->rowPaging = T;
   tbrowseMoved( browse );

   return T;
}

// Move the data source up one screen of rows; F with no browse
xBool TBrowsePageUp( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->rowMove -= browse->rowCount;
   browse->rowPaging = T;
   tbrowseMoved( browse );

   return T;
}

// Move the cursor to the last column, scrolling the columns; F with no browse
xBool TBrowsePanEnd( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->colPos = browse->colCount;
   browse->leftVisible = browse->colCount;
   tbrowseMoved( browse );

   return T;
}

// Move the cursor to the first column, scrolling the columns; F with no browse
xBool TBrowsePanHome( TBrowse *browse )
{
   if( !browse )
      return F;

   browse->colPos = 1;
   browse->leftVisible = 1;
   tbrowseMoved( browse );

   return T;
}

// Scroll the unfrozen columns one to the right, so the view moves left; the cursor stays on the
// screen; F with no browse
xBool TBrowsePanLeft( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->leftVisible > browse->freeze + 1 )
   {
      --browse->leftVisible;
      browse->panning = -1;
   }

   tbrowseMoved( browse );

   return T;
}

// Scroll the unfrozen columns one to the left, so the view moves right; the cursor stays on the
// screen; F with no browse
xBool TBrowsePanRight( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->rightVisible < browse->colCount )
   {
      ++browse->leftVisible;
      browse->panning = 1;
   }

   tbrowseMoved( browse );

   return T;
}

// Move the cursor right one column; F with no browse
xBool TBrowseRight( TBrowse *browse )
{
   if( !browse )
      return F;

   if( browse->colPos < browse->colCount )
      ++browse->colPos;

   tbrowseMoved( browse );

   return T;
}

// Move the cursor up one row; F with no browse
xBool TBrowseUp( TBrowse *browse )
{
   if( !browse )
      return F;

   --browse->rowMove;
   tbrowseMoved( browse );

   return T;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: keys and mouse
   --------------------------------------------------------------------------------------------- */

// Evaluate the block of key in the dictionary of TBrowseSetKey(), or the block of key 0 for the
// keys that are not there; TBR_EXIT, TBR_CONTINUE, or TBR_EXCEPTION when no block takes the key
// or with no browse
int TBrowseApplyKey( TBrowse *browse, int key )
{
   int index;

   if( !browse )
      return TBR_EXCEPTION;

   index = tbrowseKeyIndex( browse, key );
   if( index < 0 )
      index = tbrowseKeyIndex( browse, 0 );

   if( index < 0 )
      return TBR_EXCEPTION;

   return browse->keys[ index ].block( browse, key );
}

// Where the screen position row, col is in the browse, HTCELL, HTHEADING...; HTNOWHERE outside the
// browse, before the first stabilization, or with no browse
int TBrowseHitTest( TBrowse *browse, int row, int col )
{
   if( browse )
   {
      browse->mColSet = F;
      browse->mRowSet = F;
   }

   if( !browse || !browse->configured || row < browse->nTop || row > browse->nBottom || col < browse->nLeft || col > browse->nRight )
      return HTNOWHERE;

   if( row < browse->areaTop )
      return IIF( col < browse->areaLeft, HTTOPLEFT, IIF( col > browse->areaRight, HTTOPRIGHT, HTTOP ) );

   if( row > browse->areaBottom )
      return IIF( col < browse->areaLeft, HTBOTTOMLEFT, IIF( col > browse->areaRight, HTBOTTOMRIGHT, HTBOTTOM ) );

   if( col < browse->areaLeft )
      return HTLEFT;

   if( col > browse->areaRight )
      return HTRIGHT;

   if( row < browse->areaTop + browse->headRows )
      return HTHEADING;

   if( row < browse->dataTop )
      return HTHEADSEP;

   if( row >= browse->dataTop + browse->rowCount + browse->footSepRows )
      return HTFOOTING;

   if( row >= browse->dataTop + browse->rowCount )
      return HTFOOTSEP;

   for( int i = 1; i <= browse->layout; ++i )
   {
      if( browse->colX[ i - 1 ] >= 0 && col >= browse->colX[ i - 1 ] && col < browse->colX[ i - 1 ] + browse->colWidth[ i - 1 ] )
         return HTCELL;

      if( browse->sepX[ i - 1 ] >= 0 && col >= browse->sepX[ i - 1 ] && col < browse->sepX[ i - 1 ] + tbrowseSepWidth( browse, i ) )
         return HTCOLSEP;
   }

   return HTNOWHERE;
}

// Set the block of key in the dictionary of TBrowseApplyKey(); key 0 takes the keys that are not
// in the dictionary; a NULL block removes the key; gives the previous block when it replaces or
// removes one, otherwise the current one, as xBase does (the new block, NULL: none); NULL with no
// browse
TBrowseKeyBlock TBrowseSetKey( TBrowse *browse, int key, TBrowseKeyBlock block )
{
   TBrowseKeyBlock old;
   int             index;

   if( !browse )
      return NULL;

   index = tbrowseKeyIndex( browse, key );
   old = IIF( index >= 0, browse->keys[ index ].block, NULL );

   if( !block )
   {
      if( index >= 0 )
      {
         --browse->keyCount;
         memmove( &browse->keys[ index ], &browse->keys[ index + 1 ], ( size_t )( browse->keyCount - index ) * sizeof( TBrowseKey ) );
      }
   }
   else if( index >= 0 )
      browse->keys[ index ].block = block;
   else
   {
      browse->keys = xrealloc( browse->keys, ( size_t )( browse->keyCount + 1 ) * sizeof( TBrowseKey ) );
      browse->keys[ browse->keyCount ].key = key;
      browse->keys[ browse->keyCount++ ].block = block;
      old = block;
   }

   return old;
}

/* ---------------------------------------------------------------------------------------------
   TBrowse: styles
   --------------------------------------------------------------------------------------------- */

// Set a style of the browse, from 1 to 4096, to setting T or F, or only read it with setting NIL;
// gives the setting of the style; a new style is F; F with no browse or a style out of range;
// the styles only describe the browse, the browse does not use them (TBR_APPEND...:
// tbrowse.ch)
xBool TBrowseSetStyle( TBrowse *browse, int style, int setting )
{
   if( !browse || style < 1 || style > 4096 )
      return F;

   if( style > browse->styleCount && setting == NIL )
      return F;

   if( style > browse->styleCount )
   {
      browse->styles = xrealloc( browse->styles, ( size_t )style * sizeof( xBool ) );

      for( int i = browse->styleCount; i < style; ++i )
         browse->styles[ i ] = F;

      browse->styleCount = style;
   }

   if( setting != NIL )
      browse->styles[ style - 1 ] = IIF( setting, T, F );

   return browse->styles[ style - 1 ];
}

enum
{
   TBROWSE_HANDLE = 1,
   TBROWSE_CARGO
};

typedef struct
{
   TBrowse *browse;
   ITEM columns;
   ITEM goTopBlock;
   ITEM goBottomBlock;
   ITEM skipBlock;
   ITEM keys;
   const ITEM *self;
} TBrowseObject;


static void tbrowseRelease( void *cargo )
{
   TBrowseObject *object = ( TBrowseObject * )cargo;
   int position;

   for( position = TBrowseGetColCount( object->browse ); position > 0; --position )
      tbColumnGiveBack( TBrowseDelColumn( object->browse, position ) );

   TBrowseFree( object->browse );
   object->browse = NULL;
   ItemClear( &object->columns );
   ItemClear( &object->goTopBlock );
   ItemClear( &object->goBottomBlock );
   ItemClear( &object->skipBlock );
   ItemClear( &object->keys );
}

static void tbrowseMark( void *cargo )
{
   TBrowseObject *object = ( TBrowseObject * )cargo;

   gcMarkItem( &object->columns );
   gcMarkItem( &object->goTopBlock );
   gcMarkItem( &object->goBottomBlock );
   gcMarkItem( &object->skipBlock );
   gcMarkItem( &object->keys );
}

static const GC_FUNCS tbrowseGC = { tbrowseRelease, tbrowseMark };

static TBrowseObject *tbrowseSelf( CALL_CTX *ctx )
{
   TBrowseObject *object = ( TBrowseObject * )ItemGetPtrGC( ArrayGetItemPtr( ctx->self, TBROWSE_HANDLE ), &tbrowseGC );

   if( object == NULL || object->browse == NULL )
   {
      errorRaiseNamed( ctx->result, 3000, "TBROWSE" );
      return NULL;
   }

   return object;
}

static void tbrowseGoTopBlock( TBrowse *browse )
{
   controlEval( &( ( TBrowseObject * )TBrowseGetCargo( browse ) )->goTopBlock );
}

static void tbrowseGoBottomBlock( TBrowse *browse )
{
   controlEval( &( ( TBrowseObject * )TBrowseGetCargo( browse ) )->goBottomBlock );
}

static int tbrowseSkipBlock( TBrowse *browse, int rows )
{
   TBrowseObject *object = ( TBrowseObject * )TBrowseGetCargo( browse );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM count = { IT_INTEGER, { .integer = rows } };
   ARG args[1] = { { &count, 0 } };

   controlEvalInto( &object->skipBlock, &result, 1, args );

   return IIF( IS_NUMERIC( &result ), ItemGetNI( &result ), 0 );
}

static size_t tbrowseKeyPosition( const TBrowseObject *object, int key )
{
   size_t count = ( size_t )ArrayLen( &object->keys );
   size_t i;

   for( i = 1; i <= count; ++i )
   {
      if( ItemGetNI( ArrayGetItemPtr( ArrayGetItemPtr( &object->keys, i ), 1 ) ) == key )
         return i;
   }

   return 0;
}

static int tbrowseKeyBlock( TBrowse *browse, int key )
{
   TBrowseObject *object = ( TBrowseObject * )TBrowseGetCargo( browse );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM number = { IT_INTEGER, { .integer = key } };
   ARG args[2] = { { object->self, 0 }, { &number, 0 } };
   size_t position = tbrowseKeyPosition( object, key );

   if( position == 0 )
      position = tbrowseKeyPosition( object, 0 );

   if( position == 0 || object->self == NULL )
      return TBR_EXCEPTION;

   controlEvalInto( ArrayGetItemPtr( ArrayGetItemPtr( &object->keys, position ), 2 ), &result, 2, args );

   return IIF( IS_NUMERIC( &result ), ItemGetNI( &result ), TBR_CONTINUE );
}

static int tbrowseSourceBlock( CALL_CTX *ctx, ITEM *block )
{
   if( pcount( ctx ) > 0 )
   {
      if( !ARG_ISBLOCK( ctx, 1 ) && !ARG_ISNIL( ctx, 1 ) )
         return 0;

      ItemCopy( block, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, block );

   return 1;
}

static void tbrowseNumber( CALL_CTX *ctx, xBool ( *set )( TBrowse *, int ), int ( *get )( const TBrowse * ), const char *name )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 && set != NULL )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), name );
      set( object->browse, parni( ctx, 1 ) );
   }

   retni( ctx, get( object->browse ) );
}

static void tbrowseLogical( CALL_CTX *ctx, xBool ( *set )( TBrowse *, xBool ), xBool ( *get )( const TBrowse * ), const char *name )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 && set != NULL )
   {
      ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), name );
      set( object->browse, IIF( parl( ctx, 1 ), T, F ) );
   }

   retl( ctx, get( object->browse ) );
}

static void tbrowseTextVar( CALL_CTX *ctx, xBool ( *set )( TBrowse *, const char * ), const char *( *get )( const TBrowse * ), const char *name )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && set( object->browse, parc( ctx, 1 ) ), name );
   }

   retc( ctx, get( object->browse ) );
}

static void tbrowseAction( CALL_CTX *ctx, xBool ( *action )( TBrowse * ), int screen, const char *name )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   if( screen )
   {
      GTCHECK( ctx, name );
   }

   action( object->browse );
   ItemCopy( ctx->result, ctx->self );
}


FUNC_STATIC( TBROWSE_AUTOLITE )
{
   tbrowseLogical( ctx, TBrowseSetAutoLite, TBrowseGetAutoLite, "TBROWSE:AUTOLITE" );
}

FUNC_STATIC( TBROWSE_BORDER )
{
   tbrowseTextVar( ctx, TBrowseSetBorder, TBrowseGetBorder, "TBROWSE:BORDER" );
}

FUNC_STATIC( TBROWSE_COLCOUNT )
{
   tbrowseNumber( ctx, NULL, TBrowseGetColCount, "TBROWSE:COLCOUNT" );
}

FUNC_STATIC( TBROWSE_COLORSPEC )
{
   tbrowseTextVar( ctx, TBrowseSetColorSpec, TBrowseGetColorSpec, "TBROWSE:COLORSPEC" );
}

FUNC_STATIC( TBROWSE_COLPOS )
{
   tbrowseNumber( ctx, TBrowseSetColPos, TBrowseGetColPos, "TBROWSE:COLPOS" );
}

FUNC_STATIC( TBROWSE_COLSEP )
{
   tbrowseTextVar( ctx, TBrowseSetColSep, TBrowseGetColSep, "TBROWSE:COLSEP" );
}

FUNC_STATIC( TBROWSE_FOOTSEP )
{
   tbrowseTextVar( ctx, TBrowseSetFootSep, TBrowseGetFootSep, "TBROWSE:FOOTSEP" );
}

FUNC_STATIC( TBROWSE_FREEZE )
{
   tbrowseNumber( ctx, TBrowseSetFreeze, TBrowseGetFreeze, "TBROWSE:FREEZE" );
}

FUNC_STATIC( TBROWSE_GOBOTTOMBLOCK )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, tbrowseSourceBlock( ctx, &object->goBottomBlock ), "TBROWSE:GOBOTTOMBLOCK" );
   TBrowseSetGoBottomBlock( object->browse, IIF( IS_BLOCK( &object->goBottomBlock ), tbrowseGoBottomBlock, NULL ) );
}

FUNC_STATIC( TBROWSE_GOTOPBLOCK )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, tbrowseSourceBlock( ctx, &object->goTopBlock ), "TBROWSE:GOTOPBLOCK" );
   TBrowseSetGoTopBlock( object->browse, IIF( IS_BLOCK( &object->goTopBlock ), tbrowseGoTopBlock, NULL ) );
}

FUNC_STATIC( TBROWSE_HEADSEP )
{
   tbrowseTextVar( ctx, TBrowseSetHeadSep, TBrowseGetHeadSep, "TBROWSE:HEADSEP" );
}

FUNC_STATIC( TBROWSE_HITBOTTOM )
{
   tbrowseLogical( ctx, TBrowseSetHitBottom, TBrowseGetHitBottom, "TBROWSE:HITBOTTOM" );
}

FUNC_STATIC( TBROWSE_HITTOP )
{
   tbrowseLogical( ctx, TBrowseSetHitTop, TBrowseGetHitTop, "TBROWSE:HITTOP" );
}

FUNC_STATIC( TBROWSE_LEFTVISIBLE )
{
   tbrowseNumber( ctx, NULL, TBrowseGetLeftVisible, "TBROWSE:LEFTVISIBLE" );
}

FUNC_STATIC( TBROWSE_MCOLPOS )
{
   tbrowseNumber( ctx, TBrowseSetMColPos, TBrowseGetMColPos, "TBROWSE:MCOLPOS" );
}

FUNC_STATIC( TBROWSE_MESSAGE )
{
   tbrowseTextVar( ctx, TBrowseSetMessage, TBrowseGetMessage, "TBROWSE:MESSAGE" );
}

FUNC_STATIC( TBROWSE_MROWPOS )
{
   tbrowseNumber( ctx, TBrowseSetMRowPos, TBrowseGetMRowPos, "TBROWSE:MROWPOS" );
}

FUNC_STATIC( TBROWSE_NBOTTOM )
{
   tbrowseNumber( ctx, TBrowseSetNBottom, TBrowseGetNBottom, "TBROWSE:NBOTTOM" );
}

FUNC_STATIC( TBROWSE_NLEFT )
{
   tbrowseNumber( ctx, TBrowseSetNLeft, TBrowseGetNLeft, "TBROWSE:NLEFT" );
}

FUNC_STATIC( TBROWSE_NRIGHT )
{
   tbrowseNumber( ctx, TBrowseSetNRight, TBrowseGetNRight, "TBROWSE:NRIGHT" );
}

FUNC_STATIC( TBROWSE_NTOP )
{
   tbrowseNumber( ctx, TBrowseSetNTop, TBrowseGetNTop, "TBROWSE:NTOP" );
}

FUNC_STATIC( TBROWSE_RIGHTVISIBLE )
{
   tbrowseNumber( ctx, NULL, TBrowseGetRightVisible, "TBROWSE:RIGHTVISIBLE" );
}

FUNC_STATIC( TBROWSE_ROWCOUNT )
{
   tbrowseNumber( ctx, NULL, TBrowseGetRowCount, "TBROWSE:ROWCOUNT" );
}

FUNC_STATIC( TBROWSE_ROWPOS )
{
   tbrowseNumber( ctx, TBrowseSetRowPos, TBrowseGetRowPos, "TBROWSE:ROWPOS" );
}

FUNC_STATIC( TBROWSE_SKIPBLOCK )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, tbrowseSourceBlock( ctx, &object->skipBlock ), "TBROWSE:SKIPBLOCK" );
   TBrowseSetSkipBlock( object->browse, IIF( IS_BLOCK( &object->skipBlock ), tbrowseSkipBlock, NULL ) );
}

FUNC_STATIC( TBROWSE_STABLE )
{
   tbrowseLogical( ctx, TBrowseSetStable, TBrowseGetStable, "TBROWSE:STABLE" );
}


FUNC_STATIC( TBROWSE_DOWN )
{
   tbrowseAction( ctx, TBrowseDown, 0, "TBROWSE:DOWN" );
}

FUNC_STATIC( TBROWSE_END )
{
   tbrowseAction( ctx, TBrowseEnd, 0, "TBROWSE:END" );
}

FUNC_STATIC( TBROWSE_GOBOTTOM )
{
   tbrowseAction( ctx, TBrowseGoBottom, 0, "TBROWSE:GOBOTTOM" );
}

FUNC_STATIC( TBROWSE_GOTOP )
{
   tbrowseAction( ctx, TBrowseGoTop, 0, "TBROWSE:GOTOP" );
}

FUNC_STATIC( TBROWSE_HOME )
{
   tbrowseAction( ctx, TBrowseHome, 0, "TBROWSE:HOME" );
}

FUNC_STATIC( TBROWSE_LEFT )
{
   tbrowseAction( ctx, TBrowseLeft, 0, "TBROWSE:LEFT" );
}

FUNC_STATIC( TBROWSE_PAGEDOWN )
{
   tbrowseAction( ctx, TBrowsePageDown, 0, "TBROWSE:PAGEDOWN" );
}

FUNC_STATIC( TBROWSE_PAGEUP )
{
   tbrowseAction( ctx, TBrowsePageUp, 0, "TBROWSE:PAGEUP" );
}

FUNC_STATIC( TBROWSE_PANEND )
{
   tbrowseAction( ctx, TBrowsePanEnd, 0, "TBROWSE:PANEND" );
}

FUNC_STATIC( TBROWSE_PANHOME )
{
   tbrowseAction( ctx, TBrowsePanHome, 0, "TBROWSE:PANHOME" );
}

FUNC_STATIC( TBROWSE_PANLEFT )
{
   tbrowseAction( ctx, TBrowsePanLeft, 0, "TBROWSE:PANLEFT" );
}

FUNC_STATIC( TBROWSE_PANRIGHT )
{
   tbrowseAction( ctx, TBrowsePanRight, 0, "TBROWSE:PANRIGHT" );
}

FUNC_STATIC( TBROWSE_RIGHT )
{
   tbrowseAction( ctx, TBrowseRight, 0, "TBROWSE:RIGHT" );
}

FUNC_STATIC( TBROWSE_UP )
{
   tbrowseAction( ctx, TBrowseUp, 0, "TBROWSE:UP" );
}


FUNC_STATIC( TBROWSE_ADDCOLUMN )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   TBColumnObject *column;

   if( object == NULL )
      return;

   column = tbColumnObject( paritem( ctx, 1 ) );
   ARGCHECK( ctx, column != NULL && !column->owned, "TBROWSE:ADDCOLUMN" );
   if( TBrowseAddColumn( object->browse, column->column ) )
   {
      column->owned = 1;
      ArrayAdd( &object->columns, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TBROWSE_APPLYKEY )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   const ITEM *previous;
   int result;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBROWSE:APPLYKEY" );
   previous = object->self;
   object->self = ctx->self;
   result = TBrowseApplyKey( object->browse, parni( ctx, 1 ) );
   object->self = previous;
   retni( ctx, result );
}

FUNC_STATIC( TBROWSE_COLORRECT )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   const ITEM *rectangle = paritem( ctx, 1 );
   const ITEM *pair = paritem( ctx, 2 );
   int rect[4];
   int colors[2];
   int i;

   if( object == NULL )
      return;

   ARGCHECK( ctx, rectangle != NULL && IS_ARRAY( rectangle ) && ArrayLen( rectangle ) >= 4 && pair != NULL && IS_ARRAY( pair ) && ArrayLen( pair ) >= 2, "TBROWSE:COLORRECT" );
   for( i = 0; i < 4; ++i )
      rect[i] = ItemGetNI( ArrayGetItemPtr( rectangle, ( size_t )i + 1 ) );

   for( i = 0; i < 2; ++i )
      colors[i] = ItemGetNI( ArrayGetItemPtr( pair, ( size_t )i + 1 ) );

   TBrowseColorRect( object->browse, rect, colors );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TBROWSE_COLWIDTH )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBROWSE:COLWIDTH" );
   GTCHECK( ctx, "TBROWSE:COLWIDTH" );
   retni( ctx, TBrowseColWidth( object->browse, parni( ctx, 1 ) ) );
}

FUNC_STATIC( TBROWSE_CONFIGURE )
{
   tbrowseAction( ctx, TBrowseConfigure, 0, "TBROWSE:CONFIGURE" );
}

FUNC_STATIC( TBROWSE_DEHILITE )
{
   tbrowseAction( ctx, TBrowseDeHilite, 1, "TBROWSE:DEHILITE" );
}

FUNC_STATIC( TBROWSE_DELCOLUMN )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   TBColumn *column;
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBROWSE:DELCOLUMN" );
   position = parni( ctx, 1 );
   ret( ctx );
   column = TBrowseDelColumn( object->browse, position );
   if( column != NULL )
   {
      tbColumnGiveBack( column );
      ArrayGet( &object->columns, ( size_t )position, ctx->result );
      ArrayDel( &object->columns, ( size_t )position );
      ArraySize( &object->columns, ( size_t )TBrowseGetColCount( object->browse ) );
   }
}

FUNC_STATIC( TBROWSE_FORCESTABLE )
{
   tbrowseAction( ctx, TBrowseForceStable, 1, "TBROWSE:FORCESTABLE" );
}

FUNC_STATIC( TBROWSE_GETCOLUMN )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBROWSE:GETCOLUMN" );
   ret( ctx );
   if( parni( ctx, 1 ) >= 1 )
      ArrayGet( &object->columns, ( size_t )parni( ctx, 1 ), ctx->result );
}

FUNC_STATIC( TBROWSE_HILITE )
{
   tbrowseAction( ctx, TBrowseHilite, 1, "TBROWSE:HILITE" );
}

FUNC_STATIC( TBROWSE_HITTEST )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "TBROWSE:HITTEST" );
   retni( ctx, TBrowseHitTest( object->browse, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( TBROWSE_INSCOLUMN )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   TBColumnObject *column;
   int position;

   if( object == NULL )
      return;

   column = tbColumnObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && column != NULL && !column->owned, "TBROWSE:INSCOLUMN" );
   position = parni( ctx, 1 );
   if( TBrowseInsColumn( object->browse, position, column->column ) != NULL )
   {
      column->owned = 1;
      ArraySize( &object->columns, ( size_t )TBrowseGetColCount( object->browse ) );
      ArrayIns( &object->columns, ( size_t )position );
      ArraySet( &object->columns, ( size_t )position, paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, paritem( ctx, 2 ) );
}

FUNC_STATIC( TBROWSE_INVALIDATE )
{
   tbrowseAction( ctx, TBrowseInvalidate, 0, "TBROWSE:INVALIDATE" );
}

FUNC_STATIC( TBROWSE_REFRESHALL )
{
   tbrowseAction( ctx, TBrowseRefreshAll, 0, "TBROWSE:REFRESHALL" );
}

FUNC_STATIC( TBROWSE_REFRESHCURRENT )
{
   tbrowseAction( ctx, TBrowseRefreshCurrent, 0, "TBROWSE:REFRESHCURRENT" );
}

FUNC_STATIC( TBROWSE_SETCOLUMN )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   TBColumnObject *column;
   int position;

   if( object == NULL )
      return;

   column = tbColumnObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && column != NULL, "TBROWSE:SETCOLUMN" );
   position = parni( ctx, 1 );
   ret( ctx );
   if( TBrowseGetColumn( object->browse, position ) == NULL )
      return;

   ArrayGet( &object->columns, ( size_t )position, ctx->result );
   if( TBrowseGetColumn( object->browse, position ) != column->column )
   {
      ARGCHECK( ctx, !column->owned, "TBROWSE:SETCOLUMN" );
      tbColumnGiveBack( TBrowseSetColumn( object->browse, position, column->column ) );
      column->owned = 1;
      ArraySet( &object->columns, ( size_t )position, paritem( ctx, 2 ) );
   }
}

FUNC_STATIC( TBROWSE_SETKEY )
{
   TBrowseObject *object = tbrowseSelf( ctx );
   ITEM pair __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t position;
   int key;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBROWSE:SETKEY" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISBLOCK( ctx, 2 ), "TBROWSE:SETKEY" );
   key = parni( ctx, 1 );
   position = tbrowseKeyPosition( object, key );
   ret( ctx );
   if( position > 0 )
      ArrayGet( ArrayGetItemPtr( &object->keys, position ), 2, ctx->result );

   if( pcount( ctx ) < 2 )
      return;

   if( position > 0 )
   {
      ArrayDel( &object->keys, position );
      ArraySize( &object->keys, ( size_t )ArrayLen( &object->keys ) - 1 );
   }

   if( ARG_ISBLOCK( ctx, 2 ) )
   {
      ArrayNew( &pair, 2 );
      ArraySetNI( &pair, 1, key );
      ArraySet( &pair, 2, paritem( ctx, 2 ) );
      ArrayAdd( &object->keys, &pair );
   }

   TBrowseSetKey( object->browse, key, IIF( ARG_ISBLOCK( ctx, 2 ), tbrowseKeyBlock, NULL ) );
}

FUNC_STATIC( TBROWSE_SETSTYLE )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBROWSE:SETSTYLE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "TBROWSE:SETSTYLE" );
   TBrowseSetStyle( object->browse, parni( ctx, 1 ), IIF( ARG_ISLOG( ctx, 2 ), parl( ctx, 2 ), NIL ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TBROWSE_STABILIZE )
{
   TBrowseObject *object = tbrowseSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "TBROWSE:STABILIZE" );
   retl( ctx, TBrowseStabilize( object->browse ) );
}


enum
{
   TBROWSE_METHOD,
   TBROWSE_READONLY,
   TBROWSE_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} tbrowseMessages[] = {
   { "AUTOLITE",       FUNCNAME( TBROWSE_AUTOLITE ),         TBROWSE_ASSIGNABLE },
   { "BORDER",         FUNCNAME( TBROWSE_BORDER ),           TBROWSE_ASSIGNABLE },
   { "COLCOUNT",       FUNCNAME( TBROWSE_COLCOUNT ),         TBROWSE_READONLY },
   { "COLORSPEC",      FUNCNAME( TBROWSE_COLORSPEC ),        TBROWSE_ASSIGNABLE },
   { "COLPOS",         FUNCNAME( TBROWSE_COLPOS ),           TBROWSE_ASSIGNABLE },
   { "COLSEP",         FUNCNAME( TBROWSE_COLSEP ),           TBROWSE_ASSIGNABLE },
   { "FOOTSEP",        FUNCNAME( TBROWSE_FOOTSEP ),          TBROWSE_ASSIGNABLE },
   { "FREEZE",         FUNCNAME( TBROWSE_FREEZE ),           TBROWSE_ASSIGNABLE },
   { "GOBOTTOMBLOCK",  FUNCNAME( TBROWSE_GOBOTTOMBLOCK ),    TBROWSE_ASSIGNABLE },
   { "GOTOPBLOCK",     FUNCNAME( TBROWSE_GOTOPBLOCK ),       TBROWSE_ASSIGNABLE },
   { "HEADSEP",        FUNCNAME( TBROWSE_HEADSEP ),          TBROWSE_ASSIGNABLE },
   { "HITBOTTOM",      FUNCNAME( TBROWSE_HITBOTTOM ),        TBROWSE_ASSIGNABLE },
   { "HITTOP",         FUNCNAME( TBROWSE_HITTOP ),           TBROWSE_ASSIGNABLE },
   { "LEFTVISIBLE",    FUNCNAME( TBROWSE_LEFTVISIBLE ),      TBROWSE_READONLY },
   { "MCOLPOS",        FUNCNAME( TBROWSE_MCOLPOS ),          TBROWSE_ASSIGNABLE },
   { "MESSAGE",        FUNCNAME( TBROWSE_MESSAGE ),          TBROWSE_ASSIGNABLE },
   { "MROWPOS",        FUNCNAME( TBROWSE_MROWPOS ),          TBROWSE_ASSIGNABLE },
   { "NBOTTOM",        FUNCNAME( TBROWSE_NBOTTOM ),          TBROWSE_ASSIGNABLE },
   { "NLEFT",          FUNCNAME( TBROWSE_NLEFT ),            TBROWSE_ASSIGNABLE },
   { "NRIGHT",         FUNCNAME( TBROWSE_NRIGHT ),           TBROWSE_ASSIGNABLE },
   { "NTOP",           FUNCNAME( TBROWSE_NTOP ),             TBROWSE_ASSIGNABLE },
   { "RIGHTVISIBLE",   FUNCNAME( TBROWSE_RIGHTVISIBLE ),     TBROWSE_READONLY },
   { "ROWCOUNT",       FUNCNAME( TBROWSE_ROWCOUNT ),         TBROWSE_READONLY },
   { "ROWPOS",         FUNCNAME( TBROWSE_ROWPOS ),           TBROWSE_ASSIGNABLE },
   { "SKIPBLOCK",      FUNCNAME( TBROWSE_SKIPBLOCK ),        TBROWSE_ASSIGNABLE },
   { "STABLE",         FUNCNAME( TBROWSE_STABLE ),           TBROWSE_ASSIGNABLE },
   { "DOWN",           FUNCNAME( TBROWSE_DOWN ),             TBROWSE_METHOD },
   { "END",            FUNCNAME( TBROWSE_END ),              TBROWSE_METHOD },
   { "GOBOTTOM",       FUNCNAME( TBROWSE_GOBOTTOM ),         TBROWSE_METHOD },
   { "GOTOP",          FUNCNAME( TBROWSE_GOTOP ),            TBROWSE_METHOD },
   { "HOME",           FUNCNAME( TBROWSE_HOME ),             TBROWSE_METHOD },
   { "LEFT",           FUNCNAME( TBROWSE_LEFT ),             TBROWSE_METHOD },
   { "PAGEDOWN",       FUNCNAME( TBROWSE_PAGEDOWN ),         TBROWSE_METHOD },
   { "PAGEUP",         FUNCNAME( TBROWSE_PAGEUP ),           TBROWSE_METHOD },
   { "PANEND",         FUNCNAME( TBROWSE_PANEND ),           TBROWSE_METHOD },
   { "PANHOME",        FUNCNAME( TBROWSE_PANHOME ),          TBROWSE_METHOD },
   { "PANLEFT",        FUNCNAME( TBROWSE_PANLEFT ),          TBROWSE_METHOD },
   { "PANRIGHT",       FUNCNAME( TBROWSE_PANRIGHT ),         TBROWSE_METHOD },
   { "RIGHT",          FUNCNAME( TBROWSE_RIGHT ),            TBROWSE_METHOD },
   { "UP",             FUNCNAME( TBROWSE_UP ),               TBROWSE_METHOD },
   { "ADDCOLUMN",      FUNCNAME( TBROWSE_ADDCOLUMN ),        TBROWSE_METHOD },
   { "APPLYKEY",       FUNCNAME( TBROWSE_APPLYKEY ),         TBROWSE_METHOD },
   { "COLORRECT",      FUNCNAME( TBROWSE_COLORRECT ),        TBROWSE_METHOD },
   { "COLWIDTH",       FUNCNAME( TBROWSE_COLWIDTH ),         TBROWSE_METHOD },
   { "CONFIGURE",      FUNCNAME( TBROWSE_CONFIGURE ),        TBROWSE_METHOD },
   { "DEHILITE",       FUNCNAME( TBROWSE_DEHILITE ),         TBROWSE_METHOD },
   { "DELCOLUMN",      FUNCNAME( TBROWSE_DELCOLUMN ),        TBROWSE_METHOD },
   { "FORCESTABLE",    FUNCNAME( TBROWSE_FORCESTABLE ),      TBROWSE_METHOD },
   { "GETCOLUMN",      FUNCNAME( TBROWSE_GETCOLUMN ),        TBROWSE_METHOD },
   { "HILITE",         FUNCNAME( TBROWSE_HILITE ),           TBROWSE_METHOD },
   { "HITTEST",        FUNCNAME( TBROWSE_HITTEST ),          TBROWSE_METHOD },
   { "INSCOLUMN",      FUNCNAME( TBROWSE_INSCOLUMN ),        TBROWSE_METHOD },
   { "INVALIDATE",     FUNCNAME( TBROWSE_INVALIDATE ),       TBROWSE_METHOD },
   { "REFRESHALL",     FUNCNAME( TBROWSE_REFRESHALL ),       TBROWSE_METHOD },
   { "REFRESHCURRENT", FUNCNAME( TBROWSE_REFRESHCURRENT ),   TBROWSE_METHOD },
   { "SETCOLUMN",      FUNCNAME( TBROWSE_SETCOLUMN ),        TBROWSE_METHOD },
   { "SETKEY",         FUNCNAME( TBROWSE_SETKEY ),           TBROWSE_METHOD },
   { "SETSTYLE",       FUNCNAME( TBROWSE_SETSTYLE ),         TBROWSE_METHOD },
   { "STABILIZE",      FUNCNAME( TBROWSE_STABILIZE ),        TBROWSE_METHOD }
};

static CLASS_HANDLE tbrowseClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( tbrowseMessages ) / sizeof( tbrowseMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( TBROWSE_CARGO, "TBROWSE" );
      clsAddData( handle, "CARGO", TBROWSE_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( tbrowseMessages[i].kind == TBROWSE_METHOD )
            clsAdd( handle, tbrowseMessages[i].name, tbrowseMessages[i].function );
         else
            clsAddAccess( handle, tbrowseMessages[i].name, tbrowseMessages[i].function );

         if( tbrowseMessages[i].kind == TBROWSE_ASSIGNABLE )
            clsAddAssign( handle, tbrowseMessages[i].name, tbrowseMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( TBROWSENEW )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = tbrowseClass();
   TBrowseObject *object;
   TBrowse *browse;
   int rect[4];
   int i;

   ret( ctx );
   if( handle == 0 )
      return;

   for( i = 0; i < 4; ++i )
   {
      ARGCHECK_OPT( ctx, i + 1, ARG_ISNIL( ctx, i + 1 ) || ARG_ISNUM( ctx, i + 1 ), "TBROWSENEW" );
      rect[i] = IIF( ARG_ISNUM( ctx, i + 1 ), parni( ctx, i + 1 ), NIL );
   }

   GTCHECK( ctx, "TBROWSENEW" );

   browse = TBrowseNew( rect[0], rect[1], rect[2], rect[3], NULL );
   if( browse == NULL )
      return;

   object = ( TBrowseObject * )gcAllocate( sizeof( TBrowseObject ), &tbrowseGC );
   object->browse = browse;
   TBrowseSetCargo( browse, object );
   ItemPutPtrGC( &pointer, object );
   ArrayNew( &object->columns, 0 );
   ArrayNew( &object->keys, 0 );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "TBROWSENEW" );
      return;
   }

   ArraySet( ctx->result, TBROWSE_HANDLE, &pointer );
}
