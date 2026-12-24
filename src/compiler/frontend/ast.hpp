/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: ast.hpp
 *
 */

#ifndef AST_HPP
#define AST_HPP

#include <cstdint>
#include <functional>
#include <memory>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct EXPR;
struct LOCAL_DECL;
struct CASE_BRANCH;
struct STMT;
struct FUNCTION;
struct PROGRAM;

// Turns a preprocessed line number into "file:n" for error messages
using LOCATION = std::function<std::string( int )>;

// Turns a preprocessed line number into the line number of the source file
using SOURCE_LINE = std::function<int( int )>;

// Error messages, one per line
inline std::string joinLines( const std::vector<std::string> &lines )
{
   std::string text;

   for( const std::string &line : lines )
   {
      if( !text.empty() )
         text += '\n';

      text += line;
   }

   return text;
}

// Owner of a subexpression
using EXPR_PTR = std::unique_ptr<EXPR>;

enum class DECL_TYPE
{
   ANY,
   INT8,
   INT16,
   INT32,
   INT64,
   UINT8,
   UINT16,
   UINT32,
   UINT64,
   FLOAT32,
   FLOAT64,
   LOGIC,
   STRING,
   PSZ,
   PTR,
   CALLBACK,
   STRUCT,
   OBJECT,
   NIL,
   ARRAY,
   CODEBLOCK,
   DATE,
   HASH
};

struct TYPE_CONVERSION
{
   DECL_TYPE target;
   bool explicitCast = false;
   bool checkType = false;
   bool checkRange = false;
};

enum class BINDING_KIND
{
   PARAMETER,
   LOCAL,
   STATIC,
   FIELD,
   SELF,
   BLOCK_PARAMETER
};

struct BINDING
{
   std::string name;
   BINDING_KIND kind = BINDING_KIND::LOCAL;
   DECL_TYPE type = DECL_TYPE::ANY;
   std::string typeName;
   int line = 0;
   const LOCAL_DECL *declaration = nullptr;
};

struct SCOPE
{
   std::map<std::string, BINDING> symbols;
};

enum class EXPR_KIND
{
   NIL,
   NUMBER,
   STRING,
   LOGICAL,
   NAME,
   FIELD,
   ALIAS,
   GROUP,
   CALL,
   SEND,
   ARRAY,
   INDEX,
   UNARY,
   BINARY,
   UPDATE,
   ASSIGN,
   BLOCK,
   IIF,
   CAST,
   FUNCTION_ADDRESS
};

enum class UPDATE_OP
{
   INC,
   DEC
};

enum class UPDATE_MODE
{
   PREFIX,
   POSTFIX
};

enum class ASSIGN_OP
{
   SET,
   ADD,
   SUB,
   MUL,
   DIV,
   MOD,
   POW
};

struct EXPR
{
   SCOPE scope;
   std::vector<std::string> captures;
   EXPR_KIND kind;
   DECL_TYPE type = DECL_TYPE::ANY;
   bool nativeType = false;
   DECL_TYPE operationType = DECL_TYPE::ANY;
   std::optional<TYPE_CONVERSION> conversion;
   std::string conversionClass;
   // ANY -> STRUCT: the STRUCT the runtime checks
   std::string conversionStruct;
   std::optional<TYPE_CONVERSION> storeConversion;
   bool checkOverflow = false;
   int line = 0;
   double number = 0.0;
   // exact INTEGER payload, never routed through double
   int64_t integer = 0;
   // NUMBER: preserve the lexer's distinction between 7 and 7.0
   bool numberIsInteger = false;
   bool logical = false;
   bool parenthesized = false;
   bool structFieldAccess = false;
   bool dotMemberAccess = false;
   bool structArrayIndex = false;
   // a field[ N ] AS CHAR read or written as a whole is a text, as char[ N ] in C
   bool structText = false;
   size_t structFieldIndex = 0;
   uint64_t fixedArrayCount = 0;
   DECL_TYPE arrayElementType = DECL_TYPE::ANY;
   std::string typeName;
   std::string containerTypeName;
   std::string arrayElementTypeName;
   std::string text;
   std::vector<EXPR_PTR> args;
   // @name passes the caller's slot
   std::vector<bool> argByReference;
   // CALL written by the compiler: a C function of the runtime, called by its exact name
   bool internalCall = false;
   // CALL Hash written as { xKey => xValue, ... } or { => }: a STATIC constant when keys and values are constant
   bool hashLiteral = false;
   bool sendToSuper = false;
   bool sendHasParentheses = false;
   // BLOCK only: parameter names {|a,b| ...}; args is the body, the last expression supplies the value
   std::vector<std::string> blockParams;
   UPDATE_OP updateOp = UPDATE_OP::INC;
   UPDATE_MODE updateMode = UPDATE_MODE::PREFIX;
   ASSIGN_OP assignOp = ASSIGN_OP::SET;
};

struct LOCAL_DECL
{
   std::string name;
   int line = 0;
   std::optional<DECL_TYPE> declaredType;
   std::string declaredTypeName;
   uint64_t fixedArrayCount = 0;
   std::vector<EXPR_PTR> dimensions;
   EXPR_PTR init;
};

