/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-progressbar.c
 *
 */

#include "internal-gui.h"

/* ---------------------------------------------------------------------------------------------
   Progress bars
   --------------------------------------------------------------------------------------------- */

/* The position of a progress bar */
int guiProgressValue( HWND window )
{
   return ( int )SendMessageW( window, PBM_GETPOS, 0, 0 );
}

/* Set the position of a progress bar */
void guiProgressSetValue( HWND window, int value )
{
   guiSend( window, PBM_SETPOS, ( WPARAM )value, 0 );
}

/* The maximum of a progress bar */
int guiProgressMaximum( HWND window )
{
   return ( int )SendMessageW( window, PBM_GETRANGE, FALSE, 0 );
}

/* Set the maximum of a progress bar */
void guiProgressSetMaximum( HWND window, int maximum )
{
   guiSend( window, PBM_SETRANGE32, 0, ( LPARAM )maximum );
}
