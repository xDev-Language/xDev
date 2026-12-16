/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: classes.h
 *
 */

#ifndef CLASSES_H
#define CLASSES_H

#include "internal.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* ---------------------------------------------------------------------------------------------
   Types
   --------------------------------------------------------------------------------------------- */

typedef struct SYMBOL SYMBOL;
typedef struct METHOD METHOD;
typedef struct RESOLVED_METHOD RESOLVED_METHOD;
typedef struct CLASS CLASS;
typedef struct METHOD_CONTEXT METHOD_CONTEXT;

typedef uint32_t CLASS_HANDLE;
typedef uint32_t METHOD_HANDLE;

typedef FUNCPTR METHODPTR;

/* Which messages a list of messages holds */
typedef enum
{
   MSGLIST_ALL,
   MSGLIST_CLASS,
   MSGLIST_PURE
} MSGLIST_TYPE;

/* The scope of a message */
typedef enum
{
   OO_CLSTP_EXPORTED = 1,
   OO_CLSTP_PROTECTED = 2,
   OO_CLSTP_HIDDEN = 4,
   OO_CLSTP_CTOR = 8,
   OO_CLSTP_READONLY = 16,
   OO_CLSTP_SHARED = 32,
   OO_CLSTP_CLASS = 64,
   OO_CLSTP_SUPER = 128,
   OO_CLSTP_PERSIST = 256,
   OO_CLSTP_NONVIRTUAL = 512,
   OO_CLSTP_OVERLOADED = 1024,
   OO_CLSTP_SYNC = 2048,
   /* EXPORTED, PROTECTED, HIDDEN, READONLY, SHARED and NONVIRTUAL */
   OO_CLSTP_SUPPORTED = 1 | 2 | 4 | 16 | 32 | 512
} OO_CLASS_SCOPE;

/* The kind of a message */
typedef enum
{
   OO_MSG_METHOD,
   OO_MSG_DATA,
   OO_MSG_CLASSDATA,
   OO_MSG_INLINE,
   OO_MSG_VIRTUAL,
   OO_MSG_SUPER,
   OO_MSG_ONERROR,
   OO_MSG_CLSMTHD,
   OO_MSG_ASSIGN,
   OO_MSG_ACCESS,
   OO_MSG_CLSASSIGN,
   OO_MSG_CLSACCESS,
   OO_MSG_REALCLASS,
   OO_MSG_DESTRUCTOR,
   OO_MSG_INITIALIZED,
   OO_MSG_PERFORM,
   OO_MSG_DELEGATE,
   OO_PROPERTY = 32,
   OO_MSG_PROPERTY = OO_PROPERTY + OO_MSG_DATA,
   OO_MSG_CLASSPROPERTY = OO_PROPERTY + OO_MSG_CLASSDATA
} OO_MESSAGE_TYPE;

/* The type of an instance variable after AS */
typedef enum
{
   OO_VALUE_ANY,
   OO_VALUE_INT8,
   OO_VALUE_INT16,
   OO_VALUE_INT32,
   OO_VALUE_INT64,
   OO_VALUE_UINT8,
   OO_VALUE_UINT16,
   OO_VALUE_UINT32,
   OO_VALUE_UINT64,
   OO_VALUE_FLOAT32,
   OO_VALUE_FLOAT64,
   OO_VALUE_LOGIC,
   OO_VALUE_STRING,
   OO_VALUE_PTR,
   OO_VALUE_ARRAY,
   OO_VALUE_CODEBLOCK,
   OO_VALUE_OBJECT,
   OO_VALUE_DATE,
   OO_VALUE_HASH
} OO_VALUE_TYPE;

/* The cache of one instance variable access in compiled code */
typedef struct
{
   CLASS_HANDLE objectClass;
   CLASS_HANDLE senderClass;
   OO_VALUE_TYPE valueType;
   size_t dataIndex;
} DATA_CACHE;

/* The fields of the arrays of class information */
typedef enum
{
   OO_DATA_SYMBOL = 1,
   OO_DATA_VALUE,
   OO_DATA_TYPE,
   OO_DATA_SCOPE
} OO_DATA_FIELD;

typedef enum
{
   OO_CLSD_SYMBOL = 1,
   OO_CLSD_VALUE,
   OO_CLSD_TYPE,
   OO_CLSD_SCOPE
} OO_CLASSDATA_FIELD;

typedef enum
{
   OO_MTHD_SYMBOL = 1,
   OO_MTHD_PFUNCTION,
   OO_MTHD_SCOPE
} OO_METHOD_FIELD;

typedef enum
{
   OO_CLSM_SYMBOL = 1,
   OO_CLSM_PFUNCTION,
   OO_CLSM_SCOPE
} OO_CLASSMETHOD_FIELD;

