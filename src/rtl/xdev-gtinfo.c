/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-gtinfo.c
 *
 */

#include "terminal.h"

#include <string.h>

/* ---------------------------------------------------------------------------------------------
   gtInfo(): one setting set or read as a value of C
   --------------------------------------------------------------------------------------------- */

// gtInfo() of a setting whose previous value is not needed
static void infoSet( int type, ITEM *newValue, ITEM *newValue2 )
{
   ITEM result = ITEM_NIL_INIT;

   gtInfo( type, newValue, newValue2, &result );
   ItemClear( &result );
}

static void infoSetL( int type, xBool on )
{
   ITEM value = ITEM_NIL_INIT;

   ItemPutL( &value, on );
   infoSet( type, &value, NULL );
}

static void infoSetNI( int type, int number )
{
   ITEM value = ITEM_NIL_INIT;

   ItemPutNI( &value, number );
   infoSet( type, &value, NULL );
}

static void infoSetC( int type, const char *text )
{
   ITEM value = ITEM_NIL_INIT;

   ItemPutC( &value, text );
   infoSet( type, &value, NULL );
   ItemClear( &value );
}

static void infoSetND( int type, double number )
{
   ITEM value = ITEM_NIL_INIT;

   ItemPutND( &value, number );
   infoSet( type, &value, NULL );
}

// A setting given as the array { first, second }
static void infoSetPair( int type, int first, int second )
{
   ITEM value = ITEM_NIL_INIT;

   ArrayNew( &value, 2 );
   ArraySetNI( &value, 1, first );
   ArraySetNI( &value, 2, second );
   infoSet( type, &value, NULL );
   ItemClear( &value );
}

// The value of a setting read as a logical value
static xBool infoGetL( int type )
{
   ITEM  result = ITEM_NIL_INIT;
   xBool value;

   gtInfo( type, NULL, NULL, &result );
   value = IIF( ItemGetL( &result ), T, F );
   ItemClear( &result );

   return value;
}

static int infoGetNI( int type )
{
   ITEM result = ITEM_NIL_INIT;
   int  value;

   gtInfo( type, NULL, NULL, &result );
   value = ItemGetNI( &result );
   ItemClear( &result );

   return value;
}

static double infoGetND( int type )
{
   ITEM   result = ITEM_NIL_INIT;
   double value;

   gtInfo( type, NULL, NULL, &result );
   value = ItemGetND( &result );
   ItemClear( &result );

   return value;
}

// The value of a setting read as text; the text stays in *text until the next call with the same text
static const char *infoGetC( int type, ITEM *newValue, char **text )
{
   ITEM result = ITEM_NIL_INIT;

   gtInfo( type, newValue, NULL, &result );
   xfree( *text );
   *text = ( char * )xgrab( ItemGetCLen( &result ) + 1 );
   memcpy( *text, ItemGetCPtr( &result ), ItemGetCLen( &result ) );
   ( *text )[ ItemGetCLen( &result ) ] = '\0';
   ItemClear( &result );

   return *text;
}

// The value of a setting read from the array { first, second }
static void infoGetPair( int type, int *first, int *second )
{
   ITEM result = ITEM_NIL_INIT;

   gtInfo( type, NULL, NULL, &result );
   *first = ArrayGetNI( &result, 1 );
   *second = ArrayGetNI( &result, 2 );
   ItemClear( &result );
}

// One bit of a setting made of bits (GT_KBDSHIFTS, GT_FONTATTRIBUTE)
static xBool infoGetBit( int type, int bit )
{
   return IIF( infoGetNI( type ) & bit, T, F );
}

static void infoSetBit( int type, int bit, xBool on )
{
   int bits = infoGetNI( type );

   infoSetNI( type, IIF( on, bits | bit, bits & ~bit ) );
}

/* ---------------------------------------------------------------------------------------------
   Gt: functions of the window, the same for every driver
   --------------------------------------------------------------------------------------------- */

