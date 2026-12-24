/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: typecheck.cpp
 *
 */

#include "internal.h"
#include "typecheck.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>

/* Error messages too long for one line of code */
static const char *mixedSigns = " requires an explicit CAST; no signed type holds both ranges";
static const char *noStruct = ": STRUCT converts only to the same structure or to ANY";
static const char *callbackKind = ": CALLBACK PROCEDURE requires PROCEDURE, and CALLBACK FUNCTION requires FUNCTION";
static const char *callbackParameter = "CALLBACK: parameter requires a number, LOGIC, PTR or PSZ: ";
static const char *callbackResult = "CALLBACK FUNCTION: result requires a number, LOGIC or PTR; PSZ is not allowed";

/* ---------------------------------------------------------------------------------------------
   Types
   --------------------------------------------------------------------------------------------- */

static std::string nameKey( const std::string &name )
{
   std::string key = name;

   for( char &ch : key )
      ch = ( char )std::toupper( ( unsigned char )ch );

   return key;
}

static bool isIntegerType( DECL_TYPE type )
{
   return type >= DECL_TYPE::INT8 && type <= DECL_TYPE::UINT64;
}

static bool isNumericType( DECL_TYPE type )
{
   return isIntegerType( type ) || type == DECL_TYPE::FLOAT32 || type == DECL_TYPE::FLOAT64;
}

static bool isUnsignedType( DECL_TYPE type )
{
   return type >= DECL_TYPE::UINT8 && type <= DECL_TYPE::UINT64;
}

static int typeWidth( DECL_TYPE type )
{
   switch( type )
   {
   case DECL_TYPE::INT8:
   case DECL_TYPE::UINT8:    return 8;
   case DECL_TYPE::INT16:
   case DECL_TYPE::UINT16: return 16;
   case DECL_TYPE::INT32:
   case DECL_TYPE::UINT32: return 32;
   case DECL_TYPE::INT64:
   case DECL_TYPE::UINT64:   return 64;
   default:                  return 0;
   }
}

/* Integers narrower than 32 bits are computed as INT32 */
static DECL_TYPE promotedType( DECL_TYPE type )
{
   if( isIntegerType( type ) && typeWidth( type ) < 32 )
      return DECL_TYPE::INT32;

   return type;
}

/* PTR and CALLBACK allow only == and != */
static bool isAddress( DECL_TYPE type )
{
   return type == DECL_TYPE::PTR || type == DECL_TYPE::CALLBACK;
}

/* STRUCT, OBJECT and CALLBACK carry the name of their type */
static bool isNamedType( DECL_TYPE type )
{
   return type == DECL_TYPE::STRUCT || type == DECL_TYPE::OBJECT || type == DECL_TYPE::CALLBACK;
}

/* Types that can cross the C boundary of a DLL */
static bool abiType( DECL_TYPE type )
{
   if( isNumericType( type ) || type == DECL_TYPE::PTR || type == DECL_TYPE::PSZ || type == DECL_TYPE::LOGIC )
      return true;

   return type == DECL_TYPE::STRUCT || type == DECL_TYPE::CALLBACK;
}

/* A parameter of a CALLBACK: a number, LOGIC, PTR or PSZ */
static bool callbackValue( DECL_TYPE type )
{
   return abiType( type ) && type != DECL_TYPE::STRUCT && type != DECL_TYPE::CALLBACK;
}

static bool callbackResultType( const std::optional<DECL_TYPE> &type )
{
   return type && callbackValue( *type ) && *type != DECL_TYPE::PSZ;
}

static bool dllResultType( const std::optional<DECL_TYPE> &type )
{
   return type && abiType( *type ) && *type != DECL_TYPE::STRUCT;
}

/* "INT32 and UINT64" for error messages */
static std::string typePair( DECL_TYPE left, DECL_TYPE right )
{
   return std::string( declTypeName( left ) ) + " and " + declTypeName( right );
}

/* The required type in OBJECT errors */
static std::string objectTarget( DECL_TYPE target, const std::string &targetName )
{
   if( target != DECL_TYPE::OBJECT )
      return declTypeName( target );

   if( targetName.empty() )
      return "the required type OBJECT";

   return targetName;
}

/* ---------------------------------------------------------------------------------------------
   Conversions
   --------------------------------------------------------------------------------------------- */

/* NIL is the empty value of these types */
static bool nilTarget( DECL_TYPE type )
{
   switch( type )
   {
   case DECL_TYPE::PTR:
   case DECL_TYPE::CALLBACK:
   case DECL_TYPE::ARRAY:
   case DECL_TYPE::CODEBLOCK:
   case DECL_TYPE::HASH:   return true;
   default:                return false;
   }
}

static bool logicOrNumber( DECL_TYPE type )
{
   return type == DECL_TYPE::LOGIC || isNumericType( type );
}

/* Implicit conversions; CAST also allows a fraction -> integer, LOGIC <-> number and PTR <-> integer */
static bool convertible( DECL_TYPE source, DECL_TYPE target, bool cast )
{
   if( source == DECL_TYPE::ANY || target == DECL_TYPE::ANY )
      return true;

   if( isNumericType( source ) && isNumericType( target ) && ( cast || isIntegerType( source ) || !isIntegerType( target ) ) )
      return true;

   if( source == DECL_TYPE::NIL && nilTarget( target ) )
      return true;

   if( source == DECL_TYPE::STRING && target == DECL_TYPE::PSZ )
      return true;

   if( source == DECL_TYPE::PSZ && target == DECL_TYPE::STRING )
      return true;

   if( !cast )
      return false;

   if( logicOrNumber( source ) && logicOrNumber( target ) )
      return true;

   if( source == DECL_TYPE::PTR && isIntegerType( target ) )
      return true;

   return isIntegerType( source ) && target == DECL_TYPE::PTR;
}

/* An integer target needs a range check unless every source value fits */
static bool needsRangeCheck( DECL_TYPE source, DECL_TYPE target )
{
   if( source == DECL_TYPE::ANY || !isIntegerType( source ) )
      return true;

   if( typeWidth( source ) > typeWidth( target ) )
      return true;

   if( isUnsignedType( source ) == isUnsignedType( target ) )
      return false;

   /* Signed to unsigned, or unsigned to a signed type of the same width */
   return isUnsignedType( target ) || typeWidth( source ) == typeWidth( target );
}

/* ---------------------------------------------------------------------------------------------
   Operators
   --------------------------------------------------------------------------------------------- */

static bool callbackSide( DECL_TYPE type )
{
   return type == DECL_TYPE::CALLBACK || type == DECL_TYPE::NIL;
}

/* == of CALLBACK values: CALLBACK or NIL on both sides, at least one CALLBACK */
static bool callbackPair( DECL_TYPE a, DECL_TYPE b )
{
   if( a != DECL_TYPE::CALLBACK && b != DECL_TYPE::CALLBACK )
      return false;

   return callbackSide( a ) && callbackSide( b );
}

static bool pointerSide( DECL_TYPE type )
{
   return type == DECL_TYPE::PTR || type == DECL_TYPE::ANY || type == DECL_TYPE::NIL;
}

/* == of PTR values: PTR, ANY or NIL on both sides, at least one PTR */
static bool pointerPair( DECL_TYPE a, DECL_TYPE b )
{
   if( a != DECL_TYPE::PTR && b != DECL_TYPE::PTR )
      return false;

   return pointerSide( a ) && pointerSide( b );
}

/* Two values of the same type: STRING compares and joins, LOGIC compares, == on ARRAY and HASH */
static bool sameTypeOperator( DECL_TYPE type, const std::string &op, bool comparison )
{
   if( type == DECL_TYPE::STRING )
      return comparison || op == "+" || op == "-";

   if( type == DECL_TYPE::LOGIC )
      return comparison;

   return op == "==" && ( type == DECL_TYPE::ARRAY || type == DECL_TYPE::HASH );
}

/* x += y is checked as x + y */
static const char *assignOperator( ASSIGN_OP op )
{
   switch( op )
   {
   case ASSIGN_OP::SUB: return "-";
   case ASSIGN_OP::MUL: return "*";
   case ASSIGN_OP::DIV: return "/";
   case ASSIGN_OP::MOD: return "%";
   case ASSIGN_OP::POW:   return "^";
   default:               return "+";
   }
}

/* ---------------------------------------------------------------------------------------------
   Expressions
   --------------------------------------------------------------------------------------------- */

/* An integer literal above the INT64 maximum that fits UINT64, as the backend makes it */
static bool unsignedLiteral( const EXPR &expr )
{
   const bool hex = expr.text.size() > 2 && expr.text[0] == '0' && ( expr.text[1] == 'x' || expr.text[1] == 'X' );
   const std::string digits = IIF( hex, expr.text.substr( 2 ), expr.text );
   unsigned long long value;
   char *end;

   if( digits.empty() || ( !hex && digits.find_first_of( ".eE" ) != std::string::npos ) )
      return false;

   errno = 0;
   value = std::strtoull( digits.c_str(), &end, IIF( hex, 16, 10 ) );

   return errno != ERANGE && *end == '\0' && value > 0x7FFFFFFFFFFFFFFFULL;
}

static DECL_TYPE numberType( const EXPR &expr )
{
   if( expr.numberIsInteger )
      return DECL_TYPE::INT64;

   if( unsignedLiteral( expr ) )
      return DECL_TYPE::UINT64;

   return DECL_TYPE::FLOAT64;
}

static bool indexable( DECL_TYPE type )
{
   return type == DECL_TYPE::ANY || type == DECL_TYPE::ARRAY || type == DECL_TYPE::HASH;
}

