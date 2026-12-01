/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTGLFW
 * File......: request.c
 *
 */

/* REQUEST GTGLFW: the driver comes from xDev-WTUI 1:1; this file links it into the program */

#include "xdev-wtui-core.h"

/* The system libraries of the driver */
#if X_OS_WINDOWS
#pragma comment( lib, "opengl32" )
#pragma comment( lib, "advapi32" )
#pragma comment( lib, "comctl32" )
#pragma comment( lib, "ole32" )
#pragma comment( lib, "shell32" )
#pragma comment( lib, "uuid" )
#pragma comment( lib, "winmm" )
#pragma comment( lib, "windowscodecs" )
#pragma comment( linker, "\"/manifestdependency:type='win32' "                                                         \
                         "name='Microsoft.Windows.Common-Controls' "                                                   \
                         "version='6.0.0.0' processorArchitecture='*' "                                                \
                         "publicKeyToken='6595b64144ccf1df' language='*'\"" )
#elif X_OS_LINUX
#pragma comment( lib, "GL" )
#endif

extern const GT_INIT gt_glfw_driverInit;

/* The driver registers itself; this reference keeps its object in the program */
const GT_INIT *const gt_glfw_request = &gt_glfw_driverInit;

X_FUNC( GTGLFW )
{
   UNUSED( ctx );
}
