/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-statusbar.c
 *
 */

#include "internal-gui.h"

/* ---------------------------------------------------------------------------------------------
   Status bars
   --------------------------------------------------------------------------------------------- */

/* gui_StatusBar():New(): a status bar at the bottom of the window */
void guiStatusBarNew( CALL_CTX *ctx )
{
   guiControlSend( ctx, GUI_STATUSBAR, 2, 0, 0, 0, 0 );
}

/* The text of a panel with its border; NULL keeps the text the panel has */
void guiStatusSetText( HWND status, int index, int style, const wchar_t *text )
{
   wchar_t *current = NULL;

   if( text == NULL )
   {
      size_t length = LOWORD( SendMessageW( status, SB_GETTEXTLENGTHW, ( WPARAM )index, 0 ) );

      current = ( wchar_t * )xgrab( ( length + 1 ) * sizeof( wchar_t ) );
      current[0] = L'\0';
      SendMessageW( status, SB_GETTEXTW, ( WPARAM )index, ( LPARAM )current );
   }

   SendMessageW( status, SB_SETTEXTW, ( WPARAM )( index | style ), ( LPARAM )IIF( text != NULL, text, current ) );
   xfree( current );
}

/* Add a panel; width 0 shares the rest of the bar; returns the number of panels, 0 with an error raised */
int guiStatusBarAdd( CALL_CTX *ctx, HWND status, int width, const ITEM *text, int raised )
{
   GUI_STATUS *parts = guiStatusOf( status );
   wchar_t *label = NULL;

   if( width < 0 || ( parts != NULL && parts->count >= 255 ) )
   {
      guiRaise( ctx, "GUISTATUSBAR:ADD" );
      return 0;
   }

   if( text != NULL && !IS_NIL( text ) )
   {
      label = guiText( ctx, text, "GUISTATUSBAR:ADD" );
      if( label == NULL )
         return 0;
   }

   parts = guiStatusParts( status );
   parts->widths = ( int * )xrealloc( parts->widths, ( parts->count + 1 ) * sizeof( int ) );
   parts->styles = ( int * )xrealloc( parts->styles, ( parts->count + 1 ) * sizeof( int ) );
   parts->widths[parts->count] = width;
   parts->styles[parts->count] = IIF( raised, SBT_POPOUT, 0 );
   ++parts->count;
   callbackEnterDll();
   guiStatusLayout( status );
   guiStatusSetText( status, ( int )parts->count - 1, parts->styles[parts->count - 1], label );
   callbackLeaveDll();
   xfree( label );
   callbackRaisePending();

   return ( int )parts->count;
}

/* Set the text of a panel, counted from 1 */
void guiStatusBarSetText( CALL_CTX *ctx, HWND status, int panel, const ITEM *text )
{
   const GUI_STATUS *parts = guiStatusOf( status );
   int own = parts != NULL && parts->count > 0;
   size_t panels = IIF( own, parts->count, 1 );
   wchar_t *label;
   int style;

   if( panel < 1 || ( size_t )panel > panels )
   {
      guiRaise( ctx, "GUISTATUSBAR:SETTEXT" );
      return;
   }

   label = guiText( ctx, text, "GUISTATUSBAR:SETTEXT" );
   if( label == NULL )
      return;

   style = IIF( own, parts->styles[panel - 1], 0 );
   callbackEnterDll();
   guiStatusSetText( status, panel - 1, style, label );
   callbackLeaveDll();
   xfree( label );
   callbackRaisePending();
}
