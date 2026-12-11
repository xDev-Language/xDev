/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev XML
 * File......: internal-xml.c
 *
 */

#include "internal-xml.h"

#include <xdev/fileio.ch>
#include <stdio.h>
#include <string.h>

/* Open elements a document may nest: freeing, writing and copying a tree go down it recursively */
#define XML_MAX_DEPTH 512

/* The text being parsed, the current position and the number of open elements */
typedef struct
{
   const char *start;
   const char *p;
   const char *end;
   size_t depth;
} XML_PARSER;

/* A predefined entity */
typedef struct
{
   const char *name;
   char value;
} XML_ENTITY;

static const char declaration[] = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";

static char errorText[256];

/* ---------------------------------------------------------------------------------------------
   Buffer
   --------------------------------------------------------------------------------------------- */

/* Append bytes; the buffer always ends with '\0' */
void xmlAppend( XML_BUF *buf, const char *text, size_t len )
{
   if( buf->len + len + 1 > buf->cap )
   {
      size_t cap = IIF( buf->cap == 0, 256, buf->cap );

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

/* Append text with the XML entities, for an attribute value when attr is not 0 */
void xmlAppendEscaped( XML_BUF *buf, const char *text, size_t len, int attr )
{
   size_t start = 0;
   size_t i;

   for( i = 0; i < len; i++ )
   {
      const char *entity = NULL;

      switch( text[i] )
      {
      case '&': entity = "&amp;"; break;
      case '<': entity = "&lt;"; break;
      case '>': entity = "&gt;"; break;
      case '"': entity = IIF( attr, "&quot;", NULL ); break;
      case '\n': entity = IIF( attr, "&#10;", NULL ); break;
      case '\r': entity = "&#13;"; break;
      case '\t': entity = IIF( attr, "&#9;", NULL ); break;
      }

      if( entity != NULL )
      {
         xmlAppend( buf, text + start, i - start );
         xmlAppend( buf, entity, strlen( entity ) );
         start = i + 1;
      }
   }

   xmlAppend( buf, text + start, len - start );
}

/* Release the data of a buffer and empty it */
void xmlBufFree( XML_BUF *buf )
{
   if( buf->data != NULL )
      xfree( buf->data );

   buf->data = NULL;
   buf->len = 0;
   buf->cap = 0;
}

/* ---------------------------------------------------------------------------------------------
   Nodes
   --------------------------------------------------------------------------------------------- */

/* A copy of the bytes ended with '\0', released by xfree() */
static char *strDup( const char *text, size_t len )
{
   char *copy = ( char * )xgrab( len + 1 );

   memcpy( copy, text, len );
   copy[len] = '\0';

   return copy;
}

/* A new empty document */
XML_NODE *xmlNew( void )
{
   XML_NODE *doc = ( XML_NODE * )xgrabz( sizeof( XML_NODE ) );

   doc->magic = XML_DOC_MAGIC;
   doc->type = XML_TYPE_DOCUMENT;

   return doc;
}

/* Take a node out of its parent; the node stays alive */
void xmlUnlink( XML_NODE *node )
{
   XML_NODE *parent = node->parent;

   if( parent == NULL )
      return;

   if( node->prev != NULL )
      node->prev->next = node->next;
   else
      parent->first = node->next;

   if( node->next != NULL )
      node->next->prev = node->prev;
   else
      parent->last = node->prev;

   node->parent = NULL;
   node->prev = NULL;
   node->next = NULL;
}

/* Unlink and release a node with all its children */
void xmlFree( XML_NODE *node )
{
   size_t i;

   while( node->first != NULL )
      xmlFree( node->first );

   xmlUnlink( node );

   for( i = 0; i < node->attrCount; i++ )
   {
      xfree( node->attrs[i].name );
      xfree( node->attrs[i].value );
   }

   if( node->attrs != NULL )
      xfree( node->attrs );

   if( node->name != NULL )
      xfree( node->name );

   xmlBufFree( &node->text );
   node->magic = 0;
   xfree( node );
}

/* The node of argument n, a document only with allowDoc; NULL for any other value */
XML_NODE *xmlParam( CALL_CTX *ctx, int n, int allowDoc )
{
   XML_NODE *node = IIF( ARG_ISPOINTER( ctx, n ), ( XML_NODE * )parptr( ctx, n ), NULL );

   if( node == NULL )
      return NULL;

   if( node->magic == XML_NODE_MAGIC || ( allowDoc && node->magic == XML_DOC_MAGIC ) )
      return node;

   return NULL;
}

/* Return a node as a pointer, NIL for NULL */
void xmlRetNode( CALL_CTX *ctx, XML_NODE *node )
{
   if( node != NULL )
      retptr( ctx, node );
}

/* Whether the node is an element; 0 for NULL */
int xmlIsElement( const XML_NODE *node )
{
   return node != NULL && node->type == XML_TYPE_ELEMENT;
}

/* A new node, not linked yet */
XML_NODE *xmlNodeNew( int type, const char *name, size_t nameLen, const char *text, size_t len )
{
   XML_NODE *node = ( XML_NODE * )xgrabz( sizeof( XML_NODE ) );

   node->magic = XML_NODE_MAGIC;
   node->type = type;

   if( name != NULL )
      node->name = strDup( name, nameLen );

   if( text != NULL && len > 0 )
      xmlAppend( &node->text, text, len );

   return node;
}

/* A new element, not linked yet */
XML_NODE *xmlElementNew( const char *name, size_t len )
{
   return xmlNodeNew( XML_TYPE_ELEMENT, name, len, NULL, 0 );
}

/* Link a node into parent before the child before, at the end for NULL */
void xmlLink( XML_NODE *parent, XML_NODE *node, XML_NODE *before )
{
   node->parent = parent;
   node->next = before;
   node->prev = IIF( before != NULL, before->prev, parent->last );

   if( node->prev != NULL )
      node->prev->next = node;
   else
      parent->first = node;

   if( before != NULL )
      before->prev = node;
   else
      parent->last = node;
}

/* Append a new element to parent */
XML_NODE *xmlAdd( XML_NODE *parent, const char *name, size_t len )
{
   XML_NODE *node = xmlElementNew( name, len );

   xmlLink( parent, node, NULL );

   return node;
}

/* A deep copy of a node, not linked yet */
XML_NODE *xmlClone( const XML_NODE *source )
{
   size_t nameLen = IIF( source->name != NULL, strlen( source->name ), 0 );
   XML_NODE *copy = xmlNodeNew( source->type, source->name, nameLen, source->text.data, source->text.len );
   const XML_NODE *child;
   size_t i;

   for( i = 0; i < source->attrCount; i++ )
   {
      const XML_ATTRIBUTE *attr = &source->attrs[i];

      xmlAttrSet( copy, attr->name, strlen( attr->name ), attr->value, attr->valueLen );
   }

   for( child = source->first; child != NULL; child = child->next )
      xmlLink( copy, xmlClone( child ), NULL );

   return copy;
}

/* Whether other is node or lies inside it */
int xmlContains( const XML_NODE *node, const XML_NODE *other )
{
   for( ; other != NULL; other = other->parent )
   {
      if( other == node )
         return 1;
   }

   return 0;
}

/* Whether parent may get a child of the type; a document holds one root element (ignore does not count) */
int xmlCanHold( const XML_NODE *parent, int type, const XML_NODE *ignore )
{
   const XML_NODE *child;

   if( parent->type == XML_TYPE_ELEMENT )
      return 1;

   if( parent->type != XML_TYPE_DOCUMENT || type == XML_TYPE_TEXT || type == XML_TYPE_CDATA )
      return 0;

   if( type == XML_TYPE_ELEMENT )
   {
      for( child = parent->first; child != NULL; child = child->next )
      {
         if( child->type == XML_TYPE_ELEMENT && child != ignore )
            return 0;
      }
   }

   return 1;
}

/* Whether the byte may start an XML name */
static int isNameStart( unsigned char c )
{
   return ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || c == '_' || c == ':' || c >= 0x80;
}

/* Whether the bytes are a valid XML name */
int xmlValidName( const char *name, size_t len )
{
   size_t i;

   if( len == 0 || !isNameStart( ( unsigned char )name[0] ) )
      return 0;

   for( i = 1; i < len; i++ )
   {
      unsigned char c = ( unsigned char )name[i];

      if( !isNameStart( c ) && !( c >= '0' && c <= '9' ) && c != '-' && c != '.' )
         return 0;
   }

   return 1;
}

/* Namespace URI of the element name, declared on it or on an ancestor; NULL when none */
const char *xmlNamespace( const XML_NODE *node, size_t *len )
{
   static const char xmlUri[] = "http://www.w3.org/XML/1998/namespace";
   const char *name = node->name;
   const char *colon = strchr( name, ':' );
   size_t prefixLen = IIF( colon != NULL, ( size_t )( colon - name ), 0 );
   size_t i;

   if( prefixLen == 3 && memcmp( name, "xml", 3 ) == 0 )
   {
      *len = sizeof( xmlUri ) - 1;
      return xmlUri;
   }

   for( ; node != NULL && node->magic == XML_NODE_MAGIC; node = node->parent )
   {
      for( i = 0; i < node->attrCount; i++ )
      {
         const char *attr = node->attrs[i].name;
         int match;

         if( prefixLen == 0 )
            match = strcmp( attr, "xmlns" ) == 0;
         else
         {
            match = strncmp( attr, "xmlns:", 6 ) == 0 && strlen( attr + 6 ) == prefixLen;
            match = match && memcmp( attr + 6, name, prefixLen ) == 0;
         }

         if( match )
         {
            *len = node->attrs[i].valueLen;
            return node->attrs[i].value;
         }
      }
   }

   *len = 0;

   return NULL;
}

/* The next sibling element, or NULL */
XML_NODE *xmlNextElement( const XML_NODE *node )
{
   XML_NODE *next;

   for( next = node->next; next != NULL && next->type != XML_TYPE_ELEMENT; next = next->next )
      ;

   return next;
}

/* The previous sibling element, or NULL */
XML_NODE *xmlPrevElement( const XML_NODE *node )
{
   XML_NODE *prev;

   for( prev = node->prev; prev != NULL && prev->type != XML_TYPE_ELEMENT; prev = prev->prev )
      ;

   return prev;
}

/* The first child element, or NULL */
XML_NODE *xmlFirstElement( const XML_NODE *parent )
{
   XML_NODE *first = parent->first;

   return IIF( first == NULL || first->type == XML_TYPE_ELEMENT, first, xmlNextElement( first ) );
}

/* The last child element, or NULL */
XML_NODE *xmlLastElement( const XML_NODE *parent )
{
   XML_NODE *last = parent->last;

   return IIF( last == NULL || last->type == XML_TYPE_ELEMENT, last, xmlPrevElement( last ) );
}

/* Whether the node is text or CDATA */
static int isText( const XML_NODE *node )
{
   return node->type == XML_TYPE_TEXT || node->type == XML_TYPE_CDATA;
}

/* Append the text of an element (its text and CDATA children) or the content of another node */
void xmlGetText( const XML_NODE *node, XML_BUF *out )
{
   const XML_NODE *child;

   if( node->type != XML_TYPE_ELEMENT )
   {
      xmlAppend( out, node->text.data, node->text.len );
      return;
   }

   for( child = node->first; child != NULL; child = child->next )
   {
      if( isText( child ) )
         xmlAppend( out, child->text.data, child->text.len );
   }
}

/* Append comment text with a space after a "-" that would end the comment */
void xmlSafeComment( XML_BUF *out, const char *text, size_t len )
{
   size_t i;

   for( i = 0; i < len; i++ )
   {
      xmlAppend( out, text + i, 1 );

      if( text[i] == '-' && ( i + 1 == len || text[i + 1] == '-' ) )
         xmlAppend( out, " ", 1 );
   }
}

/* Append instruction data with a space inside "?>" */
void xmlSafeInstruction( XML_BUF *out, const char *text, size_t len )
{
   size_t i;

   for( i = 0; i < len; i++ )
   {
      xmlAppend( out, text + i, 1 );

      if( text[i] == '?' && i + 1 < len && text[i + 1] == '>' )
         xmlAppend( out, " ", 1 );
   }
}

/* Replace the text of an element (its text and CDATA children) or the content of another node */
void xmlSetText( XML_NODE *node, const char *text, size_t len )
{
   XML_NODE *child;
   XML_NODE *next;

   if( node->type != XML_TYPE_ELEMENT )
   {
      xmlBufFree( &node->text );

      if( text != NULL && len > 0 )
      {
         if( node->type == XML_TYPE_COMMENT )
            xmlSafeComment( &node->text, text, len );
         else if( node->type == XML_TYPE_PI )
            xmlSafeInstruction( &node->text, text, len );
         else
            xmlAppend( &node->text, text, len );
      }
      return;
   }

   for( child = node->first; child != NULL; child = next )
   {
      next = child->next;

      if( isText( child ) )
         xmlFree( child );
   }

   if( text != NULL && len > 0 )
      xmlLink( node, xmlNodeNew( XML_TYPE_TEXT, NULL, 0, text, len ), node->first );
}

/* Index of the attribute, attrCount when it does not exist */
static size_t attrIndex( const XML_NODE *node, const char *name, size_t nameLen )
{
   size_t i;

   for( i = 0; i < node->attrCount; i++ )
   {
      if( strlen( node->attrs[i].name ) == nameLen && memcmp( node->attrs[i].name, name, nameLen ) == 0 )
         break;
   }

   return i;
}

/* The attribute with the name, or NULL */
XML_ATTRIBUTE *xmlAttrGet( const XML_NODE *node, const char *name, size_t nameLen )
{
   size_t i = attrIndex( node, name, nameLen );

   return IIF( i < node->attrCount, &node->attrs[i], NULL );
}

/* Set an attribute; a NULL value removes it */
void xmlAttrSet( XML_NODE *node, const char *name, size_t nameLen, const char *value, size_t len )
{
   size_t i = attrIndex( node, name, nameLen );

   if( value == NULL )
   {
      if( i < node->attrCount )
      {
         xfree( node->attrs[i].name );
         xfree( node->attrs[i].value );
         memmove( &node->attrs[i], &node->attrs[i + 1], ( node->attrCount - i - 1 ) * sizeof( XML_ATTRIBUTE ) );
         node->attrCount--;
      }
      return;
   }

   if( i == node->attrCount )
   {
      if( node->attrCount == node->attrCap )
      {
         node->attrCap = IIF( node->attrCap == 0, 4, node->attrCap * 2 );
         node->attrs = ( XML_ATTRIBUTE * )xreallocArray( node->attrs, node->attrCap, sizeof( XML_ATTRIBUTE ) );
      }

      node->attrs[i].name = strDup( name, nameLen );
      node->attrCount++;
   }
   else
      xfree( node->attrs[i].value );

   node->attrs[i].value = strDup( value, len );
   node->attrs[i].valueLen = len;
}

/* The index-th child element with the name (from 1), or NULL */
XML_NODE *xmlChildAt( const XML_NODE *node, const char *name, size_t len, size_t index )
{
   XML_NODE *child;

   for( child = node->first; child != NULL; child = child->next )
   {
      if( child->type != XML_TYPE_ELEMENT || strlen( child->name ) != len || memcmp( child->name, name, len ) != 0 )
         continue;

      index--;
      if( index == 0 )
         return child;
   }

   return NULL;
}

/* The first child element with the name, or NULL */
XML_NODE *xmlChild( const XML_NODE *node, const char *name, size_t len )
{
   return xmlChildAt( node, name, len, 1 );
}

/* The child for one path segment "name" or "name[n]" */
static XML_NODE *findSegment( const XML_NODE *node, const char *segment, size_t len )
{
   const char *open = ( const char * )memchr( segment, '[', len );
   size_t index = 0;
   const char *p;

   if( open == NULL )
      return xmlChildAt( node, segment, len, 1 );

   if( segment[len - 1] != ']' || open + 2 >= segment + len )
      return NULL;

   for( p = open + 1; p < segment + len - 1; p++ )
   {
      if( *p < '0' || *p > '9' )
         return NULL;

      index = index * 10 + ( size_t )( *p - '0' );
   }

   return IIF( index > 0, xmlChildAt( node, segment, ( size_t )( open - segment ), index ), NULL );
}

/* The element at a path of names separated by "/", or NULL */
XML_NODE *xmlFind( XML_NODE *node, const char *path )
{
   while( node != NULL && *path != '\0' )
   {
      const char *slash = strchr( path, '/' );
      size_t len = IIF( slash != NULL, ( size_t )( slash - path ), strlen( path ) );

      if( len > 0 )
         node = findSegment( node, path, len );

      path += len;
      if( *path == '/' )
         path++;
   }

   return node;
}

/* ---------------------------------------------------------------------------------------------
   Parser
   --------------------------------------------------------------------------------------------- */

/* The text of the last parse or file error, "" when none */
const char *xmlError( void )
{
   return errorText;
}

/* Keep a parse error with the line of pos; returns 0 */
static int fail( const XML_PARSER *ps, const char *pos, const char *message )
{
   const char *p;
   int line = 1;

   for( p = ps->start; p < pos; p++ )
   {
      if( *p == '\n' )
         line++;
   }

   snprintf( errorText, sizeof( errorText ), "line %d: %s", line, message );

   return 0;
}

/* Whether the byte is XML white space */
static int isSpace( char c )
{
   return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* Whether the byte ends a name */
static int isNameEnd( char c )
{
   return isSpace( c ) || c == '/' || c == '>' || c == '<' || c == '=' || c == '"' || c == '\'' || c == '?';
}

/* Skip white space */
static void skipSpace( XML_PARSER *ps )
{
   while( ps->p < ps->end && isSpace( *ps->p ) )
      ps->p++;
}

/* Skip a name and return its length */
static size_t parseName( XML_PARSER *ps )
{
   const char *start = ps->p;

   while( ps->p < ps->end && !isNameEnd( *ps->p ) )
      ps->p++;

   return ( size_t )( ps->p - start );
}

/* Whether the text follows at the current position */
static int startsWith( const XML_PARSER *ps, const char *text )
{
   size_t len = strlen( text );

   return ( size_t )( ps->end - ps->p ) >= len && memcmp( ps->p, text, len ) == 0;
}

/* The next place of the text from the current position, or NULL */
static const char *search( const XML_PARSER *ps, const char *text )
{
   size_t len = strlen( text );
   const char *p;

   for( p = ps->p; p + len <= ps->end; p++ )
   {
      if( memcmp( p, text, len ) == 0 )
         return p;
   }

   return NULL;
}

/* Append a code point as UTF-8 */
static void appendCodepoint( XML_BUF *buf, unsigned long cp )
{
   char utf8[4];
   size_t len;

   if( cp < 0x80 )
   {
      utf8[0] = ( char )cp;
      len = 1;
   }
   else if( cp < 0x800 )
   {
      utf8[0] = ( char )( 0xC0 | ( cp >> 6 ) );
      utf8[1] = ( char )( 0x80 | ( cp & 0x3F ) );
      len = 2;
   }
   else if( cp < 0x10000 )
   {
      utf8[0] = ( char )( 0xE0 | ( cp >> 12 ) );
      utf8[1] = ( char )( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
      utf8[2] = ( char )( 0x80 | ( cp & 0x3F ) );
      len = 3;
   }
   else
   {
      utf8[0] = ( char )( 0xF0 | ( cp >> 18 ) );
      utf8[1] = ( char )( 0x80 | ( ( cp >> 12 ) & 0x3F ) );
      utf8[2] = ( char )( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
      utf8[3] = ( char )( 0x80 | ( cp & 0x3F ) );
      len = 4;
   }

   xmlAppend( buf, utf8, len );
}

/* Append the value of an entity or a character reference; 0 when it is not valid */
static int parseEntity( const char *name, size_t len, XML_BUF *out )
{
   static const XML_ENTITY entities[] =
   {
      { "amp", '&' }, { "lt", '<' }, { "gt", '>' }, { "quot", '"' }, { "apos", '\'' }
   };
   unsigned long cp = 0;
   size_t i;

   for( i = 0; i < sizeof( entities ) / sizeof( entities[0] ); i++ )
   {
      if( strlen( entities[i].name ) == len && memcmp( entities[i].name, name, len ) == 0 )
      {
         xmlAppend( out, &entities[i].value, 1 );
         return 1;
      }
   }

   if( len < 2 || name[0] != '#' )
      return 0;

   if( name[1] == 'x' || name[1] == 'X' )
   {
      if( len < 3 )
         return 0;

      for( i = 2; i < len; i++ )
      {
         char c = name[i];

         if( c >= '0' && c <= '9' )
            cp = cp * 16 + ( unsigned long )( c - '0' );
         else if( c >= 'a' && c <= 'f' )
            cp = cp * 16 + ( unsigned long )( c - 'a' + 10 );
         else if( c >= 'A' && c <= 'F' )
            cp = cp * 16 + ( unsigned long )( c - 'A' + 10 );
         else
            return 0;

         if( cp > 0x10FFFF )
            return 0;
      }
   }
   else
   {
      for( i = 1; i < len; i++ )
      {
         if( name[i] < '0' || name[i] > '9' )
            return 0;

         cp = cp * 10 + ( unsigned long )( name[i] - '0' );

         if( cp > 0x10FFFF )
            return 0;
      }
   }

   if( cp == 0 || ( cp >= 0xD800 && cp <= 0xDFFF ) )
      return 0;

   appendCodepoint( out, cp );

   return 1;
}

/* Text with the entity references replaced; 0 with the error on a bad reference */
static int decode( const XML_PARSER *ps, const char *text, size_t len, XML_BUF *out )
{
   size_t start = 0;
   size_t i = 0;

   out->len = 0;

   while( i < len )
   {
      if( text[i] == '&' )
      {
         size_t semi = i + 1;

         while( semi < len && semi - i <= 12 && text[semi] != ';' )
            semi++;

         xmlAppend( out, text + start, i - start );

         if( semi >= len || text[semi] != ';' || !parseEntity( text + i + 1, semi - i - 1, out ) )
            return fail( ps, text + i, "invalid entity reference" );

         i = semi + 1;
         start = i;
      }
      else
         i++;
   }

   xmlAppend( out, text + start, len - start );

   return 1;
}

/* Text up to the next markup; white space alone is left out */
static int parseText( XML_PARSER *ps, XML_NODE *cur, XML_BUF *tmp )
{
   const char *start = ps->p;
   const char *p;

   while( ps->p < ps->end && *ps->p != '<' )
      ps->p++;

   for( p = start; p < ps->p && isSpace( *p ); p++ )
      ;

   if( p == ps->p )
      return 1;

   if( cur->type == XML_TYPE_DOCUMENT )
      return fail( ps, p, "text outside the root element" );

   for( p = start; p + 2 < ps->p; p++ )
   {
      if( p[0] == ']' && p[1] == ']' && p[2] == '>' )
         return fail( ps, p, "']]>' in text" );
   }

   if( !decode( ps, start, ( size_t )( ps->p - start ), tmp ) )
      return 0;

   if( cur->last != NULL && cur->last->type == XML_TYPE_TEXT )
      xmlAppend( &cur->last->text, tmp->data, tmp->len );
   else
      xmlLink( cur, xmlNodeNew( XML_TYPE_TEXT, NULL, 0, tmp->data, tmp->len ), NULL );

   return 1;
}

/* Skip a <!DOCTYPE ...> declaration with its internal subset */
static int skipDeclaration( XML_PARSER *ps )
{
   const char *start = ps->p;
   int depth = 0;

   ps->p += 2;

   while( ps->p < ps->end )
   {
      char c = *ps->p++;

      if( c == '[' )
         depth++;
      else if( c == ']' )
         depth--;
      else if( c == '>' && depth <= 0 )
         return 1;
   }

   return fail( ps, start, "unterminated declaration" );
}

/* One attribute name="value" of a start tag */
static int attribute( XML_PARSER *ps, XML_NODE *node, XML_BUF *tmp )
{
   const char *name = ps->p;
   size_t nameLen = parseName( ps );
   const char *value;
   char quote;

   if( !xmlValidName( name, nameLen ) )
      return fail( ps, name, "invalid attribute name" );

   if( xmlAttrGet( node, name, nameLen ) != NULL )
      return fail( ps, name, "duplicate attribute" );

   skipSpace( ps );
   if( ps->p >= ps->end || *ps->p != '=' )
      return fail( ps, ps->p, "expected '=' after attribute name" );

   ps->p++;
   skipSpace( ps );
   if( ps->p >= ps->end || ( *ps->p != '"' && *ps->p != '\'' ) )
      return fail( ps, ps->p, "expected quoted attribute value" );

   quote = *ps->p++;
   value = ps->p;

   while( ps->p < ps->end && *ps->p != quote )
   {
      if( *ps->p == '<' )
         return fail( ps, ps->p, "'<' in attribute value" );

      ps->p++;
   }

   if( ps->p >= ps->end )
      return fail( ps, value, "unterminated attribute value" );

   if( !decode( ps, value, ( size_t )( ps->p - value ), tmp ) )
      return 0;

   ps->p++;
   xmlAttrSet( node, name, nameLen, tmp->data, tmp->len );

   return 1;
}

/* A start tag or an empty element; cur moves into an open element */
static int startTag( XML_PARSER *ps, XML_NODE **cur, XML_BUF *tmp )
{
   const char *name;
   size_t nameLen;
   XML_NODE *node;

   ps->p++;
   name = ps->p;
   nameLen = parseName( ps );

   if( !xmlValidName( name, nameLen ) )
      return fail( ps, name, "invalid element name" );

   if( !xmlCanHold( *cur, XML_TYPE_ELEMENT, NULL ) )
      return fail( ps, name, "more than one root element" );

   node = xmlAdd( *cur, name, nameLen );

   for( ;; )
   {
      skipSpace( ps );

      if( ps->p >= ps->end )
         return fail( ps, name, "unterminated start tag" );

      if( *ps->p == '>' )
      {
         if( ps->depth >= XML_MAX_DEPTH )
            return fail( ps, name, "elements nested too deeply" );

         ps->p++;
         ps->depth++;
         *cur = node;
         return 1;
      }

      if( *ps->p == '/' )
      {
         if( ps->p + 1 < ps->end && ps->p[1] == '>' )
         {
            ps->p += 2;
            return 1;
         }
         return fail( ps, ps->p, "expected '>' after '/'" );
      }

      if( !attribute( ps, node, tmp ) )
         return 0;
   }
}

/* An end tag that closes the current element */
static int endTag( XML_PARSER *ps, XML_NODE **cur )
{
   const char *start = ps->p;
   const char *name;
   size_t nameLen;
   char message[128];

   ps->p += 2;
   name = ps->p;
   nameLen = parseName( ps );

   if( ( *cur )->type == XML_TYPE_DOCUMENT )
      return fail( ps, start, "closing tag without an open element" );

   if( strlen( ( *cur )->name ) != nameLen || memcmp( ( *cur )->name, name, nameLen ) != 0 )
   {
      snprintf( message, sizeof( message ), "expected </%.64s>", ( *cur )->name );
      return fail( ps, start, message );
   }

   skipSpace( ps );
   if( ps->p >= ps->end || *ps->p != '>' )
      return fail( ps, ps->p, "expected '>' in closing tag" );

   ps->p++;
   ps->depth--;
   *cur = ( *cur )->parent;

   return 1;
}

/* Whether the text equals the upper case word, ignoring the case of the text */
static int equalsUpper( const char *text, size_t len, const char *word )
{
   size_t i;

   if( strlen( word ) != len )
      return 0;

   for( i = 0; i < len; i++ )
   {
      char c = text[i];

      if( c >= 'a' && c <= 'z' )
         c = ( char )( c - 'a' + 'A' );

      if( c != word[i] )
         return 0;
   }

   return 1;
}

/* The encoding of the XML declaration must be UTF-8 or US-ASCII */
static int checkEncoding( XML_PARSER *ps, const char *end )
{
   const char *p;

   for( p = ps->p; p + 8 <= end; p++ )
   {
      if( memcmp( p, "encoding", 8 ) == 0 )
         break;
   }

   if( p + 8 > end )
      return 1;

   p += 8;
   while( p < end && ( isSpace( *p ) || *p == '=' ) )
      p++;

   if( p < end && ( *p == '"' || *p == '\'' ) )
   {
      char quote = *p++;
      const char *value = p;
      size_t len;
      int utf8;

      while( p < end && *p != quote )
         p++;

      len = ( size_t )( p - value );

      utf8 = equalsUpper( value, len, "UTF-8" ) || equalsUpper( value, len, "UTF8" );
      if( !utf8 && !equalsUpper( value, len, "US-ASCII" ) )
         return fail( ps, value, "unsupported encoding, only UTF-8 is accepted" );
   }

   return 1;
}

/* A processing instruction, or the XML declaration */
static int instruction( XML_PARSER *ps, XML_NODE *cur )
{
   const char *start = ps->p;
   const char *end = search( ps, "?>" );
   const char *target;
   size_t targetLen;
   const char *data;

   if( end == NULL )
      return fail( ps, start, "unterminated processing instruction" );

   ps->p += 2;
   target = ps->p;
   targetLen = parseName( ps );

   if( !xmlValidName( target, targetLen ) )
      return fail( ps, target, "invalid processing instruction target" );

   if( equalsUpper( target, targetLen, "XML" ) )
   {
      if( start != ps->start && !( ps->start + 3 == start && memcmp( ps->start, "\xEF\xBB\xBF", 3 ) == 0 ) )
         return fail( ps, start, "XML declaration not at the start of the document" );

      if( !checkEncoding( ps, end ) )
         return 0;

      ps->p = end + 2;
      return 1;
   }

   skipSpace( ps );
   data = IIF( ps->p < end, ps->p, end );
   ps->p = end + 2;

   xmlLink( cur, xmlNodeNew( XML_TYPE_PI, target, targetLen, data, ( size_t )( end - data ) ), NULL );

   return 1;
}

/* Markup at the current "<": comment, CDATA, instruction, declaration or tag */
static int markup( XML_PARSER *ps, XML_NODE **cur, XML_BUF *tmp )
{
   if( startsWith( ps, "<!--" ) )
   {
      const char *start = ps->p;
      const char *found;

      ps->p += 4;
      found = search( ps, "-->" );
      if( found == NULL )
         return fail( ps, start, "unterminated comment" );

      xmlLink( *cur, xmlNodeNew( XML_TYPE_COMMENT, NULL, 0, ps->p, ( size_t )( found - ps->p ) ), NULL );
      ps->p = found + 3;
      return 1;
   }

   if( startsWith( ps, "<![CDATA[" ) )
   {
      const char *start = ps->p;
      const char *found;

      if( ( *cur )->type == XML_TYPE_DOCUMENT )
         return fail( ps, start, "CDATA outside the root element" );

      ps->p += 9;
      found = search( ps, "]]>" );
      if( found == NULL )
         return fail( ps, start, "unterminated CDATA section" );

      xmlLink( *cur, xmlNodeNew( XML_TYPE_CDATA, NULL, 0, ps->p, ( size_t )( found - ps->p ) ), NULL );
      ps->p = found + 3;
      return 1;
   }

   if( startsWith( ps, "<?" ) )
      return instruction( ps, *cur );

   if( startsWith( ps, "<!" ) )
   {
      if( ( *cur )->type != XML_TYPE_DOCUMENT )
         return fail( ps, ps->p, "unexpected declaration inside an element" );

      return skipDeclaration( ps );
   }

   if( startsWith( ps, "</" ) )
      return endTag( ps, cur );

   return startTag( ps, cur, tmp );
}

/* Parse a UTF-8 text; NULL with the error text on failure */
XML_NODE *xmlParse( const char *text, size_t len )
{
   XML_PARSER ps;
   XML_NODE *doc = xmlNew();
   XML_NODE *cur = doc;
   XML_BUF tmp = { NULL, 0, 0 };
   int ok = 1;

   errorText[0] = '\0';

   ps.start = text;
   ps.p = text;
   ps.end = text + len;
   ps.depth = 0;

   if( len >= 3 && memcmp( text, "\xEF\xBB\xBF", 3 ) == 0 )
      ps.p += 3;

   while( ok && ps.p < ps.end )
   {
      if( *ps.p == '<' )
         ok = markup( &ps, &cur, &tmp );
      else
         ok = parseText( &ps, cur, &tmp );
   }

   if( ok && cur != doc )
      ok = fail( &ps, ps.end, "unexpected end of document" );

   if( ok && xmlFirstElement( doc ) == NULL )
      ok = fail( &ps, ps.end, "missing root element" );

   xmlBufFree( &tmp );

   if( !ok )
   {
      xmlFree( doc );
      return NULL;
   }

   return doc;
}

/* Load and parse a file; NULL with the error text on failure */
XML_NODE *xmlLoad( const char *path )
{
   int64_t handle = fsOpen( path, FO_READ | FO_DENYNONE );
   int64_t size;
   char *data;
   XML_NODE *doc;

   if( handle == F_ERROR )
   {
      snprintf( errorText, sizeof( errorText ), "cannot open file" );
      return NULL;
   }

   size = fsSeek( handle, 0, FS_END );
   fsSeek( handle, 0, FS_SET );

   if( size < 0 )
   {
      fsClose( handle );
      snprintf( errorText, sizeof( errorText ), "cannot read file" );
      return NULL;
   }

   data = ( char * )xgrab( ( size_t )size + 1 );

   if( fsRead( handle, data, ( size_t )size ) != ( size_t )size )
   {
      fsClose( handle );
      xfree( data );
      snprintf( errorText, sizeof( errorText ), "cannot read file" );
      return NULL;
   }

   fsClose( handle );
   doc = xmlParse( data, ( size_t )size );
   xfree( data );

   return doc;
}

/* ---------------------------------------------------------------------------------------------
   Writer
   --------------------------------------------------------------------------------------------- */

/* Two spaces for each level when indenting */
static void writeIndent( XML_BUF *buf, int indent, size_t depth )
{
   size_t i;

   if( indent )
   {
      for( i = 0; i < depth; i++ )
         xmlAppend( buf, "  ", 2 );
   }
}

/* A CDATA section; "]]>" in the text splits it into two */
static void writeCData( XML_BUF *buf, const char *text, size_t len )
{
   size_t start = 0;
   size_t i;

   xmlAppend( buf, "<![CDATA[", 9 );

   for( i = 0; i + 2 < len; i++ )
   {
      if( text[i] == ']' && text[i + 1] == ']' && text[i + 2] == '>' )
      {
         xmlAppend( buf, text + start, i + 2 - start );
         xmlAppend( buf, "]]><![CDATA[", 12 );
         start = i + 2;
      }
   }

   xmlAppend( buf, text + start, len - start );
   xmlAppend( buf, "]]>", 3 );
}

/* Whether the element has a text or CDATA child (it is then written without indenting) */
static int hasText( const XML_NODE *node )
{
   const XML_NODE *child;

   for( child = node->first; child != NULL; child = child->next )
   {
      if( isText( child ) )
         return 1;
   }

   return 0;
}

/* Write a node with its children */
static void writeNode( XML_BUF *buf, const XML_NODE *node, int indent, size_t depth, const char *eol )
{
   const XML_NODE *child;
   size_t i;
   int inner;

   switch( node->type )
   {
   case XML_TYPE_TEXT:
      xmlAppendEscaped( buf, node->text.data, node->text.len, 0 );
      return;

   case XML_TYPE_CDATA:
      writeCData( buf, node->text.data, node->text.len );
      return;

   case XML_TYPE_COMMENT:
      writeIndent( buf, indent, depth );
      xmlAppend( buf, "<!--", 4 );
      xmlAppend( buf, node->text.data, node->text.len );
      xmlAppend( buf, "-->", 3 );
      break;

   case XML_TYPE_PI:
      writeIndent( buf, indent, depth );
      xmlAppend( buf, "<?", 2 );
      xmlAppend( buf, node->name, strlen( node->name ) );
      if( node->text.len > 0 )
      {
         xmlAppend( buf, " ", 1 );
         xmlAppend( buf, node->text.data, node->text.len );
      }

      xmlAppend( buf, "?>", 2 );
      break;

   default:
      writeIndent( buf, indent, depth );
      xmlAppend( buf, "<", 1 );
      xmlAppend( buf, node->name, strlen( node->name ) );

      for( i = 0; i < node->attrCount; i++ )
      {
         xmlAppend( buf, " ", 1 );
         xmlAppend( buf, node->attrs[i].name, strlen( node->attrs[i].name ) );
         xmlAppend( buf, "=\"", 2 );
         xmlAppendEscaped( buf, node->attrs[i].value, node->attrs[i].valueLen, 1 );
         xmlAppend( buf, "\"", 1 );
      }

      if( node->first == NULL )
         xmlAppend( buf, "/>", 2 );
      else
      {
         inner = indent && !hasText( node );

         xmlAppend( buf, ">", 1 );
         if( inner )
            xmlAppend( buf, eol, strlen( eol ) );

         for( child = node->first; child != NULL; child = child->next )
            writeNode( buf, child, inner, depth + 1, eol );

         writeIndent( buf, inner, depth );
         xmlAppend( buf, "</", 2 );
         xmlAppend( buf, node->name, strlen( node->name ) );
         xmlAppend( buf, ">", 1 );
      }
      break;
   }

   if( indent )
      xmlAppend( buf, eol, strlen( eol ) );
}

/* Write a document (with the XML declaration) or a single node */
void xmlWrite( XML_BUF *buf, const XML_NODE *node, int indent, const char *eol )
{
   const XML_NODE *child;

   if( node->type == XML_TYPE_DOCUMENT )
   {
      xmlAppend( buf, declaration, sizeof( declaration ) - 1 );
      xmlAppend( buf, eol, strlen( eol ) );

      for( child = node->first; child != NULL; child = child->next )
         writeNode( buf, child, indent, 0, eol );
   }
   else
      writeNode( buf, node, indent, 0, eol );

   if( buf->data == NULL )
      xmlAppend( buf, "", 0 );
}

/* Write a document into a file; 0 with the error text on failure */
int xmlSave( const XML_NODE *node, const char *path, int indent, const char *eol )
{
   XML_BUF buf = { NULL, 0, 0 };
   int64_t handle;
   int ok;

   xmlWrite( &buf, node, indent, eol );

   handle = fsCreate( path, FC_NORMAL );
   if( handle == F_ERROR )
   {
      xmlBufFree( &buf );
      snprintf( errorText, sizeof( errorText ), "cannot create file" );
      return 0;
   }

   ok = fsWrite( handle, buf.data, buf.len ) == buf.len;
   fsClose( handle );
   xmlBufFree( &buf );

   if( !ok )
      snprintf( errorText, sizeof( errorText ), "cannot write file" );

   return ok;
}
