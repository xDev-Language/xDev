/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CURL
 * File......: curl-api.c
 *
 */

#include "internal-curl.h"

/* ---------------------------------------------------------------------------------------------
   Library
   --------------------------------------------------------------------------------------------- */

// Initialize libcurl; the other functions do it on first use with CURL_GLOBAL_DEFAULT
// curl_global_init( [nFlags] ) --> nCode
FUNC( CURL_GLOBAL_INIT )
{
   long flags = IIF( ARG_ISNUM( ctx, 1 ), parnl( ctx, 1 ), CURL_GLOBAL_DEFAULT );

   retni( ctx, curlGlobalInit( flags ) );
}

// Release libcurl after all handles are cleaned up
// curl_global_cleanup( ) --> NIL
FUNC( CURL_GLOBAL_CLEANUP )
{
   curlGlobalCleanup();
}

// Version text of libcurl and its libraries
// curl_version( ) --> cVersion
FUNC( CURL_VERSION )
{
   retc( ctx, curl_version() );
}

// Version details: { cVersion, nVersionNum, cHost, nFeatures, cSslVersion, cLibzVersion, aProtocols,
// cLibsshVersion, cNghttp2Version, cZstdVersion }
// curl_version_info( ) --> aInfo
FUNC( CURL_VERSION_INFO )
{
   const curl_version_info_data *info = curl_version_info( CURLVERSION_NOW );
   ITEM *array = ItemArrayNew( 10 );
   ITEM protocols __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   size_t count = 0;

   while( info->protocols[count] != NULL )
      count++;

   ArrayNew( &protocols, ( int64_t )count );
   for( count = 0; info->protocols[count] != NULL; count++ )
      ArraySetC( &protocols, count + 1, info->protocols[count] );

   ArraySetC( array, 1, info->version );
   ArraySet( array, 2, ItemPutNInt( &( ITEM )ITEM_NIL_INIT, info->version_num ) );
   ArraySetC( array, 3, info->host );
   ArraySet( array, 4, ItemPutNInt( &( ITEM )ITEM_NIL_INIT, info->features ) );
   ArraySetC( array, 5, IIF( info->ssl_version != NULL, info->ssl_version, "" ) );
   ArraySetC( array, 6, IIF( info->libz_version != NULL, info->libz_version, "" ) );
   ArraySet( array, 7, &protocols );
   ArraySetC( array, 8, IIF( info->libssh_version != NULL, info->libssh_version, "" ) );
   ArraySetC( array, 9, IIF( info->nghttp2_version != NULL, info->nghttp2_version, "" ) );
   ArraySetC( array, 10, IIF( info->zstd_version != NULL, info->zstd_version, "" ) );

   ItemReturn( ctx, array );
   ItemRelease( array );
}

// Parse a date in one of the formats of HTTP, mail and news; -1 when it is not a date
// curl_getdate( cDate ) --> nUnixTime
FUNC( CURL_GETDATE )
{
   retnll( ctx, IIF( ARG_ISCHAR( ctx, 1 ), ( long long )curl_getdate( parc( ctx, 1 ), NULL ), -1 ) );
}

// Text of an error code of the easy interface
// curl_easy_strerror( nCode ) --> cMessage
FUNC( CURL_EASY_STRERROR )
{
   retc( ctx, curl_easy_strerror( ( CURLcode )parni( ctx, 1 ) ) );
}

// Text of an error code of the multi interface
// curl_multi_strerror( nCode ) --> cMessage
FUNC( CURL_MULTI_STRERROR )
{
   retc( ctx, curl_multi_strerror( ( CURLMcode )parni( ctx, 1 ) ) );
}

// Text of an error code of the share interface
// curl_share_strerror( nCode ) --> cMessage
FUNC( CURL_SHARE_STRERROR )
{
   retc( ctx, curl_share_strerror( ( CURLSHcode )parni( ctx, 1 ) ) );
}

// Text of an error code of the URL interface
// curl_url_strerror( nCode ) --> cMessage
FUNC( CURL_URL_STRERROR )
{
   retc( ctx, curl_url_strerror( ( CURLUcode )parni( ctx, 1 ) ) );
}

