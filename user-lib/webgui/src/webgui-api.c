/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev WebGUI
 * File......: webgui-api.c
 *
 */

#include <string.h>

#include "internal-webgui.h"

/* ---------------------------------------------------------------------------------------------
   wgWindow
   --------------------------------------------------------------------------------------------- */

// Create a hidden window with a browser, the client area nWidth x nHeight (default 640 x 480); Run() shows it
// wgWindow():New( [cTitle], [nWidth], [nHeight] ) --> self
FUNC_STATIC( WGWINDOW_NEW )
{
   int valid = ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 );

   valid = valid && ( ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parni( ctx, 2 ) > 0 ) );
   valid = valid && ( ARG_ISNIL( ctx, 3 ) || ( ARG_ISNUM( ctx, 3 ) && parni( ctx, 3 ) > 0 ) );
   if( !valid )
   {
      webguiRaise( ctx, "WGWINDOW:NEW" );
      return;
   }

   webguiWindowNew( ctx );
}

// Show the HTML file cFile in the window; a relative path counts from the folder of the program; the title of the
// page becomes the title of the window; returns .F. when there is no such file
// oWindow:Open( cFile ) --> lSuccess
FUNC_STATIC( WGWINDOW_OPEN )
{
   HWND window = webguiSelfHandle( ctx, "WGWINDOW:OPEN" );

   if( window == NULL )
      return;

   if( !ARG_ISCHAR( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGWINDOW:OPEN" );
      return;
   }

   retl( ctx, webguiWindowOpen( ctx, window, paritem( ctx, 1 ) ) );
}

// Send cJson to the page; the page gets it in window.chrome.webview.addEventListener( "message", e => e.data ) as
// an object; before the page is ready the text waits, so Send() works also before Run()
// oWindow:Send( cJson ) --> self
FUNC_STATIC( WGWINDOW_SEND )
{
   HWND window = webguiSelfHandle( ctx, "WGWINDOW:SEND" );

   if( window == NULL )
      return;

   if( !ARG_ISCHAR( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGWINDOW:SEND" );
      return;
   }

   webguiWindowSend( ctx, window, paritem( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

// Run OnMessage with the window and the JSON text of a message of the page (internal)
// oWindow:__WgMessage( cJson ) --> NIL
FUNC_STATIC( WGWINDOW_MESSAGE )
{
   const ITEM *data = objDataSlot( ctx, 2 );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[2];

   if( data == NULL || !IS_BLOCK( data ) )
      return;

   ItemCopy( &block, data );
   args[0] = ( ARG ){ ctx->self, 0 };
   args[1] = ( ARG ){ ( ITEM * )paritem( ctx, 1 ), 0 };
   evalBlock( ctx, &result, &block, 2, args );
}

// Show the window and run it until it closes; window.close() of the page closes it too; an error when the browser
// cannot start, e.g. without WebView2Loader.dll or without the WebView2 runtime
// oWindow:Run() --> NIL
FUNC_STATIC( WGWINDOW_RUN )
{
   HWND window = webguiSelfHandle( ctx, "WGWINDOW:RUN" );

   if( window != NULL )
      webguiWindowRun( ctx, window );
}

// Close the window with its browser
// oWindow:Close() --> NIL
FUNC_STATIC( WGWINDOW_CLOSE )
{
   HWND window = webguiSelfHandle( ctx, "WGWINDOW:CLOSE" );

   if( window != NULL )
      webguiWindowClose( window );
}

// Window of the system with a browser showing an HTML page; the program keeps the logic, the page only draws:
// the page sends events with window.chrome.webview.postMessage(), OnMessage receives the window and their JSON
// text, Send() answers the page
// wgWindow() --> oWindow
FUNC( WGWINDOW )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 2, "WGWINDOW" );

      clsAddData( class, "HANDLE", 1 );
      clsSetScope( class, "HANDLE", OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsAddData( class, "ONMESSAGE", 2 );
      clsSetDataType( class, "ONMESSAGE", OO_VALUE_CODEBLOCK );

      clsAdd( class, "NEW", FUNCNAME( WGWINDOW_NEW ) );
      clsAdd( class, "OPEN", FUNCNAME( WGWINDOW_OPEN ) );
      clsAdd( class, "SEND", FUNCNAME( WGWINDOW_SEND ) );
      clsAdd( class, "RUN", FUNCNAME( WGWINDOW_RUN ) );
      clsAdd( class, "CLOSE", FUNCNAME( WGWINDOW_CLOSE ) );
      clsAdd( class, "__WGMESSAGE", FUNCNAME( WGWINDOW_MESSAGE ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgControl
   --------------------------------------------------------------------------------------------- */

// Create the control on the page (internal); New() of a kind of control sends it
// oControl:__WgCreate( cKind, oWindow, nX, nY, nWidth, nHeight, cText, xValue, aItems ) --> self
FUNC_STATIC( WGCONTROL_CREATE )
{
   webguiControlCreate( ctx );
}

// Return the text of a label, of a button or of a check box, the label of an edit field, of a get or of a combo box,
// the title of a menu
// oControl:text --> cText
FUNC_STATIC( WGCONTROL_GETTEXT )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_TEXT ) );
}

// Set the text of the control
// oControl:text := cText
FUNC_STATIC( WGCONTROL_SETTEXT )
{
   if( !ARG_ISCHAR( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGCONTROL:TEXT" );
      return;
   }

   webguiControlSet( ctx, "text", WEBGUI_TEXT, "WGCONTROL:TEXT" );
}

// Return the value the user gave: the text of an edit field, .T. for a checked check box, the number of the item
// of a combo box
// oControl:value --> xValue
FUNC_STATIC( WGCONTROL_GETVALUE )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_VALUE ) );
}

// Set the value: text for an edit field, a logical value for a check box, the number of the item for a combo box,
// the number of the current row for a browse, a value of the same type for a get, the number of the shown page for
// a sidebar, 0 to hide its panel
// oControl:value := xValue
FUNC_STATIC( WGCONTROL_SETVALUE )
{
   const ITEM *slot = objDataSlot( ctx, WEBGUI_KIND );
   const ITEM *old = objDataSlot( ctx, WEBGUI_VALUE );
   const char *kind = IIF( IS_STRING( slot ), ItemGetCPtr( slot ), "" );
   int valid = strcmp( kind, "edit" ) == 0 && ARG_ISCHAR( ctx, 1 );
   int same = ( IS_STRING( old ) && ARG_ISCHAR( ctx, 1 ) ) || ( IS_NUMERIC( old ) && ARG_ISNUM( ctx, 1 ) );

   same = same || ( IS_DATE( old ) && ARG_ISDATE( ctx, 1 ) ) || ( IS_LOGICAL( old ) && ARG_ISLOG( ctx, 1 ) );
   valid = valid || ( strcmp( kind, "check" ) == 0 && ARG_ISLOG( ctx, 1 ) );
   valid = valid || ( strcmp( kind, "combo" ) == 0 && ARG_ISNUM( ctx, 1 ) );
   valid = valid || ( strcmp( kind, "browse" ) == 0 && ARG_ISNUM( ctx, 1 ) );
   valid = valid || ( strcmp( kind, "sidebar" ) == 0 && ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 0 );
   valid = valid || ( strcmp( kind, "split" ) == 0 && ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 0 );
   valid = valid || ( strcmp( kind, "get" ) == 0 && same );
   if( !valid )
   {
      webguiRaise( ctx, "WGCONTROL:VALUE" );
      return;
   }

   webguiControlSet( ctx, "value", WEBGUI_VALUE, "WGCONTROL:VALUE" );
}

// Return whether the control is active
// oControl:enabled --> lEnabled
FUNC_STATIC( WGCONTROL_GETENABLED )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_ENABLED ) );
}

