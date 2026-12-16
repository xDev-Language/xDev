/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: platform.h
 *
 */

#ifndef PLATFORM_H
#define PLATFORM_H

/* ---------------------------------------------------------------------------------------------
   Operating system
   --------------------------------------------------------------------------------------------- */

/* UNIX/Linux family */
#if defined( __unix__ ) || defined( __unix ) || defined( unix )
#   define OS_UNIX 1
#else
#   define OS_UNIX 0
#endif

/* Linux */
#if defined( __linux__ ) || defined( __linux )
#   define OS_LINUX 1
#else
#   define OS_LINUX 0
#endif

/* Apple macOS (Darwin) */
#if defined( __APPLE__ ) && defined( __MACH__ )
#   define OS_DARWIN 1
#   define OS_MACOS 1
#else
#   define OS_DARWIN 0
#   define OS_MACOS 0
#endif

/* BSD family */
#if defined( __FreeBSD__ ) || defined( __OpenBSD__ ) || defined( __NetBSD__ ) || defined( __DragonFly__ )
#   define OS_BSD 1
#else
#   define OS_BSD 0
#endif

/* Windows */
#if defined( _WIN32 ) || defined( _WIN64 ) || defined( __WIN32__ ) || defined( __TOS_WIN__ ) || defined( __WINDOWS__ )
#   define OS_WINDOWS 1
#   ifndef WIN32_LEAN_AND_MEAN
#      define WIN32_LEAN_AND_MEAN
#   endif
#else
#   define OS_WINDOWS 0
#endif

/* Windows with Virtual Terminal support (Windows 10 1809+) */
#if OS_WINDOWS
#   if defined( _WIN32_WINNT ) && _WIN32_WINNT >= 0x0A00
#      define WINDOWS_HAS_VT 1
#   else
#      define WINDOWS_HAS_VT 0
#   endif
#else
#   define WINDOWS_HAS_VT 0
#endif

/* Cygwin (Windows with POSIX layer) */
#if defined( __CYGWIN__ )
#   define OS_CYGWIN 1
#else
#   define OS_CYGWIN 0
#endif

/* Haiku */
#ifdef __HAIKU__
#   define OS_HAIKU 1
#else
#   define OS_HAIKU 0
#endif

/* Solaris/Illumos */
#ifdef __sun
#   define OS_SOLARIS 1
#else
#   define OS_SOLARIS 0
#endif

/* IBM AIX */
#ifdef _AIX
#   define OS_AIX 1
#else
#   define OS_AIX 0
#endif

/* ---------------------------------------------------------------------------------------------
   Groups of systems
   --------------------------------------------------------------------------------------------- */

/* Any POSIX/UNIX-like system */
#if OS_UNIX || OS_LINUX || OS_DARWIN || OS_BSD || OS_CYGWIN || OS_HAIKU || OS_SOLARIS || OS_AIX
#   define OS_POSIX 1
#else
#   define OS_POSIX 0
#endif

/* Any BSD system (including Darwin) */
#if OS_BSD || OS_DARWIN
#   define OS_BSD_FAMILY 1
#else
#   define OS_BSD_FAMILY 0
#endif

/* X11 availability (for the xwc backend), macOS has XQuartz, but not by default */
#if OS_POSIX && !OS_DARWIN
#   define HAS_X11_POSSIBLE 1
#else
#   define HAS_X11_POSSIBLE 0
#endif

/* Disabled by default, set by the build */
#ifndef HAS_X11
#   define HAS_X11 0
#endif

/* ---------------------------------------------------------------------------------------------
   Architecture
   --------------------------------------------------------------------------------------------- */

/* 64-bit */
#if defined( __x86_64__ ) || defined( _M_X64 ) || defined( __aarch64__ ) || defined( __64BIT__ ) || defined( __LP64__ )
#   define ARCH_64BIT 1
#else
#   define ARCH_64BIT 0
#endif

