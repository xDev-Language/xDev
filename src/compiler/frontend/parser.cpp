/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: parser.cpp
 *
 */

#include "internal.h"
#include "classes.h"

#include "parser.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <unordered_set>

struct TYPE_NAME
{
   const char *name;
   DECL_TYPE type;
};

/* Simple types after AS; INT and FLOAT are INT64 and FLOAT64 */
static const TYPE_NAME simpleTypes[] = {
   { "ANY",     DECL_TYPE::ANY       },
   { "INT8",    DECL_TYPE::INT8      },
   { "INT16",   DECL_TYPE::INT16     },
   { "INT32",   DECL_TYPE::INT32     },
   { "INT64",   DECL_TYPE::INT64     },
   { "UINT8",   DECL_TYPE::UINT8     },
   { "UINT16",  DECL_TYPE::UINT16    },
   { "UINT32",  DECL_TYPE::UINT32    },
   { "UINT64",  DECL_TYPE::UINT64    },
   { "FLOAT32", DECL_TYPE::FLOAT32   },
   { "FLOAT64", DECL_TYPE::FLOAT64   },
   { "LOGIC",   DECL_TYPE::LOGIC     },
   { "STRING",  DECL_TYPE::STRING    },
   { "PSZ",     DECL_TYPE::PSZ       },
   { "PTR",     DECL_TYPE::PTR       },
   { "INT",     DECL_TYPE::INT64     },
   { "FLOAT",   DECL_TYPE::FLOAT64   },
   { nullptr,   DECL_TYPE::ANY       }
};

/* xDev value types written as names after AS */
static const TYPE_NAME valueTypes[] = {
   { "ARRAY",     DECL_TYPE::ARRAY       },
   { "CODEBLOCK", DECL_TYPE::CODEBLOCK   },
   { "OBJECT",    DECL_TYPE::OBJECT      },
   { "DATE",      DECL_TYPE::DATE        },
   { "HASH",      DECL_TYPE::HASH        },
   { nullptr,     DECL_TYPE::ANY         }
};

static std::string upperName( const char *text )
{
   std::string out( text );

   for( char &c : out )
      c = ( char )std::toupper( ( unsigned char )c );

   return out;
}

static bool findType( const TYPE_NAME *table, const std::string &name, DECL_TYPE &type )
{
   for( ; table->name != nullptr; ++table )
   {
      if( name == table->name )
      {
         type = table->type;
         return true;
      }
   }

   return false;
}

/* Binding strength of a binary operator; 0 is not a binary operator */
static int tokenPrecedence( TOKTYPE type )
{
   switch( type )
   {
   case TOK_OR:       return 1;
   case TOK_AND:      return 2;
   case TOK_EQ:
   case TOK_EXACT_EQ:
   case TOK_NE:
   case TOK_LT:
   case TOK_LE:
   case TOK_GT:
   case TOK_GE:
   case TOK_CONTAINS: return 3;
   case TOK_PLUS:
   case TOK_MINUS:    return 4;
   case TOK_MUL:
   case TOK_DIV:
   case TOK_MOD:      return 5;
   case TOK_POWER:    return 6;
   default:           return 0;
   }
}

static bool isRightAssociative( TOKTYPE type )
{
   return type == TOK_POWER;
}

/* Operator text stored in the AST */
static const char *operatorName( TOKTYPE type )
{
   switch( type )
   {
   case TOK_PLUS:         return "+";
   case TOK_MINUS:        return "-";
   case TOK_MUL:          return "*";
   case TOK_DIV:          return "/";
   case TOK_MOD:          return "%";
   case TOK_POWER:        return "^";
   case TOK_EQ:           return "=";
   case TOK_EXACT_EQ:     return "==";
   case TOK_NE:           return "!=";
   case TOK_LT:           return "<";
   case TOK_LE:           return "<=";
   case TOK_GT:           return ">";
   case TOK_GE:           return ">=";
   case TOK_CONTAINS:     return "$";
   case TOK_AND:          return ".AND.";
   case TOK_OR:           return ".OR.";
   case TOK_NOT:          return ".NOT.";
   case TOK_INC:          return "++";
   case TOK_DEC:          return "--";
   case TOK_ADD_ASSIGN:   return "+=";
   case TOK_SUB_ASSIGN:   return "-=";
   case TOK_MUL_ASSIGN:   return "*=";
   case TOK_DIV_ASSIGN:   return "/=";
   case TOK_MOD_ASSIGN:   return "%=";
   case TOK_POWER_ASSIGN: return "^=";
   case TOK_ALIAS:        return "->";
   case TOK_SEND:         return ":";
   default:               return nullptr;
   }
}

static EXPR_PTR makeExpr( EXPR_KIND kind )
{
   EXPR_PTR expr = std::make_unique<EXPR>();

   expr->kind = kind;

   return expr;
}

/* obj:name without parentheses: a property that can be assigned */
static bool isProperty( const EXPR *expr )
{
   return expr->kind == EXPR_KIND::SEND && !expr->sendHasParentheses && expr->args.size() == 1;
}

/* A variable, a field, an element or a property */
static bool isLvalue( const EXPR *expr )
{
   if( !expr )
      return false;

   if( expr->kind == EXPR_KIND::NAME || expr->kind == EXPR_KIND::FIELD || expr->kind == EXPR_KIND::INDEX )
      return true;

   return isProperty( expr );
}

struct ASSIGN_TOKEN
{
   TOKTYPE token;
   ASSIGN_OP op;
};

static const ASSIGN_TOKEN assignTokens[] = {
   { TOK_ASSIGN,       ASSIGN_OP::SET },
   { TOK_ADD_ASSIGN,   ASSIGN_OP::ADD },
   { TOK_SUB_ASSIGN,   ASSIGN_OP::SUB },
   { TOK_MUL_ASSIGN,   ASSIGN_OP::MUL },
   { TOK_DIV_ASSIGN,   ASSIGN_OP::DIV },
   { TOK_MOD_ASSIGN,   ASSIGN_OP::MOD },
   { TOK_POWER_ASSIGN, ASSIGN_OP::POW }
};

/* ---------------------------------------------------------------------------------------------
   Parser state
   --------------------------------------------------------------------------------------------- */

PARSER::PARSER( const TOKLIST &tokens ) : m_tokens( tokens )
{
}

bool PARSER::is( TOKTYPE type ) const
{
   return m_pos < m_tokens.count && m_tokens.items[m_pos].type == type;
}

/* Type of the token offset places ahead; TOK_EOF past the end */
TOKTYPE PARSER::peek( int offset ) const
{
   if( m_pos + offset >= m_tokens.count )
      return TOK_EOF;

   return m_tokens.items[m_pos + offset].type;
}

/* Text of the token offset places ahead; the caller knows that it exists */
const char *PARSER::value( int offset ) const
{
   return m_tokens.items[m_pos + offset].value;
}

/* A token that may serve as a member name; callers allow it only after : / :: and in METHOD / DATA */
bool PARSER::isMemberName() const
{
   if( m_pos >= m_tokens.count )
      return false;

   const TOKTYPE type = m_tokens.items[m_pos].type;

   return type == TOK_IDENT || lexIsKeyword( type );
}

bool PARSER::match( TOKTYPE type )
{
   if( !is( type ) )
      return false;

   ++m_pos;

   return true;
}

bool PARSER::at( const char *value ) const
{
   return m_pos < m_tokens.count && upperName( m_tokens.items[m_pos].value ) == value;
}

bool PARSER::atBinaryOperatorToken() const
{
   return m_pos < m_tokens.count && tokenPrecedence( m_tokens.items[m_pos].type ) != 0;
}

/* The first error of a statement is kept at the current token; recover() lets the next statement report again */
void PARSER::fail( const char *message )
{
   int line = 0;
   int column = 0;

   if( !m_error.empty() )
      return;

   if( m_pos < m_tokens.count )
   {
      line = m_tokens.items[m_pos].line;
      column = m_tokens.items[m_pos].column;
   }

   m_error = message;
   m_diagnostics.push_back( { line, column, message } );
}

const std::vector<DIAGNOSTIC> &PARSER::diagnostics() const
{
   return m_diagnostics;
}

/* FUNCTION, PROCEDURE, STATIC/INIT/EXIT FUNCTION or PROCEDURE and CREATE CLASS start a new routine */
bool PARSER::atRoutineStart() const
{
   std::string next;

   if( at( "FUNCTION" ) || at( "PROCEDURE" ) )
      return true;

   if( peek( 1 ) != TOK_EOF )
      next = upperName( value( 1 ) );

   if( at( "CREATE" ) )
      return next == "CLASS";

   return ( at( "STATIC" ) || at( "INIT" ) || at( "EXIT" ) ) && ( next == "FUNCTION" || next == "PROCEDURE" );
}

/* After an error the parser goes on at the next line, but not past the start of a routine; start is the token
   where the failed part began, so the parser always moves on. false at the end or after too many errors */
bool PARSER::recover( int start )
{
   const size_t limit = 20;

   m_error.clear();

   if( m_pos == start && !is( TOK_EOF ) )
      ++m_pos;

   if( !atRoutineStart() )
   {
      while( !is( TOK_EOF ) && !is( TOK_EOL ) )
         ++m_pos;
   }

   skipLines();

   return m_diagnostics.size() < limit && !is( TOK_EOF );
}

void PARSER::addClassType( const std::string &name )
{
   m_classTypes.insert( upperName( name.c_str() ) );
}

void PARSER::skipLines()
{
   while( is( TOK_EOL ) )
      ++m_pos;
}

bool PARSER::expect( const char *value )
{
   if( !at( value ) )
   {
      fail( ( std::string( "expected " ) + value ).c_str() );
      return false;
   }

   ++m_pos;

   return true;
}

/* STRUCT, class and CALLBACK names declared in this file */
bool PARSER::namedType( const std::string &name, DECL_TYPE &type ) const
{
   if( m_structTypes.count( name ) )
      type = DECL_TYPE::STRUCT;
   else if( m_classTypes.count( name ) )
      type = DECL_TYPE::OBJECT;
   else if( m_callbackTypes.count( name ) )
      type = DECL_TYPE::CALLBACK;
   else
      return false;

   return true;
}

/* The type after AS; m_pos is at AS */
bool PARSER::parseType( DECL_TYPE &type, std::string *typeName )
{
   std::string name;

   ++m_pos;

   if( typeName )
      typeName->clear();

   if( m_pos < m_tokens.count )
      name = upperName( m_tokens.items[m_pos].value );

   if( is( TOK_IDENT ) && namedType( name, type ) )
   {
      if( typeName )
         *typeName = name;

      return acceptType();
   }

   if( is( TOK_IDENT ) && findType( valueTypes, name, type ) )
      return acceptType();

   if( !is( TOK_TYPE ) )
   {
      fail( "expected a simple type after AS" );
      return false;
   }

   if( !findType( simpleTypes, name, type ) )
   {
      fail( "unsupported type after AS" );
      return false;
   }

   return acceptType();
}

bool PARSER::acceptType()
{
   ++m_pos;
   m_hasTypeAnnotations = true;

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Expressions
   --------------------------------------------------------------------------------------------- */

EXPR_PTR PARSER::makeUpdate( UPDATE_OP op, UPDATE_MODE mode, EXPR_PTR target )
{
   EXPR_PTR expr;

   if( !isLvalue( target.get() ) )
   {
      if( op == UPDATE_OP::INC )
         fail( "operator ++ requires an lvalue" );
      else
         fail( "operator -- requires an lvalue" );

      return nullptr;
   }

   expr = makeExpr( EXPR_KIND::UPDATE );
   expr->line = target->line;
   expr->updateOp = op;
   expr->updateMode = mode;
   expr->args.push_back( std::move( target ) );

   return expr;
}

EXPR_PTR PARSER::makeAssignment( ASSIGN_OP op, EXPR_PTR target, EXPR_PTR value )
{
   EXPR_PTR expr;

   /* obj:name := value is the message obj:_name( value ) */
   if( target && isProperty( target.get() ) && op == ASSIGN_OP::SET )
   {
      target->text.insert( target->text.begin(), '_' );
      target->args.push_back( std::move( value ) );
      target->argByReference.push_back( false );
      return target;
   }

   if( !isLvalue( target.get() ) )
   {
      if( op == ASSIGN_OP::SET )
         fail( "invalid left side of assignment" );
      else
         fail( "compound assignment requires a variable or a property" );

      return nullptr;
   }

   expr = makeExpr( EXPR_KIND::ASSIGN );
   expr->line = target->line;
   expr->assignOp = op;
   expr->args.push_back( std::move( target ) );
   expr->args.push_back( std::move( value ) );

   return expr;
}

/* A hash literal is the call Hash( xKey, xValue, ... ) */
static EXPR_PTR hashCall( int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::CALL );

   expr->line = line;
   expr->text = "Hash";
   expr->hashLiteral = true;

   return expr;
}

/* 0x...: an integer up to the INT64 maximum, a larger value is a double */
static void hexLiteral( EXPR &expr, const char *digits )
{
   unsigned long long hex;

   errno = 0;
   hex = std::strtoull( digits, nullptr, 16 );
   expr.number = static_cast<double>( hex );
   expr.numberIsInteger = errno != ERANGE && hex <= 0x7FFFFFFFFFFFFFFFULL;

   if( expr.numberIsInteger )
      expr.integer = static_cast<int64_t>( hex );
}

/* ITEM tells INTEGER from DOUBLE: 7.0 stays DOUBLE although its value is integral */
static void decimalNumber( EXPR &expr, const char *literal )
{
   expr.number = std::strtod( literal, nullptr );
   expr.numberIsInteger = std::strpbrk( literal, ".eE" ) == nullptr;

   if( !expr.numberIsInteger )
      return;

   errno = 0;
   expr.integer = std::strtoll( literal, nullptr, 10 );

   if( errno == ERANGE )
      expr.numberIsInteger = false;
}

/* @Name() */
EXPR_PTR PARSER::parseFunctionAddress()
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::FUNCTION_ADDRESS );

   expr->text = value( 1 );
   m_pos += 4;

   return expr;
}

EXPR_PTR PARSER::parseNumber()
{
   const char *literal = value();
   EXPR_PTR expr = makeExpr( EXPR_KIND::NUMBER );

   ++m_pos;
   expr->text = literal;

   if( literal[0] == '0' && ( literal[1] == 'x' || literal[1] == 'X' ) )
      hexLiteral( *expr, literal + 2 );
   else
      decimalNumber( *expr, literal );

   expr->type = IIF( expr->numberIsInteger, DECL_TYPE::INT64, DECL_TYPE::FLOAT64 );

   return expr;
}

/* ( expr ) or ( a, b, c ): a group has the value of its last expression */
EXPR_PTR PARSER::parseGroup( int line )
{
   EXPR_PTR expr = parseExpression();

   if( expr && match( TOK_COMMA ) )
   {
      EXPR_PTR group = makeExpr( EXPR_KIND::GROUP );

      group->line = line;
      group->args.push_back( std::move( expr ) );

      do
      {
         EXPR_PTR item = parseExpression();

         if( !item )
            return nullptr;

         group->args.push_back( std::move( item ) );
      } while( match( TOK_COMMA ) );

      expr = std::move( group );
   }

   if( !expr )
      return nullptr;

   if( !match( TOK_RPAREN ) )
   {
      fail( "expected )" );
      return nullptr;
   }

   expr->parenthesized = true;

   return expr;
}

/* { key => value, ... }: key is the first key, already read */
EXPR_PTR PARSER::parseHash( EXPR_PTR key, int line )
{
   EXPR_PTR expr = hashCall( line );

   while( true )
   {
      EXPR_PTR item = parseExpression();

      if( !item )
         return nullptr;

      expr->args.push_back( std::move( key ) );
      expr->args.push_back( std::move( item ) );
      expr->argByReference.push_back( false );
      expr->argByReference.push_back( false );

      if( !match( TOK_COMMA ) )
         break;

      key = parseExpression();
      if( !key )
         return nullptr;

      if( !match( TOK_ARROW ) )
      {
         fail( "expected =>" );
         return nullptr;
      }
   }

   if( !match( TOK_RBRACE ) )
   {
      fail( "expected }" );
      return nullptr;
   }

   return expr;
}

/* { a, , c }: an empty element is NIL; first is the element already read, if any */
EXPR_PTR PARSER::parseArray( EXPR_PTR first )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::ARRAY );

   if( first || !is( TOK_RBRACE ) )
   {
      while( true )
      {
         EXPR_PTR element;

         if( first )
            element = std::move( first );
         else if( is( TOK_COMMA ) || is( TOK_RBRACE ) )
            element = makeExpr( EXPR_KIND::NIL );
         else
         {
            element = parseExpression();
            if( !element )
               return nullptr;
         }

         expr->args.push_back( std::move( element ) );

         if( !match( TOK_COMMA ) )
            break;
      }
   }

   if( !match( TOK_RBRACE ) )
   {
      fail( "expected }" );
      return nullptr;
   }

   return expr;
}

