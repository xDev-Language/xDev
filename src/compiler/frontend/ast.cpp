/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: ast.cpp
 *
 */

#include "internal.h"

#include "ast.hpp"

#include <cstdio>
#include <cctype>

const char *declTypeName( DECL_TYPE type )
{
   switch( type )
   {
   case DECL_TYPE::ANY:         return "ANY";
   case DECL_TYPE::INT8:        return "INT8";
   case DECL_TYPE::INT16:       return "INT16";
   case DECL_TYPE::INT32:       return "INT32";
   case DECL_TYPE::INT64:       return "INT64";
   case DECL_TYPE::UINT8:       return "UINT8";
   case DECL_TYPE::UINT16:      return "UINT16";
   case DECL_TYPE::UINT32:      return "UINT32";
   case DECL_TYPE::UINT64:      return "UINT64";
   case DECL_TYPE::FLOAT32:     return "FLOAT32";
   case DECL_TYPE::FLOAT64:     return "FLOAT64";
   case DECL_TYPE::LOGIC:       return "LOGIC";
   case DECL_TYPE::STRING:      return "STRING";
   case DECL_TYPE::PSZ:         return "PSZ";
   case DECL_TYPE::PTR:         return "PTR";
   case DECL_TYPE::CALLBACK:    return "CALLBACK";
   case DECL_TYPE::STRUCT:      return "STRUCT";
   case DECL_TYPE::OBJECT:      return "OBJECT";
   case DECL_TYPE::NIL:         return "NIL";
   case DECL_TYPE::ARRAY:       return "ARRAY";
   case DECL_TYPE::CODEBLOCK:   return "CODEBLOCK";
   case DECL_TYPE::DATE:        return "DATE";
   case DECL_TYPE::HASH:        return "HASH";
   }
   return "ANY";
}

/* ---------------------------------------------------------------------------------------------
   Expressions
   --------------------------------------------------------------------------------------------- */