// An image file on the window in pixels: left and top NIL the whole screen, right and bottom NIL the size
// of the image; the file "" gives the text back
xBool GtDispImage( const char *file, int left, int top, int right, int bottom )
{
   ITEM  image = ITEM_NIL_INIT;
   ITEM  area = ITEM_NIL_INIT;
   ITEM  result = ITEM_NIL_INIT;
   xBool shown;

   ItemPutC( &image, IIF( file, file, "" ) );
   if( left != NIL && top != NIL )
   {
      ArrayNew( &area, IIF( right != NIL && bottom != NIL, 4, 2 ) );
      ArraySetNI( &area, 1, left );
      ArraySetNI( &area, 2, top );
      ArraySetNI( &area, 3, right );
      ArraySetNI( &area, 4, bottom );
   }

   gtInfo( GT_DISPIMAGE, &image, &area, &result );
   shown = IIF( ItemGetL( &result ), T, F );

   ItemClear( &result );
   ItemClear( &area );
   ItemClear( &image );

   return shown;
}

// The file dialog: options { cType "OPEN" | "SAVE" | "FOLDER", cTitle, cLocation, aFilters, lMany },
// result { lOk, aFiles, nFilter, cError }
xBool GtFileDialog( ITEM *options, ITEM *result )
{
   gtInfo( GT_FILEDIALOG, options, NULL, result );

   return IIF( ItemGetL( ArrayGetItemPtr( result, 1 ) ), T, F );
}

// The text of the clipboard
const char *GtGetClipboard( void )
{
   static char *text = NULL;

   return infoGetC( GT_CLIPBOARDDATA, NULL, &text );
}

// 0 the close button ends the program, 1 it gives K_CLOSE, 2 it is disabled
int GtGetCloseMode( void )
{
   return infoGetNI( GT_CLOSEMODE );
}

double GtGetContentScale( void )
{
   return infoGetND( GT_CONTENTSCALE );
}

// The blink rate of the cursor in milliseconds
int GtGetCursorBlinkRate( void )
{
   return infoGetNI( GT_CURSORBLINKRATE );
}

int GtGetDesktopCols( void )
{
   return infoGetNI( GT_DESKTOPCOLS );
}

int GtGetDesktopDepth( void )
{
   return infoGetNI( GT_DESKTOPDEPTH );
}

int GtGetDesktopHeight( void )
{
   return infoGetNI( GT_DESKTOPHEIGHT );
}

int GtGetDesktopRows( void )
{
   return infoGetNI( GT_DESKTOPROWS );
}

int GtGetDesktopWidth( void )
{
   return infoGetNI( GT_DESKTOPWIDTH );
}

double GtGetDisplayScale( void )
{
   return infoGetND( GT_DISPLAYSCALE );
}

const char *GtGetFontName( void )
{
   static char *text = NULL;

   return infoGetC( GT_FONTNAME, NULL, &text );
}

// The height of a cell in pixels
int GtGetFontSize( void )
{
   return infoGetNI( GT_FONTSIZE );
}

// The width of a cell in pixels
int GtGetFontWidth( void )
{
   return infoGetNI( GT_FONTWIDTH );
}

int GtGetLogicalHeight( void )
{
   return infoGetNI( GT_LOGICALHEIGHT );
}

int GtGetLogicalWidth( void )
{
   return infoGetNI( GT_LOGICALWIDTH );
}

// The position of the mouse on the window in pixels
void GtGetMouseXY( int *x, int *y )
{
   infoGetPair( GT_MOUSEPOS_XY, x, y );
}

int GtGetOutputHeight( void )
{
   return infoGetNI( GT_OUTPUTHEIGHT );
}

int GtGetOutputWidth( void )
{
   return infoGetNI( GT_OUTPUTWIDTH );
}