/* ---------------------------------------------------------------------------------------------
   Easy interface
   --------------------------------------------------------------------------------------------- */

// Create a transfer handle; received data goes to a memory buffer (curl_easy_buffer()) unless
// curl_easy_download() names a file
// curl_easy_init( ) --> pCurl | NIL
FUNC( CURL_EASY_INIT )
{
   CURL *curl = IIF( curlGlobalInit( CURL_GLOBAL_DEFAULT ) == CURLE_OK, curl_easy_init(), NULL );

   if( curl != NULL )
      retptr( ctx, curlEasyNew( curl ) );
}

// Release the handle
// curl_easy_cleanup( pCurl ) --> NIL
FUNC( CURL_EASY_CLEANUP )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   if( easy != NULL )
      curlEasyFree( easy );
}

// Copy a handle with its options, blocks and upload data; files are not copied
// curl_easy_duphandle( pCurl ) --> pCurl | NIL
FUNC( CURL_EASY_DUPHANDLE )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   if( easy != NULL )
      curlRetObject( ctx, curlEasyDup( easy ) );
}

// Restore all options to their defaults; files, blocks and buffers are released
// curl_easy_reset( pCurl ) --> NIL
FUNC( CURL_EASY_RESET )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   if( easy != NULL )
      curlEasyReset( easy );
}

// Set an option: CURLOPT_* from curl.ch; a number or logical for numeric options, a string for
// texts and binary data, an array of strings for lists, a handle for CURLOPT_SHARE, CURLOPT_MIMEPOST,
// CURLOPT_CURLU and CURLOPT_STREAM_DEPENDS; NIL restores the default
// curl_easy_setopt( pCurl, nOption, xValue ) --> nCode
FUNC( CURL_EASY_SETOPT )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( easy != NULL && ARG_ISNUM( ctx, 2 ) )
      code = curlEasySetopt( easy, ( CURLoption )parni( ctx, 2 ), curlValue( ctx, 3 ) );

   retni( ctx, ( int )code );
}

// Read information about the last transfer: CURLINFO_* from curl.ch; lists come as arrays,
// CURLINFO_CERTINFO as an array of arrays; NIL when it is not available
// curl_easy_getinfo( pCurl, nInfo, [@nCode] ) --> xValue
FUNC( CURL_EASY_GETINFO )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( easy != NULL && ARG_ISNUM( ctx, 2 ) )
      code = curlEasyGetinfo( easy, ( CURLINFO )parni( ctx, 2 ), &result );

   storni( ctx, ( int )code, 3 );
   ItemReturn( ctx, &result );
}

// Run the transfer and wait until it ends
// curl_easy_perform( pCurl ) --> nCode
FUNC( CURL_EASY_PERFORM )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   CURLcode code;

   if( easy == NULL )
   {
      retni( ctx, CURLE_BAD_FUNCTION_ARGUMENT );
      return;
   }

   curlEasyPrepare( easy );
   curlBegin();
   code = curl_easy_perform( easy->curl );
   curlEnd();

   retni( ctx, ( int )code );
}

// Pause or resume a transfer: CURLPAUSE_* from curl.ch
// curl_easy_pause( pCurl, nMask ) --> nCode
FUNC( CURL_EASY_PAUSE )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( easy != NULL )
   {
      curlBegin();
      code = curl_easy_pause( easy->curl, parni( ctx, 2 ) );
      curlEnd();
   }

   retni( ctx, ( int )code );
}

// Keep the connection of the handle alive
// curl_easy_upkeep( pCurl ) --> nCode
FUNC( CURL_EASY_UPKEEP )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( easy != NULL )
   {
      curlBegin();
      code = curl_easy_upkeep( easy->curl );
      curlEnd();
   }

   retni( ctx, ( int )code );
}

// Send raw data on a connection opened with CURLOPT_CONNECT_ONLY
// curl_easy_send( pCurl, cData, [@nSent] ) --> nCode
FUNC( CURL_EASY_SEND )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;
   size_t sent = 0;

   if( easy != NULL && ARG_ISCHAR( ctx, 2 ) )
      code = curl_easy_send( easy->curl, parc( ctx, 2 ), parclen( ctx, 2 ), &sent );

   stornll( ctx, ( long long )sent, 3 );
   retni( ctx, ( int )code );
}

