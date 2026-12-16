/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev WebGUI
 * File......: internal-webgui.c
 *
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "internal-webgui.h"

#include <objbase.h>
#include <shlwapi.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunknown-pragmas"
#pragma clang diagnostic ignored "-Wc23-extensions"
#include <WebView2.h>
#pragma clang diagnostic pop

#pragma comment( lib, "ole32" )
#pragma comment( lib, "shlwapi" )

/* Size of a new window at 96 DPI */
enum
{
   WEBGUI_WINDOW_WIDTH = 640,
   WEBGUI_WINDOW_HEIGHT = 480
};

/* The function of WebView2Loader.dll that starts the environment of the browser */
typedef HRESULT( STDAPICALLTYPE *WEBGUI_CREATE )( PCWSTR browser, PCWSTR data,
                                                  ICoreWebView2EnvironmentOptions *options,
                                                  ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *handler );

/* A handler given to WebView2: a COM object with its table of methods and the window it serves. It is freed when
   WebView2 and the library release it */
typedef struct
{
   const void *methods;
   LONG references;
   HWND window;
} WEBGUI_HANDLER;

/* The methods of a handler told that WebView2 made an object */
typedef struct
{
   HRESULT( STDMETHODCALLTYPE *QueryInterface )( WEBGUI_HANDLER *self, REFIID id, void **object );
   ULONG( STDMETHODCALLTYPE *AddRef )( WEBGUI_HANDLER *self );
   ULONG( STDMETHODCALLTYPE *Release )( WEBGUI_HANDLER *self );
   HRESULT( STDMETHODCALLTYPE *Invoke )( WEBGUI_HANDLER *self, HRESULT result, void *made );
} WEBGUI_MADE;

/* The methods of a handler of an event of the browser */
typedef struct
{
   HRESULT( STDMETHODCALLTYPE *QueryInterface )( WEBGUI_HANDLER *self, REFIID id, void **object );
   ULONG( STDMETHODCALLTYPE *AddRef )( WEBGUI_HANDLER *self );
   ULONG( STDMETHODCALLTYPE *Release )( WEBGUI_HANDLER *self );
   HRESULT( STDMETHODCALLTYPE *Invoke )( WEBGUI_HANDLER *self, ICoreWebView2 *sender, IUnknown *args );
} WEBGUI_EVENT;

/* Events of the browser the window follows */
typedef enum
{
   WEBGUI_TITLE,
   WEBGUI_CLOSE,
   WEBGUI_MESSAGE
} WEBGUI_LISTEN;

/* A window with its browser: the controller places the browser in the window, the browser shows the page of uri.
   object is the wgWindow and controls are its wgControl objects by number, all kept while the window lives.
   Messages for the page wait in queue until the runtime of the page is ready */
typedef struct
{
   ICoreWebView2Controller *controller;
   ICoreWebView2 *webview;
   EventRegistrationToken titleToken;
   EventRegistrationToken closeToken;
   EventRegistrationToken messageToken;
   wchar_t *uri;
   ITEM *object;
   ITEM **controls;
   size_t controlCount;
   wchar_t **queue;
   size_t queued;
   int ready;
} WEBGUI_VIEW;

/* Text being built, a JSON command for the page */
typedef struct
{
   char *data;
   size_t length;
   size_t capacity;
} WEBGUI_JSON;

/* Class description read by the compiler for typed code (LOCAL oWin AS wgWindow). */
#define WEBGUI_INTERFACE \
   "XDEVCLS 1\n" \
   "C WGWINDOW -\n" \
   "M DATA HANDLE 17 ANY -\n" \
   "M DATA ONMESSAGE 1 CODEBLOCK -\n" \
   "M METHOD NEW 1 ANY - TITLE WIDTH HEIGHT\n" \
   "M METHOD OPEN 1 ANY - FILE\n" \
   "M METHOD SEND 1 ANY - JSON\n" \
   "M METHOD RUN 1 ANY -\n" \
   "M METHOD CLOSE 1 ANY -\n" \
   "C WGCONTROL -\n" \
   "M DATA PARENT 17 ANY -\n" \
   "M DATA ID 17 ANY -\n" \
   "M DATA ONCLICK 1 CODEBLOCK -\n" \
   "M DATA ONCHANGE 1 CODEBLOCK -\n" \
   "M ACCESS TEXT 1 ANY -\n" \
   "M ASSIGN TEXT 1 ANY - VALUE\n" \
   "M ACCESS VALUE 1 ANY -\n" \
   "M ASSIGN VALUE 1 ANY - VALUE\n" \
   "M ACCESS ENABLED 1 ANY -\n" \
   "M ASSIGN ENABLED 1 ANY - VALUE\n" \
   "M ACCESS VISIBLE 1 ANY -\n" \
   "M ASSIGN VISIBLE 1 ANY - VALUE\n" \
   "M ACCESS X 1 ANY -\n" \
   "M ASSIGN X 1 ANY - VALUE\n" \
   "M ACCESS Y 1 ANY -\n" \
   "M ASSIGN Y 1 ANY - VALUE\n" \
   "M ACCESS WIDTH 1 ANY -\n" \
   "M ASSIGN WIDTH 1 ANY - VALUE\n" \
   "M ACCESS HEIGHT 1 ANY -\n" \
   "M ASSIGN HEIGHT 1 ANY - VALUE\n" \
   "M ACCESS GROW 1 ANY -\n" \
   "M ASSIGN GROW 1 ANY - VALUE\n" \
   "M METHOD SETFOCUS 1 ANY -\n" \
   "M METHOD DESTROY 1 ANY -\n" \
   "C WGLABEL WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT TEXT\n" \
   "C WGBUTTON WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT TEXT\n" \
   "C WGEDIT WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT VALUE LABEL\n" \
   "C WGCHECKBOX WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT TEXT VALUE\n" \
   "C WGCOMBOBOX WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT ITEMS LABEL VALUE\n" \
   "C WGBROWSE WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT\n" \
   "M METHOD ADDCOLUMN 1 ANY - HEADING BLOCK WIDTH PICTURE ALIGN\n" \
   "M METHOD SETARRAY 1 ANY - ROWS\n" \
   "M METHOD REFRESH 1 ANY -\n" \
   "C WGMENU WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT TITLE ACTION\n" \
   "M METHOD ADD 1 ANY - TEXT ACTION SHORTCUT\n" \
   "M METHOD ADDSEPARATOR 1 ANY -\n" \
   "C WGBOX WGCONTROL\n" \
   "C WGPANEL WGBOX\n" \
   "C WGCOLUMN WGBOX\n" \
   "M METHOD NEW 1 ANY - PARENT\n" \
   "C WGROW WGBOX\n" \
   "M METHOD NEW 1 ANY - PARENT\n" \
   "C WGSPLIT WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT POSITION\n" \
   "M METHOD PANEL 1 ANY - PART\n" \
   "C WGSIDEBAR WGCONTROL\n" \
   "M METHOD NEW 1 ANY - PARENT WIDTH\n" \
   "M METHOD ADD 1 ANY - TITLE PICTURE TOOLTIP\n" \
   "M METHOD PANEL 1 ANY - PAGE\n" \
   "M METHOD ADDACTION 1 ANY - PAGE PICTURE ACTION TOOLTIP\n" \
   "M METHOD ADDBUTTON 1 ANY - PICTURE ACTION TOOLTIP\n" \
   "C WGGET WGCONTROL\n" \
   "M DATA VALID 1 CODEBLOCK -\n" \
   "M DATA WHEN 1 CODEBLOCK -\n" \
   "M METHOD NEW 1 ANY - PARENT VALUE PICTURE LABEL\n"

/* The class description in its own section of the object file, where the compiler finds it */
static const char interfaceText[sizeof( WEBGUI_INTERFACE ) - 1]
   __attribute__( ( section( ".xdevcls" ), used, nonstring ) ) = WEBGUI_INTERFACE;

/* The runtime of the page, web/webgui.js, and its style sheet, web/webgui.css, put into every page */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc23-extensions"
static const char runtime[] = {
#embed "../web/webgui.js"
   , 0
};
static const char styleText[] = {
#embed "../web/webgui.css"
   , 0
};
#pragma clang diagnostic pop

/* The page of a window without Open() */
static const wchar_t blank[] = L"<!doctype html><html><head><meta charset=\"utf-8\"></head><body></body></html>";
static const wchar_t className[] = L"xDev.WebGUI.Window";

static ATOM class;
static int com;
static HMODULE loader;
static WEBGUI_CREATE createEnvironment;
/* The window of the running Run() and the first failure of its browser */
static HWND mainWindow;
static HRESULT lastError;
static const char *currentOperation;
/* The message dispatch() sends */
static const char *currentMessage;

/* ---------------------------------------------------------------------------------------------
   Arguments and errors
   --------------------------------------------------------------------------------------------- */

