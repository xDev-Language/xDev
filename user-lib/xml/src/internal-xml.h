/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev XML
 * File......: internal-xml.h
 *
 */

#ifndef INTERNAL_XML_H
#define INTERNAL_XML_H

#include "platform.h"
#include "internal.h"

#include "xdev/xml.ch"

/* Marks of a live document and a live node, checked for pointer arguments */
#define XML_DOC_MAGIC 0x584D4C44u
#define XML_NODE_MAGIC 0x584D4C4Eu

/* A growing text buffer, always ended with '\0' */
typedef struct
{
   char *data;
   size_t len;
   size_t cap;
} XML_BUF;

/* An attribute of an element */
typedef struct
{
   char *name;
   char *value;
   size_t valueLen;
} XML_ATTRIBUTE;

/* A node of a document tree; the document itself is a node of the type XML_TYPE_DOCUMENT */
typedef struct XML_NODE XML_NODE;

struct XML_NODE
{
   uint32_t magic;
   int type;
   XML_NODE *parent;
   XML_NODE *first;
   XML_NODE *last;
   XML_NODE *prev;
   XML_NODE *next;
   char *name;
   XML_BUF text;
   XML_ATTRIBUTE *attrs;
   size_t attrCount;
   size_t attrCap;
};

void xmlAppend( XML_BUF *buf, const char *text, size_t len );
void xmlAppendEscaped( XML_BUF *buf, const char *text, size_t len, int attr );
void xmlBufFree( XML_BUF *buf );

XML_NODE *xmlNew( void );
void xmlFree( XML_NODE *node );
XML_NODE *xmlParam( CALL_CTX *ctx, int n, int allowDoc );
void xmlRetNode( CALL_CTX *ctx, XML_NODE *node );
int xmlIsElement( const XML_NODE *node );

XML_NODE *xmlNodeNew( int type, const char *name, size_t nameLen, const char *text, size_t len );
XML_NODE *xmlElementNew( const char *name, size_t len );
XML_NODE *xmlAdd( XML_NODE *parent, const char *name, size_t len );
void xmlLink( XML_NODE *parent, XML_NODE *node, XML_NODE *before );
void xmlUnlink( XML_NODE *node );
XML_NODE *xmlClone( const XML_NODE *source );
int xmlContains( const XML_NODE *node, const XML_NODE *other );
int xmlCanHold( const XML_NODE *parent, int type, const XML_NODE *ignore );
int xmlValidName( const char *name, size_t len );
const char *xmlNamespace( const XML_NODE *node, size_t *len );

XML_NODE *xmlFirstElement( const XML_NODE *parent );
XML_NODE *xmlLastElement( const XML_NODE *parent );
XML_NODE *xmlNextElement( const XML_NODE *node );
XML_NODE *xmlPrevElement( const XML_NODE *node );

void xmlGetText( const XML_NODE *node, XML_BUF *out );
void xmlSetText( XML_NODE *node, const char *text, size_t len );
void xmlSafeComment( XML_BUF *out, const char *text, size_t len );
void xmlSafeInstruction( XML_BUF *out, const char *text, size_t len );
XML_ATTRIBUTE *xmlAttrGet( const XML_NODE *node, const char *name, size_t nameLen );
void xmlAttrSet( XML_NODE *node, const char *name, size_t nameLen, const char *value, size_t len );
XML_NODE *xmlChild( const XML_NODE *node, const char *name, size_t len );
XML_NODE *xmlChildAt( const XML_NODE *node, const char *name, size_t len, size_t index );
XML_NODE *xmlFind( XML_NODE *node, const char *path );

XML_NODE *xmlParse( const char *text, size_t len );
XML_NODE *xmlLoad( const char *path );
void xmlWrite( XML_BUF *buf, const XML_NODE *node, int indent, const char *eol );
int xmlSave( const XML_NODE *node, const char *path, int indent, const char *eol );
const char *xmlError( void );

#endif