// Make the control active or grey
// oControl:enabled := lEnabled
FUNC_STATIC( WGCONTROL_SETENABLED )
{
   if( !ARG_ISLOG( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGCONTROL:ENABLED" );
      return;
   }

   webguiControlSet( ctx, "enabled", WEBGUI_ENABLED, "WGCONTROL:ENABLED" );
}

// Return whether the control is shown
// oControl:visible --> lVisible
FUNC_STATIC( WGCONTROL_GETVISIBLE )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_VISIBLE ) );
}

// Show or hide the control
// oControl:visible := lVisible
FUNC_STATIC( WGCONTROL_SETVISIBLE )
{
   if( !ARG_ISLOG( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGCONTROL:VISIBLE" );
      return;
   }

   webguiControlSet( ctx, "visible", WEBGUI_VISIBLE, "WGCONTROL:VISIBLE" );
}

// Return the left edge of a control placed in pixels, NIL when its parent places it
// oControl:x --> nX
FUNC_STATIC( WGCONTROL_GETX )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_X ) );
}

// Place the control at the left edge nX of its parent in logical pixels, out of the order of the parent; NIL puts
// it back in the order
// oControl:x := nX
FUNC_STATIC( WGCONTROL_SETX )
{
   if( !ARG_ISNIL( ctx, 1 ) && !( ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 0 ) )
   {
      webguiRaise( ctx, "WGCONTROL:X" );
      return;
   }

   webguiControlSet( ctx, "x", WEBGUI_X, "WGCONTROL:X" );
}

// Return the top edge of a control placed in pixels, NIL when its parent places it
// oControl:y --> nY
FUNC_STATIC( WGCONTROL_GETY )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_Y ) );
}

// Place the control at the top edge nY of its parent in logical pixels, out of the order of the parent; NIL puts
// it back in the order
// oControl:y := nY
FUNC_STATIC( WGCONTROL_SETY )
{
   if( !ARG_ISNIL( ctx, 1 ) && !( ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 0 ) )
   {
      webguiRaise( ctx, "WGCONTROL:Y" );
      return;
   }

   webguiControlSet( ctx, "y", WEBGUI_Y, "WGCONTROL:Y" );
}

// Return the width given to the control, NIL for its own width
// oControl:width --> nWidth
FUNC_STATIC( WGCONTROL_GETWIDTH )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_WIDTH ) );
}

