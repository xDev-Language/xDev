/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTANSI
 * File......: gtansi.h
 *
 */

#ifndef GT_ANSI_H
#define GT_ANSI_H

#if defined( _WIN32 )

/* GetTickCount64() and the console modes for escape sequences; gcc otherwise takes an older Windows */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

/* SetCursor() of Windows has the name of the cursor function of the library */
#define SetCursor WinSetCursor
#include <windows.h>
#include <io.h>
#undef SetCursor

#else

#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#endif

#include "terminal.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#define GT_ANSI_NAME ANSI

#define GT_ANSI_EVENTS 32 /* the queue of mouse and screen events */

#endif /* GT_ANSI_H */
