/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CURL
 * File......: internal-curl.c
 *
 */

#include "internal-curl.h"

#include <xdev/fileio.ch>
#include <stdio.h>
#include <string.h>

#if OS_WINDOWS
   #pragma comment( lib, "advapi32" )
   #pragma comment( lib, "bcrypt" )
   #pragma comment( lib, "crypt32" )
   #pragma comment( lib, "gdi32" )
   #pragma comment( lib, "iphlpapi" )
   #pragma comment( lib, "secur32" )
   #pragma comment( lib, "user32" )
   #pragma comment( lib, "wldap32" )
   #pragma comment( lib, "ws2_32" )
#else
   #pragma comment( lib, "pthread" )
   #pragma comment( lib, "dl" )
#endif

static int initialized = 0;

/* ---------------------------------------------------------------------------------------------
   Common
   --------------------------------------------------------------------------------------------- */

/* Append bytes to a buffer; the buffer doubles when it is full */
void curlAppend( CURL_BUF *buf, const char *text, size_t len )
{
   if( buf->len + len + 1 > buf->cap )
   {
      size_t cap = IIF( buf->cap == 0, 4096, buf->cap );

      while( buf->len + len + 1 > cap )
         cap *= 2;

      buf->data = ( char * )xrealloc( buf->data, cap );
      buf->cap = cap;
   }

   if( len > 0 )
      memcpy( buf->data + buf->len, text, len );

   buf->len += len;
   buf->data[buf->len] = '\0';
}

/* Release the memory of a buffer */
void curlBufFree( CURL_BUF *buf )
{
   if( buf->data != NULL )
      xfree( buf->data );

   buf->data = NULL;
   buf->len = 0;
   buf->cap = 0;
}

/* A new handle of the given kind, filled with zeros */
void *curlObjectNew( int kind, size_t size )
{
   CURL_HEAD *head = ( CURL_HEAD * )xgrabz( size );

   head->magic = CURL_MAGIC;
   head->kind = kind;

   return head;
}

/* Release a handle; its mark is cleared, so a later use is detected */
void curlObjectFree( void *object )
{
   ( ( CURL_HEAD * )object )->magic = 0;
   xfree( object );
}

/* The handle of the given kind in argument n, or NULL */
void *curlParam( CALL_CTX *ctx, int n, int kind )
{
   CURL_HEAD *head = IIF( ARG_ISPOINTER( ctx, n ), ( CURL_HEAD * )parptr( ctx, n ), NULL );

   return IIF( head != NULL && head->magic == CURL_MAGIC && head->kind == kind, head, NULL );
}

/* The string in argument n, or NULL */
const char *curlString( CALL_CTX *ctx, int n )
{
   return IIF( ARG_ISCHAR( ctx, n ), parc( ctx, n ), NULL );
}

/* The value of argument n; NIL when it is missing */
const ITEM *curlValue( CALL_CTX *ctx, int n )
{
   static const ITEM nil = ITEM_NIL_INIT;
   const ITEM *value = paritem( ctx, n );

   return IIF( value != NULL, value, &nil );
}

/* Return a new handle; NIL when it could not be created */
void curlRetObject( CALL_CTX *ctx, void *object )
{
   if( object != NULL )
      retptr( ctx, object );
}

/* Initialize libcurl once */
int curlGlobalInit( long flags )
{
   CURLcode code = CURLE_OK;

   if( !initialized )
   {
      code = curl_global_init( flags );
      initialized = code == CURLE_OK;
   }

   return ( int )code;
}

/* Release libcurl */
void curlGlobalCleanup( void )
{
   if( initialized )
      curl_global_cleanup();

   initialized = 0;
}

/* Transfers run inside this pair: a block called by libcurl stores its error,
   which is raised after libcurl has returned */
void curlBegin( void )
{
   callbackEnterDll();
}

/* The end of the pair started by curlBegin() */
void curlEnd( void )
{
   callbackLeaveDll();
   callbackRaisePending();
}

