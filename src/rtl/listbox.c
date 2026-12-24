/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: listbox.c
 *
 */

#include "controls.h"

#define LISTBOX_COLOR          "W/N,W+/N,W+/N,N/W,W/N,W/N,W+/N"
#define LISTBOX_COLOR_DROPDOWN "W/N,W+/N,W+/N,N/W,W/N,W/N,W+/N,W/N"
#define LISTBOX_DROPSTYLE      "▼"

static const int listboxParts[ 8 ] = { 5, 5, 5, 2, 3, 1, 4, 1 };

/* ---------------------------------------------------------------------------------------------
   ListBox: helpers
   --------------------------------------------------------------------------------------------- */

// T when the list box has a box: coldBox or hotBox is not ""
static xBool listboxHasBox( const ListBox *listBox )
{
   return *listBox->coldBox || *listBox->hotBox;
}

// The rows that show items: the list box without its box and without the row of a drop-down list
static int listboxVisibleRows( const ListBox *listBox )
{
   int rows = listBox->bottom - listBox->top + 1 - IIF( listboxHasBox( listBox ), 2, 0 ) - IIF( listBox->dropDown, 1, 0 );

   return IIF( rows < 1, 1, rows );
}

// typeOut, and the total and current of the scroll bar from itemCount and topItem, as xBase does
static void listboxSync( ListBox *listBox )
{
   int size = listboxVisibleRows( listBox );
   int length;

   listBox->typeOut = listBox->itemCount == 0;
   if( !listBox->vScroll )
      return;

   length = listBox->vScroll->barLength;
   listBox->vScroll->total = listBox->itemCount - size + 1;
   if( listBox->itemCount <= size )
      listBox->vScroll->current = 1;
   else
      listBox->vScroll->current = ( int )round( ( ( double )( listBox->itemCount - length ) * listBox->topItem + length - size ) / ( listBox->itemCount - size ) );
}

// T when the text of an item matches text: the same characters at its start, or the whole text
// with exact; caseSensitive F compares the upper case letters
static xBool listboxMatches( const char *item, const char *text, xBool caseSensitive, xBool exact )
{
   size_t   itemLength = strlen( item );
   size_t   textLength = strlen( text );
   size_t   itemOffset = 0;
   size_t   textOffset = 0;
   uint32_t left;
   uint32_t right;

   while( textOffset < textLength )
   {
      if( itemOffset >= itemLength )
         return F;

      utf8Decode( item, itemLength, &itemOffset, &left );
      utf8Decode( text, textLength, &textOffset, &right );
      if( caseSensitive ? left != right : transformUpper( left ) != transformUpper( right ) )
         return F;
   }

   return !exact || itemOffset >= itemLength;
}


void ListBoxFree( ListBox *listBox )
{
   if( !listBox )
      return;

   for( int i = 0; i < listBox->itemCount; ++i )
   {
      xfree( listBox->items[ i ].text );
      xfree( listBox->items[ i ].data );
   }

   xfree( listBox->items );
   ScrollBarFree( listBox->vScroll );
   xfree( listBox->screen );
   xfree( listBox->caption );
   xfree( listBox->coldBox );
   xfree( listBox->colorSpec );
   xfree( listBox->hotBox );
   xfree( listBox->message );
   xfree( listBox );
}

// Create a new ListBox object with the box top, left, bottom, right and no items; a drop-down
// list (dropDown T) starts closed, ListBoxOpen() saves the screen under it; instance NULL, or
// its NULL texts and blocks, keep the defaults (a box not of 0, 8 or 9 characters gives the
// default box); NULL when a coordinate is NIL
ListBox *ListBoxNew( int top, int left, int bottom, int right, int dropDown, const ListBoxInstance *instance )
{
   static const ListBoxInstance standard;
   ListBox                     *listBox;

   if( top == NIL || left == NIL || bottom == NIL || right == NIL )
      return NULL;

   if( !instance )
      instance = &standard;

   listBox = xgrabz( sizeof( ListBox ) );
   listBox->top = top;
   listBox->left = left;
   listBox->bottom = bottom;
   listBox->right = right;
   listBox->caption = xstrdup( IIF( instance->caption, instance->caption, "" ) );
   listBox->capRow = top;
   listBox->capCol = left;
   listBox->message = xstrdup( IIF( instance->message, instance->message, "" ) );
   listBox->coldBox = xstrdup( IIF( instance->coldBox && classesBoxValid( instance->coldBox ), instance->coldBox, B_SINGLE ) );
   listBox->hotBox = xstrdup( IIF( instance->hotBox && classesBoxValid( instance->hotBox ), instance->hotBox, B_DOUBLE ) );
   listBox->dropDown = dropDown != NIL && dropDown != F;
   listBox->isOpen = !listBox->dropDown;
   if( instance->colorSpec )
      listBox->colorSpec = xstrdup( instance->colorSpec );
   else
      listBox->colorSpec = classesDefaultColor( IIF( listBox->dropDown, LISTBOX_COLOR_DROPDOWN, LISTBOX_COLOR ), listboxParts, IIF( listBox->dropDown, 8, 7 ) );
   listBox->fBlock = instance->fBlock;
   listBox->sBlock = instance->sBlock;
   listBox->cargo = instance->cargo;
   listBox->typeOut = T;

   return listBox;
}

/* ---------------------------------------------------------------------------------------------
   ListBox: instance variables
   --------------------------------------------------------------------------------------------- */

int ListBoxGetBottom( const ListBox *listBox )
{
   return listBox ? listBox->bottom : 0;
}

// The selected item, from 1; 0: none
int ListBoxGetBuffer( const ListBox *listBox )
{
   return listBox ? listBox->buffer : 0;
}

// The screen column of the caption; 0 with no list box
int ListBoxGetCapCol( const ListBox *listBox )
{
   return listBox ? listBox->capCol : 0;
}

