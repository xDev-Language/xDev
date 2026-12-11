/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: classes.c
 *
 */

#include "classes.h"

#include <math.h>
#include <string.h>

/* The classes by handle, the message names and the method that runs now */
static CLASS **classes;
static size_t classCount;
static SYMBOL *symbols;
static int initialized;
static int releasing;
static METHOD_CONTEXT *methodContext;

/* The messages of the operators in the order of OO_OPERATOR */
static const char *operatorNames[OO_OP_MAX + 1] = {
   "__OPPLUS", "__OPMINUS", "__OPMULT", "__OPDIVIDE", "__OPMOD", "__OPPOWER", "__OPINC", "__OPDEC",
   "__OPEQUAL", "__OPEXACTEQUAL", "__OPNOTEQUAL", "__OPLESS", "__OPLESSEQUAL", "__OPGREATER",
   "__OPGREATEREQUAL", "__OPASSIGN", "__OPINSTRING", "__OPINCLUDE", "__OPNOT", "__OPAND", "__OPOR",
   "__OPARRAYINDEX", "__ENUMINDEX", "__ENUMBASE", "__ENUMVALUE", "__ENUMSTART", "__ENUMSKIP", "__ENUMSTOP",
   "__ENUMISFIRST", "__ENUMISLAST"
};

static const RESOLVED_METHOD *classFindMethod( const CLASS *classInfo, const char *message );
static int objectSendMethod( CALL_CTX *ctx, ITEM *result, ITEM *object,
                             const RESOLVED_METHOD *resolvedMethod, CLASS_HANDLE lookupClass, int32_t argc,
                             const ARG *args, int scopeCheck, int destructorCall, const char *attemptedMessage );

/* ---------------------------------------------------------------------------------------------
   Helpers
   --------------------------------------------------------------------------------------------- */

static void releaseRestore( int *previous )
{
   releasing = *previous;
}

static void methodRestore( METHOD_CONTEXT **previous )
{
   methodContext = *previous;
}

/* The end of a destructor call */
static void destructorLeave( ITEM *anchor )
{
   gcEndDestructor( anchor );
   ItemClear( anchor );
}

/* The method context of the call NULL when the call is not the method that runs now */
static const METHOD_CONTEXT *currentMethodContext( CALL_CTX *ctx )
{
   return IIF( ctx->methodContext == methodContext, methodContext, NULL );
}

/* ---------------------------------------------------------------------------------------------
   Message names
   --------------------------------------------------------------------------------------------- */

/* FNV-1a of a name without case */
static uint32_t symbolHash( const char *name, size_t length )
{
   uint32_t hash = 2166136261u;
   size_t i;

   for( i = 0; i < length; ++i )
   {
      int ch = ( unsigned char )name[i];

      if( ch >= 'a' && ch <= 'z' )
         ch -= 'a' - 'A';

      hash ^= ( uint32_t )ch;
      hash *= 16777619u;
   }

   return hash;
}

/* The symbol of a name, NULL when there is none */
static SYMBOL *symbolFind( const char *name )
{
   SYMBOL *symbol;
   size_t length = strlen( name );
   uint32_t hash = symbolHash( name, length );

   for( symbol = symbols; symbol != NULL; symbol = symbol->next )
   {
      if( symbol->hash == hash && symbol->length == length && xstricmp( symbol->name, name ) == 0 )
         return symbol;
   }

   return NULL;
}

/* The symbol of a name, created on the first use, names are stored in upper case */
static SYMBOL *symbolIntern( const char *name )
{
   SYMBOL *symbol = symbolFind( name );
   size_t length;
   uint32_t hash;

   if( symbol != NULL )
      return symbol;

   length = strlen( name );
   hash = symbolHash( name, length );

   symbol = ( SYMBOL * )xgrab( sizeof( SYMBOL ) );
   symbol->name = xstrdup( name );
   xstrupr( symbol->name );
   symbol->length = length;
   symbol->hash = hash;
   symbol->next = symbols;
   symbols = symbol;

   return symbol;
}

/* The symbol of prefix + propertyName, created when create is 1 */
static SYMBOL *propertySymbol( const char *prefix, const char *propertyName, int create )
{
   size_t prefixLength;
   size_t propertyLength;
   char *name;
   SYMBOL *symbol;

   if( propertyName == NULL )
      return NULL;

   prefixLength = strlen( prefix );
   propertyLength = strlen( propertyName );

   if( propertyLength > SIZE_MAX - prefixLength - 1 )
      return NULL;

   name = ( char * )xgrab( prefixLength + propertyLength + 1 );
   memcpy( name, prefix, prefixLength );
   memcpy( name + prefixLength, propertyName, propertyLength + 1 );
   symbol = IIF( create, symbolIntern( name ), symbolFind( name ) );
   xfree( name );

   return symbol;
}

/* ---------------------------------------------------------------------------------------------
   Building a class
   --------------------------------------------------------------------------------------------- */

/* A class that can still be changed, NULL while the classes are released */
static CLASS *classGetMutable( CLASS_HANDLE classHandle )
{
   return IIF( releasing, NULL, ( CLASS * )clsGet( classHandle ) );
}

/* A message defined by the class itself */
static METHOD *classFindOwnMethod( CLASS *classInfo, const SYMBOL *message )
{
   size_t i;

   for( i = 0; i < classInfo->methodCount; ++i )
   {
      METHOD *method = &classInfo->methods[i];

      if( method->message == message )
         return method;
   }

   return NULL;
}

/* A message defined by the class itself, by name without case */
static METHOD *classFindOwnMethodByName( CLASS *classInfo, const char *message )
{
   size_t i;

   for( i = 0; i < classInfo->methodCount; ++i )
   {
      METHOD *method = &classInfo->methods[i];

      if( xstricmp( method->message->name, message ) == 0 )
         return method;
   }

   return NULL;
}

/* The position of a method in the methods of the class, SIZE_MAX for NULL */
static size_t classMethodIndex( const CLASS *classInfo, const METHOD *method )
{
   if( method == NULL )
      return SIZE_MAX;

   return ( size_t )( method - classInfo->methods );
}

/* The method at a position, NULL for SIZE_MAX */
static METHOD *classMethodAt( CLASS *classInfo, size_t index )
{
   if( index == SIZE_MAX )
      return NULL;

   return &classInfo->methods[index];
}

/* Room for one more method, the destructor and the operators point into the methods, so they move too */
static int classGrowMethods( CLASS *classInfo )
{
   size_t capacity;
   size_t destructorIndex;
   size_t operatorIndices[OO_OP_MAX + 1];
   size_t i;

   if( classInfo->methodCount < classInfo->methodCapacity )
      return 1;

   capacity = IIF( classInfo->methodCapacity == 0, 4, classInfo->methodCapacity * 2 );

   if( capacity < classInfo->methodCapacity || capacity > SIZE_MAX / sizeof( METHOD ) )
      return 0;

   destructorIndex = classMethodIndex( classInfo, classInfo->destructor );
   for( i = 0; i <= OO_OP_MAX; ++i )
      operatorIndices[i] = classMethodIndex( classInfo, classInfo->ownOperators[i] );

   classInfo->methods = ( METHOD * )xreallocArray( classInfo->methods, capacity, sizeof( METHOD ) );
   classInfo->destructor = classMethodAt( classInfo, destructorIndex );
   for( i = 0; i <= OO_OP_MAX; ++i )
      classInfo->ownOperators[i] = classMethodAt( classInfo, operatorIndices[i] );

   classInfo->methodCapacity = capacity;

   return 1;
}

/* The messages a method answers: DATA also answers _name, ACCESS and ASSIGN answer the property name */
static size_t methodPublicMessages( SYMBOL *message, OO_MESSAGE_TYPE kind, SYMBOL **messages )
{
   const char *name = message->name;

   messages[0] = message;
   switch( kind )
   {
   case OO_MSG_DATA:
   case OO_MSG_CLASSDATA:
      messages[1] = propertySymbol( "_", name, 1 );
      return 2;

   case OO_MSG_ACCESS:
      messages[0] = symbolIntern( name + strlen( "__ACCESS_" ) );
      break;

   case OO_MSG_CLSACCESS:
      messages[0] = symbolIntern( name + strlen( "__CLSACCESS_" ) );
      break;

   case OO_MSG_ASSIGN:
      messages[0] = propertySymbol( "_", name + strlen( "__ASSIGN_" ), 1 );
      break;

   case OO_MSG_CLSASSIGN:
      messages[0] = propertySymbol( "_", name + strlen( "__CLSASSIGN_" ), 1 );
      break;

   default:
      break;
   }

   return 1;
}

/* A new method of the class NULL when one of its messages is taken by another method */
static METHOD *classAddMethod( CLASS *classInfo, SYMBOL *message, OO_MESSAGE_TYPE kind )
{
   METHOD *method = classFindOwnMethod( classInfo, message );
   SYMBOL *messages[2];
   size_t count, i, j, k;

   if( method != NULL )
      return IIF( method->kind == kind, method, NULL );

   count = methodPublicMessages( message, kind, messages );
   for( i = 0; i < classInfo->methodCount; ++i )
   {
      METHOD *other = &classInfo->methods[i];
      SYMBOL *existing[2];
      size_t existingCount = methodPublicMessages( other->message, other->kind, existing );

      for( j = 0; j < count; ++j )
      {
         for( k = 0; k < existingCount; ++k )
         {
            if( messages[j] == existing[k] )
               return NULL;
         }
      }
   }

   if( classInfo->methodCount == UINT32_MAX || !classGrowMethods( classInfo ) )
      return NULL;

   method = &classInfo->methods[classInfo->methodCount++];
   *method = ( METHOD ){ 0 };
   method->handle = ( METHOD_HANDLE )classInfo->methodCount;
   method->message = message;
   method->definingClass = classInfo->handle;
   method->kind = kind;
   method->scope = OO_CLSTP_EXPORTED;

   return method;
}

/* Append a class handle to a growing list */
static int classAppendHandle( CLASS_HANDLE **values, size_t *count, size_t *capacity, CLASS_HANDLE value )
{
   CLASS_HANDLE *newValues;
   size_t newCapacity;

   if( *count == *capacity )
   {
      newCapacity = IIF( *capacity == 0, 4, *capacity * 2 );

      if( newCapacity < *capacity || newCapacity > SIZE_MAX / sizeof( CLASS_HANDLE ) )
         return 0;

      newValues = ( CLASS_HANDLE * )xreallocArray( *values, newCapacity, sizeof( CLASS_HANDLE ) );
      *values = newValues;
      *capacity = newCapacity;
   }

   ( *values )[( *count )++] = value;

   return 1;
}

/* Is the class handle in the lineage of the class? */
static int classHasHandle( const CLASS *classInfo, CLASS_HANDLE classHandle )
{
   size_t i;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      if( classInfo->lineage[i] == classHandle )
         return 1;
   }

   return 0;
}

