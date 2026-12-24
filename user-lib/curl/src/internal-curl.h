/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CURL
 * File......: internal-curl.h
 *
 */

#ifndef INTERNAL_CURL_H
#define INTERNAL_CURL_H

#include "platform.h"
#include "internal.h"

#include <curl/curl.h>

/* ---------------------------------------------------------------------------------------------
   Handles
   --------------------------------------------------------------------------------------------- */

/* Marks a valid handle; a released handle has 0 */
#define CURL_MAGIC 0x4355524Cu

typedef enum
{
   CURL_KIND_EASY = 1,
   CURL_KIND_MULTI,
   CURL_KIND_SHARE,
   CURL_KIND_URL,
   CURL_KIND_MIME,
   CURL_KIND_PART
} CURL_KIND;

/* The start of every handle */
typedef struct
{
   uint32_t magic;
   int kind;
} CURL_HEAD;

/* A growing memory buffer, always ended with '\0' */
typedef struct
{
   char *data;
   size_t len;
   size_t cap;
} CURL_BUF;

/* A list option kept by the handle until libcurl no longer needs it */
typedef struct
{
   CURLoption option;
   struct curl_slist *list;
} CURL_SLIST;

typedef struct CURL_MULTI CURL_MULTI;

/* Easy handle: one transfer */
typedef struct
{
   CURL_HEAD head;
   CURL *curl;
   CURL_MULTI *multi;
   CURL_BUF buffer;
   int64_t downloadFile;
   int64_t uploadFile;
   CURL_BUF upload;
   size_t uploadPos;
   ITEM progress;
   ITEM debug;
   CURL_SLIST *slists;
   size_t slistCount;
   size_t slistCap;
} CURL_EASY;

/* Multi handle: many transfers at the same time */
struct CURL_MULTI
{
   CURL_HEAD head;
   CURLM *multi;
   CURL_EASY **easies;
   size_t count;
   size_t cap;
};

/* Share handle */
typedef struct
{
   CURL_HEAD head;
   CURLSH *share;
} CURL_SHARE;

/* URL handle */
typedef struct
{
   CURL_HEAD head;
   CURLU *url;
} CURL_URL_HANDLE;

typedef struct CURL_PART CURL_PART;

/* Multipart form; attached when it became the content of a part */
typedef struct
{
   CURL_HEAD head;
   curl_mime *mime;
   int attached;
   CURL_PART **parts;
   size_t count;
   size_t cap;
} CURL_MIME;

/* Part of a multipart form */
struct CURL_PART
{
   CURL_HEAD head;
   curl_mimepart *part;
};

/* ---------------------------------------------------------------------------------------------
   Common
   --------------------------------------------------------------------------------------------- */

void curlAppend( CURL_BUF *buf, const char *text, size_t len );
void curlBufFree( CURL_BUF *buf );
void *curlObjectNew( int kind, size_t size );
void curlObjectFree( void *object );
void *curlParam( CALL_CTX *ctx, int n, int kind );
const char *curlString( CALL_CTX *ctx, int n );
const ITEM *curlValue( CALL_CTX *ctx, int n );
void curlRetObject( CALL_CTX *ctx, void *object );
int curlGlobalInit( long flags );
void curlGlobalCleanup( void );
void curlBegin( void );
void curlEnd( void );
struct curl_slist *curlSlist( const ITEM *array );
void curlArrayFromSlist( ITEM *result, const struct curl_slist *list );

/* ---------------------------------------------------------------------------------------------
   Easy handle
   --------------------------------------------------------------------------------------------- */

CURL_EASY *curlEasyNew( CURL *curl );
CURL_EASY *curlEasyDup( const CURL_EASY *source );
void curlEasyFree( CURL_EASY *easy );
void curlEasyReset( CURL_EASY *easy );
void curlEasyPrepare( CURL_EASY *easy );
CURLcode curlEasySetopt( CURL_EASY *easy, CURLoption option, const ITEM *value );
CURLcode curlEasyGetinfo( CURL_EASY *easy, CURLINFO info, ITEM *result );
int curlEasyDownload( CURL_EASY *easy, const char *path );
int curlEasyUpload( CURL_EASY *easy, const char *data, size_t len, const char *path );
void curlEasyProgress( CURL_EASY *easy, const ITEM *block );
void curlEasyDebug( CURL_EASY *easy, const ITEM *block );

/* ---------------------------------------------------------------------------------------------
   Multi handle
   --------------------------------------------------------------------------------------------- */

CURL_MULTI *curlMultiNew( CURLM *multi );
void curlMultiFree( CURL_MULTI *multi );
CURLMcode curlMultiAdd( CURL_MULTI *multi, CURL_EASY *easy );
CURLMcode curlMultiRemove( CURL_MULTI *multi, CURL_EASY *easy );
CURL_EASY *curlMultiFind( const CURL_MULTI *multi, CURL *curl );
CURLMcode curlMultiSetopt( CURL_MULTI *multi, CURLMoption option, const ITEM *value );

/* ---------------------------------------------------------------------------------------------
   MIME
   --------------------------------------------------------------------------------------------- */

CURL_MIME *curlMimeNew( curl_mime *mime );
void curlMimeFree( CURL_MIME *mime );
CURL_PART *curlMimeAddPart( CURL_MIME *mime );
curl_mimepart *curlPart( CALL_CTX *ctx, int n );

#endif
