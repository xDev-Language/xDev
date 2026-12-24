/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev XML
 * File......: xml-api.c
 *
 */

#include "internal-xml.h"

#include <string.h>

/* ---------------------------------------------------------------------------------------------
   Document
   --------------------------------------------------------------------------------------------- */

// Create an empty document
// xml_New( ) --> pDoc
FUNC( XML_NEW )
{
   retptr( ctx, xmlNew() );
}

// Parse a UTF-8 string; returns NIL on error (see xml_Error())
// xml_Parse( cXml ) --> pDoc | NIL
FUNC( XML_PARSE )
{
   xmlRetNode( ctx, IIF( ARG_ISCHAR( ctx, 1 ), xmlParse( parc( ctx, 1 ), parclen( ctx, 1 ) ), NULL ) );
}

// Load and parse a file; returns NIL on error (see xml_Error())
// xml_Load( cFile ) --> pDoc | NIL
FUNC( XML_LOAD )
{
   xmlRetNode( ctx, IIF( ARG_ISCHAR( ctx, 1 ), xmlLoad( parc( ctx, 1 ) ), NULL ) );
}

// Serialize a document (with declaration) or a single node (indented by default, lines end with cEol, LF by default)
// xml_ToString( pDoc | pNode, [lIndent], [cEol] ) --> cXml
FUNC( XML_TOSTRING )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );
   int indent = IIF( ARG_ISLOG( ctx, 2 ), parl( ctx, 2 ), 1 );
   const char *eol = IIF( ARG_ISCHAR( ctx, 3 ), parc( ctx, 3 ), "\n" );
   XML_BUF buf = { NULL, 0, 0 };

   if( node != NULL )
   {
      xmlWrite( &buf, node, indent, eol );
      retclen_buffer( ctx, buf.data, buf.len );
   }
   else
      retc( ctx, "" );
}

// Save a document to a file (indented by default, lines end with cEol, LF by default)
// xml_Save( pDoc, cFile, [lIndent], [cEol] ) --> lSuccess
FUNC( XML_SAVE )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );
   int indent = IIF( ARG_ISLOG( ctx, 3 ), parl( ctx, 3 ), 1 );
   const char *eol = IIF( ARG_ISCHAR( ctx, 4 ), parc( ctx, 4 ), "\n" );
   int ok = node != NULL && ARG_ISCHAR( ctx, 2 );

   if( ok )
      ok = xmlSave( node, parc( ctx, 2 ), indent, eol );

   retl( ctx, ok );
}

// Release a document with all its nodes
// xml_Free( pDoc ) --> NIL
FUNC( XML_FREE )
{
   XML_NODE *doc = xmlParam( ctx, 1, 1 );

   if( doc != NULL && doc->type == XML_TYPE_DOCUMENT )
      xmlFree( doc );
}

// Description of the last parse or file error, empty when none
// xml_Error( ) --> cMessage
FUNC( XML_ERROR )
{
   retc( ctx, xmlError() );
}

/* ---------------------------------------------------------------------------------------------
   Navigation by elements
   --------------------------------------------------------------------------------------------- */

// Root element of a document
// xml_Root( pDoc ) --> pNode | NIL
FUNC( XML_ROOT )
{
   XML_NODE *doc = xmlParam( ctx, 1, 1 );

   if( doc != NULL && doc->type == XML_TYPE_DOCUMENT )
      xmlRetNode( ctx, xmlFirstElement( doc ) );
}

// Parent element; NIL for nodes directly in the document
// xml_Parent( pNode ) --> pNode | NIL
FUNC( XML_PARENT )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   if( node != NULL && xmlIsElement( node->parent ) )
      retptr( ctx, node->parent );
}

// First child element
// xml_First( pDoc | pNode ) --> pNode | NIL
FUNC( XML_FIRST )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );

   if( node != NULL )
      xmlRetNode( ctx, xmlFirstElement( node ) );
}

// Last child element
// xml_Last( pDoc | pNode ) --> pNode | NIL
FUNC( XML_LAST )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );

   if( node != NULL )
      xmlRetNode( ctx, xmlLastElement( node ) );
}