/* Is the class the given class or one of its descendants? */
static int classHasAncestor( const CLASS *classInfo, CLASS_HANDLE classHandle )
{
   size_t i;

   if( classInfo->handle == classHandle )
      return 1;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i] );

      if( parent != NULL && classHasAncestor( parent, classHandle ) )
         return 1;
   }

   return 0;
}

/* A PROTECTED message is open to the class that defines it and to its descendants */
static int classCanAccessProtected( CLASS_HANDLE senderHandle, CLASS_HANDLE ownerHandle )
{
   const CLASS *sender = clsGet( senderHandle );

   return sender != NULL && classHasAncestor( sender, ownerHandle );
}

/* Is the class a friend of the class? */
static int classHasFriend( const CLASS *classInfo, CLASS_HANDLE friendHandle )
{
   size_t i;

   for( i = 0; i < classInfo->friendCount; ++i )
   {
      if( classInfo->friends[i] == friendHandle )
         return 1;
   }

   return 0;
}

/* Where the instance data of a class of the lineage starts in an object */
static size_t classDataOffset( const CLASS *classInfo, CLASS_HANDLE definingClass )
{
   size_t i;
   size_t offset = 0;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      const CLASS *owner = clsGet( classInfo->lineage[i] );

      if( owner->handle == definingClass )
         return offset;

      offset += owner->ownDataCount;
   }

   return 0;
}

/* Is a class variable SHARED with the subclasses? */
static int classClassDataIsShared( const CLASS *classInfo, size_t dataIndex )
{
   size_t i;

   for( i = 0; i < classInfo->methodCount; ++i )
   {
      const METHOD *method = &classInfo->methods[i];

      if( method->kind == OO_MSG_CLASSDATA && method->dataIndex == dataIndex )
         return method->scope & OO_CLSTP_SHARED;
   }

   return 0;
}

/* Does the class keep its own copy of a class variable of owner? */
static int classStoresClassData( const CLASS *classInfo, const CLASS *owner, size_t dataIndex )
{
   return owner == classInfo || !classClassDataIsShared( owner, dataIndex );
}

/* The position (from 1) of a class variable in the class data of the class 0 when it has none */
static size_t classClassDataIndex( const CLASS *classInfo, CLASS_HANDLE definingClass, size_t dataIndex )
{
   size_t i;
   size_t index = 0;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      const CLASS *owner = clsGet( classInfo->lineage[i] );
      size_t j;

      for( j = 0; j < owner->ownClassDataCount; ++j )
      {
         if( classStoresClassData( classInfo, owner, j + 1 ) )
         {
            ++index;

            if( owner->handle == definingClass && j + 1 == dataIndex )
               return index;
         }
      }
   }

   return 0;
}

/* Set the initial value of a class variable defined by the class */
static int classSetOwnClassData( CLASS *classInfo, size_t dataIndex, const ITEM *initialValue )
{
   ITEM nilItem = ITEM_NIL_INIT;
   size_t capacity;
   size_t i;

   if( dataIndex > classInfo->ownClassDataCapacity )
   {
      capacity = IIF( classInfo->ownClassDataCapacity == 0, 4, classInfo->ownClassDataCapacity );

      while( capacity < dataIndex )
      {
         if( capacity > SIZE_MAX / 2 || capacity > SIZE_MAX / sizeof( ITEM ) / 2 )
            return 0;

         capacity *= 2;
      }

      classInfo->ownClassData = ( ITEM * )xreallocArray( classInfo->ownClassData, capacity, sizeof( ITEM ) );
      classInfo->ownClassDataCapacity = capacity;
   }

   for( i = classInfo->ownClassDataCount; i < dataIndex; ++i )
      classInfo->ownClassData[i] = nilItem;

   if( classInfo->ownClassDataCount < dataIndex )
      classInfo->ownClassDataCount = dataIndex;

   if( initialValue != NULL )
      ItemCopy( &classInfo->ownClassData[dataIndex - 1], initialValue );
   else
      ItemClear( &classInfo->ownClassData[dataIndex - 1] );

   return 1;
}

/* Put a method into the method table of the class, with the place of its data in this class */
static void classSetResolvedMethod( CLASS *classInfo, METHOD *method )
{
   size_t mask = classInfo->methodTableCapacity - 1;
   size_t slot = method->message->hash & mask;
   RESOLVED_METHOD *entry;

   while( classInfo->methodTable[slot].method != NULL )
   {
      if( classInfo->methodTable[slot].method->message == method->message )
         break;

      slot = ( slot + 1 ) & mask;
   }

   entry = &classInfo->methodTable[slot];
   if( entry->method == NULL )
      ++classInfo->methodTableCount;

   entry->method = method;
   if( method->kind == OO_MSG_DATA )
      entry->dataIndex = classDataOffset( classInfo, method->definingClass ) + method->dataIndex;
   else if( method->kind == OO_MSG_CLASSDATA )
      entry->dataIndex = classClassDataIndex( classInfo, method->definingClass, method->dataIndex );
   else
      entry->dataIndex = 0;
}

/* Append a class to the lineage of the class */
static int classAddLineage( CLASS *classInfo, CLASS_HANDLE handle )
{
   return classAppendHandle( &classInfo->lineage, &classInfo->lineageCount, &classInfo->lineageCapacity, handle );
}

/* The lineage: the classes of the parents in order, then the class itself */
static int classBuildLineage( CLASS *classInfo )
{
   size_t i;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i] );
      size_t j;

      for( j = 0; j < parent->lineageCount; ++j )
      {
         CLASS_HANDLE handle = parent->lineage[j];

         if( classHasHandle( classInfo, handle ) )
            continue;

         if( !classAddLineage( classInfo, handle ) )
            return 0;
      }
   }

   return classAddLineage( classInfo, classInfo->handle );
}

/* The class data: the class variables of the lineage, copied from the parents or from the own values */
static int classBuildClassData( CLASS *classInfo )
{
   ITEM nilItem = ITEM_NIL_INIT;
   size_t count = 0;
   size_t i;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      const CLASS *owner = clsGet( classInfo->lineage[i] );
      size_t j;

      for( j = 0; j < owner->ownClassDataCount; ++j )
      {
         if( classStoresClassData( classInfo, owner, j + 1 ) )
         {
            if( count == SIZE_MAX )
               return 0;

            ++count;
         }
      }
   }

   if( count > SIZE_MAX / sizeof( ITEM ) )
      return 0;

   if( count == 0 )
      return 1;

   classInfo->classData = ( ITEM * )xgrabArray( count, sizeof( ITEM ) );
   classInfo->classDataCount = count;

   for( i = 0; i < count; ++i )
      classInfo->classData[i] = nilItem;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      const CLASS *owner = clsGet( classInfo->lineage[i] );
      const CLASS *source = classInfo;
      size_t j;

      if( owner != classInfo )
      {
         for( j = 0; j < classInfo->parentCount; ++j )
         {
            const CLASS *parent = clsGet( classInfo->parents[j] );

            if( classHasHandle( parent, owner->handle ) )
            {
               source = parent;
               break;
            }
         }
      }

      for( j = 0; j < owner->ownClassDataCount; ++j )
      {
         size_t targetIndex;

         if( !classStoresClassData( classInfo, owner, j + 1 ) )
            continue;

         targetIndex = classClassDataIndex( classInfo, owner->handle, j + 1 );

         if( source == classInfo )
            ItemCopy( &classInfo->classData[targetIndex - 1], &classInfo->ownClassData[j] );
         else
         {
            size_t sourceIndex = classClassDataIndex( source, owner->handle, j + 1 );

            ItemCopy( &classInfo->classData[targetIndex - 1], &source->classData[sourceIndex - 1] );
         }
      }
   }

   for( i = 0; i < classInfo->methodCount; ++i )
   {
      METHOD *method = &classInfo->methods[i];

      if( method->kind == OO_MSG_CLASSDATA && method->scope & OO_CLSTP_SHARED )
         method->ownOffset = classClassDataIndex( classInfo, classInfo->handle, method->dataIndex );
   }

   return 1;
}

/* The method table: the methods of the parents, the last parent first, then the own methods */
static int classBuildMethodTable( CLASS *classInfo )
{
   size_t capacity = 4;
   size_t maximum = classInfo->methodCount;
   size_t i;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i] );

      if( maximum > SIZE_MAX - parent->methodTableCount )
         return 0;

      maximum += parent->methodTableCount;
   }

   if( maximum > SIZE_MAX / 2 )
      return 0;

   while( capacity < maximum * 2 )
   {
      if( capacity > SIZE_MAX / 2 || capacity > SIZE_MAX / sizeof( RESOLVED_METHOD ) / 2 )
         return 0;

      capacity *= 2;
   }

   classInfo->methodTable = ( RESOLVED_METHOD * )xgrabzArray( capacity, sizeof( RESOLVED_METHOD ) );
   classInfo->methodTableCapacity = capacity;

   for( i = classInfo->parentCount; i > 0; --i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i - 1] );
      size_t j;

      for( j = 0; j < parent->methodTableCapacity; ++j )
      {
         if( parent->methodTable[j].method != NULL )
            classSetResolvedMethod( classInfo, parent->methodTable[j].method );
      }
   }

   for( i = 0; i < classInfo->methodCount; ++i )
      classSetResolvedMethod( classInfo, &classInfo->methods[i] );

   return 1;
}

/* The methods of the operators, found once when the class is associated */
static void classBuildOperators( CLASS *classInfo )
{
   size_t operation;

   for( operation = 0; operation <= OO_OP_MAX; ++operation )
      classInfo->operators[operation] = classFindMethod( classInfo, operatorNames[operation] );
}

/* ---------------------------------------------------------------------------------------------
   Finding messages
   --------------------------------------------------------------------------------------------- */

/* A message in the method table of the class, by name without case, NULL when there is none */
static const RESOLVED_METHOD *classFindMethod( const CLASS *classInfo, const char *message )
{
   uint32_t hash;
   size_t slot;

   if( classInfo->methodTableCapacity == 0 )
      return NULL;

   hash = symbolHash( message, strlen( message ) );
   slot = hash & ( classInfo->methodTableCapacity - 1 );

   while( classInfo->methodTable[slot].method != NULL )
   {
      const RESOLVED_METHOD *method = &classInfo->methodTable[slot];

      if( method->method->message->hash == hash && xstricmp( method->method->message->name, message ) == 0 )
         return method;

      slot = ( slot + 1 ) & ( classInfo->methodTableCapacity - 1 );
   }

   return NULL;
}

/* The ACCESS (no argument) or ASSIGN (one argument) method of a property */
static const RESOLVED_METHOD *classFindPropertyMethod( const CLASS *classInfo, const char *propertyName,
                                                            int32_t argc )
{
   const char *prefix;
   SYMBOL *symbol;

   if( propertyName[0] == '_' && argc == 1 )
      ++propertyName;

   if( argc == 0 )
      prefix = "__ACCESS_";
   else if( argc == 1 )
      prefix = "__ASSIGN_";
   else
      return NULL;

   symbol = propertySymbol( prefix, propertyName, 0 );

   return IIF( symbol != NULL, classFindMethod( classInfo, symbol->name ), NULL );
}