static void dumpExpr( const EXPR &expr )
{
   switch( expr.kind )
   {
   case EXPR_KIND::NIL:
      std::printf( "NIL" );
      break;

   case EXPR_KIND::NUMBER:
      if( expr.numberIsInteger )
         std::printf( "%lld", ( long long )expr.integer );
      else
         std::printf( "%g", expr.number );
      break;

   case EXPR_KIND::STRING:
      std::printf( "\"%s\"", expr.text.c_str() );
      break;

   case EXPR_KIND::LOGICAL:
      std::printf( "%s", IIF( expr.logical, ".T.", ".F." ) );
      break;

   case EXPR_KIND::NAME:
      std::printf( "%s", expr.text.c_str() );
      break;

   case EXPR_KIND::FUNCTION_ADDRESS:
      std::printf( "@%s()", expr.text.c_str() );
      break;

   case EXPR_KIND::CAST:
      std::printf( "CAST( " );
      dumpExpr( *expr.args[0] );
      std::printf( " AS %s )", declTypeName( expr.type ) );
      break;

   case EXPR_KIND::FIELD:
      if( expr.args[0]->kind == EXPR_KIND::NIL )
         std::printf( "FIELD" );
      else
         dumpExpr( *expr.args[0] );
      std::printf( "->%s", expr.text.c_str() );
      break;

   case EXPR_KIND::ALIAS:
   case EXPR_KIND::GROUP:
   {
      const size_t begin = expr.kind == EXPR_KIND::ALIAS ? 1 : 0;
      if( begin )
      {
         dumpExpr( *expr.args[0] );
         std::printf( "->" );
      }
      std::printf( "(" );
      for( size_t i = begin; i < expr.args.size(); ++i )
      {
         if( i != begin )
            std::printf( ", " );
         dumpExpr( *expr.args[i] );
      }
      std::printf( ")" );
      break;
   }

   case EXPR_KIND::CALL:
      std::printf( "%s(", expr.text.c_str() );

      for( size_t i = 0; i < expr.args.size(); ++i )
      {
         if( i )
            std::printf( ", " );

         dumpExpr( *expr.args[i] );
      }

      std::printf( ")" );
      break;

   case EXPR_KIND::SEND:
      dumpExpr( *expr.args[0] );
      std::printf( ":%s", expr.text.c_str() );

      if( expr.args.size() > 1 )
      {
         std::printf( "(" );

         for( size_t i = 1; i < expr.args.size(); ++i )
         {
            if( i > 1 )
               std::printf( ", " );

            dumpExpr( *expr.args[i] );
         }

         std::printf( ")" );
      }
      break;

   case EXPR_KIND::ARRAY:
      std::printf( "{ " );

      for( size_t i = 0; i < expr.args.size(); ++i )
      {
         if( i )
            std::printf( ", " );

         dumpExpr( *expr.args[i] );
      }

      std::printf( " }" );
      break;

   case EXPR_KIND::INDEX:
      dumpExpr( *expr.args[0] );
      std::printf( "[" );
      dumpExpr( *expr.args[1] );
      std::printf( "]" );
      break;

   case EXPR_KIND::UNARY:
      std::printf( "%s", expr.text.c_str() );
      dumpExpr( *expr.args[0] );
      break;

   case EXPR_KIND::BINARY:
      std::printf( "(" );
      dumpExpr( *expr.args[0] );
      std::printf( " %s ", expr.text.c_str() );
      dumpExpr( *expr.args[1] );
      std::printf( ")" );
      break;

   case EXPR_KIND::UPDATE:
      if( expr.updateMode == UPDATE_MODE::PREFIX )
         std::printf( "%s", IIF( expr.updateOp == UPDATE_OP::INC, "++", "--" ) );

      dumpExpr( *expr.args[0] );

      if( expr.updateMode == UPDATE_MODE::POSTFIX )
         std::printf( "%s", IIF( expr.updateOp == UPDATE_OP::INC, "++", "--" ) );
      break;

   case EXPR_KIND::BLOCK:
      std::printf( "{ |" );

      for( size_t i = 0; i < expr.blockParams.size(); ++i )
      {
         if( i )
            std::printf( ", " );

         std::printf( "%s", expr.blockParams[i].c_str() );
      }

      std::printf( "| " );

      for( size_t i = 0; i < expr.args.size(); ++i )
      {
         if( i )
            std::printf( ", " );

         dumpExpr( *expr.args[i] );
      }

      std::printf( " }" );
      break;

   case EXPR_KIND::IIF:
      std::printf( "IIF(" );

      for( size_t i = 0; i < expr.args.size(); ++i )
      {
         if( i )
            std::printf( ", " );

         dumpExpr( *expr.args[i] );
      }

      std::printf( ")" );
      break;

   case EXPR_KIND::ASSIGN:
      dumpExpr( *expr.args[0] );

      switch( expr.assignOp )
      {
      case ASSIGN_OP::SET:
         std::printf( " := " );
         break;

      case ASSIGN_OP::ADD:
         std::printf( " += " );
         break;

      case ASSIGN_OP::SUB:
         std::printf( " -= " );
         break;

      case ASSIGN_OP::MUL:
         std::printf( " *= " );
         break;

      case ASSIGN_OP::DIV:
         std::printf( " /= " );
         break;

      case ASSIGN_OP::MOD:
         std::printf( " %%= " );
         break;

      case ASSIGN_OP::POW:
         std::printf( " ^= " );
         break;
      }

      dumpExpr( *expr.args[1] );
      break;
   }
}

/* ---------------------------------------------------------------------------------------------
   Statements
   --------------------------------------------------------------------------------------------- */