struct CASE_BRANCH
{
   DECL_TYPE operationType = DECL_TYPE::ANY;
   std::optional<TYPE_CONVERSION> selectorConversion;
   EXPR_PTR condition;
   std::vector<STMT> body;
};

enum class STMT_KIND
{
   ASSIGN,
   INDEX_ASSIGN,
   LOCAL,
   FIELD,
   STATIC,
   CALL,
   RETURN,
   IF,
   WHILE,
   FOR,
   DO_CASE,
   EXIT,
   LOOP,
   SWITCH,
   REQUEST,
   SEQUENCE,
   BREAK
};

struct STMT
{
   STMT_KIND kind;
   DECL_TYPE operationType = DECL_TYPE::ANY;
   std::optional<TYPE_CONVERSION> storeConversion;
   bool checkOverflow = false;
   int line = 0;
   std::string name;
   // REQUEST: linker symbols, never calls
   std::vector<std::string> requests;
   // ASSIGN/INDEX_ASSIGN/CALL/RETURN: value; IF/WHILE: condition; FOR: initial value
   EXPR_PTR expr;
   // INDEX_ASSIGN: indexed assignment target
   EXPR_PTR target;
   // FOR: TO, evaluated on each iteration check
   EXPR_PTR forLimit;
   // FOR: STEP; nullptr means the default value of 1
   EXPR_PTR forStep;
   // IF: THEN block; WHILE/FOR: loop body; RETURN: the end of the open FOR EACH loops, runs after expr
   std::vector<STMT> body;
   // IF: ELSE block (empty when absent)
   std::vector<STMT> elseBody;
   // DO_CASE: conditions; SWITCH: literal labels (expr = selector)
   std::vector<CASE_BRANCH> cases;
   // DO_CASE / SWITCH: optional OTHERWISE
   std::vector<STMT> otherwiseBody;
   bool hasOtherwise = false;
   // LOCAL/STATIC: declarations with optional initializers
   std::vector<LOCAL_DECL> locals;
};

enum class PROC_ROLE
{
   NORMAL,
   INIT,
   EXIT
};

struct FUNCTION
{
   SCOPE scope;
   std::string name;
   int line = 0;
   std::string className;
   std::string methodName;
   std::string methodKind;
   std::string factoryClass;
   bool isDataInitializer = false;
   bool isClassDataInitializer = false;
   std::vector<LOCAL_DECL> dataInitializers;
   bool isProcedure = false;
   bool isDll = false;
   bool isStatic = false;
   PROC_ROLE role = PROC_ROLE::NORMAL;
   std::vector<std::string> params;
   std::unordered_map<std::string, DECL_TYPE> paramTypes;
   std::unordered_map<std::string, std::string> paramTypeNames;
   std::optional<DECL_TYPE> resultType;
   std::string resultTypeName;
   std::vector<STMT> body;
};

struct DLL_FUNCTION : FUNCTION
{
   std::string library;
   std::string symbol;
};

struct CALLBACK_DECL
{
   std::string name;
   int line = 0;
   bool isProcedure = false;
   std::vector<std::string> params;
   std::unordered_map<std::string, DECL_TYPE> paramTypes;
   std::unordered_map<std::string, std::string> paramTypeNames;
   std::optional<DECL_TYPE> resultType;
   std::string resultTypeName;
};

struct STRUCT_FIELD
{
   std::string name;
   int line = 0;
   DECL_TYPE type = DECL_TYPE::ANY;
   std::string typeName;
   uint64_t arrayCount = 0;
   // name[ N ] AS CHAR: N bytes of UTF-8 text with a zero at the end; one byte is UINT8
   bool text = false;
};

struct STRUCT_DECL
{
   std::string name;
   int line = 0;
   std::vector<STRUCT_FIELD> fields;
};

struct CLASS_MEMBER
{
   std::string name;
   std::string kind;
   std::string delegateObject;
   std::string delegateMessage;
   int operatorId = -1;
   std::string operatorMessage;
   std::string operatorSymbol;
   uint32_t scope = 1;
   std::vector<std::string> params;
   DECL_TYPE type = DECL_TYPE::ANY;
   std::string typeName;
};

struct CLASS_DECL
{
   std::string name;
   int line = 0;
   std::vector<std::string> parents;
   std::vector<CLASS_MEMBER> members;
};

struct PROGRAM
{
   SCOPE scope;
   bool symbolsResolved = false;
   bool hasTypeAnnotations = false;
   std::vector<STRUCT_DECL> structs;
   std::vector<CALLBACK_DECL> callbacks;
   std::vector<CLASS_DECL> classes;
   std::vector<CLASS_DECL> importedClasses;
   std::vector<FUNCTION> importedMethods;
   std::vector<STMT> statements;
   std::vector<FUNCTION> functions;
   std::vector<DLL_FUNCTION> dllFunctions;
};

const char *declTypeName( DECL_TYPE type );
void astDump( const PROGRAM &program );

#endif /* AST_HPP */