/* Raise the argument error of an operation */
void webguiRaise( CALL_CTX *ctx, const char *operation )
{
   errorRaiseNamed( ctx->result, 1102, operation );
}

/* Raise the error of a failed call of Windows or of WebView2 */
static void raiseCall( CALL_CTX *ctx, const char *operation, HRESULT error )
{
   ERROR_DEF definition = { 2, 20, ( int )error, 0, "WEBGUI", "Windows API call failed", operation };

   errorRaiseDefinition( ctx->result, &definition, NULL, NULL );
}

/* An argument as UTF-16 text. An error for a value that is not a string or holds a zero byte */
static wchar_t *wideText( CALL_CTX *ctx, const ITEM *item, const char *operation )
{
   void *handle = NULL;
   size_t length = 0;
   const char *text = IIF( item != NULL && IS_STRING( item ), itemGetStrUTF8( item, &handle, &length ), NULL );
   wchar_t *wide = NULL;

   if( text == NULL || memchr( text, '\0', length ) != NULL )
      webguiRaise( ctx, operation );
   else
      wide = ( wchar_t * )utf8ToUtf16Alloc( text, length, NULL );

   xstrfree( handle );

   return wide;
}

/* UTF-16 text of the browser as a string of xDev */
static void putText( ITEM *item, const wchar_t *text, size_t length )
{
   size_t size;
   char *utf8 = utf16ToUtf8Alloc( ( const uint16_t * )text, length, &size );

   ItemPutCLPtr( item, utf8, size );
}

/* The browser of a window of the library, NULL for another window or a closed one */
static WEBGUI_VIEW *viewOf( HWND window )
{
   if( window == NULL || !IsWindow( window ) || ( ATOM )GetClassLongPtrW( window, GCW_ATOM ) != class )
      return NULL;

   return ( WEBGUI_VIEW * )GetWindowLongPtrW( window, GWLP_USERDATA );
}

/* The window of self. An error when it is closed */
HWND webguiSelfHandle( CALL_CTX *ctx, const char *operation )
{
   const ITEM *handle = objDataSlot( ctx, 1 );
   HWND window = IIF( handle != NULL, ( HWND )ItemGetPtr( handle ), NULL );

   if( viewOf( window ) == NULL )
   {
      webguiRaise( ctx, operation );
      return NULL;
   }

   return window;
}

/* The window of a wgWindow object, read through its HANDLE message, or the window of a control through its
   parents. NULL for another value or a closed window */
static HWND objectWindow( CALL_CTX *ctx, const ITEM *object )
{
   ITEM handle __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   HWND window;

   if( object == NULL || !IS_OBJECT( object ) )
      return NULL;

   if( objIsKindOf( object, "WGCONTROL" ) )
   {
      if( !objSend( ctx, &handle, ( ITEM * )object, "PARENT", 0, NULL ) )
         return NULL;

      return objectWindow( ctx, &handle );
   }

   if( !objIsKindOf( object, "WGWINDOW" ) )
      return NULL;

   if( !objSend( ctx, &handle, ( ITEM * )object, "HANDLE", 0, NULL ) )
      return NULL;

   window = ( HWND )ItemGetPtr( &handle );

   return IIF( viewOf( window ) != NULL, window, NULL );
}

/* ---------------------------------------------------------------------------------------------
   Commands for the page
   --------------------------------------------------------------------------------------------- */

/* Add bytes to the command */
static void jsonAdd( WEBGUI_JSON *json, const char *part, size_t length )
{
   if( json->length + length + 1 > json->capacity )
   {
      json->capacity = ( json->length + length + 1 ) * 2;
      json->data = ( char * )xrealloc( json->data, json->capacity );
   }

   memcpy( json->data + json->length, part, length );
   json->length += length;
   json->data[json->length] = '\0';
}

/* Add text to the command */
static void jsonText( WEBGUI_JSON *json, const char *part )
{
   jsonAdd( json, part, strlen( part ) );
}

/* Add a string of JSON: quotes, backslashes and control characters are escaped */
static void jsonString( WEBGUI_JSON *json, const char *text, size_t length )
{
   char escape[8];
   size_t i;

   jsonText( json, "\"" );
   for( i = 0; i < length; ++i )
   {
      unsigned char byte = ( unsigned char )text[i];

      if( byte == '"' || byte == '\\' )
      {
         escape[0] = '\\';
         escape[1] = ( char )byte;
         jsonAdd( json, escape, 2 );
      }
      else if( byte < 0x20 )
      {
         snprintf( escape, sizeof( escape ), "\\u%04x", byte );
         jsonText( json, escape );
      }
      else
         jsonAdd( json, text + i, 1 );
   }

   jsonText( json, "\"" );
}

/* Add a value of xDev: a string, a number, a logical value, an array of them, NIL as null */
static void jsonValue( WEBGUI_JSON *json, const ITEM *value )
{
   void *handle = NULL;
   size_t length = 0, i;
   const char *text;
   char number[32];

   if( IS_STRING( value ) )
   {
      text = itemGetStrUTF8( value, &handle, &length );
      jsonString( json, text, length );
      xstrfree( handle );
   }
   else if( IS_INTEGER( value ) )
   {
      snprintf( number, sizeof( number ), "%lld", ( long long )ItemGetNInt( value ) );
      jsonText( json, number );
   }
   else if( IS_NUMERIC( value ) )
   {
      snprintf( number, sizeof( number ), "%.15g", ItemGetND( value ) );
      jsonText( json, number );
   }
   else if( IS_LOGICAL( value ) )
      jsonText( json, IIF( ItemGetL( value ), "true", "false" ) );
   else if( IS_ARRAY( value ) )
   {
      jsonText( json, "[" );
      for( i = 1; i <= ( size_t )ArrayLen( value ); ++i )
      {
         if( i > 1 )
            jsonText( json, "," );

         jsonValue( json, ArrayGetItemPtr( value, i ) );
      }

      jsonText( json, "]" );
   }
   else
      jsonText( json, "null" );
}

/* Start a command for control id: {"cmd":"<command>","id":<id> */
static void jsonCommand( WEBGUI_JSON *json, const char *command, int id )
{
   char number[16];

   jsonText( json, "{\"cmd\":\"" );
   jsonText( json, command );
   jsonText( json, "\",\"id\":" );
   snprintf( number, sizeof( number ), "%d", id );
   jsonText( json, number );
}

/* Add a property of the command. NIL leaves it out */
static void jsonField( WEBGUI_JSON *json, const char *name, const ITEM *value )
{
   if( value == NULL || IS_NIL( value ) )
      return;

   jsonText( json, ",\"" );
   jsonText( json, name );
   jsonText( json, "\":" );
   jsonValue( json, value );
}

/* The type of the value of a get for the page: C, N, D or L */
static const char *getType( const ITEM *value )
{
   if( IS_NUMERIC( value ) )
      return "N";

   if( IS_DATE( value ) )
      return "D";

   return IIF( IS_LOGICAL( value ), "L", "C" );
}

/* Add argument n of the running method as a property. A date goes as text YYYYMMDD, empty for an empty date */
static void jsonArgument( CALL_CTX *ctx, WEBGUI_JSON *json, const char *name, int n )
{
   char text[16] = "";
   int year, month, day;

   if( !ARG_ISDATE( ctx, n ) )
   {
      jsonField( json, name, paritem( ctx, n ) );
      return;
   }

   if( pardl( ctx, n ) != 0 )
   {
      dateDecode( pardl( ctx, n ), &year, &month, &day );
      snprintf( text, sizeof( text ), "%04d%02d%02d", year, month, day );
   }

   jsonText( json, ",\"" );
   jsonText( json, name );
   jsonText( json, "\":" );
   jsonString( json, text, strlen( text ) );
}

/* Post JSON text to the page, or keep it until the runtime of the page is ready. The text is taken */
static HRESULT post( WEBGUI_VIEW *view, wchar_t *json )
{
   HRESULT error = S_OK;

   if( !view->ready )
   {
      view->queue = ( wchar_t ** )xrealloc( view->queue, ( view->queued + 1 ) * sizeof( wchar_t * ) );
      view->queue[view->queued++] = json;
      return S_OK;
   }

   callbackEnterDll();
   error = view->webview->lpVtbl->PostWebMessageAsJson( view->webview, json );
   callbackLeaveDll();
   xfree( json );
   callbackRaisePending();

   return error;
}

/* Post a finished command to the page */
static void postCommand( WEBGUI_VIEW *view, WEBGUI_JSON *json )
{
   jsonText( json, "}" );
   post( view, ( wchar_t * )utf8ToUtf16Alloc( json->data, json->length, NULL ) );
   xfree( json->data );
}

/* The runtime of the page is ready: the waiting messages go to the page */
static void viewReady( WEBGUI_VIEW *view )
{
   size_t i;

   view->ready = 1;
   for( i = 0; i < view->queued; ++i )
   {
      view->webview->lpVtbl->PostWebMessageAsJson( view->webview, view->queue[i] );
      xfree( view->queue[i] );
   }

   xfree( view->queue );
   view->queue = NULL;
   view->queued = 0;
}

