/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: constant.cpp
 *
 */

#include "constant.hpp"
#include "operators.h"
#include "statements.h"

#include <algorithm>
#include <cmath>
#include <memory>

using OPERATOR_FUNC = int ( * )( CALL_CTX *, ITEM *, const ITEM *, const ITEM * );

struct CONST_OPERATOR
{
   const char *text;
   OPERATOR_FUNC function;
};

/* foldConstant(): the job run under gcCatch() */
struct FOLD_JOB
{
   const EXPR *expr;
   ITEM *result;
   bool valid;
};

/* Constants are evaluated with the same C operators as the target runtime */
static const CONST_OPERATOR constantOperators[] = {
   { "+",  ItemAdd        },
   { "-",  ItemSub        },
   { "*",  ItemMul        },
   { "/",  ItemDiv        },
   { "%",  ItemMod        },
   { "^",  ItemPow        },
   { "$",  ItemContains   },
   { "=",  ItemEqS        },
   { "==", ItemEq         },
   { "!=", ItemNe         },
   { "<",  ItemLt         },
   { "<=", ItemLe         },
   { ">",  ItemGt         },
   { ">=", ItemGe         }
};

static bool staticConstant( const EXPR &expr, ITEM *result );

/* ---------------------------------------------------------------------------------------------
   Literals
   --------------------------------------------------------------------------------------------- */

static bool constantArray( const EXPR &expr, ITEM *result )
{
   if( !ArrayNew( result, expr.args.size() ) )
      return false;

   for( size_t i = 0; i < expr.args.size(); ++i )
   {
      if( !staticConstant( *expr.args[i], ArrayGetItemPtr( result, i + 1 ) ) )
         return false;
   }

   return true;
}

/* The same hashNew() / hashAdd() as Hash() at runtime: the last duplicate key wins */
static bool constantHash( const EXPR &expr, ITEM *result )
{
   if( !hashNew( result ) )
      return false;

   for( size_t i = 0; i < expr.args.size(); i += 2 )
   {
      OWNED_ITEM key;
      OWNED_ITEM value;

      if( !staticConstant( *expr.args[i], &key.value ) || !staticConstant( *expr.args[i + 1], &value.value ) )
         return false;

      if( !hashAdd( result, &key.value, &value.value ) )
         return false;
   }

   return true;
}