/* The class ACCESS (no argument) or class ASSIGN (one argument) method of a property */
static const RESOLVED_METHOD *classFindClassPropertyMethod( const CLASS *classInfo,
                                                                 const char *propertyName, int32_t argc )
{
   const char *prefix;
   SYMBOL *symbol;

   if( propertyName[0] == '_' && argc == 1 )
      ++propertyName;

   if( argc == 0 )
      prefix = "__CLSACCESS_";
   else if( argc == 1 )
      prefix = "__CLSASSIGN_";
   else
      return NULL;

   symbol = propertySymbol( prefix, propertyName, 0 );

   return IIF( symbol != NULL, classFindMethod( classInfo, symbol->name ), NULL );
}

/* The message of DELEGATE that gives the object: a method or an ACCESS */
static const RESOLVED_METHOD *classFindDelegateObject( const CLASS *classInfo, const char *objectMessage )
{
   const RESOLVED_METHOD *method = classFindMethod( classInfo, objectMessage );

   return IIF( method != NULL, method, classFindPropertyMethod( classInfo, objectMessage, 0 ) );
}

/* The method of a message: a method, an ACCESS or ASSIGN, _name of a variable or a class property */
static const RESOLVED_METHOD *classResolveMessage( const CLASS *classInfo, const char *message, int32_t argc,
                                                   int classOnly )
{
   const RESOLVED_METHOD *method = classFindMethod( classInfo, message );

   if( method == NULL && !classOnly )
      method = classFindPropertyMethod( classInfo, message, argc );

   if( method == NULL && message[0] == '_' && argc == 1 )
   {
      const RESOLVED_METHOD *data = classFindMethod( classInfo, message + 1 );

      if( data != NULL )
      {
         OO_MESSAGE_TYPE kind = data->method->kind;

         if( kind == OO_MSG_CLASSDATA || ( !classOnly && kind == OO_MSG_DATA ) )
            method = data;
      }
   }

   if( method == NULL )
      method = classFindClassPropertyMethod( classInfo, message, argc );

   return method;
}

/* The method of a message sent from a method: a NONVIRTUAL or an own HIDDEN message of the sending class wins */
static const RESOLVED_METHOD *classResolveCall( CALL_CTX *ctx, const CLASS *classInfo, const char *message,
                                                int32_t argc, int classOnly )
{
   const METHOD_CONTEXT *sender = currentMethodContext( ctx );

   if( sender != NULL && classHasAncestor( classInfo, sender->definingClass ) )
   {
      const CLASS *owner = clsGet( sender->definingClass );
      const RESOLVED_METHOD *local = classResolveMessage( owner, message, argc, classOnly );

      if( local != NULL )
      {
         uint32_t scope = local->method->scope;
         int ownHidden = ( scope & OO_CLSTP_HIDDEN ) && local->method->definingClass == owner->handle;

         if( ( scope & OO_CLSTP_NONVIRTUAL ) || ownHidden )
            return local;
      }
   }

   return classResolveMessage( classInfo, message, argc, classOnly );
}

/* ---------------------------------------------------------------------------------------------
   Scope checks
   --------------------------------------------------------------------------------------------- */

/* Can the method that runs now send a HIDDEN or PROTECTED message? */
static int classCanAccess( CALL_CTX *ctx, const METHOD *method )
{
   const METHOD_CONTEXT *sender = currentMethodContext( ctx );
   const CLASS *owner;

   if( !( method->scope & ( OO_CLSTP_HIDDEN | OO_CLSTP_PROTECTED ) ) )
      return 1;

   owner = clsGet( method->definingClass );
   if( sender == NULL )
      return 0;

   if( sender->definingClass == method->definingClass )
      return 1;

   if( classHasFriend( owner, sender->definingClass ) )
      return 1;

   if( method->scope & OO_CLSTP_HIDDEN )
      return 0;

   return classCanAccessProtected( sender->definingClass, method->definingClass );
}

/* 1, or error 3001 when the message is out of scope */
static int classCheckAccess( CALL_CTX *ctx, ITEM *result, const METHOD *method )
{
   if( classCanAccess( ctx, method ) )
      return 1;

   return errorRaiseNamed( result, 3001, method->message->name );
}

/* READONLY guards a member from outside: the methods of the class that defines it, of its subclasses and of
   its friends may write it */
static int classWritesReadonly( CALL_CTX *ctx, const METHOD *member )
{
   const METHOD_CONTEXT *sender = currentMethodContext( ctx );
   const CLASS *owner = clsGet( member->definingClass );

   if( sender == NULL )
      return 0;

   if( classCanAccessProtected( sender->definingClass, member->definingClass ) )
      return 1;

   return owner != NULL && classHasFriend( owner, sender->definingClass );
}

/* Is the member READONLY for the method that runs now? */
static int classReadonlyFor( CALL_CTX *ctx, const METHOD *member )
{
   return ( member->scope & OO_CLSTP_READONLY ) && !classWritesReadonly( ctx, member );
}

/* May the message write? An assignment to a READONLY variable or property is refused */
static int classAllowsWrite( CALL_CTX *ctx, const CLASS *classInfo, const METHOD *method, int32_t argc )
{
   OO_MESSAGE_TYPE kind = method->kind;
   const char *name = method->message->name;
   const char *property = NULL;
   const RESOLVED_METHOD *getter = NULL;
   const RESOLVED_METHOD *ownerGetter = NULL;
   int classProperty = kind == OO_MSG_CLSASSIGN;
   int assignment = kind == OO_MSG_DATA || kind == OO_MSG_CLASSDATA || kind == OO_MSG_ASSIGN || classProperty;

   if( argc == 0 )
      return 1;

   if( kind == OO_MSG_ASSIGN )
      property = name + strlen( "__ASSIGN_" );
   else if( classProperty )
      property = name + strlen( "__CLSASSIGN_" );
   else if( name[0] == '_' && name[1] != '_' )
   {
      property = name + 1;
      assignment = 1;
   }

   if( property != NULL )
   {
      getter = classResolveMessage( classInfo, property, 0, classProperty );
      ownerGetter = classResolveMessage( clsGet( method->definingClass ), property, 0, classProperty );
   }

   if( !assignment )
      return 1;

   if( classReadonlyFor( ctx, method ) )
      return 0;

   if( getter != NULL && classReadonlyFor( ctx, getter->method ) )
      return 0;

   return ownerGetter == NULL || !classReadonlyFor( ctx, ownerGetter->method );
}

/* 1, or error 3002 when the message may not write */
static int classCheckReadonly( CALL_CTX *ctx, ITEM *result, const CLASS *classInfo, const METHOD *method,
                               int32_t argc )
{
   if( classAllowsWrite( ctx, classInfo, method, argc ) )
      return 1;

   return errorRaiseNamed( result, 3002, method->message->name );
}

/* Check a message and its arguments before sending it */
static int messageArguments( ITEM *result, const char *message, int32_t argc, const ARG *args )
{
   int32_t i;

   if( result == NULL )
      return 0;

   if( message == NULL || *message == '\0' )
      return errorRaiseNamed( result, 3000, "message" );

   if( argc < 0 || ( argc > 0 && args == NULL ) )
      return errorRaiseNamed( result, 3003, message );

   for( i = 0; i < argc; ++i )
   {
      if( args[i].value == NULL )
         return errorRaiseNamed( result, 3003, message );
   }

   return 1;
}

/* The number of arguments a kind of method takes */
static int methodAcceptsArity( const METHOD *method, int32_t argc )
{
   switch( method->kind )
   {
   case OO_MSG_ACCESS:
   case OO_MSG_CLSACCESS:
   case OO_MSG_DESTRUCTOR:
      return argc == 0;

   case OO_MSG_ASSIGN:
   case OO_MSG_CLSASSIGN:
      return argc == 1;

   case OO_MSG_DATA:
   case OO_MSG_CLASSDATA:
      return argc <= 1;

   default:
      return 1;
   }
}

/* 1, or error 3003 for a wrong number of arguments */
static int methodArity( ITEM *result, const METHOD *method, int32_t argc )
{
   if( methodAcceptsArity( method, argc ) )
      return 1;

   return errorRaiseNamed( result, 3003, method->message->name );
}

/* Is there a variable or a property of this name, with or without the leading _? */
static int classPropertyExists( const CLASS *classInfo, const char *message, int classOnly )
{
   const char *property = IIF( message[0] == '_', message + 1, message );
   const RESOLVED_METHOD *data = classFindMethod( classInfo, property );

   if( data != NULL )
   {
      OO_MESSAGE_TYPE kind = data->method->kind;

      if( kind == OO_MSG_CLASSDATA || ( !classOnly && kind == OO_MSG_DATA ) )
         return 1;
   }

   if( !classOnly )
   {
      if( classFindPropertyMethod( classInfo, property, 0 ) != NULL )
         return 1;

      if( classFindPropertyMethod( classInfo, property, 1 ) != NULL )
         return 1;
   }

   if( classFindClassPropertyMethod( classInfo, property, 0 ) != NULL )
      return 1;

   return classFindClassPropertyMethod( classInfo, property, 1 ) != NULL;
}

/* Does ON ERROR already handle this message for this object? */
static int onErrorActive( const ITEM *object, const char *message )
{
   const METHOD_CONTEXT *frame;

   for( frame = methodContext; frame != NULL; frame = frame->previous )
   {
      if( frame->attemptedMessage == NULL || frame->self == NULL )
         continue;

      if( ArrayId( frame->self ) == ArrayId( object ) && xstricmp( frame->attemptedMessage, message ) == 0 )
         return 1;
   }

   return 0;
}

/* ---------------------------------------------------------------------------------------------
   Typed instance variables
   --------------------------------------------------------------------------------------------- */

/* Does a value fit a non numeric type after AS? NIL fits every type but DATE */
int ItemIsValueType( const ITEM *item, OO_VALUE_TYPE valueType )
{
   if( valueType == OO_VALUE_DATE )
      return IS_DATE( item );

   if( ITEM_TYPERAW( item ) == IT_NIL )
      return 1;

   switch( valueType )
   {
   case OO_VALUE_ARRAY:
      return IS_ARRAY( item ) && objGetClass( item ) == 0;

   case OO_VALUE_CODEBLOCK:
      return ITEM_TYPERAW( item ) == IT_BLOCK;

   case OO_VALUE_OBJECT:
      return objGetClass( item ) != 0;

   case OO_VALUE_HASH:
      return IS_HASH( item );

   default:
      return 0;
   }
}

/* Error 3107: the value has a wrong type */
static int typeError( ITEM *result )
{
   return errorRaiseNamed( result, 3107, "typed conversion" );
}