// Give the control a width in logical pixels, the width of the panel for a sidebar; NIL for its own width
// oControl:width := nWidth
FUNC_STATIC( WGCONTROL_SETWIDTH )
{
   if( !ARG_ISNIL( ctx, 1 ) && !( ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) > 0 ) )
   {
      webguiRaise( ctx, "WGCONTROL:WIDTH" );
      return;
   }

   webguiControlSet( ctx, "width", WEBGUI_WIDTH, "WGCONTROL:WIDTH" );
}

// Return the height given to the control, NIL for its own height
// oControl:height --> nHeight
FUNC_STATIC( WGCONTROL_GETHEIGHT )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_HEIGHT ) );
}

// Give the control a height in logical pixels; NIL for its own height
// oControl:height := nHeight
FUNC_STATIC( WGCONTROL_SETHEIGHT )
{
   if( !ARG_ISNIL( ctx, 1 ) && !( ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) > 0 ) )
   {
      webguiRaise( ctx, "WGCONTROL:HEIGHT" );
      return;
   }

   webguiControlSet( ctx, "height", WEBGUI_HEIGHT, "WGCONTROL:HEIGHT" );
}

// Return whether the control takes the room its parent leaves
// oControl:grow --> lGrow
FUNC_STATIC( WGCONTROL_GETGROW )
{
   ItemReturn( ctx, objDataSlot( ctx, WEBGUI_GROW ) );
}

