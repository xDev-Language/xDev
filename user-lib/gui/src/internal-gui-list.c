/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-list.c
 *
 */

#include "internal-gui.h"

/* The messages of a list box or of a combo box for the same operations */
typedef struct
{
   UINT add, reset, count, getSelection, setSelection, textLength, text;
} GUI_LIST_MESSAGES;

static const GUI_LIST_MESSAGES listBoxMessages = { LB_ADDSTRING, LB_RESETCONTENT, LB_GETCOUNT, LB_GETCURSEL,
                                                        LB_SETCURSEL, LB_GETTEXTLEN, LB_GETTEXT };
static const GUI_LIST_MESSAGES comboBoxMessages = { CB_ADDSTRING, CB_RESETCONTENT, CB_GETCOUNT, CB_GETCURSEL,
                                                        CB_SETCURSEL, CB_GETLBTEXTLEN, CB_GETLBTEXT };

/* ---------------------------------------------------------------------------------------------
   Lists
   --------------------------------------------------------------------------------------------- */

/* The messages of a combo box or of a list box */
static const GUI_LIST_MESSAGES *listMessages( HWND window )
{
   return IIF( guiHasClass( window, L"ComboBox" ), &comboBoxMessages, &listBoxMessages );
}

/* Add an item to a list; returns its number, 0 with an error raised */
int guiListAdd( CALL_CTX *ctx, HWND window, const ITEM *text )
{
   wchar_t *wide = guiText( ctx, text, "GUILISTBOX:ADD" );
   LRESULT index;

   if( wide == NULL )
      return 0;

   index = guiSend( window, listMessages( window )->add, 0, ( LPARAM )wide );
   xfree( wide );
   if( index < 0 )
   {
      guiRaiseWin32( ctx, "GUILISTBOX:ADD", ERROR_NOT_ENOUGH_MEMORY );
      return 0;
   }

   return ( int )index + 1;
}

/* Remove all items of a list */
void guiListClear( HWND window )
{
   guiSend( window, listMessages( window )->reset, 0, 0 );
}

/* The number of items of a list */
int guiListCount( HWND window )
{
   return ( int )SendMessageW( window, listMessages( window )->count, 0, 0 );
}

/* The selected item of a list, 0 for none */
int guiListSelected( HWND window )
{
   return ( int )SendMessageW( window, listMessages( window )->getSelection, 0, 0 ) + 1;
}

/* Select an item of a list, 0 for none */
void guiListSetSelected( CALL_CTX *ctx, HWND window, int index )
{
   if( index < 0 || index > guiListCount( window ) )
      guiRaise( ctx, "GUILISTBOX:SELECTED" );
   else
      guiSend( window, listMessages( window )->setSelection, ( WPARAM )( index - 1 ), 0 );
}

/* Return the text of an item of a list */
void guiListItem( CALL_CTX *ctx, HWND window, int index )
{
   const GUI_LIST_MESSAGES *messages = listMessages( window );
   LRESULT length;
   wchar_t *wide;
   size_t size;
   char *text;

   if( index < 1 || index > guiListCount( window ) )
   {
      guiRaise( ctx, "GUILISTBOX:ITEM" );
      return;
   }

   length = SendMessageW( window, messages->textLength, ( WPARAM )( index - 1 ), 0 );
   wide = ( wchar_t * )xgrabArray( ( size_t )IIF( length < 0, 0, length ) + 1, sizeof( wchar_t ) );
   length = SendMessageW( window, messages->text, ( WPARAM )( index - 1 ), ( LPARAM )wide );
   text = utf16ToUtf8Alloc( ( const uint16_t * )wide, ( size_t )IIF( length < 0, 0, length ), &size );
   xfree( wide );
   retclen_buffer( ctx, text, size );
}
