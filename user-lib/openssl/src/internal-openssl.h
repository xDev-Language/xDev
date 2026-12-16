/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev OpenSSL
 * File......: internal-openssl.h
 *
 */

#ifndef INTERNAL_OPENSSL_H
#define INTERNAL_OPENSSL_H

#include "platform.h"
#include "internal.h"

#include <openssl/evp.h>
#include <openssl/x509.h>

#include "xdev/openssl.ch"

/* ---------------------------------------------------------------------------------------------
   Errors
   --------------------------------------------------------------------------------------------- */

void sslError( void );
void sslSetError( const char *message );
void sslClearError( void );
const char *sslLastError( void );

/* ---------------------------------------------------------------------------------------------
   Arguments, keys and certificates
   --------------------------------------------------------------------------------------------- */

const char *sslString( CALL_CTX *ctx, int n );
const EVP_MD *sslDigest( CALL_CTX *ctx, int n, const char *defaultName );
BIO *sslBio( const char *data, size_t len );
void sslBioReturn( CALL_CTX *ctx, BIO *bio );
void sslBioPut( ITEM *item, BIO *bio );
void sslPutName( ITEM *item, const X509_NAME *name );
void sslPutTime( ITEM *item, const ASN1_TIME *time );
EVP_PKEY *sslPublicKey( const char *data, size_t len );
EVP_PKEY *sslPrivateKey( const char *data, size_t len, const char *password );
X509 *sslCertificate( const char *data, size_t len );

/* ---------------------------------------------------------------------------------------------
   Ciphers
   --------------------------------------------------------------------------------------------- */

const EVP_CIPHER *sslAesCipher( int mode, size_t keyLen );
int sslAes( CALL_CTX *ctx, int encrypt );
int sslRsaPadding( EVP_PKEY_CTX *pctx, int padding );

#endif