/* After {: a code block, a hash, an empty hash { => } or an array */
EXPR_PTR PARSER::parseBrace( int line )
{
   EXPR_PTR first;

   if( is( TOK_PIPE ) )
   {
      EXPR_PTR block = parseCodeBlock();

      if( block )
         block->line = line;

      return block;
   }

   if( is( TOK_ARROW ) && peek( 1 ) == TOK_RBRACE )
   {
      m_pos += 2;
      return hashCall( line );
   }

   if( !is( TOK_RBRACE ) && !is( TOK_COMMA ) )
   {
      first = parseExpression();
      if( !first )
         return nullptr;

      if( match( TOK_ARROW ) )
         return parseHash( std::move( first ), line );
   }

   return parseArray( std::move( first ) );
}

/* IIF( condition, a, b ) and IF( condition, a, b ) */
EXPR_PTR PARSER::parseIif()
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::IIF );

   m_pos += 2;

   for( int i = 0; i < 3; ++i )
   {
      EXPR_PTR arg;

      if( i > 0 && !match( TOK_COMMA ) )
      {
         fail( "IIF requires three arguments" );
         return nullptr;
      }

      arg = parseExpression();
      if( !arg )
         return nullptr;

      expr->args.push_back( std::move( arg ) );
   }

   if( !match( TOK_RPAREN ) )
   {
      fail( "IIF requires three arguments" );
      return nullptr;
   }

   return expr;
}

/* A name, or the value of an ENUM constant */
EXPR_PTR PARSER::parseName()
{
   const std::string text = value();
   const std::string key = upperName( text.c_str() );
   const auto entry = m_enums.find( key );
   EXPR_PTR expr = makeExpr( EXPR_KIND::NAME );

   ++m_pos;
   expr->text = text;

   if( entry == m_enums.end() )
   {
      m_names.insert( key );
      return expr;
   }

   expr->kind = EXPR_KIND::NUMBER;
   expr->type = DECL_TYPE::INT64;
   expr->integer = entry->second;
   expr->number = static_cast<double>( entry->second );
   expr->numberIsInteger = true;
   expr->text.clear();

   return expr;
}

EXPR_PTR PARSER::parsePrimary()
{
   const int sourceLine = IIF( m_pos < m_tokens.count, m_tokens.items[m_pos].line, 0 );
   EXPR_PTR expr;

   if( atFunctionAddress() )
      expr = parseFunctionAddress();
   else if( is( TOK_SEND ) && peek( 1 ) == TOK_SEND )
   {
      /* ::name is Self:name; the second : stays for parsePostfix() */
      ++m_pos;
      expr = makeExpr( EXPR_KIND::NAME );
      expr->text = "SELF";
   }
   else if( match( TOK_NIL ) )
      expr = makeExpr( EXPR_KIND::NIL );
   else if( is( TOK_NUM ) )
      expr = parseNumber();
   else if( is( TOK_STR ) )
   {
      expr = makeExpr( EXPR_KIND::STRING );
      expr->type = DECL_TYPE::STRING;
      expr->text = value();
      ++m_pos;
   }
   else if( is( TOK_TRUE ) || is( TOK_FALSE ) )
   {
      expr = makeExpr( EXPR_KIND::LOGICAL );
      expr->type = DECL_TYPE::LOGIC;
      expr->logical = is( TOK_TRUE );
      ++m_pos;
   }
   else if( match( TOK_LPAREN ) )
      expr = parseGroup( sourceLine );
   else if( match( TOK_LBRACE ) )
      expr = parseBrace( sourceLine );
   else if( is( TOK_IDENT ) && at( "IIF" ) && peek( 1 ) == TOK_LPAREN )
      expr = parseIif();
   else if( is( TOK_IDENT ) || ( is( TOK_FIELD ) && peek( 1 ) == TOK_ALIAS ) )
      expr = parseName();
   else
   {
      fail( "expected an expression" );
      return nullptr;
   }

   if( expr && expr->line == 0 )
      expr->line = sourceLine;

   return expr;
}

/* a, b in {| a, b | ... }: unique names */
bool PARSER::parseBlockParams( EXPR &block )
{
   while( true )
   {
      std::string name;

      if( !is( TOK_IDENT ) )
      {
         fail( "expected a code block parameter name" );
         return false;
      }

      name = value();
      ++m_pos;

      if( !bindName( name ) )
         return false;

      for( const std::string &existing : block.blockParams )
      {
         if( upperName( existing.c_str() ) == upperName( name.c_str() ) )
         {
            fail( "duplicate code block parameter name" );
            return false;
         }
      }

      block.blockParams.push_back( name );

      if( !match( TOK_COMMA ) )
         return true;
   }
}

/* expr, expr, ... */
bool PARSER::parseExpressionList( std::vector<EXPR_PTR> &list )
{
   while( true )
   {
      EXPR_PTR expr = parseExpression();

      if( !expr )
         return false;

      list.push_back( std::move( expr ) );

      if( !match( TOK_COMMA ) )
         return true;
   }
}

/* {| a, b | expr, expr }: the last expression gives the value */
EXPR_PTR PARSER::parseCodeBlock()
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::BLOCK );

   if( !match( TOK_PIPE ) )
   {
      fail( "expected \"|\" after \"{\" of a code block" );
      return nullptr;
   }

   if( !is( TOK_PIPE ) && !parseBlockParams( *expr ) )
      return nullptr;

   if( !match( TOK_PIPE ) )
   {
      fail( "expected \"|\" after code block parameters" );
      return nullptr;
   }

   if( !is( TOK_RBRACE ) && !parseExpressionList( expr->args ) )
      return nullptr;

   if( !match( TOK_RBRACE ) )
   {
      fail( "expected }" );
      return nullptr;
   }

   return expr;
}

bool PARSER::atFunctionAddress() const
{
   return is( TOK_REFERENCE ) && peek( 1 ) == TOK_IDENT && peek( 2 ) == TOK_LPAREN && peek( 3 ) == TOK_RPAREN;
}

bool PARSER::atDot() const
{
   return is( TOK_OP ) && std::strcmp( value(), "." ) == 0;
}

bool PARSER::atPostfix() const
{
   return is( TOK_LPAREN ) || is( TOK_LBRACKET ) || is( TOK_SEND ) || is( TOK_ALIAS ) || atDot();
}

/* st.field */
EXPR_PTR PARSER::parseDotField( EXPR_PTR expr )
{
   EXPR_PTR member;

   ++m_pos;

   if( !is( TOK_IDENT ) )
   {
      fail( "expected a STRUCT field name after ." );
      return nullptr;
   }

   member = makeExpr( EXPR_KIND::SEND );
   member->line = expr->line;
   member->text = value();
   member->dotMemberAccess = true;
   member->args.push_back( std::move( expr ) );
   ++m_pos;

   return member;
}

/* alias->field and alias->( expr, ... ); FIELD-> is the current work area */
EXPR_PTR PARSER::parseAliased( EXPR_PTR expr )
{
   EXPR_PTR qualified = makeExpr( EXPR_KIND::FIELD );

   /* A plain name before -> is the alias text */
   if( expr->kind == EXPR_KIND::NAME && !expr->parenthesized )
   {
      const std::string name = upperName( expr->text.c_str() );

      if( name == "FIELD" || name == "_FIELD" )
      {
         expr->kind = EXPR_KIND::NIL;
         expr->text.clear();
      }
      else
         expr->kind = EXPR_KIND::STRING;
   }

   qualified->line = expr->line;
   qualified->args.push_back( std::move( expr ) );

   if( match( TOK_LPAREN ) )
   {
      qualified->kind = EXPR_KIND::ALIAS;

      if( !parseExpressionList( qualified->args ) )
         return nullptr;

      if( !match( TOK_RPAREN ) )
      {
         fail( "expected )" );
         return nullptr;
      }

      return qualified;
   }

   if( !is( TOK_IDENT ) )
   {
      fail( "expected a field or (expression) after ->" );
      return nullptr;
   }

   qualified->text = value();
   ++m_pos;

   return qualified;
}

/* @name: the variable is passed by reference */
EXPR_PTR PARSER::parseReference()
{
   EXPR_PTR arg;

   if( !is( TOK_IDENT ) )
   {
      fail( "expected a variable name after @" );
      return nullptr;
   }

   arg = makeExpr( EXPR_KIND::NAME );
   arg->line = m_tokens.items[m_pos].line;
   arg->text = value();
   ++m_pos;

   if( !bindName( arg->text ) )
      return nullptr;

   return arg;
}

/* CAST( value AS type ): one value, not STRUCT or OBJECT; m_pos is at AS */
bool PARSER::parseCast( EXPR &call, bool byReference )
{
   if( call.args.size() != 1 || byReference )
   {
      fail( "CAST requires one expression before AS" );
      return false;
   }

   if( !parseType( call.type ) )
      return false;

   if( call.type == DECL_TYPE::STRUCT || call.type == DECL_TYPE::OBJECT )
   {
      fail( "CAST to STRUCT and OBJECT is not supported" );
      return false;
   }

   call.kind = EXPR_KIND::CAST;
   call.text.clear();
   call.argByReference.clear();

   return true;
}

/* Arguments of a call: @name passes a variable, @Name() is a function address, an empty argument is NIL */
bool PARSER::parseArguments( EXPR &call )
{
   while( true )
   {
      const bool address = atFunctionAddress();
      const bool byReference = !address && match( TOK_REFERENCE );
      EXPR_PTR arg;

      if( address )
         arg = parsePrimary();
      else if( byReference )
         arg = parseReference();
      else if( is( TOK_COMMA ) || is( TOK_RPAREN ) )
      {
         arg = makeExpr( EXPR_KIND::NIL );
         arg->line = call.line;
      }
      else
         arg = parseExpression();

      if( !arg )
         return false;

      call.args.push_back( std::move( arg ) );
      call.argByReference.push_back( byReference );

      if( upperName( call.text.c_str() ) == "CAST" && is( TOK_AS ) )
         return parseCast( call, byReference );

      if( !match( TOK_COMMA ) )
         return true;
   }
}

/* name( args ) */
EXPR_PTR PARSER::parseCall( EXPR_PTR expr )
{
   EXPR_PTR call;

   if( expr->kind != EXPR_KIND::NAME )
   {
      fail( "a call requires a function name" );
      return nullptr;
   }

   call = makeExpr( EXPR_KIND::CALL );
   call->line = expr->line;
   call->text = expr->text;

   if( !is( TOK_RPAREN ) && !parseArguments( *call ) )
      return nullptr;

   if( !match( TOK_RPAREN ) )
   {
      fail( "expected )" );
      return nullptr;
   }

   return call;
}

/* a[ i ] and a[ i, j ], which is a[ i ][ j ] */
EXPR_PTR PARSER::parseIndex( EXPR_PTR expr )
{
   do
   {
      EXPR_PTR index = parseExpression();
      EXPR_PTR indexed;

      if( !index )
         return nullptr;

      indexed = makeExpr( EXPR_KIND::INDEX );
      indexed->line = expr->line;
      indexed->args.push_back( std::move( expr ) );
      indexed->args.push_back( std::move( index ) );
      expr = std::move( indexed );
   } while( match( TOK_COMMA ) );

   if( !match( TOK_RBRACKET ) )
   {
      fail( "expected ]" );
      return nullptr;
   }

   return expr;
}

/* var:enumIndex is a property; var:enumIndex( n ) with one argument changes the FOR EACH */
EXPR_PTR PARSER::parseEnumMessage( const EXPR &receiver, EXPR_PTR property )
{
   const char *message = value();
   EXPR_PTR argument;

   ++m_pos;

   if( !match( TOK_LPAREN ) || match( TOK_RPAREN ) )
      return property;

   argument = parseExpression();
   if( !argument )
      return nullptr;

   if( !match( TOK_RPAREN ) )
   {
      fail( "enum* message accepts one argument" );
      return nullptr;
   }

   return enumMessage( receiver, message, std::move( argument ) );
}

/* Arguments of a message: @name passes a variable */
bool PARSER::parseMessageArguments( EXPR &send )
{
   while( true )
   {
      const bool byReference = match( TOK_REFERENCE );
      EXPR_PTR arg;

      if( byReference )
         arg = parseReference();
      else
         arg = parseExpression();

      if( !arg )
         return false;

      send.args.push_back( std::move( arg ) );
      send.argByReference.push_back( byReference );

      if( !match( TOK_COMMA ) )
         return true;
   }
}

/* obj:message and obj:message( args ); m_pos is at : */
EXPR_PTR PARSER::parseSend( EXPR_PTR expr )
{
   EXPR_PTR send;
   EXPR_PTR property;

   ++m_pos;

   if( !isMemberName() )
   {
      fail( "expected a message name after :" );
      return nullptr;
   }

   property = enumMessage( *expr, value() );
   if( property )
      return parseEnumMessage( *expr, std::move( property ) );

   send = makeExpr( EXPR_KIND::SEND );
   send->line = expr->line;
   send->text = value();
   send->sendToSuper = expr->kind == EXPR_KIND::NAME && upperName( expr->text.c_str() ) == "SUPER";
   send->args.push_back( std::move( expr ) );
   ++m_pos;

   if( !match( TOK_LPAREN ) )
      return send;

   send->sendHasParentheses = true;

   if( !is( TOK_RPAREN ) && !parseMessageArguments( *send ) )
      return nullptr;

   if( !match( TOK_RPAREN ) )
   {
      fail( "expected )" );
      return nullptr;
   }

   return send;
}

/* Calls, indexes, messages, aliases and STRUCT fields after a primary expression, then x++ / x-- */
EXPR_PTR PARSER::parsePostfix()
{
   EXPR_PTR expr = parsePrimary();

   while( expr && atPostfix() )
   {
      if( atDot() )
         expr = parseDotField( std::move( expr ) );
      else if( match( TOK_ALIAS ) )
         expr = parseAliased( std::move( expr ) );
      else if( match( TOK_LPAREN ) )
         expr = parseCall( std::move( expr ) );
      else if( match( TOK_LBRACKET ) )
         expr = parseIndex( std::move( expr ) );
      else
         expr = parseSend( std::move( expr ) );
   }

   if( !expr )
      return nullptr;

   if( match( TOK_INC ) )
      return makeUpdate( UPDATE_OP::INC, UPDATE_MODE::POSTFIX, std::move( expr ) );

   if( match( TOK_DEC ) )
      return makeUpdate( UPDATE_OP::DEC, UPDATE_MODE::POSTFIX, std::move( expr ) );

   return expr;
}

EXPR_PTR PARSER::parseUnary()
{
   if( match( TOK_INC ) )
      return makeUpdate( UPDATE_OP::INC, UPDATE_MODE::PREFIX, parseUnary() );

   if( match( TOK_DEC ) )
      return makeUpdate( UPDATE_OP::DEC, UPDATE_MODE::PREFIX, parseUnary() );

   if( is( TOK_PLUS ) || is( TOK_MINUS ) || is( TOK_NOT ) )
   {
      EXPR_PTR expr = makeExpr( EXPR_KIND::UNARY );

      expr->line = m_tokens.items[m_pos].line;
      expr->text = operatorName( peek( 0 ) );
      ++m_pos;
      expr->args.push_back( parseUnary() );

      if( !expr->args[0] )
         return nullptr;

      return expr;
   }

   return parsePostfix();
}

/* .NOT. binds looser than comparisons and tighter than .AND.: !a == b is !( a == b ) */
EXPR_PTR PARSER::parseBinary( int minPrecedence )
{
   EXPR_PTR left;

   if( is( TOK_NOT ) && minPrecedence <= tokenPrecedence( TOK_EQ ) )
   {
      left = makeExpr( EXPR_KIND::UNARY );
      left->line = m_tokens.items[m_pos].line;
      left->text = operatorName( TOK_NOT );
      ++m_pos;
      left->args.push_back( parseBinary( tokenPrecedence( TOK_EQ ) ) );

      if( !left->args[0] )
         return nullptr;
   }
   else
      left = parseUnary();

   while( left && atBinaryOperatorToken() )
   {
      const TOKTYPE type = peek( 0 );
      const int precedence = tokenPrecedence( type );
      const int next = precedence + IIF( isRightAssociative( type ), 0, 1 );
      EXPR_PTR right;
      EXPR_PTR result;

      if( precedence < minPrecedence )
         break;

      ++m_pos;
      right = parseBinary( next );
      if( !right )
         return nullptr;

      result = makeExpr( EXPR_KIND::BINARY );
      result->line = left->line;
      result->text = operatorName( type );
      result->args.push_back( std::move( left ) );
      result->args.push_back( std::move( right ) );
      left = std::move( result );
   }

   return left;
}

