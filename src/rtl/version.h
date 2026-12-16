/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: version.h
 *
 */

#ifndef VERSION_H
#define VERSION_H

#include "platform.h"

/* The questions of Version( n ) */
enum VERSION
{
   VERSION_XDEV = 1,
   VERSION_COMPILER,
   VERSION_MAJOR,
   VERSION_MINOR,
   VERSION_RELEASE,
   VERSION_PLATFORM,
   VERSION_BITWIDTH,
   VERSION_ENDIANNESS,
   VERSION_BUILD_DATE_STR,
   VERSION_BUILD_TIME,
   VERSION_URL_BASE
};

#define VERSION_ENDIAN_LITTLE 1
#define VERSION_ENDIAN_BIG 2

/* The version of xDev */
#define VER_MAJOR 0
#define VER_MINOR 0
#define VER_RELEASE 0
#define VER_URL "https://github.com/xDev-Language/xDev"

#define VER_MODULE 1

#define VER_TEXT_( n ) #n
#define VER_TEXT( n ) VER_TEXT_( n )
#define VER_NUMBER VER_TEXT( VER_MAJOR ) "." VER_TEXT( VER_MINOR ) "." VER_TEXT( VER_RELEASE )
#define VER_STRING "xDev " VER_NUMBER

#if OS_WINDOWS
#define VER_PLATFORM "Windows"
#elif OS_LINUX
#define VER_PLATFORM "Linux"
#elif OS_DARWIN
#define VER_PLATFORM "Darwin"
#elif OS_BSD
#define VER_PLATFORM "BSD"
#else
#define VER_PLATFORM "Unix"
#endif

#endif /* VERSION_H */