/* Endianness */
#if defined( __BYTE_ORDER__ ) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
#   define CPU_LITTLE_ENDIAN 1
#   define CPU_BIG_ENDIAN 0
#elif defined( __LITTLE_ENDIAN__ ) || defined( _WIN32 ) || defined( __i386__ ) || defined( __x86_64__ )
#   define CPU_LITTLE_ENDIAN 1
#   define CPU_BIG_ENDIAN 0
#elif defined( __BYTE_ORDER__ ) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#   define CPU_LITTLE_ENDIAN 0
#   define CPU_BIG_ENDIAN 1
#elif defined( __BIG_ENDIAN__ ) || defined( __sparc__ )
#   define CPU_LITTLE_ENDIAN 0
#   define CPU_BIG_ENDIAN 1
#else
#   define CPU_LITTLE_ENDIAN 0
#   define CPU_BIG_ENDIAN 0
#endif

/* ---------------------------------------------------------------------------------------------
   Compiler
   --------------------------------------------------------------------------------------------- */

/* GCC or compatible */
#if defined( __GNUC__ ) && !defined( __clang__ )
#   define COMPILER_GCC 1
#   define COMPILER_VERSION ( __GNUC__ * 10000 + __GNUC_MINOR__ * 100 + __GNUC_PATCHLEVEL__ )
#elif defined( __clang__ )
#   define COMPILER_CLANG 1
#   define COMPILER_VERSION ( __clang_major__ * 10000 + __clang_minor__ * 100 + __clang_patchlevel__ )
#elif defined( _MSC_VER )
#   define COMPILER_MSVC 1
#   define COMPILER_VERSION _MSC_VER
#else
#   define COMPILER_UNKNOWN 1
#   define COMPILER_VERSION 0
#endif

/* MinGW (GCC on Windows) */
#if defined( __MINGW32__ ) || defined( __MINGW64__ )
#   define COMPILER_MINGW 1
#else
#   define COMPILER_MINGW 0
#endif

/* ---------------------------------------------------------------------------------------------
   Debug or release
   --------------------------------------------------------------------------------------------- */

#if !defined( NDEBUG ) || defined( _DEBUG ) || defined( DEBUG )
#   define XDEV_DEBUG 1
#else
#   define XDEV_DEBUG 0
#endif

/* ---------------------------------------------------------------------------------------------
   Language (C or C++)
   --------------------------------------------------------------------------------------------- */

#ifdef __cplusplus
#   define LANG_CPP 1
#   define EXTERN_C_BEGIN extern "C" {
#   define EXTERN_C_END }
#   define CPP 1
#else
#   define LANG_CPP 0
#   define EXTERN_C_BEGIN
#   define EXTERN_C_END
#   define CPP 0
#endif

/* ---------------------------------------------------------------------------------------------
   Short checks
   --------------------------------------------------------------------------------------------- */

#define ON_WINDOWS() ( OS_WINDOWS )
#define ON_UNIX() ( OS_POSIX )
#define ON_LINUX() ( OS_LINUX )
#define ON_MACOS() ( OS_MACOS )
#define ON_BSD() ( OS_BSD_FAMILY )

#define IS_DEBUG() ( XDEV_DEBUG )
#define IS_64BIT() ( ARCH_64BIT )

/* ---------------------------------------------------------------------------------------------
   Deprecation warnings
   --------------------------------------------------------------------------------------------- */

#if COMPILER_GCC || COMPILER_CLANG
#   define DEPRECATED( msg ) __attribute__( ( deprecated( msg ) ) )
#elif defined( _MSC_VER )
#   define DEPRECATED( msg ) __declspec( deprecated( msg ) )
#else
#   define DEPRECATED( msg )
#endif

/* ---------------------------------------------------------------------------------------------
   Inline hints
   --------------------------------------------------------------------------------------------- */

#if COMPILER_GCC || COMPILER_CLANG
#   define INLINE inline __attribute__( ( always_inline ) )
#   define NOINLINE __attribute__( ( noinline ) )
#elif defined( _MSC_VER )
#   define INLINE __forceinline
#   define NOINLINE __declspec( noinline )
#else
#   define INLINE inline
#   define NOINLINE
#endif