// Receive raw data on a connection opened with CURLOPT_CONNECT_ONLY (64 KB at most by default)
// curl_easy_recv( pCurl, @cData, [nMax] ) --> nCode
FUNC( CURL_EASY_RECV )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   size_t max = IIF( ARG_ISNUM( ctx, 3 ) && parnl( ctx, 3 ) > 0, ( size_t )parnl( ctx, 3 ), 65536 );
   size_t received = 0;
   char *data;
   CURLcode code;

   /* The data goes back only through @cData: without it the buffer would have no owner */
   if( easy == NULL || !ARG_ISBYREF( ctx, 2 ) )
   {
      retni( ctx, CURLE_BAD_FUNCTION_ARGUMENT );
      return;
   }

   data = ( char * )xgrab( max + 1 );
   code = curl_easy_recv( easy->curl, data, max, &received );
   data[received] = '\0';

   storclen_buffer( ctx, data, received, 2 );
   retni( ctx, ( int )code );
}

// Encode text for use in a URL
// curl_easy_escape( pCurl, cText ) --> cEscaped
FUNC( CURL_EASY_ESCAPE )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   char *value = NULL;

   if( easy != NULL && ARG_ISCHAR( ctx, 2 ) )
      value = curl_easy_escape( easy->curl, parc( ctx, 2 ), ( int )parclen( ctx, 2 ) );

   retc( ctx, IIF( value != NULL, value, "" ) );
   curl_free( value );
}

// Decode text encoded for a URL
// curl_easy_unescape( pCurl, cText ) --> cText
FUNC( CURL_EASY_UNESCAPE )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   char *value = NULL;
   int len = 0;

   if( easy != NULL && ARG_ISCHAR( ctx, 2 ) )
      value = curl_easy_unescape( easy->curl, parc( ctx, 2 ), ( int )parclen( ctx, 2 ), &len );

   retclen( ctx, IIF( value != NULL, value, "" ), ( size_t )len );
   curl_free( value );
}

// Header of the last response; nIndex counts headers with the same name from 1, nOrigin is
// CURLH_* (default CURLH_HEADER), nRequest -1 is the last request of a redirect chain
// curl_easy_header( pCurl, cName, [nIndex], [nOrigin], [nRequest] ) --> cValue | NIL
FUNC( CURL_EASY_HEADER )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   struct curl_header *header = NULL;
   size_t index = IIF( ARG_ISNUM( ctx, 3 ) && parnl( ctx, 3 ) > 1, ( size_t )parnl( ctx, 3 ) - 1, 0 );
   unsigned int origin = IIF( ARG_ISNUM( ctx, 4 ), ( unsigned int )parni( ctx, 4 ), CURLH_HEADER );
   int request = IIF( ARG_ISNUM( ctx, 5 ), parni( ctx, 5 ), -1 );

   if( easy == NULL || !ARG_ISCHAR( ctx, 2 ) )
      return;

   if( curl_easy_header( easy->curl, parc( ctx, 2 ), index, origin, request, &header ) == CURLHE_OK )
      retc( ctx, header->value );
}

// All headers of the last response in their order
// curl_easy_headers( pCurl, [nOrigin], [nRequest] ) --> { { cName, cValue }, ... }
FUNC( CURL_EASY_HEADERS )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   ITEM *array = ItemArrayNew( 0 );
   struct curl_header *header = NULL;
   unsigned int origin = IIF( ARG_ISNUM( ctx, 2 ), ( unsigned int )parni( ctx, 2 ), CURLH_HEADER );
   int request = IIF( ARG_ISNUM( ctx, 3 ), parni( ctx, 3 ), -1 );

   while( easy != NULL && ( header = curl_easy_nextheader( easy->curl, origin, request, header ) ) != NULL )
   {
      ITEM *pair = ItemArrayNew( 2 );

      ArraySetC( pair, 1, header->name );
      ArraySetC( pair, 2, header->value );
      ArrayAdd( array, pair );
      ItemRelease( pair );
   }

   ItemReturn( ctx, array );
   ItemRelease( array );
}