// Next sibling element
// xml_Next( pNode ) --> pNode | NIL
FUNC( XML_NEXT )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   if( node != NULL )
      xmlRetNode( ctx, xmlNextElement( node ) );
}

// Previous sibling element
// xml_Prev( pNode ) --> pNode | NIL
FUNC( XML_PREV )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   if( node != NULL )
      xmlRetNode( ctx, xmlPrevElement( node ) );
}

// Child elements, all or only those with the given name
// xml_Children( pDoc | pNode, [cName] ) --> { pNode, ... }
FUNC( XML_CHILDREN )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );
   int named = ARG_ISCHAR( ctx, 2 );
   const char *name = IIF( named, parc( ctx, 2 ), NULL );
   size_t len = IIF( named, parclen( ctx, 2 ), 0 );
   size_t count = 0;
   XML_NODE *child;
   ITEM *array;

   for( child = IIF( node != NULL, node->first, NULL ); child != NULL; child = child->next )
   {
      if( child->type != XML_TYPE_ELEMENT )
         continue;

      if( !named || ( strlen( child->name ) == len && memcmp( child->name, name, len ) == 0 ) )
         count++;
   }

   array = ItemArrayNew( count );
   count = 0;

   for( child = IIF( node != NULL, node->first, NULL ); child != NULL; child = child->next )
   {
      if( child->type != XML_TYPE_ELEMENT )
         continue;

      if( !named || ( strlen( child->name ) == len && memcmp( child->name, name, len ) == 0 ) )
         ArraySetPtr( array, ++count, child );
   }

   ItemReturn( ctx, array );
   ItemRelease( array );
}

// First child element with the given name
// xml_Child( pDoc | pNode, cName ) --> pNode | NIL
FUNC( XML_CHILD )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );

   if( node != NULL && ARG_ISCHAR( ctx, 2 ) )
      xmlRetNode( ctx, xmlChild( node, parc( ctx, 2 ), parclen( ctx, 2 ) ) );
}

// Element at a path of names separated by "/"; "name[n]" selects the n-th one, e.g. "library/book[2]/title"
// xml_Find( pDoc | pNode, cPath ) --> pNode | NIL
FUNC( XML_FIND )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );
   XML_NODE *found = IIF( node != NULL && ARG_ISCHAR( ctx, 2 ), xmlFind( node, parc( ctx, 2 ) ), NULL );

   if( found != node )
      xmlRetNode( ctx, found );
}

/* ---------------------------------------------------------------------------------------------
   Navigation by all nodes
   --------------------------------------------------------------------------------------------- */

// Node type: XML_TYPE_ELEMENT, XML_TYPE_TEXT, XML_TYPE_CDATA, XML_TYPE_COMMENT, XML_TYPE_PI or XML_TYPE_DOCUMENT
// xml_Type( pDoc | pNode ) --> nType
FUNC( XML_TYPE )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );

   retni( ctx, IIF( node != NULL, node->type, 0 ) );
}

// All child nodes of any type
// xml_Nodes( pDoc | pNode ) --> { pNode, ... }
FUNC( XML_NODES )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );
   size_t count = 0;
   XML_NODE *child;
   ITEM *array;

   for( child = IIF( node != NULL, node->first, NULL ); child != NULL; child = child->next )
      count++;

   array = ItemArrayNew( count );
   count = 0;

   for( child = IIF( node != NULL, node->first, NULL ); child != NULL; child = child->next )
      ArraySetPtr( array, ++count, child );

   ItemReturn( ctx, array );
   ItemRelease( array );
}

// First child node of any type
// xml_FirstNode( pDoc | pNode ) --> pNode | NIL
FUNC( XML_FIRSTNODE )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );

   if( node != NULL )
      xmlRetNode( ctx, node->first );
}

// Last child node of any type
// xml_LastNode( pDoc | pNode ) --> pNode | NIL
FUNC( XML_LASTNODE )
{
   XML_NODE *node = xmlParam( ctx, 1, 1 );

   if( node != NULL )
      xmlRetNode( ctx, node->last );
}