/* type and NIL in any order */
static bool withNil( DECL_TYPE left, DECL_TYPE right, DECL_TYPE type )
{
   if( left == type && right == DECL_TYPE::NIL )
      return true;

   return right == type && left == DECL_TYPE::NIL;
}

/* obj:_name( value ) assigns name */
static bool isSetter( const EXPR &expr )
{
   return expr.args.size() == 2 && !expr.text.empty() && expr.text[0] == '_';
}

/* st.field and st:_field( value ) */
static bool isStructField( const EXPR &expr )
{
   if( !expr.dotMemberAccess || expr.sendHasParentheses || expr.args.empty() )
      return false;

   if( expr.args[0]->type != DECL_TYPE::STRUCT )
      return false;

   return expr.args.size() == 1 || isSetter( expr );
}

static size_t fieldIndex( const STRUCT_DECL &structure, const std::string &name )
{
   size_t i;

   for( i = 0; i < structure.fields.size(); ++i )
   {
      if( nameKey( structure.fields[i].name ) == nameKey( name ) )
         break;
   }

   return i;
}

/* Members called with parentheses */
static bool isMethod( const std::string &kind )
{
   return kind == "METHOD" || kind == "VIRTUAL" || kind == "CLASSMETHOD" || kind == "DELEGATE";
}

static std::string methodKey( const FUNCTION &function )
{
   return nameKey( function.className ) + ":" + nameKey( function.methodName );
}

/* ---------------------------------------------------------------------------------------------
   Calls
   --------------------------------------------------------------------------------------------- */

/* Declared type of parameter i; ANY when the function or the type is not known */
static DECL_TYPE parameterType( const FUNCTION *function, size_t i, std::string &typeName )
{
   if( !function || i >= function->params.size() )
      return DECL_TYPE::ANY;

   const std::string key = nameKey( function->params[i] );
   const auto declared = function->paramTypes.find( key );
   const auto named = function->paramTypeNames.find( key );

   if( named != function->paramTypeNames.end() )
      typeName = named->second;

   if( declared != function->paramTypes.end() )
      return declared->second;

   return DECL_TYPE::ANY;
}

/* @st to a DLL: a STRUCT variable passed by pointer to a PTR or to the same STRUCT */
static bool structPointer( const EXPR &arg, DECL_TYPE parameter, const std::string &parameterName )
{
   if( arg.type != DECL_TYPE::STRUCT || arg.kind != EXPR_KIND::NAME )
      return false;

   if( parameter == DECL_TYPE::PTR )
      return true;

   return parameter == DECL_TYPE::STRUCT && parameterName == arg.typeName;
}

/* A STRUCT that lies in the fields of another STRUCT: a field or an element of an array field */
static bool nestedStruct( const EXPR &expr )
{
   return expr.type == DECL_TYPE::STRUCT && ( expr.structFieldAccess || expr.structArrayIndex );
}

/* A typed parameter after the last argument has no default value */
static bool omittedTyped( const FUNCTION *function, size_t count )
{
   for( size_t i = count; function && i < function->params.size(); ++i )
   {
      if( function->paramTypes.count( nameKey( function->params[i] ) ) != 0 )
         return true;
   }

   return false;
}

/* ---------------------------------------------------------------------------------------------
   Type checker
   --------------------------------------------------------------------------------------------- */

class TYPECHECKER
{
private:
   using TYPES = std::unordered_map<std::string, DECL_TYPE>;
   using TYPE_NAMES = std::unordered_map<std::string, std::string>;
   using VISITED = std::unordered_set<std::string>;

   /* Types and type names of the variables visible in a function */
   struct TYPE_SCOPE
   {
      TYPES types;
      TYPE_NAMES names;
   };

   std::string &m_error;
   const LOCATION &m_location;
   bool m_resolved = false;
   TYPES m_module;
   TYPE_NAMES m_moduleTypeNames;
   std::unordered_map<std::string, const STRUCT_DECL *> m_structs;
   std::unordered_map<std::string, const CLASS_DECL *> m_classes;
   std::unordered_map<std::string, const CALLBACK_DECL *> m_callbacks;
   std::unordered_map<std::string, const FUNCTION *> m_functions;
   std::unordered_map<std::string, const DLL_FUNCTION *> m_dllFunctions;
   std::unordered_map<std::string, const FUNCTION *> m_methods;
   std::unordered_map<std::string, const CLASS_MEMBER *> m_classData;
   std::unordered_set<std::string> m_importedFactories;

   bool fail( int line, const std::string &message )
   {
      if( m_location )
         m_error = m_location( line ) + ": error: " + message;
      else
         m_error = "<input>:" + std::to_string( line ) + ": error: " + message;

      return false;
   }

   /* Local scope first, then module STATIC */
   DECL_TYPE lookup( const TYPES &locals, const std::string &name ) const
   {
      const std::string key = nameKey( name );
      const auto local = locals.find( key );
      const auto global = m_module.find( key );

      if( local != locals.end() )
         return local->second;

      if( global != m_module.end() )
         return global->second;

      return DECL_TYPE::ANY;
   }

   std::string lookupTypeName( const TYPE_NAMES &locals, const std::string &name ) const
   {
      const std::string key = nameKey( name );
      const auto local = locals.find( key );
      const auto global = m_moduleTypeNames.find( key );

      if( local != locals.end() )
         return local->second;

      if( global != m_moduleTypeNames.end() )
         return global->second;

      return std::string();
   }

   /* Common type of two numbers; mixing signed and unsigned needs a signed type that holds both ranges */
   bool common( DECL_TYPE left, DECL_TYPE right, int line, const std::string &context, DECL_TYPE &result )
   {
      DECL_TYPE signedType;
      DECL_TYPE unsignedType;

      if( left == DECL_TYPE::ANY || right == DECL_TYPE::ANY )
      {
         result = DECL_TYPE::ANY;
         return true;
      }

      if( left == DECL_TYPE::FLOAT64 || right == DECL_TYPE::FLOAT64 )
      {
         result = DECL_TYPE::FLOAT64;
         return true;
      }

      /* FLOAT32 with any integer stays FLOAT32, as in C: decided by the author, constitution part II, Types */
      if( left == DECL_TYPE::FLOAT32 || right == DECL_TYPE::FLOAT32 )
      {
         result = DECL_TYPE::FLOAT32;
         return true;
      }

      if( isUnsignedType( left ) == isUnsignedType( right ) )
      {
         if( typeWidth( left ) >= typeWidth( right ) )
            result = promotedType( left );
         else
            result = promotedType( right );

         return true;
      }

      signedType = promotedType( IIF( isUnsignedType( left ), right, left ) );
      unsignedType = IIF( isUnsignedType( left ), left, right );

      if( typeWidth( signedType ) > typeWidth( unsignedType ) )
      {
         result = signedType;
         return true;
      }

      if( typeWidth( unsignedType ) < 64 )
      {
         result = DECL_TYPE::INT64;
         return true;
      }

      return fail( line, context + ": mixing " + typePair( left, right ) + mixedSigns );
   }

   /* ---------------------------------------------------------------------------------------------
      Classes
      --------------------------------------------------------------------------------------------- */

   bool unknownClass( const std::string &name ) const
   {
      return !name.empty() && !m_classes.count( nameKey( name ) );
   }

   bool inherits( const std::string &name, const std::string &target, VISITED &visited ) const
   {
      const std::string key = nameKey( name );
      const auto found = m_classes.find( key );

      if( key == target )
         return true;

      if( !visited.insert( key ).second || found == m_classes.end() )
         return false;

      for( const std::string &parent : found->second->parents )
      {
         if( inherits( parent, target, visited ) )
            return true;
      }

      return false;
   }

   /* source is target or inherits from it */
   bool classAssignable( const std::string &source, const std::string &target ) const
   {
      VISITED visited;

      return inherits( source, nameKey( target ), visited );
   }

   /* The last declaration in the class wins, then the parents in order */
   const CLASS_MEMBER *findMember( const std::string &name, const std::string &member, VISITED &visited ) const
   {
      const std::string key = nameKey( name );
      const auto found = m_classes.find( key );

      if( !visited.insert( key ).second || found == m_classes.end() )
         return nullptr;

      const std::vector<CLASS_MEMBER> &members = found->second->members;

      for( size_t i = members.size(); i > 0; --i )
      {
         if( nameKey( members[i - 1].name ) == member )
            return &members[i - 1];
      }

      for( const std::string &parent : found->second->parents )
      {
         const CLASS_MEMBER *inherited = findMember( parent, member, visited );

         if( inherited )
            return inherited;
      }

      return nullptr;
   }

   const CLASS_MEMBER *classMember( const std::string &className, const std::string &memberName ) const
   {
      VISITED visited;

      return findMember( className, nameKey( memberName ), visited );
   }

   bool hasOnError( const std::string &name, VISITED &visited ) const
   {
      const std::string key = nameKey( name );
      const auto found = m_classes.find( key );

      if( !visited.insert( key ).second || found == m_classes.end() )
         return false;

      for( const CLASS_MEMBER &member : found->second->members )
      {
         if( member.kind == "ONERROR" )
            return true;
      }

      for( const std::string &parent : found->second->parents )
      {
         if( hasOnError( parent, visited ) )
            return true;
      }

      return false;
   }

   bool classHasOnError( const std::string &className ) const
   {
      VISITED visited;

      return hasOnError( className, visited );
   }