bool PARSER::matchAssignOperator( ASSIGN_OP &op )
{
   for( const ASSIGN_TOKEN &entry : assignTokens )
   {
      if( match( entry.token ) )
      {
         op = entry.op;
         return true;
      }
   }

   return false;
}

/* Assignments are right-associative: a := b := c */
EXPR_PTR PARSER::parseAssignment()
{
   EXPR_PTR expr = parseBinary( 1 );
   ASSIGN_OP op = ASSIGN_OP::SET;
   EXPR_PTR right;

   if( !expr )
      return nullptr;

   if( !matchAssignOperator( op ) )
      return expr;

   right = parseAssignment();

   if( !right )
      return nullptr;

   return makeAssignment( op, std::move( expr ), std::move( right ) );
}

EXPR_PTR PARSER::parseExpression()
{
   return parseAssignment();
}

/* ---------------------------------------------------------------------------------------------
   Statements
   --------------------------------------------------------------------------------------------- */

static bool isIntegerLiteral( const EXPR &expr )
{
   return expr.kind == EXPR_KIND::NUMBER && expr.numberIsInteger;
}

/* -5 and +5 in a CASE label become the literal itself; false on overflow */
static bool foldSign( EXPR &label )
{
   if( label.kind != EXPR_KIND::UNARY || ( label.text != "-" && label.text != "+" ) )
      return true;

   if( !isIntegerLiteral( *label.args[0] ) )
      return true;

   if( label.text == "+" )
   {
      label.integer = label.args[0]->integer;
      label.number = label.args[0]->number;
   }
   else
   {
      if( __builtin_sub_overflow( int64_t( 0 ), label.args[0]->integer, &label.integer ) )
         return false;

      label.number = -label.args[0]->number;
   }

   label.numberIsInteger = true;
   label.kind = EXPR_KIND::NUMBER;
   label.args.clear();

   return true;
}

/* The largest integer a double holds exactly */
static const double exactLimit = 9007199254740991.0;

static bool sameLabel( const EXPR &label, const EXPR &previous )
{
   if( label.kind != previous.kind )
      return false;

   if( label.kind == EXPR_KIND::STRING )
      return label.text == previous.text;

   return label.number == previous.number;
}

bool PARSER::atAny( const std::vector<std::string> &words ) const
{
   for( const std::string &word : words )
   {
      if( at( word.c_str() ) )
         return true;
   }

   return false;
}

/* The statement ends here: end of line or end of file */
bool PARSER::expectLineEnd( const char *message )
{
   if( is( TOK_EOL ) || is( TOK_EOF ) )
      return true;

   fail( message );

   return false;
}

/* Statements up to one of the stop words, which is not consumed */
bool PARSER::parseBlock( std::vector<STMT> &out, const std::vector<std::string> &stopWords )
{
   skipLines();

   /* A routine that starts here means a missing end word; the caller reports it */
   while( !is( TOK_EOF ) && !atAny( stopWords ) && !atRoutineStart() )
   {
      const int start = m_pos;
      STMT statement;

      if( !parseStatement( statement ) )
      {
         if( !recover( start ) )
            return false;

         continue;
      }

      out.push_back( std::move( statement ) );

      if( !is( TOK_EOL ) && !is( TOK_EOF ) && !atAny( stopWords ) )
      {
         fail( "expected end of line" );
         if( !recover( start ) )
            return false;

         continue;
      }

      skipLines();
   }

   return true;
}

/* IF and ELSEIF have the same syntax; ELSEIF becomes one nested IF in elseBody, so the backend needs no ELSEIF */
bool PARSER::parseIf( STMT &statement )
{
   bool isElseIf;
   const char *lineEnd;

   if( !is( TOK_IF ) && !is( TOK_ELSEIF ) )
   {
      fail( "expected IF or ELSEIF" );
      return false;
   }

   isElseIf = is( TOK_ELSEIF );
   lineEnd = IIF( isElseIf, "expected end of line after ELSEIF condition", "expected end of line after IF condition" );

   ++m_pos;
   statement.kind = STMT_KIND::IF;
   statement.expr = parseExpression();

   if( !statement.expr || !expectLineEnd( lineEnd ) )
      return false;

   if( !parseBlock( statement.body, { "ELSEIF", "ELSE", "ENDIF" } ) )
      return false;

   if( is( TOK_ELSEIF ) )
   {
      STMT nestedIf;

      nestedIf.line = m_tokens.items[m_pos].line;

      if( !parseIf( nestedIf ) )
         return false;

      statement.elseBody.push_back( std::move( nestedIf ) );
      return true;
   }

   if( match( TOK_ELSE ) )
   {
      if( !expectLineEnd( "expected end of line after ELSE" ) )
         return false;

      if( !parseBlock( statement.elseBody, { "ENDIF" } ) )
         return false;
   }

   return expect( "ENDIF" );
}

/* DO WHILE condition ... ENDDO; WHILE condition ... ENDDO is the same */
bool PARSER::parseWhile( STMT &statement )
{
   bool ok;

   match( TOK_DO );

   if( !expect( "WHILE" ) )
      return false;

   statement.kind = STMT_KIND::WHILE;
   statement.expr = parseExpression();

   if( !statement.expr || !expectLineEnd( "expected end of line after WHILE condition" ) )
      return false;

   ++m_loopDepth;
   ok = parseBlock( statement.body, { "ENDDO" } );
   --m_loopDepth;

   return ok && expect( "ENDDO" );
}

/* OTHERWISE is the last branch of DO CASE and SWITCH */
bool PARSER::parseOtherwise( STMT &statement, const std::vector<std::string> &stopWords )
{
   statement.hasOtherwise = true;

   if( !expectLineEnd( "expected end of line after OTHERWISE" ) )
      return false;

   if( !parseBlock( statement.otherwiseBody, stopWords ) )
      return false;

   if( is( TOK_CASE ) || is( TOK_OTHERWISE ) )
   {
      fail( "CASE and OTHERWISE cannot appear after OTHERWISE" );
      return false;
   }

   return true;
}

bool PARSER::parseDoCase( STMT &statement )
{
   const std::vector<std::string> stopWords = { "CASE", "OTHERWISE", "ENDCASE" };

   ++m_pos;

   if( !match( TOK_CASE ) )
   {
      fail( "expected CASE after DO" );
      return false;
   }

   statement.kind = STMT_KIND::DO_CASE;

   if( !expectLineEnd( "expected end of line after DO CASE" ) )
      return false;

   skipLines();

   while( match( TOK_CASE ) )
   {
      CASE_BRANCH branch;

      branch.condition = parseExpression();

      if( !branch.condition || !expectLineEnd( "expected end of line after CASE" ) )
         return false;

      if( !parseBlock( branch.body, stopWords ) )
         return false;

      statement.cases.push_back( std::move( branch ) );
   }

   if( match( TOK_OTHERWISE ) && !parseOtherwise( statement, stopWords ) )
      return false;

   if( !match( TOK_ENDCASE ) )
   {
      fail( "missing ENDCASE for DO CASE" );
      return false;
   }

   return true;
}

/* A SWITCH label: NIL, a STRING or an integer literal with an optional sign; no label twice */
bool PARSER::switchLabel( const STMT &statement, EXPR &label )
{
   if( !foldSign( label ) )
   {
      fail( "integer overflow in CASE label" );
      return false;
   }

   if( label.kind != EXPR_KIND::NIL && label.kind != EXPR_KIND::STRING && !isIntegerLiteral( label ) )
   {
      fail( "CASE in SWITCH requires a NIL, INTEGER or STRING literal" );
      return false;
   }

   /* Retain the Stage I label range; widening SWITCH is a separate change */
   if( label.kind == EXPR_KIND::NUMBER && ( label.number < -exactLimit || label.number > exactLimit ) )
   {
      fail( "CASE literal is outside the exact INTEGER range of the xDev AST" );
      return false;
   }

   for( const CASE_BRANCH &previous : statement.cases )
   {
      if( sameLabel( label, *previous.condition ) )
      {
         fail( "duplicate CASE literal in SWITCH" );
         return false;
      }
   }

   return true;
}

bool PARSER::parseSwitchBody( STMT &statement )
{
   const std::vector<std::string> stopWords = { "CASE", "OTHERWISE", "ENDSWITCH" };

   while( match( TOK_CASE ) )
   {
      CASE_BRANCH branch;

      branch.condition = parseExpression();

      if( !branch.condition || !switchLabel( statement, *branch.condition ) )
         return false;

      if( !expectLineEnd( "expected end of line after CASE" ) )
         return false;

      if( !parseBlock( branch.body, stopWords ) )
         return false;

      statement.cases.push_back( std::move( branch ) );
   }

   if( match( TOK_OTHERWISE ) && !parseOtherwise( statement, stopWords ) )
      return false;

   if( !match( TOK_ENDSWITCH ) )
   {
      fail( "missing ENDSWITCH for SWITCH" );
      return false;
   }

   return true;
}

bool PARSER::parseSwitch( STMT &statement )
{
   bool ok;

   ++m_pos;
   statement.kind = STMT_KIND::SWITCH;
   statement.expr = parseExpression();

   if( !statement.expr || !expectLineEnd( "expected end of line after SWITCH" ) )
      return false;

   skipLines();

   ++m_switchDepth;
   ok = parseSwitchBody( statement );
   --m_switchDepth;

   return ok;
}

/* ---------------------------------------------------------------------------------------------
   FOR EACH
   --------------------------------------------------------------------------------------------- */

static EXPR_PTR nameExpr( const std::string &text, int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::NAME );

   expr->line = line;
   expr->text = text;

   return expr;
}

static EXPR_PTR integerExpr( int64_t value, int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::NUMBER );

   expr->line = line;
   expr->integer = value;
   expr->number = ( double )value;
   expr->numberIsInteger = true;

   return expr;
}

static EXPR_PTR logicalExpr( bool value, int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::LOGICAL );

   expr->line = line;
   expr->logical = value;

   return expr;
}

static EXPR_PTR groupExpr( int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::GROUP );

   expr->line = line;

   return expr;
}

static EXPR_PTR binaryExpr( const char *op, EXPR_PTR left, EXPR_PTR right, int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::BINARY );

   expr->line = line;
   expr->text = op;
   expr->args.push_back( std::move( left ) );
   expr->args.push_back( std::move( right ) );

   return expr;
}

/* A call of a C function of the runtime, by its exact name */
static EXPR_PTR internalCallExpr( const char *function, int line )
{
   EXPR_PTR expr = makeExpr( EXPR_KIND::CALL );

   expr->line = line;
   expr->text = function;
   expr->internalCall = true;

   return expr;
}

static void addArg( EXPR &target, EXPR_PTR value, bool byReference = false )
{
   target.args.push_back( std::move( value ) );
   target.argByReference.push_back( byReference );
}

static STMT makeStatement( STMT_KIND kind, int line )
{
   STMT result;

   result.kind = kind;
   result.line = line;

   return result;
}

static STMT exprStatement( EXPR_PTR expr, int line )
{
   STMT result = makeStatement( STMT_KIND::CALL, line );

   result.expr = std::move( expr );

   return result;
}

static STMT whenStatement( EXPR_PTR condition, std::vector<STMT> body, int line )
{
   STMT result = makeStatement( STMT_KIND::IF, line );

   result.expr = std::move( condition );
   result.body = std::move( body );

   return result;
}

/* var:enumValue( x ): eachSwap( @var, x ) */
static EXPR_PTR enumSetValue( const EXPR &receiver, EXPR_PTR argument )
{
   EXPR_PTR expr = internalCallExpr( "eachSwap", receiver.line );

   addArg( *expr, nameExpr( receiver.text, receiver.line ), true );
   addArg( *expr, std::move( argument ) );

   return expr;
}

/* A hidden local of the loop: __XEACHn_suffix */
std::string PARSER::eachHidden( const EACH &each, const std::string &suffix )
{
   const std::string name = each.tag + suffix;

   m_enumLocals.push_back( name );
   m_names.insert( upperName( name.c_str() ) );

   return name;
}

/* The expression after IN; IN @var gives the base back to var after the loop */
bool PARSER::parseEachSource( EACH_PAIR &pair, int line )
{
   if( !match( TOK_REFERENCE ) )
   {
      pair.expr = parseExpression();
      return pair.expr != nullptr;
   }

   if( !is( TOK_IDENT ) )
   {
      fail( "expected a variable name after @" );
      return false;
   }

   pair.byReference = true;
   pair.expr = nameExpr( value(), line );
   ++m_pos;

   return bindName( pair.expr->text );
}

/* a, b IN x, @y [DESCEND]; m_pos is after EACH */
bool PARSER::parseEachHead( EACH &each )
{
   do
   {
      EACH_PAIR pair;

      if( !is( TOK_IDENT ) )
      {
         fail( "expected a variable after FOR EACH" );
         return false;
      }

      pair.var = value();
      ++m_pos;

      if( !bindName( pair.var ) )
         return false;

      each.pairs.push_back( std::move( pair ) );
   } while( match( TOK_COMMA ) );

   if( !match( TOK_IN ) )
   {
      fail( "expected IN after FOR EACH variables" );
      return false;
   }

   for( size_t i = 0; i < each.pairs.size(); ++i )
   {
      if( i > 0 && !match( TOK_COMMA ) )
      {
         fail( "FOR EACH requires as many expressions after IN as there are variables" );
         return false;
      }

      if( !parseEachSource( each.pairs[i], each.line ) )
         return false;
   }

   if( is( TOK_IDENT ) && at( "DESCEND" ) )
   {
      ++m_pos;
      each.descend = true;
   }

   return expectLineEnd( "expected end of line after FOR EACH" );
}

/* The hidden locals: TURN, COUNT, LIVE, BROKEN and ERROR of the loop, BASE, POS, SAVED and LINKED of every pair */
void PARSER::eachNames( EACH &each )
{
   each.turn = eachHidden( each, "TURN" );
   each.count = eachHidden( each, "COUNT" );
   each.live = eachHidden( each, "LIVE" );
   each.broken = eachHidden( each, "BROKEN" );
   each.error = eachHidden( each, "ERROR" );

   for( size_t i = 0; i < each.pairs.size(); ++i )
   {
      EACH_PAIR &pair = each.pairs[i];
      const std::string suffix = std::to_string( i + 1 );

      pair.hidden.name = upperName( pair.var.c_str() );
      pair.hidden.base = eachHidden( each, "BASE" + suffix );
      pair.hidden.pos = eachHidden( each, "POS" + suffix );
      pair.hidden.turn = each.turn;
      pair.hidden.count = each.count;
      pair.hidden.descend = each.descend;
      eachHidden( each, "SAVED" + suffix );

      if( pair.byReference )
      {
         pair.hidden.target = pair.expr->text;
         pair.hidden.linked = eachHidden( each, "LINKED" + suffix );
      }
   }
}

/* target := value as a statement */
STMT PARSER::eachAssign( const std::string &target, EXPR_PTR value, int line )
{
   EXPR_PTR assignment = makeAssignment( ASSIGN_OP::SET, nameExpr( target, line ), std::move( value ) );

   return exprStatement( std::move( assignment ), line );
}

/* eachPut( @base, pos, var ) for every pair: the variable stands for its element */
std::vector<STMT> PARSER::eachPutBack( const EACH &each ) const
{
   std::vector<STMT> body;

   for( const EACH_PAIR &pair : each.pairs )
   {
      EXPR_PTR put = internalCallExpr( "eachPut", each.line );

      addArg( *put, nameExpr( pair.hidden.base, each.line ), true );
      addArg( *put, nameExpr( pair.hidden.pos, each.line ) );
      addArg( *put, nameExpr( pair.var, each.line ) );
      body.push_back( exprStatement( std::move( put ), each.line ) );
   }

   return body;
}

/* base := expr; saved := var; linked := .T. for IN @var; count := eachCount( bases ); turn := 0; live := .F.;
   broken := .F. */
void PARSER::eachPrologue( EACH &each, STMT &statement )
{
   const int line = each.line;
   EXPR_PTR counted = internalCallExpr( "eachCount", line );

   for( size_t i = 0; i < each.pairs.size(); ++i )
   {
      EACH_PAIR &pair = each.pairs[i];
      const std::string saved = each.tag + "SAVED" + std::to_string( i + 1 );
      EXPR_PTR source;

      /* IN @var reads the variable; its name stays in pair.expr for the epilogue */
      if( pair.byReference )
         source = nameExpr( pair.expr->text, line );
      else
         source = std::move( pair.expr );

      statement.body.push_back( eachAssign( pair.hidden.base, std::move( source ), line ) );
      statement.body.push_back( eachAssign( saved, nameExpr( pair.var, line ), line ) );

      if( pair.byReference )
         statement.body.push_back( eachAssign( pair.hidden.linked, logicalExpr( true, line ), line ) );

      addArg( *counted, nameExpr( pair.hidden.base, line ) );
   }

   statement.body.push_back( eachAssign( each.count, std::move( counted ), line ) );
   statement.body.push_back( eachAssign( each.turn, integerExpr( 0, line ), line ) );
   statement.body.push_back( eachAssign( each.live, logicalExpr( false, line ), line ) );
   statement.body.push_back( eachAssign( each.broken, logicalExpr( false, line ), line ) );
}