// The screen row of the caption; 0 with no list box
int ListBoxGetCapRow( const ListBox *listBox )
{
   return listBox ? listBox->capRow : 0;
}

// The caption of the list box; '&' marks the accelerator key
const char *ListBoxGetCaption( const ListBox *listBox )
{
   return listBox ? listBox->caption : NULL;
}

// The cargo of the list box, a slot of the program
void *ListBoxGetCargo( const ListBox *listBox )
{
   return listBox ? listBox->cargo : NULL;
}

// The box drawn around the list box without the input focus
const char *ListBoxGetColdBox( const ListBox *listBox )
{
   return listBox ? listBox->coldBox : NULL;
}

// The colors of the list box: 7, or 8 for a drop-down list
const char *ListBoxGetColorSpec( const ListBox *listBox )
{
   return listBox ? listBox->colorSpec : NULL;
}

// T for a drop-down list box
xBool ListBoxGetDropDown( const ListBox *listBox )
{
   return listBox ? listBox->dropDown : F;
}

// T when the list box has the input focus
xBool ListBoxGetHasFocus( const ListBox *listBox )
{
   return listBox ? listBox->hasFocus : F;
}

// The box drawn around the list box with the input focus
const char *ListBoxGetHotBox( const ListBox *listBox )
{
   return listBox ? listBox->hotBox : NULL;
}

// T when the list is shown; always T for a list box that is not a drop-down list
xBool ListBoxGetIsOpen( const ListBox *listBox )
{
   return listBox ? listBox->isOpen : F;
}

// The number of items in the list box
int ListBoxGetItemCount( const ListBox *listBox )
{
   return listBox ? listBox->itemCount : 0;
}

// The left column of the list box; 0 with no list box
int ListBoxGetLeft( const ListBox *listBox )
{
   return listBox ? listBox->left : 0;
}

// The text shown on the message row of READ while the list box has the focus
const char *ListBoxGetMessage( const ListBox *listBox )
{
   return listBox ? listBox->message : NULL;
}

// The right column of the list box; 0 with no list box
int ListBoxGetRight( const ListBox *listBox )
{
   return listBox ? listBox->right : 0;
}

// The top row of the list box; 0 with no list box
int ListBoxGetTop( const ListBox *listBox )
{
   return listBox ? listBox->top : 0;
}

// The first item shown, from 1; 0: no items
int ListBoxGetTopItem( const ListBox *listBox )
{
   return listBox ? listBox->topItem : 0;
}

// T when the list box has no items
xBool ListBoxGetTypeOut( const ListBox *listBox )
{
   return listBox ? listBox->typeOut : F;
}

// The vertical scroll bar of the list box; NULL: none
ScrollBar *ListBoxGetVScroll( const ListBox *listBox )
{
   return listBox ? listBox->vScroll : NULL;
}

// Set the bottom row of the list box
xBool ListBoxSetBottom( ListBox *listBox, int bottom )
{
   if( !listBox )
      return F;

   listBox->bottom = bottom;

   return T;
}

xBool ListBoxSetCapCol( ListBox *listBox, int capCol )
{
   if( !listBox )
      return F;

   listBox->capCol = capCol;

   return T;
}

xBool ListBoxSetCapRow( ListBox *listBox, int capRow )
{
   if( !listBox )
      return F;

   listBox->capRow = capRow;

   return T;
}

xBool ListBoxSetCaption( ListBox *listBox, const char *caption )
{
   if( !listBox )
      return F;

   classesText( &listBox->caption, caption, "" );

   return T;
}

xBool ListBoxSetCargo( ListBox *listBox, void *cargo )
{
   if( !listBox )
      return F;

   listBox->cargo = cargo;

   return T;
}

xBool ListBoxSetColdBox( ListBox *listBox, const char *coldBox )
{
   if( !listBox || ( coldBox && !classesBoxValid( coldBox ) ) )
      return F;

   classesText( &listBox->coldBox, coldBox, B_SINGLE );

   return T;
}

xBool ListBoxSetColorSpec( ListBox *listBox, const char *colorSpec )
{
   if( !listBox )
      return F;

   if( colorSpec )
      classesText( &listBox->colorSpec, colorSpec, NULL );
   else
   {
      xfree( listBox->colorSpec );
      listBox->colorSpec = classesDefaultColor( IIF( listBox->dropDown, LISTBOX_COLOR_DROPDOWN, LISTBOX_COLOR ), listboxParts, IIF( listBox->dropDown, 8, 7 ) );
   }

   return T;
}

xBool ListBoxSetFBlock( ListBox *listBox, ListBoxBlock fBlock )
{
   if( !listBox )
      return F;

   listBox->fBlock = fBlock;

   return T;
}

xBool ListBoxSetHotBox( ListBox *listBox, const char *hotBox )
{
   if( !listBox || ( hotBox && !classesBoxValid( hotBox ) ) )
      return F;

   classesText( &listBox->hotBox, hotBox, B_DOUBLE );

   return T;
}

xBool ListBoxSetLeft( ListBox *listBox, int left )
{
   if( !listBox )
      return F;

   listBox->left = left;

   return T;
}

xBool ListBoxSetMessage( ListBox *listBox, const char *message )
{
   if( !listBox )
      return F;

   classesText( &listBox->message, message, "" );

   return T;
}

xBool ListBoxSetRight( ListBox *listBox, int right )
{
   if( !listBox )
      return F;

   listBox->right = right;

   return T;
}

xBool ListBoxSetSBlock( ListBox *listBox, ListBoxBlock sBlock )
{
   if( !listBox )
      return F;

   listBox->sBlock = sBlock;

   return T;
}

xBool ListBoxSetTop( ListBox *listBox, int top )
{
   if( !listBox )
      return F;

   listBox->top = top;

   return T;
}