   /* A message without a member goes to ON ERROR when the class has one */
   bool onErrorSend( const EXPR &expr ) const
   {
      const EXPR &receiver = *expr.args[0];
      const std::string name = IIF( isSetter( expr ), expr.text.substr( 1 ), expr.text );

      /* A member named _Name itself is no message for ON ERROR either */
      if( classMember( receiver.typeName, name ) || classMember( receiver.typeName, expr.text ) )
         return false;

      return classHasOnError( receiver.typeName );
   }

   /* The method body of the class or of the nearest parent */
   const FUNCTION *findMethod( const std::string &name, const std::string &method, VISITED &visited ) const
   {
      const std::string key = nameKey( name );
      const auto own = m_methods.find( key + ":" + method );
      const auto found = m_classes.find( key );

      if( !visited.insert( key ).second )
         return nullptr;

      if( own != m_methods.end() )
         return own->second;

      if( found == m_classes.end() )
         return nullptr;

      for( const std::string &parent : found->second->parents )
      {
         const FUNCTION *inherited = findMethod( parent, method, visited );

         if( inherited )
            return inherited;
      }

      return nullptr;
   }

   const FUNCTION *classMethod( const std::string &className, const std::string &methodName ) const
   {
      VISITED visited;

      return findMethod( className, nameKey( methodName ), visited );
   }

   /* ---------------------------------------------------------------------------------------------
      Conversions
      --------------------------------------------------------------------------------------------- */

   /* @Function() for a CALLBACK: the parameter types and the result must match the signature */
   bool callbackAddress( EXPR &expr, const std::string &targetName, const std::string &context )
   {
      const auto callback = m_callbacks.find( nameKey( targetName ) );
      const auto function = m_functions.find( nameKey( expr.text ) );

      if( callback == m_callbacks.end() )
         return fail( expr.line, context + ": unknown CALLBACK type " + targetName );

      if( function == m_functions.end() || function->second->isDll || !function->second->className.empty() )
         return fail( expr.line, context + ": @" + expr.text + "() is not an xDev function of a module" );

      const CALLBACK_DECL &signature = *callback->second;
      const FUNCTION &target = *function->second;

      if( signature.params.size() != target.params.size() )
         return fail( expr.line, context + ": wrong number of parameters of function " + expr.text );

      for( size_t i = 0; i < signature.params.size(); ++i )
      {
         const auto declared = signature.paramTypes.find( nameKey( signature.params[i] ) );
         const auto found = target.paramTypes.find( nameKey( target.params[i] ) );
         DECL_TYPE expected;

         if( declared == signature.paramTypes.end() )
            return fail( expr.line, context + ": missing CALLBACK parameter type: " + signature.params[i] );

         /* PSZ of C arrives as STRING */
         expected = IIF( declared->second == DECL_TYPE::PSZ, DECL_TYPE::STRING, declared->second );

         if( found == target.paramTypes.end() || found->second != expected )
         {
            std::string message = context + ": parameter " + std::to_string( i + 1 ) + " of function " + expr.text;

            return fail( expr.line, message + " requires type " + declTypeName( expected ) );
         }
      }

      if( signature.isProcedure != target.isProcedure )
         return fail( expr.line, context + callbackKind );

      if( !signature.isProcedure && ( !target.resultType || *target.resultType != *signature.resultType ) )
         return fail( expr.line, context + ": incompatible result type of function " + expr.text );

      expr.type = DECL_TYPE::CALLBACK;
      expr.typeName = nameKey( targetName );
      expr.nativeType = true;
      expr.conversion.reset();

      return true;
   }

   bool conversion( DECL_TYPE source, DECL_TYPE target, int line, const std::string &context,
                    std::optional<TYPE_CONVERSION> &result, bool cast = false )
   {
      TYPE_CONVERSION convert{ target };

      result.reset();

      if( source == target )
         return true;

      /* A STRUCT goes to ANY and back, checked at runtime; coerce() compares the names of two STRUCTs */
      if( source == DECL_TYPE::STRUCT || target == DECL_TYPE::STRUCT )
      {
         if( source != DECL_TYPE::ANY && target != DECL_TYPE::ANY )
            return fail( line, context + noStruct );

         convert.checkType = source == DECL_TYPE::ANY;
         result = convert;

         return true;
      }

      if( !convertible( source, target, cast ) )
      {
         std::string types = std::string( declTypeName( source ) ) + " -> " + declTypeName( target );

         if( isNumericType( source ) && isIntegerType( target ) )
            return fail( line, context + ": incompatible types " + types + "; a fraction to an integer requires CAST" );

         return fail( line, context + ": incompatible types " + types );
      }

      convert.explicitCast = cast;
      convert.checkType = source == DECL_TYPE::ANY && target != DECL_TYPE::ANY;

      if( isIntegerType( target ) && source != DECL_TYPE::LOGIC )
         convert.checkRange = needsRangeCheck( source, target );

      result = convert;

      return true;
   }

   /* CALLBACK takes @Function(), NIL or a value of the same CALLBACK type */
   bool coerceCallback( EXPR &expr, const std::string &name, const std::string &context, bool cast )
   {
      if( expr.kind == EXPR_KIND::FUNCTION_ADDRESS )
         return callbackAddress( expr, name, context );

      if( expr.type == DECL_TYPE::NIL )
      {
         expr.typeName = nameKey( name );
         return conversion( expr.type, DECL_TYPE::CALLBACK, expr.line, context, expr.conversion, cast );
      }

      if( expr.type == DECL_TYPE::CALLBACK && nameKey( expr.typeName ) == nameKey( name ) )
         return true;

      return fail( expr.line, context + ": incompatible CALLBACK types " + expr.typeName + " and " + name );
   }

   /* OBJECT takes NIL, a class that inherits from the target class, or ANY checked at runtime */
   bool coerceObject( EXPR &expr, DECL_TYPE target, const std::string &context, const std::string &targetName )
   {
      const std::string required = objectTarget( target, targetName );

      if( target == DECL_TYPE::OBJECT )
      {
         const std::string &className = IIF( targetName.empty(), expr.typeName, targetName );

         if( expr.type == DECL_TYPE::OBJECT && classAssignable( expr.typeName, className ) )
            return true;

         if( expr.type == DECL_TYPE::NIL )
            return true;

         if( expr.type == DECL_TYPE::ANY || ( expr.type == DECL_TYPE::OBJECT && expr.typeName.empty() ) )
         {
            TYPE_CONVERSION convert{ DECL_TYPE::OBJECT };

            convert.checkType = true;
            expr.conversion = convert;
            expr.conversionClass = nameKey( targetName );
            return true;
         }
      }

      if( expr.type == DECL_TYPE::OBJECT && target == DECL_TYPE::ANY )
         return true;

      return fail( expr.line, context + ": incompatible OBJECT types " + expr.typeName + " and " + required );
   }

   /* STRUCT takes the same STRUCT, or ANY checked at runtime; a STRUCT goes to ANY */
   bool coerceStruct( EXPR &expr, DECL_TYPE target, const std::string &context, const std::string &targetName )
   {
      /* A nested STRUCT as a whole is not a value: constitution part II, Structures */
      if( nestedStruct( expr ) )
         return fail( expr.line, context + ": a whole STRUCT field is not a value; use its fields or SClone()" );

      if( expr.type == DECL_TYPE::STRUCT && target == DECL_TYPE::STRUCT )
      {
         if( !targetName.empty() && expr.typeName != targetName )
            return fail( expr.line, context + ": incompatible STRUCT types " + expr.typeName + " and " + targetName );

         expr.conversion.reset();
         return true;
      }

      if( !conversion( expr.type, target, expr.line, context, expr.conversion ) )
         return false;

      if( target == DECL_TYPE::STRUCT )
         expr.conversionStruct = targetName;

      return true;
   }

   /* expr gets the conversion to target; CALLBACK needs the same named type, STRUCT and OBJECT also take ANY */
   bool coerce( EXPR &expr, DECL_TYPE target, const std::string &context, bool cast = false,
                const std::string &targetName = {} )
   {
      if( target == DECL_TYPE::CALLBACK )
         return coerceCallback( expr, targetName, context, cast );

      if( expr.type == DECL_TYPE::CALLBACK )
         return fail( expr.line, context + ": incompatible CALLBACK types " + expr.typeName + " and " + targetName );

      if( expr.type == DECL_TYPE::STRUCT || target == DECL_TYPE::STRUCT )
         return coerceStruct( expr, target, context, targetName );

      if( expr.type == DECL_TYPE::OBJECT || target == DECL_TYPE::OBJECT )
         return coerceObject( expr, target, context, targetName );

      return conversion( expr.type, target, expr.line, context, expr.conversion, cast );
   }

   /* ---------------------------------------------------------------------------------------------
      Declarations
      --------------------------------------------------------------------------------------------- */

   bool collectDecl( const STMT &stmt, const LOCAL_DECL &decl, TYPE_SCOPE &scope, bool moduleScope )
   {
      const DECL_TYPE type = decl.declaredType.value_or( DECL_TYPE::ANY );
      const std::string key = nameKey( decl.name );

      if( type == DECL_TYPE::PSZ )
         return fail( decl.line, "PSZ is a DLL ABI type; use STRING for an xDev variable" );

      /* Module STATIC are registered in registerStatics() */
      if( stmt.kind != STMT_KIND::STATIC || !moduleScope )
      {
         /* After name resolution the scope already holds every declaration */
         if( !m_resolved )
         {
            const auto inserted = scope.types.emplace( key, type );

            if( !inserted.second && ( type != DECL_TYPE::ANY || inserted.first->second != DECL_TYPE::ANY ) )
               return fail( decl.line, "duplicate declaration of typed variable: " + decl.name );
         }

         if( isNamedType( type ) )
            scope.names[key] = decl.declaredTypeName;

         if( type == DECL_TYPE::OBJECT && unknownClass( decl.declaredTypeName ) )
            return fail( decl.line, "unknown OBJECT type: " + decl.declaredTypeName );
      }

      if( !decl.dimensions.empty() && type != DECL_TYPE::ANY )
         return fail( decl.line, "array declaration requires ANY: " + decl.name );

      return true;
   }

