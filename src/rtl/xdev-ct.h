/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-ct.h
 *
 */

#ifndef XDEV_CT_H
#define XDEV_CT_H

#include "terminal.h"

/* The character that clears the screen and fills a window of WBox() (SetClearB()), the core has it */
extern int clearChar;

/* Used by the core: the input, the end of the screen and the change of its size */
GT_BASE *ctScreen( GT_BASE *current );
void ctScreenResize( GT_BASE *gt );
void ctExit( void );
int ctMoveKey( int key );

/* The windows */
int ctOpen( int top, int left, int bottom, int right, int clear );
int ctClose( void );
int ctCloseAll( void );
int ctCurrent( void );
int ctSelect( int handle );
int ctMaxWindow( void );
int ctMove( int top, int left );
int ctCenter( int center );
void ctCoords( int center, int *top, int *left, int *bottom, int *right );
void ctFormatCoords( int relative, int *top, int *left, int *bottom, int *right );
int ctFormat( int top, int left, int bottom, int right );
int ctBox( const char *frame );
int ctBoxType( int type );
int ctBoard( int set, int top, int left, int bottom, int right );
int ctMode( int top, int left, int bottom, int right );
int ctSetShadow( int color );
int ctShadow( void );
int ctSetMove( int mode );
int ctStep( int rows, int cols );

#endif /* XDEV_CT_H */
