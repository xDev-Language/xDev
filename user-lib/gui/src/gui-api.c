/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: gui-api.c
 *
 */

#include "internal-gui.h"

/* ---------------------------------------------------------------------------------------------
   guiWindow
   --------------------------------------------------------------------------------------------- */

// Create a hidden window with a client area of nWidth x nHeight logical pixels (default 640 x 480)
// guiWindow():New( [cTitle], [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUIWINDOW_NEW )
{
   guiWindowNew( ctx );
}

// Show the window
// oWindow:Show() --> self
FUNC_STATIC( GUIWINDOW_SHOW )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:SHOW" );

   if( window != NULL )
   {
      guiShow( window, 1 );
      guiReturnSelf( ctx );
   }
}

// Hide the window without closing it
// oWindow:Hide() --> self
FUNC_STATIC( GUIWINDOW_HIDE )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:HIDE" );

   if( window != NULL )
   {
      guiShow( window, 0 );
      guiReturnSelf( ctx );
   }
}

// Close the window and its controls without calling OnClose()
// oWindow:Close() --> NIL
FUNC_STATIC( GUIWINDOW_CLOSE )
{
   const ITEM *handle = objDataSlot( ctx, 1 );
   HWND window = IIF( handle != NULL, ( HWND )ItemGetPtr( handle ), NULL );

   if( window != NULL && IsWindow( window ) )
      guiDestroy( window );
}

// Called when the user closes the window; return .F. to keep it open
// oWindow:OnClose() --> lClose
FUNC_STATIC( GUIWINDOW_ONCLOSE )
{
   retl( ctx, 1 );
}

// Called after the client area changed its size (logical pixels)
// oWindow:OnResize( nWidth, nHeight ) --> NIL
FUNC_STATIC( GUIWINDOW_ONRESIZE )
{
}

// Called for a key pressed while the window has the focus (Windows virtual key code)
// oWindow:OnKey( nKey ) --> NIL
FUNC_STATIC( GUIWINDOW_ONKEY )
{
}

// Called for a menu command; runs the action of guiMenu:Add() with the window as its parameter
// oWindow:OnMenu( nId ) --> NIL
FUNC_STATIC( GUIWINDOW_ONMENU )
{
   guiWindowRunMenu( ctx, parni( ctx, 1 ) );
}

// Make the commands with bWhen of a menu that opens active or grey (internal)
// GUI_EVENT_MENUWHEN of oWindow( nMenu ) --> NIL
FUNC_STATIC( GUIWINDOW_MENUWHEN )
{
   guiWindowMenuWhen( ctx, ( HMENU )( intptr_t )parnint( ctx, 1 ) );
}

// Return the menu bar of the window
// oWindow:menu --> oMenu
FUNC_STATIC( GUIWINDOW_GETMENU )
{
   const ITEM *menu = objDataSlot( ctx, 2 );

   if( menu != NULL )
      ItemReturn( ctx, menu );
}

// Set the menu bar; the window grows so that the client area keeps its size
// oWindow:menu := oMenu
FUNC_STATIC( GUIWINDOW_SETMENU )
{
   const ITEM *value = paritem( ctx, 1 );
   ITEM *slot = objDataSlot( ctx, 2 );
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:MENU" );
   HMENU menu;

   if( window == NULL || slot == NULL || ( menu = guiObjectMenu( ctx, value, "GUIWINDOW:MENU" ) ) == NULL )
      return;

   guiWindowSetMenu( ctx, window, menu );
   ItemCopy( slot, value );
   ItemReturn( ctx, value );
}

// Return the title of the window
// oWindow:title --> cTitle
FUNC_STATIC( GUIWINDOW_GETTITLE )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:TITLE" );

   if( window != NULL )
      guiReturnWindowText( ctx, window );
}

// Set the title of the window
// oWindow:title := cTitle
FUNC_STATIC( GUIWINDOW_SETTITLE )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:TITLE" );

   if( window != NULL )
   {
      guiSetText( ctx, window, paritem( ctx, 1 ) );
      ItemReturn( ctx, paritem( ctx, 1 ) );
   }
}

// Return .T. when the user may drag the size of the window
// oWindow:sizable --> lSizable
FUNC_STATIC( GUIWINDOW_GETSIZABLE )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:SIZABLE" );

   if( window != NULL )
      retl( ctx, guiWindowSizable( window ) );
}

// Let the user drag the size of the window and show it on the full screen; the controls follow their anchors
// oWindow:sizable := lSizable
FUNC_STATIC( GUIWINDOW_SETSIZABLE )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:SIZABLE" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIWINDOW:SIZABLE" );
      return;
   }

   guiWindowSetSizable( window, parl( ctx, 1 ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Return the width of the client area (logical pixels)
// oWindow:width --> nWidth
FUNC_STATIC( GUIWINDOW_GETWIDTH )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:WIDTH" );

   if( window != NULL )
      retni( ctx, guiClientSize( window, GUI_WIDTH ) );
}

// Set the width of the client area (logical pixels)
// oWindow:width := nWidth
FUNC_STATIC( GUIWINDOW_SETWIDTH )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:WIDTH" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIWINDOW:WIDTH" );
      return;
   }

   guiSetClientSize( ctx, window, GUI_WIDTH, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the height of the client area (logical pixels)
// oWindow:height --> nHeight
FUNC_STATIC( GUIWINDOW_GETHEIGHT )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:HEIGHT" );

   if( window != NULL )
      retni( ctx, guiClientSize( window, GUI_HEIGHT ) );
}

// Set the height of the client area (logical pixels)
// oWindow:height := nHeight
FUNC_STATIC( GUIWINDOW_SETHEIGHT )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:HEIGHT" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIWINDOW:HEIGHT" );
      return;
   }

   guiSetClientSize( ctx, window, GUI_HEIGHT, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the menu shown when the user right-clicks the window, NIL when it has none
// oWindow:contextMenu --> oMenu
FUNC_STATIC( GUIWINDOW_GETCONTEXTMENU )
{
   const ITEM *menu = objDataSlot( ctx, 3 );

   if( menu != NULL )
      ItemReturn( ctx, menu );
}

// Set the context menu, a guiMenu():New( .T. ); controls without their own one show it too; NIL removes it
// oWindow:contextMenu := oMenu
FUNC_STATIC( GUIWINDOW_SETCONTEXTMENU )
{
   guiSetContextMenu( ctx, 3, "GUIWINDOW:CONTEXTMENU" );
}

// Center the window over its owner, or on the screen when it has none
// oWindow:Center() --> self
FUNC_STATIC( GUIWINDOW_CENTER )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:CENTER" );

   if( window != NULL )
   {
      guiCenter( window );
      guiReturnSelf( ctx );
   }
}

// Set the icon of the title bar and of the taskbar from the .ico file cFile; without it the window has
// the icon of the program
// oWindow:SetIcon( cFile ) --> self
FUNC_STATIC( GUIWINDOW_SETICON )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:SETICON" );

   if( window != NULL )
   {
      guiWindowSetIcon( ctx, window, paritem( ctx, 1 ) );
      guiReturnSelf( ctx );
   }
}

// Return the color of the window (0xRRGGBB), NIL for the system color
// oWindow:background --> nColor
FUNC_STATIC( GUIWINDOW_GETBACKGROUND )
{
   guiWindowColor( ctx, GUI_COLOR_BACKGROUND );
}

// Paint the window and its labels, frames and check boxes with nColor; NIL returns to the system color
// oWindow:background := nColor
FUNC_STATIC( GUIWINDOW_SETBACKGROUND )
{
   guiWindowSetColor( ctx, GUI_COLOR_BACKGROUND );
}

// Return the text color of labels, frames and check boxes, NIL for the system color
// oWindow:foreground --> nColor
FUNC_STATIC( GUIWINDOW_GETFOREGROUND )
{
   guiWindowColor( ctx, GUI_COLOR_FOREGROUND );
}

// Set the text color of labels, frames and check boxes; edit fields keep their own colors
// oWindow:foreground := nColor
FUNC_STATIC( GUIWINDOW_SETFOREGROUND )
{
   guiWindowSetColor( ctx, GUI_COLOR_FOREGROUND );
}

// Create the Windows window for the object (internal, called by New() of guiWindow and guiDialog)
// GUI_EVENT_CREATE of oWindow( oOwner, cTitle, nWidth, nHeight, lDialog ) --> self
FUNC_STATIC( GUIWINDOW_CREATE )
{
   guiWindowCreate( ctx );
}

// Release the window handle and the menu bar after the window was destroyed (internal)
// GUI_EVENT_DETACH of oWindow() --> NIL
FUNC_STATIC( GUIWINDOW_DETACH )
{
   guiWindowDetach( ctx );
}

// Run bAction, which receives the window, when cKey is pressed in the window or in one of its controls,
// as SetKey(); cKey is written as in guiMenu ("PgDn", "Esc", "Enter", "Ctrl+S"); NIL removes
// the key; it comes before the shortcuts of the menu and of the toolbars; returns the previous block
// oWindow:SetKey( cKey, [bAction] ) --> bPrevious
FUNC_STATIC( GUIWINDOW_SETKEY )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:SETKEY" );

   if( window != NULL )
      guiWindowSetKey( ctx, window, objDataSlot( ctx, 4 ) );
}

// Move the focus to the next control in the order of Tab, with lPrevious to the previous one
// oWindow:FocusNext( [lPrevious] ) --> self
FUNC_STATIC( GUIWINDOW_FOCUSNEXT )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:FOCUSNEXT" );

   if( window != NULL )
   {
      guiWindowFocusNext( window, parldef( ctx, 1, 0 ) );
      guiReturnSelf( ctx );
   }
}

// Let the user fill the edit fields of the window, as ReadModal(): they are editable only during
// ReadModal(), tables, toolbars and the menu wait; Enter goes to the next field, Enter on the last field and
// PgDn or PgUp end with .T. after OnValid of the field, Esc ends with .F.; the program waits for the end;
// LastKey() gives then K_ESC, K_PGDN, K_PGUP or K_ENTER; with GetList, an array of edit fields, check boxes and
// radio buttons as GetList of ReadModal(), only these fields take part, in this order (Space changes a check box
// or a radio button, Enter goes on); nGet is the field of GetList the editing starts in,
// without it the first field seen
// oWindow:ReadModal( [GetList], [nGet] ) --> lSaved
FUNC_STATIC( GUIWINDOW_READMODAL )
{
   HWND window = guiSelfHandle( ctx, "GUIWINDOW:READMODAL" );
   const ITEM *list = paritem( ctx, 1 );
   HWND *gets = NULL;
   size_t count = 0, i;
   int saved;

   if( window == NULL )
      return;

   if( list != NULL && !IS_NIL( list ) )
   {
      if( !IS_ARRAY( list ) )
      {
         guiRaise( ctx, "GUIWINDOW:READMODAL" );
         return;
      }

      count = ArrayLen( list );
      gets = ( HWND * )xgrabArray( count + 1, sizeof( HWND ) );
      for( i = 0; i < count; ++i )
      {
         if( ( gets[i] = guiObjectControl( ctx, ArrayGetItemPtr( list, i + 1 ), "GUIWINDOW:READMODAL" ) ) == NULL )
         {
            xfree( gets );
            return;
         }
      }
   }

   callbackEnterDll();
   saved = guiWindowRead( window, gets, count, IIF( ARG_ISNUM( ctx, 2 ), parni( ctx, 2 ), 0 ) );
   callbackLeaveDll();
   callbackRaisePending();
   xfree( gets );
   retl( ctx, saved );
}

// End the running ReadModal() as PgDn ( lSave .T., default ) or Esc ( .F. ), e.g. from the buttons Save and Cancel
// oWindow:EndRead( [lSave] ) --> self
FUNC_STATIC( GUIWINDOW_ENDREAD )
{
   if( !ARG_ISNIL( ctx, 1 ) && !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIWINDOW:ENDREAD" );
      return;
   }

   guiWindowEndRead( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), 1 ) );
   guiReturnSelf( ctx );
}

// A control of the window, also on its pages and panels, by the :name given to it: oWindow:NIP is the control
// with :name "NIP"; a message the window does not know otherwise raises the usual error
// oWindow:<cName> --> oControl
FUNC_STATIC( GUIWINDOW_ONERROR )
{
   ITEM message __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM arguments __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window;

   if( !objOnErrorInfo( ctx, ctx->result, &message, &arguments ) )
      return;

   window = guiSelfHandle( ctx, "GUIWINDOW:ONERROR" );
   if( window == NULL )
      return;

   if( !guiWindowControl( ctx, window, ItemGetCPtr( &message ) ) )
      errorRaiseNamed( ctx->result, 1004, ItemGetCPtr( &message ) );
}

// Run the block of key nKey of SetKey() (internal)
// GUI_EVENT_KEY of oWindow( nKey ) --> NIL
FUNC_STATIC( GUIWINDOW_KEY )
{
   const ITEM *blocks = objDataSlot( ctx, 4 );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[1];

   if( blocks == NULL || !IS_ARRAY( blocks ) || parni( ctx, 1 ) < 1 )
      return;

   if( !ArrayGet( blocks, ( size_t )parni( ctx, 1 ), &block ) || !IS_BLOCK( &block ) )
      return;

   args[0] = ( ARG ){ ctx->self, 0 };
   evalBlock( ctx, &result, &block, 1, args );
}

