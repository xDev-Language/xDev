/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: memory.c
 *
 */

#include "private.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define MEMORY_HEAD_MAGIC UINT64_C( 0x584445564D454D48 )
#define MEMORY_TAIL_MAGIC UINT64_C( 0x584445564D454D54 )

/* 1: magic numbers around every block are checked and statistics are counted, 0: neither */
#ifndef XDEV_MEMORY_CHECKS
#define XDEV_MEMORY_CHECKS 1
#endif

/* The bytes after every block */
#define MEMORY_TAIL_SIZE IIF( XDEV_MEMORY_CHECKS, sizeof( uint64_t ), ( size_t )0 )

/* The header before every block: a magic number, the size asked for and the reference count
   a magic number follows the block */
typedef union
{
   max_align_t alignment;
   struct
   {
      uint64_t magic;
      size_t size;
      size_t refs;
   } block;
} MEMORY_HEADER;

/* The statistics of xstats() */
static _Atomic size_t liveBytes;
static _Atomic size_t liveBlocks;
static _Atomic size_t peakBytes;
static _Atomic size_t peakBlocks;
static _Atomic size_t totalAllocations;
static _Atomic size_t totalReallocations;

/* ---------------------------------------------------------------------------------------------
   Block helpers
   --------------------------------------------------------------------------------------------- */

/* A memory error cannot be recovered: report it and stop the program */
static void memoryAbort( const char *operation, const char *reason, size_t size )
{
   fprintf( stderr, "xDev memory error in %s: %s (%zu bytes)%s", operation, reason, size, eol() );
   abort();
}

/* The size of a block with its header and tail, 0 on overflow */
static int memoryTotalSize( size_t size, size_t *total )
{
   const size_t overhead = sizeof( MEMORY_HEADER ) + MEMORY_TAIL_SIZE;

   if( size > SIZE_MAX - overhead )
      return 0;

   *total = overhead + size;

   return 1;
}

/* The size of an array of count items, 0 on overflow */
static int memoryArraySize( size_t count, size_t itemSize, size_t *size )
{
   if( itemSize != 0 && count > SIZE_MAX / itemSize )
      return 0;

   *size = count * itemSize;

   return 1;
}

/* Write the magic number after the block */
static void memoryWriteTail( MEMORY_HEADER *header )
{
   uint64_t tail = MEMORY_TAIL_MAGIC;

   if( !XDEV_MEMORY_CHECKS )
      return;

   memcpy( ( unsigned char * )( header + 1 ) + header->block.size, &tail, sizeof( tail ) );
}

/* The header of a block, after checking both magic numbers, NULL for NULL */
static MEMORY_HEADER *memoryHeader( const void *memory, const char *operation )
{
   MEMORY_HEADER *header;
   uint64_t tail;

   if( memory == NULL )
      return NULL;

   header = ( ( MEMORY_HEADER * )memory ) - 1;
   if( !XDEV_MEMORY_CHECKS )
      return header;

   if( header->block.magic != MEMORY_HEAD_MAGIC )
      memoryAbort( operation, "invalid or already released block", 0 );

   memcpy( &tail, ( const unsigned char * )memory + header->block.size, sizeof( tail ) );
   if( tail != MEMORY_TAIL_MAGIC )
      memoryAbort( operation, "block boundary was overwritten", header->block.size );

   return header;
}

/* Raise a peak to value when value is higher */
static void memoryUpdatePeak( _Atomic size_t *peak, size_t value )
{
   size_t previous = atomic_load( peak );

   while( value > previous && !atomic_compare_exchange_weak( peak, &previous, value ) )
      ;
}

/* Count a new block of bytes */
static void memoryCountAlloc( size_t bytes )
{
   size_t currentBytes, currentBlocks;

   if( !XDEV_MEMORY_CHECKS )
      return;

   currentBytes = atomic_fetch_add( &liveBytes, bytes ) + bytes;
   currentBlocks = atomic_fetch_add( &liveBlocks, 1 ) + 1;
   memoryUpdatePeak( &peakBytes, currentBytes );
   memoryUpdatePeak( &peakBlocks, currentBlocks );
   atomic_fetch_add( &totalAllocations, 1 );
}

/* Count a released block of bytes */
static void memoryCountFree( size_t bytes )
{
   if( !XDEV_MEMORY_CHECKS )
      return;

   atomic_fetch_sub( &liveBytes, bytes );
   atomic_fetch_sub( &liveBlocks, 1 );
}

/* Count a block resized from oldSize to bytes */
static void memoryCountResize( size_t oldSize, size_t bytes )
{
   size_t growth;

   if( !XDEV_MEMORY_CHECKS )
      return;

   if( bytes >= oldSize )
   {
      growth = bytes - oldSize;
      memoryUpdatePeak( &peakBytes, atomic_fetch_add( &liveBytes, growth ) + growth );
   }
   else
      atomic_fetch_sub( &liveBytes, oldSize - bytes );

   atomic_fetch_add( &totalReallocations, 1 );
}

/* ---------------------------------------------------------------------------------------------
   Allocation
   --------------------------------------------------------------------------------------------- */

/* A new block, NULL when there is no memory */
void *xalloc( size_t bytes )
{
   MEMORY_HEADER *header;
   size_t total;

   if( !memoryTotalSize( bytes, &total ) )
      return NULL;

   header = ( MEMORY_HEADER * )malloc( total );
   if( header == NULL )
      return NULL;

   header->block.magic = MEMORY_HEAD_MAGIC;
   header->block.size = bytes;
   header->block.refs = 1;
   memoryWriteTail( header );
   memoryCountAlloc( bytes );

   return header + 1;
}