/* A libcurl list from the strings of an array; other elements are skipped */
struct curl_slist *curlSlist( const ITEM *array )
{
   struct curl_slist *list = NULL;
   int64_t count = IIF( array != NULL && IS_ARRAY( array ), ArrayLen( array ), 0 );
   int64_t i;

   for( i = 1; i <= count; i++ )
   {
      const ITEM *item = ArrayGetItemPtr( array, ( size_t )i );
      struct curl_slist *next;

      if( !IS_STRING( item ) )
         continue;

      next = curl_slist_append( list, ItemGetCPtr( item ) );
      if( next != NULL )
         list = next;
   }

   return list;
}

/* An array of strings from a libcurl list */
void curlArrayFromSlist( ITEM *result, const struct curl_slist *list )
{
   const struct curl_slist *node;
   size_t count = 0;

   for( node = list; node != NULL; node = node->next )
      count++;

   ArrayNew( result, ( int64_t )count );
   count = 0;

   for( node = list; node != NULL; node = node->next )
      ArraySetC( result, ++count, node->data );
}

/* ---------------------------------------------------------------------------------------------
   Easy callbacks
   --------------------------------------------------------------------------------------------- */

/* Received data: to the download file or to the memory buffer */
static size_t writeCallback( char *data, size_t size, size_t count, void *userData )
{
   CURL_EASY *easy = ( CURL_EASY * )userData;
   size_t len = size * count;

   if( easy->downloadFile != F_ERROR )
      return fsWrite( easy->downloadFile, data, len );

   curlAppend( &easy->buffer, data, len );

   return len;
}

/* Data to send: from the upload file or from the upload buffer */
static size_t readCallback( char *data, size_t size, size_t count, void *userData )
{
   CURL_EASY *easy = ( CURL_EASY * )userData;
   size_t len = size * count;

   if( easy->uploadFile != F_ERROR )
      return fsRead( easy->uploadFile, data, len );

   if( len > easy->upload.len - easy->uploadPos )
      len = easy->upload.len - easy->uploadPos;

   if( len > 0 )
      memcpy( data, easy->upload.data + easy->uploadPos, len );

   easy->uploadPos += len;

   return len;
}

/* Rewind the upload, e.g. when a redirect sends the data again */
static int seek( void *userData, curl_off_t offset, int origin )
{
   CURL_EASY *easy = ( CURL_EASY * )userData;

   if( origin != SEEK_SET )
      return CURL_SEEKFUNC_CANTSEEK;

   if( easy->uploadFile != F_ERROR )
   {
      if( fsSeek( easy->uploadFile, ( int64_t )offset, FS_SET ) != ( int64_t )offset )
         return CURL_SEEKFUNC_FAIL;

      return CURL_SEEKFUNC_OK;
   }

   if( offset < 0 || ( size_t )offset > easy->upload.len )
      return CURL_SEEKFUNC_FAIL;

   easy->uploadPos = ( size_t )offset;

   return CURL_SEEKFUNC_OK;
}

/* Evaluate the block in the first argument with the other arguments */
static void blockCall( CALL_CTX *ctx )
{
   evalBlock( ctx, ctx->result, ctx->args[0].value, ctx->argc - 1, ctx->args + 1 );
}

/* Progress of the transfer: calls the block; .T. or an error in the block stops the transfer */
static int progress( void *userData, curl_off_t dlTotal, curl_off_t dlNow, curl_off_t ulTotal, curl_off_t ulNow )
{
   CURL_EASY *easy = ( CURL_EASY * )userData;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM values[4] = { ITEM_NIL_INIT, ITEM_NIL_INIT, ITEM_NIL_INIT, ITEM_NIL_INIT };
   ARG args[5];

   ItemPutNInt( &values[0], ( int64_t )dlTotal );
   ItemPutNInt( &values[1], ( int64_t )dlNow );
   ItemPutNInt( &values[2], ( int64_t )ulTotal );
   ItemPutNInt( &values[3], ( int64_t )ulNow );

   args[0] = ( ARG ){ &easy->progress, 0 };
   args[1] = ( ARG ){ &values[0], 0 };
   args[2] = ( ARG ){ &values[1], 0 };
   args[3] = ( ARG ){ &values[2], 0 };
   args[4] = ( ARG ){ &values[3], 0 };

   if( !callbackInvoke( blockCall, &result, 5, args ) )
      return 1;

   return IIF( IS_LOGICAL( &result ) && ItemGetL( &result ), 1, 0 );
}

