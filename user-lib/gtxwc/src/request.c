/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTXWC
 * File......: request.c
 *
 */

/* REQUEST GTXWC: the driver comes from xDev-WTUI 1:1; this file links it into the program */

#include "xdev-wtui-core.h"

/* The system library of the driver */
#pragma comment( lib, "X11" )

extern const GT_INIT gt_xwc_driverInit;

/* The driver registers itself; this reference keeps its object in the program */
const GT_INIT *const gt_xwc_request = &gt_xwc_driverInit;

X_FUNC( GTXWC )
{
   UNUSED( ctx );
}