/* ---------------------------------------------------------------------------------------------
   Handlers of WebView2
   --------------------------------------------------------------------------------------------- */

/* A new handler with one reference, that of the caller */
static WEBGUI_HANDLER *handlerNew( const void *methods, HWND window )
{
   WEBGUI_HANDLER *handler = ( WEBGUI_HANDLER * )xgrab( sizeof( WEBGUI_HANDLER ) );

   handler->methods = methods;
   handler->references = 1;
   handler->window = window;

   return handler;
}

/* WebView2 asks only for the interface it was given */
static HRESULT STDMETHODCALLTYPE handlerQuery( WEBGUI_HANDLER *self, REFIID id, void **object )
{
   UNUSED( id );
   InterlockedIncrement( &self->references );
   *object = self;

   return S_OK;
}

/* Count one more reference */
static ULONG STDMETHODCALLTYPE handlerAddRef( WEBGUI_HANDLER *self )
{
   return ( ULONG )InterlockedIncrement( &self->references );
}

/* Count one reference less. The last one frees the handler */
static ULONG STDMETHODCALLTYPE handlerRelease( WEBGUI_HANDLER *self )
{
   LONG left = InterlockedDecrement( &self->references );

   if( left == 0 )
      xfree( self );

   return ( ULONG )left;
}

/* The first failure of the browser is kept for Run(). The window closes after the handler returns */
static HRESULT fail( HWND window, const char *operation, HRESULT error )
{
   if( currentOperation == NULL )
   {
      currentOperation = operation;
      lastError = error;
   }

   PostMessageW( window, WM_CLOSE, 0, 0 );

   return error;
}

/* The browser fills the client area of its window */
static void resize( HWND window, const WEBGUI_VIEW *view )
{
   RECT bounds;

   if( view->controller == NULL )
      return;

   GetClientRect( window, &bounds );
   view->controller->lpVtbl->put_Bounds( view->controller, bounds );
}

/* The browser shows the page of Open(), otherwise an empty page. Messages wait until the new page is ready */
static void navigate( WEBGUI_VIEW *view )
{
   if( view->webview == NULL )
      return;

   view->ready = 0;
   if( view->uri != NULL )
      view->webview->lpVtbl->Navigate( view->webview, view->uri );
   else
      view->webview->lpVtbl->NavigateToString( view->webview, blank );
}

/* The title of the page of Open() becomes the title of the window. For a page without a title the browser gives
   its address: the whole address of the built-in page, the name of the file of Open(). The window then keeps the
   title of New() */
static HRESULT STDMETHODCALLTYPE titleChanged( WEBGUI_HANDLER *self, ICoreWebView2 *sender, IUnknown *args )
{
   WEBGUI_VIEW *view = ( WEBGUI_VIEW * )GetWindowLongPtrW( self->window, GWLP_USERDATA );
   LPWSTR title;
   size_t length, uriLength;

   UNUSED( args );
   if( view->uri != NULL && SUCCEEDED( sender->lpVtbl->get_DocumentTitle( sender, &title ) ) )
   {
      length = wcslen( title );
      uriLength = wcslen( view->uri );

      /* A title that is the end of the address is not a title of the page */
      if( length > 0 && ( length > uriLength || wcscmp( view->uri + uriLength - length, title ) != 0 ) )
         SetWindowTextW( self->window, title );

      CoTaskMemFree( title );
   }

   return S_OK;
}

/* window.close() of the page closes the window */
static HRESULT STDMETHODCALLTYPE closeRequested( WEBGUI_HANDLER *self, ICoreWebView2 *sender, IUnknown *args )
{
   UNUSED( sender );
   UNUSED( args );
   PostMessageW( self->window, WM_CLOSE, 0, 0 );

   return S_OK;
}

/* Send currentMessage to the object in the first argument with the other arguments */
static void dispatch( CALL_CTX *ctx )
{
   objSend( ctx, ctx->result, ( ITEM * )ctx->args[0].value, currentMessage, ctx->argc - 1, ctx->args + 1 );
}

/* Send a message with up to two values to an object. An error in it ends Run() */
static void notify( ITEM *object, const char *message, int count, ITEM *values )
{
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[3] = { { object, 0 } };
   int i;

   for( i = 0; i < count; ++i )
      args[i + 1] = ( ARG ){ &values[i], 0 };

   currentMessage = message;
   if( !callbackInvoke( dispatch, &result, count + 1, args ) && mainWindow != NULL )
      PostQuitMessage( 1 );
}

/* An event of the runtime, <id>:<event>:<value>, goes to __WGEVENT of the control. "ready" sends the waiting
   messages */
static void runtimeEvent( WEBGUI_VIEW *view, const wchar_t *event )
{
   ITEM values[2] = { ITEM_NIL_INIT, ITEM_NIL_INIT };
   const wchar_t *name, *value;
   wchar_t *end;
   long id;

   if( wcscmp( event, L"ready" ) == 0 )
   {
      viewReady( view );
      return;
   }

   id = wcstol( event, &end, 10 );
   if( *end != L':' || id < 1 || ( size_t )id > view->controlCount || view->controls[id - 1] == NULL )
      return;

   name = end + 1;
   value = wcschr( name, L':' );
   if( value == NULL )
      return;

   putText( &values[0], name, ( size_t )( value - name ) );
   putText( &values[1], value + 1, wcslen( value + 1 ) );
   notify( view->controls[id - 1], "__WGEVENT", 2, values );
   ItemClear( &values[0] );
   ItemClear( &values[1] );
}

/* A message of the page: an event of the runtime, "wg:...", goes to its control, any other message goes as JSON
   text to OnMessage of the window */
static HRESULT STDMETHODCALLTYPE messageReceived( WEBGUI_HANDLER *self, ICoreWebView2 *sender, IUnknown *args )
{
   ICoreWebView2WebMessageReceivedEventArgs *message = ( ICoreWebView2WebMessageReceivedEventArgs * )args;
   WEBGUI_VIEW *view = ( WEBGUI_VIEW * )GetWindowLongPtrW( self->window, GWLP_USERDATA );
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   LPWSTR received;

   UNUSED( sender );
   if( SUCCEEDED( message->lpVtbl->TryGetWebMessageAsString( message, &received ) ) )
   {
      if( wcsncmp( received, L"wg:", 3 ) == 0 )
      {
         runtimeEvent( view, received + 3 );
         CoTaskMemFree( received );
         return S_OK;
      }

      CoTaskMemFree( received );
   }

   if( FAILED( message->lpVtbl->get_WebMessageAsJson( message, &received ) ) )
      return S_OK;

   putText( &text, received, wcslen( received ) );
   CoTaskMemFree( received );
   notify( view->object, "__WGMESSAGE", 1, &text );

   return S_OK;
}

static const WEBGUI_EVENT titleMethods = { handlerQuery, handlerAddRef, handlerRelease, titleChanged };
static const WEBGUI_EVENT closeMethods = { handlerQuery, handlerAddRef, handlerRelease, closeRequested };
static const WEBGUI_EVENT messageMethods = { handlerQuery, handlerAddRef, handlerRelease,
                                                 messageReceived };

/* Give an event of the browser to a new handler. The browser keeps the handler until the event is removed */
static HRESULT listenEvent( HWND window, WEBGUI_LISTEN event, EventRegistrationToken *token )
{
   WEBGUI_VIEW *view = ( WEBGUI_VIEW * )GetWindowLongPtrW( window, GWLP_USERDATA );
   ICoreWebView2 *webview = view->webview;
   WEBGUI_HANDLER *handler;
   HRESULT error;

   switch( event )
   {
   case WEBGUI_TITLE:
      handler = handlerNew( &titleMethods, window );
      error = webview->lpVtbl->add_DocumentTitleChanged( webview, ( void * )handler, token );
      break;

   case WEBGUI_CLOSE:
      handler = handlerNew( &closeMethods, window );
      error = webview->lpVtbl->add_WindowCloseRequested( webview, ( void * )handler, token );
      break;

   default:
      handler = handlerNew( &messageMethods, window );
      error = webview->lpVtbl->add_WebMessageReceived( webview, ( void * )handler, token );
      break;
   }

   handlerRelease( handler );

   return error;
}

/* Put the runtime of the library into every page of the browser: the function of webgui.js called with the text of
   webgui.css */
static HRESULT addRuntime( ICoreWebView2 *webview )
{
   WEBGUI_JSON json = { NULL, 0, 0 };
   wchar_t *script;
   HRESULT error;

   jsonAdd( &json, runtime, sizeof( runtime ) - 1 );
   jsonText( &json, "( " );
   jsonString( &json, styleText, sizeof( styleText ) - 1 );
   jsonText( &json, " );\n" );

   script = ( wchar_t * )utf8ToUtf16Alloc( json.data, json.length, NULL );
   error = webview->lpVtbl->AddScriptToExecuteOnDocumentCreated( webview, script, NULL );

   xfree( script );
   xfree( json.data );

   return error;
}

