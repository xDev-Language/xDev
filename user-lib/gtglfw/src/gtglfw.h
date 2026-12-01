/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-WTUI
 * File......: gtglfw.h
 *
 */

#ifndef GT_GLFW_H
#define GT_GLFW_H

#if defined( _WIN32 )
/* SetCursor() of Windows has the name of the cursor function of the library */
#define SetCursor WinSetCursor
#include <windows.h>
#include <commctrl.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>
#undef SetCursor
#else
#define _POSIX_C_SOURCE 200809L
#endif

#include "xdev-wtui-core.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <stddef.h>
#include <stdint.h>

#define GT_GLFW_NAME GLFW

#define GT_GLFW_KEY_QUEUE_SIZE 1024
#define GT_GLFW_CELL_WIDTH 9
#define GT_GLFW_CELL_HEIGHT 18

#endif /* GT_GLFW_H */