/* Convert a value to the type of a typed variable, error 3107 for a wrong type, 3105 out of range */
static int dataConvert( ITEM *result, OO_VALUE_TYPE valueType, ITEM *value )
{
   static const int bits[] = { 8, 16, 32, 64, 8, 16, 32, 64 };
   ITEMTYPE type = ITEM_TYPERAW( value );
   int signedTarget, width;
   uint64_t limit, magnitude;
   double whole, upper, lower;

   switch( valueType )
   {
   case OO_VALUE_ANY:
      return 1;

   case OO_VALUE_LOGIC:
      return IIF( type == IT_LOGICAL, 1, typeError( result ) );

   case OO_VALUE_STRING:
      return IIF( type == IT_STRING, 1, typeError( result ) );

   case OO_VALUE_PTR:
      return IIF( type == IT_NIL || type == IT_POINTER, 1, typeError( result ) );

   case OO_VALUE_ARRAY:
   case OO_VALUE_CODEBLOCK:
   case OO_VALUE_OBJECT:
   case OO_VALUE_DATE:
   case OO_VALUE_HASH:
      return IIF( ItemIsValueType( value, valueType ), 1, typeError( result ) );

   case OO_VALUE_FLOAT32:
   case OO_VALUE_FLOAT64:
      if( type == IT_INTEGER )
         ItemPutND( value, ( double )value->u.integer );
      else if( type == IT_UINT64 )
         ItemPutND( value, ( double )value->u.unsignedInteger );
      else if( type != IT_DOUBLE )
         return typeError( result );

      if( valueType == OO_VALUE_FLOAT32 )
      {
         float single = ( float )value->u.dbl;

         if( isinf( single ) && !isinf( value->u.dbl ) )
            return errorRaiseNamed( result, 3105, "typed conversion" );

         value->u.dbl = ( double )single;
      }

      return 1;

   default:
      break;
   }

   signedTarget = valueType <= OO_VALUE_INT64;
   width = bits[valueType - OO_VALUE_INT8];
   limit = IIF( signedTarget, UINT64_MAX >> ( 65 - width ), UINT64_MAX >> ( 64 - width ) );

   if( type == IT_DOUBLE )
   {
      whole = trunc( value->u.dbl );
      upper = ldexp( 1.0, width - signedTarget );
      lower = IIF( signedTarget, -upper, 0.0 );
      if( !( whole >= lower && whole < upper ) )
         return errorRaiseNamed( result, 3105, "typed conversion" );

      if( whole < 0 )
         ItemPutNInt( value, ( int64_t )whole );
      else
      {
         ItemClear( value );
         value->type = IT_UINT64;
         value->u.unsignedInteger = ( uint64_t )whole;
      }

      type = ITEM_TYPERAW( value );
   }

   if( type == IT_INTEGER )
   {
      magnitude = IIF( value->u.integer < 0, ( uint64_t )-( value->u.integer + 1 ), ( uint64_t )value->u.integer );
      if( magnitude > limit || ( value->u.integer < 0 && !signedTarget ) )
         return errorRaiseNamed( result, 3105, "typed conversion" );
   }
   else if( type == IT_UINT64 )
   {
      if( value->u.unsignedInteger > limit )
         return errorRaiseNamed( result, 3105, "typed conversion" );
   }
   else
      return typeError( result );

   if( valueType == OO_VALUE_UINT64 && type == IT_INTEGER )
   {
      magnitude = ( uint64_t )value->u.integer;
      value->type = IT_UINT64;
      value->u.unsignedInteger = magnitude;
   }
   else if( valueType != OO_VALUE_UINT64 && type == IT_UINT64 )
      ItemPutNInt( value, ( int64_t )value->u.unsignedInteger );

   return 1;
}

/* Read (no argument) or assign (one argument) a class variable, a SHARED one lives in the defining class */
static int classDataSend( CALL_CTX *ctx, ITEM *result, const CLASS *actual, const METHOD *method,
                          int32_t argc, const ARG *args )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const CLASS *storage;
   size_t index;

   if( method->scope & OO_CLSTP_SHARED )
   {
      storage = clsGet( method->definingClass );
      index = method->ownOffset;
   }
   else
   {
      storage = actual;
      index = classClassDataIndex( actual, method->definingClass, method->dataIndex );
   }

   if( index == 0 || index > storage->classDataCount )
      return errorRaiseNamed( result, 3000, method->message->name );

   if( argc == 0 )
   {
      ItemCopy( result, &storage->classData[index - 1] );
      return 1;
   }

   ItemCopy( &value, args[0].value );
   if( !dataConvert( result, method->valueType, &value ) )
   {
      ItemClear( result );
      return 0;
   }

   if( ItemAssign( ctx, &storage->classData[index - 1], &value ) )
      ItemCopy( result, &storage->classData[index - 1] );
   else
      ItemClear( result );

   ItemClear( &value );

   return 1;
}

/* Every DELEGATE needs an object message that is not VIRTUAL */
static int classValidateDelegates( const CLASS *classInfo )
{
   size_t i;

   for( i = 0; i < classInfo->methodCount; ++i )
   {
      const METHOD *method = &classInfo->methods[i];
      const RESOLVED_METHOD *delegateObject;

      if( method->kind != OO_MSG_DELEGATE )
         continue;

      if( method->delegateObject == NULL || method->delegateMessage == NULL )
         return 0;

      delegateObject = classFindDelegateObject( classInfo, method->delegateObject->name );

      if( delegateObject == NULL || delegateObject->method->kind == OO_MSG_VIRTUAL )
         return 0;
   }

   return 1;
}

/* Is a class of this name a parent of the class, at any depth? */
static int classIsParent( const CLASS *classInfo, const char *parentName )
{
   size_t i;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i] );

      if( parent != NULL && parent->name != NULL )
      {
         if( xstricmp( parent->name->name, parentName ) == 0 || classIsParent( parent, parentName ) )
            return 1;
      }
   }

   return 0;
}

/* ---------------------------------------------------------------------------------------------
   Start and end of the class system
   --------------------------------------------------------------------------------------------- */

/* The class system is ready */
void clsInit( void )
{
   initialized = 1;
}

/* Mark the INLINE blocks of all classes for the garbage collector */
void clsGCVisitInline( void )
{
   size_t i, j;

   for( i = 0; i < classCount; ++i )
   {
      if( classes[i] == NULL )
         continue;

      for( j = 0; j < classes[i]->methodCount; ++j )
         gcMarkItem( &classes[i]->methods[j].inlineBlock );
   }
}

/* Clear the INLINE blocks the garbage collector found dead */
void clsGCClearDeadInline( void )
{
   size_t i, j;

   for( i = 0; i < classCount; ++i )
   {
      if( classes[i] == NULL )
         continue;

      for( j = 0; j < classes[i]->methodCount; ++j )
      {
         ITEM *block = &classes[i]->methods[j].inlineBlock;

         if( gcIsDeadBlock( block ) )
            ItemClear( block );
      }
   }
}

/* Release all classes at the end of the program, error 3000 while objects or class data are still alive */
static void clsRelease( void *cargo )
{
   SYMBOL *symbol;
   size_t i, j;

   UNUSED( cargo );
   if( !initialized || releasing )
      return;

   int previous __attribute__( ( cleanup( releaseRestore ) ) ) = releasing;

   releasing = 1;

   if( methodContext != NULL || gcIsBusy() )
      goto busy;

   for( i = 0; i < classCount; ++i )
   {
      CLASS *classInfo = classes[i];

      if( classInfo == NULL )
         continue;

      for( j = 0; j < classInfo->classDataCount; ++j )
         ItemClear( &classInfo->classData[j] );

      for( j = 0; j < classInfo->ownClassDataCount; ++j )
         ItemClear( &classInfo->ownClassData[j] );
   }

   gcCollectClasses();
   if( gcHasObjects() )
      goto busy;

   for( i = 0; i < classCount; ++i )
   {
      CLASS *classInfo = classes[i];

      if( classInfo == NULL )
         continue;

      for( j = 0; j < classInfo->methodCount; ++j )
         ItemClear( &classInfo->methods[j].inlineBlock );
   }

   gcCollect();
   if( gcHasObjects() )
      goto busy;

   for( i = 0; i < classCount; ++i )
   {
      const CLASS *classInfo = classes[i];

      if( classInfo == NULL )
         continue;

      for( j = 0; j < classInfo->classDataCount; ++j )
      {
         if( classInfo->classData[j].type != IT_NIL )
            goto busy;
      }

      for( j = 0; j < classInfo->ownClassDataCount; ++j )
      {
         if( classInfo->ownClassData[j].type != IT_NIL )
            goto busy;
      }
   }

   for( i = 0; i < classCount; ++i )
   {
      CLASS *classInfo = classes[i];

      if( classInfo == NULL )
         continue;

      xfree( classInfo->classData );
      xfree( classInfo->ownClassData );
      xfree( classInfo->methodTable );
      xfree( classInfo->methods );
      xfree( classInfo->lineage );
      xfree( classInfo->friends );
      xfree( classInfo->parents );
      xfree( classInfo );
   }

   xfree( classes );
   classes = NULL;
   classCount = 0;
   methodContext = NULL;

   while( symbols != NULL )
   {
      symbol = symbols;
      symbols = symbol->next;
      xfree( symbol->name );
      xfree( symbol );
   }

   initialized = 0;
   return;

busy:
   {
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

      errorRaiseNamed( &result, 3000, "class shutdown: active objects, callbacks or class data" );
   }
}

/* Release all classes, errors stay inside */
void clsReleaseAll( void )
{
   gcCleanup( clsRelease, NULL );
}

/* ---------------------------------------------------------------------------------------------
   Defining classes
   --------------------------------------------------------------------------------------------- */

/* A class that can still get members: it exists and is not associated yet */
static CLASS *classOpen( CLASS_HANDLE classHandle )
{
   CLASS *classInfo = classGetMutable( classHandle );

   if( classInfo == NULL || classInfo->associated )
      return NULL;

   return classInfo;
}

/* Is a name given and not empty? */
static int nameValid( const char *name )
{
   return name != NULL && *name != '\0';
}

/* A new class with instanceDataCount own instance variables, 0 when the name is taken or not valid */
CLASS_HANDLE clsCreate( size_t instanceDataCount, const char *className )
{
   CLASS *classInfo;
   SYMBOL *name;

   if( releasing )
      return 0;

   if( !initialized )
      clsInit();

   if( !nameValid( className ) )
      return 0;

   if( instanceDataCount > ( size_t )INT64_MAX || instanceDataCount > SIZE_MAX / sizeof( ITEM ) )
      return 0;

   if( classCount == UINT32_MAX || classCount == SIZE_MAX / sizeof( CLASS * ) )
      return 0;

   if( clsFindClass( className, NULL ) != 0 )
      return 0;

   name = symbolIntern( className );
   classInfo = ( CLASS * )xgrab( sizeof( CLASS ) );
   *classInfo = ( CLASS ){ 0 };
   classInfo->handle = ( CLASS_HANDLE )( classCount + 1 );
   classInfo->name = name;
   classInfo->factoryName = name;
   classInfo->ownDataCount = instanceDataCount;

   classes = ( CLASS ** )xreallocArray( classes, classCount + 1, sizeof( CLASS * ) );
   classes[classCount++] = classInfo;

   return classInfo->handle;
}