// Next sibling node of any type
// xml_NextNode( pNode ) --> pNode | NIL
FUNC( XML_NEXTNODE )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   if( node != NULL )
      xmlRetNode( ctx, node->next );
}

// Previous sibling node of any type
// xml_PrevNode( pNode ) --> pNode | NIL
FUNC( XML_PREVNODE )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   if( node != NULL )
      xmlRetNode( ctx, node->prev );
}

/* ---------------------------------------------------------------------------------------------
   Node
   --------------------------------------------------------------------------------------------- */

// Element name or processing instruction target; empty for other nodes
// xml_Name( pNode ) --> cName
FUNC( XML_NAME )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   retc( ctx, IIF( node != NULL && node->name != NULL, node->name, "" ) );
}

// Namespace prefix of the element name, empty when none
// xml_Prefix( pNode ) --> cPrefix
FUNC( XML_PREFIX )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   const char *colon = IIF( xmlIsElement( node ), strchr( node->name, ':' ), NULL );

   if( colon != NULL )
      retclen( ctx, node->name, ( size_t )( colon - node->name ) );
   else
      retc( ctx, "" );
}

// Element name without the namespace prefix
// xml_LocalName( pNode ) --> cName
FUNC( XML_LOCALNAME )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   const char *colon = IIF( xmlIsElement( node ), strchr( node->name, ':' ), NULL );

   if( colon != NULL )
      retc( ctx, colon + 1 );
   else
      retc( ctx, IIF( xmlIsElement( node ), node->name, "" ) );
}

// Namespace URI of the element, declared on it or on an ancestor; empty when none
// xml_Namespace( pNode ) --> cUri
FUNC( XML_NAMESPACE )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   size_t len = 0;
   const char *uri = IIF( xmlIsElement( node ), xmlNamespace( node, &len ), NULL );

   if( uri != NULL )
      retclen( ctx, uri, len );
   else
      retc( ctx, "" );
}

// Text of an element (its text and CDATA children joined) or the content of any other node
// xml_Text( pNode ) --> cText
FUNC( XML_TEXT )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   XML_BUF buf = { NULL, 0, 0 };

   if( node != NULL )
   {
      xmlGetText( node, &buf );

      if( buf.data != NULL )
      {
         retclen_buffer( ctx, buf.data, buf.len );
         return;
      }
   }

   retc( ctx, "" );
}

// Attribute value; NIL when the attribute does not exist
// xml_Attr( pNode, cName ) --> cValue | NIL
FUNC( XML_ATTR )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   XML_ATTRIBUTE *attr = NULL;

   if( node != NULL && ARG_ISCHAR( ctx, 2 ) )
      attr = xmlAttrGet( node, parc( ctx, 2 ), parclen( ctx, 2 ) );

   if( attr != NULL )
      retclen( ctx, attr->value, attr->valueLen );
}

// All attributes in document order
// xml_Attrs( pNode ) --> { { cName, cValue }, ... }
FUNC( XML_ATTRS )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   size_t count = IIF( node != NULL, node->attrCount, 0 );
   ITEM *array = ItemArrayNew( count );
   size_t i;

   for( i = 0; i < count; i++ )
   {
      ITEM *pair = ItemArrayNew( 2 );

      ArraySetC( pair, 1, node->attrs[i].name );
      ArraySetCL( pair, 2, node->attrs[i].value, node->attrs[i].valueLen );
      ArraySet( array, i + 1, pair );
      ItemRelease( pair );
   }

   ItemReturn( ctx, array );
   ItemRelease( array );
}

/* ---------------------------------------------------------------------------------------------
   Building
   --------------------------------------------------------------------------------------------- */

