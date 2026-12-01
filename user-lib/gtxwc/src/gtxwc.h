/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-WTUI
 * File......: gtxwc.h
 *
 */

#ifndef GT_XWC_H
#define GT_XWC_H

#define _GNU_SOURCE

#include "xdev-wtui-core.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/XKBlib.h>

#include <stddef.h>
#include <stdint.h>

#define GT_XWC_NAME XWC

#define GT_XWC_KEY_QUEUE_SIZE 128
#define GT_XWC_PREEDIT_MAX 65535
#define GT_XWC_FONT_WIDTH 9
#define GT_XWC_FONT_HEIGHT 18
#define GT_XWC_FONT_NAME "-*-fixed-medium-r-normal--18-*-*-*-c-90-iso10646-1"

#endif /* GT_XWC_H */
