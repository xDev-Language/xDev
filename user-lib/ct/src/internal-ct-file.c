/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CT
 * File......: internal-ct-file.c
 *
 */

#if defined( __linux__ ) && !defined( _GNU_SOURCE )
#define _GNU_SOURCE
#endif

#ifndef _FILE_OFFSET_BITS
#define _FILE_OFFSET_BITS 64
#endif

#include "internal-ct.h"
#include "platform.h"
#include "xdev/directry.ch"
#include "xdev/fileio.ch"

#include <ctype.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#if X_OS_WINDOWS
#include <direct.h>
#include <windows.h>
#include <winioctl.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <dirent.h>
#include <fnmatch.h>
#endif

#if X_OS_WINDOWS
#define X_FILE_SHARE_ALL ( FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE )
#define X_FILE_EPOCH INT64_C( 11644473600000 )
#define X_REPARSE_SIZE MAXIMUM_REPARSE_DATA_BUFFER_SIZE
#endif

/* ---------------------------------------------------------------------------------------------
   Files
   --------------------------------------------------------------------------------------------- */

/* Delete the files that match mask, also the hidden and system ones when attr asks for them; the number deleted */
int64_t x_fsDeleteMask( const char *mask, int attr )
{
   X_ITEM list __attribute__( ( cleanup( x_itemClear ) ) ) = X_ITEM_NIL_INIT;
   const char *name = mask + strlen( mask );
   size_t dirLength;
   int64_t deleted = 0;
   size_t i;
   char attrs[3] = "";

   if( attr & FA_HIDDEN )
      strcat( attrs, "H" );

   if( attr & FA_SYSTEM )
      strcat( attrs, "S" );

   while( name > mask && name[-1] != '/' && name[-1] != '\\' && name[-1] != ':' )
      --name;

   dirLength = ( size_t )( name - mask );
   x_fileDirectory( &list, mask, attrs );
   for( i = 1; i <= ( size_t )x_arrayLen( &list ); ++i )
   {
      const X_ITEM *entry = x_arrayGetItemPtr( &list, i );
      const char *file = x_arrayGetCPtr( entry, 1 );
      size_t size = strlen( file );
      char *path;

      if( strchr( x_arrayGetCPtr( entry, 5 ), 'D' ) != NULL )
         continue;

      path = ( char * )x_xgrab( dirLength + size + 1 );
      memcpy( path, mask, dirLength );
      memcpy( path + dirLength, file, size + 1 );
      if( x_fsDelete( path ) )
         ++deleted;

      x_xfree( path );
   }

   return deleted;
}

/* Is name a valid file name on this system; maxName and maxExt limit the lengths when they are > 0, noExt forbids
   an extension and spaces allows spaces */
int x_fsNameValid( const char *name, size_t length, int64_t maxName, int64_t maxExt, int noExt, int spaces )
{
#if X_OS_WINDOWS
   static const char *reserved[] = {
      "CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7",
      "COM8", "COM9", "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
   };
   const char *forbidden = "<>:\"/\\|?*";
#else
   const char *forbidden = "/";
#endif
   const char *dot = NULL;
   size_t i, stem;

   if( length == 0 || ( length == 1 && name[0] == '.' ) || ( length == 2 && name[0] == '.' && name[1] == '.' ) )
      return 0;

   for( i = 0; i < length; ++i )
   {
      unsigned char c = ( unsigned char )name[i];

      if( c < 32 || strchr( forbidden, c ) != NULL || ( c == ' ' && !spaces ) )
         return 0;

      if( c == '.' )
         dot = name + i;
   }
#if X_OS_WINDOWS
   /* Windows drops a trailing space or dot and keeps device names such as CON */
   if( name[length - 1] == ' ' || name[length - 1] == '.' )
      return 0;

   stem = IIF( dot != NULL, ( size_t )( dot - name ), length );
   for( i = 0; i < sizeof( reserved ) / sizeof( reserved[0] ); ++i )
   {
      if( strlen( reserved[i] ) == stem && _strnicmp( name, reserved[i], stem ) == 0 )
         return 0;
   }
#endif
   stem = IIF( dot != NULL, ( size_t )( dot - name ), length );
   if( dot != NULL && noExt )
      return 0;

   if( maxName > 0 && stem > ( size_t )maxName )
      return 0;

   if( maxExt > 0 && dot != NULL && length - stem - 1 > ( size_t )maxExt )
      return 0;

   return 1;
}

/* DeleteFile() */
void x_fsDeleteFileCall( X_CALL_CTX *ctx )
{
   /* 0, or -2 file not found, -3 path not found, -5 access denied */
   if( x_fsDelete( x_parc( ctx, 1 ) ) )
      x_retni( ctx, 0 );
   else
      x_retni( ctx, x_fsErrorCode() );
}

/* DirName() */
void x_fsDirNameCall( X_CALL_CTX *ctx )
{
   /* cDrive is a letter, with or without the colon; Linux has no drives and gives the current directory */
   int drive = 0;
   char *path;

   if( X_ISCHAR( ctx, 1 ) && x_parclen( ctx, 1 ) > 0 )
      drive = toupper( ( unsigned char )x_parc( ctx, 1 )[0] ) - 'A' + 1;

   if( drive < 0 || drive > 26 )
   {
      x_retc( ctx, "" );
      return;
   }

   path = x_fsCurDirFull( drive );
   x_retclen_buffer( ctx, path, strlen( path ) );
}

/* DiskFree() */
void x_fsDiskFreeCall( X_CALL_CTX *ctx )
{
   /* cDrive is a drive letter or any directory on the disk, the current one by default; -1 on error */
   char drive[4];

   x_retnint( ctx, x_fsDirSpace( x_fsDiskPath( IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), "" ), drive ), DISK_AVAIL ) );
}