/* METHOD */
int clsAdd( CLASS_HANDLE classHandle, const char *methodName, METHODPTR function )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || !nameValid( methodName ) || function == NULL )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( methodName ), OO_MSG_METHOD );
   if( method == NULL )
      return 0;

   method->function = function;

   return 1;
}

/* CLASSMETHOD */
int clsAddClassMethod( CLASS_HANDLE classHandle, const char *methodName, METHODPTR function )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || !nameValid( methodName ) || function == NULL )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( methodName ), OO_MSG_CLSMTHD );
   if( method == NULL )
      return 0;

   method->function = function;

   return 1;
}

/* DATA at position dataIndex (from 1) of the own instance variables */
int clsAddData( CLASS_HANDLE classHandle, const char *dataName, size_t dataIndex )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || !nameValid( dataName ) )
      return 0;

   if( dataIndex == 0 || dataIndex > classInfo->ownDataCount )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( dataName ), OO_MSG_DATA );
   if( method == NULL )
      return 0;

   method->dataIndex = dataIndex;

   return 1;
}

/* VIRTUAL */
int clsAddVirtual( CLASS_HANDLE classHandle, const char *methodName )
{
   CLASS *classInfo = classOpen( classHandle );

   if( classInfo == NULL || !nameValid( methodName ) )
      return 0;

   return classAddMethod( classInfo, symbolIntern( methodName ), OO_MSG_VIRTUAL ) != NULL;
}

/* METHOD ... INLINE with a block */
int clsAddInline( CLASS_HANDLE classHandle, const char *methodName, const ITEM *block )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || !nameValid( methodName ) || block == NULL || block->type != IT_BLOCK )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( methodName ), OO_MSG_INLINE );
   if( method == NULL )
      return 0;

   ItemCopy( &method->inlineBlock, block );

   return 1;
}

/* ON ERROR */
int clsAddOnError( CLASS_HANDLE classHandle, METHODPTR function )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || function == NULL )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( "__ONERROR" ), OO_MSG_ONERROR );
   if( method == NULL )
      return 0;

   method->function = function;
   classInfo->hasOnError = 1;

   return 1;
}

/* An ACCESS, ASSIGN, class ACCESS or class ASSIGN method stored under prefix + the property name */
static int classAddProperty( CLASS_HANDLE classHandle, const char *prefix, const char *propertyName,
                             METHODPTR function, OO_MESSAGE_TYPE kind )
{
   CLASS *classInfo = classOpen( classHandle );
   SYMBOL *message;
   METHOD *method;

   if( classInfo == NULL || !nameValid( propertyName ) || function == NULL )
      return 0;

   message = propertySymbol( prefix, propertyName, 1 );
   if( message == NULL )
      return 0;

   method = classAddMethod( classInfo, message, kind );
   if( method == NULL )
      return 0;

   method->function = function;

   return 1;
}

/* ACCESS */
int clsAddAccess( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function )
{
   return classAddProperty( classHandle, "__ACCESS_", propertyName, function, OO_MSG_ACCESS );
}

/* ASSIGN */
int clsAddAssign( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function )
{
   return classAddProperty( classHandle, "__ASSIGN_", propertyName, function, OO_MSG_ASSIGN );
}

/* Class ACCESS */
int clsAddClassAccess( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function )
{
   return classAddProperty( classHandle, "__CLSACCESS_", propertyName, function, OO_MSG_CLSACCESS );
}

/* Class ASSIGN */
int clsAddClassAssign( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function )
{
   return classAddProperty( classHandle, "__CLSASSIGN_", propertyName, function, OO_MSG_CLSASSIGN );
}

/* DELEGATE: the message goes on as delegateMessage to the object that objectMessage returns */
int clsAddDelegate( CLASS_HANDLE classHandle, const char *methodName, const char *objectMessage,
                    const char *delegateMessage )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || !nameValid( methodName ) )
      return 0;

   if( !nameValid( objectMessage ) || !nameValid( delegateMessage ) )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( methodName ), OO_MSG_DELEGATE );
   if( method == NULL )
      return 0;

   method->delegateObject = symbolIntern( objectMessage );
   method->delegateMessage = symbolIntern( delegateMessage );

   return 1;
}

/* CLASSDATA at position dataIndex (from 1) of the own class variables */
int clsAddClassData( CLASS_HANDLE classHandle, const char *dataName, size_t dataIndex,
                     const ITEM *initialValue )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || !nameValid( dataName ) || dataIndex == 0 )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( dataName ), OO_MSG_CLASSDATA );
   if( method == NULL || !classSetOwnClassData( classInfo, dataIndex, initialValue ) )
      return 0;

   method->dataIndex = dataIndex;

   return 1;
}

/* The type after AS of a DATA or CLASSDATA */
int clsSetDataType( CLASS_HANDLE classHandle, const char *dataName, OO_VALUE_TYPE valueType )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || dataName == NULL || valueType > OO_VALUE_HASH )
      return 0;

   method = classFindOwnMethodByName( classInfo, dataName );
   if( method == NULL || ( method->kind != OO_MSG_DATA && method->kind != OO_MSG_CLASSDATA ) )
      return 0;

   method->valueType = valueType;

   return 1;
}

/* DESTRUCTOR */
int clsAddDestructor( CLASS_HANDLE classHandle, METHODPTR function )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || function == NULL )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( "__DESTRUCTOR" ), OO_MSG_DESTRUCTOR );
   if( method == NULL )
      return 0;

   method->function = function;
   classInfo->destructor = method;
   classInfo->hasDestructor = 1;

   return 1;
}

/* OPERATOR */
int clsAddOperator( CLASS_HANDLE classHandle, OO_OPERATOR operation, METHODPTR function )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;

   if( classInfo == NULL || ( unsigned int )operation > OO_OP_MAX || function == NULL )
      return 0;

   method = classAddMethod( classInfo, symbolIntern( operatorNames[operation] ), OO_MSG_METHOD );
   if( method == NULL )
      return 0;

   method->function = function;
   classInfo->ownOperators[operation] = method;

   return 1;
}

/* The scope of a message: one of EXPORTED, PROTECTED, HIDDEN (EXPORTED without one), with READONLY,
   NONVIRTUAL or SHARED (only CLASSDATA), a property is found by its name or by _name */
int clsSetScope( CLASS_HANDLE classHandle, const char *message, uint32_t scope )
{
   CLASS *classInfo = classOpen( classHandle );
   METHOD *method;
   uint32_t visibility = scope & ( OO_CLSTP_EXPORTED | OO_CLSTP_PROTECTED | OO_CLSTP_HIDDEN );

   if( classInfo == NULL || !nameValid( message ) )
      return 0;

   if( scope & ~( uint32_t )OO_CLSTP_SUPPORTED )
      return 0;

   if( visibility != 0 && ( visibility & ( visibility - 1 ) ) != 0 )
      return 0;

   if( visibility == 0 )
      scope |= OO_CLSTP_EXPORTED;

   method = classFindOwnMethodByName( classInfo, message );
   if( method == NULL )
   {
      const char *prefixes[] = { "__ACCESS_", "__ASSIGN_", "__CLSACCESS_", "__CLSASSIGN_" };
      int setter = message[0] == '_';
      const char *property = IIF( setter, message + 1, message );
      size_t i;

      for( i = IIF( setter, 1, 0 ); i < 4 && method == NULL; i += IIF( setter, 2, 1 ) )
      {
         SYMBOL *symbol = propertySymbol( prefixes[i], property, 0 );

         if( symbol != NULL )
            method = classFindOwnMethod( classInfo, symbol );
      }
   }

   if( method == NULL )
      return 0;

   if( ( scope & OO_CLSTP_SHARED ) && method->kind != OO_MSG_CLASSDATA )
      return 0;

   method->scope = scope;

   return 1;
}

/* FRIEND CLASS */
int clsAddFriendClass( CLASS_HANDLE classHandle, CLASS_HANDLE friendHandle )
{
   CLASS *classInfo = classOpen( classHandle );

   if( classInfo == NULL || clsGet( friendHandle ) == NULL || classHasFriend( classInfo, friendHandle ) )
      return 0;

   return classAppendHandle( &classInfo->friends, &classInfo->friendCount, &classInfo->friendCapacity,
                             friendHandle );
}

/* INHERIT: the parent must be associated and must not descend from the class */
int clsAddParent( CLASS_HANDLE classHandle, CLASS_HANDLE parentHandle )
{
   CLASS *classInfo = classOpen( classHandle );
   const CLASS *parent = clsGet( parentHandle );
   size_t i;

   if( classInfo == NULL || parent == NULL || !parent->associated )
      return 0;

   if( classHasAncestor( parent, classHandle ) )
      return 0;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      if( classInfo->parents[i] == parentHandle )
         return 0;
   }

   return classAppendHandle( &classInfo->parents, &classInfo->parentCount, &classInfo->parentCapacity,
                             parentHandle );
}

/* Forget what clsAssociate() built */
static void classResetAssociation( CLASS *classInfo )
{
   size_t i;

   for( i = 0; i < classInfo->classDataCount; ++i )
      ItemClear( &classInfo->classData[i] );

   xfree( classInfo->classData );
   xfree( classInfo->methodTable );
   xfree( classInfo->lineage );
   classInfo->classData = NULL;
   classInfo->classDataCount = 0;
   classInfo->methodTable = NULL;
   classInfo->methodTableCount = 0;
   classInfo->methodTableCapacity = 0;
   classInfo->lineage = NULL;
   classInfo->lineageCount = 0;
   classInfo->lineageCapacity = 0;
   memset( classInfo->operators, 0, sizeof( classInfo->operators ) );
}

/* Remove a class that is not associated */
int clsDiscard( CLASS_HANDLE classHandle )
{
   CLASS *classInfo = classGetMutable( classHandle );
   size_t i;

   if( classInfo == NULL || classInfo->associated )
      return 0;

   releasing = 1;
   classes[classHandle - 1] = NULL;
   classResetAssociation( classInfo );

   for( i = 0; i < classInfo->ownClassDataCount; ++i )
      ItemClear( &classInfo->ownClassData[i] );

   for( i = 0; i < classInfo->methodCount; ++i )
      ItemClear( &classInfo->methods[i].inlineBlock );

   xfree( classInfo->ownClassData );
   xfree( classInfo->methods );
   xfree( classInfo->friends );
   xfree( classInfo->parents );
   xfree( classInfo );
   releasing = 0;

   return 1;
}

/* 1 when a method of a class has its code in [start, start + size): a DLL module that defined the class */
int clsUsesCode( const void *start, size_t size )
{
   const uintptr_t first = ( uintptr_t )start;
   size_t i;
   size_t m;

   for( i = 0; i < classCount; ++i )
   {
      const CLASS *classInfo = classes[i];

      if( classInfo == NULL )
         continue;

      for( m = 0; m < classInfo->methodCount; ++m )
      {
         const uintptr_t code = ( uintptr_t )classInfo->methods[m].function;

         if( code >= first && code - first < size )
            return 1;
      }
   }

   return 0;
}

