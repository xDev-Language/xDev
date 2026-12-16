/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-listview.c
 *
 */

#include <string.h>
#include "internal-gui.h"

/* ---------------------------------------------------------------------------------------------
   List views
   --------------------------------------------------------------------------------------------- */

/* The number of columns of a list view */
int guiListViewColumnCount( HWND window )
{
   HWND header = ( HWND )SendMessageW( window, LVM_GETHEADER, 0, 0 );

   return IIF( header != NULL, ( int )SendMessageW( header, HDM_GETITEMCOUNT, 0, 0 ), 0 );
}

/* The number of rows of a list view */
int guiListViewCount( HWND window )
{
   return ( int )SendMessageW( window, LVM_GETITEMCOUNT, 0, 0 );
}

/* Add a column; returns its number, 0 with an error raised */
int guiListViewAddColumn( CALL_CTX *ctx, HWND window, const ITEM *title, int width, int align )
{
   static const int formats[] = { LVCFMT_LEFT, LVCFMT_RIGHT, LVCFMT_CENTER };
   LVCOLUMNW column;
   wchar_t *text;
   LRESULT index;

   if( width <= 0 || align < 0 || align > 2 )
   {
      guiRaise( ctx, "GUILISTVIEW:ADDCOLUMN" );
      return 0;
   }

   text = guiText( ctx, title, "GUILISTVIEW:ADDCOLUMN" );
   if( text == NULL )
      return 0;

   memset( &column, 0, sizeof( column ) );
   column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
   column.fmt = formats[align];
   column.cx = guiScale( width, GetDpiForWindow( window ) );
   column.pszText = text;
   index = guiSend( window, LVM_INSERTCOLUMNW, ( WPARAM )guiListViewColumnCount( window ), ( LPARAM )&column );
   xfree( text );
   if( index < 0 )
   {
      guiRaiseWin32( ctx, "LVM_INSERTCOLUMNW", ERROR_NOT_ENOUGH_MEMORY );
      return 0;
   }

   return ( int )index + 1;
}

/* Set the text of a cell, row and column counted from 0 */
static int listViewSetText( CALL_CTX *ctx, HWND window, int row, int column, const ITEM *value,
                            const char *operation )
{
   wchar_t *text = guiText( ctx, value, operation );
   LVITEMW item;
   LRESULT done;

   if( text == NULL )
      return 0;

   memset( &item, 0, sizeof( item ) );
   item.iSubItem = column;
   item.pszText = text;
   done = guiSend( window, LVM_SETITEMTEXTW, ( WPARAM )row, ( LPARAM )&item );
   xfree( text );

   return done != 0;
}

/* Append a row with the texts of its first columns; returns its number, 0 with an error raised */
int guiListViewAddRow( CALL_CTX *ctx, HWND window, const ITEM *values )
{
   const int columns = guiListViewColumnCount( window );
   int64_t length = 0, i;
   wchar_t *text;
   LVITEMW item;
   LRESULT index;

   if( values != NULL && IS_ARRAY( values ) )
      length = ArrayLen( values );

   for( i = 1; i <= length; ++i )
   {
      if( !IS_STRING( ArrayGetItemPtr( values, ( size_t )i ) ) )
         length = 0;
   }

   if( length == 0 || length > columns )
   {
      guiRaise( ctx, "GUILISTVIEW:ADDROW" );
      return 0;
   }

   text = guiText( ctx, ArrayGetItemPtr( values, 1 ), "GUILISTVIEW:ADDROW" );
   if( text == NULL )
      return 0;

   memset( &item, 0, sizeof( item ) );
   item.mask = LVIF_TEXT;
   item.iItem = guiListViewCount( window );
   item.pszText = text;
   index = guiSend( window, LVM_INSERTITEMW, 0, ( LPARAM )&item );
   xfree( text );
   if( index < 0 )
   {
      guiRaiseWin32( ctx, "LVM_INSERTITEMW", ERROR_NOT_ENOUGH_MEMORY );
      return 0;
   }

   for( i = 2; i <= length; ++i )
   {
      const ITEM *value = ArrayGetItemPtr( values, ( size_t )i );

      if( !listViewSetText( ctx, window, ( int )index, ( int )i - 1, value, "GUILISTVIEW:ADDROW" ) )
         return 0;
   }

   return ( int )index + 1;
}