// Append a child element; a document accepts only one root element
// xml_Add( pDoc | pNode, cName, [cText] ) --> pNode | NIL
FUNC( XML_ADD )
{
   XML_NODE *parent = xmlParam( ctx, 1, 1 );
   XML_NODE *node;

   if( parent == NULL || !ARG_ISCHAR( ctx, 2 ) || !xmlCanHold( parent, XML_TYPE_ELEMENT, NULL ) )
      return;

   if( !xmlValidName( parc( ctx, 2 ), parclen( ctx, 2 ) ) )
      return;

   node = xmlAdd( parent, parc( ctx, 2 ), parclen( ctx, 2 ) );

   if( ARG_ISCHAR( ctx, 3 ) )
      xmlSetText( node, parc( ctx, 3 ), parclen( ctx, 3 ) );

   retptr( ctx, node );
}

// Append a text node to an element
// xml_AddText( pNode, cText ) --> pNode | NIL
FUNC( XML_ADDTEXT )
{
   XML_NODE *parent = xmlParam( ctx, 1, 0 );
   XML_NODE *node;

   if( !xmlIsElement( parent ) || !ARG_ISCHAR( ctx, 2 ) )
      return;

   node = xmlNodeNew( XML_TYPE_TEXT, NULL, 0, parc( ctx, 2 ), parclen( ctx, 2 ) );
   xmlLink( parent, node, NULL );

   retptr( ctx, node );
}

// Append a CDATA section to an element
// xml_AddCData( pNode, cText ) --> pNode | NIL
FUNC( XML_ADDCDATA )
{
   XML_NODE *parent = xmlParam( ctx, 1, 0 );
   XML_NODE *node;

   if( !xmlIsElement( parent ) || !ARG_ISCHAR( ctx, 2 ) )
      return;

   node = xmlNodeNew( XML_TYPE_CDATA, NULL, 0, parc( ctx, 2 ), parclen( ctx, 2 ) );
   xmlLink( parent, node, NULL );

   retptr( ctx, node );
}

// Append a comment to a document or an element
// xml_AddComment( pDoc | pNode, cText ) --> pNode | NIL
FUNC( XML_ADDCOMMENT )
{
   XML_NODE *parent = xmlParam( ctx, 1, 1 );
   XML_NODE *node;

   if( parent == NULL || !ARG_ISCHAR( ctx, 2 ) || !xmlCanHold( parent, XML_TYPE_COMMENT, NULL ) )
      return;

   node = xmlNodeNew( XML_TYPE_COMMENT, NULL, 0, NULL, 0 );
   xmlSetText( node, parc( ctx, 2 ), parclen( ctx, 2 ) );
   xmlLink( parent, node, NULL );

   retptr( ctx, node );
}

// Append a processing instruction <?cTarget cData?> to a document or an element
// xml_AddPI( pDoc | pNode, cTarget, [cData] ) --> pNode | NIL
FUNC( XML_ADDPI )
{
   XML_NODE *parent = xmlParam( ctx, 1, 1 );
   XML_NODE *node;
   const char *target;
   size_t len;
   int reserved;

   if( parent == NULL || !ARG_ISCHAR( ctx, 2 ) || !xmlCanHold( parent, XML_TYPE_PI, NULL ) )
      return;

   target = parc( ctx, 2 );
   len = parclen( ctx, 2 );
   if( !xmlValidName( target, len ) )
      return;

   /* The target "xml" in any case is reserved for the XML declaration */
   reserved = len == 3 && ( target[0] | 0x20 ) == 'x' && ( target[1] | 0x20 ) == 'm';
   reserved = reserved && ( target[2] | 0x20 ) == 'l';
   if( reserved )
      return;

   node = xmlNodeNew( XML_TYPE_PI, target, len, NULL, 0 );

   if( ARG_ISCHAR( ctx, 3 ) )
      xmlSetText( node, parc( ctx, 3 ), parclen( ctx, 3 ) );

   xmlLink( parent, node, NULL );

   retptr( ctx, node );
}

