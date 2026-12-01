/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTWVT
 * File......: request.c
 *
 */

/* REQUEST GTWVT: the driver comes from xDev-WTUI 1:1; this file links it into the program */

#include "xdev-wtui-core.h"

extern const GT_INIT gt_wvt_driverInit;

/* The driver registers itself; this reference keeps its object in the program */
const GT_INIT *const gt_wvt_request = &gt_wvt_driverInit;

X_FUNC( GTWVT )
{
   UNUSED( ctx );
}