xBool ListBoxSetTopItem( ListBox *listBox, int topItem )
{
   if( !listBox || topItem < 1 || topItem > listBox->itemCount )
      return F;

   listBox->topItem = topItem;
   listboxSync( listBox );

   return T;
}

ScrollBar *ListBoxRemoveVScroll( ListBox *listBox )
{
   ScrollBar *vScroll;

   if( !listBox )
      return NULL;

   vScroll = listBox->vScroll;
   listBox->vScroll = NULL;

   return vScroll;
}

// Set the vertical scroll bar: from now on the list box owns it, the old one is released and the
// new one gets the total and current of the list; NULL: none; F when the scroll bar is
// horizontal, then nothing changes
xBool ListBoxSetVScroll( ListBox *listBox, ScrollBar *vScroll )
{
   if( !listBox || ( vScroll && vScroll->orient != SCROLL_VERTICAL ) )
      return F;

   if( vScroll != listBox->vScroll )
   {
      ScrollBarFree( listBox->vScroll );
      listBox->vScroll = vScroll;
   }

   listboxSync( listBox );

   return T;
}


static void listboxInsert( ListBox *listBox, int index, const char *text, const char *data )
{
   if( listBox->itemCount >= listBox->capacity )
   {
      listBox->capacity += 8;
      listBox->items = xrealloc( listBox->items, ( size_t )listBox->capacity * sizeof( ListBoxEntry ) );
   }

   memmove( &listBox->items[ index + 1 ], &listBox->items[ index ], ( size_t )( listBox->itemCount - index ) * sizeof( ListBoxEntry ) );
   listBox->items[ index ].text = xstrdup( text );
   listBox->items[ index ].data = data ? xstrdup( data ) : NULL;
   ++listBox->itemCount;
   if( listBox->itemCount == 1 )
      listBox->topItem = 1;

   listboxSync( listBox );
}

// Append an item with its text and data (NULL: none); both are copied; F when text is NULL
xBool ListBoxAddItem( ListBox *listBox, const char *text, const char *data )
{
   if( !listBox || !text )
      return F;

   listboxInsert( listBox, listBox->itemCount, text, data );

   return T;
}

xBool ListBoxDelItem( ListBox *listBox, int position )
{
   if( !listBox || position < 1 || position > listBox->itemCount )
      return F;

   xfree( listBox->items[ position - 1 ].text );
   xfree( listBox->items[ position - 1 ].data );
   memmove( &listBox->items[ position - 1 ], &listBox->items[ position ], ( size_t )( listBox->itemCount - position ) * sizeof( ListBoxEntry ) );
   --listBox->itemCount;
   if( position < listBox->buffer )
      --listBox->buffer;
   else if( listBox->buffer > listBox->itemCount )
      listBox->buffer = listBox->itemCount;

   if( listBox->topItem > listBox->itemCount )
      listBox->topItem = listBox->itemCount;

   listboxSync( listBox );

   return T;
}

int ListBoxFindText( const ListBox *listBox, const char *text, int position, int caseSensitive, int exact )
{
   xBool sensitive;
   xBool whole;

   if( !listBox || !text )
      return 0;

   sensitive = caseSensitive == NIL || caseSensitive != F;
   whole = IIF( exact == NIL, setExact != 0, exact != F );
   position = IIF( position == NIL || position < 1, 1, position );
   for( int i = position; i <= listBox->itemCount; ++i )
   {
      if( listboxMatches( listBox->items[ i - 1 ].text, text, sensitive, whole ) )
         return i;
   }

   for( int i = 1; i < position && i <= listBox->itemCount; ++i )
   {
      if( listboxMatches( listBox->items[ i - 1 ].text, text, sensitive, whole ) )
         return i;
   }

   return 0;
}

const char *ListBoxGetText( const ListBox *listBox, int position )
{
   if( !listBox || position < 1 || position > listBox->itemCount )
      return NULL;

   return listBox->items[ position - 1 ].text;
}

// Insert an item with its text and data (NULL: none) at position, from 1 to itemCount; the items
// from there move down and the selected one stays selected; F when text is NULL or position is
// not in the list
xBool ListBoxInsItem( ListBox *listBox, int position, const char *text, const char *data )
{
   if( !listBox || !text || position < 1 || position > listBox->itemCount )
      return F;

   listboxInsert( listBox, position - 1, text, data );
   if( position <= listBox->buffer )
      ++listBox->buffer;

   return T;
}

xBool ListBoxSetText( ListBox *listBox, int position, const char *text )
{
   if( !listBox || !text || position < 1 || position > listBox->itemCount )
      return F;

   classesText( &listBox->items[ position - 1 ].text, text, NULL );

   return T;
}


static char *listboxPad( const char *text, int width )
{
   const unsigned char *p = ( const unsigned char * )text;
   char                *line = xgrab( strlen( text ) + ( size_t )IIF( width > 0, width, 0 ) + 1 );
   size_t               used = 0;
   int                  count = 0;

   while( *p && count < width )
   {
      do
         line[ used++ ] = ( char )*p++;
      while( ( *p & 0xC0 ) == 0x80 );

      ++count;
   }

   while( count++ < width )
      line[ used++ ] = ' ';

   line[ used ] = 0;

   return line;
}

// Write text cut or padded to width at row, col
static void listboxLine( int row, int col, const char *text, int width, const char *color )
{
   char *line = listboxPad( text, width );

   classesWrite( row, col, line, color );
   xfree( line );
}