/* Finish a class: lineage, class data, method table and operators, a class that fails is discarded */
int clsAssociate( CLASS_HANDLE classHandle )
{
   CLASS *classInfo = classGetMutable( classHandle );
   const RESOLVED_METHOD *onError;
   size_t instanceDataCount = 0;
   size_t i;

   if( classInfo == NULL )
      return 0;

   if( classInfo->associated )
      return 1;

   classResetAssociation( classInfo );

   if( !classBuildLineage( classInfo ) )
      goto failed;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      const CLASS *owner = clsGet( classInfo->lineage[i] );

      if( instanceDataCount > SIZE_MAX - owner->ownDataCount )
         goto failed;

      instanceDataCount += owner->ownDataCount;
   }

   classInfo->instanceDataCount = instanceDataCount;
   if( instanceDataCount > ( size_t )INT64_MAX || instanceDataCount > SIZE_MAX / sizeof( ITEM ) )
      goto failed;

   if( !classBuildClassData( classInfo ) )
      goto failed;

   classInfo->hasDestructor = classInfo->destructor != NULL;
   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      if( clsGet( classInfo->lineage[i] )->destructor != NULL )
      {
         classInfo->hasDestructor = 1;
         break;
      }
   }

   if( !classBuildMethodTable( classInfo ) )
      goto failed;

   onError = classFindMethod( classInfo, "__ONERROR" );
   classInfo->hasOnError = onError != NULL && onError->method->kind == OO_MSG_ONERROR;

   if( !classValidateDelegates( classInfo ) )
      goto failed;

   classBuildOperators( classInfo );
   classInfo->associated = 1;

   return 1;

failed:
   clsDiscard( classHandle );

   return 0;
}

/* Is the class finished? */
int clsIsAssociated( CLASS_HANDLE classHandle )
{
   const CLASS *classInfo = clsGet( classHandle );

   return classInfo != NULL && classInfo->associated;
}

/* The class of a handle, NULL when there is none */
const CLASS *clsGet( CLASS_HANDLE classHandle )
{
   if( !initialized || classHandle == 0 || classHandle > classCount )
      return NULL;

   return classes[classHandle - 1];
}

/* ---------------------------------------------------------------------------------------------
   Base classes registered on the first use
   --------------------------------------------------------------------------------------------- */

/* The classes being registered now, to find a cycle, a class that failed is discarded */
typedef struct CLASS_REQUIRE
{
   const char *name;
   struct CLASS_REQUIRE *previous;
   int discard;
} CLASS_REQUIRE;

static CLASS_REQUIRE *classRequire;

/* The end of a registration: a class whose factory did not finish is discarded */
static void requireRestore( CLASS_REQUIRE *frame )
{
   classRequire = frame->previous;
   if( frame->discard )
      clsDiscard( clsFindClass( frame->name, NULL ) );
}

/* The class of a name, the factory function creates it when it is not associated yet */
CLASS_HANDLE clsRequire( const char *className, FUNCPTR factory )
{
   CLASS_HANDLE handle;
   CLASS_REQUIRE *previous;
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( className == NULL || *className == '\0' || factory == NULL )
   {
      errorRaiseNamed( &result, 3000, "base class registration" );
      return 0;
   }

   handle = clsFindClass( className, NULL );
   if( handle != 0 && clsIsAssociated( handle ) )
      return handle;

   for( previous = classRequire; previous != NULL; previous = previous->previous )
   {
      if( xstricmp( previous->name, className ) == 0 )
      {
         errorRaiseNamed( &result, 3000, "cyclic class registration" );
         return 0;
      }
   }

   {
      CLASS_REQUIRE frame __attribute__( ( cleanup( requireRestore ) ) ) = { className, classRequire, 0 };
      CALL_CTX call = { NULL, 0, &result, NULL, NULL };

      frame.discard = handle == 0;
      classRequire = &frame;
      factory( &call );
      frame.discard = 0;
   }

   ItemClear( &result );
   handle = clsFindClass( className, NULL );
   if( !clsIsAssociated( handle ) )
   {
      clsDiscard( handle );
      errorRaiseNamed( &result, 3000, className );
      return 0;
   }

   return handle;
}

/* A new object for a class function, inside the registration of the same class the result stays NIL */
int clsFactoryCreate( CALL_CTX *ctx, ITEM *result, CLASS_HANDLE classHandle )
{
   const CLASS *classInfo = clsGet( classHandle );

   if( classInfo == NULL || !classInfo->associated )
      return 0;

   if( classRequire != NULL && xstricmp( classRequire->name, classInfo->name->name ) == 0 )
   {
      ItemClear( result );
      return 1;
   }

   return objCreate( ctx, result, classHandle );
}

/* The end of a class function: associate the class and return a new object */
int clsReturn( CALL_CTX *ctx, CLASS_HANDLE classHandle )
{
   if( !clsAssociate( classHandle ) || !clsFactoryCreate( ctx, ctx->result, classHandle ) )
      return errorRaiseNamed( ctx->result, 3000, "class factory" );

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Class information
   --------------------------------------------------------------------------------------------- */

/* The handle of a class by its name or by its class function name, 0 when there is none */
CLASS_HANDLE clsFindClass( const char *className, const char *classFunction )
{
   size_t i;

   if( !initialized )
      return 0;

   for( i = 0; i < classCount; ++i )
   {
      const CLASS *classInfo = classes[i];
      const SYMBOL *factory;

      if( classInfo == NULL )
         continue;

      if( className != NULL && classInfo->name != NULL && xstricmp( classInfo->name->name, className ) == 0 )
         return classInfo->handle;

      factory = classInfo->factoryName;
      if( classFunction != NULL && factory != NULL && xstricmp( factory->name, classFunction ) == 0 )
         return classInfo->handle;
   }

   return 0;
}

/* The name of a class */
const char *clsName( CLASS_HANDLE classHandle )
{
   const CLASS *classInfo = clsGet( classHandle );

   return IIF( classInfo != NULL && classInfo->name != NULL, classInfo->name->name, NULL );
}

/* The name of the class function of a class */
const char *clsFuncName( CLASS_HANDLE classHandle )
{
   const CLASS *classInfo = clsGet( classHandle );

   return IIF( classInfo != NULL && classInfo->factoryName != NULL, classInfo->factoryName->name, NULL );
}

/* The message of a method handle */
const char *clsMethodName( CLASS_HANDLE classHandle, METHOD_HANDLE methodHandle )
{
   const CLASS *classInfo = clsGet( classHandle );
   size_t i;

   if( classInfo == NULL )
      return NULL;

   for( i = 0; i < classInfo->methodCount; ++i )
   {
      const METHOD *method = &classInfo->methods[i];

      if( method->handle == methodHandle )
         return method->message->name;
   }

   return NULL;
}

/* Is a class of this name a parent of the class? */
int clsIsParent( CLASS_HANDLE classHandle, const char *parentName )
{
   const CLASS *classInfo = clsGet( classHandle );

   return classInfo != NULL && parentName != NULL && classIsParent( classInfo, parentName );
}

/* Does the class or one of its ancestors have a destructor? */
int clsHasDestructor( CLASS_HANDLE classHandle )
{
   const CLASS *classInfo = clsGet( classHandle );

   return classInfo != NULL && classInfo->hasDestructor;
}

/* ---------------------------------------------------------------------------------------------
   Objects
   --------------------------------------------------------------------------------------------- */

/* A message of the class of an object */
const RESOLVED_METHOD *objFindMethod( const ITEM *object, const char *message )
{
   const CLASS *classInfo = clsGet( objGetClass( object ) );

   if( classInfo == NULL || message == NULL )
      return NULL;

   return classFindMethod( classInfo, message );
}

/* The class handle of an object, 0 for any other value */
CLASS_HANDLE objGetClass( const ITEM *item )
{
   return ArrayClass( item );
}

/* Make an array an object of a class */
int objSetClass( ITEM *item, CLASS_HANDLE classHandle )
{
   if( clsGet( classHandle ) == NULL )
      return 0;

   return ArraySetClass( item, classHandle );
}

/* A new object, the initial values of DATA come from the __XDEV_INITDATA method of each class of the lineage */
int objCreate( CALL_CTX *ctx, ITEM *result, CLASS_HANDLE classHandle )
{
   const CLASS *classInfo = clsGet( classHandle );
   size_t i;

   if( classInfo == NULL || !classInfo->associated || classInfo->instanceDataCount > ( size_t )INT64_MAX )
      return 0;

   if( !ArrayNew( result, ( int64_t )classInfo->instanceDataCount ) )
      return 0;

   if( !ArraySetClass( result, classHandle ) )
      return 0;

   for( i = 0; i < classInfo->lineageCount; ++i )
   {
      CLASS *owner = ( CLASS * )clsGet( classInfo->lineage[i] );
      METHOD *initializer = classFindOwnMethodByName( owner, "__XDEV_INITDATA" );
      RESOLVED_METHOD resolved = { initializer, 0 };
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      int success;

      if( initializer == NULL )
         continue;

      success = objectSendMethod( ctx, &value, result, &resolved, owner->handle, 0, NULL, 0, 0, NULL );
      ItemClear( &value );
      if( !success )
      {
         ItemClear( result );
         return 0;
      }
   }

   return 1;
}

/* Read (no argument) or assign (one argument) an instance variable at dataIndex of the object */
static int dataSend( CALL_CTX *ctx, ITEM *result, ITEM *object, size_t dataIndex, OO_VALUE_TYPE valueType,
                     int32_t argc, const ARG *args )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( argc == 0 )
      return ArrayGet( object, dataIndex, result );

   if( argc != 1 )
   {
      ItemClear( result );
      return 0;
   }

   ItemCopy( &value, args[0].value );
   if( !dataConvert( result, valueType, &value ) )
   {
      ItemClear( &value );
      ItemClear( result );
      return 0;
   }

   if( !ItemAssign( ctx, ArrayGetItemPtr( object, dataIndex ), &value ) )
   {
      ItemClear( &value );
      ItemClear( result );
      return 0;
   }

   ArrayGet( object, dataIndex, result );
   ItemClear( &value );

   return 1;
}

/* Is the message a class message: CLASSMETHOD, class ACCESS or class ASSIGN? */
static int isClassMessage( OO_MESSAGE_TYPE kind )
{
   return kind == OO_MSG_CLSMTHD || kind == OO_MSG_CLSACCESS || kind == OO_MSG_CLSASSIGN;
}

/* Is the message a function or block to call: METHOD, ON ERROR, INLINE, ACCESS, ASSIGN, or the destructor? */
static int isCallable( const METHOD *method, int destructorCall )
{
   switch( method->kind )
   {
   case OO_MSG_METHOD:
   case OO_MSG_ONERROR:
   case OO_MSG_INLINE:
   case OO_MSG_ACCESS:
   case OO_MSG_ASSIGN:
      return 1;

   case OO_MSG_DESTRUCTOR:
      return destructorCall;

   default:
      return 0;
   }
}