static void dumpStatements( const std::vector<STMT> &statements, int indent )
{
   for( const STMT &stmt : statements )
   {
      std::printf( "%*s", indent, "" );

      if( stmt.kind == STMT_KIND::ASSIGN )
      {
         std::printf( "%s := ", stmt.name.c_str() );
         dumpExpr( *stmt.expr );
         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::INDEX_ASSIGN )
      {
         dumpExpr( *stmt.target );
         std::printf( " := " );
         dumpExpr( *stmt.expr );
         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::LOCAL || stmt.kind == STMT_KIND::STATIC )
      {
         if( stmt.kind == STMT_KIND::LOCAL )
            std::printf( "LOCAL " );
         else
            std::printf( "STATIC " );

         for( size_t i = 0; i < stmt.locals.size(); ++i )
         {
            if( i )
               std::printf( ", " );

            std::printf( "%s", stmt.locals[i].name.c_str() );
            if( stmt.locals[i].declaredType )
               std::printf( " AS %s", declTypeName( *stmt.locals[i].declaredType ) );

            if( stmt.locals[i].init )
            {
               std::printf( " := " );
               dumpExpr( *stmt.locals[i].init );
            }
         }

         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::FIELD )
      {
         std::printf( "FIELD " );
         for( size_t i = 0; i < stmt.locals.size(); ++i )
            std::printf( "%s%s", i ? ", " : "", stmt.locals[i].name.c_str() );
         if( !stmt.name.empty() )
            std::printf( " IN %s", stmt.name.c_str() );
         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::RETURN )
      {
         std::printf( "RETURN" );
         if( stmt.expr )
         {
            std::printf( " " );
            dumpExpr( *stmt.expr );
         }
         std::printf( "\n" );
         dumpStatements( stmt.body, indent + 2 );
      }
      else if( stmt.kind == STMT_KIND::CALL )
      {
         dumpExpr( *stmt.expr );
         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::BREAK )
      {
         std::printf( "BREAK" );
         if( stmt.expr )
         {
            std::printf( " " );
            dumpExpr( *stmt.expr );
         }
         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::SEQUENCE )
      {
         std::printf( "BEGIN SEQUENCE\n" );
         dumpStatements( stmt.body, indent + 2 );
         if( stmt.hasOtherwise )
         {
            std::printf( "%*sRECOVER", indent, "" );
            if( !stmt.name.empty() )
               std::printf( " USING %s", stmt.name.c_str() );
            std::printf( "\n" );
            dumpStatements( stmt.elseBody, indent + 2 );
         }
         std::printf( "%*sEND SEQUENCE\n", indent, "" );
      }
      else if( stmt.kind == STMT_KIND::IF )
      {
         std::printf( "IF " );
         dumpExpr( *stmt.expr );
         std::printf( "\n" );
         dumpStatements( stmt.body, indent + 2 );

         if( !stmt.elseBody.empty() )
         {
            std::printf( "%*sELSE\n", indent, "" );
            dumpStatements( stmt.elseBody, indent + 2 );
         }

         std::printf( "%*sENDIF\n", indent, "" );
      }
      else if( stmt.kind == STMT_KIND::DO_CASE || stmt.kind == STMT_KIND::SWITCH )
      {
         if( stmt.kind == STMT_KIND::SWITCH )
         {
            std::printf( "SWITCH " );
            dumpExpr( *stmt.expr );
            std::printf( "\n" );
         }
         else
            std::printf( "DO CASE\n" );

         for( const CASE_BRANCH &branch : stmt.cases )
         {
            std::printf( "%*sCASE ", indent + 2, "" );
            dumpExpr( *branch.condition );
            std::printf( "\n" );
            dumpStatements( branch.body, indent + 4 );
         }

         if( stmt.hasOtherwise )
         {
            std::printf( "%*sOTHERWISE\n", indent + 2, "" );
            dumpStatements( stmt.otherwiseBody, indent + 4 );
         }

         std::printf( "%*s", indent, "" );
         std::printf( "%s\n", IIF( stmt.kind == STMT_KIND::SWITCH, "ENDSWITCH", "ENDCASE" ) );
      }
      else if( stmt.kind == STMT_KIND::WHILE )
      {
         std::printf( "DO WHILE " );
         dumpExpr( *stmt.expr );
         std::printf( "\n" );
         dumpStatements( stmt.body, indent + 2 );
         std::printf( "%*sENDDO\n", indent, "" );
      }
      else if( stmt.kind == STMT_KIND::FOR )
      {
         std::printf( "FOR %s := ", stmt.name.c_str() );
         dumpExpr( *stmt.expr );
         std::printf( " TO " );
         dumpExpr( *stmt.forLimit );

         if( stmt.forStep )
         {
            std::printf( " STEP " );
            dumpExpr( *stmt.forStep );
         }

         std::printf( "\n" );
         dumpStatements( stmt.body, indent + 2 );
         std::printf( "%*sNEXT\n", indent, "" );
      }
      else if( stmt.kind == STMT_KIND::REQUEST )
      {
         std::printf( "REQUEST " );

         for( size_t i = 0; i < stmt.requests.size(); ++i )
         {
            if( i )
               std::printf( ", " );

            std::printf( "%s", stmt.requests[i].c_str() );
         }

         std::printf( "\n" );
      }
      else if( stmt.kind == STMT_KIND::EXIT )
         std::printf( "EXIT\n" );
      else if( stmt.kind == STMT_KIND::LOOP )
         std::printf( "LOOP\n" );
   }
}