typedef enum
{
   OO_DELEG_SYMBOL = 1,
   OO_DELEG_MESSAGE,
   OO_DELEG_OBJECT,
   OO_DELEG_SCOPE
} OO_DELEGATE_FIELD;

/* The operators a class can overload */
typedef enum
{
   OO_OP_PLUS,
   OO_OP_MINUS,
   OO_OP_MULT,
   OO_OP_DIVIDE,
   OO_OP_MOD,
   OO_OP_POWER,
   OO_OP_INC,
   OO_OP_DEC,
   OO_OP_EQUAL,
   OO_OP_EXACTEQUAL,
   OO_OP_NOTEQUAL,
   OO_OP_LESS,
   OO_OP_LESSEQUAL,
   OO_OP_GREATER,
   OO_OP_GREATEREQUAL,
   OO_OP_ASSIGN,
   OO_OP_INSTRING,
   OO_OP_INCLUDE,
   OO_OP_NOT,
   OO_OP_AND,
   OO_OP_OR,
   OO_OP_ARRAYINDEX,
   OO_OP_ENUMINDEX,
   OO_OP_ENUMBASE,
   OO_OP_ENUMVALUE,
   OO_OP_ENUMSTART,
   OO_OP_ENUMSKIP,
   OO_OP_ENUMSTOP,
   OO_OP_ENUMISFIRST,
   OO_OP_ENUMISLAST,
   OO_OP_MAX = OO_OP_ENUMISLAST
} OO_OPERATOR;

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

/* A message name, stored once */
struct SYMBOL
{
   char *name;
   size_t length;
   uint32_t hash;
   SYMBOL *next;
};

/* One message of a class */
struct METHOD
{
   METHOD_HANDLE handle;
   SYMBOL *message;
   CLASS_HANDLE definingClass;
   METHODPTR function;
   OO_MESSAGE_TYPE kind;
   uint32_t scope;
   size_t dataIndex;
   size_t ownOffset;
   SYMBOL *delegateObject;
   SYMBOL *delegateMessage;
   ITEM inlineBlock;
   OO_VALUE_TYPE valueType;
};

/* A message found for a class, with the place of its data in the object */
struct RESOLVED_METHOD
{
   METHOD *method;
   size_t dataIndex;
};

/* A class */
struct CLASS
{
   CLASS_HANDLE handle;
   SYMBOL *name;
   SYMBOL *factoryName;
   CLASS_HANDLE *parents;
   size_t parentCount;
   size_t parentCapacity;
   CLASS_HANDLE *friends;
   size_t friendCount;
   size_t friendCapacity;
   CLASS_HANDLE *lineage;
   size_t lineageCount;
   size_t lineageCapacity;
   METHOD *methods;
   size_t methodCount;
   size_t methodCapacity;
   METHOD *destructor;
   RESOLVED_METHOD *methodTable;
   size_t methodTableCount;
   size_t methodTableCapacity;
   size_t ownDataCount;
   size_t instanceDataCount;
   ITEM *ownClassData;
   size_t ownClassDataCount;
   size_t ownClassDataCapacity;
   ITEM *classData;
   size_t classDataCount;
   METHOD *ownOperators[OO_OP_MAX + 1];
   const RESOLVED_METHOD *operators[OO_OP_MAX + 1];
   int hasDestructor;
   int hasOnError;
   int associated;
};

/* The method that runs now, the frames make a stack through previous */
struct METHOD_CONTEXT
{
   ITEM *self;
   CLASS_HANDLE objectClass;
   CLASS_HANDLE lookupClass;
   CLASS_HANDLE definingClass;
   METHOD_HANDLE method;
   const char *attemptedMessage;
   METHOD_CONTEXT *previous;
};

/* ---------------------------------------------------------------------------------------------
   Classes
   --------------------------------------------------------------------------------------------- */

void clsInit( void );
void clsReleaseAll( void );
CLASS_HANDLE clsCreate( size_t instanceDataCount, const char *className );
int clsAdd( CLASS_HANDLE classHandle, const char *methodName, METHODPTR function );
int clsAddClassMethod( CLASS_HANDLE classHandle, const char *methodName, METHODPTR function );
int clsAddData( CLASS_HANDLE classHandle, const char *dataName, size_t dataIndex );
int clsAddVirtual( CLASS_HANDLE classHandle, const char *methodName );
int clsAddInline( CLASS_HANDLE classHandle, const char *methodName, const ITEM *block );
int clsAddOnError( CLASS_HANDLE classHandle, METHODPTR function );
int clsAddAccess( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function );
int clsAddAssign( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function );
int clsAddClassAccess( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function );
int clsAddClassAssign( CLASS_HANDLE classHandle, const char *propertyName, METHODPTR function );
int clsAddDelegate( CLASS_HANDLE classHandle, const char *methodName, const char *objectMessage,
                    const char *delegateMessage );
