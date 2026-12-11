/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-read.c
 *
 */

#include <string.h>
#include "internal-gui.h"
#include "terminal.h"

/* The fields of Read( GetList ) in their order; without them all one-line fields of the window */
static const HWND *readGets;
static size_t readGetCount;

/* Windows changed by Read() and their states before it */
typedef struct
{
   HWND *windows;
   int *states;
   size_t count;
} GUI_WINDOWS;

/* The edit fields made editable, the controls disabled and the labels hidden during Read() */
typedef struct
{
   GUI_WINDOWS edits;
   GUI_WINDOWS locked;
   GUI_WINDOWS covered;
} GUI_READ;

/* ---------------------------------------------------------------------------------------------
   Read() of a window, as ReadModal()
   --------------------------------------------------------------------------------------------- */

/* Add a window and its state to a list */
static void windowsAdd( GUI_WINDOWS *list, HWND window, int state )
{
   list->windows = ( HWND * )xrealloc( list->windows, ( list->count + 1 ) * sizeof( HWND ) );
   list->states = ( int * )xrealloc( list->states, ( list->count + 1 ) * sizeof( int ) );
   list->windows[list->count] = window;
   list->states[list->count] = state;
   ++list->count;
}

/* Release a list of windows */
static void windowsFree( GUI_WINDOWS *list )
{
   xfree( list->windows );
   xfree( list->states );
}

/* Whether a window is an edit field of one line, not the one of a combo box */
static int isLineEdit( HWND window )
{
   if( window == NULL || !guiHasClass( window, L"Edit" ) || guiIsMultiline( window ) )
      return 0;

   return !guiHasClass( GetParent( window ), L"ComboBox" );
}

/* The edit fields become editable; tables, toolbars and lists wait until the end of Read() */
static BOOL CALLBACK readCollect( HWND child, LPARAM data )
{
   GUI_READ *read = ( GUI_READ * )data;
   int field = guiHasClass( child, L"Edit" ) && !guiHasClass( GetParent( child ), L"ComboBox" );
   int locked = guiHasClass( child, guiBrowseClassName ) || guiToolbarOf( child ) != NULL;

   locked = locked || guiHasClass( child, WC_LISTVIEWW ) || guiHasClass( child, WC_TREEVIEWW );
   if( field )
      windowsAdd( &read->edits, child, ( GetWindowLongPtrW( child, GWL_STYLE ) & ES_READONLY ) != 0 );
   else if( locked && IsWindowEnabled( child ) )
      windowsAdd( &read->locked, child, 1 );

   return TRUE;
}

/* A field of GetList is reached also on a page of a tab control not shown now */
static int readReachable( HWND field )
{
   HWND window;

   for( window = field; window != NULL; window = GetParent( window ) )
   {
      if( !( GetWindowLongPtrW( window, GWL_STYLE ) & WS_CHILD ) )
         break;

      if( !guiShown( window ) && !guiHasClass( GetParent( window ), WC_TABCONTROLW ) )
         return 0;
   }

   return 1;
}

/* The one-line edit fields shown now, in the order of Tab; with GetList its fields on all pages */
static size_t readFields( HWND window, HWND *fields, size_t size )
{
   HWND first = GetNextDlgTabItem( window, NULL, FALSE );
   HWND item = first;
   size_t count = 0;
   int guard = 0;

   if( readGetCount > 0 )
   {
      size_t i;

      for( i = 0; i < readGetCount && count < size; ++i )
      {
         HWND get = readGets[i];
         int field = isLineEdit( get ) || GetPropW( get, guiRowsProperty ) != NULL || guiIsChoice( get );

         if( field && readReachable( get ) && IsWindowEnabled( get ) )
            fields[count++] = get;
      }
      return count;
   }

   while( item != NULL && count < size && guard++ < 1000 )
   {
      if( isLineEdit( item ) && IsWindowVisible( item ) && IsWindowEnabled( item ) )
         fields[count++] = item;

      item = GetNextDlgTabItem( window, item, FALSE );
      if( item == first )
         break;
   }

   return count;
}

/* The field with the focus may end Read() only with a valid value */
static int readValid( HWND window )
{
   HWND focus = GetFocus();

   return !isLineEdit( focus ) || !IsChild( window, focus ) || guiEditValid( focus, window, guiMaskOf( focus ) );
}

/* The cursor goes to the start of the field, without selecting its text, as in a GET; the page of
   a tab control holding the field comes up */