/* DO WHILE .T. ... ENDDO around the body; see the comment above parseForEach() */
STMT PARSER::eachLoop( EACH &each, std::vector<STMT> &body )
{
   const int line = each.line;
   STMT loop = makeStatement( STMT_KIND::WHILE, line );
   EXPR_PTR next = binaryExpr( "+", nameExpr( each.turn, line ), integerExpr( 1, line ), line );
   EXPR_PTR finished = binaryExpr( ">", nameExpr( each.turn, line ), nameExpr( each.count, line ), line );
   std::vector<STMT> leave;

   leave.push_back( makeStatement( STMT_KIND::EXIT, line ) );

   loop.expr = logicalExpr( true, line );
   loop.body.push_back( whenStatement( nameExpr( each.live, line ), eachPutBack( each ), line ) );
   loop.body.push_back( eachAssign( each.live, logicalExpr( false, line ), line ) );
   loop.body.push_back( eachAssign( each.turn, std::move( next ), line ) );
   loop.body.push_back( whenStatement( std::move( finished ), std::move( leave ), line ) );

   for( const EACH_PAIR &pair : each.pairs )
   {
      EXPR_PTR pos = internalCallExpr( "eachPos", line );
      EXPR_PTR get = internalCallExpr( "eachGet", line );

      addArg( *pos, nameExpr( pair.hidden.base, line ) );
      addArg( *pos, nameExpr( each.turn, line ) );
      addArg( *pos, logicalExpr( each.descend, line ) );
      loop.body.push_back( eachAssign( pair.hidden.pos, std::move( pos ), line ) );

      addArg( *get, nameExpr( pair.hidden.base, line ) );
      addArg( *get, nameExpr( pair.hidden.pos, line ) );
      loop.body.push_back( eachAssign( pair.var, std::move( get ), line ) );
   }

   loop.body.push_back( eachAssign( each.live, logicalExpr( true, line ), line ) );

   for( STMT &inner : body )
      loop.body.push_back( std::move( inner ) );

   return loop;
}

/* BEGIN SEQUENCE around the loop: a BREAK waits until the loop is ended as after NEXT */
STMT PARSER::eachSequence( const EACH &each, STMT loop )
{
   STMT sequence = makeStatement( STMT_KIND::SEQUENCE, each.line );

   sequence.name = each.error;
   sequence.hasOtherwise = true;
   sequence.body.push_back( std::move( loop ) );
   sequence.elseBody.push_back( eachAssign( each.broken, logicalExpr( true, each.line ), each.line ) );

   return sequence;
}

/* IF broken; BREAK error; ENDIF: the BREAK goes on after the end of the loop */
STMT PARSER::eachBreak( const EACH &each )
{
   std::vector<STMT> body;

   body.push_back( makeStatement( STMT_KIND::BREAK, each.line ) );
   body.back().expr = nameExpr( each.error, each.line );

   return whenStatement( nameExpr( each.broken, each.line ), std::move( body ), each.line );
}

/* After the loop: the last element is put back, IN @var gets the base, the variables get their saved values */
void PARSER::eachEpilogue( const EACH &each, STMT &statement )
{
   const int line = each.line;

   statement.body.push_back( whenStatement( nameExpr( each.live, line ), eachPutBack( each ), line ) );

   for( size_t i = 0; i < each.pairs.size(); ++i )
   {
      const EACH_PAIR &pair = each.pairs[i];
      const std::string saved = each.tag + "SAVED" + std::to_string( i + 1 );

      if( pair.byReference )
      {
         std::vector<STMT> back;

         back.push_back( eachAssign( pair.expr->text, nameExpr( pair.hidden.base, line ), line ) );
         statement.body.push_back( whenStatement( nameExpr( pair.hidden.linked, line ), std::move( back ), line ) );
      }

      statement.body.push_back( eachAssign( pair.var, nameExpr( saved, line ), line ) );
   }
}

/*
 * FOR EACH <var1> [, <varN>] IN [@]<expr1> [, [@]<exprN>] [DESCEND] ... NEXT
 *
 * The loop is written with the statements already known, around hidden locals added at the head of the function:
 *
 *    base := expr; saved := var; count := eachCount( base, ... ); turn := 0; live := .F.; broken := .F.
 *    BEGIN SEQUENCE
 *       DO WHILE .T.
 *          IF live; eachPut( @base, pos, var ); ENDIF         // the variable stands for its element
 *          live := .F.
 *          turn := turn + 1
 *          IF turn > count; EXIT; ENDIF
 *          pos := eachPos( base, turn, lDescend ); var := eachGet( base, pos )
 *          live := .T.
 *          <body>                                             // LOOP goes to the top, EXIT below
 *       ENDDO
 *    RECOVER USING error
 *       broken := .T.
 *    ENDSEQUENCE
 *    IF live; eachPut( @base, pos, var ); ENDIF
 *    expr := base (only IN @expr); var := saved
 *    IF broken; BREAK error; ENDIF
 *
 * RETURN in <body> has its own copy of the two lines after ENDSEQUENCE, see parseReturn()
 */
bool PARSER::parseForEach( STMT &statement )
{
   EACH each;
   std::vector<STMT> body;
   bool ok;

   each.line = m_tokens.items[m_pos].line;
   each.tag = "__XEACH" + std::to_string( ++m_enumCount ) + "_";
   m_pos += 2;

   if( !parseEachHead( each ) )
      return false;

   eachNames( each );

   /* The body sees the loop variables for :enumIndex and the other enum messages */
   for( const EACH_PAIR &pair : each.pairs )
      m_enumVars.push_back( pair.hidden );

   m_eachLoops.push_back( &each );
   ++m_loopDepth;
   ok = parseBlock( body, { "NEXT" } );
   --m_loopDepth;
   m_eachLoops.pop_back();
   m_enumVars.resize( m_enumVars.size() - each.pairs.size() );

   if( !ok || !expect( "NEXT" ) )
      return false;

   /* NEXT var */
   if( is( TOK_IDENT ) && upperName( value() ) == upperName( each.pairs[0].var.c_str() ) )
      ++m_pos;

   statement.kind = STMT_KIND::IF;
   statement.line = each.line;
   statement.expr = logicalExpr( true, each.line );

   eachPrologue( each, statement );
   statement.body.push_back( eachSequence( each, eachLoop( each, body ) ) );
   eachEpilogue( each, statement );
   statement.body.push_back( eachBreak( each ) );

   return true;
}

/* The innermost FOR EACH variable with this name */
const PARSER::ENUM_VAR *PARSER::findEnumVar( const std::string &name ) const
{
   const std::string key = upperName( name.c_str() );

   for( size_t i = m_enumVars.size(); i > 0; --i )
   {
      if( m_enumVars[i - 1].name == key )
         return &m_enumVars[i - 1];
   }

   return nullptr;
}

/* var:enumIndex( n ): eachIndex( @base, @pos, @turn, @var, n, descend ) moves the loop to position n */
EXPR_PTR PARSER::enumSetIndex( const ENUM_VAR &var, const EXPR &receiver, EXPR_PTR argument ) const
{
   const int line = receiver.line;
   EXPR_PTR expr = internalCallExpr( "eachIndex", line );

   addArg( *expr, nameExpr( var.base, line ), true );
   addArg( *expr, nameExpr( var.pos, line ), true );
   addArg( *expr, nameExpr( var.turn, line ), true );
   addArg( *expr, nameExpr( receiver.text, line ), true );
   addArg( *expr, std::move( argument ) );
   addArg( *expr, logicalExpr( var.descend, line ) );

   return expr;
}

/* IN @target: the variable gets the old base with the changes made so far and keeps it */
EXPR_PTR PARSER::enumLinkTarget( const ENUM_VAR &var, const EXPR &receiver, EXPR_PTR expr )
{
   const int line = receiver.line;
   EXPR_PTR group = groupExpr( line );
   EXPR_PTR put = internalCallExpr( "eachPut", line );
   EXPR_PTR target = makeAssignment( ASSIGN_OP::SET, nameExpr( var.target, line ), nameExpr( var.base, line ) );
   EXPR_PTR unlink = makeAssignment( ASSIGN_OP::SET, nameExpr( var.linked, line ), logicalExpr( false, line ) );

   addArg( *put, nameExpr( var.base, line ), true );
   addArg( *put, nameExpr( var.pos, line ) );
   addArg( *put, nameExpr( receiver.text, line ) );

   group->args.push_back( std::move( put ) );
   group->args.push_back( std::move( target ) );
   group->args.push_back( std::move( unlink ) );
   group->args.push_back( std::move( expr ) );

   return group;
}

/* var:enumBase( a ): eachBase( @base, a, @count, @pos, @var, the other bases of the same loop ) */
EXPR_PTR PARSER::enumSetBase( const ENUM_VAR &var, const EXPR &receiver, EXPR_PTR argument )
{
   const int line = receiver.line;
   EXPR_PTR expr = internalCallExpr( "eachBase", line );

   addArg( *expr, nameExpr( var.base, line ), true );
   addArg( *expr, std::move( argument ) );
   addArg( *expr, nameExpr( var.count, line ), true );
   addArg( *expr, nameExpr( var.pos, line ), true );
   addArg( *expr, nameExpr( receiver.text, line ), true );

   for( const ENUM_VAR &other : m_enumVars )
   {
      if( other.count == var.count && other.base != var.base )
         addArg( *expr, nameExpr( other.base, line ) );
   }

   if( var.target.empty() )
      return expr;

   return enumLinkTarget( var, receiver, std::move( expr ) );
}

/* enumIsFirst and enumIsLast look at the position in the own base, so DESCEND starts with the last element */
EXPR_PTR PARSER::enumProperty( const ENUM_VAR &var, const EXPR &receiver, const std::string &key ) const
{
   const int line = receiver.line;
   EXPR_PTR property;

   if( key == "ENUMINDEX" )
      return nameExpr( var.pos, line );

   if( key == "ENUMVALUE" )
      return nameExpr( receiver.text, line );

   if( key == "ENUMBASE" )
      return nameExpr( var.base, line );

   if( key == "ENUMKEY" )
   {
      property = internalCallExpr( "eachKey", line );
      addArg( *property, nameExpr( var.base, line ) );
      addArg( *property, nameExpr( var.pos, line ) );
      return property;
   }

   if( key == "ENUMISFIRST" )
      return binaryExpr( "<=", nameExpr( var.pos, line ), integerExpr( 1, line ), line );

   if( key == "ENUMISLAST" )
   {
      property = internalCallExpr( "eachCount", line );
      addArg( *property, nameExpr( var.base, line ) );
      return binaryExpr( ">=", nameExpr( var.pos, line ), std::move( property ), line );
   }

   return nullptr;
}

/*
 * var:enumIndex and the other properties of a FOR EACH variable; (var):enumIndex goes to the value.
 * With an argument: enumIndex( n ) moves the loop to position n, enumValue( x ) gives the element x,
 * enumBase( a ) goes on through a; each returns the old property. enumKey, enumIsFirst and enumIsLast
 * evaluate the argument and ignore it.
 */
EXPR_PTR PARSER::enumMessage( const EXPR &receiver, const char *message, EXPR_PTR argument )
{
   const std::string key = upperName( message );
   const ENUM_VAR *var;
   EXPR_PTR property;

   if( receiver.kind != EXPR_KIND::NAME || receiver.parenthesized || key.rfind( "ENUM", 0 ) != 0 )
      return nullptr;

   var = findEnumVar( receiver.text );
   if( !var )
      return nullptr;

   if( argument && key == "ENUMINDEX" )
      return enumSetIndex( *var, receiver, std::move( argument ) );

   if( argument && key == "ENUMVALUE" )
      return enumSetValue( receiver, std::move( argument ) );

   if( argument && key == "ENUMBASE" )
      return enumSetBase( *var, receiver, std::move( argument ) );

   property = enumProperty( *var, receiver, key );
   if( !property || !argument )
      return property;

   EXPR_PTR group = groupExpr( receiver.line );

   group->args.push_back( std::move( argument ) );
   group->args.push_back( std::move( property ) );

   return group;
}

/* ---------------------------------------------------------------------------------------------
   FOR, LOCAL, STATIC, FIELD
   --------------------------------------------------------------------------------------------- */

/* FOR var := start TO limit [STEP step] ... NEXT [var] */
bool PARSER::parseFor( STMT &statement )
{
   bool ok;

   /* FOR EACH var: a variable named each is followed by := */
   if( peek( 1 ) == TOK_IDENT && upperName( value( 1 ) ) == "EACH" && peek( 2 ) == TOK_IDENT )
      return parseForEach( statement );

   ++m_pos;
   statement.kind = STMT_KIND::FOR;

   if( !is( TOK_IDENT ) )
   {
      fail( "expected a control variable after FOR" );
      return false;
   }

   statement.name = value();
   ++m_pos;

   if( !bindName( statement.name ) || !expect( ":=" ) )
      return false;

   statement.expr = parseExpression();
   if( !statement.expr || !expect( "TO" ) )
      return false;

   statement.forLimit = parseExpression();
   if( !statement.forLimit )
      return false;

   if( match( TOK_STEP ) )
   {
      statement.forStep = parseExpression();
      if( !statement.forStep )
         return false;
   }

   if( !expectLineEnd( "expected end of line after FOR" ) )
      return false;

   ++m_loopDepth;
   ok = parseBlock( statement.body, { "NEXT" } );
   --m_loopDepth;

   if( !ok || !expect( "NEXT" ) )
      return false;

   if( is( TOK_IDENT ) )
   {
      const std::string nextName = value();

      ++m_pos;

      if( upperName( nextName.c_str() ) != upperName( statement.name.c_str() ) )
      {
         fail( "variable after NEXT does not match the FOR variable" );
         return false;
      }
   }

   return true;
}

/* name[ dims ] [AS type] of LOCAL and STATIC */
bool PARSER::parseDeclaration( LOCAL_DECL &decl, const char *missing )
{
   if( !is( TOK_IDENT ) )
   {
      fail( missing );
      return false;
   }

   decl.line = m_tokens.items[m_pos].line;
   decl.name = value();
   ++m_pos;

   if( !bindName( decl.name ) || !parseArrayDimensions( decl ) )
      return false;

   if( is( TOK_AS ) )
   {
      DECL_TYPE type;

      if( !parseType( type, &decl.declaredTypeName ) )
         return false;

      decl.declaredType = type;
   }

   return true;
}

bool PARSER::parseLocal( STMT &statement )
{
   ++m_pos;
   statement.kind = STMT_KIND::LOCAL;

   while( true )
   {
      LOCAL_DECL decl;

      if( !parseDeclaration( decl, "expected a variable name after LOCAL" ) )
         return false;

      if( at( ":=" ) )
      {
         if( !decl.dimensions.empty() )
         {
            fail( "LOCAL array cannot have an initializer" );
            return false;
         }

         ++m_pos;
         decl.init = parseExpression();
         if( !decl.init )
            return false;
      }

      statement.locals.push_back( std::move( decl ) );

      if( !at( "," ) )
         break;

      ++m_pos;
   }

   return expectLineEnd( "expected end of line after LOCAL" );
}

/* name[ a, b ][ c ]: the dimensions of an array declaration */
bool PARSER::parseArrayDimensions( LOCAL_DECL &decl )
{
   while( at( "[" ) )
   {
      ++m_pos;

      if( at( "]" ) )
      {
         fail( "expected an array dimension" );
         return false;
      }

      while( true )
      {
         EXPR_PTR dimension = parseExpression();

         if( !dimension )
            return false;

         decl.dimensions.push_back( std::move( dimension ) );

         if( !at( "," ) )
            break;

         ++m_pos;
      }

      if( !expect( "]" ) )
         return false;
   }

   return true;
}

bool PARSER::constantArgs( const EXPR &expr ) const
{
   for( const EXPR_PTR &arg : expr.args )
   {
      if( !isConstantExpr( *arg ) )
         return false;
   }

   return true;
}