/* The browser is ready: it fills the window, follows the title, the closing and the messages of the page, gets the
   runtime and shows the page. A window closed in the meantime closes the browser */
static HRESULT STDMETHODCALLTYPE controllerReady( WEBGUI_HANDLER *self, HRESULT result, void *made )
{
   ICoreWebView2Controller *controller = ( ICoreWebView2Controller * )made;
   WEBGUI_VIEW *view = viewOf( self->window );
   HRESULT error;

   if( FAILED( result ) )
      return fail( self->window, "CreateCoreWebView2Controller", result );

   if( view == NULL )
   {
      controller->lpVtbl->Close( controller );
      return S_OK;
   }

   controller->lpVtbl->AddRef( controller );
   view->controller = controller;
   error = controller->lpVtbl->get_CoreWebView2( controller, &view->webview );
   if( SUCCEEDED( error ) )
      error = listenEvent( self->window, WEBGUI_TITLE, &view->titleToken );

   if( SUCCEEDED( error ) )
      error = listenEvent( self->window, WEBGUI_CLOSE, &view->closeToken );

   if( SUCCEEDED( error ) )
      error = listenEvent( self->window, WEBGUI_MESSAGE, &view->messageToken );

   if( SUCCEEDED( error ) )
      error = addRuntime( view->webview );

   if( FAILED( error ) )
      return fail( self->window, "ICoreWebView2", error );

   resize( self->window, view );
   navigate( view );

   return S_OK;
}

static const WEBGUI_MADE controllerMethods = { handlerQuery, handlerAddRef, handlerRelease,
                                                   controllerReady };

/* The environment of the browser is ready: it makes the browser of the window */
static HRESULT STDMETHODCALLTYPE environmentReady( WEBGUI_HANDLER *self, HRESULT result, void *made )
{
   ICoreWebView2Environment *environment = ( ICoreWebView2Environment * )made;
   WEBGUI_HANDLER *handler;
   HRESULT error;

   if( FAILED( result ) )
      return fail( self->window, "CreateCoreWebView2Environment", result );

   if( viewOf( self->window ) == NULL )
      return S_OK;

   handler = handlerNew( &controllerMethods, self->window );
   error = environment->lpVtbl->CreateCoreWebView2Controller( environment, self->window, ( void * )handler );
   handlerRelease( handler );
   if( FAILED( error ) )
      return fail( self->window, "CreateCoreWebView2Controller", error );

   return S_OK;
}

static const WEBGUI_MADE environmentMethods = { handlerQuery, handlerAddRef, handlerRelease,
                                                    environmentReady };

/* ---------------------------------------------------------------------------------------------
   Windows
   --------------------------------------------------------------------------------------------- */

/* Release the browser of a closed window: its events, the browser and its controller */
static void viewRelease( WEBGUI_VIEW *view )
{
   if( view->webview != NULL )
   {
      view->webview->lpVtbl->remove_DocumentTitleChanged( view->webview, view->titleToken );
      view->webview->lpVtbl->remove_WindowCloseRequested( view->webview, view->closeToken );
      view->webview->lpVtbl->remove_WebMessageReceived( view->webview, view->messageToken );
      view->webview->lpVtbl->Release( view->webview );
      view->webview = NULL;
   }

   if( view->controller != NULL )
   {
      view->controller->lpVtbl->Close( view->controller );
      view->controller->lpVtbl->Release( view->controller );
      view->controller = NULL;
   }
}

/* Free the view of a closed window: the waiting messages, the controls and the window object */
static void viewFree( WEBGUI_VIEW *view )
{
   size_t i;

   for( i = 0; i < view->queued; ++i )
      xfree( view->queue[i] );

   for( i = 0; i < view->controlCount; ++i )
   {
      if( view->controls[i] != NULL )
         ItemRelease( view->controls[i] );
   }

   xfree( view->queue );
   xfree( view->controls );
   ItemRelease( view->object );
   xfree( view->uri );
   xfree( view );
}

/* The window procedure: the browser follows the size of the window and is released with it */
static LRESULT CALLBACK windowProc( HWND window, UINT message, WPARAM wParam, LPARAM lParam )
{
   WEBGUI_VIEW *view = ( WEBGUI_VIEW * )GetWindowLongPtrW( window, GWLP_USERDATA );

   switch( message )
   {
   case WM_NCCREATE:
      SetWindowLongPtrW( window, GWLP_USERDATA, ( LONG_PTR )( ( const CREATESTRUCTW * )lParam )->lpCreateParams );
      break;

   case WM_SIZE:
      resize( window, view );
      return 0;

   case WM_DPICHANGED:
   {
      const RECT *frame = ( const RECT * )lParam;
      int width = frame->right - frame->left;
      int height = frame->bottom - frame->top;

      SetWindowPos( window, NULL, frame->left, frame->top, width, height, SWP_NOZORDER | SWP_NOACTIVATE );
      return 0;
   }

   case WM_DESTROY:
      viewRelease( view );
      if( window == mainWindow )
         PostQuitMessage( 0 );
      return 0;

   case WM_NCDESTROY:
      SetWindowLongPtrW( window, GWLP_USERDATA, 0 );
      viewFree( view );
      break;
   }

   return DefWindowProcW( window, message, wParam, lParam );
}

/* Register the window class once. WebView2 needs COM of one thread and the windows follow the DPI of their screen */
static int registerClass( CALL_CTX *ctx )
{
   WNDCLASSEXW windowClass;
   HRESULT error;

   if( class != 0 )
      return 1;

   if( !com )
   {
      error = CoInitializeEx( NULL, COINIT_APARTMENTTHREADED );
      if( FAILED( error ) )
      {
         raiseCall( ctx, "CoInitializeEx", error );
         return 0;
      }

      com = 1;
   }

   SetProcessDpiAwarenessContext( DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 );
   memset( &windowClass, 0, sizeof( windowClass ) );
   windowClass.cbSize = sizeof( windowClass );
   windowClass.lpfnWndProc = windowProc;
   windowClass.hInstance = GetModuleHandleW( NULL );
   windowClass.hIcon = LoadIconW( windowClass.hInstance, MAKEINTRESOURCEW( 1 ) );
   windowClass.hCursor = LoadCursorW( NULL, IDC_ARROW );
   windowClass.hbrBackground = ( HBRUSH )( COLOR_WINDOW + 1 );
   windowClass.lpszClassName = className;
   if( windowClass.hIcon == NULL )
      windowClass.hIcon = LoadIconW( NULL, IDI_APPLICATION );

   class = RegisterClassExW( &windowClass );
   if( class == 0 )
   {
      raiseCall( ctx, "RegisterClassExW", HRESULT_FROM_WIN32( GetLastError() ) );
      return 0;
   }

   return 1;
}

/* wgWindow():New( [cTitle], [nWidth], [nHeight] ): a hidden window with a client area of nWidth x nHeight at
   96 DPI. Run() shows it */
void webguiWindowNew( CALL_CTX *ctx )
{
   static const DWORD style = WS_OVERLAPPEDWINDOW;
   ITEM *slot = objDataSlot( ctx, 1 );
   HINSTANCE instance = GetModuleHandleW( NULL );
   UINT dpi = GetDpiForSystem();
   int width = MulDiv( parnidef( ctx, 2, WEBGUI_WINDOW_WIDTH ), ( int )dpi, USER_DEFAULT_SCREEN_DPI );
   int height = MulDiv( parnidef( ctx, 3, WEBGUI_WINDOW_HEIGHT ), ( int )dpi, USER_DEFAULT_SCREEN_DPI );
   const int place = CW_USEDEFAULT;
   wchar_t *title = NULL;
   WEBGUI_VIEW *view;
   HWND window;
   RECT frame;
   DWORD error;
   int cx, cy;

   if( !ARG_ISNIL( ctx, 1 ) )
   {
      title = wideText( ctx, paritem( ctx, 1 ), "WGWINDOW:NEW" );
      if( title == NULL )
         return;
   }

   if( !registerClass( ctx ) )
   {
      xfree( title );
      return;
   }

   frame = ( RECT ){ 0, 0, width, height };
   AdjustWindowRectExForDpi( &frame, style, FALSE, 0, dpi );
   cx = frame.right - frame.left;
   cy = frame.bottom - frame.top;
   view = ( WEBGUI_VIEW * )xgrab( sizeof( WEBGUI_VIEW ) );
   memset( view, 0, sizeof( *view ) );
   callbackEnterDll();
   window = CreateWindowExW( 0, className, IIF( title != NULL, title, L"" ), style, place, place, cx, cy, NULL, NULL,
                             instance, view );
   error = GetLastError();
   callbackLeaveDll();
   xfree( title );
   callbackRaisePending();
   if( window == NULL )
   {
      xfree( view );
      raiseCall( ctx, "CreateWindowExW", HRESULT_FROM_WIN32( error ) );
      return;
   }

   view->object = ItemNew( ctx->self );
   ItemPutPtr( slot, window );
   ItemCopy( ctx->result, ctx->self );
}