// Write received data to a file instead of the memory buffer; NIL closes the file and returns to
// the buffer
// curl_easy_download( pCurl, [cFile] ) --> lSuccess
FUNC( CURL_EASY_DOWNLOAD )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   retl( ctx, easy != NULL && curlEasyDownload( easy, curlString( ctx, 2 ) ) );
}

// Data received into the memory buffer by the last transfer
// curl_easy_buffer( pCurl ) --> cData
FUNC( CURL_EASY_BUFFER )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   if( easy != NULL && easy->buffer.len > 0 )
      retclen( ctx, easy->buffer.data, easy->buffer.len );
   else
      retc( ctx, "" );
}

// Data sent by an upload (CURLOPT_UPLOAD, or CURLOPT_POST without CURLOPT_POSTFIELDS); its size is
// set as CURLOPT_INFILESIZE_LARGE; NIL removes it
// curl_easy_upload( pCurl, [cData] ) --> lSuccess
FUNC( CURL_EASY_UPLOAD )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   retl( ctx, easy != NULL && curlEasyUpload( easy, curlString( ctx, 2 ), parclen( ctx, 2 ), NULL ) );
}

// Like curl_easy_upload(), reading the data from a file
// curl_easy_upload_file( pCurl, [cFile] ) --> lSuccess
FUNC( CURL_EASY_UPLOAD_FILE )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   retl( ctx, easy != NULL && curlEasyUpload( easy, NULL, 0, curlString( ctx, 2 ) ) );
}

// Block called during the transfer: {| nDlTotal, nDlNow, nUlTotal, nUlNow | lAbort }; NIL removes it
// curl_easy_progress( pCurl, [bBlock] ) --> NIL
FUNC( CURL_EASY_PROGRESS )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   if( easy != NULL )
      curlEasyProgress( easy, paritem( ctx, 2 ) );
}

// Block receiving the verbose trace: {| nType, cData | }, nType is CURLINFO_TEXT, CURLINFO_HEADER_IN
// and the like; turns CURLOPT_VERBOSE on, NIL removes the block and turns it off
// curl_easy_debug( pCurl, [bBlock] ) --> NIL
FUNC( CURL_EASY_DEBUG )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );

   if( easy != NULL )
      curlEasyDebug( easy, paritem( ctx, 2 ) );
}

/* ---------------------------------------------------------------------------------------------
   Multi interface
   --------------------------------------------------------------------------------------------- */

// Create a handle that runs many transfers at the same time
// curl_multi_init( ) --> pMulti | NIL
FUNC( CURL_MULTI_INIT )
{
   CURLM *multi = IIF( curlGlobalInit( CURL_GLOBAL_DEFAULT ) == CURLE_OK, curl_multi_init(), NULL );

   if( multi != NULL )
      retptr( ctx, curlMultiNew( multi ) );
}

// Release the handle; its transfers are removed first
// curl_multi_cleanup( pMulti ) --> NIL
FUNC( CURL_MULTI_CLEANUP )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );

   if( multi != NULL )
   {
      curlBegin();
      curlMultiFree( multi );
      curlEnd();
   }
}

// Add a transfer; its memory buffer is emptied
// curl_multi_add_handle( pMulti, pCurl ) --> nCode
FUNC( CURL_MULTI_ADD_HANDLE )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 2, CURL_KIND_EASY );
   CURLMcode code;

   if( multi == NULL )
      code = CURLM_BAD_HANDLE;
   else if( easy == NULL )
      code = CURLM_BAD_EASY_HANDLE;
   else
      code = curlMultiAdd( multi, easy );

   retni( ctx, ( int )code );
}

// Remove a transfer
// curl_multi_remove_handle( pMulti, pCurl ) --> nCode
FUNC( CURL_MULTI_REMOVE_HANDLE )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 2, CURL_KIND_EASY );
   CURLMcode code;

   if( multi == NULL )
      code = CURLM_BAD_HANDLE;
   else if( easy == NULL )
      code = CURLM_BAD_EASY_HANDLE;
   else
   {
      curlBegin();
      code = curlMultiRemove( multi, easy );
      curlEnd();
   }

   retni( ctx, ( int )code );
}