/* DiskTotal() */
void x_fsDiskTotalCall( X_CALL_CTX *ctx )
{
   /* cDrive is a drive letter or any directory on the disk, the current one by default; -1 on error */
   char drive[4];

   x_retnint( ctx, x_fsDirSpace( x_fsDiskPath( IIF( X_ISCHAR( ctx, 1 ), x_parc( ctx, 1 ), "" ), drive ), DISK_TOTAL ) );
}

/* ExeName() */
void x_fsExeNameCall( X_CALL_CTX *ctx )
{
   char *path = x_fsExeName();

   x_retclen_buffer( ctx, path, strlen( path ) );
}

/* FileAppend() */
void x_fileAppendCall( X_CALL_CTX *ctx )
{
   size_t length;
   char *data = x_fsReadPart( x_parc( ctx, 1 ), 0, -1, &length );
   int64_t written;

   /* The target file is created when it does not exist yet */
   if( data == NULL )
   {
      x_retni( ctx, 0 );
      return;
   }

   written = x_fsWritePart( x_parc( ctx, 2 ), data, length, 1, -1, 0 );
   x_xfree( data );
   x_retnint( ctx, IIF( written < 0, 0, written ) );
}

/* FileAttr() */
void x_fileAttrCall( X_CALL_CTX *ctx )
{
   uint32_t attr;

   /* 0 when the file does not exist */
   x_retnint( ctx, IIF( x_fsAttrGet( x_parc( ctx, 1 ), &attr ), ( int64_t )attr, 0 ) );
}

/* FileDate() */
void x_fileDateCall( X_CALL_CTX *ctx )
{
   long julian;
   int seconds;

   /* An empty date when the file does not exist */
   x_retdl( ctx, IIF( x_fsTimeLocalGet( x_parc( ctx, 1 ), &julian, &seconds ), julian, 0 ) );
}

/* FileStr() */
void x_fileStrCall( X_CALL_CTX *ctx )
{
   /* A logical second argument is already lCtrl_Z: FileStr( cFileName, .T. ) */
   int ctrlZ = IIF( X_ISLOG( ctx, 2 ), x_parl( ctx, 2 ), x_parl( ctx, 4 ) );
   int64_t count = IIF( X_ISNUM( ctx, 2 ), x_parnint( ctx, 2 ), -1 );
   size_t length;
   char *text = x_fsReadPart( x_parc( ctx, 1 ), x_parnintdef( ctx, 3, 0 ), count, &length );
   char *eof;

   /* A file that cannot be read gives "" */
   if( text == NULL )
   {
      x_retc( ctx, "" );
      return;
   }

   if( ctrlZ && ( eof = memchr( text, 26, length ) ) != NULL )
   {
      length = ( size_t )( eof - text );
      *eof = '\0';
   }

   x_retclen_buffer( ctx, text, length );
}

/* FileTime() */
void x_fileTimeCall( X_CALL_CTX *ctx )
{
   long julian;
   int seconds;
   char text[9];

   /* "" when the file does not exist */
   if( !x_fsTimeLocalGet( x_parc( ctx, 1 ), &julian, &seconds ) )
   {
      x_retc( ctx, "" );
      return;
   }

   snprintf( text, sizeof( text ), "%02d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60 );
   x_retc( ctx, text );
}

/* SetFAttr() */
void x_fsSetFAttrCall( X_CALL_CTX *ctx )
{
   /* 0, or -2 file not found, -3 path not found, -5 access denied */
   if( x_fsAttrSet( x_parc( ctx, 1 ), ( uint32_t )x_parnintdef( ctx, 2, FA_ARCHIVE ) ) )
      x_retni( ctx, 0 );
   else
      x_retni( ctx, x_fsErrorCode() );
}

/* SetFDaTi() */
void x_fsSetFDaTiCall( X_CALL_CTX *ctx )
{
   /* The date and the time default to now; a time as the second argument stands for cFileTime */
   time_t now = time( NULL );
   struct tm local = *localtime( &now );

   long julian = x_dateEncode( local.tm_year + 1900, local.tm_mon + 1, local.tm_mday );
   int seconds = local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec;
   const char *clock = NULL;

   /* A date, a time or both; a missing one is today or now */
   if( X_ISDATE( ctx, 2 ) )
      julian = x_pardl( ctx, 2 );

   if( X_ISCHAR( ctx, 2 ) )
      clock = x_parc( ctx, 2 );
   else if( X_ISCHAR( ctx, 3 ) )
      clock = x_parc( ctx, 3 );

   if( clock != NULL )
      seconds = ( int )x_timeToSeconds( clock, strlen( clock ) );

   x_retl( ctx, julian != 0 && x_fsTimeLocalSet( x_parc( ctx, 1 ), julian, seconds ) );
}

/* StrFile() */
void x_fsStrFileCall( X_CALL_CTX *ctx )
{
   /* Without lUseExisting the file is created anew; nOffset defaults to the end of the file */
   const char *data = x_parc( ctx, 1 );
   size_t length = x_parclen( ctx, 1 );
   int64_t offset = x_parnintdef( ctx, 4, -1 );
   int64_t written = x_fsWritePart( x_parc( ctx, 2 ), data, length, x_parl( ctx, 3 ), offset, x_parl( ctx, 5 ) );

   x_retnint( ctx, IIF( written < 0, 0, written ) );
}

/* TrueName() */
void x_fsTrueNameCall( X_CALL_CTX *ctx )
{
   char *path = x_fsTrueName( x_parc( ctx, 1 ) );

   x_retclen_buffer( ctx, path, strlen( path ) );
}