/* The full path of an HTML file. A relative path counts from the folder of the program. NULL when there is no such
   file */
static wchar_t *pagePath( const wchar_t *name )
{
   wchar_t *program = ( wchar_t * )xgrabArray( 32768, sizeof( wchar_t ) );
   wchar_t *joined = NULL, *full = NULL, *slash;
   DWORD length, attributes;

   if( PathIsRelativeW( name ) && GetModuleFileNameW( NULL, program, 32768 ) < 32768 )
   {
      slash = wcsrchr( program, L'\\' );
      if( slash != NULL )
         slash[1] = L'\0';

      joined = ( wchar_t * )xgrabArray( wcslen( program ) + wcslen( name ) + 1, sizeof( wchar_t ) );
      wcscpy( joined, program );
      wcscat( joined, name );
      name = joined;
   }

   length = GetFullPathNameW( name, 0, NULL, NULL );
   if( length > 0 )
   {
      full = ( wchar_t * )xgrabArray( length, sizeof( wchar_t ) );
      GetFullPathNameW( name, length, full, NULL );
      attributes = GetFileAttributesW( full );
      if( attributes == INVALID_FILE_ATTRIBUTES || ( attributes & FILE_ATTRIBUTE_DIRECTORY ) )
      {
         xfree( full );
         full = NULL;
      }
   }

   xfree( joined );
   xfree( program );

   return full;
}

/* Set the page of the window, an HTML file. The browser shows it at once when it is ready. 0 when there is no such
   file */
int webguiWindowOpen( CALL_CTX *ctx, HWND window, const ITEM *file )
{
   WEBGUI_VIEW *view = viewOf( window );
   wchar_t *name = wideText( ctx, file, "WGWINDOW:OPEN" );
   wchar_t *path = IIF( name != NULL, pagePath( name ), NULL );
   wchar_t *uri;
   DWORD length;

   xfree( name );
   if( path == NULL )
      return 0;

   /* An escaped character takes three characters in the URI */
   length = ( DWORD )wcslen( path ) * 3 + 16;
   uri = ( wchar_t * )xgrabArray( length, sizeof( wchar_t ) );
   if( FAILED( UrlCreateFromPathW( path, uri, &length, 0 ) ) )
   {
      xfree( path );
      xfree( uri );
      return 0;
   }

   xfree( path );
   xfree( view->uri );
   view->uri = uri;
   callbackEnterDll();
   navigate( view );
   callbackLeaveDll();
   callbackRaisePending();

   return 1;
}

/* Send JSON text to the page, which gets it as the data of a "message" event of window.chrome.webview. The text
   waits until the page is ready. An error for text that is not JSON */
void webguiWindowSend( CALL_CTX *ctx, HWND window, const ITEM *json )
{
   wchar_t *text = wideText( ctx, json, "WGWINDOW:SEND" );
   HRESULT error;

   if( text == NULL )
      return;

   error = post( viewOf( window ), text );
   if( FAILED( error ) )
      raiseCall( ctx, "PostWebMessageAsJson", error );
}

/* Load WebView2Loader.dll once */
static int loadBrowser( CALL_CTX *ctx )
{
   FARPROC address;

   if( createEnvironment != NULL )
      return 1;

   loader = LoadLibraryW( L"WebView2Loader.dll" );
   if( loader == NULL )
   {
      raiseCall( ctx, "WebView2Loader.dll", HRESULT_FROM_WIN32( GetLastError() ) );
      return 0;
   }

   address = GetProcAddress( loader, "CreateCoreWebView2EnvironmentWithOptions" );
   createEnvironment = ( WEBGUI_CREATE )( uintptr_t )address;
   if( createEnvironment == NULL )
   {
      raiseCall( ctx, "CreateCoreWebView2EnvironmentWithOptions", HRESULT_FROM_WIN32( GetLastError() ) );
      return 0;
   }

   return 1;
}

/* The folder of the data of the browser, %LOCALAPPDATA%\xDev\WebView2. NULL for the folder next to the program */
static wchar_t *dataFolder( void )
{
   static const wchar_t tail[] = L"\\xDev\\WebView2";
   DWORD length = GetEnvironmentVariableW( L"LOCALAPPDATA", NULL, 0 );
   wchar_t *folder;

   if( length == 0 )
      return NULL;

   folder = ( wchar_t * )xgrabArray( length + sizeof( tail ) / sizeof( tail[0] ), sizeof( wchar_t ) );
   GetEnvironmentVariableW( L"LOCALAPPDATA", folder, length );
   wcscat( folder, tail );

   return folder;
}

/* Show the window, start its browser and run messages until the window closes. An error when the browser cannot
   start */
void webguiWindowRun( CALL_CTX *ctx, HWND window )
{
   HWND previous = mainWindow;
   WEBGUI_HANDLER *handler;
   wchar_t *folder;
   HRESULT error;
   MSG message;
   int status = 1;

   if( !loadBrowser( ctx ) )
      return;

   currentOperation = NULL;
   lastError = S_OK;
   folder = dataFolder();
   handler = handlerNew( &environmentMethods, window );
   callbackEnterDll();
   ShowWindow( window, SW_SHOW );
   UpdateWindow( window );
   error = createEnvironment( NULL, folder, NULL, ( void * )handler );
   handlerRelease( handler );
   xfree( folder );
   if( FAILED( error ) )
      DestroyWindow( window );
   else
   {
      /* The window may also close while Run() of a second window runs inside this one, then no WM_QUIT comes here */
      mainWindow = window;
      while( viewOf( window ) != NULL && ( status = ( int )GetMessageW( &message, NULL, 0, 0 ) ) > 0 )
      {
         TranslateMessage( &message );
         DispatchMessageW( &message );
      }

      /* The loop ended with its window: a WM_QUIT still waiting would end the next Run() at once */
      if( status > 0 )
         PeekMessageW( &message, NULL, WM_QUIT, WM_QUIT, PM_REMOVE );

      mainWindow = previous;
   }

   callbackLeaveDll();
   callbackRaisePending();

   if( FAILED( error ) )
      raiseCall( ctx, "CreateCoreWebView2EnvironmentWithOptions", error );
   else if( status == -1 )
      raiseCall( ctx, "GetMessageW", HRESULT_FROM_WIN32( GetLastError() ) );
   else if( currentOperation != NULL )
      raiseCall( ctx, currentOperation, lastError );
}

/* Close the window with its browser. A running window closes after the current event, which may come from the
   browser itself */
void webguiWindowClose( HWND window )
{
   callbackEnterDll();
   if( window == mainWindow )
      PostMessageW( window, WM_CLOSE, 0, 0 );
   else
      DestroyWindow( window );

   callbackLeaveDll();
   callbackRaisePending();
}

/* ---------------------------------------------------------------------------------------------
   Controls
   --------------------------------------------------------------------------------------------- */

/* Whether the first argument of New() of a control is its parent: a wgWindow or a box, a wgColumn, a wgRow,
   a part of a wgSplit or a panel of a wgSidebar */
int webguiParentValid( CALL_CTX *ctx )
{
   const ITEM *parent = paritem( ctx, 1 );
   int valid = parent != NULL && IS_OBJECT( parent );

   return valid && ( objIsKindOf( parent, "WGWINDOW" ) || objIsKindOf( parent, "WGBOX" ) );
}

/* Create a control through __WgCreate() of the wgControl class: the first argument of New() is its parent, a
   wgWindow or a box, then the text, the value and the items of the kind. The second argument of a sidebar is the
   width of its panel */
void webguiControlSend( CALL_CTX *ctx, const char *kind, const ITEM *text, const ITEM *value,
                        const ITEM *items )
{
   ITEM values[9];
   ARG args[9];
   int i;

   for( i = 0; i < 9; ++i )
      values[i] = ( ITEM )ITEM_NIL_INIT;

   ItemPutC( &values[0], kind );
   if( paritem( ctx, 1 ) != NULL )
      ItemCopy( &values[1], paritem( ctx, 1 ) );

   if( strcmp( kind, "sidebar" ) == 0 && paritem( ctx, 2 ) != NULL )
      ItemCopy( &values[4], paritem( ctx, 2 ) );

   if( text != NULL )
      ItemCopy( &values[6], text );

   if( value != NULL )
      ItemCopy( &values[7], value );

   if( items != NULL )
      ItemCopy( &values[8], items );

   for( i = 0; i < 9; ++i )
      args[i] = ( ARG ){ &values[i], 0 };

   objSend( ctx, ctx->result, ctx->self, "__WGCREATE", 9, args );
   for( i = 0; i < 9; ++i )
      ItemClear( &values[i] );
}