// Top-level window; window events are methods overridden in a subclass
// guiWindow() --> oWindow
FUNC( GUIWINDOW )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 4, "GUIWINDOW" );

      // Instance variables
      clsAddData( class, "HANDLE", 1 );
      clsAddData( class, "MENUBAR", 2 );
      clsAddData( class, "POPUPMENU", 3 );
      clsAddData( class, "KEYBLOCKS", 4 );

      clsSetScope( class, "HANDLE",           OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsSetScope( class, "MENUBAR",          OO_CLSTP_HIDDEN );
      clsSetScope( class, "POPUPMENU",        OO_CLSTP_HIDDEN );
      clsSetScope( class, "KEYBLOCKS",        OO_CLSTP_HIDDEN );

      // Methods
      clsAdd( class, "NEW",                   FUNCNAME( GUIWINDOW_NEW ) );

      clsAdd( class, "SETKEY",                FUNCNAME( GUIWINDOW_SETKEY ) );
      clsAdd( class, "FOCUSNEXT",             FUNCNAME( GUIWINDOW_FOCUSNEXT ) );
      clsAdd( class, "READMODAL",             FUNCNAME( GUIWINDOW_READMODAL ) );
      clsAdd( class, "ENDREAD",               FUNCNAME( GUIWINDOW_ENDREAD ) );
      clsAdd( class, "SHOW",                  FUNCNAME( GUIWINDOW_SHOW ) );
      clsAdd( class, "HIDE",                  FUNCNAME( GUIWINDOW_HIDE ) );
      clsAdd( class, "CLOSE",                 FUNCNAME( GUIWINDOW_CLOSE ) );
      clsAdd( class, "CENTER",                FUNCNAME( GUIWINDOW_CENTER ) );
      clsAdd( class, "SETICON",               FUNCNAME( GUIWINDOW_SETICON ) );
      clsAdd( class, "ONCLOSE",               FUNCNAME( GUIWINDOW_ONCLOSE ) );
      clsAdd( class, "ONRESIZE",              FUNCNAME( GUIWINDOW_ONRESIZE ) );
      clsAdd( class, "ONKEY",                 FUNCNAME( GUIWINDOW_ONKEY ) );
      clsAdd( class, "ONMENU",                FUNCNAME( GUIWINDOW_ONMENU ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "MENU",            FUNCNAME( GUIWINDOW_GETMENU ) );
      clsAddAssign( class, "MENU",            FUNCNAME( GUIWINDOW_SETMENU ) );
      clsAddAccess( class, "CONTEXTMENU",     FUNCNAME( GUIWINDOW_GETCONTEXTMENU ) );
      clsAddAssign( class, "CONTEXTMENU",     FUNCNAME( GUIWINDOW_SETCONTEXTMENU ) );
      clsAddAccess( class, "TITLE",           FUNCNAME( GUIWINDOW_GETTITLE ) );
      clsAddAssign( class, "TITLE",           FUNCNAME( GUIWINDOW_SETTITLE ) );
      clsAddAccess( class, "SIZABLE",         FUNCNAME( GUIWINDOW_GETSIZABLE ) );
      clsAddAssign( class, "SIZABLE",         FUNCNAME( GUIWINDOW_SETSIZABLE ) );
      clsAddAccess( class, "WIDTH",           FUNCNAME( GUIWINDOW_GETWIDTH ) );
      clsAddAssign( class, "WIDTH",           FUNCNAME( GUIWINDOW_SETWIDTH ) );
      clsAddAccess( class, "HEIGHT",          FUNCNAME( GUIWINDOW_GETHEIGHT ) );
      clsAddAssign( class, "HEIGHT",          FUNCNAME( GUIWINDOW_SETHEIGHT ) );
      clsAddAccess( class, "BACKGROUND",      FUNCNAME( GUIWINDOW_GETBACKGROUND ) );
      clsAddAssign( class, "BACKGROUND",      FUNCNAME( GUIWINDOW_SETBACKGROUND ) );
      clsAddAccess( class, "FOREGROUND",      FUNCNAME( GUIWINDOW_GETFOREGROUND ) );
      clsAddAssign( class, "FOREGROUND",      FUNCNAME( GUIWINDOW_SETFOREGROUND ) );

      // ON ERROR method
      clsAddOnError( class,                   FUNCNAME( GUIWINDOW_ONERROR ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_KEY, FUNCNAME( GUIWINDOW_KEY ) );
      guiHandlerAdd( class, GUI_EVENT_MENUWHEN, FUNCNAME( GUIWINDOW_MENUWHEN ) );
      guiHandlerAdd( class, GUI_EVENT_CREATE, FUNCNAME( GUIWINDOW_CREATE ) );
      guiHandlerAdd( class, GUI_EVENT_DETACH, FUNCNAME( GUIWINDOW_DETACH ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiPanel
   --------------------------------------------------------------------------------------------- */

// Create a panel for the controls of one part of a window, e.g. a module of the program; without nWidth
// and nHeight it fills the window between its toolbars and the status bar and follows its size;
// Close() removes the panel with all its controls
// guiPanel():New( oWindow, [nX], [nY], [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUIPANEL_NEW )
{
   guiPanelNew( ctx );
}

// Return the edges of the window the panel is attached to
// oPanel:anchor --> cAnchor
FUNC_STATIC( GUIPANEL_GETANCHOR )
{
   HWND window = guiSelfHandle( ctx, "GUIPANEL:ANCHOR" );

   if( window != NULL )
      guiGetAnchor( ctx, window );
}

// Attach a panel with its own size to edges of the window: L, T, R, B; opposite edges stretch it
// oPanel:anchor := cAnchor
FUNC_STATIC( GUIPANEL_SETANCHOR )
{
   HWND window = guiSelfHandle( ctx, "GUIPANEL:ANCHOR" );

   if( window != NULL )
   {
      guiSetAnchor( ctx, window, paritem( ctx, 1 ) );
      ItemReturn( ctx, paritem( ctx, 1 ) );
   }
}

// Child window holding controls; it has the colors, keys and focus order of a window
// guiPanel() --> oPanel
FUNC( GUIPANEL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIPANEL" );

      // Parent class
      clsAddParent( class, clsRequire( "GUIWINDOW", GUIWINDOW ) );

      // Methods
      clsAdd( class, "NEW",              FUNCNAME( GUIPANEL_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "ANCHOR", FUNCNAME( GUIPANEL_GETANCHOR ) );
      clsAddAssign( class, "ANCHOR", FUNCNAME( GUIPANEL_SETANCHOR ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiDialog
   --------------------------------------------------------------------------------------------- */

// Create a hidden dialog window centered over its owner (default size 400 x 300)
// guiDialog():New( [oOwner], [cTitle], [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUIDIALOG_NEW )
{
   guiDialogNew( ctx );
}

// Show the dialog, disable its owner and wait until the dialog is closed
// oDialog:ShowModal() --> nResult
FUNC_STATIC( GUIDIALOG_SHOWMODAL )
{
   ITEM *result = objDataSlot( ctx, 1 );
   HWND window = guiSelfHandle( ctx, "GUIDIALOG:SHOWMODAL" );

   if( window == NULL || result == NULL )
      return;

   ItemPutNI( result, 0 );
   guiDialogRun( ctx, window );
   ItemReturn( ctx, result );
}

// Close the dialog; ShowModal() returns nResult
// oDialog:EndDialog( nResult ) --> NIL
FUNC_STATIC( GUIDIALOG_ENDDIALOG )
{
   ITEM *result = objDataSlot( ctx, 1 );
   HWND window = guiSelfHandle( ctx, "GUIDIALOG:ENDDIALOG" );

   if( window == NULL || result == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIDIALOG:ENDDIALOG" );
      return;
   }

   ItemPutNI( result, parni( ctx, 1 ) );
   guiDestroy( window );
}

// Return the result of the dialog; 0 when the user closed it without EndDialog()
// oDialog:result --> nResult
FUNC_STATIC( GUIDIALOG_RESULT )
{
   const ITEM *result = objDataSlot( ctx, 1 );

   if( result != NULL )
      retni( ctx, ItemGetNI( result ) );
}

// Modal dialog window; members as in guiWindow
// guiDialog() --> oDialog
FUNC( GUIDIALOG )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUIDIALOG" );

      // Parent class
      clsAddParent( class, clsRequire( "GUIWINDOW", GUIWINDOW ) );

      // Instance variables
      clsAddData( class, "DIALOGRESULT", 1 );
      clsSetScope( class, "DIALOGRESULT", OO_CLSTP_HIDDEN );

      // Methods
      clsAdd( class, "NEW",                   FUNCNAME( GUIDIALOG_NEW ) );
      clsAdd( class, "SHOWMODAL",             FUNCNAME( GUIDIALOG_SHOWMODAL ) );
      clsAdd( class, "ENDDIALOG",             FUNCNAME( GUIDIALOG_ENDDIALOG ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "RESULT",          FUNCNAME( GUIDIALOG_RESULT ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiMenu
   --------------------------------------------------------------------------------------------- */

// Create an empty menu bar, or with lPopup .T. an empty context menu
// guiMenu():New( [lPopup] ) --> self
FUNC_STATIC( GUIMENU_NEW )
{
   ITEM *slot = objDataSlot( ctx, 1 );
   HMENU menu;

   if( !ARG_ISNIL( ctx, 1 ) && !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIMENU:NEW" );
      return;
   }

   menu = guiMenuCreate( ctx, ARG_ISLOG( ctx, 1 ) && parl( ctx, 1 ) );

   if( slot != NULL && menu != NULL )
   {
      ItemPutPtr( slot, menu );
      guiReturnSelf( ctx );
   }
}

// Add a drop-down menu with the given caption; cBitmap is a BMP picture of the item
// oMenu:AddMenu( cText, [cBitmap] ) --> oSubmenu
FUNC_STATIC( GUIMENU_ADDMENU )
{
   HMENU menu = guiObjectMenu( ctx, ctx->self, "GUIMENU:ADDMENU" );

   if( menu != NULL )
      guiMenuAddSubmenu( ctx, menu, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

// Add a command; the action runs with the window as its parameter; cShortcut such as "Ctrl+S" or "Shift+F5";
// cBitmap is a BMP picture shown at the left of the text; bWhen runs each time the menu opens and before the
// command runs: .F. makes the command grey and it cannot be chosen
// oMenu:Add( cText, [bAction], [cShortcut], [cBitmap], [bWhen] ) --> nId
FUNC_STATIC( GUIMENU_ADD )
{
   HMENU menu = guiObjectMenu( ctx, ctx->self, "GUIMENU:ADD" );
   const ITEM *image = paritem( ctx, 4 );
   const ITEM *when = paritem( ctx, 5 );
   int id;

   if( menu == NULL )
      return;

   id = guiMenuAdd( ctx, menu, paritem( ctx, 1 ), paritem( ctx, 2 ), paritem( ctx, 3 ), image, when );
   if( id != 0 )
      retni( ctx, id );
}

// Add a separator line
// oMenu:AddSeparator() --> self
FUNC_STATIC( GUIMENU_ADDSEPARATOR )
{
   HMENU menu = guiObjectMenu( ctx, ctx->self, "GUIMENU:ADDSEPARATOR" );

   if( menu != NULL )
   {
      guiMenuSeparator( ctx, menu );
      guiReturnSelf( ctx );
   }
}

// Turn a new menu object into a drop-down menu (internal)
// GUI_EVENT_POPUP of oMenu() --> self
FUNC_STATIC( GUIMENU_POPUP )
{
   ITEM *slot = objDataSlot( ctx, 1 );
   HMENU menu = guiMenuCreate( ctx, 1 );

   if( slot != NULL && menu != NULL )
   {
      ItemPutPtr( slot, menu );
      guiReturnSelf( ctx );
   }
}

// Menu bar or drop-down menu
// guiMenu() --> oMenu
FUNC( GUIMENU )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUIMENU" );

      // Instance variables
      clsAddData( class, "HANDLE", 1     );
      clsSetScope( class, "HANDLE",      OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );

      // Methods
      clsAdd( class, "NEW",              FUNCNAME( GUIMENU_NEW ) );
      clsAdd( class, "ADDMENU",          FUNCNAME( GUIMENU_ADDMENU ) );
      clsAdd( class, "ADD",              FUNCNAME( GUIMENU_ADD ) );
      clsAdd( class, "ADDSEPARATOR",     FUNCNAME( GUIMENU_ADDSEPARATOR ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_POPUP, FUNCNAME( GUIMENU_POPUP ) );
   }

   clsReturn( ctx, class );
}

// Draw the menus made from now on in the extended style, as SET MENUSTYLE EXTENDED: a strip with the pictures
// of nImageSize pixels (16 at the start) at the left of drop-down menus and a gradient under the menu bar;
// returns the previous setting
// guiMenuStyle( [lExtended], [nImageSize] ) --> lPrevious
FUNC( GUIMENUSTYLE )
{
   if( ( !ARG_ISNIL( ctx, 1 ) && !ARG_ISLOG( ctx, 1 ) ) || ( !ARG_ISNIL( ctx, 2 ) && !ARG_ISNUM( ctx, 2 ) ) )
   {
      guiRaise( ctx, "GUIMENUSTYLE" );
      return;
   }

   retl( ctx, guiMenuStyle( IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), 1 ), parnidef( ctx, 2, 0 ) ) );
}

/* ---------------------------------------------------------------------------------------------
   guiControl
   --------------------------------------------------------------------------------------------- */

// Move the keyboard focus to the control
// oControl:SetFocus() --> self
FUNC_STATIC( GUICONTROL_SETFOCUS )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:SETFOCUS" );

   if( window != NULL )
   {
      guiSetFocus( window );
      guiReturnSelf( ctx );
   }
}

// Return the text of the control; guiMemo separates lines with CR LF
// oControl:text --> cText
FUNC_STATIC( GUICONTROL_GETTEXT )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:TEXT" );

   if( window != NULL )
      guiReturnWindowText( ctx, window );
}

// Set the text of the control; guiMemo stores a single LF as CR LF
// oControl:text := cText
FUNC_STATIC( GUICONTROL_SETTEXT )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:TEXT" );

   if( window != NULL )
   {
      guiSetText( ctx, window, paritem( ctx, 1 ) );
      ItemReturn( ctx, paritem( ctx, 1 ) );
   }
}

// Return whether the control is visible
// oControl:visible --> lVisible
FUNC_STATIC( GUICONTROL_GETVISIBLE )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:VISIBLE" );

   if( window != NULL )
      retl( ctx, IsWindowVisible( window ) );
}

// Show or hide the control
// oControl:visible := lVisible
FUNC_STATIC( GUICONTROL_SETVISIBLE )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:VISIBLE" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICONTROL:VISIBLE" );
      return;
   }

   guiSetVisible( window, parl( ctx, 1 ) );
   retl( ctx, parl( ctx, 1 ) );
}

// Return whether the control is enabled
// oControl:enabled --> lEnabled
FUNC_STATIC( GUICONTROL_GETENABLED )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:ENABLED" );

   if( window != NULL )
      retl( ctx, IsWindowEnabled( window ) );
}

// Enable or disable the control
// oControl:enabled := lEnabled
FUNC_STATIC( GUICONTROL_SETENABLED )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:ENABLED" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICONTROL:ENABLED" );
      return;
   }

   guiSetEnabled( window, parl( ctx, 1 ) );
   retl( ctx, parl( ctx, 1 ) );
}

// Return the edges of the window the control is attached to ("LT" by default)
// oControl:anchor --> cAnchor
FUNC_STATIC( GUICONTROL_GETANCHOR )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:ANCHOR" );

   if( window != NULL )
      guiGetAnchor( ctx, window );
}

// Attach the control to edges of the window: L, T, R, B; opposite edges stretch the control
// oControl:anchor := cAnchor
FUNC_STATIC( GUICONTROL_SETANCHOR )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:ANCHOR" );

   if( window != NULL )
   {
      guiSetAnchor( ctx, window, paritem( ctx, 1 ) );
      ItemReturn( ctx, paritem( ctx, 1 ) );
   }
}

// Create the Windows control for the object (internal, called by New() of the subclasses)
// GUI_EVENT_CREATE of oControl( oWindow, nKind, cText, nX, nY, nWidth, nHeight ) --> self
FUNC_STATIC( GUICONTROL_CREATE )
{
   guiControlCreate( ctx );
}

// Release the handle and the parent after the control was destroyed (internal)
// GUI_EVENT_DETACH of oControl() --> NIL
FUNC_STATIC( GUICONTROL_DETACH )
{
   guiControlDetach( ctx );
}

// Return the left edge of the control in its window (logical pixels)
// oControl:x --> nX
FUNC_STATIC( GUICONTROL_GETX )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:X" );

   if( window != NULL )
      retni( ctx, guiBounds( window, GUI_X ) );
}

// Move the left edge of the control
// oControl:x := nX
FUNC_STATIC( GUICONTROL_SETX )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:X" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICONTROL:X" );
      return;
   }

   guiSetBounds( ctx, window, GUI_X, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the top edge of the control in its window (logical pixels)
// oControl:y --> nY
FUNC_STATIC( GUICONTROL_GETY )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:Y" );

   if( window != NULL )
      retni( ctx, guiBounds( window, GUI_Y ) );
}

// Move the top edge of the control
// oControl:y := nY
FUNC_STATIC( GUICONTROL_SETY )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:Y" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICONTROL:Y" );
      return;
   }

   guiSetBounds( ctx, window, GUI_Y, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the width of the control (logical pixels)
// oControl:width --> nWidth
FUNC_STATIC( GUICONTROL_GETWIDTH )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:WIDTH" );

   if( window != NULL )
      retni( ctx, guiBounds( window, GUI_WIDTH ) );
}

// Set the width of the control
// oControl:width := nWidth
FUNC_STATIC( GUICONTROL_SETWIDTH )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:WIDTH" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICONTROL:WIDTH" );
      return;
   }

   guiSetBounds( ctx, window, GUI_WIDTH, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the height of the control (logical pixels)
// oControl:height --> nHeight
FUNC_STATIC( GUICONTROL_GETHEIGHT )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:HEIGHT" );

   if( window != NULL )
      retni( ctx, guiBounds( window, GUI_HEIGHT ) );
}

// Set the height of the control
// oControl:height := nHeight
FUNC_STATIC( GUICONTROL_SETHEIGHT )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:HEIGHT" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICONTROL:HEIGHT" );
      return;
   }

   guiSetBounds( ctx, window, GUI_HEIGHT, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the tooltip text of the control, "" when it has none
// oControl:toolTip --> cText
FUNC_STATIC( GUICONTROL_GETTOOLTIP )
{
   const ITEM *text = objDataSlot( ctx, 3 );

   if( text != NULL && IS_STRING( text ) )
      ItemReturn( ctx, text );
   else
      retc( ctx, "" );
}

// Set the tooltip shown when the mouse rests on the control; "" removes it
// oControl:toolTip := cText
FUNC_STATIC( GUICONTROL_SETTOOLTIP )
{
   ITEM *slot = objDataSlot( ctx, 3 );
   HWND window = guiSelfHandle( ctx, "GUICONTROL:TOOLTIP" );

   if( window == NULL || slot == NULL )
      return;

   guiSetToolTip( ctx, window, paritem( ctx, 1 ) );
   ItemCopy( slot, paritem( ctx, 1 ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Return the menu shown when the user right-clicks the control, NIL when it has none
// oControl:contextMenu --> oMenu
FUNC_STATIC( GUICONTROL_GETCONTEXTMENU )
{
   const ITEM *menu = objDataSlot( ctx, 4 );

   if( menu != NULL )
      ItemReturn( ctx, menu );
}

// Set the context menu, a guiMenu():New( .T. ); NIL removes it; guiEdit and guiMemo keep their own one
// oControl:contextMenu := oMenu
FUNC_STATIC( GUICONTROL_SETCONTEXTMENU )
{
   guiSetContextMenu( ctx, 4, "GUICONTROL:CONTEXTMENU" );
}

// Return whether the control has the input focus
// oControl:focused --> lFocused
FUNC_STATIC( GUICONTROL_GETFOCUSED )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:FOCUSED" );

   if( window != NULL )
      retl( ctx, guiFocused( window ) );
}

// Return the guiFont of the control, NIL for the system font
// oControl:font --> oFont
FUNC_STATIC( GUICONTROL_GETFONT )
{
   const ITEM *font = objDataSlot( ctx, 5 );

   if( font != NULL )
      ItemReturn( ctx, font );
}

// Give the control a guiFont; NIL returns it to the system font; a later change of the guiFont needs
// another assignment
// oControl:font := oFont
FUNC_STATIC( GUICONTROL_SETFONT )
{
   HWND window = guiSelfHandle( ctx, "GUICONTROL:FONT" );
   ITEM *slot = objDataSlot( ctx, 5 );

   if( window == NULL || slot == NULL )
      return;

   guiSetFont( ctx, window, paritem( ctx, 1 ) );
   if( paritem( ctx, 1 ) != NULL )
   {
      ItemCopy( slot, paritem( ctx, 1 ) );
      ItemReturn( ctx, paritem( ctx, 1 ) );
   }
}

// Receive a notification code of the control (internal)
// GUI_EVENT_COMMAND of oControl( nCode ) --> NIL
FUNC_STATIC( GUICONTROL_COMMAND )
{
}

// Remove the control from its window, as RestScreen() takes a GET away
// oControl:Destroy() --> NIL
FUNC_STATIC( GUICONTROL_DESTROY )
{
   HWND control = guiSelfHandle( ctx, "GUICONTROL:DESTROY" );

   if( control != NULL )
      guiControlDestroy( control );
}

// Base class of all controls; :value is the text, subclasses with another kind of value override it
// guiControl() --> oControl
FUNC( GUICONTROL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 6, "GUICONTROL" );

      // Instance variables
      clsAddData( class, "HANDLE", 1 );
      clsSetScope( class, "HANDLE",           OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsAddData( class, "PARENT", 2 );
      clsSetScope( class, "PARENT",           OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsAddData( class, "TOOLTIPTEXT", 3     );
      clsSetScope( class, "TOOLTIPTEXT",      OO_CLSTP_HIDDEN );
      clsAddData( class, "POPUPMENU", 4 );
      clsSetScope( class, "POPUPMENU",        OO_CLSTP_HIDDEN );
      clsAddData( class, "FONTOBJECT", 5 );
      clsSetScope( class, "FONTOBJECT",       OO_CLSTP_HIDDEN );
      clsAddData( class, "NAME", 6 );

      // Methods
      clsAdd( class, "SETFOCUS",              FUNCNAME( GUICONTROL_SETFOCUS ) );
      clsAdd( class, "DESTROY",               FUNCNAME( GUICONTROL_DESTROY ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "FOCUSED",         FUNCNAME( GUICONTROL_GETFOCUSED ) );
      clsAddAccess( class, "FONT",            FUNCNAME( GUICONTROL_GETFONT ) );
      clsAddAssign( class, "FONT",            FUNCNAME( GUICONTROL_SETFONT ) );

      clsAddAccess( class, "TEXT",            FUNCNAME( GUICONTROL_GETTEXT ) );
      clsAddAssign( class, "TEXT",            FUNCNAME( GUICONTROL_SETTEXT ) );
      clsAddAccess( class, "VALUE",           FUNCNAME( GUICONTROL_GETTEXT ) );
      clsAddAssign( class, "VALUE",           FUNCNAME( GUICONTROL_SETTEXT ) );
      clsAddAccess( class, "X",               FUNCNAME( GUICONTROL_GETX ) );
      clsAddAssign( class, "X",               FUNCNAME( GUICONTROL_SETX ) );
      clsAddAccess( class, "Y",               FUNCNAME( GUICONTROL_GETY ) );
      clsAddAssign( class, "Y",               FUNCNAME( GUICONTROL_SETY ) );
      clsAddAccess( class, "WIDTH",           FUNCNAME( GUICONTROL_GETWIDTH ) );
      clsAddAssign( class, "WIDTH",           FUNCNAME( GUICONTROL_SETWIDTH ) );
      clsAddAccess( class, "HEIGHT",          FUNCNAME( GUICONTROL_GETHEIGHT ) );
      clsAddAssign( class, "HEIGHT",          FUNCNAME( GUICONTROL_SETHEIGHT ) );
      clsAddAccess( class, "TOOLTIP",         FUNCNAME( GUICONTROL_GETTOOLTIP ) );
      clsAddAssign( class, "TOOLTIP",         FUNCNAME( GUICONTROL_SETTOOLTIP ) );
      clsAddAccess( class, "CONTEXTMENU",     FUNCNAME( GUICONTROL_GETCONTEXTMENU ) );
      clsAddAssign( class, "CONTEXTMENU",     FUNCNAME( GUICONTROL_SETCONTEXTMENU ) );
      clsAddAccess( class, "VISIBLE",         FUNCNAME( GUICONTROL_GETVISIBLE ) );
      clsAddAssign( class, "VISIBLE",         FUNCNAME( GUICONTROL_SETVISIBLE ) );
      clsAddAccess( class, "ENABLED",         FUNCNAME( GUICONTROL_GETENABLED ) );
      clsAddAssign( class, "ENABLED",         FUNCNAME( GUICONTROL_SETENABLED ) );
      clsAddAccess( class, "ANCHOR",          FUNCNAME( GUICONTROL_GETANCHOR ) );
      clsAddAssign( class, "ANCHOR",          FUNCNAME( GUICONTROL_SETANCHOR ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_CREATE, FUNCNAME( GUICONTROL_CREATE ) );
      guiHandlerAdd( class, GUI_EVENT_DETACH, FUNCNAME( GUICONTROL_DETACH ) );
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUICONTROL_COMMAND ) );
      guiHandlerAdd( class, GUI_EVENT_NOTIFY, FUNCNAME( GUICONTROL_COMMAND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiFont
   --------------------------------------------------------------------------------------------- */

// Describe a font: the size in points (NIL keeps the size of the system font), bold, italic and the name
// (NIL keeps the system font, Segoe UI); the control makes it for the scale of its screen
// guiFont():New( [nSize], [lBold], [lItalic], [cName] ) --> self
FUNC_STATIC( GUIFONT_NEW )
{
   ITEM *size = objDataSlot( ctx, 1 );
   ITEM *bold = objDataSlot( ctx, 2 );
   ITEM *italic = objDataSlot( ctx, 3 );
   ITEM *name = objDataSlot( ctx, 4 );
   int valid;

   valid = size != NULL && bold != NULL && italic != NULL && name != NULL;
   valid = valid && ( ARG_ISNIL( ctx, 1 ) || ( ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) > 0 ) );
   valid = valid && ( ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ) ) && ( ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ) );
   valid = valid && ( ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ) );
   if( !valid )
   {
      guiRaise( ctx, "GUIFONT:NEW" );
      return;
   }

   ItemPutNI( size, parnidef( ctx, 1, 0 ) );
   ItemPutL( bold, parldef( ctx, 2, 0 ) );
   ItemPutL( italic, parldef( ctx, 3, 0 ) );
   ItemPutC( name, IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), "" ) );
   guiReturnSelf( ctx );
}

// Font of controls; :size 0 and :name "" mean the system font
// guiFont() --> oFont
FUNC( GUIFONT )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 4, "GUIFONT" );

      // Instance variables
      clsAddData( class, "SIZE", 1 );
      clsAddData( class, "BOLD", 2 );
      clsAddData( class, "ITALIC", 3 );
      clsAddData( class, "NAME", 4 );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUIFONT_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiFontIcon
   --------------------------------------------------------------------------------------------- */