// One color of the palette as 0x00BBGGRR
int GtGetPalette( int index )
{
   ITEM color = ITEM_NIL_INIT;
   ITEM result = ITEM_NIL_INIT;
   int  rgb;

   ItemPutNI( &color, index );
   gtInfo( GT_PALETTE, &color, NULL, &result );
   rgb = ItemGetNI( &result );
   ItemClear( &result );

   return rgb;
}

double GtGetPixelDensity( void )
{
   return infoGetND( GT_PIXELDENSITY );
}

const char *GtGetRendererName( void )
{
   static char *text = NULL;

   return infoGetC( GT_RENDERERNAME, NULL, &text );
}

int GtGetScreenDepth( void )
{
   return infoGetNI( GT_SCREENDEPTH );
}

// The height of the screen in pixels
int GtGetScreenHeight( void )
{
   return infoGetNI( GT_SCREENHEIGHT );
}

// The width of the screen in pixels
int GtGetScreenWidth( void )
{
   return infoGetNI( GT_SCREENWIDTH );
}

// "LIGHT", "DARK" or "UNKNOWN"
const char *GtGetSystemTheme( void )
{
   static char *text = NULL;

   return infoGetC( GT_SYSTEMTHEME, NULL, &text );
}

const char *GtGetTitle( void )
{
   static char *text = NULL;

   return infoGetC( GT_WINTITLE, NULL, &text );
}

// The name of the driver, full the long name
const char *GtGetVersion( xBool full )
{
   static char *text = NULL;
   ITEM         type = ITEM_NIL_INIT;

   ItemPutNI( &type, full != 0 );

   return infoGetC( GT_VERSION, &type, &text );
}

// The rows of the largest screen
int GtGetViewMaxHeight( void )
{
   return infoGetNI( GT_VIEWMAXHEIGHT );
}

// The columns of the largest screen
int GtGetViewMaxWidth( void )
{
   return infoGetNI( GT_VIEWMAXWIDTH );
}

int GtGetViewportHeight( void )
{
   return infoGetNI( GT_VIEWPORTHEIGHT );
}

int GtGetViewportWidth( void )
{
   return infoGetNI( GT_VIEWPORTWIDTH );
}

// The handle of the window in the system, NULL without a window
void *GtGetWindowHandle( void )
{
   ITEM  result = ITEM_NIL_INIT;
   void *handle;

   gtInfo( GT_WINHANDLE, NULL, NULL, &result );
   handle = IIF( IS_NUMERIC( &result ), ( void * )( intptr_t )ItemGetNInt( &result ), ItemGetPtr( &result ) );
   ItemClear( &result );

   return handle;
}

int GtGetWindowHeight( void )
{
   return infoGetNI( GT_WINDOWHEIGHT );
}

double GtGetWindowOpacity( void )
{
   return infoGetND( GT_WINDOWOPACITY );
}

// The position of the window on the desktop in pixels
void GtGetWindowPos( int *x, int *y )
{
   infoGetPair( GT_SETPOS_XY, x, y );
}

int GtGetWindowWidth( void )
{
   return infoGetNI( GT_WINDOWWIDTH );
}

// Alert() shows the message box of the system in place of its text box; F with a driver without one
xBool GtIsAlertMsgBox( void )
{
   return infoGetL( GT_MSGBOX );
}

xBool GtIsAlt( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_ALT );
}

// Alt+Enter switches the full screen
xBool GtIsAltEnter( void )
{
   return infoGetL( GT_ALTENTER );
}

// The program draws on the alternate screen of the terminal; at the end the screen of the shell comes back
xBool GtIsAltScreen( void )
{
   return infoGetL( GT_ALTSCREEN );
}

xBool GtIsAlwaysOnTop( void )
{
   return infoGetL( GT_WINDOWALWAYSONTOP );
}

xBool GtIsBordered( void )
{
   return infoGetL( GT_WINDOWBORDERED );
}

