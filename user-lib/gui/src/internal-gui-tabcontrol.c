/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-tabcontrol.c
 *
 */

#include <string.h>
#include "internal-gui.h"

/* ---------------------------------------------------------------------------------------------
   Tab controls
   --------------------------------------------------------------------------------------------- */

/* Add a page to a tab control and create its window object */
void guiTabAddPage( CALL_CTX *ctx, HWND tab, const ITEM *title, ITEM *page )
{
   const int count = ( int )SendMessageW( tab, TCM_GETITEMCOUNT, 0, 0 );
   wchar_t *text = guiText( ctx, title, "GUITABCONTROL:ADDPAGE" );
   TCITEMW item;
   LRESULT index;

   if( text == NULL )
      return;

   memset( &item, 0, sizeof( item ) );
   item.mask = TCIF_TEXT;
   item.pszText = text;
   index = guiSend( tab, TCM_INSERTITEMW, ( WPARAM )count, ( LPARAM )&item );
   xfree( text );
   if( index < 0 )
   {
      guiRaiseWin32( ctx, "TCM_INSERTITEMW", ERROR_NOT_ENOUGH_MEMORY );
      return;
   }

   guiWindowSend( ctx, page, ctx->self, title, 10, 10, GUI_WINDOW_PAGE, count + 1 );
   guiTabRefresh( tab );
}

/* Place the pages again and show the selected one */
void guiTabRefresh( HWND tab )
{
   callbackEnterDll();
   guiTabLayout( tab, 1 );
   callbackLeaveDll();
   callbackRaisePending();
}

/* Return the object of the page nIndex */
void guiTabPage( CALL_CTX *ctx, HWND tab, int index )
{
   GUI_TABS tabs;
   const ITEM *object;

   memset( &tabs, 0, sizeof( tabs ) );
   tabs.tab = tab;
   tabs.selected = index;
   tabs.find = 1;
   EnumChildWindows( tab, guiTabPageEnum, ( LPARAM )&tabs );
   object = IIF( tabs.found != NULL, ( const ITEM * )GetWindowLongPtrW( tabs.found, GWLP_USERDATA ), NULL );
   if( object == NULL )
      guiRaise( ctx, "GUITABCONTROL:PAGE" );
   else
      ItemReturn( ctx, object );
}

/* The number of pages */
int guiTabCount( HWND tab )
{
   return ( int )SendMessageW( tab, TCM_GETITEMCOUNT, 0, 0 );
}

/* The selected page, from 1 */
int guiTabSelected( HWND tab )
{
   return ( int )SendMessageW( tab, TCM_GETCURSEL, 0, 0 ) + 1;
}

/* Select a page */
void guiTabSelect( CALL_CTX *ctx, HWND tab, int index )
{
   if( index < 1 || index > guiTabCount( tab ) )
   {
      guiRaise( ctx, "GUITABCONTROL:SELECTED" );
      return;
   }

   guiSend( tab, TCM_SETCURSEL, ( WPARAM )( index - 1 ), 0 );
   guiTabRefresh( tab );
}