/* DELEGATE: the message goes on to the object that the object message returns */
static int delegateSend( ITEM *result, ITEM *object, const METHOD *method, CLASS_HANDLE lookupClass,
                         int32_t argc, const ARG *args, const char *attemptedMessage )
{
   METHOD_CONTEXT *previous __attribute__( ( cleanup( methodRestore ) ) ) = methodContext;
   ITEM delegateObject __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   const CLASS *classInfo = clsGet( lookupClass );
   const RESOLVED_METHOD *objectMethod = NULL;
   const METHOD_CONTEXT *frame;
   METHOD_CONTEXT context;
   CALL_CTX call;
   int success = 0;

   /* The same delegation already runs for this object: a cycle */
   for( frame = methodContext; frame != NULL; frame = frame->previous )
   {
      if( frame->self == NULL || ArrayId( frame->self ) != ArrayId( object ) )
         continue;

      if( frame->definingClass == method->definingClass && frame->method == method->handle )
         return errorRaiseNamed( result, 3000, method->message->name );
   }

   context.self = object;
   context.objectClass = objGetClass( object );
   context.lookupClass = lookupClass;
   context.definingClass = method->definingClass;
   context.method = method->handle;
   context.attemptedMessage = attemptedMessage;
   context.previous = previous;
   methodContext = &context;

   call.args = args;
   call.argc = argc;
   call.result = result;
   call.self = object;
   call.methodContext = &context;

   if( classInfo != NULL )
      objectMethod = classFindDelegateObject( classInfo, method->delegateObject->name );

   if( objectMethod != NULL )
      success = objectSendMethod( &call, &delegateObject, object, objectMethod, lookupClass, 0, NULL, 1, 0, NULL );

   if( success )
      success = objSend( &call, result, &delegateObject, method->delegateMessage->name, argc, args );
   else
      ItemClear( result );

   return success;
}

/* Send a found method to an object: checks of scope, arguments and READONLY, then the variable, the delegation
   or the call */
static int objectSendMethod( CALL_CTX *ctx, ITEM *result, ITEM *object,
                             const RESOLVED_METHOD *resolvedMethod, CLASS_HANDLE lookupClass, int32_t argc,
                             const ARG *args, int scopeCheck, int destructorCall, const char *attemptedMessage )
{
   const METHOD *method = resolvedMethod->method;
   const CLASS *actual = clsGet( objGetClass( object ) );

   if( scopeCheck && !classCheckAccess( ctx, result, method ) )
      return 0;

   if( !methodArity( result, method, argc ) )
      return 0;

   if( !classCheckReadonly( ctx, result, actual, method, argc ) )
      return 0;

   if( method->kind == OO_MSG_DATA )
   {
      size_t dataIndex = classDataOffset( actual, method->definingClass ) + method->dataIndex;

      return dataSend( ctx, result, object, dataIndex, method->valueType, argc, args );
   }

   if( method->kind == OO_MSG_CLASSDATA )
      return classDataSend( ctx, result, actual, method, argc, args );

   if( method->kind == OO_MSG_DELEGATE )
      return delegateSend( result, object, method, lookupClass, argc, args, attemptedMessage );

   if( isCallable( method, destructorCall ) )
   {
      METHOD_CONTEXT *previous __attribute__( ( cleanup( methodRestore ) ) ) = methodContext;
      METHOD_CONTEXT context;
      CALL_CTX call;

      context.self = object;
      context.objectClass = objGetClass( object );
      context.lookupClass = lookupClass;
      context.definingClass = method->definingClass;
      context.method = method->handle;
      context.attemptedMessage = attemptedMessage;
      context.previous = previous;
      methodContext = &context;

      call = ( CALL_CTX ){ args, argc, result, object, &context };
      if( method->kind == OO_MSG_INLINE )
         evalBlock( &call, result, &method->inlineBlock, argc, args );
      else if( destructorCall )
         callCleanup( method->function, &call );
      else
         method->function( &call );

      return 1;
   }

   return errorRaiseNamed( result, IIF( method->kind == OO_MSG_VIRTUAL, 1004, 3000 ), method->message->name );
}

/* The start of a method written in xDev: self, the frame and the defining class from the lineage position owner */
void objMethodEnter( CALL_CTX *ctx, METHOD_CONTEXT *frame, ITEM *self, const ITEM *object, uint32_t owner,
                     METHOD_HANDLE method )
{
   ItemCopy( self, object );
   frame->self = self;
   frame->objectClass = objGetClass( self );
   frame->lookupClass = frame->objectClass;
   frame->definingClass = clsGet( frame->objectClass )->lineage[owner];
   frame->method = method;
   frame->attemptedMessage = NULL;
   frame->previous = methodContext;
   ctx->self = self;
   ctx->methodContext = frame;
   methodContext = frame;
}

/* The end of a method written in xDev */
void objMethodLeave( METHOD_CONTEXT *frame )
{
   methodContext = frame->previous;
   ItemClear( frame->self );
}

/* Send a found class message: CLASSDATA, CLASSMETHOD, class ACCESS or class ASSIGN */
static int classSendMethod( CALL_CTX *ctx, ITEM *result, const CLASS *classInfo,
                            const RESOLVED_METHOD *resolvedMethod, CLASS_HANDLE lookupClass, int32_t argc,
                            const ARG *args )
{
   const METHOD *method = resolvedMethod->method;
   METHOD_CONTEXT *previous __attribute__( ( cleanup( methodRestore ) ) ) = methodContext;
   METHOD_CONTEXT context;
   CALL_CTX call;

   if( !classCheckAccess( ctx, result, method ) || !classCheckReadonly( ctx, result, classInfo, method, argc ) )
      return 0;

   if( !methodArity( result, method, argc ) )
      return 0;

   if( method->kind == OO_MSG_CLASSDATA )
      return classDataSend( ctx, result, classInfo, method, argc, args );

   if( !isClassMessage( method->kind ) )
   {
      ItemClear( result );
      return 0;
   }

   context.self = NULL;
   context.objectClass = classInfo->handle;
   context.lookupClass = lookupClass;
   context.definingClass = method->definingClass;
   context.method = method->handle;
   context.attemptedMessage = NULL;
   context.previous = previous;
   methodContext = &context;

   call = ( CALL_CTX ){ args, argc, result, NULL, &context };
   method->function( &call );

   return 1;
}

/* A message of the parents of the class of the method that runs now, *lookupClass gets the parent */
static const RESOLVED_METHOD *classFindSuperMethod( const METHOD_CONTEXT *context, const char *message,
                                                       int32_t argc, CLASS_HANDLE *lookupClass )
{
   const CLASS *classInfo = clsGet( context->definingClass );
   size_t i;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i] );
      const RESOLVED_METHOD *method = classResolveMessage( parent, message, argc, context->self == NULL );

      if( method != NULL )
      {
         *lookupClass = parent->handle;
         return method;
      }
   }

   return NULL;
}

/* A message to the class of a class method that runs now (::message in a CLASSMETHOD) */
int clsSendSelf( CALL_CTX *ctx, ITEM *result, const char *message, int32_t argc, const ARG *args )
{
   const METHOD_CONTEXT *context = currentMethodContext( ctx );

   if( !messageArguments( result, message, argc, args ) )
      return 0;

   if( context == NULL || context->self != NULL )
      return errorRaiseNamed( result, 3000, message );

   return clsSend( ctx, result, context->objectClass, message, argc, args );
}

/* A message to a class */
int clsSend( CALL_CTX *ctx, ITEM *result, CLASS_HANDLE classHandle, const char *message, int32_t argc,
             const ARG *args )
{
   const CLASS *classInfo = clsGet( classHandle );
   const RESOLVED_METHOD *method;
   int success;

   if( !messageArguments( result, message, argc, args ) )
      return 0;

   if( classInfo == NULL || !classInfo->associated )
      return errorRaiseNamed( result, 3000, message );

   method = classResolveCall( ctx, classInfo, message, argc, 1 );
   if( method == NULL )
      return errorRaiseNamed( result, IIF( classPropertyExists( classInfo, message, 1 ), 3003, 1004 ), message );

   success = classSendMethod( ctx, result, classInfo, method, classHandle, argc, args );
   if( !success )
      errorRaiseNamed( result, 3000, message );

   return success;
}

/* A message to an object. Every object knows className(), another unknown message goes to ON ERROR when the
   class has one */
int objSend( CALL_CTX *ctx, ITEM *result, ITEM *object, const char *message, int32_t argc, const ARG *args )
{
   const RESOLVED_METHOD *method;
   const CLASS *classInfo = IIF( object != NULL, clsGet( objGetClass( object ) ), NULL );
   const char *attempted = NULL;
   ITEM receiver __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE lookup;
   int scopeCheck;
   int success;

   if( !messageArguments( result, message, argc, args ) )
      return 0;

   if( classInfo == NULL )
      return errorRaiseNamed( result, 1004, message );

   if( !classInfo->associated )
      return errorRaiseNamed( result, 3000, message );

   method = classResolveCall( ctx, classInfo, message, argc, 0 );
   if( method == NULL && classPropertyExists( classInfo, message, 0 ) )
      return errorRaiseNamed( result, 3003, message );

   if( method == NULL && xstricmp( message, "CLASSNAME" ) == 0 )
   {
      ItemPutC( result, classInfo->name->name );
      return 1;
   }

   if( method == NULL && classInfo->hasOnError && !onErrorActive( object, message ) )
   {
      method = classFindMethod( classInfo, "__ONERROR" );
      attempted = IIF( method != NULL, message, NULL );
   }

   if( method == NULL )
      return errorRaiseNamed( result, 1004, message );

   ItemCopy( &receiver, object );
   lookup = objGetClass( &receiver );
   scopeCheck = attempted == NULL;
   if( isClassMessage( method->method->kind ) )
      success = classSendMethod( ctx, result, classInfo, method, classInfo->handle, argc, args );
   else
      success = objectSendMethod( ctx, result, &receiver, method, lookup, argc, args, scopeCheck, 0, attempted );

   if( !success )
      errorRaiseNamed( result, 3000, message );

   ItemClear( &receiver );

   return success;
}

/* A C function run as a method of definingClass, without a message: self and the data of that class as in its
   methods, definingClass is in the lineage of the class of the object */
void objCall( ITEM *result, ITEM *object, CLASS_HANDLE definingClass, METHODPTR function, int32_t argc,
              const ARG *args )
{
   METHOD_CONTEXT *previous __attribute__( ( cleanup( methodRestore ) ) ) = methodContext;
   ITEM receiver __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   METHOD_CONTEXT context;
   CALL_CTX call;

   ItemCopy( &receiver, object );
   context.self = &receiver;
   context.objectClass = objGetClass( &receiver );
   context.lookupClass = context.objectClass;
   context.definingClass = definingClass;
   context.method = 0;
   context.attemptedMessage = NULL;
   context.previous = previous;
   methodContext = &context;

   call = ( CALL_CTX ){ args, argc, result, &receiver, &context };
   function( &call );
}