// Move all transfers forward without waiting
// curl_multi_perform( pMulti, [@nRunning] ) --> nCode
FUNC( CURL_MULTI_PERFORM )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );
   int running = 0;
   CURLMcode code = CURLM_BAD_HANDLE;

   if( multi != NULL )
   {
      curlBegin();
      code = curl_multi_perform( multi->multi, &running );
      curlEnd();
   }

   storni( ctx, running, 2 );
   retni( ctx, ( int )code );
}

// Wait for activity on the transfers, at most nTimeout milliseconds (default 1000)
// curl_multi_poll( pMulti, [nTimeout], [@nCount] ) --> nCode
FUNC( CURL_MULTI_POLL )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );
   int timeout = IIF( ARG_ISNUM( ctx, 2 ), parni( ctx, 2 ), 1000 );
   int count = 0;
   CURLMcode code = CURLM_BAD_HANDLE;

   if( multi != NULL )
      code = curl_multi_poll( multi->multi, NULL, 0, timeout, &count );

   storni( ctx, count, 3 );
   retni( ctx, ( int )code );
}

// Wake up a curl_multi_poll() that is waiting
// curl_multi_wakeup( pMulti ) --> nCode
FUNC( CURL_MULTI_WAKEUP )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );

   retni( ctx, IIF( multi != NULL, ( int )curl_multi_wakeup( multi->multi ), CURLM_BAD_HANDLE ) );
}

// Next message about a transfer: { nMsg, pCurl, nResult }, nMsg is CURLMSG_DONE; NIL when there is
// none
// curl_multi_info_read( pMulti, [@nQueued] ) --> aMessage | NIL
FUNC( CURL_MULTI_INFO_READ )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );
   int queued = 0;
   CURLMsg *message = IIF( multi != NULL, curl_multi_info_read( multi->multi, &queued ), NULL );
   CURL_EASY *easy;
   ITEM *array;

   storni( ctx, queued, 2 );

   if( message == NULL )
      return;

   easy = curlMultiFind( multi, message->easy_handle );
   array = ItemArrayNew( 3 );

   ArraySet( array, 1, ItemPutNI( &( ITEM )ITEM_NIL_INIT, ( int )message->msg ) );
   if( easy != NULL )
      ArraySetPtr( array, 2, easy );

   ArraySet( array, 3, ItemPutNI( &( ITEM )ITEM_NIL_INIT, ( int )message->data.result ) );

   ItemReturn( ctx, array );
   ItemRelease( array );
}

// Set an option: CURLMOPT_* from curl.ch with a number or logical value
// curl_multi_setopt( pMulti, nOption, xValue ) --> nCode
FUNC( CURL_MULTI_SETOPT )
{
   CURL_MULTI *multi = ( CURL_MULTI * )curlParam( ctx, 1, CURL_KIND_MULTI );
   CURLMcode code = CURLM_BAD_HANDLE;

   if( multi != NULL && ARG_ISNUM( ctx, 2 ) )
      code = curlMultiSetopt( multi, ( CURLMoption )parni( ctx, 2 ), curlValue( ctx, 3 ) );

   retni( ctx, ( int )code );
}

/* ---------------------------------------------------------------------------------------------
   Share interface
   --------------------------------------------------------------------------------------------- */

// Create a handle that lets transfers share cookies, DNS cache, connections and TLS sessions
// curl_share_init( ) --> pShare | NIL
FUNC( CURL_SHARE_INIT )
{
   CURLSH *handle = IIF( curlGlobalInit( CURL_GLOBAL_DEFAULT ) == CURLE_OK, curl_share_init(), NULL );
   CURL_SHARE *share;

   if( handle == NULL )
      return;

   share = ( CURL_SHARE * )curlObjectNew( CURL_KIND_SHARE, sizeof( CURL_SHARE ) );
   share->share = handle;

   retptr( ctx, share );
}