// .T. lets the control take the room its parent leaves: the rest of the height in a column, of the width in a row;
// controls that grow share the room
// oControl:grow := lGrow
FUNC_STATIC( WGCONTROL_SETGROW )
{
   if( !ARG_ISLOG( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGCONTROL:GROW" );
      return;
   }

   webguiControlSet( ctx, "grow", WEBGUI_GROW, "WGCONTROL:GROW" );
}

// Give the focus to the control
// oControl:SetFocus() --> self
FUNC_STATIC( WGCONTROL_SETFOCUS )
{
   webguiControlCommand( ctx, 0 );
}

// Remove the control from the page
// oControl:Destroy() --> self
FUNC_STATIC( WGCONTROL_DESTROY )
{
   webguiControlCommand( ctx, 1 );
}

// Receive an event of the page: keep the new value and run OnChange or OnClick (internal)
// oControl:__WgEvent( cEvent, cValue ) --> NIL
FUNC_STATIC( WGCONTROL_EVENT )
{
   webguiControlEvent( ctx );
}

// Add a column of a browse (internal); wgBrowse:AddColumn() sends it
// oControl:__WgColumn( cHeading, bBlock, nWidth, cPicture, nAlign ) --> nColumn
FUNC_STATIC( WGCONTROL_COLUMN )
{
   webguiBrowseColumn( ctx );
}

// Set the rows of a browse (internal); wgBrowse:SetArray() sends it
// oControl:__WgRows( aRows ) --> self
FUNC_STATIC( WGCONTROL_ROWS )
{
   webguiBrowseRows( ctx );
}

// Show the rows of a browse again (internal); wgBrowse:Refresh() sends it
// oControl:__WgRefresh() --> self
FUNC_STATIC( WGCONTROL_REFRESH )
{
   webguiBrowseRefresh( ctx );
}

// Add an item to a menu (internal); wgMenu:Add() and AddSeparator() send it
// oControl:__WgItem( cText, bAction, cShortcut ) --> self
FUNC_STATIC( WGCONTROL_ITEM )
{
   webguiMenuItem( ctx );
}

// Add an action of a page of a sidebar or a button at the bottom of its strip (internal); wgSidebar:AddAction()
// and AddButton() send it
// oControl:__WgAction( nPage, cPicture, bAction, cToolTip ) --> self
FUNC_STATIC( WGCONTROL_ACTION )
{
   webguiSidebarAction( ctx );
}

// Control drawn by the page of its wgWindow; the program keeps its text and value; OnClick and OnChange receive
// the control
// wgControl() --> oControl
FUNC( WGCONTROL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( WEBGUI_CONTROL_DATA, "WGCONTROL" );

      clsAddData( class, "PARENT", WEBGUI_PARENT );
      clsSetScope( class, "PARENT", OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsAddData( class, "ID", WEBGUI_ID );
      clsSetScope( class, "ID", OO_CLSTP_EXPORTED | OO_CLSTP_READONLY );
      clsAddData( class, "KIND", WEBGUI_KIND );
      clsSetScope( class, "KIND", OO_CLSTP_HIDDEN );
      clsAddData( class, "CTEXT", WEBGUI_TEXT );
      clsSetScope( class, "CTEXT", OO_CLSTP_HIDDEN );
      clsAddData( class, "XVALUE", WEBGUI_VALUE );
      clsSetScope( class, "XVALUE", OO_CLSTP_HIDDEN );
      clsAddData( class, "LENABLED", WEBGUI_ENABLED );
      clsSetScope( class, "LENABLED", OO_CLSTP_HIDDEN );
      clsAddData( class, "LVISIBLE", WEBGUI_VISIBLE );
      clsSetScope( class, "LVISIBLE", OO_CLSTP_HIDDEN );
      clsAddData( class, "ONCLICK", WEBGUI_ONCLICK );
      clsSetDataType( class, "ONCLICK", OO_VALUE_CODEBLOCK );
      clsAddData( class, "ONCHANGE", WEBGUI_ONCHANGE );
      clsSetDataType( class, "ONCHANGE", OO_VALUE_CODEBLOCK );
      clsAddData( class, "ACOLUMNS", WEBGUI_COLUMNS );
      clsSetScope( class, "ACOLUMNS", OO_CLSTP_HIDDEN );
      clsAddData( class, "AROWS", WEBGUI_ROWS );
      clsSetScope( class, "AROWS", OO_CLSTP_HIDDEN );
      clsAddData( class, "AACTIONS", WEBGUI_ACTIONS );
      clsSetScope( class, "AACTIONS", OO_CLSTP_HIDDEN );
      clsAddData( class, "NX", WEBGUI_X );
      clsSetScope( class, "NX", OO_CLSTP_HIDDEN );
      clsAddData( class, "NY", WEBGUI_Y );
      clsSetScope( class, "NY", OO_CLSTP_HIDDEN );
      clsAddData( class, "NWIDTH", WEBGUI_WIDTH );
      clsSetScope( class, "NWIDTH", OO_CLSTP_HIDDEN );
      clsAddData( class, "NHEIGHT", WEBGUI_HEIGHT );
      clsSetScope( class, "NHEIGHT", OO_CLSTP_HIDDEN );
      clsAddData( class, "LGROW", WEBGUI_GROW );
      clsSetScope( class, "LGROW", OO_CLSTP_HIDDEN );

      clsAdd( class, "SETFOCUS", FUNCNAME( WGCONTROL_SETFOCUS ) );
      clsAdd( class, "DESTROY", FUNCNAME( WGCONTROL_DESTROY ) );
      clsAddAccess( class, "TEXT", FUNCNAME( WGCONTROL_GETTEXT ) );
      clsAddAssign( class, "TEXT", FUNCNAME( WGCONTROL_SETTEXT ) );
      clsAddAccess( class, "VALUE", FUNCNAME( WGCONTROL_GETVALUE ) );
      clsAddAssign( class, "VALUE", FUNCNAME( WGCONTROL_SETVALUE ) );
      clsAddAccess( class, "ENABLED", FUNCNAME( WGCONTROL_GETENABLED ) );
      clsAddAssign( class, "ENABLED", FUNCNAME( WGCONTROL_SETENABLED ) );
      clsAddAccess( class, "VISIBLE", FUNCNAME( WGCONTROL_GETVISIBLE ) );
      clsAddAssign( class, "VISIBLE", FUNCNAME( WGCONTROL_SETVISIBLE ) );
      clsAddAccess( class, "X", FUNCNAME( WGCONTROL_GETX ) );
      clsAddAssign( class, "X", FUNCNAME( WGCONTROL_SETX ) );
      clsAddAccess( class, "Y", FUNCNAME( WGCONTROL_GETY ) );
      clsAddAssign( class, "Y", FUNCNAME( WGCONTROL_SETY ) );
      clsAddAccess( class, "WIDTH", FUNCNAME( WGCONTROL_GETWIDTH ) );
      clsAddAssign( class, "WIDTH", FUNCNAME( WGCONTROL_SETWIDTH ) );
      clsAddAccess( class, "HEIGHT", FUNCNAME( WGCONTROL_GETHEIGHT ) );
      clsAddAssign( class, "HEIGHT", FUNCNAME( WGCONTROL_SETHEIGHT ) );
      clsAddAccess( class, "GROW", FUNCNAME( WGCONTROL_GETGROW ) );
      clsAddAssign( class, "GROW", FUNCNAME( WGCONTROL_SETGROW ) );

      clsAdd( class, "__WGCREATE", FUNCNAME( WGCONTROL_CREATE ) );
      clsAdd( class, "__WGEVENT", FUNCNAME( WGCONTROL_EVENT ) );
      clsAdd( class, "__WGCOLUMN", FUNCNAME( WGCONTROL_COLUMN ) );
      clsAdd( class, "__WGROWS", FUNCNAME( WGCONTROL_ROWS ) );
      clsAdd( class, "__WGREFRESH", FUNCNAME( WGCONTROL_REFRESH ) );
      clsAdd( class, "__WGITEM", FUNCNAME( WGCONTROL_ITEM ) );
      clsAdd( class, "__WGACTION", FUNCNAME( WGCONTROL_ACTION ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgLabel
   --------------------------------------------------------------------------------------------- */

// Create a label in its parent, a window or a box
// wgLabel():New( oParent, [cText] ) --> self
FUNC_STATIC( WGLABEL_NEW )
{
   if( !webguiParentValid( ctx ) || ( !ARG_ISNIL( ctx, 2 ) && !ARG_ISCHAR( ctx, 2 ) ) )
   {
      webguiRaise( ctx, "WGLABEL:NEW" );
      return;
   }

   webguiControlSend( ctx, "label", paritem( ctx, 2 ), NULL, NULL );
}

// Text on the page
// wgLabel() --> oLabel
FUNC( WGLABEL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGLABEL" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGLABEL_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgButton
   --------------------------------------------------------------------------------------------- */

// Create a button in its parent; OnClick runs when the user clicks it
// wgButton():New( oParent, [cText] ) --> self
FUNC_STATIC( WGBUTTON_NEW )
{
   if( !webguiParentValid( ctx ) || ( !ARG_ISNIL( ctx, 2 ) && !ARG_ISCHAR( ctx, 2 ) ) )
   {
      webguiRaise( ctx, "WGBUTTON:NEW" );
      return;
   }

   webguiControlSend( ctx, "button", paritem( ctx, 2 ), NULL, NULL );
}

// Push button
// wgButton() --> oButton
FUNC( WGBUTTON )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGBUTTON" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGBUTTON_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgEdit
   --------------------------------------------------------------------------------------------- */

// Create an edit field of one line in its parent with cLabel above it, its :text; :value is the text of the field,
// OnChange runs at every change by the user
// wgEdit():New( oParent, [cValue], [cLabel] ) --> self
FUNC_STATIC( WGEDIT_NEW )
{
   ITEM empty __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int valid = webguiParentValid( ctx ) && ( ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) );

   if( !valid || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISCHAR( ctx, 3 ) ) )
   {
      webguiRaise( ctx, "WGEDIT:NEW" );
      return;
   }

   ItemPutC( &empty, "" );
   webguiControlSend( ctx, "edit", paritem( ctx, 3 ), IIF( ARG_ISNIL( ctx, 2 ), &empty, paritem( ctx, 2 ) ), NULL );
}

// Edit field of one line
// wgEdit() --> oEdit
FUNC( WGEDIT )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGEDIT" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGEDIT_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgCheckBox
   --------------------------------------------------------------------------------------------- */

// Create a check box in its parent with cText at its right; :value is .T. when it is checked, OnChange runs when
// the user changes it
// wgCheckBox():New( oParent, [cText], [lChecked] ) --> self
FUNC_STATIC( WGCHECKBOX_NEW )
{
   ITEM checked __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int valid = webguiParentValid( ctx ) && ( ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ) );

   if( !valid || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISLOG( ctx, 3 ) ) )
   {
      webguiRaise( ctx, "WGCHECKBOX:NEW" );
      return;
   }

   ItemPutL( &checked, ARG_ISLOG( ctx, 3 ) && parl( ctx, 3 ) );
   webguiControlSend( ctx, "check", paritem( ctx, 2 ), &checked, NULL );
}

// Check box
// wgCheckBox() --> oCheckBox
FUNC( WGCHECKBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGCHECKBOX" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGCHECKBOX_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgComboBox
   --------------------------------------------------------------------------------------------- */

// Create a drop-down list of the texts of aItems in its parent with cLabel above it, its :text; :value is the
// number of the chosen item, nSelected or 1 at the start; OnChange runs when the user chooses another item
// wgComboBox():New( oParent, aItems, [cLabel], [nSelected] ) --> self
FUNC_STATIC( WGCOMBOBOX_NEW )
{
   ITEM selected __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int valid = webguiParentValid( ctx ) && ARG_ISARRAY( ctx, 2 ) && ( ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) );

   if( !valid || ( !ARG_ISNIL( ctx, 4 ) && !ARG_ISNUM( ctx, 4 ) ) )
   {
      webguiRaise( ctx, "WGCOMBOBOX:NEW" );
      return;
   }

   ItemPutNI( &selected, parnidef( ctx, 4, 1 ) );
   webguiControlSend( ctx, "combo", paritem( ctx, 3 ), &selected, paritem( ctx, 2 ) );
}

// Drop-down list
// wgComboBox() --> oComboBox
FUNC( WGCOMBOBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGCOMBOBOX" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGCOMBOBOX_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgBrowse
   --------------------------------------------------------------------------------------------- */

// Create a browse in its parent, a table of rows with a heading that stays at the top, 200 high unless :grow or
// :height says otherwise; :value is the number of the current row; OnChange runs when the user moves to another
// row, OnClick on a double click or Enter; a click on a heading sorts the rows
// wgBrowse():New( oParent ) --> self
FUNC_STATIC( WGBROWSE_NEW )
{
   ITEM none __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( !webguiParentValid( ctx ) )
   {
      webguiRaise( ctx, "WGBROWSE:NEW" );
      return;
   }

   ItemPutNI( &none, 0 );
   webguiControlSend( ctx, "browse", NULL, &none, NULL );
}

// Add a column; bBlock receives the row, an element of the array of SetArray(), and its number and returns the
// value of the cell, shown through Transform() with cPicture; nWidth in logical pixels; nAlign 0 left, 1 right,
// 2 center, without it a number stands on the right; returns the number of the column
// oBrowse:AddColumn( cHeading, bBlock, [nWidth], [cPicture], [nAlign] ) --> nColumn
FUNC_STATIC( WGBROWSE_ADDCOLUMN )
{
   int valid = ARG_ISCHAR( ctx, 1 ) && ARG_ISBLOCK( ctx, 2 );

   valid = valid && ( ARG_ISNIL( ctx, 3 ) || ( ARG_ISNUM( ctx, 3 ) && parni( ctx, 3 ) > 0 ) );
   valid = valid && ( ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ) );
   valid = valid && ( ARG_ISNIL( ctx, 5 ) || ( ARG_ISNUM( ctx, 5 ) && parni( ctx, 5 ) >= 0 && parni( ctx, 5 ) <= 2 ) );
   if( !valid )
   {
      webguiRaise( ctx, "WGBROWSE:ADDCOLUMN" );
      return;
   }

   webguiForward( ctx, "__WGCOLUMN", 5 );
}

// Show the rows of aRows, any values the blocks of the columns read; the first row becomes the current one; the
// browse keeps the array itself, Refresh() shows its later changes
// oBrowse:SetArray( aRows ) --> self
FUNC_STATIC( WGBROWSE_SETARRAY )
{
   if( !ARG_ISARRAY( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGBROWSE:SETARRAY" );
      return;
   }

   webguiForward( ctx, "__WGROWS", 1 );
}

// Show the rows again, e.g. after the array changed
// oBrowse:Refresh() --> self
FUNC_STATIC( WGBROWSE_REFRESH )
{
   webguiForward( ctx, "__WGREFRESH", 0 );
}

// Table of rows drawn by the page; the program keeps the rows and makes the texts of the cells
// wgBrowse() --> oBrowse
FUNC( WGBROWSE )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGBROWSE" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGBROWSE_NEW ) );
      clsAdd( class, "ADDCOLUMN", FUNCNAME( WGBROWSE_ADDCOLUMN ) );
      clsAdd( class, "SETARRAY", FUNCNAME( WGBROWSE_SETARRAY ) );
      clsAdd( class, "REFRESH", FUNCNAME( WGBROWSE_REFRESH ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgMenu
   --------------------------------------------------------------------------------------------- */

// Create a menu of the menu bar at the top of the window; a click on cTitle opens its items; a menu without items
// is a command of the bar: a click runs bAction, its OnClick
// wgMenu():New( oWindow, cTitle, [bAction] ) --> self
FUNC_STATIC( WGMENU_NEW )
{
   const ITEM *parent = paritem( ctx, 1 );
   int valid = parent != NULL && IS_OBJECT( parent ) && objIsKindOf( parent, "WGWINDOW" );

   if( !valid || !ARG_ISCHAR( ctx, 2 ) || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISBLOCK( ctx, 3 ) ) )
   {
      webguiRaise( ctx, "WGMENU:NEW" );
      return;
   }

   webguiControlSend( ctx, "menu", paritem( ctx, 2 ), paritem( ctx, 3 ), NULL );
}

// Add an item; bAction runs on its click and receives the menu; cShortcut, e.g. "Ctrl+N", "F2", "Del", stands at
// the right of the item and runs it from the keyboard
// oMenu:Add( cText, bAction, [cShortcut] ) --> self
FUNC_STATIC( WGMENU_ADD )
{
   if( !ARG_ISCHAR( ctx, 1 ) || !ARG_ISBLOCK( ctx, 2 ) || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISCHAR( ctx, 3 ) ) )
   {
      webguiRaise( ctx, "WGMENU:ADD" );
      return;
   }

   webguiForward( ctx, "__WGITEM", 3 );
}

// Add a line between items
// oMenu:AddSeparator() --> self
FUNC_STATIC( WGMENU_ADDSEPARATOR )
{
   webguiForward( ctx, "__WGITEM", 3 );
}

// Menu of the menu bar of a wgWindow; the arrows, Esc, Home and End move in the menus
// wgMenu() --> oMenu
FUNC( WGMENU )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGMENU" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );

      clsAdd( class, "NEW", FUNCNAME( WGMENU_NEW ) );
      clsAdd( class, "ADD", FUNCNAME( WGMENU_ADD ) );
      clsAdd( class, "ADDSEPARATOR", FUNCNAME( WGMENU_ADDSEPARATOR ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgGet
   --------------------------------------------------------------------------------------------- */

// Create a GET for xValue, text, a number, a date or a logical value, edited through cPicture: for text 9 a digit,
// A a letter, ! a letter in capitals, X any character, other characters stay, "@!" makes all letters capitals; for
// a number e.g. "999,999.99" with text before and after; for a date DD, MM and YYYY, "DD.MM.YYYY" by default; for a
// logical value "Yes/No", ".T./.F." by default; cLabel stands above the field, its :text; Enter and leaving the
// field keep the value in :value and run OnChange, Enter goes to the next field; a value that does not fit the
// picture is marked and not kept
// wgGet():New( oParent, xValue, [cPicture], [cLabel] ) --> self
FUNC_STATIC( WGGET_NEW )
{
   int valid = webguiParentValid( ctx ) && ( ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ) );

   valid = valid && ( ARG_ISCHAR( ctx, 2 ) || ARG_ISNUM( ctx, 2 ) || ARG_ISDATE( ctx, 2 ) || ARG_ISLOG( ctx, 2 ) );
   if( !valid || ( !ARG_ISNIL( ctx, 4 ) && !ARG_ISCHAR( ctx, 4 ) ) )
   {
      webguiRaise( ctx, "WGGET:NEW" );
      return;
   }

   webguiControlSend( ctx, "get", paritem( ctx, 4 ), paritem( ctx, 2 ), paritem( ctx, 3 ) );
}

// Field with a picture, as GET of xBase; VALID {| oGet, xValue | lValid } checks a new value before :value keeps it,
// a refused value stays marked in the field, which gets the focus back; WHEN {| oGet | lWhen } decides whether the
// field can be entered, otherwise the focus goes on to the next field
// wgGet() --> oGet
FUNC( WGGET )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 2, "WGGET" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );
      clsAddData( class, "VALID", 1 );
      clsSetDataType( class, "VALID", OO_VALUE_CODEBLOCK );
      clsAddData( class, "WHEN", 2 );
      clsSetDataType( class, "WHEN", OO_VALUE_CODEBLOCK );

      clsAdd( class, "NEW", FUNCNAME( WGGET_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgPanel
   --------------------------------------------------------------------------------------------- */

// A box: a control holding controls, the parent given to their New(); it places them one after another
// wgBox() --> oBox
FUNC( WGBOX )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGBOX" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );
   }

   clsReturn( ctx, class );
}

// Panel of a page of a sidebar, made by wgSidebar:Add(); it places its controls one under another, as a column
// wgPanel() --> oPanel
FUNC( WGPANEL )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGPANEL" );
      clsAddParent( class, clsRequire( "WGBOX", WGBOX ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgColumn, wgRow
   --------------------------------------------------------------------------------------------- */

// Create a column in its parent: its controls stand one under another, as wide as the column; a window, a panel
// and a part of a split are columns too
// wgColumn():New( oParent ) --> self
FUNC_STATIC( WGCOLUMN_NEW )
{
   if( !webguiParentValid( ctx ) )
   {
      webguiRaise( ctx, "WGCOLUMN:NEW" );
      return;
   }

   webguiControlSend( ctx, "column", NULL, NULL, NULL );
}

// Box of controls one under another
// wgColumn() --> oColumn
FUNC( WGCOLUMN )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGCOLUMN" );
      clsAddParent( class, clsRequire( "WGBOX", WGBOX ) );

      clsAdd( class, "NEW", FUNCNAME( WGCOLUMN_NEW ) );
   }

   clsReturn( ctx, class );
}

// Create a row in its parent: its controls stand one beside another, on a common bottom line, so fields with a
// label above them and buttons stand in line
// wgRow():New( oParent ) --> self
FUNC_STATIC( WGROW_NEW )
{
   if( !webguiParentValid( ctx ) )
   {
      webguiRaise( ctx, "WGROW:NEW" );
      return;
   }

   webguiControlSend( ctx, "row", NULL, NULL, NULL );
}

// Box of controls one beside another
// wgRow() --> oRow
FUNC( WGROW )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 0, "WGROW" );
      clsAddParent( class, clsRequire( "WGBOX", WGBOX ) );

      clsAdd( class, "NEW", FUNCNAME( WGROW_NEW ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgSplit
   --------------------------------------------------------------------------------------------- */

// Create a split in its parent: two parts, columns, side by side with a line between them, which the mouse drags;
// the split takes the room its parent leaves; :value is the width of the left part in logical pixels, nPosition or
// 300 at the start; OnChange runs when the user drags the line
// wgSplit():New( oParent, [nPosition] ) --> self
FUNC_STATIC( WGSPLIT_NEW )
{
   ITEM position   __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM first      __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM second     __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE column = clsRequire( "WGCOLUMN", WGCOLUMN );

   if( !webguiParentValid( ctx ) || ( !ARG_ISNIL( ctx, 2 ) && !( ARG_ISNUM( ctx, 2 ) && parni( ctx, 2 ) >= 0 ) ) )
   {
      webguiRaise( ctx, "WGSPLIT:NEW" );
      return;
   }

   ItemPutNI( &position, parnidef( ctx, 2, 300 ) );
   webguiControlSend( ctx, "split", NULL, &position, NULL );
   if( objCreate( ctx, &first, column ) && objCreate( ctx, &second, column ) )
      webguiSplitParts( ctx, &first, &second );
}

// Return part nPart of the split, a column: 1 at the left, 2 at the right
// oSplit:Panel( nPart ) --> oColumn
FUNC_STATIC( WGSPLIT_PANEL )
{
   webguiSplitPanel( ctx, parni( ctx, 1 ) );
}

// Two columns with a line between them that the mouse drags
// wgSplit() --> oSplit
FUNC( WGSPLIT )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "WGSPLIT" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );
      clsAddData( class, "APARTS", 1 );
      clsSetScope( class, "APARTS", OO_CLSTP_HIDDEN );

      clsAdd( class, "NEW", FUNCNAME( WGSPLIT_NEW ) );
      clsAdd( class, "PANEL", FUNCNAME( WGSPLIT_PANEL ) );
   }

   clsReturn( ctx, class );
}

/* ---------------------------------------------------------------------------------------------
   wgSidebar
   --------------------------------------------------------------------------------------------- */

// Create a sidebar at the left edge of the window: a strip of page pictures with buttons at its bottom and the panel
// of the shown page, nWidth wide (260 by default) and wider or narrower when the mouse drags its right edge; the
// controls of the window stand at its right; :value is the number of the shown page, 0 when the panel is hidden
// wgSidebar():New( oWindow, [nWidth] ) --> self
FUNC_STATIC( WGSIDEBAR_NEW )
{
   ITEM none __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const ITEM *parent = paritem( ctx, 1 );
   int valid = parent != NULL && IS_OBJECT( parent ) && objIsKindOf( parent, "WGWINDOW" );

   if( !valid || ( !ARG_ISNIL( ctx, 2 ) && !( ARG_ISNUM( ctx, 2 ) && parni( ctx, 2 ) > 0 ) ) )
   {
      webguiRaise( ctx, "WGSIDEBAR:NEW" );
      return;
   }

   ItemPutNI( &none, 0 );
   webguiControlSend( ctx, "sidebar", NULL, &none, NULL );
}

// Add a page: cPicture, a PNG, SVG, JPEG, GIF or BMP file, in the strip, cToolTip its tip (cTitle without it) and a
// panel under the header with cTitle; a click on the picture shows the page, a click on the picture of the shown
// page hides the panel; OnChange runs after both; returns the number of the page, counted from 1
// oSidebar:Add( cTitle, cPicture, [cToolTip] ) --> nPage
FUNC_STATIC( WGSIDEBAR_ADD )
{
   ITEM panel __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int number;

   if( !ARG_ISCHAR( ctx, 1 ) || !ARG_ISCHAR( ctx, 2 ) || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISCHAR( ctx, 3 ) ) )
   {
      webguiRaise( ctx, "WGSIDEBAR:ADD" );
      return;
   }

   if( !objCreate( ctx, &panel, clsRequire( "WGPANEL", WGPANEL ) ) )
      return;

   number = webguiSidebarAdd( ctx, &panel );
   if( number != 0 )
      retni( ctx, number );
}