int clsAddClassData( CLASS_HANDLE classHandle, const char *dataName, size_t dataIndex,
                     const ITEM *initialValue );
int clsSetDataType( CLASS_HANDLE classHandle, const char *dataName, OO_VALUE_TYPE valueType );
int clsAddDestructor( CLASS_HANDLE classHandle, METHODPTR function );
int clsAddOperator( CLASS_HANDLE classHandle, OO_OPERATOR operation, METHODPTR function );
int clsSetScope( CLASS_HANDLE classHandle, const char *message, uint32_t scope );
int clsAddFriendClass( CLASS_HANDLE classHandle, CLASS_HANDLE friendHandle );
int clsAddParent( CLASS_HANDLE classHandle, CLASS_HANDLE parentHandle );
int clsAssociate( CLASS_HANDLE classHandle );
int clsDiscard( CLASS_HANDLE classHandle );
int clsUsesCode( const void *start, size_t size );
void clsGCVisitInline( void );
void clsGCClearDeadInline( void );
int clsIsAssociated( CLASS_HANDLE classHandle );
int clsReturn( CALL_CTX *ctx, CLASS_HANDLE classHandle );
CLASS_HANDLE clsRequire( const char *className, FUNCPTR factory );
int clsFactoryCreate( CALL_CTX *ctx, ITEM *result, CLASS_HANDLE classHandle );
const CLASS *clsGet( CLASS_HANDLE classHandle );
CLASS_HANDLE clsFindClass( const char *className, const char *classFunction );
const char *clsName( CLASS_HANDLE classHandle );
const char *clsFuncName( CLASS_HANDLE classHandle );
const char *clsMethodName( CLASS_HANDLE classHandle, METHOD_HANDLE methodHandle );
int clsIsParent( CLASS_HANDLE classHandle, const char *parentName );
int clsHasDestructor( CLASS_HANDLE classHandle );
int clsSend( CALL_CTX *ctx, ITEM *result, CLASS_HANDLE classHandle, const char *message, int32_t argc,
             const ARG *args );
int clsSendSelf( CALL_CTX *ctx, ITEM *result, const char *message, int32_t argc, const ARG *args );

/* ---------------------------------------------------------------------------------------------
   Objects
   --------------------------------------------------------------------------------------------- */

const RESOLVED_METHOD *objFindMethod( const ITEM *object, const char *message );
CLASS_HANDLE objGetClass( const ITEM *item );
int objSetClass( ITEM *item, CLASS_HANDLE classHandle );
int objCreate( CALL_CTX *ctx, ITEM *result, CLASS_HANDLE classHandle );
int objSend( CALL_CTX *ctx, ITEM *result, ITEM *object, const char *message, int32_t argc,
             const ARG *args );
void objCall( ITEM *result, ITEM *object, CLASS_HANDLE definingClass, METHODPTR function, int32_t argc,
              const ARG *args );
int objSendData( CALL_CTX *ctx, ITEM *result, ITEM *object, const char *message, int32_t argc,
                 const ARG *args, DATA_CACHE *cache );
int objIsKindOf( const ITEM *item, const char *className );
int ItemIsValueType( const ITEM *item, OO_VALUE_TYPE valueType );
int objSendSuper( CALL_CTX *ctx, ITEM *result, const char *message, int32_t argc, const ARG *args );
int objOperatorCall( CALL_CTX *ctx, OO_OPERATOR operation, ITEM *result, ITEM *object,
                     const ITEM *argument1, const ITEM *argument2 );
void objDestructorCall( ITEM *object );
const METHOD_CONTEXT *objMethodContext( CALL_CTX *ctx );
void objMethodEnter( CALL_CTX *ctx, METHOD_CONTEXT *frame, ITEM *self, const ITEM *object, uint32_t owner,
                     METHOD_HANDLE method );
void objMethodLeave( METHOD_CONTEXT *frame );
void objEvalClosure( BLOCKFUNC function, ITEM *result, int32_t argc, const ARG *args, ITEM *const *env,
                     const METHOD_CONTEXT *saved, ITEM *self );
int objOnErrorInfo( CALL_CTX *ctx, ITEM *result, ITEM *message, ITEM *arguments );
ITEM *objDataSlot( CALL_CTX *ctx, size_t index );
const char *objGetClsName( const ITEM *object );
int objHasMsg( CALL_CTX *ctx, const ITEM *object, const char *message );
int objHasOperator( const ITEM *object, OO_OPERATOR operation );

#ifdef __cplusplus
}
#endif

#endif /* CLASSES_H */
