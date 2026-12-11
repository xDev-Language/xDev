/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-menu.c
 *
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>
#include "internal-gui.h"

/* A key name of a shortcut, its virtual key and the text shown in menus */
typedef struct
{
   const char *name;
   UINT key;
   const char *display;
} GUI_KEYNAME;

static const GUI_KEYNAME keyNames[] = {
   { "DEL", VK_DELETE, "Del" }, { "DELETE", VK_DELETE, "Del" }, { "INS", VK_INSERT, "Ins" },
   { "INSERT", VK_INSERT, "Ins" }, { "HOME", VK_HOME, "Home" }, { "END", VK_END, "End" },
   { "PGUP", VK_PRIOR, "PgUp" }, { "PAGEUP", VK_PRIOR, "PgUp" }, { "PGDN", VK_NEXT, "PgDn" },
   { "PAGEDOWN", VK_NEXT, "PgDn" }, { "ESC", VK_ESCAPE, "Esc" }, { "ESCAPE", VK_ESCAPE, "Esc" },
   { "ENTER", VK_RETURN, "Enter" }, { "RETURN", VK_RETURN, "Enter" }, { "TAB", VK_TAB, "Tab" },
   { "SPACE", VK_SPACE, "Space" }, { "BACKSPACE", VK_BACK, "Backspace" }, { "UP", VK_UP, "Up" },
   { "DOWN", VK_DOWN, "Down" }, { "LEFT", VK_LEFT, "Left" }, { "RIGHT", VK_RIGHT, "Right" }
};
static int menuId = GUI_MENU_FIRST;
static int menuImageSize = 16;
static HFONT menuFontHandle;
static UINT menuFontDpi;

/* oWindow:<cName>: the first control among all children of the window with this :name, upper and lower case alike */
typedef struct
{
   CALL_CTX *ctx;
   const char *name;
   int found;
} GUI_FIND;

/* ---------------------------------------------------------------------------------------------
   Menus
   --------------------------------------------------------------------------------------------- */

/* A menu bar, or with popup a drop-down menu; the kind is kept in the menu data */
HMENU guiMenuCreate( CALL_CTX *ctx, int popup )
{
   HMENU menu = IIF( popup, CreatePopupMenu(), CreateMenu() );
   MENUINFO info = { sizeof( info ), MIM_MENUDATA, 0, 0, NULL, 0, ( ULONG_PTR )( popup != 0 ) };

   if( menu == NULL )
      guiRaiseWin32( ctx, "CreateMenu", GetLastError() );
   else
      SetMenuInfo( menu, &info );

   return menu;
}

/* Whether a menu is a drop-down menu */
static int isPopupMenu( HMENU menu )
{
   MENUINFO info = { sizeof( info ), MIM_MENUDATA, 0, 0, NULL, 0, 0 };

   return GetMenuInfo( menu, &info ) && info.dwMenuData != 0;
}

/* Turn the extended style of menus on or off and set the size of their pictures; returns the previous style */
int guiMenuStyle( int extended, int imageSize )
{
   int previous = guiMenuExtended;

   guiMenuExtended = extended;
   if( imageSize > 0 )
      menuImageSize = imageSize;

   return previous;
}

/* The menu font for dpi, made again when the DPI changes */
static HFONT menuFont( UINT dpi )
{
   NONCLIENTMETRICSW metrics;

   if( menuFontHandle != NULL && menuFontDpi == dpi )
      return menuFontHandle;

   memset( &metrics, 0, sizeof( metrics ) );
   metrics.cbSize = sizeof( metrics );
   if( !SystemParametersInfoForDpi( SPI_GETNONCLIENTMETRICS, sizeof( metrics ), &metrics, 0, dpi ) )
      return ( HFONT )GetStockObject( DEFAULT_GUI_FONT );

   if( menuFontHandle != NULL )
      DeleteObject( menuFontHandle );

   menuFontHandle = CreateFontIndirectW( &metrics.lfMenuFont );
   menuFontDpi = dpi;

   return menuFontHandle;
}