static void readFocus( HWND field )
{
   const GUI_MASK *mask = guiMaskOf( field );
   HWND window;

   for( window = field; window != NULL; window = GetParent( window ) )
   {
      if( !( GetWindowLongPtrW( window, GWL_STYLE ) & WS_CHILD ) )
         break;

      if( !guiShown( window ) && guiHasClass( GetParent( window ), WC_TABCONTROLW ) )
      {
         SendMessageW( GetParent( window ), TCM_SETCURSEL, ( WPARAM )( GetDlgCtrlID( window ) - 1 ), 0 );
         guiTabLayout( GetParent( window ), 1 );
      }
   }

   SetFocus( field );

   /* A number stays selected, so the first key typed starts it again, as in a numeric GET */
   if( GetFocus() == field && !( mask != NULL && mask->type == 'N' ) )
      SendMessageW( field, EM_SETSEL, 0, 0 );
}

/* Tab and Shift+Tab go to the next and the previous field, around the end */
static void readTab( HWND window, int previous )
{
   HWND fields[256];
   HWND focus = GetFocus();
   size_t count = readFields( window, fields, 256 );
   size_t i;

   if( count == 0 )
      return;

   for( i = 0; i < count && fields[i] != focus; ++i )
      ;

   if( i == count )
      readFocus( fields[0] );
   else if( previous )
      readFocus( fields[IIF( i == 0, count - 1, i - 1 )] );
   else
      readFocus( fields[IIF( i + 1 == count, 0, i + 1 )] );
}

/* Enter goes to the next field and on the last field ends Read(); returns 1 when Read() ends */
static int readEnter( HWND window )
{
   HWND fields[256];
   HWND focus = GetFocus();
   size_t count = readFields( window, fields, 256 );
   size_t i;

   for( i = 0; i < count && fields[i] != focus; ++i )
      ;

   if( i == count )
   {
      if( count > 0 )
         readFocus( fields[0] );
      return 0;
   }

   if( i + 1 == count )
      return readValid( window );

   readFocus( fields[i + 1] );

   return 0;
}

/* EndRead(): end the running Read(), with saving or without */
void guiWindowEndRead( int save )
{
   if( guiReading > 0 )
      guiReadEnd = save;
}

/* ReadModal() of a window: the fields are edited until Enter on the last one, PgDn, PgUp or Esc;
   returns .T. when the values are saved */