/* A new array of count items, NULL when there is no memory */
void *xallocArray( size_t count, size_t itemSize )
{
   size_t size;

   if( !memoryArraySize( count, itemSize, &size ) )
      return NULL;

   return xalloc( size );
}

/* Release a block that is not shared */
void xfree( void *area )
{
   MEMORY_HEADER *header;

   if( area == NULL )
      return;

   header = memoryHeader( area, "xfree" );
   if( header->block.refs != 1 )
      memoryAbort( "xfree", "block is still shared", header->block.size );

   memoryCountFree( header->block.size );
   header->block.magic = 0;
   free( header );
}

/* A new block, no memory stops the program */
void *xgrab( size_t bytes )
{
   void *memory = xalloc( bytes );

   if( memory == NULL )
      memoryAbort( "xgrab", "allocation failed or size overflowed", bytes );

   return memory;
}

/* A new array of count items, no memory stops the program */
void *xgrabArray( size_t count, size_t itemSize )
{
   size_t size;

   if( !memoryArraySize( count, itemSize, &size ) )
      memoryAbort( "xgrabArray", "array size overflowed", count );

   return xgrab( size );
}

/* A new block filled with zeros */
void *xgrabz( size_t bytes )
{
   void *memory = xgrab( bytes );

   if( bytes != 0 )
      memset( memory, 0, bytes );

   return memory;
}

/* A new array of count items filled with zeros */
void *xgrabzArray( size_t count, size_t itemSize )
{
   size_t size;

   if( !memoryArraySize( count, itemSize, &size ) )
      memoryAbort( "xgrabzArray", "array size overflowed", count );

   return xgrabz( size );
}

/* A new block with a copy of bytes from source */
void *xmemdup( const void *source, size_t bytes )
{
   void *copy;

   if( source == NULL && bytes != 0 )
      memoryAbort( "xmemdup", "source is NULL", bytes );

   copy = xgrab( bytes );
   if( bytes != 0 )
      memcpy( copy, source, bytes );

   return copy;
}

/* Resize a block that is not shared, NULL area allocates, 0 bytes releases */
void *xrealloc( void *area, size_t bytes )
{
   MEMORY_HEADER *header;
   size_t oldSize;
   size_t total;

   if( area == NULL && bytes == 0 )
      return NULL;

   if( area == NULL )
      return xgrab( bytes );

   if( bytes == 0 )
   {
      xfree( area );
      return NULL;
   }

   header = memoryHeader( area, "xrealloc" );
   if( header->block.refs != 1 )
      memoryAbort( "xrealloc", "block is shared", header->block.size );

   oldSize = header->block.size;
   if( !memoryTotalSize( bytes, &total ) )
      memoryAbort( "xrealloc", "size overflowed", bytes );

   header = ( MEMORY_HEADER * )realloc( header, total );
   if( header == NULL )
      memoryAbort( "xrealloc", "allocation failed", bytes );

   header->block.magic = MEMORY_HEAD_MAGIC;
   header->block.size = bytes;
   memoryWriteTail( header );
   memoryCountResize( oldSize, bytes );

   return header + 1;
}

/* Resize an array to count items */
void *xreallocArray( void *area, size_t count, size_t itemSize )
{
   size_t size;

   if( !memoryArraySize( count, itemSize, &size ) )
      memoryAbort( "xreallocArray", "array size overflowed", count );

   return xrealloc( area, size );
}

/* Resize a block and fill all of it with zeros */
void *xreallocz( void *area, size_t bytes )
{
   void *memory = xrealloc( area, bytes );

   if( bytes != 0 )
      memset( memory, 0, bytes );

   return memory;
}

/* ---------------------------------------------------------------------------------------------
   Shared blocks and statistics
   --------------------------------------------------------------------------------------------- */

/* The reference count of a block, 0 for NULL */
size_t xrefs( const void *area )
{
   MEMORY_HEADER *header = memoryHeader( area, "xrefs" );

   return IIF( header != NULL, header->block.refs, 0 );
}

/* Drop one reference, the last one releases the block */
void xrelease( void *area )
{
   MEMORY_HEADER *header = memoryHeader( area, "xrelease" );

   if( header == NULL )
      return;

   if( header->block.refs > 1 )
      --header->block.refs;
   else
      xfree( area );
}

/* Add one reference */
void *xretain( void *area )
{
   MEMORY_HEADER *header = memoryHeader( area, "xretain" );

   if( header != NULL )
      ++header->block.refs;

   return area;
}

/* The size of a block as it was asked for, 0 for NULL */
size_t xsize( const void *area )
{
   MEMORY_HEADER *header = memoryHeader( area, "xsize" );

   return IIF( header != NULL, header->block.size, 0 );
}

/* The memory statistics */
void xstats( MEMORY_STATS *stats )
{
   if( stats != NULL )
   {
      stats->currentBytes = atomic_load( &liveBytes );
      stats->currentBlocks = atomic_load( &liveBlocks );
      stats->peakBytes = atomic_load( &peakBytes );
      stats->peakBlocks = atomic_load( &peakBlocks );
      stats->totalAllocations = atomic_load( &totalAllocations );
      stats->totalReallocations = atomic_load( &totalReallocations );
   }
}
