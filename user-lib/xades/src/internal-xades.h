/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev XAdES
 * File......: internal-xades.h
 *
 */

#ifndef INTERNAL_XADES_H
#define INTERNAL_XADES_H

#include "internal-xml.h"
#include "internal-openssl.h"

#include "xdev/xades.ch"

/* ---------------------------------------------------------------------------------------------
   Errors
   --------------------------------------------------------------------------------------------- */

void xadesSetError( const char *message );
void xadesClearError( void );
const char *xadesError( void );

/* ---------------------------------------------------------------------------------------------
   Canonical form, signature and verification
   --------------------------------------------------------------------------------------------- */

void xadesCanonical( XML_BUF *out, const XML_NODE *node, const XML_NODE *skip );
int xadesCanonicalText( XML_BUF *out, const char *xml, size_t len );
int xadesSign( XML_BUF *out, const char *xml, size_t len, const char *key, size_t keyLen, const char *cert,
               size_t certLen, const char *password );
int xadesVerify( const char *xml, size_t len );

#endif