/* ---------------------------------------------------------------------------------------------
   Parameters
   --------------------------------------------------------------------------------------------- */

// Parameter types are stored under the upper-case parameter name
static std::string paramKey( const std::string &name )
{
   std::string key = name;

   for( char &ch : key )
      ch = ( char )std::toupper( ( unsigned char )ch );

   return key;
}

/* ---------------------------------------------------------------------------------------------
   DLL functions
   --------------------------------------------------------------------------------------------- */

static void dumpDllFunction( const DLL_FUNCTION &function )
{
   const char *prefix = IIF( function.isStatic, "STATIC ", "" );
   const char *kind = IIF( function.isProcedure, "PROCEDURE", "FUNCTION" );

   std::printf( "  DLL %s%s %s( ", prefix, kind, function.name.c_str() );

   for( size_t i = 0; i < function.params.size(); ++i )
   {
      const DECL_TYPE type = function.paramTypes.at( paramKey( function.params[i] ) );

      if( i )
         std::printf( ", " );

      std::printf( "%s AS %s", function.params[i].c_str(), declTypeName( type ) );
   }

   std::printf( " )" );

   /* DLL PROCEDURE has no result type */
   if( function.resultType )
      std::printf( " AS %s", declTypeName( *function.resultType ) );

   std::printf( " FROM %s LIB \"%s\"\n", function.symbol.c_str(), function.library.c_str() );
}

/* ---------------------------------------------------------------------------------------------
   Classes
   --------------------------------------------------------------------------------------------- */

// Keyword shown for a member: ON ERROR and DELEGATE are stored under internal names
static const char *memberKeyword( const CLASS_MEMBER &member )
{
   if( member.kind == "ONERROR" )
      return "ON ERROR";

   if( member.kind == "DELEGATE" )
      return "MESSAGE";

   return member.kind.c_str();
}

// INIT value of DATA: kept in the data initializer function of the class
static void dumpDataInit( const PROGRAM &program, const CLASS_DECL &cls, const CLASS_MEMBER &member )
{
   for( const FUNCTION &function : program.functions )
   {
      if( !function.isDataInitializer || function.className != cls.name )
         continue;

      for( const LOCAL_DECL &data : function.dataInitializers )
      {
         if( data.name == member.name && data.init )
         {
            std::printf( " INIT " );
            dumpExpr( *data.init );
         }
      }
   }
}