/* __WgCreate( cKind, oWindow, nX, nY, nWidth, nHeight, cText, xValue, aItems ): the control gets the next number
   of its window, which keeps it while the window lives, and the page draws it. The value of a menu is the block
   of its title, OnClick */
void webguiControlCreate( CALL_CTX *ctx )
{
   HWND window = objectWindow( ctx, paritem( ctx, 2 ) );
   WEBGUI_VIEW *view = viewOf( window );
   WEBGUI_JSON json = { NULL, 0, 0 };
   static const char *const places[] = { "x", "y", "width", "height" };
   ITEM parent __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int menu;
   int id, i;

   /* The method is visible to the program: the kind must be a string */
   if( window == NULL || !ARG_ISCHAR( ctx, 1 ) )
   {
      webguiRaise( ctx, "WGCONTROL:NEW" );
      return;
   }

   menu = strcmp( parc( ctx, 1 ), "menu" ) == 0;

   view->controls = ( ITEM ** )xrealloc( view->controls, ( view->controlCount + 1 ) * sizeof( ITEM * ) );
   view->controls[view->controlCount++] = ItemNew( ctx->self );
   id = ( int )view->controlCount;

   ItemCopy( objDataSlot( ctx, WEBGUI_PARENT ), paritem( ctx, 2 ) );
   ItemPutNI( objDataSlot( ctx, WEBGUI_ID ), id );
   ItemCopy( objDataSlot( ctx, WEBGUI_KIND ), paritem( ctx, 1 ) );
   ItemCopy( objDataSlot( ctx, WEBGUI_TEXT ), paritem( ctx, 7 ) );
   ItemCopy( objDataSlot( ctx, IIF( menu, WEBGUI_ONCLICK, WEBGUI_VALUE ) ), paritem( ctx, 8 ) );
   ItemPutL( objDataSlot( ctx, WEBGUI_ENABLED ), 1 );
   ItemPutL( objDataSlot( ctx, WEBGUI_VISIBLE ), 1 );
   ItemPutL( objDataSlot( ctx, WEBGUI_GROW ), 0 );
   ArrayNew( objDataSlot( ctx, WEBGUI_ACTIONS ), 0 );

   jsonCommand( &json, "create", id );
   jsonField( &json, "kind", paritem( ctx, 1 ) );
   if( objIsKindOf( paritem( ctx, 2 ), "WGCONTROL" ) )
   {
      objSend( ctx, &parent, ( ITEM * )paritem( ctx, 2 ), "ID", 0, NULL );
      jsonField( &json, "parent", &parent );
   }

   for( i = 0; i < 4; ++i )
      jsonField( &json, places[i], paritem( ctx, i + 3 ) );

   jsonField( &json, "text", paritem( ctx, 7 ) );
   if( !menu )
      jsonArgument( ctx, &json, "value", 8 );

   /* A get gets the type of its value, C, N, D or L, and its picture in place of the items */
   if( strcmp( parc( ctx, 1 ), "get" ) == 0 )
   {
      jsonText( &json, ",\"type\":\"" );
      jsonText( &json, getType( paritem( ctx, 8 ) ) );
      jsonText( &json, "\"" );
      jsonField( &json, "picture", paritem( ctx, 9 ) );
   }
   else
      jsonField( &json, "items", paritem( ctx, 9 ) );

   postCommand( view, &json );
   ItemCopy( ctx->result, ctx->self );
}

/* The view of the window of self, a control. An error for a destroyed control or a closed window */
static WEBGUI_VIEW *controlView( CALL_CTX *ctx, const char *operation )
{
   HWND window = objectWindow( ctx, objDataSlot( ctx, WEBGUI_PARENT ) );
   const ITEM *id = objDataSlot( ctx, WEBGUI_ID );

   if( window == NULL || id == NULL || ItemGetNInt( id ) < 1 )
   {
      webguiRaise( ctx, operation );
      return NULL;
   }

   return viewOf( window );
}

/* Keep the value of a property in its data and set it on the page. NIL goes as null, which takes the property
   away, e.g. a width */
void webguiControlSet( CALL_CTX *ctx, const char *property, int slot, const char *operation )
{
   WEBGUI_VIEW *view = controlView( ctx, operation );
   WEBGUI_JSON json = { NULL, 0, 0 };

   if( view == NULL )
      return;

   ItemCopy( objDataSlot( ctx, slot ), paritem( ctx, 1 ) );
   jsonCommand( &json, "set", ( int )ItemGetNInt( objDataSlot( ctx, WEBGUI_ID ) ) );
   if( ARG_ISNIL( ctx, 1 ) )
   {
      jsonText( &json, ",\"" );
      jsonText( &json, property );
      jsonText( &json, "\":null" );
   }
   else
      jsonArgument( ctx, &json, property, 1 );
   postCommand( view, &json );
   ItemReturn( ctx, paritem( ctx, 1 ) );
}

/* Give the focus to the control, or destroy it: the page removes it and its window lets it go */
void webguiControlCommand( CALL_CTX *ctx, int destroy )
{
   const char *operation = IIF( destroy, "WGCONTROL:DESTROY", "WGCONTROL:SETFOCUS" );
   WEBGUI_VIEW *view = controlView( ctx, operation );
   ITEM *slot = objDataSlot( ctx, WEBGUI_ID );
   WEBGUI_JSON json = { NULL, 0, 0 };
   int id;

   if( view == NULL )
      return;

   id = ( int )ItemGetNInt( slot );
   jsonCommand( &json, IIF( destroy, "destroy", "focus" ), id );
   postCommand( view, &json );
   ItemCopy( ctx->result, ctx->self );
   if( destroy )
   {
      ItemPutNI( slot, 0 );
      ItemRelease( view->controls[id - 1] );
      view->controls[id - 1] = NULL;
   }
}

/* The value of a get from the text of the page, by the type the value has: a date YYYYMMDD or empty, a number,
   T or F, text */
static void getValue( CALL_CTX *ctx, ITEM *value, const ITEM *text )
{
   const char *received = ItemGetCPtr( text );
   int year, month, day;
   long julian = 0;

   if( IS_DATE( value ) )
   {
      if( sscanf( received, "%4d%2d%2d", &year, &month, &day ) == 3 )
         julian = dateEncode( year, month, day );

      retdl( ctx, julian );
      ItemCopy( value, ctx->result );
   }
   else if( IS_NUMERIC( value ) && strchr( received, '.' ) != NULL )
      ItemPutND( value, atof( received ) );
   else if( IS_NUMERIC( value ) )
      ItemPutNInt( value, atoll( received ) );
   else if( IS_LOGICAL( value ) )
      ItemPutL( value, received[0] == 'T' );
   else
      ItemCopy( value, text );
}

/* Whether the block of a get read by message, VALID or WHEN, lets it go: no block or .T. The block receives the
   get and for VALID the new value */
static int getAllows( CALL_CTX *ctx, const char *message, ITEM *value )
{
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[2];

   if( !objSend( ctx, &block, ctx->self, message, 0, NULL ) || !IS_BLOCK( &block ) )
      return 1;

   args[0] = ( ARG ){ ctx->self, 0 };
   args[1] = ( ARG ){ value, 0 };
   evalBlock( ctx, &result, &block, IIF( value != NULL, 2, 1 ), args );

   return IS_LOGICAL( &result ) && ItemGetL( &result );
}

/* Tell the page that a get refused: "invalid" marks the text and gives the get the focus back, "skip" passes the
   focus on to the next field */
static void getRefuse( CALL_CTX *ctx, const char *command )
{
   WEBGUI_VIEW *view = controlView( ctx, "WGGET" );
   WEBGUI_JSON json = { NULL, 0, 0 };

   if( view == NULL )
      return;

   jsonCommand( &json, command, ( int )ItemGetNInt( objDataSlot( ctx, WEBGUI_ID ) ) );
   postCommand( view, &json );
}

/* __WgEvent( cEvent, cValue ): "change" keeps the value the user gave, as text, a logical value, a number or a date
   by the kind of the control, and runs OnChange. The new value of a get must pass its VALID first. "focus" of a
   get without WHEN passes the focus on. "click" runs OnClick. "item" runs the block of the item of a menu with the
   number cValue. The block receives the control */