/* Whether a cell, counted from 1, exists; an error is raised when it does not */
static int listViewCellValid( CALL_CTX *ctx, HWND window, int row, int column, const char *operation )
{
   if( row < 1 || row > guiListViewCount( window ) || column < 1 || column > guiListViewColumnCount( window ) )
   {
      guiRaise( ctx, operation );
      return 0;
   }

   return 1;
}

/* Return the text of a cell */
void guiListViewCell( CALL_CTX *ctx, HWND window, int row, int column )
{
   size_t capacity = 256, size;
   wchar_t *buffer;
   LVITEMW item;
   LRESULT length;
   char *text;

   if( !listViewCellValid( ctx, window, row, column, "GUILISTVIEW:CELL" ) )
      return;

   for( ;; )
   {
      buffer = ( wchar_t * )xgrabArray( capacity, sizeof( wchar_t ) );
      memset( &item, 0, sizeof( item ) );
      item.iSubItem = column - 1;
      item.pszText = buffer;
      item.cchTextMax = ( int )capacity;
      length = SendMessageW( window, LVM_GETITEMTEXTW, ( WPARAM )( row - 1 ), ( LPARAM )&item );
      if( ( size_t )length < capacity - 1 )
         break;

      xfree( buffer );
      capacity *= 2;
   }

   text = utf16ToUtf8Alloc( ( const uint16_t * )buffer, ( size_t )length, &size );
   xfree( buffer );
   retclen_buffer( ctx, text, size );
}

/* Set the text of a cell */
void guiListViewSetCell( CALL_CTX *ctx, HWND window, int row, int column, const ITEM *text )
{
   if( listViewCellValid( ctx, window, row, column, "GUILISTVIEW:SETCELL" ) )
      listViewSetText( ctx, window, row - 1, column - 1, text, "GUILISTVIEW:SETCELL" );
}

/* Delete a row */
void guiListViewDelete( CALL_CTX *ctx, HWND window, int row )
{
   if( row < 1 || row > guiListViewCount( window ) )
      guiRaise( ctx, "GUILISTVIEW:DELETE" );
   else
      guiSend( window, LVM_DELETEITEM, ( WPARAM )( row - 1 ), 0 );
}

/* Delete all rows */
void guiListViewClear( HWND window )
{
   guiSend( window, LVM_DELETEALLITEMS, 0, 0 );
}

/* The selected row, 0 for none */
int guiListViewSelected( HWND window )
{
   return ( int )SendMessageW( window, LVM_GETNEXTITEM, ( WPARAM )-1, LVNI_SELECTED ) + 1;
}

/* Select a row, 0 for none; OnSelect does not run */
void guiListViewSetSelected( CALL_CTX *ctx, HWND window, int row )
{
   LVITEMW item;

   if( row < 0 || row > guiListViewCount( window ) )
   {
      guiRaise( ctx, "GUILISTVIEW:SELECTED" );
      return;
   }

   memset( &item, 0, sizeof( item ) );
   item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
   guiQuiet = 1;
   guiSend( window, LVM_SETITEMSTATE, ( WPARAM )-1, ( LPARAM )&item );
   if( row > 0 )
   {
      item.state = LVIS_SELECTED | LVIS_FOCUSED;
      guiSend( window, LVM_SETITEMSTATE, ( WPARAM )( row - 1 ), ( LPARAM )&item );
      guiSend( window, LVM_ENSUREVISIBLE, ( WPARAM )( row - 1 ), FALSE );
   }

   guiQuiet = 0;
}