static bool constantNumber( const EXPR &expr, ITEM *result )
{
   if( !std::isfinite( expr.number ) )
      return false;

   if( expr.numberIsInteger )
   {
      result->type = IT_INTEGER;
      result->u.integer = expr.integer;
   }
   else
   {
      result->type = IT_DOUBLE;
      result->u.dbl = expr.number;
   }

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Operators
   --------------------------------------------------------------------------------------------- */

static OPERATOR_FUNC binaryOperator( const std::string &text )
{
   for( const CONST_OPERATOR &op : constantOperators )
   {
      if( text == op.text )
         return op.function;
   }

   return nullptr;
}

/* Signed overflow is rejected instead of invoking C undefined behaviour */
static bool integerOverflow( const std::string &op, int64_t left, int64_t right )
{
   int64_t ignored;

   if( op == "+" )
      return __builtin_add_overflow( left, right, &ignored );

   if( op == "-" )
      return __builtin_sub_overflow( left, right, &ignored );

   if( op == "*" )
      return __builtin_mul_overflow( left, right, &ignored );

   return op == "%" && left == INT64_MIN && right == -1;
}

static bool constantUnary( const EXPR &expr, const ITEM *value, ITEM *result )
{
   CALL_CTX ctx = {};

   if( expr.text == "+" )
   {
      ItemCopy( result, value );
      return true;
   }

   if( expr.text == "-" )
   {
      if( value->type == IT_INTEGER && value->u.integer == INT64_MIN )
         return false;

      return ItemNeg( &ctx, result, value ) != 0;
   }

   return expr.text == ".NOT." && ItemNot( &ctx, result, value );
}

/* .AND. and .OR. skip the right operand when the left one decides, as at runtime */
static bool constantLogical( const EXPR &expr, const ITEM *left, ITEM *result )
{
   OWNED_ITEM right;

   if( left->type != IT_LOGICAL )
      return false;

   if( ( expr.text == ".AND." && !left->u.logical ) || ( expr.text == ".OR." && left->u.logical ) )
   {
      ItemCopy( result, left );
      return true;
   }

   if( !staticConstant( *expr.args[1], &right.value ) || right.value.type != IT_LOGICAL )
      return false;

   ItemCopy( result, &right.value );

   return true;
}

static bool constantBinary( const EXPR &expr, const ITEM *left, ITEM *result )
{
   CALL_CTX ctx = {};
   OWNED_ITEM right;
   OPERATOR_FUNC op;

   if( !staticConstant( *expr.args[1], &right.value ) )
      return false;

   if( left->type == IT_INTEGER && right.value.type == IT_INTEGER )
   {
      if( integerOverflow( expr.text, left->u.integer, right.value.u.integer ) )
         return false;
   }

   op = binaryOperator( expr.text );
   if( !op || !op( &ctx, result, left, &right.value ) )
      return false;

   return result->type != IT_DOUBLE || std::isfinite( result->u.dbl );
}

/* ---------------------------------------------------------------------------------------------
   Constant expression
   --------------------------------------------------------------------------------------------- */

/* Compile-time evaluation, never a call to user PRG code */
static bool staticConstant( const EXPR &expr, ITEM *result )
{
   OWNED_ITEM left;

   if( expr.kind == EXPR_KIND::ARRAY )
      return constantArray( expr, result );

   if( expr.kind == EXPR_KIND::CALL && expr.hashLiteral )
      return constantHash( expr, result );

   if( expr.kind == EXPR_KIND::NIL )
      return true;

   if( expr.kind == EXPR_KIND::LOGICAL )
   {
      result->type = IT_LOGICAL;
      result->u.logical = expr.logical;
      return true;
   }

   if( expr.kind == EXPR_KIND::STRING )
   {
      ItemPutCL( result, expr.text.c_str(), expr.text.size() );
      return true;
   }

   if( expr.kind == EXPR_KIND::NUMBER )
      return constantNumber( expr, result );

   if( expr.kind != EXPR_KIND::UNARY && expr.kind != EXPR_KIND::BINARY )
      return false;

   if( !staticConstant( *expr.args[0], &left.value ) )
      return false;

   if( expr.kind == EXPR_KIND::UNARY )
      return constantUnary( expr, &left.value, result );

   if( expr.text == ".AND." || expr.text == ".OR." )
      return constantLogical( expr, &left.value, result );

   return constantBinary( expr, &left.value, result );
}

static ERROR_ACTION propagateError( const ERROR_INFO *, ITEM * )
{
   return ERROR_PROPAGATE;
}

static void foldJob( void *cargo )
{
   FOLD_JOB *job = static_cast<FOLD_JOB *>( cargo );

   job->valid = staticConstant( *job->expr, job->result );
}

/* A runtime error during folding means: not a constant */
bool foldConstant( const EXPR &expr, ITEM *result )
{
   FOLD_JOB job = { &expr, result, false };
   ERROR_HANDLER saved = errorSetHandler( propagateError );
   bool valid;

   gcCatch( foldJob, &job );

   valid = job.valid && !errorCaught();
   errorClear();
   errorSetHandler( saved );

   return valid;
}

/* ---------------------------------------------------------------------------------------------
   STATIC validation
   --------------------------------------------------------------------------------------------- */

static bool constantError( std::string &error, const LOCATION &location, int line, const std::string &text )
{
   if( location )
      error = location( line ) + ": error: " + text;
   else
      error = "<input>:" + std::to_string( line ) + ": error: " + text;

   return false;
}

/* Literals, operators and CAST only; native is set when a native type takes part */
static bool nativeConstant( const EXPR &expr, bool &native )
{
   switch( expr.kind )
   {
   case EXPR_KIND::NIL:
   case EXPR_KIND::NUMBER:
   case EXPR_KIND::STRING:
   case EXPR_KIND::LOGICAL:
   case EXPR_KIND::ARRAY:
   case EXPR_KIND::UNARY:
   case EXPR_KIND::BINARY:
   case EXPR_KIND::CAST:   break;
   default:                return false;
   }

   native |= expr.nativeType || expr.kind == EXPR_KIND::CAST;

   for( const EXPR_PTR &arg : expr.args )
   {
      if( !nativeConstant( *arg, native ) )
         return false;
   }

   return true;
}

/* Every dimension is a constant; after a zero dimension the length is not checked */
static bool validateDimensions( const LOCAL_DECL &decl, std::string &error, const LOCATION &location )
{
   bool active = true;

   for( const EXPR_PTR &dim : decl.dimensions )
   {
      OWNED_ITEM value;
      int64_t length;

      if( !foldConstant( *dim, &value.value ) )
         return constantError( error, location, dim->line, "wymiar STATIC musi byc poprawna stala: " + decl.name );

      if( !active )
         continue;

      if( !ArrayDimensionLength( &value.value, &length ) )
         return constantError( error, location, dim->line, "nieprawidlowy wymiar STATIC: " + decl.name );

      active = length != 0;
   }

   return true;
}

/* A native STATIC is initialized by the backend; any other initializer must fold */
static bool validateInit( const BINDING &symbol, std::string &error, const LOCATION &location )
{
   const LOCAL_DECL &decl = *symbol.declaration;
   const bool nativeStorage = symbol.type >= DECL_TYPE::INT8 && symbol.type <= DECL_TYPE::STRUCT;
   bool native = false;
   OWNED_ITEM value;

   if( !decl.init || nativeStorage )
      return true;

   if( nativeConstant( *decl.init, native ) && native )
      return true;

   if( !foldConstant( *decl.init, &value.value ) )
      return constantError( error, location, decl.line, "nieprawidlowy staly inicjalizator STATIC: " + decl.name );

   return true;
}

static bool validateScope( const SCOPE &scope, std::string &error, const LOCATION &location )
{
   for( const auto &entry : scope.symbols )
   {
      const BINDING &symbol = entry.second;

      if( symbol.kind != BINDING_KIND::STATIC || !symbol.declaration )
         continue;

      if( !validateDimensions( *symbol.declaration, error, location ) )
         return false;

      if( !validateInit( symbol, error, location ) )
         return false;
   }

   return true;
}

bool validateConstants( const PROGRAM &program, std::string &error, const LOCATION &location )
{
   if( !validateScope( program.scope, error, location ) )
      return false;

   for( const FUNCTION &function : program.functions )
   {
      if( !validateScope( function.scope, error, location ) )
         return false;
   }

   return true;
}