   /* LOCAL and STATIC anywhere in the body */
   bool collect( const std::vector<STMT> &body, TYPE_SCOPE &scope, bool moduleScope = false )
   {
      for( const STMT &stmt : body )
      {
         if( stmt.kind == STMT_KIND::LOCAL || stmt.kind == STMT_KIND::STATIC )
         {
            for( const LOCAL_DECL &decl : stmt.locals )
            {
               if( !collectDecl( stmt, decl, scope, moduleScope ) )
                  return false;
            }
         }

         if( !collect( stmt.body, scope, moduleScope ) || !collect( stmt.elseBody, scope, moduleScope ) )
            return false;

         if( !collect( stmt.otherwiseBody, scope, moduleScope ) )
            return false;

         for( const CASE_BRANCH &branch : stmt.cases )
         {
            if( !collect( branch.body, scope, moduleScope ) )
               return false;
         }
      }

      return true;
   }

   /* ---------------------------------------------------------------------------------------------
      Operators
      --------------------------------------------------------------------------------------------- */

   /* Two CALLBACK operands need the same named type; @Function() alone has no type name */
   bool sameCallback( const EXPR &expr, const std::string &op, const EXPR &left, const EXPR &right )
   {
      const std::string &leftName = left.typeName;
      const std::string &rightName = right.typeName;

      if( leftName.empty() && rightName.empty() )
         return fail( expr.line, "operator " + op + ": CALLBACK function addresses require the context of a named type" );

      if( !leftName.empty() && !rightName.empty() && nameKey( leftName ) != nameKey( rightName ) )
         return fail( expr.line, "operator " + op + ": incompatible CALLBACK types " + leftName + " and " + rightName );

      return true;
   }

   /* Numbers without native types are computed at runtime; only the result type is known */
   bool dynamicNumeric( EXPR &expr, const std::string &op, bool comparison, EXPR &left, EXPR &right )
   {
      const bool integers = isIntegerType( left.type ) && isIntegerType( right.type );

      expr.operationType = DECL_TYPE::ANY;

      if( comparison )
         expr.type = DECL_TYPE::LOGIC;
      else if( op == "/" || op == "^" || !integers )
         expr.type = DECL_TYPE::FLOAT64;
      else if( op == "%" )
         expr.type = DECL_TYPE::INT64;
      else
         expr.type = DECL_TYPE::ANY;

      return coerce( left, DECL_TYPE::ANY, "operator " + op ) && coerce( right, DECL_TYPE::ANY, "operator " + op );
   }

   bool binary( EXPR &expr, const std::string &op, EXPR &left, EXPR &right )
   {
      const DECL_TYPE a = left.type;
      const DECL_TYPE b = right.type;
      const bool equality = op == "=" || op == "==" || op == "!=";
      const bool comparison = equality || op == "<" || op == "<=" || op == ">" || op == ">=";
      const std::string context = "operator " + op;
      DECL_TYPE operation = DECL_TYPE::ANY;
      std::string operationTypeName;

      if( a == DECL_TYPE::STRUCT || b == DECL_TYPE::STRUCT )
         return fail( expr.line, "operators are not defined for STRUCT" );

      expr.nativeType = left.nativeType || right.nativeType;

      if( !equality && ( isAddress( a ) || isAddress( b ) ) )
         return fail( expr.line, context + " is not allowed for PTR/CALLBACK" );

      if( op == ".AND." || op == ".OR." )
         operation = DECL_TYPE::LOGIC;
      else if( equality && callbackPair( a, b ) )
      {
         if( a == DECL_TYPE::CALLBACK && b == DECL_TYPE::CALLBACK && !sameCallback( expr, op, left, right ) )
            return false;

         operation = DECL_TYPE::CALLBACK;
         operationTypeName = IIF( !left.typeName.empty(), left.typeName, right.typeName );
      }
      else if( equality && pointerPair( a, b ) )
         operation = DECL_TYPE::PTR;
      else if( op == "$" )
         operation = DECL_TYPE::STRING;
      else if( a == DECL_TYPE::DATE || b == DECL_TYPE::DATE )
         operation = DECL_TYPE::ANY;
      else if( a == DECL_TYPE::ANY || b == DECL_TYPE::ANY )
         operation = DECL_TYPE::ANY;
      else if( isNumericType( a ) && isNumericType( b ) )
      {
         if( expr.nativeType && op == "%" && ( !isIntegerType( a ) || !isIntegerType( b ) ) )
            return fail( expr.line, "operator % requires integer types" );

         if( !expr.nativeType )
            return dynamicNumeric( expr, op, comparison, left, right );

         if( !common( a, b, expr.line, context, operation ) )
            return false;

         if( op == "^" || op == "/" )
            operation = DECL_TYPE::FLOAT64;
      }
      else if( equality && ( a == DECL_TYPE::NIL || b == DECL_TYPE::NIL ) )
         operation = DECL_TYPE::ANY;
      else if( equality && a == DECL_TYPE::OBJECT && b == DECL_TYPE::OBJECT )
         operation = DECL_TYPE::ANY;
      else if( a == b && sameTypeOperator( a, op, comparison ) )
         operation = a;
      else
         return fail( expr.line, context + ": incompatible types " + typePair( a, b ) );

      if( !coerce( left, operation, context, false, operationTypeName ) )
         return false;

      if( !coerce( right, operation, context, false, operationTypeName ) )
         return false;

      expr.operationType = operation;
      expr.checkOverflow = !comparison && isIntegerType( operation );

      if( comparison || op == "$" || op == ".AND." || op == ".OR." )
         expr.type = DECL_TYPE::LOGIC;
      else
         expr.type = operation;

      /* PTR and CALLBACK stay native; other operations only when their type is known */
      expr.nativeType = ( expr.nativeType && operation != DECL_TYPE::ANY ) || isAddress( operation );

      return true;
   }

   /* ---------------------------------------------------------------------------------------------
      Expressions
      --------------------------------------------------------------------------------------------- */

   bool literal( EXPR &expr, DECL_TYPE type )
   {
      expr.type = type;

      return true;
   }

   bool arrayLiteral( EXPR &expr )
   {
      for( const EXPR_PTR &arg : expr.args )
      {
         if( nestedStruct( *arg ) )
            return fail( arg->line, "a whole STRUCT field is not a value; use its fields or SClone()" );
      }

      expr.type = DECL_TYPE::ARRAY;

      return true;
   }

   bool name( EXPR &expr, const TYPE_SCOPE &scope )
   {
      expr.type = lookup( scope.types, expr.text );
      expr.typeName = lookupTypeName( scope.names, expr.text );
      expr.nativeType = expr.type != DECL_TYPE::ANY;

      return true;
   }

   bool functionAddress( EXPR &expr )
   {
      if( !m_functions.count( nameKey( expr.text ) ) )
         return fail( expr.line, "function does not exist in @" + expr.text + "()" );

      expr.type = DECL_TYPE::CALLBACK;
      expr.nativeType = true;

      return true;
   }

   /* CAST( value AS type ): the parser has set the type */
   bool cast( EXPR &expr )
   {
      expr.nativeType = expr.type != DECL_TYPE::ANY;

      return coerce( *expr.args[0], expr.type, "CAST", true );
   }

   /* Block parameters are ANY inside the block */
   bool block( EXPR &expr, const TYPE_SCOPE &scope )
   {
      TYPE_SCOPE nested = scope;

      for( const std::string &param : expr.blockParams )
         nested.types[nameKey( param )] = DECL_TYPE::ANY;

      for( EXPR_PTR &arg : expr.args )
      {
         if( !expression( *arg, nested ) )
            return false;
      }

      expr.type = DECL_TYPE::CODEBLOCK;

      return true;
   }

   bool fieldAlias( EXPR &expr )
   {
      if( !coerce( *expr.args[0], DECL_TYPE::ANY, "field alias" ) )
         return false;

      expr.type = DECL_TYPE::ANY;

      return true;
   }

   bool alias( EXPR &expr )
   {
      if( !coerce( *expr.args[0], DECL_TYPE::ANY, "alias" ) )
         return false;

      expr.type = expr.args.back()->type;
      expr.nativeType = expr.args.back()->nativeType;

      return true;
   }

   /* ( a, b, c ) has the value of the last expression */
   bool group( EXPR &expr )
   {
      expr.type = expr.args.back()->type;
      expr.typeName = expr.args.back()->typeName;
      expr.nativeType = expr.args.back()->nativeType;

      return true;
   }

   /* st.field[n] of a fixed array field: the index is an integer, the element is native */
   bool structIndex( EXPR &expr )
   {
      const EXPR &field = *expr.args[0];

      if( !coerce( *expr.args[1], DECL_TYPE::INT64, "STRUCT array index" ) )
         return false;

      expr.structArrayIndex = true;
      expr.fixedArrayCount = field.fixedArrayCount;
      expr.type = field.arrayElementType;
      expr.typeName = field.arrayElementTypeName;
      expr.nativeType = true;

      return true;
   }