// Draw the list box: a drop-down list first shows the selected item and its button (color 8) on
// the top row; an open list shows the box in color 5, the items from topItem (the selected one in
// color 2, the others in color 1; colors 4 and 3 with the focus), empty rows below the last item
// and the scroll bar; then the caption in color 6 with its accelerator letter in color 7
xBool ListBoxDisplay( ListBox *listBox )
{
   const char *box;
   char        normal[ CLRSTR_LEN ];
   char        selected[ CLRSTR_LEN ];
   char        current[ CLRSTR_LEN ];
   char        color[ CLRSTR_LEN ];
   int         top;
   int         left;
   int         bottom;
   int         width;
   int         item;

   if( !listBox )
      return F;

   box = IIF( listBox->hasFocus, listBox->hotBox, listBox->coldBox );
   if( !*box )
      box = IIF( listBox->hasFocus, listBox->coldBox, listBox->hotBox );

   if( listBox->hasFocus )
   {
      classesColor( listBox->colorSpec, 3, normal, sizeof( normal ) );
      classesColor( listBox->colorSpec, 4, selected, sizeof( selected ) );
      classesColor( listBox->colorSpec, IIF( listBox->isOpen, 2, 4 ), current, sizeof( current ) );
   }
   else
   {
      classesColor( listBox->colorSpec, 1, normal, sizeof( normal ) );
      classesColor( listBox->colorSpec, 2, selected, sizeof( selected ) );
      classesColor( listBox->colorSpec, 2, current, sizeof( current ) );
   }

   top = listBox->top;
   left = listBox->left;
   bottom = listBox->bottom;
   width = listBox->right - listBox->left + 1;
   listboxSync( listBox );

   DispBegin();
   if( listBox->dropDown )
   {
      listboxLine( top, left, IIF( listBox->buffer > 0, listBox->items[ listBox->buffer - 1 ].text, "" ), width - 1, current );
      classesWrite( top, left + width - 1, LISTBOX_DROPSTYLE, classesColor( listBox->colorSpec, 8, color, sizeof( color ) ) );
      ++top;
   }

   if( listBox->isOpen )
   {
      if( *box )
      {
         DispBox( top, left, bottom, listBox->right, box, classesColor( listBox->colorSpec, 5, color, sizeof( color ) ) );
         ++top;
         ++left;
         --bottom;
         width -= 2;
      }

      item = IIF( listBox->topItem > 1, listBox->topItem, 1 );
      for( int row = top; row <= bottom; ++row, ++item )
      {
         if( item <= listBox->itemCount )
            listboxLine( row, left, listBox->items[ item - 1 ].text, width, IIF( item == listBox->buffer, selected, normal ) );
         else
            listboxLine( row, left, "", width, normal );
      }

      if( listBox->vScroll )
         ScrollBarDisplay( listBox->vScroll );
   }

   if( *listBox->caption )
   {
      char accel[ CLRSTR_LEN ];

      classesDrawCaption( listBox->capRow, listBox->capCol, listBox->caption,
                          classesColor( listBox->colorSpec, 6, color, sizeof( color ) ),
                          classesColor( listBox->colorSpec, 7, accel, sizeof( accel ) ) );
   }

   DispEnd();

   return T;
}

xBool ListBoxClose( ListBox *listBox )
{
   if( !listBox )
      return F;

   if( !listBox->dropDown || !listBox->isOpen )
      return T;

   if( listBox->screen )
      RestScreen( listBox->screenTop, listBox->screenLeft, listBox->screenBottom, listBox->screenRight, listBox->screen );

   xfree( listBox->screen );
   listBox->screen = NULL;
   listBox->isOpen = F;

   return T;
}

int ListBoxHitTest( const ListBox *listBox, int row, int col )
{
   int top;
   int offset = 0;
   int hit;
   int item;

   if( !listBox )
      return HTNOWHERE;

   if( classesCaptionHit( listBox->caption, listBox->capRow, listBox->capCol, row, col ) )
      return HTCAPTION;

   if( listBox->dropDown && row == listBox->top && col >= listBox->left && col <= listBox->right )
      return IIF( col < listBox->right, HTCLIENT, HTDROPBUTTON );

   if( !listBox->isOpen )
      return HTNOWHERE;

   if( listBox->vScroll && ( hit = ScrollBarHitTest( listBox->vScroll, row, col ) ) != HTNOWHERE )
      return hit;

   top = listBox->top + IIF( listBox->dropDown, 1, 0 );
   if( listboxHasBox( listBox ) )
   {
      offset = 1;
      hit = classesFrameHit( top, listBox->left, listBox->bottom, listBox->right, row, col );
      if( hit != HTNOWHERE )
         return hit;
   }

   if( row < top + offset || row > listBox->bottom - offset || col < listBox->left + offset || col > listBox->right - offset )
      return HTNOWHERE;

   item = IIF( listBox->topItem > 1, listBox->topItem, 1 ) + row - ( top + offset );

   return IIF( item <= listBox->itemCount, item, HTCLIENT );
}

// Open a drop-down list: the screen under it is saved, isOpen is T and the list is drawn; nothing
// for a list that is open
xBool ListBoxOpen( ListBox *listBox )
{
   if( !listBox )
      return F;

   if( listBox->isOpen )
      return T;

   xfree( listBox->screen );
   listBox->screenTop = listBox->top + 1;
   listBox->screenLeft = listBox->left;
   listBox->screenBottom = listBox->bottom;
   listBox->screenRight = listBox->right;
   listBox->screen = SaveScreen( listBox->screenTop, listBox->screenLeft, listBox->screenBottom, listBox->screenRight );
   listBox->isOpen = T;
   ListBoxDisplay( listBox );

   return T;
}


static void listboxShowSelected( ListBox *listBox )
{
   int last = listBox->buffer - listboxVisibleRows( listBox ) + 1;

   if( listBox->topItem > listBox->buffer )
      listBox->topItem = listBox->buffer;
   else if( listBox->topItem < last )
      listBox->topItem = last;
}

// Select the item at position, from 1: the list scrolls to show it, is drawn and sBlock is
// called; nothing when it is selected already
static void listboxChange( ListBox *listBox, int position )
{
   if( position == listBox->buffer )
      return;

   listBox->buffer = position;
   listboxShowSelected( listBox );
   listboxSync( listBox );
   ListBoxDisplay( listBox );
   if( listBox->sBlock )
      listBox->sBlock( listBox );
}