// Return the panel of page nPage; controls are created on it as on a window
// oSidebar:Panel( nPage ) --> oPanel
FUNC_STATIC( WGSIDEBAR_PANEL )
{
   webguiSidebarPanel( ctx, parni( ctx, 1 ) );
}

// Add a small button with cPicture at the right of the header of page nPage, shown with the page; bAction runs on
// its click and receives the sidebar
// oSidebar:AddAction( nPage, cPicture, bAction, [cToolTip] ) --> self
FUNC_STATIC( WGSIDEBAR_ADDACTION )
{
   const ITEM *pages = objDataSlot( ctx, 1 );
   int count = IIF( pages != NULL && IS_ARRAY( pages ), ( int )ArrayLen( pages ), 0 );
   int valid = ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 1 && parni( ctx, 1 ) <= count;

   valid = valid && ARG_ISCHAR( ctx, 2 ) && ARG_ISBLOCK( ctx, 3 ) && ( ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ) );
   if( !valid )
   {
      webguiRaise( ctx, "WGSIDEBAR:ADDACTION" );
      return;
   }

   webguiSidebarButton( ctx, 2 );
}

// Add a button with cPicture at the bottom of the strip, e.g. for the settings; bAction runs on its click and
// receives the sidebar
// oSidebar:AddButton( cPicture, bAction, [cToolTip] ) --> self
FUNC_STATIC( WGSIDEBAR_ADDBUTTON )
{
   if( !ARG_ISCHAR( ctx, 1 ) || !ARG_ISBLOCK( ctx, 2 ) || ( !ARG_ISNIL( ctx, 3 ) && !ARG_ISCHAR( ctx, 3 ) ) )
   {
      webguiRaise( ctx, "WGSIDEBAR:ADDBUTTON" );
      return;
   }

   webguiSidebarButton( ctx, 1 );
}

// Sidebar as in code editors, drawn by the page; the program keeps the pages and the shown one
// wgSidebar() --> oSidebar
FUNC( WGSIDEBAR )
{
   static CLASS_HANDLE class = 0;

   if( class == 0 )
   {
      class = clsCreate( 1, "WGSIDEBAR" );
      clsAddParent( class, clsRequire( "WGCONTROL", WGCONTROL ) );
      clsAddData( class, "APAGES", 1 );
      clsSetScope( class, "APAGES", OO_CLSTP_HIDDEN );

      clsAdd( class, "NEW",           FUNCNAME( WGSIDEBAR_NEW ) );
      clsAdd( class, "ADD",           FUNCNAME( WGSIDEBAR_ADD ) );
      clsAdd( class, "PANEL",         FUNCNAME( WGSIDEBAR_PANEL ) );
      clsAdd( class, "ADDACTION",     FUNCNAME( WGSIDEBAR_ADDACTION ) );
      clsAdd( class, "ADDBUTTON", FUNCNAME( WGSIDEBAR_ADDBUTTON ) );
   }

   clsReturn( ctx, class );
}