/* Verbose trace: calls the block with the type and the text */
static int debug( CURL *curl, curl_infotype type, char *data, size_t size, void *userData )
{
   CURL_EASY *easy = ( CURL_EASY * )userData;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM kind = ITEM_NIL_INIT;
   ARG args[3];

   UNUSED( curl );

   ItemPutNI( &kind, ( int )type );
   ItemPutCL( &text, data, size );

   args[0] = ( ARG ){ &easy->debug, 0 };
   args[1] = ( ARG ){ &kind, 0 };
   args[2] = ( ARG ){ &text, 0 };

   callbackInvoke( blockCall, &result, 3, args );

   return 0;
}

/* Connect the callbacks of a handle */
static void easySetup( CURL_EASY *easy )
{
   CURL *curl = easy->curl;

   curl_easy_setopt( curl, CURLOPT_WRITEFUNCTION, writeCallback );
   curl_easy_setopt( curl, CURLOPT_WRITEDATA, easy );
   curl_easy_setopt( curl, CURLOPT_READFUNCTION, readCallback );
   curl_easy_setopt( curl, CURLOPT_READDATA, easy );
   curl_easy_setopt( curl, CURLOPT_SEEKFUNCTION, seek );
   curl_easy_setopt( curl, CURLOPT_SEEKDATA, easy );
   curl_easy_setopt( curl, CURLOPT_XFERINFOFUNCTION, progress );
   curl_easy_setopt( curl, CURLOPT_XFERINFODATA, easy );
   curl_easy_setopt( curl, CURLOPT_NOPROGRESS, IIF( IS_BLOCK( &easy->progress ), 0L, 1L ) );
   curl_easy_setopt( curl, CURLOPT_DEBUGFUNCTION, debug );
   curl_easy_setopt( curl, CURLOPT_DEBUGDATA, easy );
#if OS_WINDOWS
   curl_easy_setopt( curl, CURLOPT_SSL_OPTIONS, ( long )CURLSSLOPT_NATIVE_CA );
#endif
}

/* ---------------------------------------------------------------------------------------------
   Easy handle
   --------------------------------------------------------------------------------------------- */

/* Close the download and upload files */
static void closeFiles( CURL_EASY *easy )
{
   if( easy->downloadFile != F_ERROR )
      fsClose( easy->downloadFile );

   if( easy->uploadFile != F_ERROR )
      fsClose( easy->uploadFile );

   easy->downloadFile = F_ERROR;
   easy->uploadFile = F_ERROR;
}

/* Release the kept lists */
static void freeSlists( CURL_EASY *easy )
{
   size_t i;

   for( i = 0; i < easy->slistCount; i++ )
      curl_slist_free_all( easy->slists[i].list );

   easy->slistCount = 0;
}

/* Keep the list of an option; a new list replaces the old one, NULL removes it */
static void keepSlist( CURL_EASY *easy, CURLoption option, struct curl_slist *list )
{
   size_t i;

   for( i = 0; i < easy->slistCount && easy->slists[i].option != option; i++ )
      ;

   if( i < easy->slistCount )
   {
      curl_slist_free_all( easy->slists[i].list );

      if( list == NULL )
      {
         easy->slists[i] = easy->slists[--easy->slistCount];
         return;
      }
   }
   else if( list == NULL )
      return;
   else
   {
      if( easy->slistCount == easy->slistCap )
      {
         easy->slistCap = IIF( easy->slistCap == 0, 4, easy->slistCap * 2 );
         easy->slists = ( CURL_SLIST * )xreallocArray( easy->slists, easy->slistCap, sizeof( CURL_SLIST ) );
      }

      easy->slists[easy->slistCount++].option = option;
   }

   easy->slists[i].list = list;
}

