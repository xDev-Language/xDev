/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-treeview.c
 *
 */

#include <string.h>
#include "internal-gui.h"

/* ---------------------------------------------------------------------------------------------
   Tree views
   --------------------------------------------------------------------------------------------- */

/* The tree item of a value; an error is raised for another value */
static HTREEITEM treeItem( CALL_CTX *ctx, const ITEM *item, const char *operation )
{
   HTREEITEM handle = IIF( item != NULL && IS_POINTER( item ), ( HTREEITEM )ItemGetPtr( item ), NULL );

   if( handle == NULL )
      guiRaise( ctx, operation );

   return handle;
}

/* Add an item under the parent item or at the root; returns the item */
void guiTreeAdd( CALL_CTX *ctx, HWND window, const ITEM *text, const ITEM *parent )
{
   HTREEITEM parentItem = TVI_ROOT;
   HTREEITEM added;
   TVINSERTSTRUCTW insert;
   wchar_t *wide;

   if( parent != NULL && !IS_NIL( parent ) )
   {
      parentItem = treeItem( ctx, parent, "GUITREEVIEW:ADD" );
      if( parentItem == NULL )
         return;
   }

   wide = guiText( ctx, text, "GUITREEVIEW:ADD" );
   if( wide == NULL )
      return;

   memset( &insert, 0, sizeof( insert ) );
   insert.hParent = parentItem;
   insert.hInsertAfter = TVI_LAST;
   insert.item.mask = TVIF_TEXT;
   insert.item.pszText = wide;
   added = ( HTREEITEM )guiSend( window, TVM_INSERTITEMW, 0, ( LPARAM )&insert );
   xfree( wide );
   if( added == NULL )
      guiRaiseWin32( ctx, "TVM_INSERTITEMW", ERROR_NOT_ENOUGH_MEMORY );
   else
      retptr( ctx, added );
}

/* Return the text of an item */
void guiTreeText( CALL_CTX *ctx, HWND window, const ITEM *item )
{
   enum { TEXT_CAPACITY = 1024 };
   HTREEITEM handle = treeItem( ctx, item, "GUITREEVIEW:ITEMTEXT" );
   wchar_t buffer[TEXT_CAPACITY];
   TVITEMW data;
   size_t size;
   char *text;

   if( handle == NULL )
      return;

   memset( &data, 0, sizeof( data ) );
   data.mask = TVIF_TEXT | TVIF_HANDLE;
   data.hItem = handle;
   data.pszText = buffer;
   data.cchTextMax = TEXT_CAPACITY;
   if( !SendMessageW( window, TVM_GETITEMW, 0, ( LPARAM )&data ) )
   {
      guiRaise( ctx, "GUITREEVIEW:ITEMTEXT" );
      return;
   }

   text = utf16ToUtf8Alloc( ( const uint16_t * )buffer, wcslen( buffer ), &size );
   retclen_buffer( ctx, text, size );
}

/* Set the text of an item */
void guiTreeSetText( CALL_CTX *ctx, HWND window, const ITEM *item, const ITEM *text )
{
   HTREEITEM handle = treeItem( ctx, item, "GUITREEVIEW:SETITEMTEXT" );
   wchar_t *wide;
   TVITEMW data;
   LRESULT done;

   if( handle == NULL )
      return;

   wide = guiText( ctx, text, "GUITREEVIEW:SETITEMTEXT" );
   if( wide == NULL )
      return;

   memset( &data, 0, sizeof( data ) );
   data.mask = TVIF_TEXT | TVIF_HANDLE;
   data.hItem = handle;
   data.pszText = wide;
   done = guiSend( window, TVM_SETITEMW, 0, ( LPARAM )&data );
   xfree( wide );
   if( !done )
      guiRaise( ctx, "GUITREEVIEW:SETITEMTEXT" );
}

/* Expand or collapse an item */
void guiTreeExpand( CALL_CTX *ctx, HWND window, const ITEM *item, int expand )
{
   HTREEITEM handle = treeItem( ctx, item, IIF( expand, "GUITREEVIEW:EXPAND", "GUITREEVIEW:COLLAPSE" ) );

   if( handle != NULL )
      guiSend( window, TVM_EXPAND, IIF( expand, TVE_EXPAND, TVE_COLLAPSE ), ( LPARAM )handle );
}

/* Return the selected item, NIL for none */
void guiTreeSelected( CALL_CTX *ctx, HWND window )
{
   HTREEITEM handle = ( HTREEITEM )SendMessageW( window, TVM_GETNEXTITEM, TVGN_CARET, 0 );

   if( handle != NULL )
      retptr( ctx, handle );
}

/* Select an item, NIL for none */
void guiTreeSelect( CALL_CTX *ctx, HWND window, const ITEM *item )
{
   HTREEITEM handle = NULL;

   if( item != NULL && !IS_NIL( item ) )
   {
      handle = treeItem( ctx, item, "GUITREEVIEW:SELECTED" );
      if( handle == NULL )
         return;
   }

   if( !guiSend( window, TVM_SELECTITEM, TVGN_CARET, ( LPARAM )handle ) && handle != NULL )
      guiRaise( ctx, "GUITREEVIEW:SELECTED" );
}

/* Delete all items */
void guiTreeClear( HWND window )
{
   guiSend( window, TVM_DELETEITEM, 0, ( LPARAM )TVI_ROOT );
}

/* The number of items */
int guiTreeCount( HWND window )
{
   return ( int )SendMessageW( window, TVM_GETCOUNT, 0, 0 );
}