// Move the list by rows items (< 0: up); topItem stays from 1 to the last top item; the list is
// drawn when it moved
static void listboxMove( ListBox *listBox, int rows )
{
   int lastTop = listBox->itemCount - listboxVisibleRows( listBox ) + 1;
   int topItem = listBox->topItem + rows;

   topItem = IIF( topItem > lastTop, lastTop, topItem );
   topItem = IIF( topItem < 1, 1, topItem );
   if( listBox->itemCount == 0 || topItem == listBox->topItem )
      return;

   listBox->topItem = topItem;
   listboxSync( listBox );
   ListBoxDisplay( listBox );
}

// Move the list while the thumb of the scroll bar is dragged with the left mouse button, until the
// button goes up, as xBase does
static void listboxDrag( ListBox *listBox )
{
   ScrollBar *bar = listBox->vScroll;
   int        previous = MRow();
   int        key;
   int        row;
   int        wanted;

   while( ( key = Inkey( 0, INKEY_MOVE | INKEY_LUP ) ) != K_LBUTTONUP )
   {
      if( key != K_MOUSEMOVE )
         continue;

      row = MRow();
      row = IIF( row <= bar->start, bar->start + 1, row );
      row = IIF( row >= bar->end, bar->end - 1, row );
      if( row == previous || bar->barLength < 2 )
         continue;

      wanted = ( int )( ( ( double )( bar->thumbPos + row - previous ) * ( bar->total - bar->barLength - 2 ) + 2 * bar->barLength + 1 - bar->total ) / ( bar->barLength - 1 ) );
      wanted = IIF( wanted < 1, 1, IIF( wanted > bar->total, bar->total, wanted ) );
      for( int count = wanted - bar->current; count > 0; --count )
         listboxMove( listBox, 1 );

      for( int count = bar->current - wanted; count > 0; --count )
         listboxMove( listBox, -1 );

      previous = row;
   }
}

xBool ListBoxKillFocus( ListBox *listBox )
{
   if( !listBox )
      return F;

   if( !listBox->hasFocus )
      return T;

   listBox->hasFocus = F;
   if( listBox->fBlock )
      listBox->fBlock( listBox );

   DispBegin();
   ListBoxClose( listBox );
   ListBoxDisplay( listBox );
   DispEnd();
   SetCursorShape( listBox->cursor );

   return T;
}

xBool ListBoxNextItem( ListBox *listBox )
{
   if( !listBox )
      return F;

   if( listBox->hasFocus && listBox->itemCount > 0 && listBox->buffer < listBox->itemCount )
      listboxChange( listBox, IIF( listBox->buffer < 1, 1, listBox->buffer + 1 ) );

   return T;
}

xBool ListBoxPrevItem( ListBox *listBox )
{
   if( !listBox )
      return F;

   if( listBox->hasFocus && listBox->itemCount > 0 )
      listboxChange( listBox, IIF( listBox->buffer > 1, listBox->buffer - 1, 1 ) );

   return T;
}

xBool ListBoxScroll( ListBox *listBox, int method )
{
   if( !listBox )
      return F;

   switch( method )
   {
   case HTSCROLLUNITDEC:
      listboxMove( listBox, -1 );
      break;

   case HTSCROLLUNITINC:
      listboxMove( listBox, 1 );
      break;

   case HTSCROLLBLOCKDEC:
      listboxMove( listBox, -listboxVisibleRows( listBox ) );
      break;

   case HTSCROLLBLOCKINC:
      listboxMove( listBox, listboxVisibleRows( listBox ) );
      break;

   case HTSCROLLTHUMBDRAG:
      if( listBox->vScroll )
         listboxDrag( listBox );
      break;

   default:
      break;
   }

   return T;
}

xBool ListBoxSelect( ListBox *listBox, int position )
{
   if( !listBox || position < 1 || position > listBox->itemCount )
      return F;

   listboxChange( listBox, position );

   return T;
}

xBool ListBoxSetFocus( ListBox *listBox )
{
   if( !listBox )
      return F;

   if( listBox->hasFocus )
      return T;

   listBox->cursor = SetCursorShape( SC_NONE );
   listBox->hasFocus = T;
   ListBoxDisplay( listBox );
   if( listBox->fBlock )
      listBox->fBlock( listBox );

   return T;
}

enum
{
   LISTBOX_HANDLE = 1,
   LISTBOX_BITMAP,
   LISTBOX_CARGO
};

typedef struct
{
   ListBox *listBox;
   ITEM fBlock;
   ITEM sBlock;
   ITEM data;
   ITEM vScroll;
} ListBoxObject;


static void listBoxRelease( void *cargo )
{
   ListBoxObject *object = ( ListBoxObject * )cargo;

   scrollBarGiveBack( ListBoxRemoveVScroll( object->listBox ) );
   ListBoxFree( object->listBox );
   object->listBox = NULL;
   ItemClear( &object->fBlock );
   ItemClear( &object->sBlock );
   ItemClear( &object->data );
   ItemClear( &object->vScroll );
}

static void listBoxMark( void *cargo )
{
   ListBoxObject *object = ( ListBoxObject * )cargo;

   gcMarkItem( &object->fBlock );
   gcMarkItem( &object->sBlock );
   gcMarkItem( &object->data );
   gcMarkItem( &object->vScroll );
}

static const GC_FUNCS listBoxGC = { listBoxRelease, listBoxMark };

static ListBoxObject *listBoxSelf( CALL_CTX *ctx )
{
   ListBoxObject *object = ( ListBoxObject * )ItemGetPtrGC( ArrayGetItemPtr( ctx->self, LISTBOX_HANDLE ), &listBoxGC );

   if( object == NULL || object->listBox == NULL )
   {
      errorRaiseNamed( ctx->result, 3000, "LISTBOX" );
      return NULL;
   }

   return object;
}