/* A new easy handle for a libcurl handle */
CURL_EASY *curlEasyNew( CURL *curl )
{
   CURL_EASY *easy = ( CURL_EASY * )curlObjectNew( CURL_KIND_EASY, sizeof( CURL_EASY ) );

   easy->curl = curl;
   easy->downloadFile = F_ERROR;
   easy->uploadFile = F_ERROR;
   easy->progress = ( ITEM )ITEM_NIL_INIT;
   easy->debug = ( ITEM )ITEM_NIL_INIT;

   easySetup( easy );

   return easy;
}

/* A copy of a handle with its options, blocks, upload data and lists; files are not copied */
CURL_EASY *curlEasyDup( const CURL_EASY *source )
{
   CURL *curl = curl_easy_duphandle( source->curl );
   CURL_EASY *easy;
   size_t i;

   if( curl == NULL )
      return NULL;

   easy = curlEasyNew( curl );

   ItemCopy( &easy->progress, &source->progress );
   ItemCopy( &easy->debug, &source->debug );
   curlAppend( &easy->upload, source->upload.data, source->upload.len );
   easySetup( easy );

   for( i = 0; i < source->slistCount; i++ )
   {
      struct curl_slist *copy = NULL;
      const struct curl_slist *node;

      for( node = source->slists[i].list; node != NULL; node = node->next )
         copy = curl_slist_append( copy, node->data );

      curl_easy_setopt( curl, source->slists[i].option, copy );
      keepSlist( easy, source->slists[i].option, copy );
   }

   return easy;
}

/* Release a handle; it leaves its multi handle first */
void curlEasyFree( CURL_EASY *easy )
{
   if( easy->multi != NULL )
      curlMultiRemove( easy->multi, easy );

   curl_easy_cleanup( easy->curl );

   closeFiles( easy );
   freeSlists( easy );

   if( easy->slists != NULL )
      xfree( easy->slists );

   curlBufFree( &easy->buffer );
   curlBufFree( &easy->upload );
   ItemClear( &easy->progress );
   ItemClear( &easy->debug );
   curlObjectFree( easy );
}

/* Restore the defaults; files, blocks, buffers and lists are released */
void curlEasyReset( CURL_EASY *easy )
{
   curl_easy_reset( easy->curl );

   closeFiles( easy );
   freeSlists( easy );
   curlBufFree( &easy->buffer );
   curlBufFree( &easy->upload );
   easy->uploadPos = 0;
   ItemClear( &easy->progress );
   ItemClear( &easy->debug );

   easySetup( easy );
}

/* Before a transfer: empty the buffer and rewind the upload */
void curlEasyPrepare( CURL_EASY *easy )
{
   easy->buffer.len = 0;
   easy->uploadPos = 0;

   if( easy->uploadFile != F_ERROR )
      fsSeek( easy->uploadFile, 0, FS_SET );
}

/* The libcurl handle inside a handle value, or NULL */
static void *objectHandle( const ITEM *value )
{
   CURL_HEAD *head = IIF( IS_POINTER( value ), ( CURL_HEAD * )ItemGetPtr( value ), NULL );

   if( head == NULL || head->magic != CURL_MAGIC )
      return NULL;

   switch( head->kind )
   {
   case CURL_KIND_EASY: return ( ( CURL_EASY * )head )->curl;
   case CURL_KIND_SHARE: return ( ( CURL_SHARE * )head )->share;
   case CURL_KIND_URL: return ( ( CURL_URL_HANDLE * )head )->url;
   case CURL_KIND_MIME: return ( ( CURL_MIME * )head )->mime;
   }

   return NULL;
}

