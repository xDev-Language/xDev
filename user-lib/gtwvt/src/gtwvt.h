/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-WTUI
 * File......: gtwvt.h
 *
 */

#ifndef GT_WVT_H
#define GT_WVT_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

/* GetDpiForWindow() and the other DPI functions are in Windows 10; gcc otherwise takes an older Windows */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

/* SetCursor() of Windows has the name of the cursor function of the library */
#define SetCursor WinSetCursor
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>
#undef SetCursor

#include <stdint.h>
#include <stddef.h>

#include "xdev-wtui-core.h"

#define GT_WVT_NAME WVT

#define GT_WVT_MAX_WINDOWS 256
#define GT_WVT_DEFAULT_FONT_HEIGHT 20
#define GT_WVT_DEFAULT_FONT_WIDTH 10
#define GT_WVT_DEFAULT_FONT_ATTR GT_FONTA_DRAWBOX /* box characters fill the cells */
#define GT_WVT_DEFAULT_FONT_NAME L"Courier New"
#define GT_WVT_KEY_QUEUE_SIZE 128
#define GT_WVT_CARET_TIMER 1 /* the cursor blinks on its own timer, Windows stops caret blinking */

#define GT_WVT_EXTKEY_FLAG ( 1 << 24 )
#define GT_WVT_SYS_EV_MARK 1000

#define GT_WVT_MSGBOX_FIRST_ID 100

#endif /* GT_WVT_H */
