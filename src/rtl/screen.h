/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: screen.h
 *
 */

#ifndef SCREEN_H
#define SCREEN_H

#include "terminal.h"

/* A region of the screen for the mouse: MSaveState() */
typedef struct
{
   int top;
   int left;
   int bottom;
   int right;
} MouseRegion;

/* A saved state of the mouse: MSaveState() and MRestState() */
typedef struct
{
   int         row;     /* the position */
   int         col;
   xBool       visible; /* T: the pointer is shown */
   MouseRegion region;  /* the region of MSetBounds(), a NIL bottom or right is the edge of the
                           screen, so a region of the whole screen still follows its size */
} MouseSaveState;

/* The region of MSetClip(), in pixels and in rows and columns, the constants LLM_... are in llibg.ch */
typedef struct
{
   int x1;        /* the region in pixels */
   int y1;
   int x2;
   int y2;
   int top;       /* the region in rows and columns */
   int left;
   int bottom;
   int right;
   int coorType;  /* LLM_COOR_TEXT or LLM_COOR_GRAPH: how MSetClip() was given it */
} MouseClip;

/* The state of the mouse: MState() */
typedef struct
{
   int   x;            /* the position in pixels */
   int   y;
   int   row;          /* the position in rows and columns */
   int   col;
   int   left;         /* the left button: LLM_BUTTON_DOWN or LLM_BUTTON_UP */
   int   right;        /* the right button */
   xBool visible;      /* T: the pointer is shown */
   int   driver;       /* the version of the mouse driver: 0, there is none */
   int   shape;        /* the shape of the pointer: LLM_CURSOR_ARROW */
   int   clicksLeft;   /* the presses of the left button since the last MState() */
   int   clicksRight;  /* the presses of the right button since the last MState() */
} MouseState;

/* Screen */
int         Col( void );
void        ColorSelect( int index );
void        DevPos( int row, int col );
void        DispBegin( void );
void        DispBox( int top, int left, int bottom, int right, const char *frame, const char *color );
int         DispCount( void );
void        DispEnd( void );
void        DispOut( const char *text, const char *color );
xBool       IsColor( void );
xBool       IsColour( void );
int         MaxCol( void );
int         MaxRow( void );
void        NoSnow( xBool toggle );
void        RestScreen( int top, int left, int bottom, int right, const char *screen );
int         Row( void );
char       *SaveScreen( int top, int left, int bottom, int right );
xBool       SetBlink( int toggle );
const char *SetColor( const char *color );
int         SetCursorShape( int shape );
xBool       SetMode( int rows, int cols );
void        SetPos( int row, int col );

/* Keyboard and mouse */
const char *FkLabel( int key );
int         FkMax( void );
int         GtKeyVal( int key );
int         MCol( void );
int         MDblClk( int speed );
void        MHide( void );
xBool       MLeftDown( void );
xBool       MPresent( void );
void        MRestState( const MouseSaveState *state );
xBool       MRightDown( void );
int         MRow( void );
void        MSaveState( MouseSaveState *state );
void        MSetBounds( int top, int left, int bottom, int right );
MouseClip   MSetClip( int top, int left, int bottom, int right, int mode );
xBool       MSetCursor( int visible );
void        MSetPos( int row, int col );
void        MShow( void );
xBool       MState( MouseState *state );
xBool       SetCancel( int toggle );

/* Graphics */
void        GDispBegin( void );
void        GDispEnd( void );
int         GDrawMode( int mode );
void        GEllipse( int y, int x, int radiusY, int radiusX, int color, xBool filled );
void        GFloodFill( int y, int x, int color );
void        GGetClip( int *top, int *left, int *bottom, int *right );
int         GGetPixel( int y, int x );
void        GLine( int top, int left, int bottom, int right, int color );
int         GMakeColor( int red, int green, int blue );
void        GPutPixel( int y, int x, int color );
void        GRect( int top, int left, int bottom, int right, int color, xBool filled );
void        GSetClip( int top, int left, int bottom, int right );
void        GWriteAt( int top, int left, const char *text, int color, int size, int width );

#endif /* SCREEN_H */
