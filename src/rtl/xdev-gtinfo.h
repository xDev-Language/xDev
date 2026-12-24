/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-gtinfo.h
 *
 */

#ifndef XDEV_GTINFO_H
#define XDEV_GTINFO_H


/* Gt: functions of the window, the same for every driver */
xBool       GtDispImage( const char *file, int left, int top, int right, int bottom );
xBool       GtFileDialog( ITEM *options, ITEM *result );
const char *GtGetClipboard( void );
int         GtGetCloseMode( void );
double      GtGetContentScale( void );
int         GtGetCursorBlinkRate( void );
int         GtGetDesktopCols( void );
int         GtGetDesktopDepth( void );
int         GtGetDesktopHeight( void );
int         GtGetDesktopRows( void );
int         GtGetDesktopWidth( void );
double      GtGetDisplayScale( void );
const char *GtGetFontName( void );
int         GtGetFontSize( void );
int         GtGetFontWidth( void );
int         GtGetLogicalHeight( void );
int         GtGetLogicalWidth( void );
void        GtGetMouseXY( int *x, int *y );
int         GtGetOutputHeight( void );
int         GtGetOutputWidth( void );
int         GtGetPalette( int index );
double      GtGetPixelDensity( void );
const char *GtGetRendererName( void );
int         GtGetScreenDepth( void );
int         GtGetScreenHeight( void );
int         GtGetScreenWidth( void );
const char *GtGetSystemTheme( void );
const char *GtGetTitle( void );
const char *GtGetVersion( xBool full );
int         GtGetViewMaxHeight( void );
int         GtGetViewMaxWidth( void );
int         GtGetViewportHeight( void );
int         GtGetViewportWidth( void );
void       *GtGetWindowHandle( void );
int         GtGetWindowHeight( void );
double      GtGetWindowOpacity( void );
void        GtGetWindowPos( int *x, int *y );
int         GtGetWindowWidth( void );
xBool       GtIsAlertMsgBox( void );
xBool       GtIsAlt( void );
xBool       GtIsAltEnter( void );
xBool       GtIsAltScreen( void );
xBool       GtIsAlwaysOnTop( void );
xBool       GtIsBordered( void );
xBool       GtIsCapsLock( void );
xBool       GtIsCtrl( void );
xBool       GtIsFontBold( void );
xBool       GtIsFontClearBackground( void );
xBool       GtIsFontDrawBox( void );
xBool       GtIsFontFixMetric( void );
xBool       GtIsFontNoStretch( void );
xBool       GtIsFontSmooth( void );
xBool       GtIsFullScreen( void );
xBool       GtIsGraphic( void );
xBool       GtIsInsert( void );
xBool       GtIsMaximized( void );
xBool       GtIsMinimized( void );
xBool       GtIsMouse( void );
xBool       GtIsNumLock( void );
xBool       GtIsResizable( void );
xBool       GtIsResizeFont( void );
xBool       GtIsResizeStep( void );
xBool       GtIsScrollLock( void );
xBool       GtIsSelectCopy( void );
xBool       GtIsShift( void );
xBool       GtIsStdErrConsole( void );
xBool       GtIsStdOutConsole( void );
int         GtMsgBox( const char *title, const char *text, const char *buttons[] );
xBool       GtOpenUrl( const char *url );
xBool       GtPasteClipboard( void );
xBool       GtPlaySound( const char *file );
void        GtSetAlertMsgBox( xBool on );
void        GtSetAltEnter( xBool on );
void        GtSetAltScreen( xBool on );
void        GtSetAlwaysOnTop( xBool on );
void        GtSetBordered( xBool on );
void        GtSetCapsLock( xBool on );
void        GtSetClipboard( const char *text );
void        GtSetCloseMode( int mode );
void        GtSetCursorBlinkRate( int rate );
void        GtSetFont( const char *name, int height, int width );
void        GtSetFontBold( xBool on );
void        GtSetFontClearBackground( xBool on );
void        GtSetFontDrawBox( xBool on );
void        GtSetFontFixMetric( xBool on );
void        GtSetFontNoStretch( xBool on );
void        GtSetFontSmooth( xBool on );
void        GtSetFullScreen( xBool on );
void        GtSetIcon( const char *file );
void        GtSetIconResource( const char *name );
void        GtSetInsert( xBool on );
void        GtSetMaximized( xBool on );
void        GtSetMinimized( xBool on );
void        GtSetMouse( xBool on );
void        GtSetNumLock( xBool on );
void        GtSetPalette( int index, int rgb );
void        GtSetResizable( xBool on );
void        GtSetResizeFont( xBool on );
void        GtSetResizeStep( xBool on );
void        GtSetScreenSize( int width, int height );
void        GtSetScrollLock( xBool on );
void        GtSetSelectCopy( xBool on );
void        GtSetStdErrConsole( xBool on );
void        GtSetStdOutConsole( xBool on );
void        GtSetTitle( const char *title );
void        GtSetWindowOpacity( double opacity );
void        GtSetWindowPos( int x, int y );
xBool       GtSysMenuAdd( int key, const char *caption );

#endif /* XDEV_GTINFO_H */