   bool subscript( EXPR &expr )
   {
      const EXPR &container = *expr.args[0];
      DECL_TYPE key;

      if( container.structFieldAccess && container.fixedArrayCount != 0 )
         return structIndex( expr );

      if( !indexable( container.type ) )
         return fail( expr.line, "indexing requires an array" );

      /* HASH and ANY (which may hold a hash) accept a key of any type; the runtime checks it */
      key = IIF( container.type == DECL_TYPE::ARRAY, DECL_TYPE::INT64, DECL_TYPE::ANY );
      if( !coerce( *expr.args[1], key, "array index" ) )
         return false;

      expr.type = DECL_TYPE::ANY;

      return true;
   }

   bool unary( EXPR &expr )
   {
      EXPR &arg = *expr.args[0];

      expr.nativeType = arg.nativeType;

      if( expr.text == ".NOT." )
      {
         if( !coerce( arg, DECL_TYPE::LOGIC, "operator .NOT." ) )
            return false;

         expr.type = DECL_TYPE::LOGIC;
         expr.operationType = IIF( expr.nativeType, expr.type, DECL_TYPE::ANY );
         return true;
      }

      /* Unary + of a dynamic value changes nothing */
      if( expr.text == "+" && !expr.nativeType )
      {
         expr.type = arg.type;
         return true;
      }

      if( arg.type != DECL_TYPE::ANY && !isNumericType( arg.type ) )
         return fail( expr.line, "operator " + expr.text + " requires a number" );

      /* A dynamic integer may leave the INT64 range when negated, so it gives ANY; a minus before a number
         literal is a constant of the type of the literal, as in C: constitution part II, Types */
      if( expr.nativeType )
         expr.type = promotedType( arg.type );
      else if( arg.type == DECL_TYPE::INT64 && arg.kind != EXPR_KIND::NUMBER )
         expr.type = DECL_TYPE::ANY;
      else
         expr.type = arg.type;

      if( !coerce( arg, expr.type, "operator " + expr.text ) )
         return false;

      expr.checkOverflow = expr.text == "-" && isIntegerType( expr.type );
      expr.operationType = IIF( expr.nativeType, expr.type, DECL_TYPE::ANY );

      return true;
   }

   bool assign( EXPR &expr )
   {
      EXPR &target = *expr.args[0];
      EXPR &value = *expr.args[1];
      const DECL_TYPE type = target.type;

      if( nestedStruct( target ) )
         return fail( expr.line, "a whole STRUCT field is not a value; assign its fields" );

      if( expr.assignOp == ASSIGN_OP::SET )
      {
         if( !coerce( value, type, "assignment", false, target.typeName ) )
            return false;
      }
      else
      {
         /* x += y is checked as x + y, then stored back into x */
         if( !binary( expr, assignOperator( expr.assignOp ), target, value ) )
            return false;

         if( !conversion( expr.type, type, expr.line, "assignment with an operator", expr.storeConversion ) )
            return false;
      }

      expr.type = type;
      expr.typeName = target.typeName;
      expr.nativeType = target.nativeType;

      return true;
   }

   /* ++ and -- compute in the promoted type and store back into the variable type */
   bool update( EXPR &expr )
   {
      EXPR &arg = *expr.args[0];

      if( arg.type != DECL_TYPE::ANY && !isNumericType( arg.type ) )
         return fail( expr.line, "operator ++/-- requires a number" );

      expr.type = arg.type;
      expr.nativeType = arg.nativeType;
      expr.operationType = promotedType( arg.type );
      expr.checkOverflow = isIntegerType( expr.operationType );

      if( !coerce( arg, expr.operationType, "operator ++/--" ) )
         return false;

      return conversion( expr.operationType, expr.type, expr.line, "operator ++/--", expr.storeConversion );
   }

   /* Two OBJECT values: the class that the other one inherits from, else ANY */
   void iifClass( EXPR &expr, const std::string &leftName, const std::string &rightName )
   {
      expr.type = DECL_TYPE::OBJECT;

      if( classAssignable( rightName, leftName ) )
         expr.typeName = leftName;
      else if( classAssignable( leftName, rightName ) )
         expr.typeName = rightName;
      else
         expr.type = DECL_TYPE::ANY;
   }

   /* Result type of IIF: the type of both values, a named type with NIL, a common number type, else ANY */
   bool iifType( EXPR &expr, const EXPR &first, const EXPR &second )
   {
      const DECL_TYPE left = first.type;
      const DECL_TYPE right = second.type;

      if( left == right && left == DECL_TYPE::OBJECT )
      {
         iifClass( expr, first.typeName, second.typeName );
         return true;
      }

      /* Two different STRUCTs give ANY */
      if( left == right && left == DECL_TYPE::STRUCT && first.typeName != second.typeName )
      {
         expr.type = DECL_TYPE::ANY;
         return true;
      }

      if( left == right )
      {
         expr.type = left;
         expr.typeName = first.typeName;
         return true;
      }

      if( withNil( left, right, DECL_TYPE::OBJECT ) || withNil( left, right, DECL_TYPE::CALLBACK ) )
      {
         expr.type = IIF( left == DECL_TYPE::NIL, right, left );
         expr.typeName = IIF( left == DECL_TYPE::NIL, second.typeName, first.typeName );
         return true;
      }

      if( expr.nativeType && isNumericType( left ) && isNumericType( right ) )
         return common( left, right, expr.line, "IIF result", expr.type );

      expr.type = DECL_TYPE::ANY;

      return true;
   }

   bool iif( EXPR &expr )
   {
      const EXPR &first = *expr.args[1];
      const EXPR &second = *expr.args[2];

      if( !coerce( *expr.args[0], DECL_TYPE::LOGIC, "IIF condition" ) )
         return false;

      expr.nativeType = first.nativeType || second.nativeType;

      if( !iifType( expr, first, second ) )
         return false;

      expr.nativeType = expr.nativeType && expr.type != DECL_TYPE::ANY && expr.type != DECL_TYPE::OBJECT;

      if( !coerce( *expr.args[1], expr.type, "IIF result", false, expr.typeName ) )
         return false;

      return coerce( *expr.args[2], expr.type, "IIF result", false, expr.typeName );
   }

   bool expression( EXPR &expr, const TYPE_SCOPE &scope )
   {
      if( expr.kind == EXPR_KIND::BLOCK )
         return block( expr, scope );

      for( EXPR_PTR &arg : expr.args )
      {
         if( !expression( *arg, scope ) )
            return false;
      }

      switch( expr.kind )
      {
      case EXPR_KIND::NIL:                return literal( expr, DECL_TYPE::NIL );
      case EXPR_KIND::NUMBER:             return literal( expr, numberType( expr ) );
      case EXPR_KIND::STRING:             return literal( expr, DECL_TYPE::STRING );
      case EXPR_KIND::LOGICAL:            return literal( expr, DECL_TYPE::LOGIC );
      case EXPR_KIND::ARRAY:              return arrayLiteral( expr );
      case EXPR_KIND::NAME:               return name( expr, scope );
      case EXPR_KIND::FUNCTION_ADDRESS:   return functionAddress( expr );
      case EXPR_KIND::CAST:               return cast( expr );
      case EXPR_KIND::CALL:               return call( expr );
      case EXPR_KIND::SEND:               return send( expr );
      case EXPR_KIND::FIELD:              return fieldAlias( expr );
      case EXPR_KIND::ALIAS:              return alias( expr );
      case EXPR_KIND::GROUP:              return group( expr );
      case EXPR_KIND::INDEX:              return subscript( expr );
      case EXPR_KIND::UNARY:              return unary( expr );
      case EXPR_KIND::BINARY:             return binary( expr, expr.text, *expr.args[0], *expr.args[1] );
      case EXPR_KIND::ASSIGN:             return assign( expr );
      case EXPR_KIND::UPDATE:             return update( expr );
      case EXPR_KIND::IIF:                return iif( expr );
      case EXPR_KIND::BLOCK:              return true;
      }

      return true;
   }

   /* ---------------------------------------------------------------------------------------------
      Calls
      --------------------------------------------------------------------------------------------- */

   /* Argument i: @ passes a variable of the same type; a DLL takes @ only for a STRUCT */
   bool argument( EXPR &expr, const FUNCTION *function, bool dll, size_t i )
   {
      EXPR &arg = *expr.args[i];
      std::string parameterName;
      const DECL_TYPE parameter = parameterType( function, i, parameterName );
      const bool reference = i < expr.argByReference.size() && expr.argByReference[i];
      const std::string context = "argument " + std::to_string( i + 1 ) + " of function " + expr.text;

      if( reference && dll && arg.type == DECL_TYPE::STRUCT && withoutCLayout( arg.typeName ) )
         return fail( arg.line, context + ": STRUCT with a non-C field has no C layout and cannot be passed to a DLL" );

      /* A STRUCT goes to a DLL by @st: constitution part II, Structures */
      if( dll && !reference && parameter == DECL_TYPE::STRUCT )
         return fail( arg.line, context + ": STRUCT is passed to a DLL by @" );

      if( reference && dll && structPointer( arg, parameter, parameterName ) )
         return true;

      if( reference && dll )
         return fail( arg.line, "DLL FUNCTION accepts @ only to pass STRUCT by pointer" );

      if( reference && arg.type != DECL_TYPE::ANY && parameter != DECL_TYPE::ANY && arg.type != parameter )
         return fail( arg.line, context + ": @ parameter requires an identical type" );

      if( !coerce( arg, parameter, context, false, parameterName ) )
         return false;

      if( reference && !conversion( parameter, arg.type, arg.line, context, arg.storeConversion ) )
         return false;

      return true;
   }