/* ---------------------------------------------------------------------------------------------
   Inline assembly
   --------------------------------------------------------------------------------------------- */

#if COMPILER_GCC || COMPILER_CLANG
#   define ASM( ... ) __asm__ __volatile__( __VA_ARGS__ )
#elif defined( _MSC_VER )
#   define ASM( ... ) __asm { __VA_ARGS__ }
#else
#   define ASM( ... )
#endif

/* ---------------------------------------------------------------------------------------------
   API export/import for shared libraries (DLL)
   --------------------------------------------------------------------------------------------- */

#if ON_WINDOWS()
/* Export from DLL / import when using */
#   ifdef XDEV_BUILDING_DLL
#      define XDEV_API __declspec( dllexport )
#   elif defined( XDEV_USING_DLL )
#      define XDEV_API __declspec( dllimport )
#   else
#      define XDEV_API
#   endif
#else
/* On UNIX-like systems use visibility where available */
#   if COMPILER_GCC || COMPILER_CLANG
#      define XDEV_API __attribute__( ( visibility( "default" ) ) )
#   else
#      define XDEV_API
#   endif
#endif

/* ---------------------------------------------------------------------------------------------
   Likely/unlikely hints
   --------------------------------------------------------------------------------------------- */

#if COMPILER_GCC || COMPILER_CLANG
#   define LIKELY( x ) __builtin_expect( !!( x ), 1 )
#   define UNLIKELY( x ) __builtin_expect( !!( x ), 0 )
#else
#   define LIKELY( x ) ( x )
#   define UNLIKELY( x ) ( x )
#endif

/* ---------------------------------------------------------------------------------------------
   Format checking of printf-like functions
   --------------------------------------------------------------------------------------------- */

#if COMPILER_GCC || COMPILER_CLANG
#   define PRINTF_ATTR( formatIndex, argsIndex ) __attribute__( ( format( printf, formatIndex, argsIndex ) ) )
#   define SCANF_ATTR( formatIndex, argsIndex ) __attribute__( ( format( scanf, formatIndex, argsIndex ) ) )
#else
#   define PRINTF_ATTR( formatIndex, argsIndex )
#   define SCANF_ATTR( formatIndex, argsIndex )
#endif

/* ---------------------------------------------------------------------------------------------
   Fallthrough in switch
   --------------------------------------------------------------------------------------------- */

#if defined( __GNUC__ ) && !defined( __clang__ ) && ( COMPILER_VERSION >= 70000 )
#   define FALLTHROUGH __attribute__( ( fallthrough ) )
#elif defined( __clang__ )
#   define FALLTHROUGH __attribute__( ( fallthrough ) )
#elif defined( _MSC_VER ) && ( COMPILER_VERSION >= 1910 )
#   define FALLTHROUGH [[fallthrough]]
#else
#   define FALLTHROUGH ( ( void )0 )
#endif

/* ---------------------------------------------------------------------------------------------
   Unused functions
   --------------------------------------------------------------------------------------------- */

#if COMPILER_GCC || COMPILER_CLANG
#   define UNUSED_FUNC __attribute__( ( unused ) )
#else
/* MSVC: use (void)x locally, pragma macro here would be misleading */
#   define UNUSED_FUNC
#endif

/* ---------------------------------------------------------------------------------------------
   Path characters of the operating system
   --------------------------------------------------------------------------------------------- */

#if OS_WINDOWS
#   define OS_PATH_SEPARATOR '\\'
#   define OS_PATH_DELIMITERS "\\/:"
#   define OS_PATH_LIST_SEPARATOR ";"
#   define OS_DRIVE_SEPARATOR ":"
#else
#   define OS_PATH_SEPARATOR '/'
#   define OS_PATH_DELIMITERS "/"
#   define OS_PATH_LIST_SEPARATOR ":"
#   define OS_DRIVE_SEPARATOR ""
#endif

#endif /* PLATFORM_H */
