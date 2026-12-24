/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-control.c
 *
 */

#include <string.h>
#include "internal-gui.h"

static int controlId = GUI_CONTROL_FIRST;
static int commonControls;

/* ---------------------------------------------------------------------------------------------
   Controls
   --------------------------------------------------------------------------------------------- */

/* Register the common controls of Windows once */
void guiInitCommonControls( void )
{
   INITCOMMONCONTROLSEX controls;

   if( commonControls )
      return;

   controls.dwSize = sizeof( controls );
   controls.dwICC = ICC_BAR_CLASSES | ICC_PROGRESS_CLASS | ICC_DATE_CLASSES | ICC_TAB_CLASSES;
   controls.dwICC |= ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES | ICC_COOL_CLASSES;
   InitCommonControlsEx( &controls );
   commonControls = 1;
}

/* Create the control of a control object through the GUI_EVENT_CREATE function of its class */
void guiControlSend( CALL_CTX *ctx, GUI_KIND kind, int textParam, int x, int y, int width, int height )
{
   ITEM values[7];
   ARG args[7];
   int i;

   for( i = 0; i < 7; ++i )
      values[i] = ( ITEM )ITEM_NIL_INIT;

   if( paritem( ctx, 1 ) != NULL )
      ItemCopy( &values[0], paritem( ctx, 1 ) );

   ItemPutNI( &values[1], ( int )kind );
   if( textParam != 0 && paritem( ctx, textParam ) != NULL && !ARG_ISNIL( ctx, textParam ) )
      ItemCopy( &values[2], paritem( ctx, textParam ) );
   else
      ItemPutC( &values[2], "" );

   ItemPutNI( &values[3], x );
   ItemPutNI( &values[4], y );
   ItemPutNI( &values[5], width );
   ItemPutNI( &values[6], height );
   for( i = 0; i < 7; ++i )
      args[i] = ( ARG ){ &values[i], 0 };

   guiHandlerCall( ctx->result, ctx->self, GUI_EVENT_CREATE, 7, args );
   for( i = 0; i < 7; ++i )
      ItemClear( &values[i] );
}

/* New() of a control: parent, x, y, width and height, the text as the sixth parameter when it has one */
void guiControlNew( CALL_CTX *ctx, GUI_KIND kind, int width, int height, int hasText )
{
   int textParam = IIF( hasText, 6, 0 );
   int x = parnidef( ctx, 2, 0 );
   int y = parnidef( ctx, 3, 0 );

   guiControlSend( ctx, kind, textParam, x, y, parnidef( ctx, 4, width ), parnidef( ctx, 5, height ) );
}

/* A GET: with @var as the sixth parameter the field shows the variable and ReadModal() gives the value back to it,
   as a GET does; the variable is a LOCAL of the function that runs ReadModal() */