void webguiControlEvent( CALL_CTX *ctx )
{
   const char *kind = ItemGetCPtr( objDataSlot( ctx, WEBGUI_KIND ) );
   ITEM *value = objDataSlot( ctx, WEBGUI_VALUE );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM fresh __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   /* The method is visible to the program: an event that is not a string is no event, a missing value is empty */
   const char *event = IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), "" );
   const char *received = IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), "" );
   int change = strcmp( event, "change" ) == 0;
   int get = strcmp( kind, "get" ) == 0;
   int numbered = strcmp( kind, "combo" ) == 0 || strcmp( kind, "browse" ) == 0 || strcmp( kind, "sidebar" ) == 0;

   numbered = numbered || strcmp( kind, "split" ) == 0;
   ARG args[1];

   if( get && strcmp( event, "focus" ) == 0 )
   {
      if( !getAllows( ctx, "WHEN", NULL ) )
         getRefuse( ctx, "skip" );

      return;
   }

   /* A change needs the new value */
   if( change && !ARG_ISCHAR( ctx, 2 ) )
      return;

   if( change && get )
   {
      ItemCopy( &fresh, value );
      getValue( ctx, &fresh, paritem( ctx, 2 ) );
      if( !getAllows( ctx, "VALID", &fresh ) )
      {
         getRefuse( ctx, "invalid" );
         return;
      }

      ItemCopy( value, &fresh );
   }
   else if( change && strcmp( kind, "check" ) == 0 )
      ItemPutL( value, received[0] == 'T' );
   else if( change && numbered )
      ItemPutNI( value, atoi( received ) );
   else if( change )
      ItemCopy( value, paritem( ctx, 2 ) );

   if( strcmp( event, "item" ) == 0 )
      ArrayGet( objDataSlot( ctx, WEBGUI_ACTIONS ), ( size_t )atoi( received ), &block );
   else
      ItemCopy( &block, objDataSlot( ctx, IIF( change, WEBGUI_ONCHANGE, WEBGUI_ONCLICK ) ) );

   if( !IS_BLOCK( &block ) )
      return;

   args[0] = ( ARG ){ ctx->self, 0 };
   evalBlock( ctx, &result, &block, 1, args );
}

/* Send a message of the wgControl class to self with the first count arguments of the running method */
void webguiForward( CALL_CTX *ctx, const char *message, int count )
{
   ITEM nil = ITEM_NIL_INIT;
   const ITEM *value;
   ARG args[5];
   int i;

   for( i = 0; i < count; ++i )
   {
      value = paritem( ctx, i + 1 );
      args[i] = ( ARG ){ ( ITEM * )IIF( value != NULL, value, &nil ), 0 };
   }

   objSend( ctx, ctx->result, ctx->self, message, count, args );
}

/* ---------------------------------------------------------------------------------------------
   Browses
   --------------------------------------------------------------------------------------------- */

/* __WgColumn( cHeading, bBlock, nWidth, cPicture, nAlign ): add the column { cHeading, bBlock, nWidth, cPicture,
   nAlign }. Returns its number */
void webguiBrowseColumn( CALL_CTX *ctx )
{
   ITEM *columns = objDataSlot( ctx, WEBGUI_COLUMNS );
   ITEM column __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int i;

   if( !IS_ARRAY( columns ) )
      ArrayNew( columns, 0 );

   ArrayNew( &column, 5 );
   for( i = 1; i <= 5; ++i )
      ItemCopy( ArrayGetItemPtr( &column, ( size_t )i ), paritem( ctx, i ) );

   ArrayAdd( columns, &column );
   retni( ctx, ( int )ArrayLen( columns ) );
}

/* __WgRows( aRows ): the rows of the browse, the array itself, so Refresh() shows its later changes. The first row
   becomes the current one */
void webguiBrowseRows( CALL_CTX *ctx )
{
   const ITEM *rows = paritem( ctx, 1 );

   ItemCopy( objDataSlot( ctx, WEBGUI_ROWS ), rows );
   ItemPutNI( objDataSlot( ctx, WEBGUI_VALUE ), IIF( ArrayLen( rows ) > 0, 1, 0 ) );
   webguiBrowseRefresh( ctx );
}

/* The text of a cell: the value through Transform() with the picture of the column, without the spaces around it */
static void cellText( ITEM *shown, const ITEM *value, const ITEM *column )
{
   const ITEM *picture = ArrayGetItemPtr( column, 4 );
   ITEM formatted __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int valid = IS_STRING( value ) || IS_NUMERIC( value ) || IS_DATE( value ) || IS_LOGICAL( value );
   const char *text;
   size_t length;

   if( !valid )
   {
      ItemPutC( shown, "" );
      return;
   }

   if( IS_STRING( picture ) )
      transform( &formatted, value, ItemGetCPtr( picture ), ItemGetCLen( picture ) );
   else
      transform( &formatted, value, "", 0 );

   text = ItemGetCPtr( &formatted );
   length = ItemGetCLen( &formatted );
   while( length > 0 && *text == ' ' )
   {
      ++text;
      --length;
   }

   while( length > 0 && text[length - 1] == ' ' )
      --length;

   ItemPutCL( shown, text, length );
}

/* __WgRefresh(): the columns and the texts of all cells go to the page. The block of a column receives the row and
   its number. A column without nAlign stands on the right when the first row holds a number there */
void webguiBrowseRefresh( CALL_CTX *ctx )
{
   WEBGUI_VIEW *view = controlView( ctx, "WGBROWSE:REFRESH" );
   const ITEM *columns = objDataSlot( ctx, WEBGUI_COLUMNS );
   const ITEM *rows = objDataSlot( ctx, WEBGUI_ROWS );
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM shown __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM number __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   /* Copies: the block of a column may change the columns and the rows while it runs */
   ITEM column __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM current __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   WEBGUI_JSON json = { NULL, 0, 0 };
   WEBGUI_JSON cells = { NULL, 0, 0 };
   size_t columnCount, rowCount, row, i;
   const ITEM *align;
   char *right;
   char text[16];
   ARG args[2];

   if( view == NULL )
      return;

   columnCount = IIF( IS_ARRAY( columns ), ( size_t )ArrayLen( columns ), 0 );
   rowCount = IIF( IS_ARRAY( rows ), ( size_t )ArrayLen( rows ), 0 );
   right = ( char * )xgrabz( columnCount + 1 );
   jsonText( &cells, "" );
   for( row = 1; row <= rowCount && row <= ( size_t )ArrayLen( rows ); ++row )
   {
      jsonText( &cells, IIF( row > 1, ",[", "[" ) );
      ItemPutNI( &number, ( int )row );
      ArrayGet( rows, row, &current );
      for( i = 1; i <= columnCount; ++i )
      {
         ArrayGet( columns, i, &column );
         ArrayGet( &column, 2, &block );
         ItemClear( &value );
         args[0] = ( ARG ){ &current, 0 };
         args[1] = ( ARG ){ &number, 0 };
         evalBlock( ctx, &value, &block, 2, args );
         if( row == 1 )
            right[i - 1] = ( char )IS_NUMERIC( &value );

         cellText( &shown, &value, &column );
         if( i > 1 )
            jsonText( &cells, "," );

         jsonValue( &cells, &shown );
      }

      jsonText( &cells, "]" );
   }

   /* A block may also have closed the window or destroyed the browse */
   view = controlView( ctx, "WGBROWSE:REFRESH" );
   if( view == NULL )
   {
      xfree( cells.data );
      xfree( right );
      return;
   }

   jsonCommand( &json, "set", ( int )ItemGetNInt( objDataSlot( ctx, WEBGUI_ID ) ) );
   jsonText( &json, ",\"columns\":[" );
   for( i = 1; i <= columnCount; ++i )
   {
      ArrayGet( columns, i, &column );
      align = ArrayGetItemPtr( &column, 5 );
      snprintf( text, sizeof( text ), "%d", IIF( IS_NUMERIC( align ), ( int )ItemGetNInt( align ), right[i - 1] ) );
      jsonText( &json, IIF( i > 1, ",{\"heading\":", "{\"heading\":" ) );
      jsonValue( &json, ArrayGetItemPtr( &column, 1 ) );
      jsonText( &json, ",\"width\":" );
      jsonValue( &json, ArrayGetItemPtr( &column, 3 ) );
      jsonText( &json, ",\"align\":" );
      jsonText( &json, text );
      jsonText( &json, "}" );
   }

   jsonText( &json, "],\"rows\":[" );
   jsonAdd( &json, cells.data, cells.length );
   jsonText( &json, "]" );
   jsonField( &json, "value", objDataSlot( ctx, WEBGUI_VALUE ) );
   postCommand( view, &json );
   xfree( cells.data );
   xfree( right );
   ItemCopy( ctx->result, ctx->self );
}

/* ---------------------------------------------------------------------------------------------
   Menus
   --------------------------------------------------------------------------------------------- */

/* __WgItem( cText, bAction, cShortcut ): add an item to the menu, a separator for NIL cText. The page shows
   cShortcut at its right and the key runs the item as a click */
void webguiMenuItem( CALL_CTX *ctx )
{
   WEBGUI_VIEW *view = controlView( ctx, "WGMENU:ADD" );
   WEBGUI_JSON json = { NULL, 0, 0 };

   if( view == NULL )
      return;

   ArrayAdd( objDataSlot( ctx, WEBGUI_ACTIONS ), paritem( ctx, 2 ) );
   jsonCommand( &json, "item", ( int )ItemGetNInt( objDataSlot( ctx, WEBGUI_ID ) ) );
   jsonField( &json, "text", paritem( ctx, 1 ) );
   jsonField( &json, "shortcut", paritem( ctx, 3 ) );
   postCommand( view, &json );
   ItemCopy( ctx->result, ctx->self );
}