/* Is the class or one of its ancestors of this name? */
static int classHasAncestorNamed( const CLASS *classInfo, const char *className )
{
   size_t i;

   if( classInfo->name != NULL && xstricmp( classInfo->name->name, className ) == 0 )
      return 1;

   for( i = 0; i < classInfo->parentCount; ++i )
   {
      const CLASS *parent = clsGet( classInfo->parents[i] );

      if( parent != NULL && classHasAncestorNamed( parent, className ) )
         return 1;
   }

   return 0;
}

/* Is the value an object of the class or of a subclass? NIL fits every class, "" every object */
int objIsKindOf( const ITEM *item, const char *className )
{
   const CLASS *classInfo;

   if( ITEM_TYPERAW( item ) == IT_NIL )
      return 1;

   classInfo = clsGet( objGetClass( item ) );
   if( classInfo == NULL )
      return 0;

   return *className == '\0' || classHasAncestorNamed( classInfo, className );
}

/* A message that compiled code expects to be an instance variable, the cache keeps where the variable is
   for the class of the object and the sending class */
int objSendData( CALL_CTX *ctx, ITEM *result, ITEM *object, const char *message, int32_t argc,
                 const ARG *args, DATA_CACHE *cache )
{
   const METHOD_CONTEXT *sender = currentMethodContext( ctx );
   CLASS_HANDLE objectClass = objGetClass( object );
   CLASS_HANDLE senderClass = IIF( sender != NULL, sender->definingClass, 0 );
   int success;

   if( objectClass == 0 || argc > 1 )
      return objSend( ctx, result, object, message, argc, args );

   if( objectClass != cache->objectClass || senderClass != cache->senderClass )
   {
      const CLASS *classInfo = clsGet( objectClass );
      const RESOLVED_METHOD *resolved = NULL;
      const METHOD *method;

      if( classInfo != NULL && classInfo->associated )
         resolved = classResolveCall( ctx, classInfo, message, argc, 0 );

      cache->dataIndex = 0;
      method = IIF( resolved != NULL, resolved->method, NULL );
      if( method != NULL && method->kind == OO_MSG_DATA && classCanAccess( ctx, method ) )
      {
         if( classAllowsWrite( ctx, classInfo, method, argc ) )
         {
            cache->dataIndex = classDataOffset( classInfo, method->definingClass ) + method->dataIndex;
            cache->valueType = method->valueType;
         }
      }

      cache->objectClass = objectClass;
      cache->senderClass = senderClass;
   }

   if( cache->dataIndex == 0 )
      return objSend( ctx, result, object, message, argc, args );

   success = dataSend( ctx, result, object, cache->dataIndex, cache->valueType, argc, args );
   if( !success )
      errorRaiseNamed( result, 3000, message );

   return success;
}

/* ::Super:message, a message to the parents of the class of the method that runs now */
int objSendSuper( CALL_CTX *ctx, ITEM *result, const char *message, int32_t argc, const ARG *args )
{
   const METHOD_CONTEXT *context = currentMethodContext( ctx );
   const RESOLVED_METHOD *method;
   CLASS_HANDLE lookupClass;
   int success;

   if( !messageArguments( result, message, argc, args ) )
      return 0;

   if( context == NULL )
      return errorRaiseNamed( result, 3000, message );

   method = classFindSuperMethod( context, message, argc, &lookupClass );
   if( method == NULL )
   {
      const CLASS *owner = clsGet( context->definingClass );
      size_t i;

      for( i = 0; i < owner->parentCount; ++i )
      {
         if( classPropertyExists( clsGet( owner->parents[i] ), message, context->self == NULL ) )
            return errorRaiseNamed( result, 3003, message );
      }

      return errorRaiseNamed( result, 1004, message );
   }

   if( context->self == NULL || isClassMessage( method->method->kind ) )
      success = classSendMethod( ctx, result, clsGet( context->objectClass ), method, lookupClass, argc, args );
   else
      success = objectSendMethod( ctx, result, context->self, method, lookupClass, argc, args, 1, 0, NULL );

   if( !success )
      errorRaiseNamed( result, 3000, message );

   return success;
}

/* Call an operator overloaded by the class of object with up to two arguments */
int objOperatorCall( CALL_CTX *ctx, OO_OPERATOR operation, ITEM *result, ITEM *object,
                     const ITEM *argument1, const ITEM *argument2 )
{
   const CLASS *classInfo = IIF( object != NULL, clsGet( objGetClass( object ) ), NULL );
   ITEM receiver __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG arguments[2];
   const ARG *args = NULL;
   int32_t argc = 0;
   const RESOLVED_METHOD *operatorMethod;
   int success;

   if( result == NULL )
      return 0;

   if( classInfo == NULL || !classInfo->associated || ( unsigned int )operation > OO_OP_MAX )
   {
      ItemClear( result );
      return 0;
   }

   if( classInfo->operators[operation] == NULL || ( argument2 != NULL && argument1 == NULL ) )
   {
      ItemClear( result );
      return 0;
   }

   if( argument1 != NULL )
   {
      arguments[0].value = argument1;
      arguments[0].byReference = 0;
      args = arguments;
      argc = 1;
   }

   if( argument2 != NULL )
   {
      arguments[1].value = argument2;
      arguments[1].byReference = 0;
      argc = 2;
   }

   ItemCopy( &receiver, object );
   operatorMethod = classInfo->operators[operation];
   success = objectSendMethod( ctx, result, &receiver, operatorMethod, classInfo->handle, argc, args, 1, 0, NULL );
   if( !success )
      errorRaiseNamed( result, 3000, operatorNames[operation] );

   ItemClear( &receiver );

   return success;
}

/* Run the destructors of an object, the class of the object first, at most once */
void objDestructorCall( ITEM *object )
{
   CALL_CTX ctx = { 0 };
   const CLASS *classInfo = IIF( object != NULL, clsGet( objGetClass( object ) ), NULL );
   size_t i;

   if( classInfo == NULL || !classInfo->hasDestructor || !gcBeginDestructor( object ) )
      return;

   ITEM anchor __attribute__( ( cleanup( destructorLeave ) ) ) = ITEM_NIL_INIT;

   ItemCopy( &anchor, object );
   for( i = classInfo->lineageCount; i > 0; --i )
   {
      const CLASS *owner = clsGet( classInfo->lineage[i - 1] );
      ITEM receiver __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
      RESOLVED_METHOD method;

      if( owner->destructor == NULL )
         continue;

      method.method = owner->destructor;
      method.dataIndex = 0;
      ItemCopy( &receiver, &anchor );
      objectSendMethod( &ctx, &result, &receiver, &method, owner->handle, 0, NULL, 0, 1, NULL );
   }
}

/* ON ERROR: the message that was not found and its arguments */
int objOnErrorInfo( CALL_CTX *ctx, ITEM *result, ITEM *message, ITEM *arguments )
{
   const METHOD_CONTEXT *context = currentMethodContext( ctx );
   int32_t i;

   if( result == NULL || message == NULL || arguments == NULL )
      return 0;

   if( context == NULL || context->attemptedMessage == NULL )
      return errorRaiseNamed( result, 3000, "ONERROR context" );

   ItemPutStringBuffer( message, xstrdup( context->attemptedMessage ), strlen( context->attemptedMessage ) );
   if( !ArrayNew( arguments, ctx->argc ) )
      return errorRaiseNamed( result, 3000, "ONERROR arguments" );

   for( i = 0; i < ctx->argc; ++i )
   {
      if( !ArraySet( arguments, ( size_t )i + 1, ctx->args[i].value ) )
         return errorRaiseNamed( result, 3000, "ONERROR arguments" );
   }

   return 1;
}

/* Evaluate a block made inside a method, with the method context it was made in */
void objEvalClosure( BLOCKFUNC function, ITEM *result, int32_t argc, const ARG *args,
                     ITEM *const *env, const METHOD_CONTEXT *saved, ITEM *self )
{
   METHOD_CONTEXT context = *saved;
   METHOD_CONTEXT *previous __attribute__( ( cleanup( methodRestore ) ) ) = methodContext;
   CALL_CTX call = { args, argc, result, NULL, NULL };

   if( context.definingClass != 0 )
   {
      context.self = IIF( self->type == IT_NIL, NULL, self );
      context.previous = previous;
      context.attemptedMessage = NULL;
      methodContext = &context;
      call.self = context.self;
      call.methodContext = &context;
   }

   function( &call, env );
}

/* The method context of the call */
const METHOD_CONTEXT *objMethodContext( CALL_CTX *ctx )
{
   return currentMethodContext( ctx );
}

/* The own instance variable index (from 1) of the class of the method that runs now, NULL outside a method */
ITEM *objDataSlot( CALL_CTX *ctx, size_t index )
{
   const METHOD_CONTEXT *context = currentMethodContext( ctx );
   const CLASS *owner;
   const CLASS *actual;

   if( context == NULL || context->self == NULL || stackSelfItem( ctx ) != context->self )
      return NULL;

   owner = clsGet( context->definingClass );
   actual = clsGet( context->objectClass );
   if( index == 0 || index > owner->ownDataCount )
      return NULL;

   return ArrayGetItemPtr( context->self, classDataOffset( actual, owner->handle ) + index );
}

/* The class name of an object */
const char *objGetClsName( const ITEM *object )
{
   return clsName( objGetClass( object ) );
}

/* Can the method that runs now send this message to the object? */
int objHasMsg( CALL_CTX *ctx, const ITEM *object, const char *message )
{
   const CLASS *classInfo = clsGet( objGetClass( object ) );
   int32_t argc;

   if( classInfo == NULL || !classInfo->associated || message == NULL || *message == '\0' )
      return 0;

   for( argc = IIF( message[0] == '_' && message[1] != '_', 1, 0 ); argc <= 1; ++argc )
   {
      const RESOLVED_METHOD *resolved = classResolveCall( ctx, classInfo, message, argc, 0 );
      const METHOD *method;

      if( resolved == NULL )
         continue;

      method = resolved->method;
      if( method->kind == OO_MSG_VIRTUAL || method->kind == OO_MSG_DESTRUCTOR )
         continue;

      if( method->kind == OO_MSG_ONERROR || !classCanAccess( ctx, method ) )
         continue;

      if( !methodAcceptsArity( method, argc ) || !classAllowsWrite( ctx, classInfo, method, argc ) )
         continue;

      return 1;
   }

   return 0;
}

/* Does the class of the object overload the operator? */
int objHasOperator( const ITEM *object, OO_OPERATOR operation )
{
   const CLASS *classInfo = clsGet( objGetClass( object ) );

   return classInfo != NULL && ( unsigned int )operation <= OO_OP_MAX && classInfo->operators[operation] != NULL;
}