static void listBoxFocusBlock( ListBox *listBox )
{
   controlEval( &( ( ListBoxObject * )ListBoxGetCargo( listBox ) )->fBlock );
}

static void listBoxStateBlock( ListBox *listBox )
{
   controlEval( &( ( ListBoxObject * )ListBoxGetCargo( listBox ) )->sBlock );
}

static int listBoxHasItem( const ListBoxObject *object, int position )
{
   return position >= 1 && position <= ListBoxGetItemCount( object->listBox );
}

static int listBoxSetVScroll( ListBoxObject *object, const ITEM *value )
{
   ScrollBarObject *bar = scrollBarObject( value );

   if( bar == NULL && !( value == NULL || IS_NIL( value ) ) )
      return 0;

   if( bar != NULL && bar->scrollBar == ListBoxGetVScroll( object->listBox ) )
      return 1;

   if( bar != NULL && ( bar->owned || ScrollBarGetOrient( bar->scrollBar ) != SCROLL_VERTICAL ) )
      return 0;

   scrollBarGiveBack( ListBoxRemoveVScroll( object->listBox ) );
   ItemClear( &object->vScroll );
   if( bar != NULL )
   {
      ListBoxSetVScroll( object->listBox, bar->scrollBar );
      bar->owned = 1;
      ItemCopy( &object->vScroll, value );
   }

   return 1;
}


FUNC_STATIC( LISTBOX_BOTTOM )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:BOTTOM" );
      ListBoxSetBottom( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetBottom( object->listBox ) );
}

FUNC_STATIC( LISTBOX_BUFFER )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, ListBoxGetBuffer( object->listBox ) );
}

FUNC_STATIC( LISTBOX_CAPCOL )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:CAPCOL" );
      ListBoxSetCapCol( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetCapCol( object->listBox ) );
}

FUNC_STATIC( LISTBOX_CAPROW )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:CAPROW" );
      ListBoxSetCapRow( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetCapRow( object->listBox ) );
}

FUNC_STATIC( LISTBOX_CAPTION )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LISTBOX:CAPTION" );
      ListBoxSetCaption( object->listBox, parc( ctx, 1 ) );
   }

   retc( ctx, ListBoxGetCaption( object->listBox ) );
}

FUNC_STATIC( LISTBOX_COLDBOX )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ListBoxSetColdBox( object->listBox, parc( ctx, 1 ) ), "LISTBOX:COLDBOX" );
   }

   retc( ctx, ListBoxGetColdBox( object->listBox ) );
}

FUNC_STATIC( LISTBOX_COLORSPEC )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "LISTBOX:COLORSPEC" );
      GTCHECK( ctx, "LISTBOX:COLORSPEC" );
      ListBoxSetColorSpec( object->listBox, parc( ctx, 1 ) );
   }

   retc( ctx, ListBoxGetColorSpec( object->listBox ) );
}

FUNC_STATIC( LISTBOX_DROPDOWN )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, ListBoxGetDropDown( object->listBox ) );
}

FUNC_STATIC( LISTBOX_FBLOCK )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "LISTBOX:FBLOCK" );
      ItemCopy( &object->fBlock, paritem( ctx, 1 ) );
      ListBoxSetFBlock( object->listBox, IIF( ARG_ISBLOCK( ctx, 1 ), listBoxFocusBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->fBlock );
}

FUNC_STATIC( LISTBOX_HASFOCUS )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, ListBoxGetHasFocus( object->listBox ) );
}

FUNC_STATIC( LISTBOX_HOTBOX )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ListBoxSetHotBox( object->listBox, parc( ctx, 1 ) ), "LISTBOX:HOTBOX" );
   }

   retc( ctx, ListBoxGetHotBox( object->listBox ) );
}

FUNC_STATIC( LISTBOX_ISOPEN )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, ListBoxGetIsOpen( object->listBox ) );
}

FUNC_STATIC( LISTBOX_ITEMCOUNT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, ListBoxGetItemCount( object->listBox ) );
}

FUNC_STATIC( LISTBOX_LEFT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:LEFT" );
      ListBoxSetLeft( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetLeft( object->listBox ) );
}

FUNC_STATIC( LISTBOX_MESSAGE )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LISTBOX:MESSAGE" );
      ListBoxSetMessage( object->listBox, parc( ctx, 1 ) );
   }

   retc( ctx, ListBoxGetMessage( object->listBox ) );
}

FUNC_STATIC( LISTBOX_RIGHT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:RIGHT" );
      ListBoxSetRight( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetRight( object->listBox ) );
}

FUNC_STATIC( LISTBOX_SBLOCK )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "LISTBOX:SBLOCK" );
      ItemCopy( &object->sBlock, paritem( ctx, 1 ) );
      ListBoxSetSBlock( object->listBox, IIF( ARG_ISBLOCK( ctx, 1 ), listBoxStateBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->sBlock );
}

FUNC_STATIC( LISTBOX_TOP )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:TOP" );
      ListBoxSetTop( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetTop( object->listBox ) );
}

FUNC_STATIC( LISTBOX_TOPITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:TOPITEM" );
      ListBoxSetTopItem( object->listBox, parni( ctx, 1 ) );
   }

   retni( ctx, ListBoxGetTopItem( object->listBox ) );
}

FUNC_STATIC( LISTBOX_TYPEOUT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, ListBoxGetTypeOut( object->listBox ) );
}

FUNC_STATIC( LISTBOX_VSCROLL )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, listBoxSetVScroll( object, paritem( ctx, 1 ) ), "LISTBOX:VSCROLL" );
   }

   ItemCopy( ctx->result, &object->vScroll );
}