// INIT value of CLASSDATA: the first statement of its own initializer function
static void dumpClassDataInit( const PROGRAM &program, const CLASS_DECL &cls, const CLASS_MEMBER &member )
{
   const std::string name = "__XDEV_" + cls.name + "_CLASSDATA_" + member.name;

   for( const FUNCTION &function : program.functions )
   {
      if( !function.isClassDataInitializer || function.name != name )
         continue;

      if( !function.body.empty() && function.body[0].expr )
      {
         std::printf( " INIT " );
         dumpExpr( *function.body[0].expr );
      }
   }
}

static void dumpClass( const PROGRAM &program, const CLASS_DECL &cls )
{
   std::printf( "  CREATE CLASS %s", cls.name.c_str() );

   for( size_t i = 0; i < cls.parents.size(); ++i )
      std::printf( "%s%s", IIF( i == 0, " FROM ", ", " ), cls.parents[i].c_str() );

   std::puts( "" );

   for( const CLASS_MEMBER &member : cls.members )
   {
      std::printf( "    %s %s scope=%u", memberKeyword( member ), member.name.c_str(), ( unsigned )member.scope );

      if( member.kind == "DELEGATE" )
         std::printf( " IS %s TO %s", member.delegateMessage.c_str(), member.delegateObject.c_str() );

      if( member.operatorId >= 0 )
         std::printf( " OPERATOR %s", member.operatorSymbol.c_str() );

      if( member.kind == "DATA" )
         dumpDataInit( program, cls, member );

      if( member.kind == "CLASSDATA" )
         dumpClassDataInit( program, cls, member );

      std::puts( "" );
   }

   std::puts( "  ENDCLASS" );
}

/* ---------------------------------------------------------------------------------------------
   Functions and methods
   --------------------------------------------------------------------------------------------- */

// Word before FUNCTION / PROCEDURE: INIT, EXIT or STATIC
static const char *functionPrefix( const FUNCTION &function )
{
   if( function.role == PROC_ROLE::INIT )
      return "INIT ";

   if( function.role == PROC_ROLE::EXIT )
      return "EXIT ";

   return IIF( function.isStatic, "STATIC ", "" );
}

static void dumpFunction( const FUNCTION &function )
{
   if( !function.className.empty() )
   {
      const char *keyword = IIF( function.methodKind == "ONERROR", "METHOD", function.methodKind.c_str() );

      std::printf( "  %s %s( ", keyword, function.methodName.c_str() );
   }
   else
   {
      const char *kind = IIF( function.isProcedure, "PROCEDURE", "FUNCTION" );

      std::printf( "  %s%s %s( ", functionPrefix( function ), kind, function.name.c_str() );
   }

   for( size_t i = 0; i < function.params.size(); ++i )
   {
      const auto type = function.paramTypes.find( paramKey( function.params[i] ) );

      if( i )
         std::printf( ", " );

      std::printf( "%s", function.params[i].c_str() );

      if( type != function.paramTypes.end() )
         std::printf( " AS %s", declTypeName( type->second ) );
   }

   std::printf( " )" );

   if( function.resultType )
      std::printf( " AS %s", declTypeName( *function.resultType ) );

   if( !function.className.empty() )
      std::printf( " CLASS %s", function.className.c_str() );

   std::puts( "" );
   dumpStatements( function.body, 4 );
}

/* ---------------------------------------------------------------------------------------------
   AST dump
   --------------------------------------------------------------------------------------------- */

void astDump( const PROGRAM &program )
{
   std::puts( "Program" );
   dumpStatements( program.statements, 2 );

   for( const DLL_FUNCTION &function : program.dllFunctions )
      dumpDllFunction( function );

   for( const CLASS_DECL &cls : program.classes )
      dumpClass( program, cls );

   // Factories and DATA / CLASSDATA initializers are generated code: not shown
   for( const FUNCTION &function : program.functions )
   {
      if( function.factoryClass.empty() && !function.isDataInitializer && !function.isClassDataInitializer )
         dumpFunction( function );
   }
}