/* The last item of the menu gets its picture: in the extended style the item is drawn by the program, otherwise
   Windows shows the picture beside the text */
static void menuDecorate( CALL_CTX *ctx, HMENU menu, const wchar_t *text, const ITEM *file, int separator,
                          const char *operation )
{
   HBITMAP picture = NULL;
   GUI_MENUITEM *item;
   MENUITEMINFOW info;
   BITMAP size;
   const wchar_t *tab;

   if( file != NULL && !IS_NIL( file ) )
   {
      picture = guiPicture( ctx, file, operation );
      if( picture == NULL )
         return;
   }

   memset( &info, 0, sizeof( info ) );
   info.cbSize = sizeof( info );
   if( !guiMenuExtended )
   {
      if( picture != NULL )
      {
         info.fMask = MIIM_BITMAP;
         info.hbmpItem = picture;
         SetMenuItemInfoW( menu, ( UINT )GetMenuItemCount( menu ) - 1, TRUE, &info );
      }
      return;
   }

   item = ( GUI_MENUITEM * )xgrab( sizeof( GUI_MENUITEM ) );
   memset( item, 0, sizeof( *item ) );
   item->bar = !isPopupMenu( menu );
   item->separator = separator;
   if( text != NULL )
   {
      tab = wcschr( text, L'\t' );
      item->text = ( wchar_t * )xgrabArray( wcslen( text ) + 1, sizeof( wchar_t ) );
      wcscpy( item->text, text );
      if( tab != NULL )
      {
         item->text[tab - text] = L'\0';
         item->shortcut = item->text + ( tab - text ) + 1;
      }
   }

   if( picture != NULL )
   {
      GetObjectW( picture, sizeof( size ), &size );
      item->image = ImageList_Create( size.bmWidth, size.bmHeight, ILC_COLOR32 | ILC_MASK, 1, 1 );
      if( item->image != NULL )
      {
         if( guiHasAlpha( &size ) )
            ImageList_Add( item->image, picture, NULL );
         else
            ImageList_AddMasked( item->image, picture, guiCornerColor( picture ) );
      }

      DeleteObject( picture );
   }

   info.fMask = MIIM_FTYPE | MIIM_DATA;
   info.fType = MFT_OWNERDRAW | IIF( separator, MFT_SEPARATOR, 0 );
   info.dwItemData = ( ULONG_PTR )item;
   SetMenuItemInfoW( menu, ( UINT )GetMenuItemCount( menu ) - 1, TRUE, &info );
}

/* Width of the picture strip of drop-down menus */
static int menuStrip( UINT dpi )
{
   return guiScale( menuImageSize + 10, dpi );
}

/* WM_MEASUREITEM: the size of a menu item drawn in the extended style */
void guiMenuMeasure( HWND window, MEASUREITEMSTRUCT *measure )
{
   const GUI_MENUITEM *item = ( const GUI_MENUITEM * )measure->itemData;
   UINT dpi = GetDpiForWindow( window );
   HDC dc;
   HGDIOBJ old;
   SIZE text = { 0, 0 }, keys = { 0, 0 };
   int shortcut, height, image;

   if( item->separator )
   {
      measure->itemWidth = ( UINT )menuStrip( dpi );
      measure->itemHeight = ( UINT )guiScale( 5, dpi );
      return;
   }

   dc = GetDC( window );
   old = SelectObject( dc, menuFont( dpi ) );
   GetTextExtentPoint32W( dc, item->text, ( int )wcslen( item->text ), &text );
   if( item->shortcut != NULL )
      GetTextExtentPoint32W( dc, item->shortcut, ( int )wcslen( item->shortcut ), &keys );

   SelectObject( dc, old );
   ReleaseDC( window, dc );
   if( item->bar )
   {
      measure->itemWidth = ( UINT )( text.cx + guiScale( 8, dpi ) );
      measure->itemHeight = ( UINT )( text.cy + guiScale( 4, dpi ) );
      return;
   }

   shortcut = IIF( keys.cx > 0, guiScale( 32, dpi ) + keys.cx, 0 );
   height = text.cy + guiScale( 8, dpi );
   image = guiScale( menuImageSize + 6, dpi );
   measure->itemWidth = ( UINT )( menuStrip( dpi ) + guiScale( 8, dpi ) + text.cx + shortcut + guiScale( 16, dpi ) );
   measure->itemHeight = ( UINT )IIF( image > height, image, height );
}

