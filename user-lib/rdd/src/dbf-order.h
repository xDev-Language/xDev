/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev RDD
 * File......: dbf-order.h
 *
 */

#ifndef XDEV_DBF_ORDER_H
#define XDEV_DBF_ORDER_H

#include "dbf-internal.h"

struct DBF_INDEX_BAG
{
   DBF      area;
   ITEM     file;
   char    *path;
   size_t   references;
   uint32_t version;
   uint32_t cdxFreePage;
   int      cdx;
   int      compound;
   int      temporary;
   int      exclusive;
   size_t   readLocks;
   size_t   writeLocks;
   uint32_t ntxFreePage;
   uint32_t ntxNextPage;
   int      structural;
   int      lockMode;
   size_t   lockDepth;
   size_t   unbound;
   int      largeFile;
   int      initializing;
   int      cdxRebuild;
   void    *cdxPages;
};

enum
{
   NTX_PAGE_SIZE = 1024,
   DBF_KEY_SIZE = 256
};

typedef struct
{
   uint32_t      record;
   unsigned char value[DBF_KEY_SIZE];
} DBF_INDEX_KEY;

typedef struct
{
   DBF_INDEX_KEY   key;
   uint32_t        page;
   uint32_t        version;
   unsigned int    slot;
   uint32_t        path[64];
   unsigned int    slots[64];
   unsigned int    depth;
   int             valid;
   int             keyValid;
} DBF_INDEX_CURSOR;

typedef struct DBF_ORDER_PAGE
{
   struct DBF_ORDER_PAGE **children;
   unsigned char             *keys;
   uint32_t                   number;
   uint64_t                   total;
   int                        count;
} DBF_ORDER_PAGE;

struct DBF_ORDER
{
   DBF_ORDER         *next;
   DBF                area;
   DBF_INDEX_BAG     *bag;
   ITEM               block;
   ITEM               forBlock;
   ITEM               scopes[2];
   DBF_INDEX_KEY      scopeKeys[2];
   size_t             scopeLengths[2];
   DBF_ORDER_PAGE **pages;
   DBF_ORDER_PAGE    *root;
   size_t             pageCount;
   size_t             pageCapacity;
   size_t             stride;
   uint32_t           freePage;
   uint16_t           length;
   uint16_t           decimals;
   uint16_t           maximum;
   char               type;
   int                unique;
   int                userUnique;
   int                custom;
   int                partial;
   int template;
   int                multiKey;
   int                headerChanged;
   int                descending;
   /* Keys of type C compared byte by byte and not by the collation: the tag directory of a CDX bag */
   int                binary;
   /* Text keys of the file are in the order of bytes, written before the collation: dbfOrderOpen()
      builds the index again */
   int                stale;
   int                reversed;
   int                broken;
   int                changed;
   int                opening;
   int                sortRecords;
   char               name[31];
   char               diskName[11];
   char               expression[256];
   char               condition[256];
   uint32_t           ntxRoot;
   uint32_t           ntxHeader;
   uint32_t           ntxVersion;
   void              *ntxPages;
   uint32_t           cdxHeader;
   uint32_t           cdxRoot;
   DBF_INDEX_CURSOR   cursor;
   DBF_INDEX_KEY      oldKey;
   DBF_INDEX_KEY      newKey;
   int                oldIncluded;
   int                newIncluded;
   /* Results of OrdKeyCount() and OrdKeyNo(), valid while the bag version and generation stay;
      generation changes with the scope, the direction and the unique setting */
   uint64_t        generation;
   uint64_t        countCache;
   uint64_t        countGeneration;
   uint32_t        countVersion;
   int             countValid;
   DBF_INDEX_KEY   positionKey;
   uint64_t        positionCache;
   uint64_t        positionGeneration;
   uint32_t        positionVersion;
   int             positionValid;
};

void         dbfNtxDiscard( DBF_ORDER *index );
DBF_STATUS   dbfNtxDirectory( DBF_INDEX_BAG *bag, int force );
DBF_STATUS dbfNtxRelease( DBF_ORDER *index, uint32_t page, unsigned int depth );
DBF_STATUS dbfNtxFind( DBF_ORDER *index, const DBF_INDEX_KEY *key, size_t length, int records, int strict,
                       int backwards, DBF_INDEX_CURSOR *cursor );
DBF_STATUS dbfNtxStep( DBF_ORDER *index, DBF_INDEX_CURSOR *cursor, int backwards );
DBF_STATUS dbfNtxChange( DBF_ORDER *index, const DBF_INDEX_KEY *removed, const DBF_INDEX_KEY *added );
DBF_STATUS dbfNtxSync( DBF_ORDER *index );
DBF_STATUS dbfCdxSync( DBF_INDEX_BAG *bag );
DBF_STATUS dbfNtxLoad( DBF_ORDER *index, int force );
DBF_STATUS dbfCdxLoad( DBF_INDEX_BAG *bag, int force );
DBF_STATUS   dbfCdxChange( DBF_ORDER *index, const DBF_INDEX_KEY *removed, const DBF_INDEX_KEY *added );
void         dbfCdxDiscard( DBF_INDEX_BAG *bag );
DBF_STATUS   dbfCdxFind( DBF_ORDER *index, const DBF_INDEX_KEY *key, size_t length, int records, int strict,
                         int backwards, DBF_INDEX_CURSOR *cursor );
DBF_STATUS   dbfCdxStep( DBF_ORDER *index, DBF_INDEX_CURSOR *cursor, int backwards );
void         dbfOrderPagesClear( DBF_ORDER *index );
int          dbfOrderKeyAt( const DBF_ORDER *index, uint64_t rank, DBF_INDEX_KEY *key );
int          dbfOrderCompare( const DBF_ORDER *index, const DBF_INDEX_KEY *left, const DBF_INDEX_KEY *right,
                              size_t length, int records );

/* Weights of the characters U+0000..U+FFFF in the order of keys of type C (dbf-collation.c),
   computed from the Unicode Character Database; every character has its own weight */
extern const uint16_t dbfCollation[65536];

/* Mark of an index whose text keys are in the order of the collation: byte 551 of an NTX header,
   byte 92 of a CDX tag header. An index of text keys without it was built in the order of bytes */
#define DBF_COLLATION_UNICODE 1

#endif