// Describe an icon: the character nCode of the TrueType font in the file cFile, in nColor 0xRRGGBB (NIL keeps
// the color of the text of the system) on a square of nSize pixels (NIL keeps 24); it is given in place of
// cBitmap of the sidebar
// guiFontIcon():New( cFile, nCode, [nColor], [nSize] ) --> self
FUNC_STATIC( GUIFONTICON_NEW )
{
   ITEM *file = objDataSlot( ctx, 1 );
   ITEM *code = objDataSlot( ctx, 2 );
   ITEM *color = objDataSlot( ctx, 3 );
   ITEM *size = objDataSlot( ctx, 4 );
   int valid;

   valid = file != NULL && code != NULL && color != NULL && size != NULL && ARG_ISCHAR( ctx, 1 );
   valid = valid && ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) > 0 && parnint( ctx, 2 ) <= 0x10FFFF;
   valid = valid && ( ARG_ISNIL( ctx, 3 ) || ( ARG_ISNUM( ctx, 3 ) && parnint( ctx, 3 ) >= 0 ) );
   valid = valid && ( ARG_ISNIL( ctx, 3 ) || parnint( ctx, 3 ) <= 0xFFFFFF );
   valid = valid && ( ARG_ISNIL( ctx, 4 ) || ( ARG_ISNUM( ctx, 4 ) && parni( ctx, 4 ) > 0 ) );
   if( !valid )
   {
      guiRaise( ctx, "GUIFONTICON:NEW" );
      return;
   }

   ItemPutC( file, parc( ctx, 1 ) );
   ItemPutNInt( code, parnint( ctx, 2 ) );
   ItemPutNInt( color, parnintdef( ctx, 3, -1 ) );
   ItemPutNI( size, parnidef( ctx, 4, 24 ) );
   guiReturnSelf( ctx );
}

// Icon from a font for pictures of controls; :color -1 means the color of the text of the system
// guiFontIcon() --> oFontIcon
FUNC( GUIFONTICON )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 4, "GUIFONTICON" );

      // Instance variables
      clsAddData( class, "FILE", 1 );
      clsAddData( class, "CODE", 2 );
      clsAddData( class, "COLOR", 3 );
      clsAddData( class, "SIZE", 4 );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUIFONTICON_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiLabel
   --------------------------------------------------------------------------------------------- */

// Create a label; default size 200 x 20
// guiLabel():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUILABEL_NEW )
{
   guiControlNew( ctx, GUI_LABEL, 200, 20, 1 );
}

// Return .T. when the label has the sunken frame of a field
// oLabel:border --> lBorder
FUNC_STATIC( GUILABEL_GETBORDER )
{
   HWND label = guiSelfHandle( ctx, "GUILABEL:BORDER" );

   if( label != NULL )
      retl( ctx, guiLabelBorder( label ) );
}