// Release the handle; it fails with CURLSHE_IN_USE while a transfer still uses it
// curl_share_cleanup( pShare ) --> nCode
FUNC( CURL_SHARE_CLEANUP )
{
   CURL_SHARE *share = ( CURL_SHARE * )curlParam( ctx, 1, CURL_KIND_SHARE );
   CURLSHcode code = IIF( share != NULL, curl_share_cleanup( share->share ), CURLSHE_INVALID );

   if( code == CURLSHE_OK )
      curlObjectFree( share );

   retni( ctx, ( int )code );
}

// Share or stop sharing data: CURLSHOPT_SHARE or CURLSHOPT_UNSHARE with CURL_LOCK_DATA_*
// curl_share_setopt( pShare, nOption, nData ) --> nCode
FUNC( CURL_SHARE_SETOPT )
{
   CURL_SHARE *share = ( CURL_SHARE * )curlParam( ctx, 1, CURL_KIND_SHARE );
   int option = parni( ctx, 2 );
   curl_lock_data data = ( curl_lock_data )parni( ctx, 3 );
   CURLSHcode code;

   if( share == NULL )
      code = CURLSHE_INVALID;
   else if( option != CURLSHOPT_SHARE && option != CURLSHOPT_UNSHARE )
      code = CURLSHE_BAD_OPTION;
   else
      code = curl_share_setopt( share->share, ( CURLSHoption )option, data );

   retni( ctx, ( int )code );
}

/* ---------------------------------------------------------------------------------------------
   URL interface
   --------------------------------------------------------------------------------------------- */

// Create an empty URL handle
// curl_url( ) --> pUrl | NIL
FUNC( CURL_URL )
{
   CURLU *handle = curl_url();
   CURL_URL_HANDLE *url;

   if( handle == NULL )
      return;

   url = ( CURL_URL_HANDLE * )curlObjectNew( CURL_KIND_URL, sizeof( CURL_URL_HANDLE ) );
   url->url = handle;

   retptr( ctx, url );
}

// Release the handle
// curl_url_cleanup( pUrl ) --> NIL
FUNC( CURL_URL_CLEANUP )
{
   CURL_URL_HANDLE *url = ( CURL_URL_HANDLE * )curlParam( ctx, 1, CURL_KIND_URL );

   if( url != NULL )
   {
      curl_url_cleanup( url->url );
      curlObjectFree( url );
   }
}

// Copy the handle
// curl_url_dup( pUrl ) --> pUrl | NIL
FUNC( CURL_URL_DUP )
{
   CURL_URL_HANDLE *url = ( CURL_URL_HANDLE * )curlParam( ctx, 1, CURL_KIND_URL );
   CURLU *handle = IIF( url != NULL, curl_url_dup( url->url ), NULL );
   CURL_URL_HANDLE *copy;

   if( handle == NULL )
      return;

   copy = ( CURL_URL_HANDLE * )curlObjectNew( CURL_KIND_URL, sizeof( CURL_URL_HANDLE ) );
   copy->url = handle;

   retptr( ctx, copy );
}

// Set a part: CURLUPART_* and CURLU_* flags from curl.ch; NIL clears the part
// curl_url_set( pUrl, nPart, [cContent], [nFlags] ) --> nCode
FUNC( CURL_URL_SET )
{
   CURL_URL_HANDLE *url = ( CURL_URL_HANDLE * )curlParam( ctx, 1, CURL_KIND_URL );
   CURLUPart part = ( CURLUPart )parni( ctx, 2 );
   unsigned int flags = ( unsigned int )parni( ctx, 4 );
   CURLUcode code = CURLUE_BAD_HANDLE;

   if( url != NULL )
      code = curl_url_set( url->url, part, curlString( ctx, 3 ), flags );

   retni( ctx, ( int )code );
}

// Get a part: CURLUPART_* and CURLU_* flags from curl.ch; NIL when the part is missing
// curl_url_get( pUrl, nPart, [nFlags], [@nCode] ) --> cContent | NIL
FUNC( CURL_URL_GET )
{
   CURL_URL_HANDLE *url = ( CURL_URL_HANDLE * )curlParam( ctx, 1, CURL_KIND_URL );
   CURLUPart part = ( CURLUPart )parni( ctx, 2 );
   unsigned int flags = ( unsigned int )parni( ctx, 3 );
   CURLUcode code = CURLUE_BAD_HANDLE;
   char *value = NULL;

   if( url != NULL )
      code = curl_url_get( url->url, part, &value, flags );

   storni( ctx, ( int )code, 4 );

   if( value != NULL )
   {
      retc( ctx, value );
      curl_free( value );
   }
}