   /* Missing arguments must not have a type; a class factory returns its OBJECT */
   bool callResult( EXPR &expr, const FUNCTION &function )
   {
      for( size_t i = expr.args.size(); i < function.params.size(); ++i )
      {
         const auto declared = function.paramTypes.find( nameKey( function.params[i] ) );

         if( declared != function.paramTypes.end() && declared->second != DECL_TYPE::ANY )
            return fail( expr.line, "missing typed argument: " + expr.text + ", " + function.params[i] );
      }

      if( !function.factoryClass.empty() )
      {
         expr.type = DECL_TYPE::OBJECT;
         expr.typeName = function.factoryClass;
         expr.nativeType = false;
         return true;
      }

      if( function.isProcedure )
         expr.type = DECL_TYPE::NIL;
      else
         expr.type = function.resultType.value_or( DECL_TYPE::ANY );

      expr.typeName = function.resultTypeName;
      expr.nativeType = !function.isProcedure && expr.type != DECL_TYPE::ANY && expr.type != DECL_TYPE::OBJECT;

      return true;
   }

   bool call( EXPR &expr )
   {
      const std::string key = nameKey( expr.text );
      const auto found = m_functions.find( key );
      const auto dll = m_dllFunctions.find( key );
      const FUNCTION *function = nullptr;
      const bool isDll = dll != m_dllFunctions.end();

      if( found != m_functions.end() )
         function = found->second;

      /* SClone( st.field ) copies a nested STRUCT, which is not a value by itself: constitution part II, Structures */
      if( key == "SCLONE" && !function && expr.args.size() == 1 && nestedStruct( *expr.args[0] ) )
      {
         expr.type = DECL_TYPE::STRUCT;
         expr.typeName = expr.args[0]->typeName;
         expr.nativeType = true;
         return true;
      }

      if( isDll && expr.args.size() != dll->second->params.size() )
      {
         std::string count = std::to_string( dll->second->params.size() );

         return fail( expr.line, "wrong number of arguments of DLL FUNCTION " + expr.text + ", expected " + count );
      }

      for( size_t i = 0; i < expr.args.size(); ++i )
      {
         if( !argument( expr, function, isDll, i ) )
            return false;
      }

      if( function )
         return callResult( expr, *function );

      /* Factory of an imported class */
      if( expr.args.empty() && m_importedFactories.count( key ) )
      {
         expr.type = DECL_TYPE::OBJECT;
         expr.typeName = key;
         expr.nativeType = false;
         return true;
      }

      expr.type = DECL_TYPE::ANY;

      return true;
   }

   /* ---------------------------------------------------------------------------------------------
      Messages
      --------------------------------------------------------------------------------------------- */

   /* A message to an OBJECT of a known class is checked against the class */
   bool knownClassSend( const EXPR &expr ) const
   {
      if( expr.args.empty() || expr.sendToSuper )
         return false;

      if( expr.args[0]->type != DECL_TYPE::OBJECT || expr.args[0]->typeName.empty() )
         return false;

      return !onErrorSend( expr );
   }

   /* Too many arguments, or a missing typed argument, is an error */
   bool methodCall( EXPR &expr, const CLASS_MEMBER &member )
   {
      const std::string &className = expr.args[0]->typeName;
      const FUNCTION *function = classMethod( className, expr.text );
      const size_t count = expr.args.size() - 1;

      if( count > member.params.size() || omittedTyped( function, count ) )
      {
         std::string required = std::to_string( member.params.size() );

         return fail( expr.line, "wrong number of arguments of method " + className + ":" + expr.text + ", expected " + required );
      }

      for( size_t i = 1; i < expr.args.size(); ++i )
      {
         std::string parameterName;
         const DECL_TYPE parameter = parameterType( function, i - 1, parameterName );
         const std::string context = "argument of method " + expr.text;
         /* argByReference has no entry for the receiver, args[0] */
         const bool reference = i - 1 < expr.argByReference.size() && expr.argByReference[i - 1];
         EXPR &arg = *expr.args[i];

         /* @ follows the rules of a function call */
         if( reference && arg.type != DECL_TYPE::ANY && parameter != DECL_TYPE::ANY && arg.type != parameter )
            return fail( arg.line, context + ": @ parameter requires an identical type" );

         if( !coerce( arg, parameter, context, false, parameterName ) )
            return false;

         if( reference && !conversion( parameter, arg.type, arg.line, context, arg.storeConversion ) )
            return false;
      }

      expr.type = DECL_TYPE::ANY;
      expr.typeName.clear();
      expr.nativeType = false;

      if( function && !function->isProcedure )
         expr.type = function->resultType.value_or( DECL_TYPE::ANY );

      if( function )
         expr.typeName = function->resultTypeName;

      return true;
   }

   /* DATA and CLASSDATA have their declared type; other members are ANY */
   bool dataAccess( EXPR &expr, const CLASS_MEMBER &member, bool setting, const std::string &memberName )
   {
      const bool data = member.kind == "DATA" || member.kind == "CLASSDATA";

      if( data && setting )
      {
         if( !coerce( *expr.args[1], member.type, "assignment of field " + memberName, false, member.typeName ) )
            return false;
      }

      expr.type = IIF( data, member.type, DECL_TYPE::ANY );
      expr.typeName = IIF( data, member.typeName, std::string() );
      expr.nativeType = false;

      return true;
   }

   bool classSend( EXPR &expr )
   {
      const EXPR &receiver = *expr.args[0];
      /* obj:_Name( x ) calls a method that is really named _Name, only otherwise it assigns Name */
      const CLASS_MEMBER *named = classMember( receiver.typeName, expr.text );
      const bool setting = isSetter( expr ) && !( named && expr.sendHasParentheses && isMethod( named->kind ) );
      const std::string memberName = IIF( setting, expr.text.substr( 1 ), expr.text );
      const CLASS_MEMBER *member = classMember( receiver.typeName, memberName );
      bool method;

      /* Every object has className(), the runtime answers it */
      if( !member && nameKey( expr.text ) == "CLASSNAME" && expr.sendHasParentheses && expr.args.size() == 1 )
      {
         expr.type = DECL_TYPE::ANY;
         expr.typeName.clear();
         expr.nativeType = false;
         return true;
      }

      if( !member )
         return fail( expr.line, "missing member " + memberName + " in class " + receiver.typeName );

      method = isMethod( member->kind );

      if( method && !expr.sendHasParentheses )
         return fail( expr.line, "a method requires parentheses: " + expr.text );

      if( !method && expr.sendHasParentheses )
         return fail( expr.line, "a data member is not a call: " + expr.text );

      if( method )
         return methodCall( expr, *member );

      return dataAccess( expr, *member, setting, memberName );
   }

   bool structField( EXPR &expr )
   {
      const std::string &structName = expr.args[0]->typeName;
      const auto structure = m_structs.find( structName );
      const bool setting = expr.args.size() == 2;
      const std::string fieldName = IIF( setting, expr.text.substr( 1 ), expr.text );
      const STRUCT_FIELD *field;
      size_t index;

      if( structure == m_structs.end() )
         return fail( expr.line, "unknown STRUCT: " + structName );

      index = fieldIndex( *structure->second, fieldName );
      if( index == structure->second->fields.size() )
         return fail( expr.line, "missing field " + fieldName + " in STRUCT " + structName );

      field = &structure->second->fields[index];
      if( setting && field->arrayCount != 0 && !field->text )
         return fail( expr.line, "STRUCT array requires assignment of its elements" );

      if( setting && field->type == DECL_TYPE::STRUCT )
         return fail( expr.line, "a whole STRUCT field is not a value; assign its fields" );

      expr.structFieldAccess = true;
      expr.structFieldIndex = index;
      expr.containerTypeName = structName;
      expr.typeName = field->typeName;
      expr.fixedArrayCount = field->arrayCount;
      expr.type = field->type;
      expr.nativeType = true;

      /* A fixed array field: the elements have the field type */
      if( field->arrayCount != 0 )
      {
         expr.type = DECL_TYPE::ARRAY;
         expr.arrayElementType = field->type;
         expr.arrayElementTypeName = field->typeName;
      }

      /* A field[ N ] AS CHAR as a whole is a STRING, as char[ N ] in C: constitution part II, Structures */
      if( field->text )
      {
         expr.type = DECL_TYPE::STRING;
         expr.structText = true;
      }

      if( setting && !coerce( *expr.args[1], expr.type, "assignment of a STRUCT field", false, field->typeName ) )
         return false;

      return true;
   }

   bool send( EXPR &expr )
   {
      if( knownClassSend( expr ) )
         return classSend( expr );

      if( isStructField( expr ) )
         return structField( expr );

      if( !expr.args.empty() && expr.args[0]->type == DECL_TYPE::STRUCT )
         return fail( expr.line, "STRUCT does not support messages; use value.field" );

      if( expr.dotMemberAccess )
         return fail( expr.line, "access with a dot requires a known STRUCT variable" );

      /* Any other message is sent at runtime */
      for( size_t i = 0; i < expr.args.size(); ++i )
      {
         EXPR &arg = *expr.args[i];
         const bool reference = i > 0 && i - 1 < expr.argByReference.size() && expr.argByReference[i - 1];

         if( !coerce( arg, DECL_TYPE::ANY, "method call" ) )
            return false;

         if( !reference )
            continue;

         if( !conversion( DECL_TYPE::ANY, arg.type, arg.line, "argument @ of a method", arg.storeConversion ) )
            return false;
      }

      expr.type = DECL_TYPE::ANY;

      return true;
   }

   /* ---------------------------------------------------------------------------------------------
      Statements
      --------------------------------------------------------------------------------------------- */