/* Set an option; the type of the option decides how the value is passed */
CURLcode curlEasySetopt( CURL_EASY *easy, CURLoption option, const ITEM *value )
{
   const struct curl_easyoption *info = curl_easy_option_by_id( option );
   CURL *curl = easy->curl;
   int text = IS_STRING( value );

   if( info == NULL )
      return CURLE_UNKNOWN_OPTION;

   /* libcurl declares the request body as an object because it may be binary; it is always copied */
   if( option == CURLOPT_POSTFIELDS || option == CURLOPT_COPYPOSTFIELDS )
   {
      if( !text )
         return curl_easy_setopt( curl, CURLOPT_POSTFIELDS, NULL );

      curl_easy_setopt( curl, CURLOPT_POSTFIELDSIZE_LARGE, ( curl_off_t )ItemGetCLen( value ) );

      return curl_easy_setopt( curl, CURLOPT_COPYPOSTFIELDS, ItemGetCPtr( value ) );
   }

   switch( info->type )
   {
   case CURLOT_LONG:
   case CURLOT_VALUES:
   {
      long number = ( long )ItemGetNInt( value );

      if( IS_LOGICAL( value ) )
         number = ( long )ItemGetL( value );

      return curl_easy_setopt( curl, option, number );
   }
   case CURLOT_OFF_T:
      return curl_easy_setopt( curl, option, ( curl_off_t )ItemGetNInt( value ) );

   case CURLOT_STRING:
      return curl_easy_setopt( curl, option, IIF( text, ItemGetCPtr( value ), NULL ) );

   case CURLOT_SLIST:
   {
      struct curl_slist *list = curlSlist( value );
      CURLcode code = curl_easy_setopt( curl, option, list );

      if( code == CURLE_OK )
         keepSlist( easy, option, list );
      else if( list != NULL )
         curl_slist_free_all( list );

      return code;
   }
   case CURLOT_BLOB:
   {
      struct curl_blob blob;

      if( !text )
         return curl_easy_setopt( curl, option, NULL );

      blob.data = ( void * )ItemGetCPtr( value );
      blob.len = ItemGetCLen( value );
      blob.flags = CURL_BLOB_COPY;

      return curl_easy_setopt( curl, option, &blob );
   }
   case CURLOT_OBJECT:
   {
      void *handle = objectHandle( value );

      if( handle == NULL && !IS_NIL( value ) )
         return CURLE_BAD_FUNCTION_ARGUMENT;

      return curl_easy_setopt( curl, option, handle );
   }
   case CURLOT_CBPTR:
   case CURLOT_FUNCTION:
      break;
   }

   return CURLE_BAD_FUNCTION_ARGUMENT;
}

/* CURLINFO_CERTINFO as an array with one array of strings for each certificate */
static void certinfoArray( ITEM *result, const struct curl_certinfo *certinfo )
{
   int i;

   ArrayNew( result, IIF( certinfo != NULL, certinfo->num_of_certs, 0 ) );

   for( i = 0; certinfo != NULL && i < certinfo->num_of_certs; i++ )
   {
      ITEM cert __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      curlArrayFromSlist( &cert, certinfo->certinfo[i] );
      ArraySet( result, ( size_t )i + 1, &cert );
   }
}

/* Read information; the type of the information decides the type of the result */
CURLcode curlEasyGetinfo( CURL_EASY *easy, CURLINFO info, ITEM *result )
{
   CURL *curl = easy->curl;
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   switch( info & CURLINFO_TYPEMASK )
   {
   case CURLINFO_STRING:
   {
      char *value = NULL;

      code = curl_easy_getinfo( curl, info, &value );
      if( code == CURLE_OK && value != NULL )
         ItemPutC( result, value );

      break;
   }
   case CURLINFO_LONG:
   {
      long value = 0;

      code = curl_easy_getinfo( curl, info, &value );
      if( code == CURLE_OK )
         ItemPutNInt( result, value );

      break;
   }
   case CURLINFO_DOUBLE:
   {
      double value = 0;

      code = curl_easy_getinfo( curl, info, &value );
      if( code == CURLE_OK )
         ItemPutND( result, value );

      break;
   }
   case CURLINFO_OFF_T:
   {
      curl_off_t value = 0;

      code = curl_easy_getinfo( curl, info, &value );
      if( code == CURLE_OK )
         ItemPutNInt( result, ( int64_t )value );

      break;
   }
   case CURLINFO_SOCKET:
   {
      curl_socket_t value = CURL_SOCKET_BAD;

      code = curl_easy_getinfo( curl, info, &value );
      if( code == CURLE_OK )
         ItemPutNInt( result, ( int64_t )value );

      break;
   }
   case CURLINFO_SLIST:
      if( info == CURLINFO_CERTINFO )
      {
         struct curl_certinfo *value = NULL;

         code = curl_easy_getinfo( curl, info, &value );
         if( code == CURLE_OK )
            certinfoArray( result, value );
      }
      else if( info != ( CURLINFO )( CURLINFO_PTR + 43 ) && info != CURLINFO_TLS_SSL_PTR )
      {
         struct curl_slist *value = NULL;

         code = curl_easy_getinfo( curl, info, &value );
         if( code == CURLE_OK )
         {
            curlArrayFromSlist( result, value );
            curl_slist_free_all( value );
         }
      }

      break;
   }

   return code;
}