int guiWindowRead( HWND window, const HWND *gets, size_t count, int first )
{
   GUI_READ read;
   HWND root = GetAncestor( window, GA_ROOT );
   HMENU menu = GetMenu( root );
   HWND previous = GetFocus();
   HWND outer = guiReadWindow;
   const HWND *outerGets = readGets;
   size_t outerCount = readGetCount;
   HWND fields[256];
   size_t start;
   UINT *menuStates = NULL;
   int menuCount = IIF( menu != NULL, GetMenuItemCount( menu ), 0 );
   int result = -1;
   int lastKey = 27;
   int status = 1;
   MSG message;
   size_t i;

   memset( &read, 0, sizeof( read ) );
   ++guiReading;
   guiReadEnd = -1;
   guiReadWindow = window;
   readGets = gets;
   readGetCount = count;
   /* The edit fields of GetList come above what lies under them, in their order; check boxes and radio buttons
      keep their place, because the order of the windows makes the groups of radio buttons */
   for( i = 0; i < count; ++i )
   {
      HWND after = HWND_TOP;
      size_t j;

      if( guiIsChoice( gets[i] ) )
         continue;

      for( j = i; j-- > 0; )
      {
         if( GetParent( gets[j] ) == GetParent( gets[i] ) && !guiIsChoice( gets[j] ) )
         {
            after = gets[j];
            break;
         }
      }

      SetWindowPos( gets[i], after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
   }

   /* The labels showing the values under the fields of GetList wait hidden, as SAY under GET; also on the pages
      of a tab control not shown now */
   for( i = 0; i < count; ++i )
   {
      HWND child;
      RECT field, label, common;

      GetWindowRect( gets[i], &field );
      for( child = GetWindow( GetParent( gets[i] ), GW_CHILD ); child != NULL; child = GetWindow( child, GW_HWNDNEXT ) )
      {
         if( !guiHasClass( child, L"Static" ) || !guiShown( child ) || !GetWindowRect( child, &label ) )
            continue;

         if( IntersectRect( &common, &field, &label ) )
         {
            ShowWindow( child, SW_HIDE );
            windowsAdd( &read.covered, child, 1 );
         }
      }
   }

   EnumChildWindows( window, readCollect, ( LPARAM )&read );
   /* Without GetList all edit fields of the window become editable; the fields of GetList are new and editable */
   if( count == 0 )
   {
      for( i = 0; i < read.edits.count; ++i )
         SendMessageW( read.edits.windows[i], EM_SETREADONLY, FALSE, 0 );
   }

   for( i = 0; i < read.locked.count; ++i )
      EnableWindow( read.locked.windows[i], FALSE );

   /* The menu cannot open another part of the program in the middle of Read() */
   if( menuCount > 0 )
   {
      menuStates = ( UINT * )xgrabArray( ( size_t )menuCount, sizeof( UINT ) );
      for( i = 0; i < ( size_t )menuCount; ++i )
      {
         menuStates[i] = GetMenuState( menu, ( UINT )i, MF_BYPOSITION );
         EnableMenuItem( menu, ( UINT )i, MF_BYPOSITION | MF_GRAYED );
      }

      DrawMenuBar( root );
   }

   /* Read() starts in the field nGet of GetList, its page coming up, or in the first field seen now, on the page
      of a tab control shown now */
   start = readFields( window, fields, 256 );
   for( i = 0; i < start && !IsWindowVisible( fields[i] ); ++i )
      ;

   if( first >= 1 && ( size_t )first <= count && IsWindowEnabled( gets[first - 1] ) )
      readFocus( gets[first - 1] );
   else if( start > 0 )
      readFocus( fields[IIF( i < start, i, 0 )] );

   guiReadScoreboard( root, 1 );

   while( result < 0 && IsWindow( window ) && ( status = ( int )GetMessageW( &message, NULL, 0, 0 ) ) > 0 )
   {
      int plain = GetKeyState( VK_CONTROL ) >= 0 && GetKeyState( VK_MENU ) >= 0;
      int rows = GetPropW( message.hwnd, guiRowsProperty ) != NULL;

      if( message.message == WM_KEYDOWN && IsChild( window, message.hwnd ) && plain )
      {
         if( message.wParam == VK_ESCAPE )
         {
            result = 0;
            continue;
         }

         if( message.wParam == VK_NEXT || message.wParam == VK_PRIOR )
         {
            if( readValid( window ) )
            {
               result = 1;
               lastKey = IIF( message.wParam == VK_NEXT, 3, 18 );
            }
            continue;
         }

         if( message.wParam == VK_TAB )
         {
            readTab( window, GetKeyState( VK_SHIFT ) < 0 );
            continue;
         }

         /* In a GET of several rows Shift+Enter begins a new line and Enter goes to the next field */
         if( message.wParam == VK_RETURN && GetKeyState( VK_SHIFT ) < 0 && rows )
         {
            SendMessageW( message.hwnd, EM_REPLACESEL, TRUE, ( LPARAM )L"\r\n" );
            continue;
         }

         if( message.wParam == VK_RETURN && ( !guiIsMultiline( message.hwnd ) || rows ) )
         {
            if( readEnter( window ) )
            {
               result = 1;
               lastKey = 13;
            }
            continue;
         }
      }

      guiDispatchMessage( &message );
      if( guiReadEnd >= 0 )
      {
         if( guiReadEnd == 0 || readValid( window ) )
         {
            result = guiReadEnd;
            lastKey = IIF( guiReadEnd == 1, 3, 27 );
         }

         guiReadEnd = -1;
      }
   }

   if( status == 0 )
      PostQuitMessage( ( int )message.wParam );

   if( IsWindow( window ) )
   {
      for( i = 0; i < read.edits.count; ++i )
      {
         if( IsWindow( read.edits.windows[i] ) )
            SendMessageW( read.edits.windows[i], EM_SETREADONLY, ( WPARAM )read.edits.states[i], 0 );
      }

      for( i = 0; i < read.locked.count; ++i )
      {
         if( IsWindow( read.locked.windows[i] ) )
            EnableWindow( read.locked.windows[i], TRUE );
      }

      /* The focus goes back where it was before Read(), without checking the field it leaves */
      guiValidating = 1;
      if( previous != NULL && IsWindow( previous ) && IsWindowEnabled( previous ) && IsWindowVisible( previous ) )
         SetFocus( previous );

      guiValidating = 0;
   }

   if( menuStates != NULL )
   {
      for( i = 0; i < ( size_t )menuCount && IsMenu( menu ); ++i )
         EnableMenuItem( menu, ( UINT )i, MF_BYPOSITION | ( menuStates[i] & ( MF_GRAYED | MF_DISABLED ) ) );

      if( IsWindow( root ) )
         DrawMenuBar( root );

      xfree( menuStates );
   }

   if( IsWindow( root ) )
      guiReadScoreboard( root, 0 );

   for( i = 0; i < read.covered.count; ++i )
   {
      if( IsWindow( read.covered.windows[i] ) )
         ShowWindow( read.covered.windows[i], SW_SHOW );
   }

   windowsFree( &read.edits );
   windowsFree( &read.locked );
   windowsFree( &read.covered );
   /* The GETs of @var give their values back to the variables, as READ does */
   if( result == 1 )
   {
      for( i = 0; i < count; ++i )
      {
         ITEM *var = ( ITEM * )GetPropW( gets[i], guiVarProperty );

         if( var != NULL && IsWindow( gets[i] ) )
         {
            ITEM value = ITEM_NIL_INIT;

            guiEditCurrent( gets[i], guiMaskOf( gets[i] ), &value );
            ItemCopy( var, &value );
            ItemClear( &value );
         }
      }
   }

   /* LastKey() tells how ReadModal() ended: K_ESC, K_PGDN, K_PGUP or K_ENTER */
   inkeySetLast( IIF( result == 1, lastKey, 27 ) );
   --guiReading;
   guiReadWindow = outer;
   readGets = outerGets;
   readGetCount = outerCount;
   /* The window the user closed during Read() closes now */
   if( guiReading == 0 && guiReadClose != NULL )
   {
      if( IsWindow( guiReadClose ) )
         PostMessageW( guiReadClose, WM_CLOSE, 0, 0 );

      guiReadClose = NULL;
   }

   return result == 1;
}

/* Return the picture of an edit field */
void guiEditPicture( CALL_CTX *ctx, HWND edit )
{
   const GUI_MASK *mask = guiMaskOf( edit );

   retc( ctx, IIF( mask != NULL, mask->picture, "" ) );
}

/* Set the picture of an edit field; the value is shown again through it */
void guiEditSetPicture( CALL_CTX *ctx, HWND edit, const ITEM *picture )
{
   GUI_MASK *mask;
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( guiIsMultiline( edit ) || picture == NULL || !IS_STRING( picture ) )
   {
      guiRaise( ctx, "GUIEDIT:PICTURE" );
      return;
   }

   guiEditCurrent( edit, guiMaskOf( edit ), &value );
   mask = guiMaskEnsure( edit, IIF( guiMaskOf( edit ) != NULL, guiMaskOf( edit )->type, 'C' ) );
   xfree( mask->picture );
   mask->picture = xstrdup( ItemGetCPtr( picture ) );
   guiMaskParse( mask, mask->type );
   guiMaskStyle( edit, mask );
   callbackEnterDll();
   guiEditShow( edit, mask, &value );
   callbackLeaveDll();
   callbackRaisePending();
   ItemReturn( ctx, picture );
}

/* Return the value of an edit field in its type */
void guiEditValue( CALL_CTX *ctx, HWND edit )
{
   guiEditCurrent( edit, guiMaskOf( edit ), ctx->result );
}

/* Set the value of an edit field: a text, a number or a date */
void guiEditSetValue( CALL_CTX *ctx, HWND edit, const ITEM *value )
{
   GUI_MASK *mask = guiMaskOf( edit );
   char type = 'C';
   int valid;

   valid = value != NULL && ( IS_STRING( value ) || IS_NUMERIC( value ) || IS_DATE( value ) );
   valid = valid && ( IS_STRING( value ) || !guiIsMultiline( edit ) );
   if( !valid )
   {
      guiRaise( ctx, "GUIEDIT:VALUE" );
      return;
   }

   if( IS_STRING( value ) && mask == NULL )
   {
      guiSetText( ctx, edit, value );
      ItemReturn( ctx, value );
      return;
   }

   if( IS_NUMERIC( value ) )
      type = 'N';
   else if( IS_DATE( value ) )
      type = 'D';

   mask = guiMaskEnsure( edit, type );
   callbackEnterDll();
   guiEditShow( edit, mask, value );
   callbackLeaveDll();
   callbackRaisePending();
   ItemReturn( ctx, value );
}