   /* Dimensions are integers; the initializer converts to the declared type */
   bool localDecl( LOCAL_DECL &decl, const TYPE_SCOPE &scope )
   {
      const DECL_TYPE type = decl.declaredType.value_or( DECL_TYPE::ANY );

      for( EXPR_PTR &dimension : decl.dimensions )
      {
         if( !expression( *dimension, scope ) || !coerce( *dimension, DECL_TYPE::INT64, "array dimension" ) )
            return false;
      }

      if( !decl.init )
         return true;

      if( !expression( *decl.init, scope ) )
         return false;

      return coerce( *decl.init, type, "initialization of " + decl.name, false, decl.declaredTypeName );
   }

   bool assignStatement( STMT &stmt, const TYPE_SCOPE &scope )
   {
      const DECL_TYPE type = lookup( scope.types, stmt.name );
      const std::string typeName = lookupTypeName( scope.names, stmt.name );

      return coerce( *stmt.expr, type, "assignment of " + stmt.name, false, typeName );
   }

   bool returnStatement( STMT &stmt, DECL_TYPE result, const std::string &resultName )
   {
      if( stmt.expr )
         return coerce( *stmt.expr, result, "RETURN", false, resultName );

      if( result != DECL_TYPE::ANY )
         return fail( stmt.line, "RETURN requires a result of type " + std::string( declTypeName( result ) ) );

      return true;
   }

   /* A typed counter fixes the type of the limit and the step; without STEP the step has the counter type */
   bool typedFor( STMT &stmt, DECL_TYPE counter )
   {
      EXPR &limit = *stmt.forLimit;
      DECL_TYPE limitType;
      DECL_TYPE stepType = counter;
      int stepLine = stmt.line;

      if( !common( counter, limit.type, limit.line, "FOR limit", limitType ) )
         return false;

      if( !coerce( limit, limitType, "FOR limit" ) )
         return false;

      if( stmt.forStep )
      {
         stepType = stmt.forStep->type;
         stepLine = stmt.forStep->line;
      }

      if( !common( counter, stepType, stepLine, "FOR step", stmt.operationType ) )
         return false;

      stmt.checkOverflow = isIntegerType( stmt.operationType );

      if( stmt.forStep && !coerce( *stmt.forStep, stmt.operationType, "FOR step" ) )
         return false;

      return conversion( stmt.operationType, counter, stmt.line, "FOR counter", stmt.storeConversion );
   }

   bool forStatement( STMT &stmt, const TYPE_SCOPE &scope )
   {
      const DECL_TYPE counter = lookup( scope.types, stmt.name );
      const EXPR *bounds[] = { stmt.expr.get(), stmt.forLimit.get(), stmt.forStep.get() };

      if( counter != DECL_TYPE::ANY && !isNumericType( counter ) )
         return fail( stmt.line, "FOR counter requires a number: " + stmt.name );

      for( const EXPR *value : bounds )
      {
         if( value && value->type != DECL_TYPE::ANY && !isNumericType( value->type ) )
            return fail( value->line, "FOR requires numeric limits and step" );
      }

      if( !coerce( *stmt.expr, counter, "FOR start" ) )
         return false;

      if( counter == DECL_TYPE::ANY )
         return true;

      return typedFor( stmt, counter );
   }

   /* RECOVER USING x: the error value arrives as ANY */
   bool recoverUsing( STMT &stmt, const TYPE_SCOPE &scope )
   {
      const DECL_TYPE type = lookup( scope.types, stmt.name );

      if( stmt.name.empty() )
         return true;

      return conversion( DECL_TYPE::ANY, type, stmt.line, "RECOVER USING", stmt.storeConversion );
   }

   bool statement( STMT &stmt, const TYPE_SCOPE &scope, DECL_TYPE result, const std::string &resultName )
   {
      switch( stmt.kind )
      {
      case STMT_KIND::ASSIGN:         return assignStatement( stmt, scope );
      case STMT_KIND::INDEX_ASSIGN:   return coerce( *stmt.expr, DECL_TYPE::ANY, "assignment of an array element" );
      case STMT_KIND::RETURN:         return returnStatement( stmt, result, resultName );
      case STMT_KIND::IF:
      case STMT_KIND::WHILE:          return coerce( *stmt.expr, DECL_TYPE::LOGIC, "condition" );
      case STMT_KIND::FOR:            return forStatement( stmt, scope );
      case STMT_KIND::SEQUENCE:       return recoverUsing( stmt, scope );
      case STMT_KIND::BREAK:          return !stmt.expr || coerce( *stmt.expr, DECL_TYPE::ANY, "BREAK" );
      default:                        return true;
      }
   }

   /* DO CASE takes LOGIC conditions; SWITCH compares each label with the selector as == */
   bool caseCondition( const STMT &stmt, CASE_BRANCH &branch, const TYPE_SCOPE &scope )
   {
      EXPR selector{};
      EXPR comparison{};

      if( !expression( *branch.condition, scope ) )
         return false;

      if( stmt.kind == STMT_KIND::DO_CASE )
         return coerce( *branch.condition, DECL_TYPE::LOGIC, "CASE condition" );

      selector.type = stmt.expr->type;
      selector.nativeType = stmt.expr->nativeType;
      selector.line = stmt.expr->line;
      comparison.line = branch.condition->line;

      if( !binary( comparison, "==", selector, *branch.condition ) )
         return false;

      branch.operationType = comparison.operationType;
      branch.selectorConversion = selector.conversion;

      return true;
   }

   bool statements( std::vector<STMT> &body, const TYPE_SCOPE &scope, DECL_TYPE result,
                    const std::string &resultName = {} )
   {
      for( STMT &stmt : body )
      {
         EXPR *values[] = { stmt.expr.get(), stmt.target.get(), stmt.forLimit.get(), stmt.forStep.get() };

         for( EXPR *value : values )
         {
            if( value && !expression( *value, scope ) )
               return false;
         }

         for( LOCAL_DECL &decl : stmt.locals )
         {
            if( !localDecl( decl, scope ) )
               return false;
         }

         if( !statement( stmt, scope, result, resultName ) )
            return false;

         for( CASE_BRANCH &branch : stmt.cases )
         {
            if( branch.condition && !caseCondition( stmt, branch, scope ) )
               return false;

            if( !statements( branch.body, scope, result, resultName ) )
               return false;
         }

         if( !statements( stmt.body, scope, result, resultName ) )
            return false;

         if( !statements( stmt.elseBody, scope, result, resultName ) )
            return false;

         if( !statements( stmt.otherwiseBody, scope, result, resultName ) )
            return false;
      }

      return true;
   }

   /* ---------------------------------------------------------------------------------------------
      Program
      --------------------------------------------------------------------------------------------- */

   bool registerStructs( const PROGRAM &program )
   {
      for( const STRUCT_DECL &structure : program.structs )
      {
         if( !m_structs.emplace( structure.name, &structure ).second )
            return fail( structure.line, "duplicate STRUCT declaration: " + structure.name );
      }

      /* A field of STRUCT type needs a declared STRUCT */
      for( const STRUCT_DECL &structure : program.structs )
      {
         for( const STRUCT_FIELD &field : structure.fields )
         {
            if( field.type == DECL_TYPE::STRUCT && !m_structs.count( field.typeName ) )
               return fail( field.line, "unknown STRUCT field type: " + field.typeName );
         }
      }

      return true;
   }

   /* Own and imported classes; an imported class has a factory and its methods */
   bool registerClasses( const PROGRAM &program )
   {
      for( const CLASS_DECL &cls : program.classes )
      {
         if( !m_classes.emplace( nameKey( cls.name ), &cls ).second )
            return fail( 0, "duplicate class declaration: " + cls.name );
      }

      for( const CLASS_DECL &cls : program.importedClasses )
      {
         if( m_classes.emplace( nameKey( cls.name ), &cls ).second )
            m_importedFactories.insert( nameKey( cls.name ) );
      }

      for( const FUNCTION &function : program.importedMethods )
      {
         if( m_importedFactories.count( nameKey( function.className ) ) )
            m_methods.emplace( methodKey( function ), &function );
      }

      for( const CLASS_DECL &cls : program.classes )
      {
         for( const std::string &parent : cls.parents )
         {
            if( !m_classes.count( nameKey( parent ) ) )
               return fail( 0, "unknown base class " + parent + " of class " + cls.name );
         }
      }

      return true;
   }

   /* Typed CLASSDATA: its initializer function is checked against the member type */
   void registerClassData( const PROGRAM &program )
   {
      for( const CLASS_DECL &cls : program.classes )
      {
         for( const CLASS_MEMBER &member : cls.members )
         {
            if( member.kind == "CLASSDATA" && member.type != DECL_TYPE::ANY )
               m_classData.emplace( "__XDEV_" + cls.name + "_CLASSDATA_" + member.name, &member );
         }
      }
   }

   bool registerCallbacks( const PROGRAM &program )
   {
      for( const CALLBACK_DECL &callback : program.callbacks )
      {
         if( !m_callbacks.emplace( nameKey( callback.name ), &callback ).second )
            return fail( callback.line, "duplicate CALLBACK declaration: " + callback.name );

         for( const std::string &name : callback.params )
         {
            if( !callback.paramTypes.count( nameKey( name ) ) )
               return fail( callback.line, "CALLBACK: missing parameter type: " + name );
         }

         for( const auto &parameter : callback.paramTypes )
         {
            if( !callbackValue( parameter.second ) )
               return fail( callback.line, callbackParameter + parameter.first );
         }

         if( !callback.isProcedure && !callbackResultType( callback.resultType ) )
            return fail( callback.line, callbackResult );
      }

      return true;
   }

