/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev WebGUI
 * File......: internal-webgui.h
 *
 */

#ifndef INTERNAL_WEBGUI_H
#define INTERNAL_WEBGUI_H

#ifndef UNICODE
   #define UNICODE
#endif
#ifndef _UNICODE
   #define _UNICODE
#endif

#include <windows.h>

#include "platform.h"
#include "internal.h"
#include "classes.h"

#if !OS_WINDOWS
   #error "xDev WebGUI requires Windows"
#endif

/* ---------------------------------------------------------------------------------------------
   Types
   --------------------------------------------------------------------------------------------- */

/* The data of a wgControl, in the order of its class */
typedef enum
{
   WEBGUI_PARENT = 1,
   WEBGUI_ID,
   WEBGUI_KIND,
   WEBGUI_TEXT,
   WEBGUI_VALUE,
   WEBGUI_ENABLED,
   WEBGUI_VISIBLE,
   WEBGUI_ONCLICK,
   WEBGUI_ONCHANGE,
   WEBGUI_COLUMNS,
   WEBGUI_ROWS,
   WEBGUI_ACTIONS,
   WEBGUI_X,
   WEBGUI_Y,
   WEBGUI_WIDTH,
   WEBGUI_HEIGHT,
   WEBGUI_GROW,
   WEBGUI_CONTROL_DATA = WEBGUI_GROW
} WEBGUI_SLOT;

/* ---------------------------------------------------------------------------------------------
   Windows
   --------------------------------------------------------------------------------------------- */

void webguiRaise( CALL_CTX *ctx, const char *operation );
HWND webguiSelfHandle( CALL_CTX *ctx, const char *operation );
void webguiWindowNew( CALL_CTX *ctx );
int webguiWindowOpen( CALL_CTX *ctx, HWND window, const ITEM *file );
void webguiWindowSend( CALL_CTX *ctx, HWND window, const ITEM *json );
void webguiWindowRun( CALL_CTX *ctx, HWND window );
void webguiWindowClose( HWND window );

/* ---------------------------------------------------------------------------------------------
   Controls
   --------------------------------------------------------------------------------------------- */

int webguiParentValid( CALL_CTX *ctx );
void webguiControlSend( CALL_CTX *ctx, const char *kind, const ITEM *text, const ITEM *value,
                        const ITEM *items );
void webguiControlCreate( CALL_CTX *ctx );
void webguiControlSet( CALL_CTX *ctx, const char *property, int slot, const char *operation );
void webguiControlCommand( CALL_CTX *ctx, int destroy );
void webguiControlEvent( CALL_CTX *ctx );
void webguiForward( CALL_CTX *ctx, const char *message, int count );

/* ---------------------------------------------------------------------------------------------
   Browses
   --------------------------------------------------------------------------------------------- */

void webguiBrowseColumn( CALL_CTX *ctx );
void webguiBrowseRows( CALL_CTX *ctx );
void webguiBrowseRefresh( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Menus
   --------------------------------------------------------------------------------------------- */

void webguiMenuItem( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Sidebars
   --------------------------------------------------------------------------------------------- */

int webguiSidebarAdd( CALL_CTX *ctx, ITEM *panel );
void webguiSidebarPanel( CALL_CTX *ctx, int page );
void webguiSidebarButton( CALL_CTX *ctx, int first );
void webguiSidebarAction( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Splits
   --------------------------------------------------------------------------------------------- */

void webguiSplitParts( CALL_CTX *ctx, ITEM *first, ITEM *second );
void webguiSplitPanel( CALL_CTX *ctx, int part );

#endif