/* Received data goes to a file; NULL closes it and returns to the memory buffer */
int curlEasyDownload( CURL_EASY *easy, const char *path )
{
   if( easy->downloadFile != F_ERROR )
      fsClose( easy->downloadFile );

   easy->downloadFile = IIF( path != NULL, fsCreate( path, FC_NORMAL ), F_ERROR );

   return path == NULL || easy->downloadFile != F_ERROR;
}

/* Data to upload from memory or from a file; its size goes to CURLOPT_INFILESIZE_LARGE */
int curlEasyUpload( CURL_EASY *easy, const char *data, size_t len, const char *path )
{
   curl_off_t size = -1;

   if( easy->uploadFile != F_ERROR )
      fsClose( easy->uploadFile );

   easy->uploadFile = F_ERROR;
   easy->uploadPos = 0;
   curlBufFree( &easy->upload );

   if( path != NULL )
   {
      easy->uploadFile = fsOpen( path, FO_READ | FO_DENYNONE );
      if( easy->uploadFile == F_ERROR )
         return 0;

      size = ( curl_off_t )fsSeek( easy->uploadFile, 0, FS_END );
      fsSeek( easy->uploadFile, 0, FS_SET );
   }
   else if( data != NULL )
   {
      curlAppend( &easy->upload, data, len );
      size = ( curl_off_t )len;
   }

   curl_easy_setopt( easy->curl, CURLOPT_INFILESIZE_LARGE, size );

   return 1;
}

/* Set or remove the progress block */
void curlEasyProgress( CURL_EASY *easy, const ITEM *block )
{
   ItemClear( &easy->progress );

   if( block != NULL && IS_BLOCK( block ) )
      ItemCopy( &easy->progress, block );

   curl_easy_setopt( easy->curl, CURLOPT_NOPROGRESS, IIF( IS_BLOCK( &easy->progress ), 0L, 1L ) );
}

/* Set or remove the trace block; CURLOPT_VERBOSE follows it */
void curlEasyDebug( CURL_EASY *easy, const ITEM *block )
{
   ItemClear( &easy->debug );

   if( block != NULL && IS_BLOCK( block ) )
      ItemCopy( &easy->debug, block );

   curl_easy_setopt( easy->curl, CURLOPT_VERBOSE, IIF( IS_BLOCK( &easy->debug ), 1L, 0L ) );
}

/* ---------------------------------------------------------------------------------------------
   Multi handle
   --------------------------------------------------------------------------------------------- */

/* A new multi handle for a libcurl handle */
CURL_MULTI *curlMultiNew( CURLM *handle )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlObjectNew( CURL_KIND_MULTI, sizeof( CURL_MULTI ) );

   multi->multi = handle;

   return multi;
}

/* Release a multi handle; its transfers are removed first */
void curlMultiFree( CURL_MULTI *multi )
{
   while( multi->count > 0 )
      curlMultiRemove( multi, multi->easies[multi->count - 1] );

   curl_multi_cleanup( multi->multi );

   if( multi->easies != NULL )
      xfree( multi->easies );

   curlObjectFree( multi );
}