   /* DLL parameters have C types; a STRUCT or CALLBACK parameter names a declared type */
   bool dllParameters( const DLL_FUNCTION &function )
   {
      for( const auto &parameter : function.paramTypes )
      {
         const auto named = function.paramTypeNames.find( parameter.first );
         const bool known = named != function.paramTypeNames.end();

         if( !abiType( parameter.second ) )
            return fail( function.line, "DLL FUNCTION/PROCEDURE: parameter requires a C type: " + parameter.first );

         if( parameter.second == DECL_TYPE::STRUCT && ( !known || !m_structs.count( named->second ) ) )
            return fail( function.line, "DLL FUNCTION: unknown STRUCT type of parameter: " + parameter.first );

         if( parameter.second == DECL_TYPE::STRUCT && withoutCLayout( named->second ) )
            return fail( function.line, "DLL FUNCTION: STRUCT with a non-C field has no C layout: " + parameter.first );

         if( parameter.second == DECL_TYPE::CALLBACK && ( !known || !m_callbacks.count( named->second ) ) )
            return fail( function.line, "DLL FUNCTION/PROCEDURE: unknown CALLBACK type of parameter: " + parameter.first );
      }

      for( const std::string &name : function.params )
      {
         if( !function.paramTypes.count( nameKey( name ) ) )
            return fail( function.line, "DLL FUNCTION/PROCEDURE: missing parameter type: " + name );
      }

      return true;
   }

   bool registerDllFunctions( const PROGRAM &program )
   {
      for( const DLL_FUNCTION &function : program.dllFunctions )
      {
         if( !m_functions.emplace( nameKey( function.name ), &function ).second )
            return fail( function.line, "duplicate function: " + function.name );

         m_dllFunctions.emplace( nameKey( function.name ), &function );

         if( !function.isProcedure && !dllResultType( function.resultType ) )
            return fail( function.line, "DLL FUNCTION: result requires a C type (number, LOGIC, PTR or PSZ)" );

         if( !dllParameters( function ) )
            return false;

         if( function.resultType == DECL_TYPE::CALLBACK && !m_callbacks.count( function.resultTypeName ) )
            return fail( function.line, "DLL FUNCTION: unknown CALLBACK type of result: " + function.resultTypeName );
      }

      return true;
   }

   /* A STRUCT with a field of a type outside C, also in a nested STRUCT, has no C layout */
   bool withoutCLayout( const std::string &name ) const
   {
      const auto structure = m_structs.find( name );

      if( structure == m_structs.end() )
         return false;

      for( const STRUCT_FIELD &field : structure->second->fields )
      {
         if( field.type == DECL_TYPE::STRUCT && withoutCLayout( field.typeName ) )
            return true;

         if( field.type != DECL_TYPE::STRUCT && !abiType( field.type ) )
            return true;
      }

      return false;
   }

   /* The parameter name of a function has the type of a declared STRUCT */
   bool knownStruct( const FUNCTION &function, const std::string &parameter ) const
   {
      const auto named = function.paramTypeNames.find( parameter );

      return named != function.paramTypeNames.end() && m_structs.count( named->second ) != 0;
   }

   /* PSZ is for DLL only; a STRUCT of a function or a method is a known STRUCT; OBJECT names a known class */
   bool functionTypes( const FUNCTION &function )
   {
      if( function.resultType == DECL_TYPE::PSZ )
         return fail( function.line, "PSZ can be the result of DLL FUNCTION; an xDev function should return STRING" );

      if( function.resultType == DECL_TYPE::STRUCT && !m_structs.count( function.resultTypeName ) )
         return fail( function.line, "unknown STRUCT of result: " + function.resultTypeName );

      if( function.resultType == DECL_TYPE::OBJECT && unknownClass( function.resultTypeName ) )
         return fail( function.line, "unknown OBJECT type of result: " + function.resultTypeName );

      for( const auto &parameter : function.paramTypes )
      {
         const auto named = function.paramTypeNames.find( parameter.first );

         if( parameter.second == DECL_TYPE::PSZ )
            return fail( function.line, "PSZ is a DLL ABI type; a parameter of an xDev function should be STRING" );

         if( parameter.second == DECL_TYPE::STRUCT && !knownStruct( function, parameter.first ) )
            return fail( function.line, "unknown STRUCT of parameter: " + parameter.first );

         if( parameter.second != DECL_TYPE::OBJECT || named == function.paramTypeNames.end() )
            continue;

         if( unknownClass( named->second ) )
            return fail( function.line, "unknown OBJECT type of parameter: " + parameter.first );
      }

      return true;
   }

   bool registerFunctions( const PROGRAM &program )
   {
      for( const FUNCTION &function : program.functions )
      {
         if( !functionTypes( function ) )
            return false;

         if( !m_functions.emplace( nameKey( function.name ), &function ).second )
            return fail( function.line, "duplicate function: " + function.name );

         if( !function.className.empty() && !function.methodName.empty() )
            m_methods[methodKey( function )] = &function;

         if( function.isProcedure && function.resultType && *function.resultType != DECL_TYPE::ANY )
            return fail( function.line, "PROCEDURE returns NIL; the AS result requires ANY" );
      }

      return true;
   }

   /* Module STATIC when names were not resolved; otherwise check() copies the resolved scope */
   bool registerStatics( const PROGRAM &program )
   {
      if( m_resolved )
         return true;

      for( const STMT &stmt : program.statements )
      {
         if( stmt.kind != STMT_KIND::STATIC )
            continue;

         for( const LOCAL_DECL &decl : stmt.locals )
         {
            const DECL_TYPE type = decl.declaredType.value_or( DECL_TYPE::ANY );

            if( !m_module.emplace( nameKey( decl.name ), type ).second )
               return fail( decl.line, "duplicate STATIC declaration: " + decl.name );

            if( isNamedType( type ) )
               m_moduleTypeNames[nameKey( decl.name )] = decl.declaredTypeName;
         }
      }

      return true;
   }

   /* Resolved names, then parameters and Self */
   void functionScope( const FUNCTION &function, TYPE_SCOPE &scope )
   {
      if( m_resolved )
      {
         for( const auto &entry : function.scope.symbols )
         {
            scope.types[entry.first] = entry.second.type;
            scope.names[entry.first] = entry.second.typeName;
         }
      }

      for( const std::string &param : function.params )
      {
         const std::string key = nameKey( param );
         const auto declared = function.paramTypes.find( key );
         const auto named = function.paramTypeNames.find( key );
         DECL_TYPE type = DECL_TYPE::ANY;

         if( declared != function.paramTypes.end() )
            type = declared->second;

         scope.types.emplace( key, type );

         if( named != function.paramTypeNames.end() )
            scope.names[key] = named->second;
      }

      if( !function.className.empty() && function.methodKind != "CLASSMETHOD" )
      {
         scope.types["SELF"] = DECL_TYPE::OBJECT;
         scope.names["SELF"] = function.className;
      }
   }

   /* DATA initializers of a class are typed like LOCAL initializers */
   bool dataInit( LOCAL_DECL &decl, const TYPE_SCOPE &scope )
   {
      const DECL_TYPE type = decl.declaredType.value_or( DECL_TYPE::ANY );

      if( !expression( *decl.init, scope ) )
         return false;

      return coerce( *decl.init, type, "initialization of field " + decl.name, false, decl.declaredTypeName );
   }

   bool checkFunction( FUNCTION &function )
   {
      const DECL_TYPE result = function.resultType.value_or( DECL_TYPE::ANY );
      const auto shared = m_classData.find( function.name );
      TYPE_SCOPE scope;

      functionScope( function, scope );

      if( !collect( function.body, scope ) )
         return false;

      if( !statements( function.body, scope, result, function.resultTypeName ) )
         return false;

      for( LOCAL_DECL &decl : function.dataInitializers )
      {
         if( decl.init && !dataInit( decl, scope ) )
            return false;
      }

      /* CLASSDATA initializer: the value of its first statement */
      if( shared == m_classData.end() || !function.body.front().expr )
         return true;

      const CLASS_MEMBER &member = *shared->second;
      EXPR &value = *function.body.front().expr;

      return coerce( value, member.type, "initialization of field " + member.name, false, member.typeName );
   }

public:
   TYPECHECKER( std::string &error, const LOCATION &location ) : m_error( error ), m_location( location )
   {
   }

   bool check( PROGRAM &program )
   {
      TYPE_SCOPE module;
      std::vector<std::string> errors;

      m_resolved = program.symbolsResolved;

      if( m_resolved )
      {
         for( const auto &entry : program.scope.symbols )
         {
            m_module[entry.first] = entry.second.type;
            m_moduleTypeNames[entry.first] = entry.second.typeName;
         }
      }

      if( !registerStructs( program ) || !registerClasses( program ) )
         return false;

      registerClassData( program );

      if( !registerCallbacks( program ) || !registerDllFunctions( program ) )
         return false;

      if( !registerFunctions( program ) || !registerStatics( program ) )
         return false;

      if( !collect( program.statements, module, true ) )
         return false;

      if( !statements( program.statements, module, DECL_TYPE::ANY ) )
         return false;

      /* The first error of every function is reported */
      for( FUNCTION &function : program.functions )
      {
         if( !checkFunction( function ) )
         {
            errors.push_back( m_error );
            m_error.clear();
         }
      }

      m_error = joinLines( errors );

      return errors.empty();
   }
};

bool checkTypes( PROGRAM &program, std::string &error, const LOCATION &location )
{
   TYPECHECKER checker( error, location );

   return checker.check( program );
}