// Insert a new element before pRef, or after it when lAfter is .T.
// xml_Insert( pRef, cName, [cText], [lAfter] ) --> pNode | NIL
FUNC( XML_INSERT )
{
   XML_NODE *ref = xmlParam( ctx, 1, 0 );
   XML_NODE *node;

   if( ref == NULL || ref->parent == NULL || !xmlCanHold( ref->parent, XML_TYPE_ELEMENT, NULL ) )
      return;

   if( !ARG_ISCHAR( ctx, 2 ) || !xmlValidName( parc( ctx, 2 ), parclen( ctx, 2 ) ) )
      return;

   node = xmlElementNew( parc( ctx, 2 ), parclen( ctx, 2 ) );

   if( ARG_ISCHAR( ctx, 3 ) )
      xmlSetText( node, parc( ctx, 3 ), parclen( ctx, 3 ) );

   xmlLink( ref->parent, node, IIF( ARG_ISLOG( ctx, 4 ) && parl( ctx, 4 ), ref->next, ref ) );

   retptr( ctx, node );
}

// Append a deep copy of pNode to pParent, which may belong to another document
// xml_Clone( pNode, pParent ) --> pNode | NIL
FUNC( XML_CLONE )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   XML_NODE *parent = xmlParam( ctx, 2, 1 );
   XML_NODE *copy;

   if( node == NULL || parent == NULL || !xmlCanHold( parent, node->type, NULL ) )
      return;

   copy = xmlClone( node );
   xmlLink( parent, copy, NULL );

   retptr( ctx, copy );
}

// Move pNode to pParent, at the end or before pBefore (a child of pParent)
// xml_Move( pNode, pParent, [pBefore] ) --> lSuccess
FUNC( XML_MOVE )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   XML_NODE *parent = xmlParam( ctx, 2, 1 );
   XML_NODE *before = xmlParam( ctx, 3, 0 );
   int ok = node != NULL && parent != NULL;

   /* Not into itself, not before a node of another parent, and the root element stays */
   if( ok )
      ok = !xmlContains( node, parent ) && xmlCanHold( parent, node->type, node );

   if( ok && before != NULL )
      ok = before->parent == parent && before != node;

   if( ok && node->type == XML_TYPE_ELEMENT && node->parent != NULL )
      ok = node->parent->type != XML_TYPE_DOCUMENT;

   if( !ok )
   {
      retl( ctx, 0 );
      return;
   }

   xmlUnlink( node );
   xmlLink( parent, node, before );

   retl( ctx, 1 );
}

// Set an attribute of an element; a NIL value removes it
// xml_SetAttr( pNode, cName, [cValue] ) --> NIL
FUNC( XML_SETATTR )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   const char *value = IIF( ARG_ISCHAR( ctx, 3 ), parc( ctx, 3 ), NULL );
   size_t len = IIF( ARG_ISCHAR( ctx, 3 ), parclen( ctx, 3 ), 0 );

   if( xmlIsElement( node ) && ARG_ISCHAR( ctx, 2 ) && xmlValidName( parc( ctx, 2 ), parclen( ctx, 2 ) ) )
      xmlAttrSet( node, parc( ctx, 2 ), parclen( ctx, 2 ), value, len );
}

// Replace the text of an element (its text and CDATA children) or the content of any other node;
// NIL clears it
// xml_SetText( pNode, [cText] ) --> NIL
FUNC( XML_SETTEXT )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );
   const char *text = IIF( ARG_ISCHAR( ctx, 2 ), parc( ctx, 2 ), NULL );
   size_t len = IIF( ARG_ISCHAR( ctx, 2 ), parclen( ctx, 2 ), 0 );

   if( node != NULL )
      xmlSetText( node, text, len );
}

// Remove a node with all its children; the pointer is invalid afterwards
// xml_Remove( pNode ) --> NIL
FUNC( XML_REMOVE )
{
   XML_NODE *node = xmlParam( ctx, 1, 0 );

   if( node != NULL )
      xmlFree( node );
}

// Escape text for use in element content
// xml_Escape( cText ) --> cEscaped
FUNC( XML_ESCAPE )
{
   XML_BUF buf = { NULL, 0, 0 };

   if( ARG_ISCHAR( ctx, 1 ) && parclen( ctx, 1 ) > 0 )
   {
      xmlAppendEscaped( &buf, parc( ctx, 1 ), parclen( ctx, 1 ), 0 );
      retclen_buffer( ctx, buf.data, buf.len );
   }
   else
      retc( ctx, "" );
}