/* A gradient from the first color to the second, across ( lVertical .F. ) or down the rectangle */
static void menuGradient( HDC dc, const RECT *area, COLORREF first, COLORREF second, int vertical )
{
   int size = IIF( vertical, area->bottom - area->top, area->right - area->left );
   int steps = IIF( size > 1, size - 1, 1 );
   int i;
   RECT line;

   for( i = 0; i < size; ++i )
   {
      int red = GetRValue( first ) + ( GetRValue( second ) - GetRValue( first ) ) * i / steps;
      int green = GetGValue( first ) + ( GetGValue( second ) - GetGValue( first ) ) * i / steps;
      int blue = GetBValue( first ) + ( GetBValue( second ) - GetBValue( first ) ) * i / steps;

      SetDCBrushColor( dc, RGB( red, green, blue ) );
      if( vertical )
         SetRect( &line, area->left, area->top + i, area->right, area->top + i + 1 );
      else
         SetRect( &line, area->left + i, area->top, area->left + i + 1, area->bottom );

      FillRect( dc, &line, ( HBRUSH )GetStockObject( DC_BRUSH ) );
   }
}

/* WM_DRAWITEM: draw a menu item in the extended style */
void guiMenuDraw( HWND window, const DRAWITEMSTRUCT *draw )
{
   const GUI_MENUITEM *item = ( const GUI_MENUITEM * )draw->itemData;
   UINT dpi = GetDpiForWindow( window );
   HDC dc = draw->hDC;
   RECT area = draw->rcItem;
   RECT part;
   int strip = menuStrip( dpi );
   int grayed = ( draw->itemState & ( ODS_GRAYED | ODS_DISABLED ) ) != 0;
   int selected = !item->separator && !grayed && ( draw->itemState & ( ODS_SELECTED | ODS_HOTLIGHT ) ) != 0;
   HGDIOBJ old;
   int width, height;

   SetBkMode( dc, TRANSPARENT );
   old = SelectObject( dc, menuFont( dpi ) );
   if( item->bar )
   {
      if( selected )
      {
         SetDCBrushColor( dc, RGB( 182, 189, 210 ) );
         FillRect( dc, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
         SetDCBrushColor( dc, RGB( 10, 36, 106 ) );
         FrameRect( dc, &area, ( HBRUSH )GetStockObject( DC_BRUSH ) );
      }
      else
         menuGradient( dc, &area, RGB( 252, 251, 248 ), RGB( 229, 226, 215 ), 1 );

      SetTextColor( dc, GetSysColor( IIF( grayed, COLOR_GRAYTEXT, COLOR_MENUTEXT ) ) );
      DrawTextW( dc, item->text, -1, &area, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX );
      SelectObject( dc, old );
      return;
   }

   part = area;
   part.right = part.left + strip;
   menuGradient( dc, &part, RGB( 255, 255, 255 ), RGB( 215, 212, 203 ), 0 );
   part = area;
   part.left += strip;
   SetDCBrushColor( dc, RGB( 252, 252, 249 ) );
   FillRect( dc, &part, ( HBRUSH )GetStockObject( DC_BRUSH ) );
   if( item->separator )
   {
      int middle = ( area.top + area.bottom ) / 2;

      SetRect( &part, area.left + strip + guiScale( 8, dpi ), middle, area.right, middle + 1 );
      SetDCBrushColor( dc, RGB( 197, 194, 184 ) );
      FillRect( dc, &part, ( HBRUSH )GetStockObject( DC_BRUSH ) );
      SelectObject( dc, old );
      return;
   }

   if( selected )
   {
      part = area;
      InflateRect( &part, -guiScale( 1, dpi ), 0 );
      SetDCBrushColor( dc, RGB( 182, 189, 210 ) );
      FillRect( dc, &part, ( HBRUSH )GetStockObject( DC_BRUSH ) );
      SetDCBrushColor( dc, RGB( 10, 36, 106 ) );
      FrameRect( dc, &part, ( HBRUSH )GetStockObject( DC_BRUSH ) );
   }

   if( item->image != NULL && ImageList_GetIconSize( item->image, &width, &height ) )
   {
      int x = area.left + ( strip - width ) / 2;
      int y = area.top + ( area.bottom - area.top - height ) / 2;
      UINT style = ILD_TRANSPARENT | IIF( grayed, ILD_BLEND50, 0 );

      ImageList_DrawEx( item->image, 0, dc, x, y, 0, 0, CLR_NONE, CLR_NONE, style );
   }

   SetTextColor( dc, GetSysColor( IIF( grayed, COLOR_GRAYTEXT, COLOR_MENUTEXT ) ) );
   part = area;
   part.left += strip + guiScale( 8, dpi );
   part.right -= guiScale( 20, dpi );
   DrawTextW( dc, item->text, -1, &part, DT_SINGLELINE | DT_LEFT | DT_VCENTER | DT_NOPREFIX );
   if( item->shortcut != NULL )
      DrawTextW( dc, item->shortcut, -1, &part, DT_SINGLELINE | DT_RIGHT | DT_VCENTER | DT_NOPREFIX );

   SelectObject( dc, old );
}

/* Set the context menu of a window or a control: a drop-down gui_Menu, NIL removes it */
void guiSetContextMenu( CALL_CTX *ctx, size_t slot, const char *operation )
{
   const ITEM *value = paritem( ctx, 1 );
   ITEM *data = objDataSlot( ctx, slot );
   HMENU menu;

   if( data == NULL )
      return;

   if( value == NULL || IS_NIL( value ) )
      ItemClear( data );
   else
   {
      menu = guiObjectMenu( ctx, value, operation );
      if( menu == NULL )
         return;

      if( !isPopupMenu( menu ) )
      {
         guiRaise( ctx, operation );
         return;
      }

      ItemCopy( data, value );
   }

   if( value != NULL )
      ItemReturn( ctx, value );
}

/* A shortcut such as "Ctrl+S" as a virtual key and modifiers, and its text for menus; 0 when it is not valid */
int guiParseShortcut( const char *text, size_t length, UINT *key, UINT *modifiers, char *display, size_t size )
{
   char token[16];
   char keyName[16] = "";
   size_t start = 0, i, j, n, k;
   const char *ctrl, *shift, *alt;
   int function;

   *key = 0;
   *modifiers = 0;
   for( i = 0; i <= length; ++i )
   {
      if( i < length && text[i] != '+' )
         continue;

      n = i - start;
      if( n == 0 || n >= sizeof( token ) || *key != 0 )
         return 0;

      for( j = 0; j < n; ++j )
         token[j] = ( char )toupper( ( unsigned char )text[start + j] );

      token[n] = '\0';
      start = i + 1;
      function = token[0] == 'F' && n <= 3 && isdigit( ( unsigned char )token[1] );
      function = function && ( n == 2 || isdigit( ( unsigned char )token[2] ) );
      function = function && atoi( token + 1 ) >= 1 && atoi( token + 1 ) <= 24;
      if( strcmp( token, "CTRL" ) == 0 || strcmp( token, "CONTROL" ) == 0 )
         *modifiers |= GUI_CTRL;
      else if( strcmp( token, "SHIFT" ) == 0 )
         *modifiers |= GUI_SHIFT;
      else if( strcmp( token, "ALT" ) == 0 )
         *modifiers |= GUI_ALT;
      else if( n == 1 && isalnum( ( unsigned char )token[0] ) )
      {
         *key = ( UINT )token[0];
         snprintf( keyName, sizeof( keyName ), "%c", token[0] );
      }
      else if( function )
      {
         *key = VK_F1 + ( UINT )atoi( token + 1 ) - 1;
         snprintf( keyName, sizeof( keyName ), "F%d", atoi( token + 1 ) );
      }
      else
      {
         for( k = 0; k < sizeof( keyNames ) / sizeof( keyNames[0] ) && *key == 0; ++k )
         {
            if( strcmp( token, keyNames[k].name ) == 0 )
            {
               *key = keyNames[k].key;
               snprintf( keyName, sizeof( keyName ), "%s", keyNames[k].display );
            }
         }

         if( *key == 0 )
            return 0;
      }
   }

   if( *key == 0 )
      return 0;

   ctrl = IIF( *modifiers & GUI_CTRL, "Ctrl+", "" );
   shift = IIF( *modifiers & GUI_SHIFT, "Shift+", "" );
   alt = IIF( *modifiers & GUI_ALT, "Alt+", "" );
   snprintf( display, size, "%s%s%s%s", ctrl, shift, alt, keyName );

   return 1;
}

/* oWindow:SetKey( cKey, [bAction] ): the key as in gui_Menu, NIL removes it; returns the previous block */
void guiWindowSetKey( CALL_CTX *ctx, HWND window, ITEM *blocks )
{
   GUI_KEYS *keys = ( GUI_KEYS * )GetPropW( window, guiKeysProperty );
   const ITEM *action = paritem( ctx, 2 );
   const int remove = action == NULL || IS_NIL( action );
   UINT key, modifiers;
   char display[48];
   size_t i;
   int valid;

   valid = blocks != NULL && ARG_ISCHAR( ctx, 1 ) && ( remove || IS_BLOCK( action ) );
   if( valid )
      valid = guiParseShortcut( parc( ctx, 1 ), parclen( ctx, 1 ), &key, &modifiers, display, sizeof( display ) );

   if( !valid )
   {
      guiRaise( ctx, "GUIWINDOW:SETKEY" );
      return;
   }

   if( !IS_ARRAY( blocks ) )
      ArrayNew( blocks, 0 );

   if( keys == NULL )
   {
      keys = ( GUI_KEYS * )xgrab( sizeof( GUI_KEYS ) );
      memset( keys, 0, sizeof( *keys ) );
      SetPropW( window, guiKeysProperty, keys );
   }

   for( i = 0; i < keys->count && ( keys->keys[i] != key || keys->modifiers[i] != modifiers ); ++i )
      ;

   if( i < keys->count )
   {
      ArrayGet( blocks, i + 1, ctx->result );
      if( remove )
      {
         ArrayDel( blocks, i + 1 );
         ArraySize( blocks, keys->count - 1 );
         memmove( keys->keys + i, keys->keys + i + 1, ( keys->count - i - 1 ) * sizeof( UINT ) );
         memmove( keys->modifiers + i, keys->modifiers + i + 1, ( keys->count - i - 1 ) * sizeof( UINT ) );
         --keys->count;
      }
      else
         ItemCopy( ArrayGetItemPtr( blocks, i + 1 ), action );
   }
   else if( !remove )
   {
      keys->keys = ( UINT * )xrealloc( keys->keys, ( keys->count + 1 ) * sizeof( UINT ) );
      keys->modifiers = ( UINT * )xrealloc( keys->modifiers, ( keys->count + 1 ) * sizeof( UINT ) );
      keys->keys[keys->count] = key;
      keys->modifiers[keys->count] = modifiers;
      ++keys->count;
      ArrayAdd( blocks, action );
   }
}

/* Look for the control with the name among the children of the window */
static BOOL CALLBACK findControl( HWND child, LPARAM data )
{
   GUI_FIND *find = ( GUI_FIND * )data;
   ITEM *object = ( ITEM * )GetWindowLongPtrW( child, GWLP_USERDATA );
   ITEM name __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( object == NULL || ( ATOM )GetClassLongPtrW( child, GCW_ATOM ) == guiWindowClass )
      return TRUE;

   if( !objIsKindOf( object, "GUICONTROL" ) || !objSend( find->ctx, &name, object, "NAME", 0, NULL ) )
      return TRUE;

   if( !IS_STRING( &name ) || xstricmp( ItemGetCPtr( &name ), find->name ) != 0 )
      return TRUE;

   ItemCopy( find->ctx->result, object );
   find->found = 1;

   return FALSE;
}

/* oWindow:<cName>: return the control with the name; 0 when there is none */
int guiWindowControl( CALL_CTX *ctx, HWND window, const char *name )
{
   GUI_FIND find = { ctx, name, 0 };

   if( name != NULL && *name != '\0' )
      EnumChildWindows( window, findControl, ( LPARAM )&find );

   return find.found;
}

/* The focus goes to the next or the previous control of the window in the order of Tab */
void guiWindowFocusNext( HWND window, int previous )
{
   HWND focus = GetFocus();
   HWND next;

   callbackEnterDll();
   next = GetNextDlgTabItem( window, IIF( focus != NULL && IsChild( window, focus ), focus, NULL ), previous );
   if( next != NULL )
      SetFocus( next );

   callbackLeaveDll();
   callbackRaisePending();
}

/* The text of a command with its shortcut after a tab, as UTF-16; NULL with an error raised */
static wchar_t *menuText( CALL_CTX *ctx, const ITEM *text, const ITEM *shortcut, UINT *key, UINT *modifiers )
{
   void *handle = NULL;
   size_t length = 0, count, extra, i;
   const char *spec;
   char display[64];
   wchar_t *wide, *result;
   int valid;

   *key = 0;
   *modifiers = 0;
   if( shortcut == NULL || IS_NIL( shortcut ) )
      return guiText( ctx, text, "GUIMENU:ADD" );

   spec = IIF( IS_STRING( shortcut ), itemGetStrUTF8( shortcut, &handle, &length ), NULL );
   valid = spec != NULL && guiParseShortcut( spec, length, key, modifiers, display, sizeof( display ) );
   xstrfree( handle );
   if( !valid )
   {
      guiRaise( ctx, "GUIMENU:ADD" );
      return NULL;
   }

   wide = guiText( ctx, text, "GUIMENU:ADD" );
   if( wide == NULL )
      return NULL;

   count = wcslen( wide );
   extra = strlen( display );
   result = ( wchar_t * )xgrabArray( count + extra + 2, sizeof( wchar_t ) );
   memcpy( result, wide, count * sizeof( wchar_t ) );
   result[count] = L'\t';
   for( i = 0; i < extra; ++i )
      result[count + 1 + i] = ( wchar_t )display[i];

   result[count + 1 + extra] = L'\0';
   xfree( wide );

   return result;
}

/* AppendMenuW() with "&" shown as it is, not as an access key; the error stays in GetLastError() */
BOOL guiMenuAppend( HMENU menu, UINT flags, UINT_PTR id, const wchar_t *text )
{
   size_t length = wcslen( text ), i, j = 0;
   wchar_t *shown = ( wchar_t * )xgrabArray( length * 2 + 1, sizeof( wchar_t ) );
   BOOL done;
   DWORD error;

   for( i = 0; i < length; ++i )
   {
      if( text[i] == L'&' )
         shown[j++] = L'&';
      shown[j++] = text[i];
   }
   shown[j] = L'\0';

   done = AppendMenuW( menu, flags, id, shown );
   error = GetLastError();
   xfree( shown );
   SetLastError( error );

   return done;
}

/* Add a command to a menu; returns its identifier, 0 with an error raised */
int guiMenuAdd( CALL_CTX *ctx, HMENU menu, const ITEM *text, const ITEM *action, const ITEM *shortcut,
                const ITEM *image, const ITEM *when )
{
   const ITEM nil = ITEM_NIL_INIT;
   ITEM *onAction, *onWhen;
   wchar_t *wide;
   BOOL done;
   UINT key, modifiers;
   int valid;

   valid = action == NULL || IS_NIL( action ) || IS_BLOCK( action );
   valid = valid && ( when == NULL || IS_NIL( when ) || IS_BLOCK( when ) );
   if( !valid )
   {
      guiRaise( ctx, "GUIMENU:ADD" );
      return 0;
   }

   if( menuId > GUI_MENU_LAST )
   {
      guiRaise( ctx, "GUIMENU:ADD" );
      return 0;
   }

   wide = menuText( ctx, text, shortcut, &key, &modifiers );
   if( wide == NULL )
      return 0;

   done = guiMenuAppend( menu, MF_STRING, ( UINT_PTR )menuId, wide );
   if( !done )
   {
      xfree( wide );
      guiRaiseWin32( ctx, "AppendMenuW", GetLastError() );
      return 0;
   }

   menuDecorate( ctx, menu, wide, image, 0, "GUIMENU:ADD" );
   xfree( wide );
   if( guiActionCount == guiActionCapacity )
   {
      guiActionCapacity = IIF( guiActionCapacity == 0, ( size_t )16, guiActionCapacity * 2 );
      guiActions = ( GUI_ACTION * )xrealloc( guiActions, guiActionCapacity * sizeof( GUI_ACTION ) );
   }

   onAction = ItemNew( IIF( action != NULL, action, &nil ) );
   onWhen = ItemNew( IIF( when != NULL, when, &nil ) );
   guiActions[guiActionCount++] = ( GUI_ACTION ){ menuId, key, modifiers, onAction, onWhen };

   return menuId++;
}

/* Add a drop-down menu to a menu */
void guiMenuAddMenu( CALL_CTX *ctx, HMENU menu, const ITEM *text, HMENU submenu, const ITEM *image )
{
   wchar_t *wide = guiText( ctx, text, "GUIMENU:ADDMENU" );

   if( wide == NULL )
      return;

   if( guiMenuAppend( menu, MF_POPUP, ( UINT_PTR )submenu, wide ) )
      menuDecorate( ctx, menu, wide, image, 0, "GUIMENU:ADDMENU" );
   else
      guiRaiseWin32( ctx, "AppendMenuW", GetLastError() );

   xfree( wide );
}

/* Add a new drop-down gui_Menu to a menu and return it */
void guiMenuAddSubmenu( CALL_CTX *ctx, HMENU menu, const ITEM *text, const ITEM *image )
{
   CLASS_HANDLE handle = clsFindClass( "GUIMENU", NULL );
   ITEM submenu __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HMENU popup;

   if( handle == 0 || !objCreate( ctx, &submenu, handle ) )
      return;

   if( !guiHandlerCall( &result, &submenu, GUI_EVENT_POPUP, 0, NULL ) )
      return;

   popup = guiObjectMenu( ctx, &submenu, "GUIMENU:ADDMENU" );
   if( popup == NULL )
      return;

   guiMenuAddMenu( ctx, menu, text, popup, image );
   ItemCopy( ctx->result, &submenu );
}

/* Add a separator line to a menu */
void guiMenuSeparator( CALL_CTX *ctx, HMENU menu )
{
   if( !AppendMenuW( menu, MF_SEPARATOR, 0, NULL ) )
      guiRaiseWin32( ctx, "AppendMenuW", GetLastError() );
   else if( isPopupMenu( menu ) )
      menuDecorate( ctx, menu, NULL, NULL, 1, "GUIMENU:ADDSEPARATOR" );
}