FUNC_STATIC( LISTBOX_ADDITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LISTBOX:ADDITEM" );
   if( ListBoxAddItem( object->listBox, parc( ctx, 1 ), NULL ) )
   {
      ArraySize( &object->data, ( size_t )ListBoxGetItemCount( object->listBox ) );
      if( pcount( ctx ) > 1 )
         ArraySet( &object->data, ( size_t )ListBoxGetItemCount( object->listBox ), paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_CLOSE )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:CLOSE" );
   ListBoxClose( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_DELITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:DELITEM" );
   position = parni( ctx, 1 );
   if( listBoxHasItem( object, position ) && ListBoxDelItem( object->listBox, position ) )
   {
      ArrayDel( &object->data, ( size_t )position );
      ArraySize( &object->data, ( size_t )ListBoxGetItemCount( object->listBox ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_DISPLAY )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:DISPLAY" );
   ListBoxDisplay( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_FINDTEXT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "LISTBOX:FINDTEXT" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "LISTBOX:FINDTEXT" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "LISTBOX:FINDTEXT" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISLOG( ctx, 4 ), "LISTBOX:FINDTEXT" );
   retni( ctx, ListBoxFindText( object->listBox, parc( ctx, 1 ), IIF( ARG_ISNUM( ctx, 2 ), parni( ctx, 2 ), NIL ), IIF( ARG_ISLOG( ctx, 3 ), parl( ctx, 3 ), NIL ), IIF( ARG_ISLOG( ctx, 4 ), parl( ctx, 4 ), NIL ) ) );
}

FUNC_STATIC( LISTBOX_GETDATA )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:GETDATA" );
   ret( ctx );
   if( listBoxHasItem( object, parni( ctx, 1 ) ) )
      ArrayGet( &object->data, ( size_t )parni( ctx, 1 ), ctx->result );
}

FUNC_STATIC( LISTBOX_GETITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:GETITEM" );
   position = parni( ctx, 1 );
   ret( ctx );
   if( listBoxHasItem( object, position ) )
   {
      ArrayNew( ctx->result, 2 );
      ArraySetC( ctx->result, 1, ListBoxGetText( object->listBox, position ) );
      ArraySet( ctx->result, 2, ArrayGetItemPtr( &object->data, ( size_t )position ) );
   }
}

FUNC_STATIC( LISTBOX_GETTEXT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:GETTEXT" );
   ret( ctx );
   if( listBoxHasItem( object, parni( ctx, 1 ) ) )
      retc( ctx, ListBoxGetText( object->listBox, parni( ctx, 1 ) ) );
}

FUNC_STATIC( LISTBOX_HITTEST )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "LISTBOX:HITTEST" );
   retni( ctx, ListBoxHitTest( object->listBox, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( LISTBOX_INSITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "LISTBOX:INSITEM" );
   position = parni( ctx, 1 );
   if( listBoxHasItem( object, position ) && ListBoxInsItem( object->listBox, position, parc( ctx, 2 ), NULL ) )
   {
      ArraySize( &object->data, ( size_t )ListBoxGetItemCount( object->listBox ) );
      ArrayIns( &object->data, ( size_t )position );
      if( pcount( ctx ) > 2 )
         ArraySet( &object->data, ( size_t )position, paritem( ctx, 3 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_KILLFOCUS )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:KILLFOCUS" );
   ListBoxKillFocus( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_NEXTITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:NEXTITEM" );
   ListBoxNextItem( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_OPEN )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:OPEN" );
   ListBoxOpen( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_PREVITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:PREVITEM" );
   ListBoxPrevItem( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_SCROLL )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:SCROLL" );
   GTCHECK( ctx, "LISTBOX:SCROLL" );
   ListBoxScroll( object->listBox, parni( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_SELECT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "LISTBOX:SELECT" );
   GTCHECK( ctx, "LISTBOX:SELECT" );
   ListBoxSelect( object->listBox, parni( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_SETDATA )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && pcount( ctx ) > 1, "LISTBOX:SETDATA" );
   if( listBoxHasItem( object, parni( ctx, 1 ) ) )
      ArraySet( &object->data, ( size_t )parni( ctx, 1 ), paritem( ctx, 2 ) );

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_SETFOCUS )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "LISTBOX:SETFOCUS" );
   ListBoxSetFocus( object->listBox );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_SETITEM )
{
   ListBoxObject *object = listBoxSelf( ctx );
   const ITEM *item = paritem( ctx, 2 );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && item != NULL && IS_ARRAY( item ) && ArrayLen( item ) == 2 && IS_STRING( ArrayGetItemPtr( item, 1 ) ), "LISTBOX:SETITEM" );
   position = parni( ctx, 1 );
   if( listBoxHasItem( object, position ) && ListBoxSetText( object->listBox, position, ItemGetCPtr( ArrayGetItemPtr( item, 1 ) ) ) )
      ArraySet( &object->data, ( size_t )position, ArrayGetItemPtr( item, 2 ) );

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( LISTBOX_SETTEXT )
{
   ListBoxObject *object = listBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISCHAR( ctx, 2 ), "LISTBOX:SETTEXT" );
   ListBoxSetText( object->listBox, parni( ctx, 1 ), parc( ctx, 2 ) );
   ItemCopy( ctx->result, ctx->self );
}


enum
{
   LISTBOX_METHOD,
   LISTBOX_READONLY,
   LISTBOX_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} listBoxMessages[] = {
   { "BOTTOM", FUNCNAME( LISTBOX_BOTTOM ), LISTBOX_ASSIGNABLE },
   { "BUFFER", FUNCNAME( LISTBOX_BUFFER ), LISTBOX_READONLY },
   { "CAPCOL", FUNCNAME( LISTBOX_CAPCOL ), LISTBOX_ASSIGNABLE },
   { "CAPROW", FUNCNAME( LISTBOX_CAPROW ), LISTBOX_ASSIGNABLE },
   { "CAPTION", FUNCNAME( LISTBOX_CAPTION ), LISTBOX_ASSIGNABLE },
   { "COLDBOX", FUNCNAME( LISTBOX_COLDBOX ), LISTBOX_ASSIGNABLE },
   { "COLORSPEC", FUNCNAME( LISTBOX_COLORSPEC ), LISTBOX_ASSIGNABLE },
   { "DROPDOWN", FUNCNAME( LISTBOX_DROPDOWN ), LISTBOX_READONLY },
   { "FBLOCK", FUNCNAME( LISTBOX_FBLOCK ), LISTBOX_ASSIGNABLE },
   { "HASFOCUS", FUNCNAME( LISTBOX_HASFOCUS ), LISTBOX_READONLY },
   { "HOTBOX", FUNCNAME( LISTBOX_HOTBOX ), LISTBOX_ASSIGNABLE },
   { "ISOPEN", FUNCNAME( LISTBOX_ISOPEN ), LISTBOX_READONLY },
   { "ITEMCOUNT", FUNCNAME( LISTBOX_ITEMCOUNT ), LISTBOX_READONLY },
   { "LEFT", FUNCNAME( LISTBOX_LEFT ), LISTBOX_ASSIGNABLE },
   { "MESSAGE", FUNCNAME( LISTBOX_MESSAGE ), LISTBOX_ASSIGNABLE },
   { "RIGHT", FUNCNAME( LISTBOX_RIGHT ), LISTBOX_ASSIGNABLE },
   { "SBLOCK", FUNCNAME( LISTBOX_SBLOCK ), LISTBOX_ASSIGNABLE },
   { "TOP", FUNCNAME( LISTBOX_TOP ), LISTBOX_ASSIGNABLE },
   { "TOPITEM", FUNCNAME( LISTBOX_TOPITEM ), LISTBOX_ASSIGNABLE },
   { "TYPEOUT", FUNCNAME( LISTBOX_TYPEOUT ), LISTBOX_READONLY },
   { "VSCROLL", FUNCNAME( LISTBOX_VSCROLL ), LISTBOX_ASSIGNABLE },
   { "ADDITEM", FUNCNAME( LISTBOX_ADDITEM ), LISTBOX_METHOD },
   { "CLOSE", FUNCNAME( LISTBOX_CLOSE ), LISTBOX_METHOD },
   { "DELITEM", FUNCNAME( LISTBOX_DELITEM ), LISTBOX_METHOD },
   { "DISPLAY", FUNCNAME( LISTBOX_DISPLAY ), LISTBOX_METHOD },
   { "FINDTEXT", FUNCNAME( LISTBOX_FINDTEXT ), LISTBOX_METHOD },
   { "GETDATA", FUNCNAME( LISTBOX_GETDATA ), LISTBOX_METHOD },
   { "GETITEM", FUNCNAME( LISTBOX_GETITEM ), LISTBOX_METHOD },
   { "GETTEXT", FUNCNAME( LISTBOX_GETTEXT ), LISTBOX_METHOD },
   { "HITTEST", FUNCNAME( LISTBOX_HITTEST ), LISTBOX_METHOD },
   { "INSITEM", FUNCNAME( LISTBOX_INSITEM ), LISTBOX_METHOD },
   { "KILLFOCUS", FUNCNAME( LISTBOX_KILLFOCUS ), LISTBOX_METHOD },
   { "NEXTITEM", FUNCNAME( LISTBOX_NEXTITEM ), LISTBOX_METHOD },
   { "OPEN", FUNCNAME( LISTBOX_OPEN ), LISTBOX_METHOD },
   { "PREVITEM", FUNCNAME( LISTBOX_PREVITEM ), LISTBOX_METHOD },
   { "SCROLL", FUNCNAME( LISTBOX_SCROLL ), LISTBOX_METHOD },
   { "SELECT", FUNCNAME( LISTBOX_SELECT ), LISTBOX_METHOD },
   { "SETDATA", FUNCNAME( LISTBOX_SETDATA ), LISTBOX_METHOD },
   { "SETFOCUS", FUNCNAME( LISTBOX_SETFOCUS ), LISTBOX_METHOD },
   { "SETITEM", FUNCNAME( LISTBOX_SETITEM ), LISTBOX_METHOD },
   { "SETTEXT", FUNCNAME( LISTBOX_SETTEXT ), LISTBOX_METHOD }
};

static CLASS_HANDLE listBoxClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( listBoxMessages ) / sizeof( listBoxMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( LISTBOX_CARGO, "LISTBOX" );
      clsAddData( handle, "BITMAP", LISTBOX_BITMAP );
      clsAddData( handle, "CARGO", LISTBOX_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( listBoxMessages[i].kind == LISTBOX_METHOD )
            clsAdd( handle, listBoxMessages[i].name, listBoxMessages[i].function );
         else
            clsAddAccess( handle, listBoxMessages[i].name, listBoxMessages[i].function );

         if( listBoxMessages[i].kind == LISTBOX_ASSIGNABLE )
            clsAddAssign( handle, listBoxMessages[i].name, listBoxMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( LISTBOX )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = listBoxClass();
   ListBoxObject *object;
   ListBox *listBox;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) || !ARG_ISNUM( ctx, 3 ) || !ARG_ISNUM( ctx, 4 ) )
      return;

   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISLOG( ctx, 5 ), "LISTBOX" );
   GTCHECK( ctx, "LISTBOX" );

   listBox = ListBoxNew( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), parni( ctx, 4 ), IIF( ARG_ISLOG( ctx, 5 ), parl( ctx, 5 ), NIL ), NULL );
   if( listBox == NULL )
      return;

   object = ( ListBoxObject * )gcAllocate( sizeof( ListBoxObject ), &listBoxGC );
   object->listBox = listBox;
   ListBoxSetCargo( listBox, object );
   ItemPutPtrGC( &pointer, object );
   ArrayNew( &object->data, 0 );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "LISTBOX" );
      return;
   }

   ArraySet( ctx->result, LISTBOX_HANDLE, &pointer );
}