/* ---------------------------------------------------------------------------------------------
   MIME interface
   --------------------------------------------------------------------------------------------- */

// Create a multipart form for CURLOPT_MIMEPOST; release it after the transfer
// curl_mime_init( pCurl ) --> pMime | NIL
FUNC( CURL_MIME_INIT )
{
   CURL_EASY *easy = ( CURL_EASY * )curlParam( ctx, 1, CURL_KIND_EASY );
   curl_mime *handle = IIF( easy != NULL, curl_mime_init( easy->curl ), NULL );

   if( handle != NULL )
      retptr( ctx, curlMimeNew( handle ) );
}

// Release the form and its parts
// curl_mime_free( pMime ) --> NIL
FUNC( CURL_MIME_FREE )
{
   CURL_MIME *mime = ( CURL_MIME * )curlParam( ctx, 1, CURL_KIND_MIME );

   if( mime != NULL )
      curlMimeFree( mime );
}

// Add a part to the form
// curl_mime_addpart( pMime ) --> pPart | NIL
FUNC( CURL_MIME_ADDPART )
{
   CURL_MIME *mime = ( CURL_MIME * )curlParam( ctx, 1, CURL_KIND_MIME );

   if( mime != NULL )
      curlRetObject( ctx, curlMimeAddPart( mime ) );
}

// Name of the part (the form field)
// curl_mime_name( pPart, [cName] ) --> nCode
FUNC( CURL_MIME_NAME )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_name( part, curlString( ctx, 2 ) );

   retni( ctx, ( int )code );
}

// Content of the part
// curl_mime_data( pPart, [cData] ) --> nCode
FUNC( CURL_MIME_DATA )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_data( part, curlString( ctx, 2 ), parclen( ctx, 2 ) );

   retni( ctx, ( int )code );
}

// Content of the part read from a file; the file name is also sent
// curl_mime_filedata( pPart, [cFile] ) --> nCode
FUNC( CURL_MIME_FILEDATA )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_filedata( part, curlString( ctx, 2 ) );

   retni( ctx, ( int )code );
}

// File name sent with the part
// curl_mime_filename( pPart, [cName] ) --> nCode
FUNC( CURL_MIME_FILENAME )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_filename( part, curlString( ctx, 2 ) );

   retni( ctx, ( int )code );
}

// Content type of the part
// curl_mime_type( pPart, [cType] ) --> nCode
FUNC( CURL_MIME_TYPE )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_type( part, curlString( ctx, 2 ) );

   retni( ctx, ( int )code );
}

// Transfer encoding of the part: "binary", "8bit", "7bit", "base64" or "quoted-printable"
// curl_mime_encoder( pPart, [cEncoding] ) --> nCode
FUNC( CURL_MIME_ENCODER )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_encoder( part, curlString( ctx, 2 ) );

   retni( ctx, ( int )code );
}

// Extra headers of the part
// curl_mime_headers( pPart, aHeaders ) --> nCode
FUNC( CURL_MIME_HEADERS )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL )
      code = curl_mime_headers( part, curlSlist( paritem( ctx, 2 ) ), 1 );

   retni( ctx, ( int )code );
}

// Make a form the content of the part; the form then belongs to the part, curl_mime_free() of the
// inner form releases only its handle
// curl_mime_subparts( pPart, pMime ) --> nCode
FUNC( CURL_MIME_SUBPARTS )
{
   curl_mimepart *part = curlPart( ctx, 1 );
   CURL_MIME *mime = ( CURL_MIME * )curlParam( ctx, 2, CURL_KIND_MIME );
   CURLcode code = CURLE_BAD_FUNCTION_ARGUMENT;

   if( part != NULL && mime != NULL && !mime->attached )
   {
      code = curl_mime_subparts( part, mime->mime );
      mime->attached = code == CURLE_OK;
   }

   retni( ctx, ( int )code );
}