xBool GtIsCapsLock( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_CAPSLOCK );
}

xBool GtIsCtrl( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_CTRL );
}

xBool GtIsFontBold( void )
{
   return IIF( infoGetNI( GT_FONTWEIGHT ) == GT_FONTW_BOLD, T, F );
}

// The background of a cell is cleared before its character
xBool GtIsFontClearBackground( void )
{
   return infoGetBit( GT_FONTATTRIBUTE, GT_FONTA_CLRBKG );
}

// The box characters are drawn, not taken from the font
xBool GtIsFontDrawBox( void )
{
   return infoGetBit( GT_FONTATTRIBUTE, GT_FONTA_DRAWBOX );
}

// Every character takes the width of a cell
xBool GtIsFontFixMetric( void )
{
   return infoGetBit( GT_FONTATTRIBUTE, GT_FONTA_FIXMETRIC );
}

// A character narrower than the cell is not stretched
xBool GtIsFontNoStretch( void )
{
   return infoGetBit( GT_FONTATTRIBUTE, GT_FONTA_NOSTRETCH );
}

// The edges of the font are smoothed
xBool GtIsFontSmooth( void )
{
   return IIF( infoGetNI( GT_FONTQUALITY ) == GT_FONTQ_HIGH, T, F );
}

xBool GtIsFullScreen( void )
{
   return infoGetL( GT_ISFULLSCREEN );
}

xBool GtIsGraphic( void )
{
   return infoGetL( GT_ISGRAPHIC );
}

xBool GtIsInsert( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_INSERT );
}

xBool GtIsMaximized( void )
{
   return infoGetL( GT_MAXIMIZED );
}

xBool GtIsMinimized( void )
{
   return infoGetL( GT_MINIMIZED );
}

// The window takes the mouse
xBool GtIsMouse( void )
{
   return infoGetL( GT_MOUSESTATUS );
}

xBool GtIsNumLock( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_NUMLOCK );
}

xBool GtIsResizable( void )
{
   return infoGetL( GT_RESIZABLE );
}

// A new size of the window changes the font, not the rows and columns
xBool GtIsResizeFont( void )
{
   return infoGetL( GT_RESIZEFONT );
}

// The size of the window changes by whole cells
xBool GtIsResizeStep( void )
{
   return infoGetL( GT_RESIZESTEP );
}

xBool GtIsScrollLock( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_SCROLOCK );
}

// Text selected with the mouse goes to the clipboard
xBool GtIsSelectCopy( void )
{
   return infoGetL( GT_SELECTCOPY );
}

xBool GtIsShift( void )
{
   return infoGetBit( GT_KBDSHIFTS, GT_KBD_SHIFT );
}

// The standard error output goes to the window
xBool GtIsStdErrConsole( void )
{
   return infoGetL( GT_STDERRCON );
}

// The standard output goes to the window
xBool GtIsStdOutConsole( void )
{
   return infoGetL( GT_STDOUTCON );
}

// A message box of the system; buttons end with NULL, without them the button OK; the result is the number
// of the chosen button or 0
int GtMsgBox( const char *title, const char *text, const char *buttons[] )
{
   ITEM message = ITEM_NIL_INIT;
   ITEM list = ITEM_NIL_INIT;
   ITEM value = ITEM_NIL_INIT;
   ITEM result = ITEM_NIL_INIT;
   int  choice;

   ArrayNew( &message, 2 );
   ItemPutC( ArrayGetItemPtr( &message, 1 ), IIF( title, title, "" ) );
   ItemPutC( ArrayGetItemPtr( &message, 2 ), IIF( text, text, "" ) );

   for( int i = 0; buttons && buttons[ i ]; ++i )
   {
      if( i == 0 )
         ArrayNew( &list, 0 );

      ItemPutC( &value, buttons[ i ] );
      ArrayAdd( &list, &value );
   }

   gtInfo( GT_MSGBOX, &message, IIF( IS_ARRAY( &list ), &list, NULL ), &result );
   choice = ItemGetNI( &result );

   ItemClear( &result );
   ItemClear( &value );
   ItemClear( &list );
   ItemClear( &message );

   return choice;
}

