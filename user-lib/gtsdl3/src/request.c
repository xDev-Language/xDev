/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTSDL3
 * File......: request.c
 *
 */

/* REQUEST GTSDL3: the driver comes from xDev-WTUI 1:1; this file links it into the program */

#include "xdev-wtui-core.h"

extern const GT_INIT gt_sdl3_driverInit;

/* The driver registers itself; this reference keeps its object in the program */
const GT_INIT *const gt_sdl3_request = &gt_sdl3_driverInit;

X_FUNC( GTSDL3 )
{
   UNUSED( ctx );
}