// Give the label the sunken frame of a field and the fixed font 9x18 of the GETs, for showing a value as SAY does
// oLabel:border := lBorder
FUNC_STATIC( GUILABEL_SETBORDER )
{
   HWND label = guiSelfHandle( ctx, "GUILABEL:BORDER" );

   if( label == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUILABEL:BORDER" );
      return;
   }

   guiLabelSetBorder( label, parl( ctx, 1 ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Return the alignment of the text: 0 left, 1 right, 2 center
// oLabel:align --> nAlign
FUNC_STATIC( GUILABEL_GETALIGN )
{
   HWND label = guiSelfHandle( ctx, "GUILABEL:ALIGN" );

   if( label != NULL )
      retni( ctx, guiLabelAlign( label ) );
}

// Align the text: 0 left, 1 right (descriptions before the fields), 2 center
// oLabel:align := nAlign
FUNC_STATIC( GUILABEL_SETALIGN )
{
   HWND label = guiSelfHandle( ctx, "GUILABEL:ALIGN" );

   if( label == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < 0 || parni( ctx, 1 ) > 2 )
   {
      guiRaise( ctx, "GUILABEL:ALIGN" );
      return;
   }

   guiLabelSetAlign( label, parni( ctx, 1 ) );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

// Return the text color of the label (0xRRGGBB), NIL when it takes the color of its window
// oLabel:color --> nColor
FUNC_STATIC( GUILABEL_GETCOLOR )
{
   guiGetColor( ctx, "GUILABEL:COLOR" );
}

// Set the text color of the label (0xRRGGBB); NIL gives it the color of its window, oWindow:foreground
// oLabel:color := nColor
FUNC_STATIC( GUILABEL_SETCOLOR )
{
   guiSetColor( ctx, "GUILABEL:COLOR" );
}

// Draw a line of one pixel from the end of the text to the right edge of the label, as after the title of a
// part of a form: "Faktura VAT -----"; nColor 0xRRGGBB, without it the color of frames
// oLabel:AddLineAfter( [nColor] ) --> self
FUNC_STATIC( GUILABEL_ADDLINEAFTER )
{
   HWND label = guiSelfHandle( ctx, "GUILABEL:ADDLINEAFTER" );

   if( label == NULL )
      return;

   if( !ARG_ISNIL( ctx, 1 ) && !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUILABEL:ADDLINEAFTER" );
      return;
   }

   guiLabelAddLineAfter( label, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), -1 ) );
   guiReturnSelf( ctx );
}

// Static text
// guiLabel() --> oLabel
FUNC( GUILABEL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUILABEL" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Methods
      clsAdd( class, "NEW",              FUNCNAME( GUILABEL_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "BORDER", FUNCNAME( GUILABEL_GETBORDER ) );
      clsAddAssign( class, "BORDER",     FUNCNAME( GUILABEL_SETBORDER ) );
      clsAddAccess( class, "ALIGN",      FUNCNAME( GUILABEL_GETALIGN ) );
      clsAddAssign( class, "ALIGN",      FUNCNAME( GUILABEL_SETALIGN ) );
      clsAddAccess( class, "COLOR",      FUNCNAME( GUILABEL_GETCOLOR ) );
      clsAddAssign( class, "COLOR",      FUNCNAME( GUILABEL_SETCOLOR ) );

      // Methods
      clsAdd( class, "ADDLINEAFTER", FUNCNAME( GUILABEL_ADDLINEAFTER ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiSay
   --------------------------------------------------------------------------------------------- */

// Text shown in the window, as @ ... SAY: a description or, with :border, a value from the data;
// nLen characters of the font 9x18 wide, as a guiGet of nLen characters, without it as long as the text;
// without nHeight as high as a guiGet; members as in guiLabel
// guiSay():New( oWindow, nX, nY, [nLen], [nHeight], [cText] ) --> self
FUNC_STATIC( GUISAY_NEW )
{
   guiSayNew( ctx );
}

// guiSay() --> oSay
FUNC( GUISAY )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUISAY" );

      // Parent class
      clsAddParent( class, clsRequire( "GUILABEL", GUILABEL ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUISAY_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiEdit
   --------------------------------------------------------------------------------------------- */

// Create a single-line text field; default size 200 x 23
// guiEdit():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUIEDIT_NEW )
{
   guiControlNew( ctx, GUI_EDIT, 200, 23, 1 );
}

// Return whether the user may not change the text
// oEdit:readOnly --> lReadOnly
FUNC_STATIC( GUIEDIT_GETREADONLY )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:READONLY" );

   if( window != NULL )
      retl( ctx, guiReadOnly( window ) );
}

// Allow or forbid changes of the text by the user; the program can always assign :text
// oEdit:readOnly := lReadOnly
FUNC_STATIC( GUIEDIT_SETREADONLY )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:READONLY" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIEDIT:READONLY" );
      return;
   }

   guiSetReadOnly( window, parl( ctx, 1 ) );
   retl( ctx, parl( ctx, 1 ) );
}

// Return the maximum number of characters the user can type
// oEdit:maxLength --> nLength
FUNC_STATIC( GUIEDIT_GETMAXLENGTH )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:MAXLENGTH" );

   if( window != NULL )
      retni( ctx, guiMaxLength( window ) );
}

// Limit the number of characters the user can type; 0 restores the system maximum
// oEdit:maxLength := nLength
FUNC_STATIC( GUIEDIT_SETMAXLENGTH )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:MAXLENGTH" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < 0 )
   {
      guiRaise( ctx, "GUIEDIT:MAXLENGTH" );
      return;
   }

   guiSetMaxLength( window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the picture of the field, "" without one
// oEdit:picture --> cPicture
FUNC_STATIC( GUIEDIT_GETPICTURE )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:PICTURE" );

   if( window != NULL )
      guiEditPicture( ctx, window );
}

// Set a picture: template 9 # A N X L Y ! with literals, functions @! @K @R before a space;
// a number takes the digits of the template before and after the point, a date follows SET DATE
// oEdit:picture := cPicture
FUNC_STATIC( GUIEDIT_SETPICTURE )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:PICTURE" );

   if( window != NULL )
      guiEditSetPicture( ctx, window, paritem( ctx, 1 ) );
}

// Return the value in the type the program gave it: text, number or date
// oEdit:value --> xValue
FUNC_STATIC( GUIEDIT_GETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:VALUE" );

   if( window != NULL )
      guiEditValue( ctx, window );
}

// Set the value; a number stands on the right and is shown through the picture, a date follows SET DATE
// oEdit:value := xValue
FUNC_STATIC( GUIEDIT_SETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUIEDIT:VALUE" );

   if( window != NULL )
      guiEditSetValue( ctx, window, paritem( ctx, 1 ) );
}

// Run OnChange after the text changed (internal)
// GUI_EVENT_COMMAND of oEdit( nCode ) --> NIL
FUNC_STATIC( GUIEDIT_COMMAND )
{
   if( parni( ctx, 1 ) == EN_CHANGE )
      guiEvent( ctx, 1 );
}

// Run OnValid when the field loses the focus; a result .F. keeps the focus in the field (internal)
// GUI_EVENT_VALID of oEdit() --> lValid
FUNC_STATIC( GUIEDIT_VALID )
{
   const ITEM *data = objDataSlot( ctx, 2 );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[1];

   retl( ctx, 1 );
   if( data == NULL || !IS_BLOCK( data ) )
      return;

   ItemCopy( &block, data );
   args[0] = ( ARG ){ ctx->self, 0 };
   evalBlock( ctx, ctx->result, &block, 1, args );
}

// Single-line text field; OnChange runs after every change of the text, OnValid when the focus leaves
// the field and returns .F. to keep it there; both receive the control
// guiEdit() --> oEdit
FUNC( GUIEDIT )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 2, "GUIEDIT" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONCHANGE", 1 );
      clsSetDataType( class, "ONCHANGE", OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONVALID", 2 );
      clsSetDataType( class, "ONVALID",      OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                  FUNCNAME( GUIEDIT_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "READONLY",       FUNCNAME( GUIEDIT_GETREADONLY ) );
      clsAddAssign( class, "READONLY",       FUNCNAME( GUIEDIT_SETREADONLY ) );
      clsAddAccess( class, "MAXLENGTH",      FUNCNAME( GUIEDIT_GETMAXLENGTH ) );
      clsAddAssign( class, "MAXLENGTH",      FUNCNAME( GUIEDIT_SETMAXLENGTH ) );
      clsAddAccess( class, "PICTURE",        FUNCNAME( GUIEDIT_GETPICTURE ) );
      clsAddAssign( class, "PICTURE",        FUNCNAME( GUIEDIT_SETPICTURE ) );
      clsAddAccess( class, "VALUE",          FUNCNAME( GUIEDIT_GETVALUE ) );
      clsAddAssign( class, "VALUE",          FUNCNAME( GUIEDIT_SETVALUE ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUIEDIT_COMMAND ) );
      guiHandlerAdd( class, GUI_EVENT_VALID, FUNCNAME( GUIEDIT_VALID ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiGet
   --------------------------------------------------------------------------------------------- */

// The edit field of a GET, as @ ... GET ... PICTURE, made for ReadModal( GetList ), in the fixed font
// 9x18: with @var the field shows the variable and ReadModal() gives the new value back to it when it ends
// with saving; the variable is a LOCAL of the function that runs ReadModal(); nLen characters are seen, without
// it the whole variable, and a longer value scrolls in the field; without cPicture no more characters than the
// variable has can be written, with nMax no more than nMax (for a memo field); with nRows the text wraps, the
// field shows one row and grows over the fields under it to at most nRows rows while it has the focus, and
// Shift+Enter begins a new line (CR LF); members as in guiEdit
// guiGet():New( oWindow, nX, nY, [nLen], [nHeight], [@var], [cPicture], [nRows], [nMax] ) --> self
FUNC_STATIC( GUIGET_NEW )
{
   guiGetNew( ctx );
}

// guiGet() --> oGet
FUNC( GUIGET )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIGET" );

      // Parent class
      clsAddParent( class, clsRequire( "GUIEDIT", GUIEDIT ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUIGET_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiMemo
   --------------------------------------------------------------------------------------------- */

// Create a multi-line text field; default size 200 x 80
// guiMemo():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUIMEMO_NEW )
{
   guiControlNew( ctx, GUI_MEMO, 200, 80, 1 );
}

// Multi-line text field with a vertical scroll bar; members as in guiEdit
// guiMemo() --> oMemo
FUNC( GUIMEMO )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIMEMO" );

      // Parent class
      clsAddParent( class, clsRequire( "GUIEDIT", GUIEDIT ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUIMEMO_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiButton
   --------------------------------------------------------------------------------------------- */

// Create a push button; default size 90 x 25
// guiButton():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUIBUTTON_NEW )
{
   guiControlNew( ctx, GUI_BUTTON, 90, 25, 1 );
}

// Return whether the button is the default button of its window
// oButton:isDefault --> lDefault
FUNC_STATIC( GUIBUTTON_GETDEFAULT )
{
   HWND window = guiSelfHandle( ctx, "GUIBUTTON:ISDEFAULT" );

   if( window != NULL )
      retl( ctx, guiButtonRole( window, 0 ) );
}

// Make the button the default button of its window, pressed by Enter
// oButton:isDefault := lDefault
FUNC_STATIC( GUIBUTTON_SETDEFAULT )
{
   HWND window = guiSelfHandle( ctx, "GUIBUTTON:ISDEFAULT" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIBUTTON:ISDEFAULT" );
      return;
   }

   guiSetButtonRole( window, 0, parl( ctx, 1 ) );
   retl( ctx, parl( ctx, 1 ) );
}

// Return whether the button is the cancel button of its window
// oButton:isCancel --> lCancel
FUNC_STATIC( GUIBUTTON_GETCANCEL )
{
   HWND window = guiSelfHandle( ctx, "GUIBUTTON:ISCANCEL" );

   if( window != NULL )
      retl( ctx, guiButtonRole( window, 1 ) );
}

// Make the button the cancel button of its window, pressed by Escape
// oButton:isCancel := lCancel
FUNC_STATIC( GUIBUTTON_SETCANCEL )
{
   HWND window = guiSelfHandle( ctx, "GUIBUTTON:ISCANCEL" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUIBUTTON:ISCANCEL" );
      return;
   }

   guiSetButtonRole( window, 1, parl( ctx, 1 ) );
   retl( ctx, parl( ctx, 1 ) );
}

// Run OnClick when the button is clicked (internal)
// GUI_EVENT_COMMAND of oButton( nCode ) --> NIL
FUNC_STATIC( GUIBUTTON_COMMAND )
{
   if( parni( ctx, 1 ) == BN_CLICKED )
      guiEvent( ctx, 1 );
}

// Push button; OnClick runs when the button is clicked and receives the control
// guiButton() --> oButton
FUNC( GUIBUTTON )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUIBUTTON" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONCLICK", 1 );
      clsSetDataType( class, "ONCLICK", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                 FUNCNAME( GUIBUTTON_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "ISDEFAULT", FUNCNAME( GUIBUTTON_GETDEFAULT ) );
      clsAddAssign( class, "ISDEFAULT",     FUNCNAME( GUIBUTTON_SETDEFAULT ) );
      clsAddAccess( class, "ISCANCEL",      FUNCNAME( GUIBUTTON_GETCANCEL ) );
      clsAddAssign( class, "ISCANCEL",      FUNCNAME( GUIBUTTON_SETCANCEL ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUIBUTTON_COMMAND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiCheckBox
   --------------------------------------------------------------------------------------------- */

// Create a check box; default size 200 x 20
// guiCheckBox():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUICHECKBOX_NEW )
{
   guiControlNew( ctx, GUI_CHECKBOX, 200, 20, 1 );
}

// Return whether the check box is checked
// oCheckBox:checked --> lChecked
FUNC_STATIC( GUICHECKBOX_GETCHECKED )
{
   HWND window = guiSelfHandle( ctx, "GUICHECKBOX:CHECKED" );

   if( window != NULL )
      retl( ctx, guiGetCheck( window ) );
}

// Set the state; checking a guiRadioButton unchecks the others in its group
// oCheckBox:checked := lChecked
FUNC_STATIC( GUICHECKBOX_SETCHECKED )
{
   HWND window = guiSelfHandle( ctx, "GUICHECKBOX:CHECKED" );

   if( window == NULL )
      return;

   if( !ARG_ISLOG( ctx, 1 ) )
   {
      guiRaise( ctx, "GUICHECKBOX:CHECKED" );
      return;
   }

   guiSetCheck( window, parl( ctx, 1 ) );
   retl( ctx, parl( ctx, 1 ) );
}

// Run OnChange when the user changes the state (internal)
// GUI_EVENT_COMMAND of oCheckBox( nCode ) --> NIL
FUNC_STATIC( GUICHECKBOX_COMMAND )
{
   if( parni( ctx, 1 ) == BN_CLICKED )
      guiEvent( ctx, 1 );
}

// Return the text color of the check box or radio button (0xRRGGBB), NIL when it takes the color of its window
// oCheckBox:color --> nColor
FUNC_STATIC( GUICHECKBOX_GETCOLOR )
{
   guiGetColor( ctx, "GUICHECKBOX:COLOR" );
}

// Set the text color of the check box or radio button (0xRRGGBB); NIL gives it the color of its window
// oCheckBox:color := nColor
FUNC_STATIC( GUICHECKBOX_SETCOLOR )
{
   guiSetColor( ctx, "GUICHECKBOX:COLOR" );
}

// Check box; OnChange runs when the user changes the state and receives the control
// guiCheckBox() --> oCheckBox
FUNC( GUICHECKBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUICHECKBOX" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONCHANGE", 1 );
      clsSetDataType( class, "ONCHANGE", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                  FUNCNAME( GUICHECKBOX_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "CHECKED",        FUNCNAME( GUICHECKBOX_GETCHECKED ) );
      clsAddAssign( class, "CHECKED",        FUNCNAME( GUICHECKBOX_SETCHECKED ) );
      clsAddAccess( class, "VALUE",          FUNCNAME( GUICHECKBOX_GETCHECKED ) );
      clsAddAssign( class, "VALUE",          FUNCNAME( GUICHECKBOX_SETCHECKED ) );
      clsAddAccess( class, "COLOR",          FUNCNAME( GUICHECKBOX_GETCOLOR ) );
      clsAddAssign( class, "COLOR",          FUNCNAME( GUICHECKBOX_SETCOLOR ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUICHECKBOX_COMMAND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiRadioButton
   --------------------------------------------------------------------------------------------- */

// Create a radio button; default size 200 x 20
// guiRadioButton():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUIRADIOBUTTON_NEW )
{
   guiControlNew( ctx, GUI_RADIO, 200, 20, 1 );
}

// Radio button; buttons created one after another form a group, members as in guiCheckBox
// guiRadioButton() --> oRadioButton
FUNC( GUIRADIOBUTTON )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIRADIOBUTTON" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICHECKBOX", GUICHECKBOX ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUIRADIOBUTTON_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiGroupBox
   --------------------------------------------------------------------------------------------- */

// Create a group box; default size 200 x 100
// guiGroupBox():New( oWindow, nX, nY, [nWidth], [nHeight], [cText] ) --> self
FUNC_STATIC( GUIGROUPBOX_NEW )
{
   guiControlNew( ctx, GUI_GROUPBOX, 200, 100, 1 );
}

// Return the color of the caption of the group box (0xRRGGBB), NIL when it takes the color of its window
// oGroupBox:color --> nColor
FUNC_STATIC( GUIGROUPBOX_GETCOLOR )
{
   guiGetColor( ctx, "GUIGROUPBOX:COLOR" );
}

// Set the color of the caption of the group box (0xRRGGBB); NIL gives it the color of its window
// oGroupBox:color := nColor
FUNC_STATIC( GUIGROUPBOX_SETCOLOR )
{
   guiSetColor( ctx, "GUIGROUPBOX:COLOR" );
}

// Frame with a caption around other controls
// guiGroupBox() --> oGroupBox
FUNC( GUIGROUPBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIGROUPBOX" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUIGROUPBOX_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "COLOR", FUNCNAME( GUIGROUPBOX_GETCOLOR ) );
      clsAddAssign( class, "COLOR", FUNCNAME( GUIGROUPBOX_SETCOLOR ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiListBox
   --------------------------------------------------------------------------------------------- */

// Create a list box; default size 200 x 100
// guiListBox():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUILISTBOX_NEW )
{
   guiControlNew( ctx, GUI_LISTBOX, 200, 100, 0 );
}

// Append an item and return its position
// oList:Add( cText ) --> nPosition
FUNC_STATIC( GUILISTBOX_ADD )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:ADD" );
   int index;

   if( window != NULL && ( index = guiListAdd( ctx, window, paritem( ctx, 1 ) ) ) != 0 )
      retni( ctx, index );
}

// Remove all items
// oList:Clear() --> self
FUNC_STATIC( GUILISTBOX_CLEAR )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:CLEAR" );

   if( window != NULL )
   {
      guiListClear( window );
      guiReturnSelf( ctx );
   }
}

// Return the text of the item at the position
// oList:Item( nPosition ) --> cText
FUNC_STATIC( GUILISTBOX_ITEM )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:ITEM" );

   if( window != NULL )
      guiListItem( ctx, window, parni( ctx, 1 ) );
}

// Return the number of items
// oList:count --> nCount
FUNC_STATIC( GUILISTBOX_COUNT )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:COUNT" );

   if( window != NULL )
      retni( ctx, guiListCount( window ) );
}

// Return the position of the selected item, 0 when nothing is selected
// oList:selected --> nPosition
FUNC_STATIC( GUILISTBOX_GETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:SELECTED" );

   if( window != NULL )
      retni( ctx, guiListSelected( window ) );
}

// Select the item at the position; 0 clears the selection
// oList:selected := nPosition
FUNC_STATIC( GUILISTBOX_SETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:SELECTED" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUILISTBOX:SELECTED" );
      return;
   }

   guiListSetSelected( ctx, window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the text of the selected item, "" when nothing is selected
// oList:selectedText --> cText
FUNC_STATIC( GUILISTBOX_SELECTEDTEXT )
{
   HWND window = guiSelfHandle( ctx, "GUILISTBOX:SELECTEDTEXT" );
   int index;

   if( window == NULL )
      return;

   if( ( index = guiListSelected( window ) ) == 0 )
      retc( ctx, "" );
   else
      guiListItem( ctx, window, index );
}

// Run OnSelect or OnDoubleClick for the user action (internal)
// GUI_EVENT_COMMAND of oList( nCode ) --> NIL
FUNC_STATIC( GUILISTBOX_COMMAND )
{
   if( parni( ctx, 1 ) == LBN_SELCHANGE )
      guiEvent( ctx, 1 );
   else if( parni( ctx, 1 ) == LBN_DBLCLK )
      guiEvent( ctx, 2 );
}

// List of text items with 1-based positions; OnSelect and OnDoubleClick receive the control
// guiListBox() --> oList
FUNC( GUILISTBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 2, "GUILISTBOX" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONSELECT", 1 );
      clsSetDataType( class, "ONSELECT",          OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONDOUBLECLICK", 2 );
      clsSetDataType( class, "ONDOUBLECLICK", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                       FUNCNAME( GUILISTBOX_NEW ) );
      clsAdd( class, "ADD",                       FUNCNAME( GUILISTBOX_ADD ) );
      clsAdd( class, "CLEAR",                     FUNCNAME( GUILISTBOX_CLEAR ) );
      clsAdd( class, "ITEM",                      FUNCNAME( GUILISTBOX_ITEM ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "COUNT",               FUNCNAME( GUILISTBOX_COUNT ) );
      clsAddAccess( class, "SELECTED",            FUNCNAME( GUILISTBOX_GETSELECTED ) );
      clsAddAssign( class, "SELECTED",            FUNCNAME( GUILISTBOX_SETSELECTED ) );
      clsAddAccess( class, "VALUE",               FUNCNAME( GUILISTBOX_GETSELECTED ) );
      clsAddAssign( class, "VALUE",               FUNCNAME( GUILISTBOX_SETSELECTED ) );
      clsAddAccess( class, "SELECTEDTEXT",        FUNCNAME( GUILISTBOX_SELECTEDTEXT ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUILISTBOX_COMMAND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiComboBox
   --------------------------------------------------------------------------------------------- */

// Create a drop-down list; default size 200 x 200 including the open list
// guiComboBox():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUICOMBOBOX_NEW )
{
   guiControlNew( ctx, GUI_COMBOBOX, 200, 200, 0 );
}

// Drop-down list; members as in guiListBox, OnDoubleClick is not used
// guiComboBox() --> oComboBox
FUNC( GUICOMBOBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUICOMBOBOX" );

      // Parent class
      clsAddParent( class, clsRequire( "GUILISTBOX", GUILISTBOX ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUICOMBOBOX_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiProgressBar
   --------------------------------------------------------------------------------------------- */

// Create a progress bar with the range 0 to 100; default size 200 x 20
// guiProgressBar():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUIPROGRESSBAR_NEW )
{
   guiControlNew( ctx, GUI_PROGRESSBAR, 200, 20, 0 );
}

// Return the current position
// oProgress:value --> nValue
FUNC_STATIC( GUIPROGRESSBAR_GETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUIPROGRESSBAR:VALUE" );

   if( window != NULL )
      retni( ctx, guiProgressValue( window ) );
}

// Set the current position between 0 and the maximum
// oProgress:value := nValue
FUNC_STATIC( GUIPROGRESSBAR_SETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUIPROGRESSBAR:VALUE" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < 0 || parni( ctx, 1 ) > guiProgressMaximum( window ) )
   {
      guiRaise( ctx, "GUIPROGRESSBAR:VALUE" );
      return;
   }

   guiProgressSetValue( window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the maximum position
// oProgress:maximum --> nMaximum
FUNC_STATIC( GUIPROGRESSBAR_GETMAXIMUM )
{
   HWND window = guiSelfHandle( ctx, "GUIPROGRESSBAR:MAXIMUM" );

   if( window != NULL )
      retni( ctx, guiProgressMaximum( window ) );
}

// Set the maximum position; the minimum is always 0
// oProgress:maximum := nMaximum
FUNC_STATIC( GUIPROGRESSBAR_SETMAXIMUM )
{
   HWND window = guiSelfHandle( ctx, "GUIPROGRESSBAR:MAXIMUM" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) <= 0 )
   {
      guiRaise( ctx, "GUIPROGRESSBAR:MAXIMUM" );
      return;
   }

   guiProgressSetMaximum( window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Progress bar
// guiProgressBar() --> oProgress
FUNC( GUIPROGRESSBAR )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIPROGRESSBAR" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Methods
      clsAdd( class, "NEW",               FUNCNAME( GUIPROGRESSBAR_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "VALUE",       FUNCNAME( GUIPROGRESSBAR_GETVALUE ) );
      clsAddAssign( class, "VALUE",       FUNCNAME( GUIPROGRESSBAR_SETVALUE ) );
      clsAddAccess( class, "MAXIMUM",     FUNCNAME( GUIPROGRESSBAR_GETMAXIMUM ) );
      clsAddAssign( class, "MAXIMUM", FUNCNAME( GUIPROGRESSBAR_SETMAXIMUM ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiStatusBar
   --------------------------------------------------------------------------------------------- */

// Create a status bar at the bottom of the window; it follows the width of the window
// guiStatusBar():New( oWindow, [cText] ) --> self
FUNC_STATIC( GUISTATUSBAR_NEW )
{
   guiStatusBarNew( ctx );
}

// Add a panel; without nWidth (or 0) the panel shares what the other panels leave of the bar; the panel is
// sunken, lRaised makes it raised; the first panel takes the place of the single text of the bar;
// returns the number of the panel, counted from 1
// oStatusBar:Add( [nWidth], [cText], [lRaised] ) --> nPanel
FUNC_STATIC( GUISTATUSBAR_ADD )
{
   HWND window = guiSelfHandle( ctx, "GUISTATUSBAR:ADD" );
   int panel;

   if( window == NULL )
      return;

   if( ( !ARG_ISNIL( ctx, 1 ) && !ARG_ISNUM( ctx, 1 ) ) || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISLOG( ctx, 3 ) ) )
   {
      guiRaise( ctx, "GUISTATUSBAR:ADD" );
      return;
   }

   panel = guiStatusBarAdd( ctx, window, parnidef( ctx, 1, 0 ), paritem( ctx, 2 ), parl( ctx, 3 ) );
   if( panel != 0 )
      retni( ctx, panel );
}

// Set the text of a panel
// oStatusBar:SetText( nPanel, cText ) --> self
FUNC_STATIC( GUISTATUSBAR_SETTEXT )
{
   HWND window = guiSelfHandle( ctx, "GUISTATUSBAR:SETTEXT" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUISTATUSBAR:SETTEXT" );
      return;
   }

   guiStatusBarSetText( ctx, window, parni( ctx, 1 ), paritem( ctx, 2 ) );
   ItemReturn( ctx, ctx->self );
}

// Panel that shows "Ins" during ReadModal() of the window while SET INSERT is on, as SET SCOREBOARD;
// 0 (at the start) for none
// oStatusBar:scoreboard --> nPanel
FUNC_STATIC( GUISTATUSBAR_GETSCOREBOARD )
{
   guiStatusBarScoreboard( ctx );
}

// oStatusBar:scoreboard := nPanel
FUNC_STATIC( GUISTATUSBAR_SETSCOREBOARD )
{
   guiStatusBarSetScoreboard( ctx );
}

// Text color of the bar (0xRRGGBB), NIL for the system color
// oStatusBar:foreground --> nColor
FUNC_STATIC( GUISTATUSBAR_GETFOREGROUND )
{
   guiStatusBarColor( ctx, GUI_COLOR_FOREGROUND );
}

// oStatusBar:foreground := nColor, NIL returns to the system color
FUNC_STATIC( GUISTATUSBAR_SETFOREGROUND )
{
   guiStatusBarSetColor( ctx, GUI_COLOR_FOREGROUND );
}

// Color of the bar, NIL for the system color
// oStatusBar:background --> nColor
FUNC_STATIC( GUISTATUSBAR_GETBACKGROUND )
{
   guiStatusBarColor( ctx, GUI_COLOR_BACKGROUND );
}

// oStatusBar:background := nColor, NIL returns to the system color
FUNC_STATIC( GUISTATUSBAR_SETBACKGROUND )
{
   guiStatusBarSetColor( ctx, GUI_COLOR_BACKGROUND );
}

// Status bar; :text is the text shown in the bar
// guiStatusBar() --> oStatusBar
FUNC( GUISTATUSBAR )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUISTATUSBAR" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Methods
      clsAdd( class, "NEW",                  FUNCNAME( GUISTATUSBAR_NEW ) );
      clsAdd( class, "ADD",                  FUNCNAME( GUISTATUSBAR_ADD ) );
      clsAdd( class, "SETTEXT",              FUNCNAME( GUISTATUSBAR_SETTEXT ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "SCOREBOARD", FUNCNAME( GUISTATUSBAR_GETSCOREBOARD ) );
      clsAddAssign( class, "SCOREBOARD", FUNCNAME( GUISTATUSBAR_SETSCOREBOARD ) );
      clsAddAccess( class, "FOREGROUND", FUNCNAME( GUISTATUSBAR_GETFOREGROUND ) );
      clsAddAssign( class, "FOREGROUND", FUNCNAME( GUISTATUSBAR_SETFOREGROUND ) );
      clsAddAccess( class, "BACKGROUND", FUNCNAME( GUISTATUSBAR_GETBACKGROUND ) );
      clsAddAssign( class, "BACKGROUND", FUNCNAME( GUISTATUSBAR_SETBACKGROUND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiBrowse
   --------------------------------------------------------------------------------------------- */

// Create a table of records; default size 400 x 200
// guiBrowse():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUIBROWSE_NEW )
{
   ITEM *columns = objDataSlot( ctx, 7 );

   guiControlNew( ctx, GUI_BROWSE, 400, 200, 0 );
   if( columns != NULL && !IS_ARRAY( columns ) )
      ArrayNew( columns, 0 );
}

// Add a column: bBlock returns the value of the current record, cPicture formats it as Transform();
// nWidth is the number of characters, as TBColumn:width; without it the column is as wide as the value of
// the block, a field of the data, or as the heading when it is longer; nAlign is 0 left, 1 right, 2 center,
// NIL by the type of the value (numbers on the right); a logical value shows the tick U+221A when true, and Space
// or a click on it gives bBlock the opposite value, as the get/set block of TBColumn:
// {| l | IIF( l == NIL, x, x := l ) }
// oBrowse:AddColumn( cHeading, bBlock, [nWidth], [cPicture], [nAlign] ) --> nColumn
FUNC_STATIC( GUIBROWSE_ADDCOLUMN )
{
   HWND window = guiSelfHandle( ctx, "GUIBROWSE:ADDCOLUMN" );
   ITEM *columns = objDataSlot( ctx, 7 );
   ITEM column __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int number, width, align, valid;

   if( window == NULL || columns == NULL || !IS_ARRAY( columns ) )
      return;

   valid = ARG_ISBLOCK( ctx, 2 ) && ( ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ) );
   valid = valid && ( ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ) ) && ( ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ) );
   if( !valid )
   {
      guiRaise( ctx, "GUIBROWSE:ADDCOLUMN" );
      return;
   }

   if( ARG_ISNUM( ctx, 3 ) )
      width = parni( ctx, 3 );
   else
   {
      ItemCopy( &block, paritem( ctx, 2 ) );
      evalBlock( ctx, &value, &block, 0, NULL );
      width = guiBrowseTextWidth( paritem( ctx, 1 ), &value, IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), NULL ) );
   }

   align = IIF( ARG_ISNUM( ctx, 5 ), parni( ctx, 5 ), -1 );
   number = guiBrowseAddColumn( ctx, window, paritem( ctx, 1 ), width, align );
   if( number == 0 )
      return;

   ArrayNew( &column, 2 );
   ItemCopy( ArrayGetItemPtr( &column, 1 ), paritem( ctx, 2 ) );
   ItemPutC( ArrayGetItemPtr( &column, 2 ), IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), "" ) );
   ArrayAdd( columns, &column );
   retni( ctx, number );
}

// Read the rows again around the current record, after the data changed or the record was moved
// oBrowse:Refresh() --> self
FUNC_STATIC( GUIBROWSE_REFRESH )
{
   HWND window = guiSelfHandle( ctx, "GUIBROWSE:REFRESH" );

   if( window != NULL )
   {
      guiBrowseRefresh( window );
      guiReturnSelf( ctx );
   }
}

// Number of the first columns that stay at the left when the table scrolls sideways, as TBrowse:freeze
// oBrowse:freeze --> nColumns
FUNC_STATIC( GUIBROWSE_GETFREEZE )
{
   guiBrowseFreeze( ctx );
}

// oBrowse:freeze := nColumns
FUNC_STATIC( GUIBROWSE_SETFREEZE )
{
   guiBrowseSetFreeze( ctx );
}

// Number of the column with the cursor, counted from 1, as in TBrowse
// oBrowse:colPos --> nColumn
FUNC_STATIC( GUIBROWSE_GETCOLPOS )
{
   guiBrowseColPos( ctx );
}

// Move the cursor to the column nColumn; the table scrolls so that the column is seen
// oBrowse:colPos := nColumn
FUNC_STATIC( GUIBROWSE_SETCOLPOS )
{
   guiBrowseSetColPos( ctx );
}

// Run goTopBlock, goBottomBlock, skipBlock, positionBlock or emptyBlock (internal)
// GUI_EVENT_NAVIGATE of oBrowse( nOperation, nArgument ) --> nResult
FUNC_STATIC( GUIBROWSE_NAVIGATE )
{
   const ITEM *goTop = objDataSlot( ctx, 1 );
   const ITEM *goBottom = objDataSlot( ctx, 2 );
   const ITEM *skip = objDataSlot( ctx, 3 );
   const ITEM *position = objDataSlot( ctx, 4 );
   const ITEM *empty = objDataSlot( ctx, 8 );

   guiBrowseNavigate( ctx, goTop, goBottom, skip, position, empty );
}

// Texts and types of the columns of the current record (internal)
// GUI_EVENT_ROW of oBrowse() --> aTextsAndTypes
FUNC_STATIC( GUIBROWSE_ROW )
{
   guiBrowseRow( ctx, objDataSlot( ctx, 7 ) );
}

// Give the column nColumn of logical values the opposite value of the current record (internal)
// GUI_EVENT_TOGGLE of oBrowse( nColumn ) --> NIL
FUNC_STATIC( GUIBROWSE_TOGGLE )
{
   guiBrowseToggle( ctx, objDataSlot( ctx, 7 ), parni( ctx, 1 ) );
}

// Run OnChange (1) or OnDoubleClick (2) (internal)
// GUI_EVENT_BROWSE of oBrowse( nEvent ) --> NIL
FUNC_STATIC( GUIBROWSE_EVENT )
{
   guiEvent( ctx, IIF( parni( ctx, 1 ) == 1, 5, 6 ) );
}

// Color of the header with the column titles (0xRRGGBB)
// oBrowse:headerBackground --> nColor
FUNC_STATIC( GUIBROWSE_GETHEADERBACKGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_HEADBACKGROUND );
}

// oBrowse:headerBackground := nColor
FUNC_STATIC( GUIBROWSE_SETHEADERBACKGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_HEADBACKGROUND );
}

// Text color of the column titles (0xRRGGBB)
// oBrowse:headerForeground --> nColor
FUNC_STATIC( GUIBROWSE_GETHEADERFOREGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_HEADFOREGROUND );
}

// oBrowse:headerForeground := nColor
FUNC_STATIC( GUIBROWSE_SETHEADERFOREGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_HEADFOREGROUND );
}

// Color of the lines between the column titles (0xRRGGBB)
// oBrowse:headerLine --> nColor
FUNC_STATIC( GUIBROWSE_GETHEADERLINE )
{
   guiBrowseColor( ctx, GUI_GRID_HEADLINE );
}

// oBrowse:headerLine := nColor
FUNC_STATIC( GUIBROWSE_SETHEADERLINE )
{
   guiBrowseSetColor( ctx, GUI_GRID_HEADLINE );
}

// Color of the rows (0xRRGGBB)
// oBrowse:background --> nColor
FUNC_STATIC( GUIBROWSE_GETBACKGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_BACKGROUND );
}

// oBrowse:background := nColor
FUNC_STATIC( GUIBROWSE_SETBACKGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_BACKGROUND );
}

// Color of every second row (0xRRGGBB)
// oBrowse:alternateBackground --> nColor
FUNC_STATIC( GUIBROWSE_GETALTERNATEBACKGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_ALTERNATEBACKGROUND );
}

// oBrowse:alternateBackground := nColor
FUNC_STATIC( GUIBROWSE_SETALTERNATEBACKGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_ALTERNATEBACKGROUND );
}

// Text color of the rows (0xRRGGBB)
// oBrowse:foreground --> nColor
FUNC_STATIC( GUIBROWSE_GETFOREGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_FOREGROUND );
}

// oBrowse:foreground := nColor
FUNC_STATIC( GUIBROWSE_SETFOREGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_FOREGROUND );
}

// Color of the lines between the rows and the columns (0xRRGGBB)
// oBrowse:gridLine --> nColor
FUNC_STATIC( GUIBROWSE_GETGRIDLINE )
{
   guiBrowseColor( ctx, GUI_GRID_LINE );
}

// oBrowse:gridLine := nColor
FUNC_STATIC( GUIBROWSE_SETGRIDLINE )
{
   guiBrowseSetColor( ctx, GUI_GRID_LINE );
}

// Color of the cursor row (0xRRGGBB)
// oBrowse:cursorBackground --> nColor
FUNC_STATIC( GUIBROWSE_GETCURSORBACKGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_CURSORBACKGROUND );
}

// oBrowse:cursorBackground := nColor
FUNC_STATIC( GUIBROWSE_SETCURSORBACKGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_CURSORBACKGROUND );
}

// Text color of the cursor row (0xRRGGBB)
// oBrowse:cursorForeground --> nColor
FUNC_STATIC( GUIBROWSE_GETCURSORFOREGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_CURSORFOREGROUND );
}

// oBrowse:cursorForeground := nColor
FUNC_STATIC( GUIBROWSE_SETCURSORFOREGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_CURSORFOREGROUND );
}

// Color of the cursor row while the table has no focus (0xRRGGBB)
// oBrowse:inactiveCursor --> nColor
FUNC_STATIC( GUIBROWSE_GETINACTIVECURSOR )
{
   guiBrowseColor( ctx, GUI_GRID_INACTIVECURSOR );
}

// oBrowse:inactiveCursor := nColor
FUNC_STATIC( GUIBROWSE_SETINACTIVECURSOR )
{
   guiBrowseSetColor( ctx, GUI_GRID_INACTIVECURSOR );
}

// Color of the tick of a logical column (0xRRGGBB); on the cursor the tick has the color of the cursor text
// oBrowse:checkForeground --> nColor
FUNC_STATIC( GUIBROWSE_GETCHECKFOREGROUND )
{
   guiBrowseColor( ctx, GUI_GRID_CHECKFOREGROUND );
}

// oBrowse:checkForeground := nColor
FUNC_STATIC( GUIBROWSE_SETCHECKFOREGROUND )
{
   guiBrowseSetColor( ctx, GUI_GRID_CHECKFOREGROUND );
}

// Table of records read through goTopBlock, goBottomBlock and skipBlock { |n| nSkipped }, like TBrowse;
// positionBlock may return 0..1 for the scroll bar; emptyBlock { || lEmpty } gives .T. when there is no
// record, and the table then shows no row; OnChange runs when the cursor reaches another record,
// OnDoubleClick on a double click or Enter; both receive the control
// guiBrowse() --> oBrowse
FUNC( GUIBROWSE )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 8, "GUIBROWSE" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "GOTOPBLOCK", 1 );
      clsSetDataType( class, "GOTOPBLOCK",            OO_VALUE_CODEBLOCK );
      clsAddData( class, "GOBOTTOMBLOCK", 2 );
      clsSetDataType( class, "GOBOTTOMBLOCK",         OO_VALUE_CODEBLOCK );
      clsAddData( class, "SKIPBLOCK", 3 );
      clsSetDataType( class, "SKIPBLOCK",             OO_VALUE_CODEBLOCK );
      clsAddData( class, "POSITIONBLOCK", 4 );
      clsSetDataType( class, "POSITIONBLOCK",         OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONCHANGE", 5 );
      clsSetDataType( class, "ONCHANGE",              OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONDOUBLECLICK", 6 );
      clsSetDataType( class, "ONDOUBLECLICK",         OO_VALUE_CODEBLOCK );
      clsAddData( class, "COLUMNS", 7 );
      clsSetScope( class, "COLUMNS",                  OO_CLSTP_HIDDEN );
      clsAddData( class, "EMPTYBLOCK", 8 );
      clsSetDataType( class, "EMPTYBLOCK",            OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                           FUNCNAME( GUIBROWSE_NEW ) );
      clsAdd( class, "ADDCOLUMN",                     FUNCNAME( GUIBROWSE_ADDCOLUMN ) );
      clsAdd( class, "REFRESH",                       FUNCNAME( GUIBROWSE_REFRESH ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "FREEZE",                  FUNCNAME( GUIBROWSE_GETFREEZE ) );
      clsAddAssign( class, "FREEZE",                  FUNCNAME( GUIBROWSE_SETFREEZE ) );
      clsAddAccess( class, "COLPOS",                  FUNCNAME( GUIBROWSE_GETCOLPOS ) );
      clsAddAssign( class, "COLPOS",                  FUNCNAME( GUIBROWSE_SETCOLPOS ) );
      clsAddAccess( class, "HEADERBACKGROUND",        FUNCNAME( GUIBROWSE_GETHEADERBACKGROUND ) );
      clsAddAssign( class, "HEADERBACKGROUND",        FUNCNAME( GUIBROWSE_SETHEADERBACKGROUND ) );
      clsAddAccess( class, "HEADERFOREGROUND",        FUNCNAME( GUIBROWSE_GETHEADERFOREGROUND ) );
      clsAddAssign( class, "HEADERFOREGROUND",        FUNCNAME( GUIBROWSE_SETHEADERFOREGROUND ) );
      clsAddAccess( class, "HEADERLINE",              FUNCNAME( GUIBROWSE_GETHEADERLINE ) );
      clsAddAssign( class, "HEADERLINE",              FUNCNAME( GUIBROWSE_SETHEADERLINE ) );
      clsAddAccess( class, "BACKGROUND",              FUNCNAME( GUIBROWSE_GETBACKGROUND ) );
      clsAddAssign( class, "BACKGROUND",              FUNCNAME( GUIBROWSE_SETBACKGROUND ) );
      clsAddAccess( class, "ALTERNATEBACKGROUND",     FUNCNAME( GUIBROWSE_GETALTERNATEBACKGROUND ) );
      clsAddAssign( class, "ALTERNATEBACKGROUND",     FUNCNAME( GUIBROWSE_SETALTERNATEBACKGROUND ) );
      clsAddAccess( class, "FOREGROUND",              FUNCNAME( GUIBROWSE_GETFOREGROUND ) );
      clsAddAssign( class, "FOREGROUND",              FUNCNAME( GUIBROWSE_SETFOREGROUND ) );
      clsAddAccess( class, "GRIDLINE",                FUNCNAME( GUIBROWSE_GETGRIDLINE ) );
      clsAddAssign( class, "GRIDLINE",                FUNCNAME( GUIBROWSE_SETGRIDLINE ) );
      clsAddAccess( class, "CURSORBACKGROUND",        FUNCNAME( GUIBROWSE_GETCURSORBACKGROUND ) );
      clsAddAssign( class, "CURSORBACKGROUND",        FUNCNAME( GUIBROWSE_SETCURSORBACKGROUND ) );
      clsAddAccess( class, "CURSORFOREGROUND",        FUNCNAME( GUIBROWSE_GETCURSORFOREGROUND ) );
      clsAddAssign( class, "CURSORFOREGROUND",        FUNCNAME( GUIBROWSE_SETCURSORFOREGROUND ) );
      clsAddAccess( class, "INACTIVECURSOR",          FUNCNAME( GUIBROWSE_GETINACTIVECURSOR ) );
      clsAddAssign( class, "INACTIVECURSOR",          FUNCNAME( GUIBROWSE_SETINACTIVECURSOR ) );
      clsAddAccess( class, "CHECKFOREGROUND",         FUNCNAME( GUIBROWSE_GETCHECKFOREGROUND ) );
      clsAddAssign( class, "CHECKFOREGROUND",         FUNCNAME( GUIBROWSE_SETCHECKFOREGROUND ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_NAVIGATE, FUNCNAME( GUIBROWSE_NAVIGATE ) );
      guiHandlerAdd( class, GUI_EVENT_ROW, FUNCNAME( GUIBROWSE_ROW ) );
      guiHandlerAdd( class, GUI_EVENT_BROWSE, FUNCNAME( GUIBROWSE_EVENT ) );
      guiHandlerAdd( class, GUI_EVENT_TOGGLE, FUNCNAME( GUIBROWSE_TOGGLE ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiToolbar
   --------------------------------------------------------------------------------------------- */

// Create a toolbar at the side cSide of the window: "Top" (default), "Bottom" (above the status bar, also .T.),
// the buttons sharing the whole width of the window in one row, "Left" or "Right" (between the top and bottom
// bars, the buttons one under another with the text under the picture)
// guiToolbar():New( oWindow, [cSide] ) --> self
FUNC_STATIC( GUITOOLBAR_NEW )
{
   ITEM *actions = objDataSlot( ctx, 1 );

   guiToolbarNew( ctx );
   if( actions != NULL && !IS_ARRAY( actions ) )
      ArrayNew( actions, 0 );
}

// Add a button with the text and an optional BMP picture; bAction runs on click and receives the toolbar;
// cShortcut is written as in guiMenu, e.g. "Ctrl+N", "Del", "F2", and without cToolTip it is shown in the tip;
// returns the number of the button, counted from 1 without separators
// oToolbar:Add( cText, [cBitmap], [bAction], [cToolTip], [cShortcut] ) --> nButton
FUNC_STATIC( GUITOOLBAR_ADD )
{
   HWND window = guiSelfHandle( ctx, "GUITOOLBAR:ADD" );
   ITEM *actions = objDataSlot( ctx, 1 );
   const ITEM *toolTip = paritem( ctx, 4 );
   const ITEM *shortcut = paritem( ctx, 5 );
   ITEM nil = ITEM_NIL_INIT;
   int button;

   if( window == NULL || actions == NULL || !IS_ARRAY( actions ) )
      return;

   if( !ARG_ISNIL( ctx, 3 ) && !ARG_ISBLOCK( ctx, 3 ) )
   {
      guiRaise( ctx, "GUITOOLBAR:ADD" );
      return;
   }

   button = guiToolbarAdd( ctx, window, paritem( ctx, 1 ), paritem( ctx, 2 ), toolTip, shortcut, 0 );
   if( button != 0 )
   {
      ArrayAdd( actions, IIF( paritem( ctx, 3 ) != NULL, paritem( ctx, 3 ), &nil ) );
      retni( ctx, button );
   }
}

// Add a button with an arrow that opens oMenu, a guiMenu():New( .T. ); a click or cShortcut opens the menu
// under the button, or above it on a bar at the bottom; the commands of the menu run as those of the menu bar
// and their bWhen makes them active or grey each time the menu opens
// oToolbar:AddMenu( cText, oMenu, [cBitmap], [cToolTip], [cShortcut] ) --> nButton
FUNC_STATIC( GUITOOLBAR_ADDMENU )
{
   HWND window = guiSelfHandle( ctx, "GUITOOLBAR:ADDMENU" );
   ITEM *actions = objDataSlot( ctx, 1 );
   const ITEM *toolTip = paritem( ctx, 4 );
   const ITEM *shortcut = paritem( ctx, 5 );
   int button;

   if( window == NULL || actions == NULL || !IS_ARRAY( actions ) )
      return;

   if( guiObjectMenu( ctx, paritem( ctx, 2 ), "GUITOOLBAR:ADDMENU" ) == NULL )
      return;

   button = guiToolbarAdd( ctx, window, paritem( ctx, 1 ), paritem( ctx, 3 ), toolTip, shortcut, 1 );
   if( button != 0 )
   {
      ArrayAdd( actions, paritem( ctx, 2 ) );
      retni( ctx, button );
   }
}

// Add a gap between buttons
// oToolbar:AddSeparator() --> self
FUNC_STATIC( GUITOOLBAR_ADDSEPARATOR )
{
   HWND window = guiSelfHandle( ctx, "GUITOOLBAR:ADDSEPARATOR" );

   if( window != NULL )
   {
      guiToolbarSeparator( ctx, window );
      guiReturnSelf( ctx );
   }
}

// Remove all buttons, e.g. when another part of the program takes the bar
// oToolbar:Clear() --> self
FUNC_STATIC( GUITOOLBAR_CLEAR )
{
   HWND window = guiSelfHandle( ctx, "GUITOOLBAR:CLEAR" );
   ITEM *actions = objDataSlot( ctx, 1 );

   if( window == NULL || actions == NULL )
      return;

   guiToolbarClear( window );
   ArrayNew( actions, 0 );
   guiReturnSelf( ctx );
}

// Make button nButton active or grey; a grey button and its cShortcut do nothing
// oToolbar:Enable( nButton, lEnable ) --> self
FUNC_STATIC( GUITOOLBAR_ENABLE )
{
   HWND window = guiSelfHandle( ctx, "GUITOOLBAR:ENABLE" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || !ARG_ISLOG( ctx, 2 ) || !guiToolbarEnable( window, parni( ctx, 1 ), parl( ctx, 2 ) ) )
   {
      guiRaise( ctx, "GUITOOLBAR:ENABLE" );
      return;
   }

   guiReturnSelf( ctx );
}

// Text color of the buttons (0xRRGGBB), NIL for the system color
// oToolbar:foreground --> nColor
FUNC_STATIC( GUITOOLBAR_GETFOREGROUND )
{
   guiToolbarColor( ctx, GUI_COLOR_FOREGROUND );
}

// oToolbar:foreground := nColor, NIL returns to the system color
FUNC_STATIC( GUITOOLBAR_SETFOREGROUND )
{
   guiToolbarSetColor( ctx, GUI_COLOR_FOREGROUND );
}

// Color of the bar and of the buttons, NIL for the system color
// oToolbar:background --> nColor
FUNC_STATIC( GUITOOLBAR_GETBACKGROUND )
{
   guiToolbarColor( ctx, GUI_COLOR_BACKGROUND );
}

// oToolbar:background := nColor, NIL returns to the system color
FUNC_STATIC( GUITOOLBAR_SETBACKGROUND )
{
   guiToolbarSetColor( ctx, GUI_COLOR_BACKGROUND );
}

// Text color of the button under the mouse, NIL for the system color
// oToolbar:hoverForeground --> nColor
FUNC_STATIC( GUITOOLBAR_GETHOVERFOREGROUND )
{
   guiToolbarColor( ctx, GUI_COLOR_HOVERFOREGROUND );
}

// oToolbar:hoverForeground := nColor, NIL returns to the system color
FUNC_STATIC( GUITOOLBAR_SETHOVERFOREGROUND )
{
   guiToolbarSetColor( ctx, GUI_COLOR_HOVERFOREGROUND );
}

// Color of the button under the mouse, NIL for the system color
// oToolbar:hoverBackground --> nColor
FUNC_STATIC( GUITOOLBAR_GETHOVERBACKGROUND )
{
   guiToolbarColor( ctx, GUI_COLOR_HOVERBACKGROUND );
}

// oToolbar:hoverBackground := nColor, NIL returns to the system color
FUNC_STATIC( GUITOOLBAR_SETHOVERBACKGROUND )
{
   guiToolbarSetColor( ctx, GUI_COLOR_HOVERBACKGROUND );
}

// Text color of the button held down by the mouse, NIL for the system color
// oToolbar:pressForeground --> nColor
FUNC_STATIC( GUITOOLBAR_GETPRESSFOREGROUND )
{
   guiToolbarColor( ctx, GUI_COLOR_PRESSFOREGROUND );
}

// oToolbar:pressForeground := nColor, NIL returns to the system color
FUNC_STATIC( GUITOOLBAR_SETPRESSFOREGROUND )
{
   guiToolbarSetColor( ctx, GUI_COLOR_PRESSFOREGROUND );
}

// Color of the button held down by the mouse, NIL for the system color
// oToolbar:pressBackground --> nColor
FUNC_STATIC( GUITOOLBAR_GETPRESSBACKGROUND )
{
   guiToolbarColor( ctx, GUI_COLOR_PRESSBACKGROUND );
}

// oToolbar:pressBackground := nColor, NIL returns to the system color
FUNC_STATIC( GUITOOLBAR_SETPRESSBACKGROUND )
{
   guiToolbarSetColor( ctx, GUI_COLOR_PRESSBACKGROUND );
}

// Receive a click of button nButton (internal)
// GUI_EVENT_COMMAND of oToolbar( nCode, nButton ) --> NIL
FUNC_STATIC( GUITOOLBAR_COMMAND )
{
   const ITEM *actions = objDataSlot( ctx, 1 );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[1];

   if( parni( ctx, 1 ) != BN_CLICKED || actions == NULL || !IS_ARRAY( actions ) || parni( ctx, 2 ) < 1 )
      return;

   if( !ArrayGet( actions, ( size_t )parni( ctx, 2 ), &block ) )
      return;

   /* A button of AddMenu() opens its menu */
   if( IS_OBJECT( &block ) )
   {
      HWND toolbar = guiSelfHandle( ctx, "GUITOOLBAR:ADDMENU" );
      HMENU menu = guiObjectMenu( ctx, &block, "GUITOOLBAR:ADDMENU" );

      guiToolbarPopup( toolbar, parni( ctx, 2 ), menu );
      return;
   }

   if( !IS_BLOCK( &block ) )
      return;

   args[0] = ( ARG ){ ctx->self, 0 };
   evalBlock( ctx, &result, &block, 1, args );
}

// Bar of buttons with a picture and the text on the right, drawn by the system or in the colors set
// guiToolbar() --> oToolbar
FUNC( GUITOOLBAR )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUITOOLBAR" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ACTIONS", 1 );
      clsSetScope( class, "ACTIONS",              OO_CLSTP_HIDDEN );

      // Methods
      clsAdd( class, "NEW",                       FUNCNAME( GUITOOLBAR_NEW ) );
      clsAdd( class, "ADD",                       FUNCNAME( GUITOOLBAR_ADD ) );
      clsAdd( class, "ADDMENU",                   FUNCNAME( GUITOOLBAR_ADDMENU ) );
      clsAdd( class, "ADDSEPARATOR",              FUNCNAME( GUITOOLBAR_ADDSEPARATOR ) );
      clsAdd( class, "CLEAR",                     FUNCNAME( GUITOOLBAR_CLEAR ) );
      clsAdd( class, "ENABLE",                    FUNCNAME( GUITOOLBAR_ENABLE ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "FOREGROUND",          FUNCNAME( GUITOOLBAR_GETFOREGROUND ) );
      clsAddAssign( class, "FOREGROUND",          FUNCNAME( GUITOOLBAR_SETFOREGROUND ) );
      clsAddAccess( class, "BACKGROUND",          FUNCNAME( GUITOOLBAR_GETBACKGROUND ) );
      clsAddAssign( class, "BACKGROUND",          FUNCNAME( GUITOOLBAR_SETBACKGROUND ) );
      clsAddAccess( class, "HOVERFOREGROUND",     FUNCNAME( GUITOOLBAR_GETHOVERFOREGROUND ) );
      clsAddAssign( class, "HOVERFOREGROUND", FUNCNAME( GUITOOLBAR_SETHOVERFOREGROUND ) );
      clsAddAccess( class, "HOVERBACKGROUND", FUNCNAME( GUITOOLBAR_GETHOVERBACKGROUND ) );
      clsAddAssign( class, "HOVERBACKGROUND", FUNCNAME( GUITOOLBAR_SETHOVERBACKGROUND ) );
      clsAddAccess( class, "PRESSFOREGROUND", FUNCNAME( GUITOOLBAR_GETPRESSFOREGROUND ) );
      clsAddAssign( class, "PRESSFOREGROUND", FUNCNAME( GUITOOLBAR_SETPRESSFOREGROUND ) );
      clsAddAccess( class, "PRESSBACKGROUND", FUNCNAME( GUITOOLBAR_GETPRESSBACKGROUND ) );
      clsAddAssign( class, "PRESSBACKGROUND", FUNCNAME( GUITOOLBAR_SETPRESSBACKGROUND ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUITOOLBAR_COMMAND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiSidebar
   --------------------------------------------------------------------------------------------- */

// Create a sidebar without pages at the left edge of the window, between the bars at the top and at the bottom;
// the panels filling the window make room for it; a toolbar "Left" does not go together with it
// guiSidebar():New( oWindow ) --> self
FUNC_STATIC( GUISIDEBAR_NEW )
{
   ITEM *actions = objDataSlot( ctx, 1 );
   ITEM *items = objDataSlot( ctx, 3 );
   ITEM buttons __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   guiSidebarNew( ctx );
   if( actions != NULL && !IS_ARRAY( actions ) )
   {
      ArrayNew( actions, 0 );
      ArrayNew( &buttons, 0 );
      ArrayAdd( actions, &buttons );
   }

   if( items != NULL && !IS_ARRAY( items ) )
      ArrayNew( items, 0 );
}

// Add a page: its PNG or BMP picture or guiFontIcon on the strip and a panel for its controls, under the header of its
// actions at the top; a click on the picture shows the panel, a click on the picture of the shown page hides it;
// cToolTip is the tip of the picture and the name of the page in the menu of the strip, cShortcut is written as in
// guiMenu; with oMenu the panel shows the items of the guiMenu one under another: a click on a command runs it,
// a click on a drop-down menu opens it at the right; returns the number of the page, counted from 1
// oSidebar:AddButton( cBitmap, [cToolTip], [cShortcut], [oMenu] ) --> nPage
FUNC_STATIC( GUISIDEBAR_ADDBUTTON )
{
   ITEM page __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM blocks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:ADDBUTTON" );
   ITEM *actions = objDataSlot( ctx, 1 );
   HMENU menu = NULL;
   int number, valid;

   if( window == NULL || actions == NULL || !IS_ARRAY( actions ) )
      return;

   valid = guiIsPicture( paritem( ctx, 1 ) ) && ( ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) );
   if( !valid || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISCHAR( ctx, 3 ) ) )
   {
      guiRaise( ctx, "GUISIDEBAR:ADDBUTTON" );
      return;
   }

   if( !ARG_ISNIL( ctx, 4 ) )
   {
      menu = guiObjectMenu( ctx, paritem( ctx, 4 ), "GUISIDEBAR:ADDBUTTON" );
      if( menu == NULL )
         return;
   }

   if( !objCreate( ctx, &page, clsRequire( "GUIPANEL", GUIPANEL ) ) )
      return;

   number = guiSidebarAdd( ctx, window, &page, menu );
   if( number != 0 )
   {
      ArrayNew( &blocks, 0 );
      ArrayAdd( actions, &blocks );
      retni( ctx, number );
   }
}

// Return the panel of page nPage; controls are created on it as on a window
// oSidebar:Panel( nPage ) --> oPanel
FUNC_STATIC( GUISIDEBAR_PANEL )
{
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:PANEL" );

   if( window != NULL )
      guiSidebarPanel( ctx, window, parni( ctx, 1 ) );
}

// Add a button with a PNG or BMP picture or a guiFontIcon at the right of the header of page nPage, shown with the
// page; bAction runs on click and receives the sidebar
// oSidebar:AddAction( nPage, cBitmap, bAction, [cToolTip] ) --> self
FUNC_STATIC( GUISIDEBAR_ADDACTION )
{
   ITEM blocks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:ADDACTION" );
   ITEM *actions = objDataSlot( ctx, 1 );
   int valid;

   if( window == NULL || actions == NULL )
      return;

   valid = ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 1 && guiIsPicture( paritem( ctx, 2 ) ) && ARG_ISBLOCK( ctx, 3 );
   if( !valid || ( !ARG_ISNIL( ctx, 4 ) && !ARG_ISCHAR( ctx, 4 ) ) )
   {
      guiRaise( ctx, "GUISIDEBAR:ADDACTION" );
      return;
   }

   if( !guiSidebarAddButton( ctx, window, parni( ctx, 1 ), paritem( ctx, 2 ), paritem( ctx, 4 ) ) )
      return;

   if( ArrayGet( actions, ( size_t )parni( ctx, 1 ) + 1, &blocks ) )
      ArrayAdd( &blocks, paritem( ctx, 3 ) );

   guiReturnSelf( ctx );
}

// Add a button with a PNG or BMP picture or a guiFontIcon at the bottom of the strip, e.g. for the settings; bAction
// runs on click and receives the sidebar
// oSidebar:AddGlobal( cBitmap, bAction, [cToolTip] ) --> self
FUNC_STATIC( GUISIDEBAR_ADDGLOBAL )
{
   ITEM blocks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:ADDGLOBAL" );
   ITEM *actions = objDataSlot( ctx, 1 );

   if( window == NULL || actions == NULL )
      return;

   if( !guiIsPicture( paritem( ctx, 1 ) ) || !ARG_ISBLOCK( ctx, 2 ) || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISCHAR( ctx, 3 ) ) )
   {
      guiRaise( ctx, "GUISIDEBAR:ADDGLOBAL" );
      return;
   }

   if( !guiSidebarAddButton( ctx, window, 0, paritem( ctx, 1 ), paritem( ctx, 3 ) ) )
      return;

   if( ArrayGet( actions, 1, &blocks ) )
      ArrayAdd( &blocks, paritem( ctx, 2 ) );

   guiReturnSelf( ctx );
}

// Add a section to page nPage: a panel for its controls under a header with an arrow and cTitle; a click on the
// header opens or closes the panel, the open panels share the height of the page
// oSidebar:AddSection( nPage, cTitle ) --> oPanel
FUNC_STATIC( GUISIDEBAR_ADDSECTION )
{
   ITEM section __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:ADDSECTION" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || !ARG_ISCHAR( ctx, 2 ) )
   {
      guiRaise( ctx, "GUISIDEBAR:ADDSECTION" );
      return;
   }

   if( objCreate( ctx, &section, clsRequire( "GUIPANEL", GUIPANEL ) ) )
      guiSidebarAddSection( ctx, window, &section );
}

// Add a row to the list of page nPage, as in a list of extensions: the PNG or BMP picture or guiFontIcon at the left,
// cTitle in bold, cText under it and cInfo at the bottom; a click on the row runs bAction, a click on the button of
// the settings at the right of cInfo, shown with bSettings, runs bSettings; both receive the sidebar and the number
// of the row; the list scrolls when it does not fit the panel; returns the number of the row, counted from 1
// oSidebar:AddItem( nPage, cBitmap, cTitle, [cText], [cInfo], [bAction], [bSettings] ) --> nItem
FUNC_STATIC( GUISIDEBAR_ADDITEM )
{
   ITEM empty __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM rows __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM blocks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:ADDITEM" );
   ITEM *items = objDataSlot( ctx, 3 );
   int number, valid;

   if( window == NULL || items == NULL )
      return;

   valid = ARG_ISNUM( ctx, 1 ) && guiIsPicture( paritem( ctx, 2 ) ) && ARG_ISCHAR( ctx, 3 );
   valid = valid && ( ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ) ) && ( ARG_ISNIL( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ) );
   valid = valid && ( ARG_ISNIL( ctx, 6 ) || ARG_ISBLOCK( ctx, 6 ) ) && ( ARG_ISNIL( ctx, 7 ) || ARG_ISBLOCK( ctx, 7 ) );
   if( !valid )
   {
      guiRaise( ctx, "GUISIDEBAR:ADDITEM" );
      return;
   }

   number = guiSidebarAddItem( ctx, window, parni( ctx, 1 ) );
   if( number == 0 )
      return;

   // ITEMS keeps for every page the array of its rows, each row { bAction, bSettings }
   while( ArrayLen( items ) < parni( ctx, 1 ) )
   {
      ArrayNew( &empty, 0 );
      ArrayAdd( items, &empty );
   }

   ArrayGet( items, ( size_t )parni( ctx, 1 ), &rows );
   ArrayNew( &blocks, 2 );
   if( ARG_ISBLOCK( ctx, 6 ) )
      ArraySet( &blocks, 1, paritem( ctx, 6 ) );

   if( ARG_ISBLOCK( ctx, 7 ) )
      ArraySet( &blocks, 2, paritem( ctx, 7 ) );

   ArrayAdd( &rows, &blocks );
   retni( ctx, number );
}

// Remove every row of the list of page nPage, e.g. before the list is filled again
// oSidebar:ClearItems( nPage ) --> self
FUNC_STATIC( GUISIDEBAR_CLEARITEMS )
{
   ITEM empty __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:CLEARITEMS" );
   ITEM *items = objDataSlot( ctx, 3 );

   if( window == NULL || items == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || !guiSidebarClearItems( window, parni( ctx, 1 ) ) )
   {
      guiRaise( ctx, "GUISIDEBAR:CLEARITEMS" );
      return;
   }

   if( ArrayLen( items ) >= parni( ctx, 1 ) )
   {
      ArrayNew( &empty, 0 );
      ArraySet( items, ( size_t )parni( ctx, 1 ), &empty );
   }

   guiReturnSelf( ctx );
}

// Show nCount in a circle at the bottom right of the picture of page nPage, e.g. the number of new things;
// 0 hides it, above 99 it shows 99+
// oSidebar:Badge( nPage, nCount ) --> self
FUNC_STATIC( GUISIDEBAR_BADGE )
{
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:BADGE" );
   int valid;

   if( window == NULL )
      return;

   valid = ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ) && parni( ctx, 2 ) >= 0;
   if( !valid || !guiSidebarBadge( window, parni( ctx, 1 ), parni( ctx, 2 ) ) )
   {
      guiRaise( ctx, "GUISIDEBAR:BADGE" );
      return;
   }

   guiReturnSelf( ctx );
}

// Return the number of the shown page, 0 when the panel is hidden
// oSidebar:page --> nPage
FUNC_STATIC( GUISIDEBAR_GETPAGE )
{
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:PAGE" );

   if( window != NULL )
      retni( ctx, guiSidebarPage( window ) );
}

// Show page nPage; 0 hides the panel and the window takes its room
// oSidebar:page := nPage
FUNC_STATIC( GUISIDEBAR_SETPAGE )
{
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:PAGE" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUISIDEBAR:PAGE" );
      return;
   }

   guiSidebarSelect( ctx, window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the width of the panel (logical pixels), without the strip of pictures; 260 at the start
// oSidebar:width --> nWidth
FUNC_STATIC( GUISIDEBAR_GETWIDTH )
{
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:WIDTH" );

   if( window != NULL )
      retni( ctx, guiSidebarWidth( window ) );
}

// Set the width of the panel, at least 170; the mouse changes it by dragging the right edge of the panel
// oSidebar:width := nWidth
FUNC_STATIC( GUISIDEBAR_SETWIDTH )
{
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR:WIDTH" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUISIDEBAR:WIDTH" );
      return;
   }

   guiSidebarSetWidth( window, parni( ctx, 1 ) );
   retni( ctx, guiSidebarWidth( window ) );
}

// Color of the strip of pictures (0xRRGGBB), NIL for the color of the panel a shade towards its text
// oSidebar:barBackground --> nColor
FUNC_STATIC( GUISIDEBAR_GETBARBACKGROUND )
{
   guiSidebarColor( ctx, GUI_SIDEBAR_COLOR_BAR );
}

// oSidebar:barBackground := nColor, NIL returns to the default color
FUNC_STATIC( GUISIDEBAR_SETBARBACKGROUND )
{
   guiSidebarSetColor( ctx, GUI_SIDEBAR_COLOR_BAR );
}

// Color of the mark at the picture of the shown page, NIL for the selection color of the system
// oSidebar:accent --> nColor
FUNC_STATIC( GUISIDEBAR_GETACCENT )
{
   guiSidebarColor( ctx, GUI_SIDEBAR_COLOR_ACCENT );
}

// oSidebar:accent := nColor, NIL returns to the system color
FUNC_STATIC( GUISIDEBAR_SETACCENT )
{
   guiSidebarSetColor( ctx, GUI_SIDEBAR_COLOR_ACCENT );
}

// Run the block of button nButton of page nPage, of the strip for 0 (internal)
// GUI_EVENT_COMMAND of oSidebar( nPage, nButton ) --> NIL
FUNC_STATIC( GUISIDEBAR_COMMAND )
{
   const ITEM *actions = objDataSlot( ctx, 1 );
   ITEM blocks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[1];

   if( actions == NULL || parni( ctx, 1 ) < 0 || parni( ctx, 2 ) < 1 )
      return;

   if( !ArrayGet( actions, ( size_t )parni( ctx, 1 ) + 1, &blocks ) )
      return;

   if( !ArrayGet( &blocks, ( size_t )parni( ctx, 2 ), &block ) || !IS_BLOCK( &block ) )
      return;

   args[0] = ( ARG ){ ctx->self, 0 };
   evalBlock( ctx, &result, &block, 1, args );
}

// Run OnChange with the sidebar and the number of the shown page after a click on the strip (internal)
// GUI_EVENT_CHANGE of oSidebar() --> NIL
FUNC_STATIC( GUISIDEBAR_CHANGE )
{
   const ITEM *data = objDataSlot( ctx, 2 );
   HWND window = guiSelfHandle( ctx, "GUISIDEBAR" );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM page __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[2];

   if( window == NULL || data == NULL || !IS_BLOCK( data ) )
      return;

   ItemCopy( &block, data );
   ItemPutNI( &page, guiSidebarPage( window ) );
   args[0] = ( ARG ){ ctx->self, 0 };
   args[1] = ( ARG ){ &page, 0 };
   evalBlock( ctx, &result, &block, 2, args );
}

// Run the block of row nItem of the list of page nPage: bAction for nPart 1, bSettings for nPart 2 (internal)
// GUI_EVENT_ITEM of oSidebar( nPage, nItem, nPart ) --> NIL
FUNC_STATIC( GUISIDEBAR_ITEM )
{
   const ITEM *items = objDataSlot( ctx, 3 );
   ITEM rows __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM blocks __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM number __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[2];

   if( !ArrayGet( items, ( size_t )parni( ctx, 1 ), &rows ) )
      return;

   if( !ArrayGet( &rows, ( size_t )parni( ctx, 2 ), &blocks ) )
      return;

   if( !ArrayGet( &blocks, ( size_t )parni( ctx, 3 ), &block ) || !IS_BLOCK( &block ) )
      return;

   ItemPutNI( &number, parni( ctx, 2 ) );
   args[0] = ( ARG ){ ctx->self, 0 };
   args[1] = ( ARG ){ &number, 0 };
   evalBlock( ctx, &result, &block, 2, args );
}

// Sidebar as in code editors: a strip of page pictures at the left with buttons at its bottom and the panel of
// the shown page with its title and actions; OnChange receives the sidebar and the number of the shown page
// guiSidebar() --> oSidebar
FUNC( GUISIDEBAR )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 3, "GUISIDEBAR" );

      // Parent class
      clsAddParent( class, clsRequire( "GUIWINDOW", GUIWINDOW ) );

      // Instance variables
      clsAddData( class, "ACTIONS", 1 );
      clsSetScope( class, "ACTIONS",            OO_CLSTP_HIDDEN );
      clsAddData( class, "ONCHANGE", 2 );
      clsSetDataType( class, "ONCHANGE",        OO_VALUE_CODEBLOCK );
      clsAddData( class, "ITEMS", 3 );
      clsSetScope( class, "ITEMS",              OO_CLSTP_HIDDEN );

      // Methods
      clsAdd( class, "NEW",                     FUNCNAME( GUISIDEBAR_NEW ) );
      clsAdd( class, "ADDBUTTON",               FUNCNAME( GUISIDEBAR_ADDBUTTON ) );
      clsAdd( class, "PANEL",                   FUNCNAME( GUISIDEBAR_PANEL ) );
      clsAdd( class, "ADDACTION",               FUNCNAME( GUISIDEBAR_ADDACTION ) );
      clsAdd( class, "ADDGLOBAL",               FUNCNAME( GUISIDEBAR_ADDGLOBAL ) );
      clsAdd( class, "BADGE",                   FUNCNAME( GUISIDEBAR_BADGE ) );
      clsAdd( class, "ADDSECTION",              FUNCNAME( GUISIDEBAR_ADDSECTION ) );
      clsAdd( class, "ADDITEM",                 FUNCNAME( GUISIDEBAR_ADDITEM ) );
      clsAdd( class, "CLEARITEMS",              FUNCNAME( GUISIDEBAR_CLEARITEMS ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "PAGE",              FUNCNAME( GUISIDEBAR_GETPAGE ) );
      clsAddAssign( class, "PAGE",              FUNCNAME( GUISIDEBAR_SETPAGE ) );
      clsAddAccess( class, "WIDTH",             FUNCNAME( GUISIDEBAR_GETWIDTH ) );
      clsAddAssign( class, "WIDTH",             FUNCNAME( GUISIDEBAR_SETWIDTH ) );
      clsAddAccess( class, "BARBACKGROUND",     FUNCNAME( GUISIDEBAR_GETBARBACKGROUND ) );
      clsAddAssign( class, "BARBACKGROUND",     FUNCNAME( GUISIDEBAR_SETBARBACKGROUND ) );
      clsAddAccess( class, "ACCENT",            FUNCNAME( GUISIDEBAR_GETACCENT ) );
      clsAddAssign( class, "ACCENT",            FUNCNAME( GUISIDEBAR_SETACCENT ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUISIDEBAR_COMMAND ) );
      guiHandlerAdd( class, GUI_EVENT_CHANGE, FUNCNAME( GUISIDEBAR_CHANGE ) );
      guiHandlerAdd( class, GUI_EVENT_ITEM, FUNCNAME( GUISIDEBAR_ITEM ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiDatePicker
   --------------------------------------------------------------------------------------------- */

// Create a date field with a drop-down calendar; default size 120 x 23
// guiDatePicker():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUIDATEPICKER_NEW )
{
   guiControlNew( ctx, GUI_DATEPICKER, 120, 23, 0 );
}

// Return the selected date
// oDate:value --> dDate
FUNC_STATIC( GUIDATEPICKER_GETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUIDATEPICKER:VALUE" );

   if( window != NULL )
      retdl( ctx, guiDateValue( window ) );
}

// Select a date; an empty date is not allowed
// oDate:value := dDate
FUNC_STATIC( GUIDATEPICKER_SETVALUE )
{
   const ITEM *value = paritem( ctx, 1 );
   HWND window = guiSelfHandle( ctx, "GUIDATEPICKER:VALUE" );

   if( window == NULL )
      return;

   if( value == NULL || !IS_DATE( value ) || !guiDateSetValue( window, pardl( ctx, 1 ) ) )
   {
      guiRaise( ctx, "GUIDATEPICKER:VALUE" );
      return;
   }

   ItemReturn( ctx, value );
}

// Run OnChange when the user changes the date (internal)
// GUI_EVENT_NOTIFY of oDate( nCode ) --> NIL
FUNC_STATIC( GUIDATEPICKER_NOTIFY )
{
   if( parni( ctx, 1 ) == ( int )DTN_DATETIMECHANGE )
      guiEvent( ctx, 1 );
}

// Date field; :value is a DATE, OnChange runs when the user changes it and receives the control
// guiDatePicker() --> oDate
FUNC( GUIDATEPICKER )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUIDATEPICKER" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONCHANGE", 1 );
      clsSetDataType( class, "ONCHANGE", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                  FUNCNAME( GUIDATEPICKER_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "VALUE",          FUNCNAME( GUIDATEPICKER_GETVALUE ) );
      clsAddAssign( class, "VALUE",          FUNCNAME( GUIDATEPICKER_SETVALUE ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_NOTIFY, FUNCNAME( GUIDATEPICKER_NOTIFY ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiSlider
   --------------------------------------------------------------------------------------------- */

// Create a horizontal slider with the range 0 to 100; default size 200 x 30
// guiSlider():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUISLIDER_NEW )
{
   guiControlNew( ctx, GUI_SLIDER, 200, 30, 0 );
}

// Return the position of the slider
// oSlider:value --> nValue
FUNC_STATIC( GUISLIDER_GETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUISLIDER:VALUE" );

   if( window != NULL )
      retni( ctx, guiSliderGet( window, GUI_RANGE_VALUE ) );
}

// Move the slider to a position between the minimum and the maximum
// oSlider:value := nValue
FUNC_STATIC( GUISLIDER_SETVALUE )
{
   HWND window = guiSelfHandle( ctx, "GUISLIDER:VALUE" );
   int minimum, maximum;

   if( window == NULL )
      return;

   minimum = guiSliderGet( window, GUI_RANGE_MINIMUM );
   maximum = guiSliderGet( window, GUI_RANGE_MAXIMUM );
   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < minimum || parni( ctx, 1 ) > maximum )
   {
      guiRaise( ctx, "GUISLIDER:VALUE" );
      return;
   }

   guiSliderSet( window, GUI_RANGE_VALUE, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the lowest position
// oSlider:minimum --> nMinimum
FUNC_STATIC( GUISLIDER_GETMINIMUM )
{
   HWND window = guiSelfHandle( ctx, "GUISLIDER:MINIMUM" );

   if( window != NULL )
      retni( ctx, guiSliderGet( window, GUI_RANGE_MINIMUM ) );
}

// Set the lowest position; it must not be above the maximum
// oSlider:minimum := nMinimum
FUNC_STATIC( GUISLIDER_SETMINIMUM )
{
   HWND window = guiSelfHandle( ctx, "GUISLIDER:MINIMUM" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) > guiSliderGet( window, GUI_RANGE_MAXIMUM ) )
   {
      guiRaise( ctx, "GUISLIDER:MINIMUM" );
      return;
   }

   guiSliderSet( window, GUI_RANGE_MINIMUM, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Return the highest position
// oSlider:maximum --> nMaximum
FUNC_STATIC( GUISLIDER_GETMAXIMUM )
{
   HWND window = guiSelfHandle( ctx, "GUISLIDER:MAXIMUM" );

   if( window != NULL )
      retni( ctx, guiSliderGet( window, GUI_RANGE_MAXIMUM ) );
}

// Set the highest position; it must not be below the minimum
// oSlider:maximum := nMaximum
FUNC_STATIC( GUISLIDER_SETMAXIMUM )
{
   HWND window = guiSelfHandle( ctx, "GUISLIDER:MAXIMUM" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) < guiSliderGet( window, GUI_RANGE_MINIMUM ) )
   {
      guiRaise( ctx, "GUISLIDER:MAXIMUM" );
      return;
   }

   guiSliderSet( window, GUI_RANGE_MAXIMUM, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Run OnChange while the user moves the slider (internal)
// GUI_EVENT_COMMAND of oSlider( nCode ) --> NIL
FUNC_STATIC( GUISLIDER_COMMAND )
{
   if( parni( ctx, 1 ) != TB_ENDTRACK )
      guiEvent( ctx, 1 );
}

// Slider; OnChange runs while the user moves it and receives the control
// guiSlider() --> oSlider
FUNC( GUISLIDER )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUISLIDER" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONCHANGE", 1 );
      clsSetDataType( class, "ONCHANGE", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                  FUNCNAME( GUISLIDER_NEW ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "VALUE",          FUNCNAME( GUISLIDER_GETVALUE ) );
      clsAddAssign( class, "VALUE",          FUNCNAME( GUISLIDER_SETVALUE ) );
      clsAddAccess( class, "MINIMUM",        FUNCNAME( GUISLIDER_GETMINIMUM ) );
      clsAddAssign( class, "MINIMUM",        FUNCNAME( GUISLIDER_SETMINIMUM ) );
      clsAddAccess( class, "MAXIMUM",        FUNCNAME( GUISLIDER_GETMAXIMUM ) );
      clsAddAssign( class, "MAXIMUM",        FUNCNAME( GUISLIDER_SETMAXIMUM ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_COMMAND, FUNCNAME( GUISLIDER_COMMAND ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiListView
   --------------------------------------------------------------------------------------------- */

// Create a table with columns and rows of text; default size 300 x 200
// guiListView():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUILISTVIEW_NEW )
{
   guiControlNew( ctx, GUI_LISTVIEW, 300, 200, 0 );
}

// Add a column; nAlign is 0 left, 1 right, 2 center (the first column is always left)
// oList:AddColumn( cTitle, [nWidth], [nAlign] ) --> nColumn
FUNC_STATIC( GUILISTVIEW_ADDCOLUMN )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:ADDCOLUMN" );
   int width = parnidef( ctx, 2, 100 );
   int align = parnidef( ctx, 3, 0 );
   int column;

   if( window == NULL )
      return;

   column = guiListViewAddColumn( ctx, window, paritem( ctx, 1 ), width, align );
   if( column != 0 )
      retni( ctx, column );
}

// Append a row; aValues holds the texts of the first columns
// oList:AddRow( aValues ) --> nRow
FUNC_STATIC( GUILISTVIEW_ADDROW )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:ADDROW" );
   int row;

   if( window != NULL && ( row = guiListViewAddRow( ctx, window, paritem( ctx, 1 ) ) ) != 0 )
      retni( ctx, row );
}

// Return the text of a cell
// oList:Cell( nRow, nColumn ) --> cText
FUNC_STATIC( GUILISTVIEW_CELL )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:CELL" );

   if( window != NULL )
      guiListViewCell( ctx, window, parni( ctx, 1 ), parni( ctx, 2 ) );
}

// Change the text of a cell
// oList:SetCell( nRow, nColumn, cText ) --> self
FUNC_STATIC( GUILISTVIEW_SETCELL )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:SETCELL" );

   if( window != NULL )
   {
      guiListViewSetCell( ctx, window, parni( ctx, 1 ), parni( ctx, 2 ), paritem( ctx, 3 ) );
      guiReturnSelf( ctx );
   }
}

// Delete a row
// oList:Delete( nRow ) --> self
FUNC_STATIC( GUILISTVIEW_DELETE )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:DELETE" );

   if( window != NULL )
   {
      guiListViewDelete( ctx, window, parni( ctx, 1 ) );
      guiReturnSelf( ctx );
   }
}

// Delete all rows; the columns stay
// oList:Clear() --> self
FUNC_STATIC( GUILISTVIEW_CLEAR )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:CLEAR" );

   if( window != NULL )
   {
      guiListViewClear( window );
      guiReturnSelf( ctx );
   }
}

// Return the number of rows
// oList:count --> nCount
FUNC_STATIC( GUILISTVIEW_COUNT )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:COUNT" );

   if( window != NULL )
      retni( ctx, guiListViewCount( window ) );
}

// Return the number of columns
// oList:columnCount --> nCount
FUNC_STATIC( GUILISTVIEW_COLUMNCOUNT )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:COLUMNCOUNT" );

   if( window != NULL )
      retni( ctx, guiListViewColumnCount( window ) );
}

// Return the selected row, 0 when nothing is selected
// oList:selected --> nRow
FUNC_STATIC( GUILISTVIEW_GETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:SELECTED" );

   if( window != NULL )
      retni( ctx, guiListViewSelected( window ) );
}

// Select a row and scroll it into view; 0 clears the selection
// oList:selected := nRow
FUNC_STATIC( GUILISTVIEW_SETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUILISTVIEW:SELECTED" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUILISTVIEW:SELECTED" );
      return;
   }

   guiListViewSetSelected( ctx, window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Run OnSelect or OnDoubleClick for the user action (internal)
// GUI_EVENT_NOTIFY of oList( nCode, nRow ) --> NIL
FUNC_STATIC( GUILISTVIEW_NOTIFY )
{
   if( parni( ctx, 1 ) == ( int )LVN_ITEMCHANGED && parni( ctx, 2 ) > 0 )
      guiEvent( ctx, 1 );
   else if( parni( ctx, 1 ) == ( int )NM_DBLCLK )
      guiEvent( ctx, 2 );
}

// Table of text rows; OnSelect and OnDoubleClick receive the control
// guiListView() --> oList
FUNC( GUILISTVIEW )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 2, "GUILISTVIEW" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONSELECT", 1 );
      clsSetDataType( class, "ONSELECT",          OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONDOUBLECLICK", 2 );
      clsSetDataType( class, "ONDOUBLECLICK", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                       FUNCNAME( GUILISTVIEW_NEW ) );
      clsAdd( class, "ADDCOLUMN",                 FUNCNAME( GUILISTVIEW_ADDCOLUMN ) );
      clsAdd( class, "ADDROW",                    FUNCNAME( GUILISTVIEW_ADDROW ) );
      clsAdd( class, "CELL",                      FUNCNAME( GUILISTVIEW_CELL ) );
      clsAdd( class, "SETCELL",                   FUNCNAME( GUILISTVIEW_SETCELL ) );
      clsAdd( class, "DELETE",                    FUNCNAME( GUILISTVIEW_DELETE ) );
      clsAdd( class, "CLEAR",                     FUNCNAME( GUILISTVIEW_CLEAR ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "COUNT",               FUNCNAME( GUILISTVIEW_COUNT ) );
      clsAddAccess( class, "COLUMNCOUNT",         FUNCNAME( GUILISTVIEW_COLUMNCOUNT ) );
      clsAddAccess( class, "SELECTED",            FUNCNAME( GUILISTVIEW_GETSELECTED ) );
      clsAddAssign( class, "SELECTED",            FUNCNAME( GUILISTVIEW_SETSELECTED ) );
      clsAddAccess( class, "VALUE",               FUNCNAME( GUILISTVIEW_GETSELECTED ) );
      clsAddAssign( class, "VALUE",               FUNCNAME( GUILISTVIEW_SETSELECTED ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_NOTIFY, FUNCNAME( GUILISTVIEW_NOTIFY ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiTreeView
   --------------------------------------------------------------------------------------------- */

// Create a tree; default size 200 x 200
// guiTreeView():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUITREEVIEW_NEW )
{
   guiControlNew( ctx, GUI_TREEVIEW, 200, 200, 0 );
}

// Add an item at the end of the root or of a parent item; the handle stays valid until Clear()
// oTree:Add( cText, [hParent] ) --> hItem
FUNC_STATIC( GUITREEVIEW_ADD )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:ADD" );

   if( window != NULL )
      guiTreeAdd( ctx, window, paritem( ctx, 1 ), paritem( ctx, 2 ) );
}

// Return the text of an item
// oTree:ItemText( hItem ) --> cText
FUNC_STATIC( GUITREEVIEW_ITEMTEXT )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:ITEMTEXT" );

   if( window != NULL )
      guiTreeText( ctx, window, paritem( ctx, 1 ) );
}

// Change the text of an item
// oTree:SetItemText( hItem, cText ) --> self
FUNC_STATIC( GUITREEVIEW_SETITEMTEXT )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:SETITEMTEXT" );

   if( window != NULL )
   {
      guiTreeSetText( ctx, window, paritem( ctx, 1 ), paritem( ctx, 2 ) );
      guiReturnSelf( ctx );
   }
}

// Show the children of an item
// oTree:Expand( hItem ) --> self
FUNC_STATIC( GUITREEVIEW_EXPAND )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:EXPAND" );

   if( window != NULL )
   {
      guiTreeExpand( ctx, window, paritem( ctx, 1 ), 1 );
      guiReturnSelf( ctx );
   }
}

// Hide the children of an item
// oTree:Collapse( hItem ) --> self
FUNC_STATIC( GUITREEVIEW_COLLAPSE )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:COLLAPSE" );

   if( window != NULL )
   {
      guiTreeExpand( ctx, window, paritem( ctx, 1 ), 0 );
      guiReturnSelf( ctx );
   }
}

// Delete all items
// oTree:Clear() --> self
FUNC_STATIC( GUITREEVIEW_CLEAR )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:CLEAR" );

   if( window != NULL )
   {
      guiTreeClear( window );
      guiReturnSelf( ctx );
   }
}

// Return the number of items
// oTree:count --> nCount
FUNC_STATIC( GUITREEVIEW_COUNT )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:COUNT" );

   if( window != NULL )
      retni( ctx, guiTreeCount( window ) );
}

// Return the selected item, NIL when nothing is selected
// oTree:selected --> hItem
FUNC_STATIC( GUITREEVIEW_GETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:SELECTED" );

   if( window != NULL )
      guiTreeSelected( ctx, window );
}

// Select an item; NIL clears the selection
// oTree:selected := hItem
FUNC_STATIC( GUITREEVIEW_SETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUITREEVIEW:SELECTED" );

   if( window != NULL )
   {
      guiTreeSelect( ctx, window, paritem( ctx, 1 ) );
      ItemReturn( ctx, paritem( ctx, 1 ) );
   }
}

// Run OnSelect or OnDoubleClick for the user action (internal)
// GUI_EVENT_NOTIFY of oTree( nCode, lUser ) --> NIL
FUNC_STATIC( GUITREEVIEW_NOTIFY )
{
   if( parni( ctx, 1 ) == ( int )TVN_SELCHANGEDW && parni( ctx, 2 ) != 0 )
      guiEvent( ctx, 1 );
   else if( parni( ctx, 1 ) == ( int )NM_DBLCLK )
      guiEvent( ctx, 2 );
}

// Tree of text items; OnSelect and OnDoubleClick receive the control
// guiTreeView() --> oTree
FUNC( GUITREEVIEW )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 2, "GUITREEVIEW" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONSELECT", 1 );
      clsSetDataType( class, "ONSELECT",          OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONDOUBLECLICK", 2 );
      clsSetDataType( class, "ONDOUBLECLICK", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                       FUNCNAME( GUITREEVIEW_NEW ) );
      clsAdd( class, "ADD",                       FUNCNAME( GUITREEVIEW_ADD ) );
      clsAdd( class, "ITEMTEXT",                  FUNCNAME( GUITREEVIEW_ITEMTEXT ) );
      clsAdd( class, "SETITEMTEXT",               FUNCNAME( GUITREEVIEW_SETITEMTEXT ) );
      clsAdd( class, "EXPAND",                    FUNCNAME( GUITREEVIEW_EXPAND ) );
      clsAdd( class, "COLLAPSE",                  FUNCNAME( GUITREEVIEW_COLLAPSE ) );
      clsAdd( class, "CLEAR",                     FUNCNAME( GUITREEVIEW_CLEAR ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "COUNT",               FUNCNAME( GUITREEVIEW_COUNT ) );
      clsAddAccess( class, "SELECTED",            FUNCNAME( GUITREEVIEW_GETSELECTED ) );
      clsAddAssign( class, "SELECTED",            FUNCNAME( GUITREEVIEW_SETSELECTED ) );
      clsAddAccess( class, "VALUE",               FUNCNAME( GUITREEVIEW_GETSELECTED ) );
      clsAddAssign( class, "VALUE",               FUNCNAME( GUITREEVIEW_SETSELECTED ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_NOTIFY, FUNCNAME( GUITREEVIEW_NOTIFY ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiTabPage
   --------------------------------------------------------------------------------------------- */

// Pages are created by guiTabControl:AddPage(), not by New()
// guiTabPage():New() --> NIL
FUNC_STATIC( GUITABPAGE_NEW )
{
   guiRaise( ctx, "GUITABPAGE:NEW" );
}

// Page of a tab control; controls are created on it like on a window
// guiTabPage() --> oPage
FUNC( GUITABPAGE )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUITABPAGE" );

      // Parent class
      clsAddParent( class, clsRequire( "GUIWINDOW", GUIWINDOW ) );

      // Methods
      clsAdd( class, "NEW", FUNCNAME( GUITABPAGE_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiTabControl
   --------------------------------------------------------------------------------------------- */

// Create a tab control without pages; default size 300 x 200
// guiTabControl():New( oWindow, nX, nY, [nWidth], [nHeight] ) --> self
FUNC_STATIC( GUITABCONTROL_NEW )
{
   guiControlNew( ctx, GUI_TABCONTROL, 300, 200, 0 );
}

// Add a tab with a page; the page follows the size of the tab control
// oTab:AddPage( cTitle ) --> oPage
FUNC_STATIC( GUITABCONTROL_ADDPAGE )
{
   ITEM page __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window = guiSelfHandle( ctx, "GUITABCONTROL:ADDPAGE" );

   if( window != NULL && objCreate( ctx, &page, clsRequire( "GUITABPAGE", GUITABPAGE ) ) )
      guiTabAddPage( ctx, window, paritem( ctx, 1 ), &page );
}

// Return the page at the position
// oTab:Page( nPosition ) --> oPage
FUNC_STATIC( GUITABCONTROL_PAGE )
{
   HWND window = guiSelfHandle( ctx, "GUITABCONTROL:PAGE" );

   if( window != NULL )
      guiTabPage( ctx, window, parni( ctx, 1 ) );
}

// Return the number of pages
// oTab:count --> nCount
FUNC_STATIC( GUITABCONTROL_COUNT )
{
   HWND window = guiSelfHandle( ctx, "GUITABCONTROL:COUNT" );

   if( window != NULL )
      retni( ctx, guiTabCount( window ) );
}

// Return the position of the selected page, 0 when there are no pages
// oTab:selected --> nPosition
FUNC_STATIC( GUITABCONTROL_GETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUITABCONTROL:SELECTED" );

   if( window != NULL )
      retni( ctx, guiTabSelected( window ) );
}

// Select the page at the position and show it
// oTab:selected := nPosition
FUNC_STATIC( GUITABCONTROL_SETSELECTED )
{
   HWND window = guiSelfHandle( ctx, "GUITABCONTROL:SELECTED" );

   if( window == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) )
   {
      guiRaise( ctx, "GUITABCONTROL:SELECTED" );
      return;
   }

   guiTabSelect( ctx, window, parni( ctx, 1 ) );
   retni( ctx, parni( ctx, 1 ) );
}

// Show the selected page and run OnSelect when the user selects a tab (internal)
// GUI_EVENT_NOTIFY of oTab( nCode ) --> NIL
FUNC_STATIC( GUITABCONTROL_NOTIFY )
{
   HWND window;

   if( parni( ctx, 1 ) != ( int )TCN_SELCHANGE || ( window = guiSelfHandle( ctx, "GUITABCONTROL" ) ) == NULL )
      return;

   guiTabRefresh( window );
   guiEvent( ctx, 1 );
}

// Tab control with pages; :value is the position of the selected page, OnSelect receives the control
// guiTabControl() --> oTab
FUNC( GUITABCONTROL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "GUITABCONTROL" );

      // Parent class
      clsAddParent( class, clsRequire( "GUICONTROL", GUICONTROL ) );

      // Instance variables
      clsAddData( class, "ONSELECT", 1 );
      clsSetDataType( class, "ONSELECT", OO_VALUE_CODEBLOCK );

      // Methods
      clsAdd( class, "NEW",                  FUNCNAME( GUITABCONTROL_NEW ) );
      clsAdd( class, "ADDPAGE",              FUNCNAME( GUITABCONTROL_ADDPAGE ) );
      clsAdd( class, "PAGE",                 FUNCNAME( GUITABCONTROL_PAGE ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "COUNT",          FUNCNAME( GUITABCONTROL_COUNT ) );
      clsAddAccess( class, "SELECTED",       FUNCNAME( GUITABCONTROL_GETSELECTED ) );
      clsAddAssign( class, "SELECTED",       FUNCNAME( GUITABCONTROL_SETSELECTED ) );
      clsAddAccess( class, "VALUE",          FUNCNAME( GUITABCONTROL_GETSELECTED ) );
      clsAddAssign( class, "VALUE",          FUNCNAME( GUITABCONTROL_SETSELECTED ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_NOTIFY, FUNCNAME( GUITABCONTROL_NOTIFY ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiTimer
   --------------------------------------------------------------------------------------------- */

// Create a stopped timer of the window; the action runs every nInterval milliseconds
// guiTimer():New( oWindow, nInterval, [bAction] ) --> self
FUNC_STATIC( GUITIMER_NEW )
{
   const ITEM *parent = paritem( ctx, 1 );
   const ITEM *action = paritem( ctx, 3 );
   ITEM *onTimer = objDataSlot( ctx, 1 );
   ITEM *owner = objDataSlot( ctx, 2 );
   ITEM *interval = objDataSlot( ctx, 3 );

   if( onTimer == NULL || owner == NULL || interval == NULL )
      return;

   if( guiObjectWindow( ctx, parent, "GUITIMER:NEW" ) == NULL )
      return;

   if( parni( ctx, 2 ) <= 0 || ( action != NULL && !IS_NIL( action ) && !IS_BLOCK( action ) ) )
   {
      guiRaise( ctx, "GUITIMER:NEW" );
      return;
   }

   ItemCopy( owner, parent );
   ItemPutNI( interval, parni( ctx, 2 ) );
   if( action != NULL )
      ItemCopy( onTimer, action );

   guiReturnSelf( ctx );
}

// Start the timer; a running timer keeps its object alive until it stops or the window closes
// oTimer:Start() --> self
FUNC_STATIC( GUITIMER_START )
{
   const ITEM *interval = objDataSlot( ctx, 3 );
   ITEM *id = objDataSlot( ctx, 4 );
   HWND window;
   UINT_PTR timer;

   if( interval == NULL || id == NULL )
      return;

   window = guiObjectWindow( ctx, objDataSlot( ctx, 2 ), "GUITIMER:START" );
   if( window == NULL )
      return;

   timer = guiTimerStart( ctx, window, ( UINT_PTR )ItemGetNInt( id ), ItemGetNI( interval ) );
   if( timer != 0 )
   {
      ItemPutNInt( id, ( int64_t )timer );
      guiReturnSelf( ctx );
   }
}

// Stop the timer
// oTimer:Stop() --> self
FUNC_STATIC( GUITIMER_STOP )
{
   const ITEM *id = objDataSlot( ctx, 4 );

   if( id != NULL )
      guiTimerStop( ( UINT_PTR )ItemGetNInt( id ) );

   guiReturnSelf( ctx );
}

// Return whether the timer is running
// oTimer:active --> lActive
FUNC_STATIC( GUITIMER_ACTIVE )
{
   const ITEM *id = objDataSlot( ctx, 4 );

   retl( ctx, id != NULL && guiTimerActive( ( UINT_PTR )ItemGetNInt( id ) ) );
}

// Return the interval in milliseconds
// oTimer:interval --> nInterval
FUNC_STATIC( GUITIMER_GETINTERVAL )
{
   const ITEM *interval = objDataSlot( ctx, 3 );

   if( interval != NULL )
      retni( ctx, ItemGetNI( interval ) );
}

// Set the interval in milliseconds; a running timer continues with the new interval
// oTimer:interval := nInterval
FUNC_STATIC( GUITIMER_SETINTERVAL )
{
   ITEM *interval = objDataSlot( ctx, 3 );
   const ITEM *id = objDataSlot( ctx, 4 );
   HWND window;

   if( interval == NULL || id == NULL )
      return;

   if( !ARG_ISNUM( ctx, 1 ) || parni( ctx, 1 ) <= 0 )
   {
      guiRaise( ctx, "GUITIMER:INTERVAL" );
      return;
   }

   ItemPutNI( interval, parni( ctx, 1 ) );

   /* A running timer starts again with the new interval */
   if( guiTimerActive( ( UINT_PTR )ItemGetNInt( id ) ) )
   {
      window = guiObjectWindow( ctx, objDataSlot( ctx, 2 ), "GUITIMER:INTERVAL" );
      if( window != NULL )
         guiTimerStart( ctx, window, ( UINT_PTR )ItemGetNInt( id ), parni( ctx, 1 ) );
   }

   retni( ctx, parni( ctx, 1 ) );
}

// Run OnTimer for a tick of the timer (internal)
// GUI_EVENT_TIMER of oTimer() --> NIL
FUNC_STATIC( GUITIMER_EVENT )
{
   guiEvent( ctx, 1 );
}

// Timer of a window; OnTimer runs for every tick and receives the timer
// guiTimer() --> oTimer
FUNC( GUITIMER )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 4, "GUITIMER" );

      // Instance variables
      clsAddData( class, "ONTIMER", 1 );
      clsSetDataType( class, "ONTIMER", OO_VALUE_CODEBLOCK );
      clsAddData( class, "PARENT", 2 );
      clsSetScope( class, "PARENT",         OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsAddData( class, "INTERVALMS", 3 );
      clsSetScope( class, "INTERVALMS", OO_CLSTP_HIDDEN );
      clsAddData( class, "TIMERID", 4 );
      clsSetScope( class, "TIMERID",        OO_CLSTP_HIDDEN );

      // Methods
      clsAdd( class, "NEW",                 FUNCNAME( GUITIMER_NEW ) );
      clsAdd( class, "START",               FUNCNAME( GUITIMER_START ) );
      clsAdd( class, "STOP",                FUNCNAME( GUITIMER_STOP ) );

      // ACCESS and ASSIGN methods
      clsAddAccess( class, "ACTIVE",        FUNCNAME( GUITIMER_ACTIVE ) );
      clsAddAccess( class, "INTERVAL",      FUNCNAME( GUITIMER_GETINTERVAL ) );
      clsAddAssign( class, "INTERVAL",      FUNCNAME( GUITIMER_SETINTERVAL ) );

      // Library events, not methods of the class
      guiHandlerAdd( class, GUI_EVENT_TIMER, FUNCNAME( GUITIMER_EVENT ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   guiApplication
   --------------------------------------------------------------------------------------------- */

// Show the window and process messages until it is closed; an error in an event is raised again
// guiApplication():Run( oWindow ) --> .T.
FUNC_STATIC( GUIAPPLICATION_RUN )
{
   HWND window = guiObjectWindow( ctx, paritem( ctx, 1 ), "GUIAPPLICATION:RUN" );

   if( window != NULL )
      guiRun( ctx, window );
}

// Message loop of the program
// guiApplication() --> oApplication
FUNC( GUIAPPLICATION )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "GUIAPPLICATION" );

      // Methods
      clsAdd( class, "RUN", FUNCNAME( GUIAPPLICATION_RUN ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   Dialogs
   --------------------------------------------------------------------------------------------- */

// Show an information box with an OK button; without a title the active window title is used
// guiMsgInfo( cText, [cTitle] ) --> NIL
FUNC( GUIMSGINFO )
{
   guiMessage( ctx, GUI_MESSAGE_INFO );
}

// Show a warning box with an OK button
// guiMsgWarning( cText, [cTitle] ) --> NIL
FUNC( GUIMSGWARNING )
{
   guiMessage( ctx, GUI_MESSAGE_WARNING );
}

// Show an error box with an OK button
// guiMsgError( cText, [cTitle] ) --> NIL
FUNC( GUIMSGERROR )
{
   guiMessage( ctx, GUI_MESSAGE_ERROR );
}

// Ask a question with Yes and No buttons
// guiMsgYesNo( cText, [cTitle] ) --> lYes
FUNC( GUIMSGYESNO )
{
   guiMessage( ctx, GUI_MESSAGE_YESNO );
}

// Select an existing file; aFilters is { { "Text files", "*.txt" }, ... }, "" when cancelled
// guiFileOpenDialog( [cTitle], [aFilters], [cFile] ) --> cPath
FUNC( GUIFILEOPENDIALOG )
{
   guiFileDialog( ctx, 0 );
}

// Select a file to save; adds the extension of the first filter, "" when cancelled
// guiFileSaveDialog( [cTitle], [aFilters], [cFile] ) --> cPath
FUNC( GUIFILESAVEDIALOG )
{
   guiFileDialog( ctx, 1 );
}

// Open the file in the program the system has for its type, e.g. a PDF in the PDF viewer
// guiOpenFile( cFile ) --> lOpened
FUNC( GUIOPENFILE )
{
   guiOpenFile( ctx );
}