// Open an address in the program of the system
xBool GtOpenUrl( const char *url )
{
   ITEM  value = ITEM_NIL_INIT;
   ITEM  result = ITEM_NIL_INIT;
   xBool opened;

   ItemPutC( &value, IIF( url, url, "" ) );
   gtInfo( GT_OPENURL, &value, NULL, &result );
   opened = IIF( ItemGetL( &result ), T, F );
   ItemClear( &result );
   ItemClear( &value );

   return opened;
}

// Put the text of the clipboard into the keyboard buffer
xBool GtPasteClipboard( void )
{
   return infoGetL( GT_CLIPBOARDPASTE );
}

// Play a sound file in the background
xBool GtPlaySound( const char *file )
{
   ITEM  value = ITEM_NIL_INIT;
   ITEM  result = ITEM_NIL_INIT;
   xBool started;

   ItemPutC( &value, IIF( file, file, "" ) );
   gtInfo( GT_SOUND, &value, NULL, &result );
   started = IIF( ItemGetL( &result ), T, F );
   ItemClear( &result );
   ItemClear( &value );

   return started;
}

void GtSetAlertMsgBox( xBool on )
{
   infoSetL( GT_MSGBOX, on );
}

void GtSetAltEnter( xBool on )
{
   infoSetL( GT_ALTENTER, on );
}

void GtSetAltScreen( xBool on )
{
   infoSetL( GT_ALTSCREEN, on );
}

void GtSetAlwaysOnTop( xBool on )
{
   infoSetL( GT_WINDOWALWAYSONTOP, on );
}

void GtSetBordered( xBool on )
{
   infoSetL( GT_WINDOWBORDERED, on );
}

void GtSetCapsLock( xBool on )
{
   infoSetBit( GT_KBDSHIFTS, GT_KBD_CAPSLOCK, on );
}

void GtSetClipboard( const char *text )
{
   infoSetC( GT_CLIPBOARDDATA, IIF( text, text, "" ) );
}

// 0 the close button ends the program, 1 it gives K_CLOSE, 2 it is disabled
void GtSetCloseMode( int mode )
{
   infoSetNI( GT_CLOSEMODE, mode );
}

// The blink rate of the cursor in milliseconds
void GtSetCursorBlinkRate( int rate )
{
   infoSetNI( GT_CURSORBLINKRATE, rate );
}

// The font name and the size of a cell in pixels; 0 keeps a value
void GtSetFont( const char *name, int height, int width )
{
   if( name && *name )
      infoSetC( GT_FONTNAME, name );

   if( width > 0 )
      infoSetNI( GT_FONTWIDTH, width );

   if( height > 0 )
      infoSetNI( GT_FONTSIZE, height );
   else if( ( name && *name ) || width > 0 )
      infoSetNI( GT_FONTSIZE, infoGetNI( GT_FONTSIZE ) );
}

// The new weight takes effect with the font made again in its size
void GtSetFontBold( xBool on )
{
   infoSetNI( GT_FONTWEIGHT, IIF( on, GT_FONTW_BOLD, GT_FONTW_NORMAL ) );
   infoSetNI( GT_FONTSIZE, infoGetNI( GT_FONTSIZE ) );
}

void GtSetFontClearBackground( xBool on )
{
   infoSetBit( GT_FONTATTRIBUTE, GT_FONTA_CLRBKG, on );
}

void GtSetFontDrawBox( xBool on )
{
   infoSetBit( GT_FONTATTRIBUTE, GT_FONTA_DRAWBOX, on );
}

void GtSetFontFixMetric( xBool on )
{
   infoSetBit( GT_FONTATTRIBUTE, GT_FONTA_FIXMETRIC, on );
}