/* Literals, operators, CAST and array or hash literals of constants */
bool PARSER::isConstantExpr( const EXPR &expr ) const
{
   switch( expr.kind )
   {
   case EXPR_KIND::NIL:
   case EXPR_KIND::NUMBER:
   case EXPR_KIND::STRING:
   case EXPR_KIND::LOGICAL: return true;
   case EXPR_KIND::UNARY:
   case EXPR_KIND::BINARY:
   case EXPR_KIND::ARRAY:
   case EXPR_KIND::CAST:      return constantArgs( expr );
   case EXPR_KIND::CALL:      return expr.hashLiteral && constantArgs( expr );
   default:                   return false;
   }
}

/* STATIC dimensions and initializers are compile-time constants */
bool PARSER::parseStaticInit( LOCAL_DECL &decl )
{
   for( const EXPR_PTR &dimension : decl.dimensions )
   {
      if( !isConstantExpr( *dimension ) )
      {
         fail( "STATIC dimension must be a valid compile-time constant" );
         return false;
      }
   }

   if( !at( ":=" ) )
      return true;

   if( !decl.dimensions.empty() )
   {
      fail( "STATIC array cannot have an initializer" );
      return false;
   }

   ++m_pos;
   decl.init = parseExpression();
   if( !decl.init )
      return false;

   if( !isConstantExpr( *decl.init ) )
   {
      fail( "STATIC initializer must be a compile-time constant (literals, operators, array and hash map literals)" );
      return false;
   }

   return true;
}

bool PARSER::parseStatic( STMT &statement )
{
   ++m_pos;
   statement.kind = STMT_KIND::STATIC;

   while( true )
   {
      LOCAL_DECL decl;

      if( !parseDeclaration( decl, "expected a variable name after STATIC" ) )
         return false;

      if( !parseStaticInit( decl ) )
         return false;

      statement.locals.push_back( std::move( decl ) );

      if( !at( "," ) )
         break;

      ++m_pos;
   }

   return expectLineEnd( "expected end of line after STATIC" );
}

/* REQUEST name, ...: anchors for the linker */
bool PARSER::parseRequest( STMT &statement )
{
   ++m_pos;
   statement.kind = STMT_KIND::REQUEST;

   do
   {
      if( !is( TOK_IDENT ) )
      {
         fail( "REQUEST requires a symbol name" );
         return false;
      }

      statement.requests.push_back( upperName( value() ) );
      ++m_pos;
   } while( match( TOK_COMMA ) );

   return expectLineEnd( "REQUEST requires a list of names, without arguments or expressions" );
}

/* ANNOUNCE name: the module name is an empty procedure, so REQUEST name in another file links this module */
bool PARSER::parseAnnounce( PROGRAM &program )
{
   FUNCTION module;

   module.line = m_tokens.items[m_pos].line;
   ++m_pos;

   if( !is( TOK_IDENT ) )
   {
      fail( "ANNOUNCE requires a module name" );
      return false;
   }

   if( m_announced )
   {
      fail( "a .prg file has only one ANNOUNCE module name" );
      return false;
   }

   module.name = value();
   ++m_pos;

   if( !expectLineEnd( "ANNOUNCE accepts one module name" ) )
      return false;

   module.isProcedure = true;
   program.functions.push_back( std::move( module ) );
   m_announced = true;

   return true;
}

/* FIELD name, ... [IN alias] */
bool PARSER::parseFieldDeclaration( STMT &statement )
{
   ++m_pos;
   statement.kind = STMT_KIND::FIELD;

   do
   {
      LOCAL_DECL field;

      if( !is( TOK_IDENT ) )
      {
         fail( "FIELD requires a field name" );
         return false;
      }

      field.name = value();
      ++m_pos;

      if( !bindName( field.name ) )
         return false;

      statement.locals.push_back( std::move( field ) );
   } while( match( TOK_COMMA ) );

   if( match( TOK_IN ) )
   {
      if( !is( TOK_IDENT ) )
      {
         fail( "FIELD IN requires an alias name" );
         return false;
      }

      statement.name = value();
      ++m_pos;
   }

   return expectLineEnd( "expected end of FIELD declaration" );
}

/* ---------------------------------------------------------------------------------------------
   FIELD binding
   --------------------------------------------------------------------------------------------- */

/* LOCAL, STATIC and RECOVER USING names anywhere in the body */
static void variables( const std::vector<STMT> &body, NAME_TABLE &names )
{
   for( const STMT &stmt : body )
   {
      if( stmt.kind == STMT_KIND::LOCAL || stmt.kind == STMT_KIND::STATIC )
      {
         for( const LOCAL_DECL &decl : stmt.locals )
            names.insert( upperName( decl.name.c_str() ) );
      }

      if( stmt.kind == STMT_KIND::SEQUENCE && !stmt.name.empty() )
         names.insert( upperName( stmt.name.c_str() ) );

      variables( stmt.body, names );
      variables( stmt.elseBody, names );
      variables( stmt.otherwiseBody, names );

      for( const CASE_BRANCH &branch : stmt.cases )
         variables( branch.body, names );
   }
}

/* NAME becomes FIELD with the alias as a STRING selector, or NIL for the current area */
static void bindField( EXPR &expr, const FIELD_MAP &fields, bool areaContext )
{
   const auto field = fields.find( upperName( expr.text.c_str() ) );
   EXPR_PTR selector;

   if( field == fields.end() && !areaContext )
      return;

   selector = makeExpr( EXPR_KIND::NIL );
   selector->line = expr.line;

   if( field != fields.end() && !field->second.empty() )
   {
      selector->kind = EXPR_KIND::STRING;
      selector->text = field->second;
   }

   expr.kind = EXPR_KIND::FIELD;
   expr.args.push_back( std::move( selector ) );
}

/* FIELD declarations of one body; a name is declared once */
bool PARSER::fieldDeclarations( const std::vector<STMT> &body, FIELD_MAP &fields, NAME_TABLE &declared )
{
   for( const STMT &stmt : body )
   {
      if( stmt.kind != STMT_KIND::FIELD )
         continue;

      for( const LOCAL_DECL &field : stmt.locals )
      {
         const std::string key = upperName( field.name.c_str() );

         if( !declared.insert( key ).second )
         {
            fail( ( "duplicate FIELD declaration: " + field.name ).c_str() );
            return false;
         }

         fields[key] = stmt.name;
      }
   }

   return true;
}

/* A FIELD may not have the name of a variable */
bool PARSER::fieldCollision( const NAME_TABLE &declared, const NAME_TABLE &names )
{
   for( const std::string &name : declared )
   {
      if( names.count( name ) )
      {
         fail( ( "FIELD conflicts with variable: " + name ).c_str() );
         return true;
      }
   }

   return false;
}

/* A FIELD name, or any free name inside alias->( ... ), becomes a field access; shadow holds the variables */
bool PARSER::bindExpr( EXPR &expr, const FIELD_MAP &fields, const NAME_TABLE &shadow, bool areaContext )
{
   NAME_TABLE nested = shadow;
   size_t offset;

   if( expr.kind == EXPR_KIND::NAME && !shadow.count( upperName( expr.text.c_str() ) ) )
      bindField( expr, fields, areaContext );

   if( expr.kind == EXPR_KIND::BLOCK )
   {
      for( const std::string &param : expr.blockParams )
         nested.insert( upperName( param.c_str() ) );
   }

   for( size_t i = 0; i < expr.args.size(); ++i )
   {
      const bool inArea = areaContext || ( expr.kind == EXPR_KIND::ALIAS && i != 0 );

      if( !bindExpr( *expr.args[i], fields, nested, inArea ) )
         return false;
   }

   /* @ passes a variable slot; in a SEND args[0] is the receiver */
   offset = IIF( expr.kind == EXPR_KIND::SEND, 1, 0 );

   for( size_t i = 0; i < expr.argByReference.size(); ++i )
   {
      if( expr.argByReference[i] && expr.args[i + offset]->kind == EXPR_KIND::FIELD )
      {
         fail( "a DBF field cannot be passed by @; use FieldBlock()" );
         return false;
      }
   }

   return true;
}

bool PARSER::bindBody( std::vector<STMT> &body, const FIELD_MAP &fields, const NAME_TABLE &shadow )
{
   for( STMT &stmt : body )
   {
      EXPR *values[] = { stmt.expr.get(), stmt.target.get(), stmt.forLimit.get(), stmt.forStep.get() };

      for( EXPR *expr : values )
      {
         if( expr && !bindExpr( *expr, fields, shadow, false ) )
            return false;
      }

      for( LOCAL_DECL &decl : stmt.locals )
      {
         if( decl.init && !bindExpr( *decl.init, fields, shadow, false ) )
            return false;

         for( EXPR_PTR &dimension : decl.dimensions )
         {
            if( !bindExpr( *dimension, fields, shadow, false ) )
               return false;
         }
      }

      if( !bindBody( stmt.body, fields, shadow ) || !bindBody( stmt.elseBody, fields, shadow ) )
         return false;

      if( !bindBody( stmt.otherwiseBody, fields, shadow ) )
         return false;

      for( CASE_BRANCH &branch : stmt.cases )
      {
         if( branch.condition && !bindExpr( *branch.condition, fields, shadow, false ) )
            return false;

         if( !bindBody( branch.body, fields, shadow ) )
            return false;
      }
   }

   return true;
}

/* Parameters, Self, LOCAL and STATIC hide module FIELD names */
bool PARSER::bindFunctionFields( FUNCTION &function, const FIELD_MAP &moduleFields, const NAME_TABLE &statics )
{
   FIELD_MAP fields = moduleFields;
   NAME_TABLE declared;
   NAME_TABLE names = statics;

   for( const std::string &param : function.params )
      names.insert( upperName( param.c_str() ) );

   if( !function.className.empty() )
      names.insert( "SELF" );

   variables( function.body, names );

   if( !fieldDeclarations( function.body, fields, declared ) || fieldCollision( declared, names ) )
      return false;

   if( !bindBody( function.body, fields, names ) )
      return false;

   for( LOCAL_DECL &decl : function.dataInitializers )
   {
      if( decl.init && !bindExpr( *decl.init, fields, names, false ) )
         return false;
   }

   return true;
}

