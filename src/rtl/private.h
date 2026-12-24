/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: private.h
 *
 */

#ifndef PRIVATE_H
#define PRIVATE_H

#include "internal.h"

typedef struct ARR ARR;
typedef struct HASH HASH;
typedef struct STRUCT STRUCT;
typedef struct GC_NODE GC_NODE;

/* The kinds of garbage collected values */
typedef enum
{
   GC_ARRAY,
   GC_BLOCK,
   GC_BOX,
   GC_CARGO,
   GC_HASH,
   GC_STRUCT
} GC_KIND;

/* An array, an object is an array with a class */
struct ARR
{
   ITEM *items;
   int64_t len;
   size_t capacity;
   size_t refs;
   uint32_t classHandle;
};

/* The pairs keep the order of adding, slots is the index of the table: the position of a pair + 1, 0 when free */
struct HASH
{
   ITEM *keys;
   ITEM *values;
   size_t len;
   size_t capacity;
   size_t *slots;
   size_t slotCount;
   size_t refs;
   uint32_t flags;
   ITEM defaultValue;
};

/* A STRUCT: the fields follow the header in the C layout of its type */
struct STRUCT
{
   const STRUCT_TYPE *type;
   size_t refs;
   unsigned char fields[];
};

GC_NODE *gcRegister( void *value, size_t *refs, GC_KIND kind );
unsigned int gcPause( void );
void gcRestore( unsigned int *depth );
void ItemReplace( ITEM *destination, ITEM value );
double ItemAsDouble( const ITEM *item );
int64_t ItemAsInt64( const ITEM *item );

#endif /* PRIVATE_H */