/* ---------------------------------------------------------------------------------------------
   Sidebars
   --------------------------------------------------------------------------------------------- */

/* A picture as a data URI for the page: put into the program by xdev under its name or under the name of its file
   without the folder and the extension, otherwise read from the file. Its type by the extension: PNG, SVG, JPEG,
   GIF or BMP. NULL when there is no such picture */
static char *pictureUri( const ITEM *file )
{
   static const char *const types[][2] = { { ".svg", "image/svg+xml" }, { ".jpg", "image/jpeg" },
                                          { ".jpeg", "image/jpeg" }, { ".gif", "image/gif" }, { ".bmp", "image/bmp" } };
   const char *name = IIF( IS_STRING( file ), ItemGetCPtr( file ), "" );
   const char *start = name, *dot, *type = "image/png";
   const unsigned char *found;
   char *loaded = NULL, *encoded, *uri;
   size_t size = 0, length, i;
   int stemLength;
   char stem[260];

   for( dot = name; *dot != '\0'; ++dot )
   {
      if( *dot == '\\' || *dot == '/' )
         start = dot + 1;
   }

   dot = strrchr( start, '.' );
   for( i = 0; dot != NULL && i < sizeof( types ) / sizeof( types[0] ); ++i )
   {
      if( lstrcmpiA( dot, types[i][0] ) == 0 )
         type = types[i][1];
   }

   found = resourceFind( name, &size );
   if( found == NULL )
   {
      stemLength = ( int )IIF( dot != NULL, dot - start, ( ptrdiff_t )strlen( start ) );
      snprintf( stem, sizeof( stem ), "%.*s", stemLength, start );
      found = resourceFind( stem, &size );
   }

   if( found == NULL )
   {
      loaded = fileLoad( name, ( size_t )16 * 1024 * 1024, &size );
      if( loaded == NULL )
         return NULL;

      found = ( const unsigned char * )loaded;
   }

   encoded = base64Encode( ( const char * )found, size, &length );
   uri = ( char * )xgrab( strlen( type ) + length + 16 );
   sprintf( uri, "data:%s;base64,%s", type, encoded );
   xfree( encoded );
   xfree( loaded );

   return uri;
}

/* oSidebar:Add( cTitle, cPicture, [cToolTip] ): a page whose panel is a new wgPanel, a control of the window of the
   sidebar; the page draws the picture in the strip and the panel under the header with cTitle. Returns the number
   of the page, 0 with an error raised */
int webguiSidebarAdd( CALL_CTX *ctx, ITEM *panel )
{
   ITEM *pages = objDataSlot( ctx, 1 );
   const ITEM *tip = IIF( ARG_ISNIL( ctx, 3 ), paritem( ctx, 1 ), paritem( ctx, 3 ) );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   char *uri = pictureUri( paritem( ctx, 2 ) );
   ITEM values[9];
   ARG args[9];
   int i;

   if( uri == NULL )
   {
      webguiRaise( ctx, "WGSIDEBAR:ADD" );
      return 0;
   }

   for( i = 0; i < 9; ++i )
   {
      values[i] = ( ITEM )ITEM_NIL_INIT;
      args[i] = ( ARG ){ &values[i], 0 };
   }

   ItemPutC( &values[0], "panel" );
   objSend( ctx, &values[1], ctx->self, "PARENT", 0, NULL );
   ItemCopy( &values[6], paritem( ctx, 1 ) );
   objSend( ctx, &values[7], ctx->self, "ID", 0, NULL );
   ArrayNew( &values[8], 2 );
   ItemPutCLPtr( ArrayGetItemPtr( &values[8], 1 ), uri, strlen( uri ) );
   ItemCopy( ArrayGetItemPtr( &values[8], 2 ), tip );
   objSend( ctx, &result, panel, "__WGCREATE", 9, args );
   for( i = 0; i < 9; ++i )
      ItemClear( &values[i] );

   if( !IS_ARRAY( pages ) )
      ArrayNew( pages, 0 );

   ArrayAdd( pages, panel );

   return ( int )ArrayLen( pages );
}

/* Return the panel of page nPage */
void webguiSidebarPanel( CALL_CTX *ctx, int page )
{
   const ITEM *pages = objDataSlot( ctx, 1 );

   if( !IS_ARRAY( pages ) || page < 1 || page > ( int )ArrayLen( pages ) )
   {
      webguiRaise( ctx, "WGSIDEBAR:PANEL" );
      return;
   }

   ItemReturn( ctx, ArrayGetItemPtr( pages, ( size_t )page ) );
}

/* Send __WgAction( nPage, cPicture, bAction, cToolTip ) to self: an action of page nPage, from AddAction(), or a
   button at the bottom of the strip, page 0, from AddButton(). first is the argument with cPicture */
void webguiSidebarButton( CALL_CTX *ctx, int first )
{
   ITEM values[4] = { ITEM_NIL_INIT, ITEM_NIL_INIT, ITEM_NIL_INIT, ITEM_NIL_INIT };
   ARG args[4];
   int i;

   ItemPutNI( &values[0], IIF( first == 2, parni( ctx, 1 ), 0 ) );
   for( i = 1; i < 4; ++i )
   {
      if( paritem( ctx, first + i - 1 ) != NULL )
         ItemCopy( &values[i], paritem( ctx, first + i - 1 ) );
   }

   for( i = 0; i < 4; ++i )
      args[i] = ( ARG ){ &values[i], 0 };

   objSend( ctx, ctx->result, ctx->self, "__WGACTION", 4, args );
   for( i = 0; i < 4; ++i )
      ItemClear( &values[i] );
}

/* __WgAction( nPage, cPicture, bAction, cToolTip ): the block goes to the items of the control and the page draws
   the picture: in the header of page nPage, at the bottom of the strip for 0 */
void webguiSidebarAction( CALL_CTX *ctx )
{
   WEBGUI_VIEW *view = controlView( ctx, "WGSIDEBAR:ADDACTION" );
   ITEM *actions = objDataSlot( ctx, WEBGUI_ACTIONS );
   WEBGUI_JSON json = { NULL, 0, 0 };
   char *uri;
   char number[16];

   if( view == NULL )
      return;

   uri = pictureUri( paritem( ctx, 2 ) );
   if( uri == NULL )
   {
      webguiRaise( ctx, "WGSIDEBAR:ADDACTION" );
      return;
   }

   ArrayAdd( actions, paritem( ctx, 3 ) );
   snprintf( number, sizeof( number ), "%d", ( int )ArrayLen( actions ) );
   jsonCommand( &json, "action", ( int )ItemGetNInt( objDataSlot( ctx, WEBGUI_ID ) ) );
   jsonField( &json, "page", paritem( ctx, 1 ) );
   jsonText( &json, ",\"number\":" );
   jsonText( &json, number );
   jsonText( &json, ",\"picture\":" );
   jsonString( &json, uri, strlen( uri ) );
   jsonField( &json, "tip", paritem( ctx, 4 ) );
   postCommand( view, &json );
   xfree( uri );
   ItemCopy( ctx->result, ctx->self );
}

/* ---------------------------------------------------------------------------------------------
   Splits
   --------------------------------------------------------------------------------------------- */

/* wgSplit():New(): its two parts, new wgColumn objects, become controls of the split, the first at the left and
   the second at the right, and the split keeps them for Panel() */
void webguiSplitParts( CALL_CTX *ctx, ITEM *first, ITEM *second )
{
   ITEM *parts = objDataSlot( ctx, 1 );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM *children[2] = { first, second };
   ITEM values[9];
   ARG args[9];
   int i, part;

   for( part = 0; part < 2; ++part )
   {
      for( i = 0; i < 9; ++i )
      {
         values[i] = ( ITEM )ITEM_NIL_INIT;
         args[i] = ( ARG ){ &values[i], 0 };
      }

      ItemPutC( &values[0], "column" );
      ItemCopy( &values[1], ctx->self );
      objSend( ctx, &result, children[part], "__WGCREATE", 9, args );
      for( i = 0; i < 9; ++i )
         ItemClear( &values[i] );
   }

   ArrayNew( parts, 0 );
   ArrayAdd( parts, first );
   ArrayAdd( parts, second );
}

/* Return part nPart of a split, 1 at the left, 2 at the right */
void webguiSplitPanel( CALL_CTX *ctx, int part )
{
   const ITEM *parts = objDataSlot( ctx, 1 );

   if( !IS_ARRAY( parts ) || part < 1 || part > 2 )
   {
      webguiRaise( ctx, "WGSPLIT:PANEL" );
      return;
   }

   ItemReturn( ctx, ArrayGetItemPtr( parts, ( size_t )part ) );
}