void GtSetFontNoStretch( xBool on )
{
   infoSetBit( GT_FONTATTRIBUTE, GT_FONTA_NOSTRETCH, on );
}

// The new quality takes effect with the font made again in its size
void GtSetFontSmooth( xBool on )
{
   infoSetNI( GT_FONTQUALITY, IIF( on, GT_FONTQ_HIGH, GT_FONTQ_DRAFT ) );
   infoSetNI( GT_FONTSIZE, infoGetNI( GT_FONTSIZE ) );
}

void GtSetFullScreen( xBool on )
{
   infoSetL( GT_ISFULLSCREEN, on );
}

void GtSetIcon( const char *file )
{
   if( file )
      infoSetC( GT_ICONFILE, file );
}

// The icon from the resources of the program
void GtSetIconResource( const char *name )
{
   if( name )
      infoSetC( GT_ICONRES, name );
}

void GtSetInsert( xBool on )
{
   infoSetBit( GT_KBDSHIFTS, GT_KBD_INSERT, on );
}

void GtSetMaximized( xBool on )
{
   infoSetL( GT_MAXIMIZED, on );
}

void GtSetMinimized( xBool on )
{
   infoSetL( GT_MINIMIZED, on );
}

void GtSetMouse( xBool on )
{
   infoSetL( GT_MOUSESTATUS, on );
}

void GtSetNumLock( xBool on )
{
   infoSetBit( GT_KBDSHIFTS, GT_KBD_NUMLOCK, on );
}

// One color of the palette, rgb as 0x00BBGGRR
void GtSetPalette( int index, int rgb )
{
   ITEM color = ITEM_NIL_INIT;
   ITEM value = ITEM_NIL_INIT;

   ItemPutNI( &color, index );
   ItemPutNI( &value, rgb );
   infoSet( GT_PALETTE, &color, &value );
}

void GtSetResizable( xBool on )
{
   infoSetL( GT_RESIZABLE, on );
}

void GtSetResizeFont( xBool on )
{
   infoSetL( GT_RESIZEFONT, on );
}

void GtSetResizeStep( xBool on )
{
   infoSetL( GT_RESIZESTEP, on );
}

// The size of the screen in pixels
void GtSetScreenSize( int width, int height )
{
   infoSetPair( GT_SCREENSIZE, width, height );
}

void GtSetScrollLock( xBool on )
{
   infoSetBit( GT_KBDSHIFTS, GT_KBD_SCROLOCK, on );
}

void GtSetSelectCopy( xBool on )
{
   infoSetL( GT_SELECTCOPY, on );
}

void GtSetStdErrConsole( xBool on )
{
   infoSetL( GT_STDERRCON, on );
}

void GtSetStdOutConsole( xBool on )
{
   infoSetL( GT_STDOUTCON, on );
}

void GtSetTitle( const char *title )
{
   infoSetC( GT_WINTITLE, IIF( title, title, "" ) );
}

void GtSetWindowOpacity( double opacity )
{
   infoSetND( GT_WINDOWOPACITY, opacity );
}

// The position of the window on the desktop in pixels
void GtSetWindowPos( int x, int y )
{
   infoSetPair( GT_SETPOS_XY, x, y );
}

// An item of the system menu which puts key into the keyboard buffer; caption NULL removes it
xBool GtSysMenuAdd( int key, const char *caption )
{
   ITEM  value = ITEM_NIL_INIT;
   ITEM  text = ITEM_NIL_INIT;
   ITEM  result = ITEM_NIL_INIT;
   xBool done;

   ItemPutNI( &value, key );
   if( caption )
      ItemPutC( &text, caption );

   gtInfo( GT_SYSMENUADD, &value, &text, &result );
   done = IIF( ItemGetL( &result ), T, F );

   ItemClear( &result );
   ItemClear( &text );

   return done;
}