/* Add a transfer; a handle can be in one multi handle only */
CURLMcode curlMultiAdd( CURL_MULTI *multi, CURL_EASY *easy )
{
   CURLMcode code;

   if( easy->multi != NULL )
      return CURLM_ADDED_ALREADY;

   curlEasyPrepare( easy );

   code = curl_multi_add_handle( multi->multi, easy->curl );
   if( code != CURLM_OK )
      return code;

   if( multi->count == multi->cap )
   {
      multi->cap = IIF( multi->cap == 0, 8, multi->cap * 2 );
      multi->easies = ( CURL_EASY ** )xreallocArray( multi->easies, multi->cap, sizeof( CURL_EASY * ) );
   }

   multi->easies[multi->count++] = easy;
   easy->multi = multi;

   return CURLM_OK;
}

/* Remove a transfer */
CURLMcode curlMultiRemove( CURL_MULTI *multi, CURL_EASY *easy )
{
   size_t i;

   if( easy->multi != multi )
      return CURLM_BAD_EASY_HANDLE;

   for( i = 0; i < multi->count && multi->easies[i] != easy; i++ )
      ;

   multi->easies[i] = multi->easies[--multi->count];
   easy->multi = NULL;

   return curl_multi_remove_handle( multi->multi, easy->curl );
}

/* The easy handle of a libcurl handle in the multi handle, or NULL */
CURL_EASY *curlMultiFind( const CURL_MULTI *multi, CURL *curl )
{
   size_t i;

   for( i = 0; i < multi->count; i++ )
   {
      if( multi->easies[i]->curl == curl )
         return multi->easies[i];
   }

   return NULL;
}

/* Set a numeric option */
CURLMcode curlMultiSetopt( CURL_MULTI *multi, CURLMoption option, const ITEM *value )
{
   if( option < CURLOPTTYPE_OBJECTPOINT )
   {
      long number = ( long )ItemGetNInt( value );

      if( IS_LOGICAL( value ) )
         number = ( long )ItemGetL( value );

      return curl_multi_setopt( multi->multi, option, number );
   }

   if( option >= CURLOPTTYPE_OFF_T && option < CURLOPTTYPE_BLOB )
      return curl_multi_setopt( multi->multi, option, ( curl_off_t )ItemGetNInt( value ) );

   return CURLM_UNKNOWN_OPTION;
}

/* ---------------------------------------------------------------------------------------------
   MIME
   --------------------------------------------------------------------------------------------- */

/* A new form for a libcurl form */
CURL_MIME *curlMimeNew( curl_mime *handle )
{
   CURL_MIME *mime = ( CURL_MIME * )curlObjectNew( CURL_KIND_MIME, sizeof( CURL_MIME ) );

   mime->mime = handle;

   return mime;
}

/* Release a form and its parts; an attached form belongs to its part, only the handle goes */
void curlMimeFree( CURL_MIME *mime )
{
   size_t i;

   for( i = 0; i < mime->count; i++ )
      curlObjectFree( mime->parts[i] );

   if( mime->parts != NULL )
      xfree( mime->parts );

   if( !mime->attached )
      curl_mime_free( mime->mime );

   curlObjectFree( mime );
}

/* Add a part to a form, or NULL */
CURL_PART *curlMimeAddPart( CURL_MIME *mime )
{
   curl_mimepart *handle = curl_mime_addpart( mime->mime );
   CURL_PART *part;

   if( handle == NULL )
      return NULL;

   if( mime->count == mime->cap )
   {
      mime->cap = IIF( mime->cap == 0, 4, mime->cap * 2 );
      mime->parts = ( CURL_PART ** )xreallocArray( mime->parts, mime->cap, sizeof( CURL_PART * ) );
   }

   part = ( CURL_PART * )curlObjectNew( CURL_KIND_PART, sizeof( CURL_PART ) );
   part->part = handle;

   mime->parts[mime->count++] = part;

   return part;
}

/* The libcurl part in argument n, or NULL */
curl_mimepart *curlPart( CALL_CTX *ctx, int n )
{
   CURL_PART *part = ( CURL_PART * )curlParam( ctx, n, CURL_KIND_PART );

   return IIF( part != NULL, part->part, NULL );
}