void guiGetNew( CALL_CTX *ctx )
{
   const int byRef = ARG_ISBYREF( ctx, 6 );
   const ITEM *var = paritem( ctx, 6 );
   const int rows = IIF( ARG_ISNUM( ctx, 8 ) && parni( ctx, 8 ) > 1, parni( ctx, 8 ), 1 );
   int length = 0;
   TEXTMETRICW metrics;
   HWND edit;
   HDC dc;
   HGDIOBJ old;
   UINT dpi;
   int chars, margin, edge, width, height;

   /* nMax characters, otherwise the length of the variable */
   if( ARG_ISNUM( ctx, 9 ) && parni( ctx, 9 ) > 0 )
      length = parni( ctx, 9 );
   else if( var != NULL && IS_STRING( var ) )
      length = ( int )ItemGetCLen( var );

   /* With nRows the field has one row and grows to nRows while it has the focus, see guiGetFit() */
   guiControlNew( ctx, IIF( rows > 1, GUI_GETMEMO, GUI_EDIT ), 200, 23, !byRef );
   edit = guiObjectHandle( ctx, ctx->self );
   if( edit == NULL )
      return;

   dpi = GetDpiForWindow( edit );
   margin = guiScale( 2, dpi );
   edge = GetSystemMetricsForDpi( SM_CXEDGE, dpi );
   SetPropW( edit, guiGetProperty, ( HANDLE )1 );
   if( rows > 1 )
      SetPropW( edit, guiRowsProperty, ( HANDLE )( INT_PTR )rows );

   guiXfontAttach( edit );
   SendMessageW( edit, WM_SETFONT, ( WPARAM )guiFontOf( edit, dpi ), FALSE );
   SendMessageW( edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM( margin, margin ) );
   if( byRef )
   {
      SetPropW( edit, guiVarProperty, ( HANDLE )var );
      if( var != NULL && !IS_NIL( var ) )
         guiEditSetValue( ctx, edit, var );
   }

   /* PICTURE; without it no more characters than the variable has, as a GET */
   if( ARG_ISCHAR( ctx, 7 ) )
      guiEditSetPicture( ctx, edit, paritem( ctx, 7 ) );
   else if( length > 0 )
      SendMessageW( edit, EM_LIMITTEXT, ( WPARAM )length, 0 );

   /* nLen characters are seen, without it the whole variable; a longer value scrolls in the field */
   if( ARG_ISNUM( ctx, 4 ) )
      chars = parni( ctx, 4 );
   else
      chars = IIF( length > 0, length, GetWindowTextLengthW( edit ) );

   dc = GetDC( edit );
   old = SelectObject( dc, guiFontOf( edit, dpi ) );
   GetTextMetricsW( dc, &metrics );
   SelectObject( dc, old );
   ReleaseDC( edit, dc );
   width = IIF( chars > 0, chars, 10 ) * metrics.tmAveCharWidth + 2 * ( margin + edge ) + 1;
   height = IIF( ARG_ISNUM( ctx, 5 ), guiScale( parni( ctx, 5 ), dpi ), metrics.tmHeight + 2 * edge + margin );
   SetWindowPos( edit, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
   guiReturnSelf( ctx );
}

/* A SAY: nLen characters of the fixed font 9x18 wide as a GET of nLen characters, so a SAY and a GET from the
   same column end in the same place; without nLen as long as the text */
void guiSayNew( CALL_CTX *ctx )
{
   GUI_OWNFONT own;
   TEXTMETRICW metrics;
   HWND label;
   HFONT font;
   HDC dc;
   HGDIOBJ old;
   UINT dpi;
   int chars, margin, edge, width, height;

   guiControlNew( ctx, GUI_LABEL, 200, 20, 1 );
   label = guiObjectHandle( ctx, ctx->self );
   if( label == NULL )
      return;

   dpi = GetDpiForWindow( label );
   margin = guiScale( 2, dpi );
   edge = GetSystemMetricsForDpi( SM_CXEDGE, dpi );
   memset( &own, 0, sizeof( own ) );
   lstrcpynW( own.name, guiXfontName, LF_FACESIZE );
   font = guiOwnFontCreate( &own, dpi );
   dc = GetDC( label );
   old = SelectObject( dc, font );
   GetTextMetricsW( dc, &metrics );
   SelectObject( dc, old );
   ReleaseDC( label, dc );
   DeleteObject( font );
   chars = IIF( ARG_ISNUM( ctx, 4 ), parni( ctx, 4 ), GetWindowTextLengthW( label ) );
   width = IIF( chars > 0, chars, 10 ) * metrics.tmAveCharWidth + 2 * ( margin + edge ) + 1;
   height = IIF( ARG_ISNUM( ctx, 5 ), guiScale( parni( ctx, 5 ), dpi ), metrics.tmHeight + 2 * edge + margin );
   SetWindowPos( label, NULL, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
   guiReturnSelf( ctx );
}

/* GUI_EVENT_CREATE: create the window of a control object in its parent */
void guiControlCreate( CALL_CTX *ctx )
{
   ITEM *handleSlot = objDataSlot( ctx, 1 );
   ITEM *parentSlot = objDataSlot( ctx, 2 );
   ITEM *parentItem = ( ITEM * )paritem( ctx, 1 );
   const int kind = parni( ctx, 2 );
   const wchar_t *className = L"STATIC";
   DWORD style = WS_CHILD | WS_VISIBLE;
   DWORD exStyle = 0;
   wchar_t *text;
   HWND parent, control;
   const DWORD listStyle = LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES;
   HINSTANCE instance = GetModuleHandleW( NULL );
   UINT dpi;
   DWORD error;
   HMENU id;
   int valid, x, y, cx, cy;

   valid = handleSlot != NULL && parentSlot != NULL && parentItem != NULL && objIsKindOf( parentItem, "GUIWINDOW" );
   parent = IIF( valid, guiObjectHandle( ctx, parentItem ), NULL );
   valid = parent != NULL && IsWindow( parent ) && parni( ctx, 6 ) >= 0 && parni( ctx, 7 ) >= 0;
   if( !valid )
   {
      guiRaise( ctx, "GUICONTROL:NEW" );
      return;
   }

   switch( kind )
   {
   case GUI_LABEL:
      style |= SS_LEFT;
      break;
   /* Edit fields do not paint over a GET of several rows that grows over them */
   case GUI_EDIT:
      className = L"EDIT";
      style |= WS_TABSTOP | WS_CLIPSIBLINGS | ES_AUTOHSCROLL;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   case GUI_MEMO:
      className = L"EDIT";
      style |= WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   /* A GET of several rows: the text wraps, without a scroll bar; Enter goes to the next field */
   case GUI_GETMEMO:
      className = L"EDIT";
      style |= WS_TABSTOP | WS_CLIPSIBLINGS | ES_MULTILINE | ES_AUTOVSCROLL;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   case GUI_BUTTON:
      className = L"BUTTON";
      style |= WS_TABSTOP | BS_PUSHBUTTON;
      break;
   case GUI_CHECKBOX:
      className = L"BUTTON";
      style |= WS_TABSTOP | BS_AUTOCHECKBOX;
      break;
   case GUI_RADIO:
      className = L"BUTTON";
      style |= WS_TABSTOP | BS_AUTORADIOBUTTON;
      break;
   /* A frame does not paint over the controls lying in it */
   case GUI_GROUPBOX:
      className = L"BUTTON";
      style |= BS_GROUPBOX | WS_CLIPSIBLINGS;
      break;
   case GUI_LISTBOX:
      className = L"LISTBOX";
      style |= WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   case GUI_COMBOBOX:
      className = L"COMBOBOX";
      style |= WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST;
      break;
   case GUI_PROGRESSBAR:
      guiInitCommonControls();
      className = PROGRESS_CLASSW;
      break;
   case GUI_STATUSBAR:
      guiInitCommonControls();
      className = STATUSCLASSNAMEW;
      style |= SBARS_SIZEGRIP | CCS_BOTTOM;
      break;
   case GUI_DATEPICKER:
      guiInitCommonControls();
      className = DATETIMEPICK_CLASSW;
      style |= WS_TABSTOP | DTS_SHORTDATEFORMAT;
      break;
   case GUI_SLIDER:
      guiInitCommonControls();
      className = TRACKBAR_CLASSW;
      style |= WS_TABSTOP | TBS_HORZ;
      break;
   case GUI_TABCONTROL:
      guiInitCommonControls();
      className = WC_TABCONTROLW;
      style |= WS_TABSTOP | WS_CLIPSIBLINGS;
      exStyle = WS_EX_CONTROLPARENT;
      break;
   case GUI_LISTVIEW:
      guiInitCommonControls();
      className = WC_LISTVIEWW;
      style |= WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   case GUI_TREEVIEW:
      guiInitCommonControls();
      className = WC_TREEVIEWW;
      style |= WS_TABSTOP | TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   case GUI_TOOLBAR:
      guiInitCommonControls();
      className = TOOLBARCLASSNAMEW;
      style |= TBSTYLE_FLAT | TBSTYLE_LIST | TBSTYLE_TOOLTIPS | WS_CLIPSIBLINGS;
      style |= CCS_NOPARENTALIGN | CCS_NORESIZE | CCS_NODIVIDER;
      break;
   case GUI_BROWSE:
      if( !guiRegisterBrowseClass( instance ) )
      {
         guiRaiseWin32( ctx, "RegisterClassExW", GetLastError() );
         return;
      }

      className = guiBrowseClassName;
      style |= WS_TABSTOP | WS_VSCROLL | WS_HSCROLL;
      exStyle = WS_EX_CLIENTEDGE;
      break;
   default:
      guiRaise( ctx, "GUICONTROL:NEW" );
      return;
   }

   text = guiText( ctx, paritem( ctx, 3 ), "GUICONTROL:NEW" );
   if( text == NULL )
      return;

   if( kind == GUI_MEMO )
      text = guiCrlf( text );

   if( kind != GUI_RADIO || !guiIsRadio( GetWindow( GetWindow( parent, GW_CHILD ), GW_HWNDLAST ) ) )
      style |= WS_GROUP;

   dpi = GetDpiForWindow( parent );
   callbackEnterDll();
   x = guiScale( parni( ctx, 4 ), dpi );
   y = guiScale( parni( ctx, 5 ), dpi );
   cx = guiScale( parni( ctx, 6 ), dpi );
   cy = guiScale( parni( ctx, 7 ), dpi );
   id = ( HMENU )( INT_PTR )controlId;
   control = CreateWindowExW( exStyle, className, text, style, x, y, cx, cy, parent, id, instance, NULL );
   error = GetLastError();
   controlId = IIF( controlId >= GUI_CONTROL_LAST, GUI_CONTROL_FIRST, controlId + 1 );
   if( control != NULL )
   {
      SetWindowLongPtrW( control, GWLP_USERDATA, ( LONG_PTR )ItemNew( ctx->self ) );
      SendMessageW( control, WM_SETFONT, ( WPARAM )guiFont( dpi ), FALSE );
      if( kind == GUI_LISTVIEW )
         SendMessageW( control, LVM_SETEXTENDEDLISTVIEWSTYLE, listStyle, listStyle );
      else if( kind == GUI_TOOLBAR )
         guiToolbarInit( control );
      else if( kind == GUI_EDIT || kind == GUI_GETMEMO )
         SetWindowSubclass( control, guiEditProc, 1, 0 );
      else if( kind == GUI_STATUSBAR )
         SetWindowSubclass( control, guiStatusProc, 1, 0 );
      else if( kind == GUI_BROWSE )
         guiXfontAttach( control );
      else if( kind == GUI_GROUPBOX || kind == GUI_CHECKBOX || kind == GUI_RADIO )
      {
         if( kind == GUI_GROUPBOX )
            SetWindowSubclass( control, guiGroupProc, 1, 0 );

         guiPaintTheme( control );
      }
   }

   callbackLeaveDll();
   xfree( text );
   callbackRaisePending();

   if( control == NULL )
   {
      guiRaiseWin32( ctx, "CreateWindowExW", error );
      return;
   }

   ItemPutPtr( handleSlot, control );
   ItemCopy( parentSlot, parentItem );
   guiReturnSelf( ctx );
}

/* Set the text of a window or a control; an edit field of several lines gets CR LF line ends */
void guiSetText( CALL_CTX *ctx, HWND window, const ITEM *value )
{
   wchar_t *text = guiText( ctx, value, "GUICONTROL:TEXT" );
   BOOL done;
   DWORD error;

   if( text == NULL )
      return;

   if( guiIsMultiline( window ) )
      text = guiCrlf( text );

   callbackEnterDll();
   done = SetWindowTextW( window, text );
   error = GetLastError();
   callbackLeaveDll();
   xfree( text );
   callbackRaisePending();
   if( !done )
      guiRaiseWin32( ctx, "SetWindowTextW", error );
}

/* A data of a gui_Font object */
static int fontValue( CALL_CTX *ctx, const ITEM *font, const char *name, ITEM *value )
{
   ItemClear( value );

   return objSend( ctx, value, ( ITEM * )font, name, 0, NULL );
}

/* A gui_Font gives the control its own font, NIL returns it to the system font */
void guiSetFont( CALL_CTX *ctx, HWND window, const ITEM *value )
{
   ITEM item __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   GUI_OWNFONT *own = NULL;
   GUI_GRID *grid = guiGridOf( window );
   wchar_t *name;

   if( value != NULL && !IS_NIL( value ) && !objIsKindOf( value, "GUIFONT" ) )
   {
      guiRaise( ctx, "GUICONTROL:FONT" );
      return;
   }

   if( value != NULL && !IS_NIL( value ) )
   {
      own = ( GUI_OWNFONT * )xgrab( sizeof( GUI_OWNFONT ) );
      memset( own, 0, sizeof( *own ) );
      if( fontValue( ctx, value, "SIZE", &item ) && IS_NUMERIC( &item ) && ItemGetNI( &item ) > 0 )
         own->size = ItemGetNI( &item );

      if( fontValue( ctx, value, "BOLD", &item ) && IS_LOGICAL( &item ) )
         own->bold = item.u.logical;

      if( fontValue( ctx, value, "ITALIC", &item ) && IS_LOGICAL( &item ) )
         own->italic = item.u.logical;

      if( fontValue( ctx, value, "NAME", &item ) && IS_STRING( &item ) && ItemGetCLen( &item ) > 0 )
      {
         name = guiText( ctx, &item, "GUICONTROL:FONT" );
         if( name != NULL )
         {
            lstrcpynW( own->name, name, LF_FACESIZE );
            xfree( name );
         }
      }
   }

   callbackEnterDll();
   guiFontRelease( window );
   if( own != NULL )
      SetPropW( window, guiFontProperty, own );

   SendMessageW( window, WM_SETFONT, ( WPARAM )guiFontOf( window, GetDpiForWindow( window ) ), TRUE );
   if( grid != NULL )
      grid->valid = 0;

   InvalidateRect( window, NULL, TRUE );
   callbackLeaveDll();
   callbackRaisePending();
}

/* An edit field of a combo box holds the focus for it, so the focus may be in a child of the control */
int guiFocused( HWND window )
{
   HWND focus = GetFocus();

   return focus != NULL && ( focus == window || IsChild( window, focus ) );
}

/* Show or hide a control */
void guiSetVisible( HWND window, int visible )
{
   guiShow( window, visible );
}

/* Enable or disable a control */
void guiSetEnabled( HWND window, int enabled )
{
   callbackEnterDll();
   EnableWindow( window, enabled );
   callbackLeaveDll();
   callbackRaisePending();
}

/* Give a control the focus */
void guiSetFocus( HWND window )
{
   callbackEnterDll();
   SetFocus( window );
   callbackLeaveDll();
   callbackRaisePending();
}

/* The anchored sides of a control and its distances from the sides of its parent */
static void anchorMeasure( HWND window, GUI_ANCHOR *anchor, int flags )
{
   RECT frame, client;
   int right, bottom;

   guiChildFrame( window, &frame );
   GetClientRect( GetParent( window ), &client );
   right = client.right - frame.right;
   bottom = client.bottom - frame.bottom;
   *anchor = ( GUI_ANCHOR ){ flags, frame.left, frame.top, right, bottom };
}

/* Return the anchored sides as "LTRB" letters */
void guiGetAnchor( CALL_CTX *ctx, HWND window )
{
   const GUI_ANCHOR *anchor = ( const GUI_ANCHOR * )GetPropW( window, guiAnchorProperty );
   char text[5];
   int length = 0;

   if( anchor == NULL )
   {
      retc( ctx, "LT" );
      return;
   }

   if( anchor->flags & GUI_ANCHOR_LEFT )
      text[length++] = 'L';

   if( anchor->flags & GUI_ANCHOR_TOP )
      text[length++] = 'T';

   if( anchor->flags & GUI_ANCHOR_RIGHT )
      text[length++] = 'R';

   if( anchor->flags & GUI_ANCHOR_BOTTOM )
      text[length++] = 'B';

   text[length] = '\0';
   retc( ctx, text );
}

/* Anchor a control to sides of its parent given as "LTRB" letters */
void guiSetAnchor( CALL_CTX *ctx, HWND window, const ITEM *value )
{
   const char *spec;
   size_t length = 0;
   void *handle = NULL;
   int flags = 0;
   GUI_ANCHOR *anchor;
   size_t i;

   spec = IIF( value != NULL && IS_STRING( value ), itemGetStrUTF8( value, &handle, &length ), NULL );
   for( i = 0; spec != NULL && i < length; ++i )
   {
      switch( spec[i] )
      {
      case 'L': case 'l': flags |= GUI_ANCHOR_LEFT; break;
      case 'T': case 't': flags |= GUI_ANCHOR_TOP; break;
      case 'R': case 'r': flags |= GUI_ANCHOR_RIGHT; break;
      case 'B': case 'b': flags |= GUI_ANCHOR_BOTTOM; break;
      default: spec = NULL; break;
      }
   }

   xstrfree( handle );
   if( spec == NULL )
   {
      guiRaise( ctx, "GUICONTROL:ANCHOR" );
      return;
   }

   anchor = ( GUI_ANCHOR * )GetPropW( window, guiAnchorProperty );
   if( anchor == NULL )
   {
      anchor = ( GUI_ANCHOR * )xgrab( sizeof( *anchor ) );
      if( !SetPropW( window, guiAnchorProperty, anchor ) )
      {
         xfree( anchor );
         guiRaiseWin32( ctx, "SetPropW", GetLastError() );
         return;
      }
   }

   anchorMeasure( window, anchor, flags );
}

/* The position or the size of a control at 96 DPI */
int guiBounds( HWND window, GUI_BOUND part )
{
   RECT frame;
   int value;

   guiChildFrame( window, &frame );
   switch( part )
   {
   case GUI_X: value = frame.left; break;
   case GUI_Y: value = frame.top; break;
   case GUI_WIDTH: value = frame.right - frame.left; break;
   default: value = frame.bottom - frame.top; break;
   }

   return MulDiv( value, USER_DEFAULT_SCREEN_DPI, ( int )GetDpiForWindow( window ) );
}

/* Set the position or the size of a control, given at 96 DPI; its anchor follows */
void guiSetBounds( CALL_CTX *ctx, HWND window, GUI_BOUND part, int value )
{
   const int scaled = guiScale( value, GetDpiForWindow( window ) );
   GUI_ANCHOR *anchor = ( GUI_ANCHOR * )GetPropW( window, guiAnchorProperty );
   RECT frame;
   int x, y, width, height;

   if( value < 0 && ( part == GUI_WIDTH || part == GUI_HEIGHT ) )
   {
      guiRaise( ctx, "GUICONTROL:SIZE" );
      return;
   }

   guiChildFrame( window, &frame );
   x = IIF( part == GUI_X, scaled, frame.left );
   y = IIF( part == GUI_Y, scaled, frame.top );
   width = IIF( part == GUI_WIDTH, scaled, frame.right - frame.left );
   height = IIF( part == GUI_HEIGHT, scaled, frame.bottom - frame.top );
   callbackEnterDll();
   SetWindowPos( window, NULL, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE );
   if( guiHasClass( window, WC_TABCONTROLW ) )
      guiTabLayout( window, 0 );

   callbackLeaveDll();
   if( anchor != NULL )
      anchorMeasure( window, anchor, anchor->flags );

   callbackRaisePending();
}

/* Send a message to a control between callbackEnterDll() and callbackLeaveDll() */
LRESULT guiSend( HWND window, UINT message, WPARAM wParam, LPARAM lParam )
{
   LRESULT result;

   callbackEnterDll();
   result = SendMessageW( window, message, wParam, lParam );
   callbackLeaveDll();
   callbackRaisePending();

   return result;
}

/* Set the tool tip of a control; the window keeps one tool tip control for all */
void guiSetToolTip( CALL_CTX *ctx, HWND control, const ITEM *value )
{
   HWND root = GetAncestor( control, GA_ROOT );
   HWND tip = ( HWND )GetPropW( root, guiToolTipProperty );
   wchar_t *text = guiText( ctx, value, "GUICONTROL:TOOLTIP" );
   TTTOOLINFOW info;

   if( text == NULL )
      return;

   callbackEnterDll();
   if( tip == NULL )
   {
      DWORD exStyle = WS_EX_TOPMOST;
      DWORD style = WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX;
      HINSTANCE instance = GetModuleHandleW( NULL );
      int pos = CW_USEDEFAULT;

      guiInitCommonControls();
      tip = CreateWindowExW( exStyle, TOOLTIPS_CLASSW, NULL, style, pos, pos, pos, pos, root, NULL, instance, NULL );
      if( tip != NULL )
         SetPropW( root, guiToolTipProperty, tip );
   }

   if( tip != NULL )
   {
      memset( &info, 0, sizeof( info ) );
      info.cbSize = sizeof( info );
      info.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
      info.hwnd = root;
      info.uId = ( UINT_PTR )control;
      info.lpszText = text;
      SendMessageW( tip, TTM_DELTOOLW, 0, ( LPARAM )&info );
      if( text[0] != L'\0' )
         SendMessageW( tip, TTM_ADDTOOLW, 0, ( LPARAM )&info );
   }

   callbackLeaveDll();
   xfree( text );
   callbackRaisePending();
   if( tip == NULL )
      guiRaiseWin32( ctx, "CreateWindowExW", GetLastError() );
}

/* Whether an edit field is read-only */
int guiReadOnly( HWND window )
{
   return ( GetWindowLongPtrW( window, GWL_STYLE ) & ES_READONLY ) != 0;
}

/* Make an edit field read-only or editable */
void guiSetReadOnly( HWND window, int readOnly )
{
   guiSend( window, EM_SETREADONLY, ( WPARAM )IIF( readOnly, TRUE, FALSE ), 0 );
}

/* The most characters an edit field takes */
int guiMaxLength( HWND window )
{
   return ( int )SendMessageW( window, EM_GETLIMITTEXT, 0, 0 );
}

/* Set the most characters an edit field takes */
void guiSetMaxLength( HWND window, int length )
{
   guiSend( window, EM_SETLIMITTEXT, ( WPARAM )length, 0 );
}

/* Whether a check box or a radio button is checked */
int guiGetCheck( HWND window )
{
   return guiSend( window, BM_GETCHECK, 0, 0 ) == BST_CHECKED;
}

/* Check or clear a check box or a radio button; a checked radio button clears the others of its group */
void guiSetCheck( HWND window, int checked )
{
   HWND parent = GetParent( window );
   HWND sibling;

   if( checked && guiIsRadio( window ) )
   {
      sibling = GetNextDlgGroupItem( parent, window, FALSE );
      while( sibling != NULL && sibling != window )
      {
         if( guiIsRadio( sibling ) )
            guiSend( sibling, BM_SETCHECK, BST_UNCHECKED, 0 );

         sibling = GetNextDlgGroupItem( parent, sibling, FALSE );
      }
   }

   guiSend( window, BM_SETCHECK, IIF( checked, BST_CHECKED, BST_UNCHECKED ), 0 );
}

/* Whether a button is the default or, with cancel, the cancel button of its window */
int guiButtonRole( HWND button, int cancel )
{
   return ( HWND )GetPropW( GetParent( button ), IIF( cancel, guiCancelProperty, guiDefaultProperty ) ) == button;
}

/* Make a button the default or the cancel button of its window, or take the role away */
void guiSetButtonRole( HWND button, int cancel, int enabled )
{
   const wchar_t *property = IIF( cancel, guiCancelProperty, guiDefaultProperty );
   HWND parent = GetParent( button );
   HWND previous = ( HWND )GetPropW( parent, property );

   if( !cancel && previous != NULL && IsWindow( previous ) && ( previous != button || !enabled ) )
      guiSend( previous, BM_SETSTYLE, BS_PUSHBUTTON, TRUE );

   if( enabled )
      SetPropW( parent, property, button );
   else if( previous == button )
      RemovePropW( parent, property );

   if( !cancel && enabled )
      guiSend( button, BM_SETSTYLE, BS_DEFPUSHBUTTON, TRUE );
}