/* FIELD names in the module and in every function become field accesses */
bool PARSER::bindFields( PROGRAM &program )
{
   FIELD_MAP moduleFields;
   NAME_TABLE moduleDeclared;
   NAME_TABLE moduleStatics;
   NAME_TABLE mainNames;

   if( !fieldDeclarations( program.statements, moduleFields, moduleDeclared ) )
      return false;

   for( const STMT &stmt : program.statements )
   {
      if( stmt.kind != STMT_KIND::STATIC )
         continue;

      for( const LOCAL_DECL &decl : stmt.locals )
         moduleStatics.insert( upperName( decl.name.c_str() ) );
   }

   variables( program.statements, mainNames );

   if( fieldCollision( moduleDeclared, mainNames ) )
      return false;

   if( !bindBody( program.statements, moduleFields, mainNames ) )
      return false;

   for( FUNCTION &function : program.functions )
   {
      if( !bindFunctionFields( function, moduleFields, moduleStatics ) )
         return false;
   }

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Statement
   --------------------------------------------------------------------------------------------- */

/* Expressions that can stand alone as a statement */
static bool isStatementExpr( const EXPR &expr )
{
   switch( expr.kind )
   {
   case EXPR_KIND::CALL:
   case EXPR_KIND::SEND:
   case EXPR_KIND::IIF:
   case EXPR_KIND::CAST:
   case EXPR_KIND::ALIAS:
   case EXPR_KIND::GROUP:
   case EXPR_KIND::UPDATE:
   case EXPR_KIND::ASSIGN:   return true;
   case EXPR_KIND::UNARY:    return expr.text == "+";
   default:                  return false;
   }
}

/* A RETURN with a value anywhere in the body */
static bool hasReturnValue( const std::vector<STMT> &statements )
{
   for( const STMT &statement : statements )
   {
      if( statement.kind == STMT_KIND::RETURN && statement.expr != nullptr )
         return true;

      if( hasReturnValue( statement.body ) || hasReturnValue( statement.elseBody ) )
         return true;

      if( hasReturnValue( statement.otherwiseBody ) )
         return true;

      for( const CASE_BRANCH &branch : statement.cases )
      {
         if( hasReturnValue( branch.body ) )
            return true;
      }
   }

   return false;
}

bool PARSER::parseRecover( STMT &statement )
{
   ++m_pos;
   statement.hasOtherwise = true;

   if( at( "USING" ) )
   {
      ++m_pos;

      if( !is( TOK_IDENT ) )
      {
         fail( "RECOVER USING requires a variable name" );
         return false;
      }

      statement.name = value();
      ++m_pos;

      if( !bindName( statement.name ) )
         return false;
   }

   if( !is( TOK_EOL ) )
   {
      fail( "expected end of line after RECOVER" );
      return false;
   }

   return parseBlock( statement.elseBody, { "ENDSEQUENCE" } );
}

/* BEGIN SEQUENCE ... [RECOVER [USING var] ...] ENDSEQUENCE */
bool PARSER::parseSequence( STMT &statement )
{
   ++m_pos;

   if( !expect( "SEQUENCE" ) || !is( TOK_EOL ) )
   {
      fail( "expected BEGIN SEQUENCE and end of line" );
      return false;
   }

   statement.kind = STMT_KIND::SEQUENCE;

   if( !parseBlock( statement.body, { "RECOVER", "ENDSEQUENCE" } ) )
      return false;

   if( at( "RECOVER" ) && !parseRecover( statement ) )
      return false;

   return expect( "ENDSEQUENCE" );
}

/* BREAK [value]; Break( x ) is a function call */
bool PARSER::parseBreak( STMT &statement )
{
   ++m_pos;
   statement.kind = STMT_KIND::BREAK;

   if( is( TOK_EOL ) || is( TOK_EOF ) )
      return true;

   statement.expr = parseExpression();

   return statement.expr != nullptr;
}

/* EXIT leaves a loop or a SWITCH, LOOP starts the next turn of a loop */
bool PARSER::parseExitLoop( STMT &statement )
{
   const bool isExit = is( TOK_EXIT );

   if( m_loopDepth <= 0 && ( !isExit || m_switchDepth <= 0 ) )
   {
      fail( IIF( isExit, "EXIT outside a loop", "LOOP outside a loop" ) );
      return false;
   }

   ++m_pos;
   statement.kind = IIF( isExit, STMT_KIND::EXIT, STMT_KIND::LOOP );

   return true;
}

/* PROCEDURE and METHOD accept an empty RETURN; a PROCEDURE always returns NIL. Inside FOR EACH the open loops
   are ended after the value is known, the innermost first */
bool PARSER::parseReturn( STMT &statement )
{
   ++m_pos;
   statement.kind = STMT_KIND::RETURN;

   for( size_t i = m_eachLoops.size(); i > 0; --i )
      eachEpilogue( *m_eachLoops[i - 1], statement );

   if( is( TOK_EOL ) || is( TOK_EOF ) )
   {
      if( m_inProcedure || m_inMethod )
         return true;

      fail( "RETURN in FUNCTION requires an expression" );
      return false;
   }

   if( m_inProcedure )
   {
      fail( "RETURN in PROCEDURE does not accept an expression" );
      return false;
   }

   statement.expr = parseExpression();

   return statement.expr != nullptr;
}

/* DO CASE or DO WHILE; a procedure is called as name( args ) */
bool PARSER::parseDo( STMT &statement )
{
   if( peek( 1 ) == TOK_CASE )
      return parseDoCase( statement );

   if( peek( 1 ) != TOK_EOF && upperName( value( 1 ) ) == "WHILE" )
      return parseWhile( statement );

   ++m_pos;
   fail( "expected CASE or WHILE after DO; a procedure is called as name( arguments )" );

   return false;
}

/* A call, a message, an assignment or ++ / -- used as a statement */
bool PARSER::parseExpressionStatement( STMT &statement )
{
   EXPR_PTR expr = parseExpression();

   if( !expr )
      return false;

   if( expr->kind == EXPR_KIND::BINARY && expr->text == "=" )
   {
      fail( "= compares; assignment is :=" );
      return false;
   }

   if( !isStatementExpr( *expr ) )
   {
      fail( "expected := or a function call" );
      return false;
   }

   statement.kind = STMT_KIND::CALL;
   statement.expr = std::move( expr );

   return true;
}

/* Words that cannot start a statement inside a function */
const char *PARSER::misplacedWord() const
{
   if( at( "RECOVER" ) )
      return "RECOVER outside BEGIN SEQUENCE";

   if( is( TOK_REQUEST ) )
      return "REQUEST requires the declaration section of a function or the module level";

   if( is( TOK_STATIC ) )
      return "STATIC requires the declaration section of a function or the module level";

   if( is( TOK_INIT ) || ( is( TOK_EXIT ) && peek( 1 ) == TOK_PROCEDURE ) )
      return "INIT/EXIT PROCEDURE requires the module level";

   /* FIELD->name is an expression */
   if( is( TOK_FIELD ) && peek( 1 ) != TOK_ALIAS )
      return "FIELD requires the declaration section of a function or the module level";

   if( is( TOK_ENDSWITCH ) || is( TOK_END ) )
      return "END/ENDSWITCH outside SWITCH";

   if( is( TOK_NEXT ) )
      return "NEXT outside FOR";

   if( is( TOK_CASE ) )
      return "CASE outside DO CASE";

   if( is( TOK_OTHERWISE ) )
      return "OTHERWISE outside DO CASE";

   if( is( TOK_ENDCASE ) )
      return "ENDCASE without DO CASE";

   return nullptr;
}

bool PARSER::parseStatement( STMT &statement )
{
   const char *misplaced;

   if( statement.line == 0 && m_pos < m_tokens.count )
      statement.line = m_tokens.items[m_pos].line;

   if( at( "BEGIN" ) )
      return parseSequence( statement );

   if( at( "BREAK" ) && peek( 1 ) != TOK_LPAREN )
      return parseBreak( statement );

   misplaced = misplacedWord();
   if( misplaced )
   {
      fail( misplaced );
      return false;
   }

   switch( peek( 0 ) )
   {
   case TOK_LOCAL:  return parseLocal( statement );
   case TOK_IF:     return parseIf( statement );
   case TOK_DO:     return parseDo( statement );
   case TOK_WHILE:  return parseWhile( statement );
   case TOK_FOR:    return parseFor( statement );
   case TOK_SWITCH: return parseSwitch( statement );
   case TOK_EXIT:
   case TOK_LOOP:   return parseExitLoop( statement );
   case TOK_RETURN: return parseReturn( statement );
   default:         return parseExpressionStatement( statement );
   }
}

/* ---------------------------------------------------------------------------------------------
   Functions
   --------------------------------------------------------------------------------------------- */

/* Names starting with __XDEV belong to the compiler */
static bool isInternal( const std::string &name )
{
   return upperName( name.c_str() ).rfind( "__XDEV", 0 ) == 0;
}

static bool hasParam( const std::vector<std::string> &params, const std::string &key )
{
   for( const std::string &previous : params )
   {
      if( upperName( previous.c_str() ) == key )
         return true;
   }

   return false;
}

/* A name already used by a type, a constant or a variable */
bool PARSER::nameTaken( const std::string &upper ) const
{
   if( isInternal( upper ) || m_callbackTypes.count( upper ) || m_structTypes.count( upper ) )
      return true;

   return m_classTypes.count( upper ) || m_enums.count( upper ) || m_names.count( upper );
}

/* AS type after the parameters */
bool PARSER::parseResult( std::optional<DECL_TYPE> &result, std::string &typeName )
{
   DECL_TYPE type;

   if( !is( TOK_AS ) || !parseType( type, &typeName ) )
      return false;

   result = type;

   return true;
}

/* CALLBACK FUNCTION or CALLBACK PROCEDURE */
bool PARSER::atCallback() const
{
   std::string kind;

   if( !at( "CALLBACK" ) || peek( 1 ) == TOK_EOF )
      return false;

   kind = upperName( value( 1 ) );

   return kind == "FUNCTION" || kind == "PROCEDURE";
}

/* p AS type, ...: every CALLBACK parameter has a type */
bool PARSER::parseCallbackParams( CALLBACK_DECL &callback )
{
   while( !at( ")" ) )
   {
      std::string name;
      std::string key;
      std::string typeName;
      DECL_TYPE type;

      if( !is( TOK_IDENT ) )
      {
         fail( "CALLBACK requires a parameter with AS" );
         return false;
      }

      name = value();
      key = upperName( name.c_str() );
      ++m_pos;

      if( hasParam( callback.params, key ) )
      {
         fail( "duplicate CALLBACK parameter name" );
         return false;
      }

      if( !is( TOK_AS ) || !parseType( type, &typeName ) )
      {
         fail( "CALLBACK requires a parameter type after AS" );
         return false;
      }

      callback.params.push_back( name );
      callback.paramTypes.emplace( key, type );
      callback.paramTypeNames.emplace( key, std::move( typeName ) );

      if( !match( TOK_COMMA ) )
         break;

      if( at( ")" ) )
      {
         fail( "expected a CALLBACK parameter after a comma" );
         return false;
      }
   }

   return true;
}

/* CALLBACK FUNCTION Name( p AS type, ... ) AS type: the signature of a C function pointer */
bool PARSER::parseCallback( PROGRAM &program )
{
   CALLBACK_DECL callback;
   const char *kind;

   callback.line = m_tokens.items[m_pos].line;
   ++m_pos;
   callback.isProcedure = at( "PROCEDURE" );
   kind = IIF( callback.isProcedure, "PROCEDURE", "FUNCTION" );

   if( !expect( kind ) || !is( TOK_IDENT ) )
   {
      fail( "CALLBACK FUNCTION/PROCEDURE requires a name" );
      return false;
   }

   callback.name = upperName( value() );
   ++m_pos;

   if( nameTaken( callback.name ) )
   {
      fail( ( "duplicate or conflicting CALLBACK name: " + callback.name ).c_str() );
      return false;
   }

   if( !expect( "(" ) || !parseCallbackParams( callback ) || !expect( ")" ) )
      return false;

   if( callback.isProcedure && is( TOK_AS ) )
   {
      fail( "CALLBACK PROCEDURE does not accept a result type after AS" );
      return false;
   }

   if( !callback.isProcedure && !parseResult( callback.resultType, callback.resultTypeName ) )
   {
      fail( "CALLBACK FUNCTION requires a result type after AS" );
      return false;
   }

   if( !expectLineEnd( "expected end of line after CALLBACK" ) )
      return false;

   m_callbackTypes.insert( callback.name );
   m_names.insert( callback.name );
   program.callbacks.push_back( std::move( callback ) );

   return true;
}

/* DLL [STATIC] FUNCTION or DLL [STATIC] PROCEDURE */
bool PARSER::atDllFunction() const
{
   int next = 1;
   std::string kind;

   if( !at( "DLL" ) || peek( 1 ) == TOK_EOF )
      return false;

   if( upperName( value( 1 ) ) == "STATIC" )
      next = 2;

   if( peek( next ) == TOK_EOF )
      return false;

   kind = upperName( value( next ) );

   return kind == "FUNCTION" || kind == "PROCEDURE";
}

/* ... as three dots */
bool PARSER::atEllipsis() const
{
   if( !at( "." ) || peek( 2 ) == TOK_EOF )
      return false;

   return std::strcmp( value( 1 ), "." ) == 0 && std::strcmp( value( 2 ), "." ) == 0;
}

/* p AS type, ...: every DLL parameter has a C type; ... is not allowed */
bool PARSER::parseDllParams( DLL_FUNCTION &function )
{
   while( !at( ")" ) )
   {
      std::string name;
      std::string key;
      std::string typeName;
      DECL_TYPE type;

      if( atEllipsis() )
      {
         fail( "DLL FUNCTION/PROCEDURE does not yet support a variable number of arguments (...)" );
         return false;
      }

      if( !is( TOK_IDENT ) )
      {
         fail( "DLL FUNCTION/PROCEDURE requires a parameter with AS" );
         return false;
      }

      name = value();
      key = upperName( name.c_str() );
      ++m_pos;

      if( !bindName( name ) || !is( TOK_AS ) || !parseType( type, &typeName ) )
      {
         fail( "DLL FUNCTION/PROCEDURE requires a parameter type after AS" );
         return false;
      }

      function.paramTypeNames.emplace( key, typeName );

      if( !function.paramTypes.emplace( key, type ).second )
      {
         fail( "duplicate DLL FUNCTION/PROCEDURE parameter name" );
         return false;
      }

      function.params.push_back( name );

      if( !match( TOK_COMMA ) )
         break;

      if( at( ")" ) )
      {
         fail( "expected a parameter after a comma" );
         return false;
      }
   }

   return true;
}

/* [PASCAL] [FROM symbol] LIB "file.dll"; the declaration ends the line */
bool PARSER::parseDllLibrary( DLL_FUNCTION &function )
{
   if( at( "PASCAL" ) )
      ++m_pos;

   if( at( "FROM" ) )
   {
      ++m_pos;

      if( !is( TOK_IDENT ) && !is( TOK_STR ) )
      {
         fail( "FROM requires a DLL symbol name" );
         return false;
      }

      function.symbol = value();
      ++m_pos;
   }

   if( !expect( "LIB" ) || !is( TOK_STR ) )
   {
      fail( "LIB requires a DLL file name in quotes" );
      return false;
   }

   function.library = value();
   ++m_pos;

   if( function.library.empty() || function.symbol.empty() || ( !is( TOK_EOL ) && !is( TOK_EOF ) ) )
   {
      fail( "invalid DLL FUNCTION declaration" );
      return false;
   }

   skipLines();

   return true;
}

/* DLL [STATIC] FUNCTION Name( p AS type, ... ) AS type [PASCAL] [FROM symbol] LIB "file.dll" */
bool PARSER::parseDllFunction( DLL_FUNCTION &function )
{
   const char *kind;

   function.isDll = true;
   function.line = m_tokens.items[m_pos].line;
   ++m_pos;
   function.isStatic = at( "STATIC" );

   if( function.isStatic )
      ++m_pos;

   function.isProcedure = at( "PROCEDURE" );
   kind = IIF( function.isProcedure, "PROCEDURE", "FUNCTION" );

   if( !expect( kind ) || !is( TOK_IDENT ) )
   {
      fail( "DLL FUNCTION/PROCEDURE requires a name" );
      return false;
   }

   function.name = value();
   function.symbol = function.name;
   ++m_pos;

   if( !bindName( function.name ) || isInternal( function.name ) || !expect( "(" ) )
   {
      fail( "invalid DLL FUNCTION/PROCEDURE name" );
      return false;
   }

   if( !parseDllParams( function ) || !expect( ")" ) )
      return false;

   if( function.isProcedure && is( TOK_AS ) )
   {
      fail( "DLL PROCEDURE does not accept a result type after AS" );
      return false;
   }

   if( !function.isProcedure && !parseResult( function.resultType, function.resultTypeName ) )
   {
      fail( "DLL FUNCTION requires a result type after AS" );
      return false;
   }

   return parseDllLibrary( function );
}

bool PARSER::atMethodWord() const
{
   if( at( "METHOD" ) || at( "CLASSMETHOD" ) || at( "ACCESS" ) )
      return true;

   return at( "ASSIGN" ) || at( "DESTRUCTOR" ) || at( "ONERROR" );
}

/* The next function, class or module declaration ends the body of the current function; a method word
   declares only before a name, so method := 1 is a statement */
bool PARSER::atFunctionEnd() const
{
   std::string next;

   if( is( TOK_EOF ) || atCallback() || atDllFunction() )
      return true;

   if( atMethodWord() && ( peek( 1 ) == TOK_IDENT || lexIsKeyword( peek( 1 ) ) ) )
      return true;

   if( at( "FUNCTION" ) || at( "PROCEDURE" ) || at( "INIT" ) || at( "ENUM" ) || at( "STRUCT" ) )
      return true;

   if( peek( 1 ) != TOK_EOF )
      next = upperName( value( 1 ) );

   if( at( "CREATE" ) && next == "CLASS" )
      return true;

   if( at( "EXIT" ) && ( next == "PROCEDURE" || next == "FUNCTION" ) )
      return true;

   return at( "STATIC" ) && ( next == "FUNCTION" || next == "PROCEDURE" );
}

/* ( p [AS type], ... ): unique names */
bool PARSER::parseParams( FUNCTION &function )
{
   ++m_pos;

   if( at( ")" ) )
      return expect( ")" );

   while( true )
   {
      std::string parameter;

      if( !is( TOK_IDENT ) )
      {
         fail( "expected a parameter" );
         return false;
      }

      parameter = value();
      ++m_pos;

      if( !bindName( parameter ) )
         return false;

      if( hasParam( function.params, upperName( parameter.c_str() ) ) )
      {
         fail( "duplicate parameter name" );
         return false;
      }

      function.params.push_back( parameter );

      if( is( TOK_AS ) )
      {
         const std::string key = upperName( parameter.c_str() );
         DECL_TYPE type;
         std::string typeName;

         if( !parseType( type, &typeName ) )
            return false;

         function.paramTypes.emplace( key, type );
         function.paramTypeNames.emplace( key, std::move( typeName ) );
      }

      if( !at( "," ) )
         break;

      ++m_pos;
   }

   return expect( ")" );
}

/* METHOD name ... CLASS cls: the method body is the function __XDEV_CLS_KIND_NAME */
bool PARSER::methodClass( FUNCTION &function )
{
   if( !expect( "CLASS" ) || !is( TOK_IDENT ) )
   {
      fail( "a method requires CLASS and a class name" );
      return false;
   }

   function.className = upperName( value() );
   ++m_pos;
   function.methodName = upperName( function.name.c_str() );
   function.name = "__XDEV_" + function.className + "_" + function.methodKind + "_" + function.methodName;
   function.isStatic = true;

   return true;
}

/* Declarations allowed only before the first executable statement; nullptr for any other statement */
const char *PARSER::lateDeclaration() const
{
   if( is( TOK_REQUEST ) )
      return "REQUEST must appear before executable statements";

   if( is( TOK_FIELD ) && m_pos + 1 < m_tokens.count && peek( 1 ) != TOK_ALIAS )
      return "FIELD must appear before executable statements";

   if( at( "STATIC" ) )
      return "STATIC must appear before executable statements in a function";

   return nullptr;
}

/* STATIC, FIELD and REQUEST are parsed here, outside parseStatement(), so nested blocks cannot hold them */
bool PARSER::parseBodyStatement( FUNCTION &function, bool &sawExecutable )
{
   const char *late = lateDeclaration();
   STMT statement;
   bool ok;

   if( is( TOK_ANNOUNCE ) )
   {
      fail( "ANNOUNCE must appear at the module level, outside a function" );
      return false;
   }

   statement.line = IIF( m_pos < m_tokens.count, m_tokens.items[m_pos].line, 0 );

   if( late && sawExecutable )
   {
      fail( late );
      return false;
   }

   if( !late )
      ok = parseStatement( statement );
   else if( is( TOK_REQUEST ) )
      ok = parseRequest( statement );
   else if( is( TOK_FIELD ) )
      ok = parseFieldDeclaration( statement );
   else
      ok = parseStatic( statement );

   if( !ok )
      return false;

   if( !late && statement.kind != STMT_KIND::LOCAL )
      sawExecutable = true;

   function.body.push_back( std::move( statement ) );

   if( !expectLineEnd( "expected end of line" ) )
      return false;

   skipLines();

   return true;
}

/* The hidden locals of FOR EACH come at the head of the function */
void PARSER::eachLocals( FUNCTION &function )
{
   STMT hidden;

   if( m_enumLocals.empty() )
      return;

   hidden.kind = STMT_KIND::LOCAL;
   hidden.line = function.line;

   for( const std::string &name : m_enumLocals )
   {
      LOCAL_DECL decl;

      decl.name = name;
      decl.line = function.line;
      hidden.locals.push_back( std::move( decl ) );
   }

   function.body.insert( function.body.begin(), std::move( hidden ) );
}

/* Statements up to the next declaration */
bool PARSER::parseFunctionBody( FUNCTION &function, bool method )
{
   const bool previousInProcedure = m_inProcedure;
   const bool previousInMethod = m_inMethod;
   std::vector<std::string> outerEnumLocals = std::move( m_enumLocals );
   bool sawExecutable = false;
   bool ok = true;

   m_inProcedure = function.isProcedure;
   m_inMethod = method;
   m_enumLocals.clear();

   while( ok && !atFunctionEnd() )
   {
      const int start = m_pos;

      if( !parseBodyStatement( function, sawExecutable ) )
         ok = recover( start );
   }

   if( ok )
      eachLocals( function );

   m_enumLocals = std::move( outerEnumLocals );
   m_inProcedure = previousInProcedure;
   m_inMethod = previousInMethod;

   return ok;
}

/* FUNCTION, PROCEDURE and method bodies; FUNCTION and PROCEDURE share the syntax and the ITEM ABI */
bool PARSER::parseFunction( FUNCTION &function, bool isStatic )
{
   const bool method = atMethodWord();

   function.line = m_tokens.items[m_pos].line;

   if( method )
      function.methodKind = upperName( value() );

   function.isProcedure = at( "PROCEDURE" );
   function.isStatic = isStatic;
   ++m_pos;

   if( !IIF( function.methodKind == "METHOD", isMemberName(), is( TOK_IDENT ) ) )
   {
      fail( "expected a function name" );
      return false;
   }

   function.name = value();
   ++m_pos;

   if( !method && !bindName( function.name ) )
      return false;

   if( isInternal( function.name ) )
   {
      fail( "reserved function or method name" );
      return false;
   }

   if( at( "(" ) && !parseParams( function ) )
      return false;

   if( is( TOK_AS ) )
   {
      if( function.isProcedure )
      {
         fail( "PROCEDURE does not accept a result type after AS" );
         return false;
      }

      if( !parseResult( function.resultType, function.resultTypeName ) )
         return false;
   }

   if( method && !methodClass( function ) )
      return false;

   if( !expectLineEnd( "expected end of line" ) )
      return false;

   skipLines();

   const size_t errors = m_diagnostics.size();

   if( !parseFunctionBody( function, method ) )
      return false;

   /* A PROCEDURE returns NIL after an empty RETURN; a body with errors may have lost its RETURN */
   if( errors == m_diagnostics.size() && !function.isProcedure && !method && !hasReturnValue( function.body ) )
   {
      fail( "FUNCTION must contain RETURN with an expression" );
      return false;
   }

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Classes
   --------------------------------------------------------------------------------------------- */

struct OPERATOR_INFO
{
   TOKTYPE token;
   int id;
   const char *message;
};

/* Operators a METHOD can overload */
static const OPERATOR_INFO overloads[]   = {
   { TOK_PLUS,     OO_OP_PLUS,           "__OPPLUS"         },
   { TOK_MINUS,    OO_OP_MINUS,          "__OPMINUS"        },
   { TOK_MUL,      OO_OP_MULT,           "__OPMULT"         },
   { TOK_DIV,      OO_OP_DIVIDE,         "__OPDIVIDE"       },
   { TOK_MOD,      OO_OP_MOD,            "__OPMOD"          },
   { TOK_POWER,    OO_OP_POWER,          "__OPPOWER"        },
   { TOK_INC,      OO_OP_INC,            "__OPINC"          },
   { TOK_DEC,      OO_OP_DEC,            "__OPDEC"          },
   { TOK_EQ,       OO_OP_EQUAL,          "__OPEQUAL"        },
   { TOK_EXACT_EQ, OO_OP_EXACTEQUAL,     "__OPEXACTEQUAL"   },
   { TOK_NE,       OO_OP_NOTEQUAL,       "__OPNOTEQUAL"     },
   { TOK_LT,       OO_OP_LESS,           "__OPLESS"         },
   { TOK_LE,       OO_OP_LESSEQUAL,      "__OPLESSEQUAL"    },
   { TOK_GT,       OO_OP_GREATER,        "__OPGREATER"      },
   { TOK_GE,       OO_OP_GREATEREQUAL,   "__OPGREATEREQUAL" },
   { TOK_NOT,      OO_OP_NOT,            "__OPNOT"          },
   { TOK_AND,      OO_OP_AND,            "__OPAND"          },
   { TOK_OR,       OO_OP_OR,             "__OPOR"           },
   { TOK_ASSIGN,   OO_OP_ASSIGN,         "__OPASSIGN"       },
   { TOK_LBRACKET, OO_OP_ARRAYINDEX,     "__OPARRAYINDEX"   },
   { TOK_CONTAINS, OO_OP_INSTRING,       "__OPINSTRING"     }
};

/* Words that start a member declaration; ON ERROR is stored as ONERROR */
static const char *memberKinds[] = {
   "DATA", "CLASSDATA", "METHOD", "CLASSMETHOD", "ACCESS", "ASSIGN",
   "DESTRUCTOR", "VIRTUAL", "ONERROR", "DELEGATE"
};

static bool isMemberKind( const std::string &kind )
{
   for( const char *word : memberKinds )
   {
      if( kind == word )
         return true;
   }

   return false;
}

/* Types a DATA can hold */
static bool dataType( DECL_TYPE type )
{
   return type != DECL_TYPE::STRUCT && type != DECL_TYPE::PSZ && type != DECL_TYPE::CALLBACK;
}

static bool isDataMember( const CLASS_MEMBER &member )
{
   return member.kind == "DATA" || member.kind == "CLASSDATA";
}

static uint32_t scopeFlag( const std::string &word )
{
   if( word == "HIDDEN" )
      return OO_CLSTP_HIDDEN;

   if( word == "PROTECTED" )
      return OO_CLSTP_PROTECTED;

   return OO_CLSTP_EXPORTED;
}

/* The message of a member inside the class: __ACCESS_name, __ASSIGN_name, __DESTRUCTOR, __ONERROR or name */
static std::string memberMessage( const CLASS_MEMBER &member )
{
   if( member.kind == "ACCESS" )
      return "__ACCESS_" + member.name;

   if( member.kind == "ASSIGN" )
      return "__ASSIGN_" + member.name;

   if( member.kind == "DESTRUCTOR" )
      return "__DESTRUCTOR";

   if( member.kind == "ONERROR" )
      return "__ONERROR";

   return member.name;
}

/* The message seen from outside: ASSIGN answers _name */
static std::string publicMessage( const CLASS_MEMBER &member )
{
   if( member.kind == "ASSIGN" )
      return "_" + member.name;

   if( member.kind == "DESTRUCTOR" )
      return "__DESTRUCTOR";

   if( member.kind == "ONERROR" )
      return "__ONERROR";

   return member.name;
}

/* The start value of a typed DATA without INIT: 0, .F. or ""; nullptr for other types */
static EXPR_PTR defaultExpr( DECL_TYPE type, int line )
{
   EXPR_PTR value;

   if( type == DECL_TYPE::LOGIC )
      value = makeExpr( EXPR_KIND::LOGICAL );
   else if( type == DECL_TYPE::STRING )
      value = makeExpr( EXPR_KIND::STRING );
   else if( type >= DECL_TYPE::INT8 && type <= DECL_TYPE::FLOAT64 )
   {
      value = makeExpr( EXPR_KIND::NUMBER );
      value->text = "0";
   }
   else
      return nullptr;

   value->line = line;
   value->numberIsInteger = type != DECL_TYPE::FLOAT32 && type != DECL_TYPE::FLOAT64;

   return value;
}

/* CLASSDATA: a function that returns the start value */
static FUNCTION classDataInit( const std::string &className, const std::string &memberName, EXPR_PTR init )
{
   FUNCTION function;
   STMT valueReturn;

   function.name = "__XDEV_" + className + "_CLASSDATA_" + memberName;
   function.isStatic = true;
   function.isClassDataInitializer = true;

   valueReturn.kind = STMT_KIND::RETURN;
   valueReturn.line = IIF( init, init->line, 0 );
   valueReturn.expr = std::move( init );
   function.body.push_back( std::move( valueReturn ) );

   return function;
}

static const OPERATOR_INFO *findOverload( TOKTYPE token )
{
   for( const OPERATOR_INFO &info : overloads )
   {
      if( info.token == token )
         return &info;
   }

   return nullptr;
}

/* Unary operators take no parameter, binary ones take one; - may be unary, [] takes two */
static bool operatorParams( const CLASS_MEMBER &member )
{
   const int id = member.operatorId;
   const bool unary = id == OO_OP_INC || id == OO_OP_DEC || id == OO_OP_NOT;

   if( member.params.size() == IIF( unary, 0u, 1u ) )
      return true;

   if( id == OO_OP_MINUS && member.params.empty() )
      return true;

   return id == OO_OP_ARRAYINDEX && member.params.size() == 2;
}

/* ACCESS and DESTRUCTOR take no parameter, ASSIGN takes one */
static bool accessorParams( const CLASS_MEMBER &member )
{
   if( member.kind == "ACCESS" || member.kind == "DESTRUCTOR" )
      return member.params.empty();

   if( member.kind == "ASSIGN" )
      return member.params.size() == 1;

   return true;
}

/* CREATE CLASS name [FROM parents]; m_pos is after CREATE */
bool PARSER::parseClassHead( CLASS_DECL &cls, const PROGRAM &program )
{
   if( !expect( "CLASS" ) || !is( TOK_IDENT ) )
   {
      fail( "CREATE CLASS requires a class name" );
      return false;
   }

   cls.line = m_tokens.items[m_pos].line;
   cls.name = upperName( value() );
   ++m_pos;

   if( !bindName( cls.name ) )
      return false;

   /* One name is one type: AS Name would otherwise pick the STRUCT or the CALLBACK first */
   if( m_structTypes.count( cls.name ) || m_callbackTypes.count( cls.name ) )
   {
      fail( "class name conflicts with STRUCT or CALLBACK" );
      return false;
   }

   if( cls.name == "MAIN" || cls.name == "SELF" || cls.name == "SUPER" || isInternal( cls.name ) )
   {
      fail( "reserved class name" );
      return false;
   }

   m_classTypes.insert( cls.name );

   for( const CLASS_DECL &other : program.classes )
   {
      if( other.name == cls.name )
      {
         fail( "duplicate class declaration" );
         return false;
      }
   }

   if( at( "FROM" ) )
   {
      ++m_pos;

      do
      {
         if( !is( TOK_IDENT ) )
         {
            fail( "expected a base class name" );
            return false;
         }

         cls.parents.push_back( upperName( value() ) );
         ++m_pos;
      } while( match( TOK_COMMA ) );
   }

   if( !is( TOK_EOL ) )
   {
      fail( "expected end of class declaration" );
      return false;
   }

   skipLines();

   return true;
}

/* The kind and the name of a member; the messages of the class stay unique */
bool PARSER::parseMemberName( CLASS_BUILD &build, CLASS_MEMBER &member )
{
   member.kind = upperName( value() );
   ++m_pos;

   /* ON ERROR */
   if( member.kind == "ON" )
   {
      if( !expect( "ERROR" ) )
         return false;

      member.kind = "ONERROR";
   }

   if( !isMemberKind( member.kind ) )
   {
      std::string message = "expected DATA, CLASSDATA, METHOD, CLASSMETHOD, VIRTUAL, ACCESS, ASSIGN, DESTRUCTOR, ";

      message += "ON ERROR or DELEGATE";
      fail( message.c_str() );
      return false;
   }

   if( !IIF( member.kind == "METHOD" || member.kind == "DATA", isMemberName(), is( TOK_IDENT ) ) )
   {
      fail( "expected a class member name" );
      return false;
   }

   member.name = upperName( value() );
   ++m_pos;

   if( isInternal( member.name ) || member.name == "SELF" || member.name == "SUPER" )
   {
      fail( "reserved member name" );
      return false;
   }

   if( !build.messages.insert( memberMessage( member ) ).second )
   {
      fail( "duplicate class member" );
      return false;
   }

   if( !build.publicMessages.insert( publicMessage( member ) ).second )
   {
      fail( "name conflict between a field, method or accessor of the class" );
      return false;
   }

   /* DATA also answers the assignment message _name */
   if( isDataMember( member ) && !build.publicMessages.insert( "_" + member.name ).second )
   {
      fail( "name conflict between a field, method or accessor of the class" );
      return false;
   }

   return true;
}

/* DATA name [AS type] [INIT value]; DATA goes to the initializer of the class, CLASSDATA gets its own function */
bool PARSER::parseData( CLASS_BUILD &build, CLASS_MEMBER &member, PROGRAM &program )
{
   LOCAL_DECL data;

   data.name = member.name;
   data.line = m_tokens.items[m_pos - 1].line;

   if( is( TOK_AS ) )
   {
      if( !parseType( member.type, &member.typeName ) )
         return false;

      if( !dataType( member.type ) )
      {
         fail( "DATA and CLASSDATA do not accept the type STRUCT, PSZ or CALLBACK" );
         return false;
      }

      data.declaredType = member.type;
      data.declaredTypeName = member.typeName;
   }

   if( at( "INIT" ) )
   {
      ++m_pos;
      data.init = parseExpression();
      if( !data.init )
         return false;
   }
   else
      data.init = defaultExpr( member.type, data.line );

   if( member.kind == "DATA" )
      build.initializer.dataInitializers.push_back( std::move( data ) );
   else
      program.functions.push_back( classDataInit( build.cls.name, member.name, std::move( data.init ) ) );

   return true;
}

/* ( p, ... ) of a method: unique names, not Self or Super */
bool PARSER::parseMemberParams( CLASS_MEMBER &member )
{
   if( !is( TOK_RPAREN ) )
   {
      do
      {
         std::string parameter;

         if( !is( TOK_IDENT ) )
         {
            fail( "expected a method parameter" );
            return false;
         }

         parameter = upperName( value() );
         ++m_pos;

         if( parameter == "SELF" || parameter == "SUPER" )
         {
            fail( "reserved method parameter name" );
            return false;
         }

         if( hasParam( member.params, parameter ) )
         {
            fail( "duplicate method parameter name" );
            return false;
         }

         member.params.push_back( parameter );
      } while( match( TOK_COMMA ) );
   }

   if( !match( TOK_RPAREN ) )
   {
      fail( "expected )" );
      return false;
   }

   return true;
}

/* METHOD name( p ) OPERATOR op: the method overloads an operator */
bool PARSER::parseOperator( CLASS_BUILD &build, CLASS_MEMBER &member )
{
   const OPERATOR_INFO *info;

   if( member.kind != "METHOD" )
   {
      fail( "OPERATOR is allowed only for METHOD" );
      return false;
   }

   ++m_pos;

   info = findOverload( peek( 0 ) );
   if( !info )
   {
      fail( "operator cannot be overloaded in .prg" );
      return false;
   }

   member.operatorId = info->id;
   member.operatorMessage = info->message;
   member.operatorSymbol = upperName( value() );

   if( info->id == OO_OP_ARRAYINDEX )
   {
      member.operatorSymbol = "[]";
      ++m_pos;

      if( !is( TOK_RBRACKET ) )
      {
         fail( "expected ] in OPERATOR []" );
         return false;
      }
   }

   ++m_pos;

   if( !operatorParams( member ) )
   {
      fail( "wrong number of operator method parameters" );
      return false;
   }

   if( member.operatorMessage == member.name )
      return true;

   if( !build.messages.insert( member.operatorMessage ).second )
   {
      fail( "duplicate operator or conflict with a class member name" );
      return false;
   }

   if( !build.publicMessages.insert( member.operatorMessage ).second )
   {
      fail( "duplicate operator or conflict with a class member name" );
      return false;
   }

   return true;
}

/* DELEGATE name TO object */
bool PARSER::parseDelegate( CLASS_MEMBER &member )
{
   member.delegateMessage = member.name;

   if( !expect( "TO" ) )
      return false;

   if( !is( TOK_IDENT ) )
   {
      fail( "expected the name of a member returning an object after TO" );
      return false;
   }

   member.delegateObject = upperName( value() );
   ++m_pos;

   if( member.delegateObject == "SELF" || member.delegateObject == "SUPER" )
   {
      fail( "reserved name in a delegation" );
      return false;
   }

   if( isInternal( member.delegateObject ) || isInternal( member.delegateMessage ) )
   {
      fail( "reserved name in a delegation" );
      return false;
   }

   return true;
}

/* READONLY and SHARED (CLASSDATA only), each once */
bool PARSER::parseModifiers( CLASS_MEMBER &member )
{
   while( at( "READONLY" ) || at( "SHARED" ) )
   {
      const bool shared = at( "SHARED" );
      const uint32_t flag = IIF( shared, OO_CLSTP_SHARED, OO_CLSTP_READONLY );

      if( shared && member.kind != "CLASSDATA" )
      {
         fail( "SHARED is allowed only for CLASSDATA" );
         return false;
      }
      else if( member.scope & flag )
      {
         fail( IIF( shared, "duplicate SHARED modifier", "duplicate READONLY modifier" ) );
         return false;
      }
      else
         member.scope |= flag;

      ++m_pos;
   }

   return true;
}

/* kind name [( params )] [AS type] [INIT value] [OPERATOR op] [TO object] [modifiers] */
bool PARSER::parseMember( CLASS_BUILD &build, CLASS_MEMBER &member, PROGRAM &program )
{
   if( !parseMemberName( build, member ) )
      return false;

   if( isDataMember( member ) )
   {
      if( !parseData( build, member, program ) )
         return false;
   }
   else if( match( TOK_LPAREN ) && !parseMemberParams( member ) )
      return false;

   if( at( "OPERATOR" ) && !parseOperator( build, member ) )
      return false;

   if( member.kind == "DELEGATE" && !parseDelegate( member ) )
      return false;

   if( !accessorParams( member ) )
   {
      fail( "wrong number of accessor or destructor parameters" );
      return false;
   }

   if( member.kind == "ONERROR" && member.params.size() != 2 )
   {
      fail( "ON ERROR requires two parameters: the message name and the argument array" );
      return false;
   }

   return parseModifiers( member );
}

/* One line of the class: a scope word or a member */
bool PARSER::parseClassLine( CLASS_BUILD &build, PROGRAM &program )
{
   if( at( "EXPORTED" ) || at( "PROTECTED" ) || at( "HIDDEN" ) )
   {
      build.scope = scopeFlag( upperName( value() ) );
      ++m_pos;
      match( TOK_SEND );
   }
   else
   {
      CLASS_MEMBER member;

      member.scope = build.scope;

      if( !parseMember( build, member, program ) )
         return false;

      build.cls.members.push_back( std::move( member ) );
   }

   if( !is( TOK_EOL ) )
   {
      fail( "expected end of member declaration" );
      return false;
   }

   skipLines();

   return true;
}

/* CREATE CLASS ... ENDCLASS: the members, a factory function and the DATA initializer */
bool PARSER::parseClass( PROGRAM &program )
{
   CLASS_BUILD build;
   FUNCTION factory;

   ++m_pos;

   if( !parseClassHead( build.cls, program ) )
      return false;

   build.scope = OO_CLSTP_EXPORTED;
   build.initializer.name = "__XDEV_" + build.cls.name + "_INITDATA";
   build.initializer.className = build.cls.name;
   build.initializer.isStatic = true;
   build.initializer.isProcedure = true;
   build.initializer.isDataInitializer = true;

   while( !is( TOK_EOF ) && !at( "ENDCLASS" ) )
   {
      if( !parseClassLine( build, program ) )
         return false;
   }

   if( !expect( "ENDCLASS" ) || !expectLineEnd( "expected end of line after ENDCLASS" ) )
      return false;

   factory.name = build.cls.name;
   factory.factoryClass = build.cls.name;
   factory.isProcedure = true;
   program.functions.push_back( std::move( factory ) );
   program.functions.push_back( std::move( build.initializer ) );
   program.classes.push_back( std::move( build.cls ) );

   return true;
}

/* ---------------------------------------------------------------------------------------------
   ENUM and STRUCT
   --------------------------------------------------------------------------------------------- */

/* Integer power by squaring; false on overflow */
static bool power( int64_t base, int64_t exponent, int64_t &value )
{
   bool overflow = false;

   value = 1;

   while( exponent != 0 && !overflow )
   {
      if( exponent & 1 )
         overflow = __builtin_mul_overflow( value, base, &value );

      exponent >>= 1;

      if( exponent != 0 && !overflow )
         overflow = __builtin_mul_overflow( base, base, &base );
   }

   return !overflow;
}

/* Field names that the lexer reads as .AND. or .OR. after a value */
static bool isDottedWord( const std::string &key )
{
   return key == "AND" || key == "OR";
}

/* The size of a STRUCT array field; the layout goes through every element, so the count has a limit */
static bool validCount( uint64_t count )
{
   return count != 0 && count <= static_cast<uint64_t>( std::numeric_limits<int32_t>::max() );
}

static bool isFunctionWord( const char *text )
{
   const std::string word = upperName( text );

   return word == "FUNCTION" || word == "PROCEDURE";
}

/* Every name is remembered; a name may not hide an ENUM constant */
bool PARSER::bindName( const std::string &name )
{
   const std::string key = upperName( name.c_str() );

   if( m_enums.count( key ) )
   {
      fail( ( "name conflicts with a constant: " + name ).c_str() );
      return false;
   }

   m_names.insert( key );

   return true;
}

/* + - * / % ^ of ENUM values; overflow, division by zero and a fraction are errors, as / gives a fraction in code */
bool PARSER::enumBinary( const std::string &op, int64_t left, int64_t right, int64_t &value )
{
   bool overflow;

   if( op == "+" )
      overflow = __builtin_add_overflow( left, right, &value );
   else if( op == "-" )
      overflow = __builtin_sub_overflow( left, right, &value );
   else if( op == "*" )
      overflow = __builtin_mul_overflow( left, right, &value );
   else if( op == "^" && right >= 0 )
      overflow = !power( left, right, value );
   else if( op == "/" || op == "%" )
   {
      if( right == 0 )
      {
         fail( "division by zero in ENUM value" );
         return false;
      }

      if( op == "/" && right != -1 && left % right != 0 )
      {
         fail( "ENUM value must be an integer; / gives a fraction here" );
         return false;
      }

      overflow = left == std::numeric_limits<int64_t>::min() && right == -1;

      if( !overflow )
         value = IIF( op == "/", left / right, left % right );
   }
   else
   {
      fail( "ENUM value requires integer arithmetic" );
      return false;
   }

   if( overflow )
   {
      fail( "ENUM value overflow" );
      return false;
   }

   return true;
}

/* The value of an ENUM constant: integer literals, unary + and -, and + - * / % ^ */
bool PARSER::enumValue( const EXPR &expr, int64_t &value )
{
   int64_t left;
   int64_t right;

   if( isIntegerLiteral( expr ) )
   {
      value = expr.integer;
      return true;
   }

   if( expr.kind == EXPR_KIND::UNARY && ( expr.text == "-" || expr.text == "+" ) )
   {
      if( !enumValue( *expr.args[0], left ) )
         return false;

      if( expr.text == "+" )
      {
         value = left;
         return true;
      }

      if( !__builtin_sub_overflow( int64_t( 0 ), left, &value ) )
         return true;

      fail( "ENUM integer overflow" );
      return false;
   }

   if( expr.kind == EXPR_KIND::BINARY )
   {
      if( !enumValue( *expr.args[0], left ) || !enumValue( *expr.args[1], right ) )
         return false;

      return enumBinary( expr.text, left, right, value );
   }

   fail( "ENUM value must be an integer constant expression" );

   return false;
}

/* NAME [:= value]; without a value a constant is the previous one + 1 */
bool PARSER::parseEnumConstant( int64_t &number, bool first )
{
   std::string name;

   if( !is( TOK_IDENT ) )
   {
      fail( "expected ENUM constant name" );
      return false;
   }

   name = upperName( value() );
   ++m_pos;

   if( name == "SELF" || name == "SUPER" || isInternal( name ) || m_enums.count( name ) || m_names.count( name ) )
   {
      fail( ( "duplicate or conflicting ENUM constant: " + name ).c_str() );
      return false;
   }

   if( match( TOK_ASSIGN ) )
   {
      EXPR_PTR expr = parseExpression();

      if( !expr || !enumValue( *expr, number ) )
         return false;
   }
   else if( !first && __builtin_add_overflow( number, int64_t( 1 ), &number ) )
   {
      fail( "ENUM integer overflow" );
      return false;
   }

   m_enums.emplace( name, number );

   return true;
}

/*
 * ENUM [Name] ... ENDENUM: the constants start at 1, like array indexes, so 0 stays free for "no value".
 * The C counterpart of the ENUM from version.ch (version.h) starts at 1 too.
 */
bool PARSER::parseEnum()
{
   int64_t number = 1;
   bool first = true;

   ++m_pos;

   if( is( TOK_IDENT ) )
   {
      const std::string name = upperName( value() );

      ++m_pos;

      if( !m_tags.insert( name ).second )
      {
         fail( ( "duplicate ENUM name: " + name ).c_str() );
         return false;
      }
   }

   if( !is( TOK_EOL ) )
   {
      fail( "expected end of line after ENUM" );
      return false;
   }

   skipLines();

   while( true )
   {
      bool comma;

      if( !parseEnumConstant( number, first ) )
         return false;

      first = false;
      comma = match( TOK_COMMA );
      skipLines();

      if( at( "ENDENUM" ) )
         break;

      if( !comma )
      {
         fail( "expected comma or ENDENUM" );
         return false;
      }
   }

   ++m_pos;

   return expectLineEnd( "expected end of line after ENDENUM" );
}

/* [ N ]: a fixed array of N elements, N > 0 */
bool PARSER::parseFieldCount( STRUCT_FIELD &field )
{
   char *end = nullptr;

   if( !is( TOK_NUM ) )
   {
      fail( "STRUCT array size must be a constant integer" );
      return false;
   }

   errno = 0;
   field.arrayCount = std::strtoull( value(), &end, 10 );

   if( errno != 0 || end == value() || *end != '\0' || !validCount( field.arrayCount ) )
   {
      fail( "STRUCT array size must be a positive integer" );
      return false;
   }

   ++m_pos;

   if( !match( TOK_RBRACKET ) )
   {
      fail( "expected ]" );
      return false;
   }

   return true;
}

/* name[ N ] AS type */
bool PARSER::parseStructField( const STRUCT_DECL &structure, STRUCT_FIELD &field )
{
   std::string key;

   if( !is( TOK_IDENT ) )
   {
      fail( "expected a STRUCT field or ENDSTRUCT" );
      return false;
   }

   field.line = m_tokens.items[m_pos].line;
   field.name = value();
   key = upperName( field.name.c_str() );
   ++m_pos;

   if( isDottedWord( key ) )
   {
      fail( "STRUCT field name conflicts with the operator .AND. or .OR." );
      return false;
   }

   for( const STRUCT_FIELD &previous : structure.fields )
   {
      if( upperName( previous.name.c_str() ) == key )
      {
         fail( "duplicate STRUCT field" );
         return false;
      }
   }

   if( match( TOK_LBRACKET ) && !parseFieldCount( field ) )
      return false;

   /* name[ N ] AS CHAR is a text, as char[ N ] in C; name AS CHAR is one byte, kept as UINT8 */
   if( is( TOK_AS ) && peek( 1 ) == TOK_IDENT && upperName( value( 1 ) ) == "CHAR" )
   {
      m_pos += 2;
      m_hasTypeAnnotations = true;
      field.type = DECL_TYPE::UINT8;
      field.text = field.arrayCount != 0;
      return expectLineEnd( "expected end of line after a STRUCT field" );
   }

   if( !is( TOK_AS ) || !parseType( field.type, &field.typeName ) )
   {
      fail( "STRUCT field requires a type after AS" );
      return false;
   }

   return expectLineEnd( "expected end of line after a STRUCT field" );
}

/* STRUCT Name ... ENDSTRUCT: fields of any type after AS, laid out as in C */
bool PARSER::parseStruct( PROGRAM &program )
{
   STRUCT_DECL structure;

   structure.line = m_tokens.items[m_pos].line;
   ++m_pos;

   if( !is( TOK_IDENT ) )
   {
      fail( "STRUCT requires a name" );
      return false;
   }

   structure.name = upperName( value() );
   ++m_pos;

   if( m_structTypes.count( structure.name ) || m_enums.count( structure.name ) )
   {
      fail( "duplicate STRUCT name" );
      return false;
   }

   /* One name is one type: AS Name would otherwise pick the STRUCT without a word */
   if( m_classTypes.count( structure.name ) || m_callbackTypes.count( structure.name ) )
   {
      fail( "STRUCT name conflicts with a class or CALLBACK" );
      return false;
   }

   if( !expectLineEnd( "expected end of line after STRUCT" ) )
      return false;

   skipLines();

   while( !is( TOK_EOF ) && !at( "ENDSTRUCT" ) )
   {
      STRUCT_FIELD field;

      if( match( TOK_EOL ) )
         continue;

      if( !parseStructField( structure, field ) )
         return false;

      structure.fields.push_back( std::move( field ) );
      skipLines();
   }

   if( !expect( "ENDSTRUCT" ) )
      return false;

   if( structure.fields.empty() )
   {
      fail( "STRUCT must contain at least one field" );
      return false;
   }

   if( !expectLineEnd( "expected end of line after ENDSTRUCT" ) )
      return false;

   m_structTypes.insert( structure.name );
   program.structs.push_back( std::move( structure ) );

   return true;
}

/* ---------------------------------------------------------------------------------------------
   Program
   --------------------------------------------------------------------------------------------- */

bool PARSER::parseDll( PROGRAM &program )
{
   DLL_FUNCTION function;

   if( !parseDllFunction( function ) )
      return false;

   program.dllFunctions.push_back( std::move( function ) );

   return true;
}

/* REQUEST, FIELD and STATIC variables at module level */
bool PARSER::parseModuleDeclaration( PROGRAM &program )
{
   STMT statement;
   bool ok;

   statement.line = m_tokens.items[m_pos].line;

   if( is( TOK_REQUEST ) )
      ok = parseRequest( statement );
   else if( is( TOK_FIELD ) )
      ok = parseFieldDeclaration( statement );
   else
      ok = parseStatic( statement );

   if( !ok )
      return false;

   program.statements.push_back( std::move( statement ) );
   skipLines();

   return true;
}

bool PARSER::parseModuleFunction( PROGRAM &program, bool isStatic, PROC_ROLE role )
{
   FUNCTION function;

   if( !parseFunction( function, isStatic ) )
      return false;

   function.role = role;

   if( role == PROC_ROLE::EXIT && !function.params.empty() )
   {
      fail( "EXIT PROCEDURE takes no parameters" );
      return false;
   }

   program.functions.push_back( std::move( function ) );

   return true;
}

/* Code outside functions is kept here and rejected by the semantic pass */
bool PARSER::parseModuleStatement( PROGRAM &program )
{
   STMT statement;

   if( !parseStatement( statement ) )
      return false;

   program.statements.push_back( std::move( statement ) );

   if( !expectLineEnd( "expected end of line" ) )
      return false;

   skipLines();

   return true;
}

/* STATIC FUNCTION and STATIC PROCEDURE are file-local functions; STATIC name is a file-scope variable */
bool PARSER::parseModuleItem( PROGRAM &program )
{
   const bool isStatic = at( "STATIC" ) && peek( 1 ) != TOK_EOF && isFunctionWord( value( 1 ) );
   PROC_ROLE role = PROC_ROLE::NORMAL;

   if( !isStatic && lateDeclaration() )
      return parseModuleDeclaration( program );

   if( isStatic )
      ++m_pos;

   if( at( "INIT" ) || at( "EXIT" ) )
   {
      role = IIF( at( "INIT" ), PROC_ROLE::INIT, PROC_ROLE::EXIT );
      ++m_pos;

      if( !at( "PROCEDURE" ) )
      {
         fail( "INIT/EXIT requires PROCEDURE" );
         return false;
      }
   }

   if( at( "FUNCTION" ) || at( "PROCEDURE" ) || atMethodWord() )
      return parseModuleFunction( program, isStatic, role );

   return parseModuleStatement( program );
}

/* One declaration at module level */
bool PARSER::parseTopLevel( PROGRAM &program )
{
   bool ok;

   if( atCallback() )
      ok = parseCallback( program );
   else if( atDllFunction() )
      ok = parseDll( program );
   else if( at( "ENUM" ) )
      ok = parseEnum();
   else if( at( "STRUCT" ) )
      ok = parseStruct( program );
   else if( at( "CREATE" ) && peek( 1 ) != TOK_EOF && upperName( value( 1 ) ) == "CLASS" )
      ok = parseClass( program );
   else if( is( TOK_ANNOUNCE ) )
      ok = parseAnnounce( program );
   else
      return parseModuleItem( program );

   if( ok )
      skipLines();

   return ok;
}

/* The handler may not share its name with another member; its METHOD body becomes the ONERROR function */
void PARSER::onErrorHandler( PROGRAM &program, const CLASS_DECL &cls, const CLASS_MEMBER &member )
{
   for( const CLASS_MEMBER &other : cls.members )
   {
      if( other.kind != "ONERROR" && other.name == member.name )
      {
         m_error = "ON ERROR handler name conflicts with class member: " + cls.name + ":" + member.name;
         m_diagnostics.push_back( { cls.line, 0, m_error } );
         break;
      }
   }

   for( FUNCTION &function : program.functions )
   {
      if( function.className != cls.name || function.methodName != member.name || function.methodKind != "METHOD" )
         continue;

      function.methodKind = "ONERROR";
      function.name = "__XDEV_" + cls.name + "_ONERROR_" + member.name;
   }
}

void PARSER::onErrorHandlers( PROGRAM &program )
{
   for( const CLASS_DECL &cls : program.classes )
   {
      for( const CLASS_MEMBER &member : cls.members )
      {
         if( member.kind == "ONERROR" )
            onErrorHandler( program, cls, member );
      }
   }
}

/* The program: declarations, functions, module STATIC, FIELD and REQUEST */
bool PARSER::parse( PROGRAM &program, std::string &error )
{
   skipLines();

   while( !is( TOK_EOF ) )
   {
      const int start = m_pos;

      if( parseTopLevel( program ) )
         continue;

      if( !recover( start ) )
         break;

      /* The rest of a broken declaration is skipped up to the next line that starts a routine */
      while( !is( TOK_EOF ) && !atRoutineStart() )
      {
         while( !is( TOK_EOF ) && !is( TOK_EOL ) )
            ++m_pos;

         skipLines();
      }
   }

   if( m_diagnostics.empty() )
      onErrorHandlers( program );

   if( m_diagnostics.empty() )
      bindFields( program );

   program.hasTypeAnnotations = m_hasTypeAnnotations;
   error = IIF( m_diagnostics.empty(), std::string(), m_diagnostics[0].message );

   return m_diagnostics.empty();
}
