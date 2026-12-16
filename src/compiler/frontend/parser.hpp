/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: parser.hpp
 *
 */

#ifndef PARSER_HPP
#define PARSER_HPP

#include "ast.hpp"
#include "lexer.h"

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

using FIELD_MAP = std::unordered_map<std::string, std::string>;
using NAME_TABLE = std::unordered_set<std::string>;

/* An error of the parser: line and column of the token in the preprocessed text */
struct DIAGNOSTIC
{
   int line;
   int column;
   std::string message;
};

class PARSER
{
public:
   explicit PARSER( const TOKLIST &tokens );
   bool parse( PROGRAM &program, std::string &error );
   void addClassType( const std::string &name );
   const std::vector<DIAGNOSTIC> &diagnostics() const;

private:
   /* FOR EACH: the hidden locals of the function and the loop variables open now */
   struct ENUM_VAR
   {
      std::string name;
      std::string base;
      std::string pos;
      std::string turn;
      std::string count;
      bool descend = false;
      std::string target; /* IN @target: the variable that gets the base back at the end of the loop */
      std::string linked; /* .F. after enumBase( x ): the variable keeps the old base */
   };

   /* FOR EACH: one loop variable and its expression */
   struct EACH_PAIR
   {
      std::string var;
      EXPR_PTR expr;
      bool byReference = false;
      ENUM_VAR hidden;
   };

   /* FOR EACH: the loop being built */
   struct EACH
   {
      std::vector<EACH_PAIR> pairs;
      std::string tag;
      std::string turn;
      std::string count;
      std::string live; /* .T. while the variables hold the elements of the turn */
      std::string broken; /* .T. after a BREAK in the loop */
      std::string error; /* the value of that BREAK */
      bool descend = false;
      int line = 0;
   };

   /* CREATE CLASS: the class being built */
   struct CLASS_BUILD
   {
      CLASS_DECL cls;
      FUNCTION initializer;
      uint32_t scope = 0;
      std::unordered_set<std::string> messages;
      std::unordered_set<std::string> publicMessages;
   };

   const TOKLIST &m_tokens;
   int m_pos = 0;
   int m_loopDepth = 0;
   int m_switchDepth = 0;
   bool m_inProcedure = false;
   bool m_inMethod = false;
   bool m_hasTypeAnnotations = false;
   bool m_announced = false; /* a .prg file has one module name */
   std::string m_error;
   std::vector<DIAGNOSTIC> m_diagnostics;
   std::unordered_map<std::string, int64_t> m_enums;
   std::unordered_set<std::string> m_tags;
   std::unordered_set<std::string> m_names;
   std::unordered_set<std::string> m_structTypes;
   std::unordered_set<std::string> m_classTypes;
   std::unordered_set<std::string> m_callbackTypes;
   std::vector<std::string> m_enumLocals;
   std::vector<ENUM_VAR> m_enumVars;
   std::vector<const EACH *> m_eachLoops; /* the FOR EACH loops open now, RETURN ends all of them */
   int m_enumCount = 0;

   /* ---------------------------------------------------------------------------------------------
      Parser state
      --------------------------------------------------------------------------------------------- */

   bool is( TOKTYPE type ) const;
   TOKTYPE peek( int offset ) const;
   const char *value( int offset = 0 ) const;
   bool isMemberName() const;
   bool match( TOKTYPE type );
   bool at( const char *value ) const;
   bool atBinaryOperatorToken() const;
   void fail( const char *message );
   bool recover( int start );
   bool atRoutineStart() const;
   void skipLines();
   bool expect( const char *value );
   bool namedType( const std::string &name, DECL_TYPE &type ) const;
   bool parseType( DECL_TYPE &type, std::string *typeName = nullptr );
   bool acceptType();

   /* ---------------------------------------------------------------------------------------------
      Expressions
      --------------------------------------------------------------------------------------------- */

   EXPR_PTR makeUpdate( UPDATE_OP op, UPDATE_MODE mode, EXPR_PTR target );
   EXPR_PTR makeAssignment( ASSIGN_OP op, EXPR_PTR target, EXPR_PTR value );
   EXPR_PTR parseFunctionAddress();
   EXPR_PTR parseNumber();
   EXPR_PTR parseGroup( int line );
   EXPR_PTR parseHash( EXPR_PTR key, int line );
   EXPR_PTR parseArray( EXPR_PTR first );
   EXPR_PTR parseBrace( int line );
   EXPR_PTR parseIif();
   EXPR_PTR parseName();
   EXPR_PTR parsePrimary();
   bool parseBlockParams( EXPR &block );
   bool parseExpressionList( std::vector<EXPR_PTR> &list );
   EXPR_PTR parseCodeBlock();
   bool atFunctionAddress() const;
   bool atDot() const;
   bool atPostfix() const;
   EXPR_PTR parseDotField( EXPR_PTR expr );
   EXPR_PTR parseAliased( EXPR_PTR expr );
   EXPR_PTR parseReference();
   bool parseCast( EXPR &call, bool byReference );
   bool parseArguments( EXPR &call );
   EXPR_PTR parseCall( EXPR_PTR expr );
   EXPR_PTR parseIndex( EXPR_PTR expr );
   EXPR_PTR parseEnumMessage( const EXPR &receiver, EXPR_PTR property );
   bool parseMessageArguments( EXPR &send );
   EXPR_PTR parseSend( EXPR_PTR expr );
   EXPR_PTR parsePostfix();
   EXPR_PTR parseUnary();
   EXPR_PTR parseBinary( int minPrecedence );
   bool matchAssignOperator( ASSIGN_OP &op );
   EXPR_PTR parseAssignment();
   EXPR_PTR parseExpression();

   /* ---------------------------------------------------------------------------------------------
      Statements
      --------------------------------------------------------------------------------------------- */

   bool atAny( const std::vector<std::string> &words ) const;
   bool expectLineEnd( const char *message );
   bool parseBlock( std::vector<STMT> &out, const std::vector<std::string> &stopWords );
   bool parseIf( STMT &statement );
   bool parseWhile( STMT &statement );
   bool parseOtherwise( STMT &statement, const std::vector<std::string> &stopWords );
   bool parseDoCase( STMT &statement );
   bool switchLabel( const STMT &statement, EXPR &label );
   bool parseSwitchBody( STMT &statement );
   bool parseSwitch( STMT &statement );

   /* ---------------------------------------------------------------------------------------------
      FOR EACH
      --------------------------------------------------------------------------------------------- */

   std::string eachHidden( const EACH &each, const std::string &suffix );
   bool parseEachSource( EACH_PAIR &pair, int line );
   bool parseEachHead( EACH &each );
   void eachNames( EACH &each );
   STMT eachAssign( const std::string &target, EXPR_PTR value, int line );
   std::vector<STMT> eachPutBack( const EACH &each ) const;
   void eachPrologue( EACH &each, STMT &statement );
   STMT eachLoop( EACH &each, std::vector<STMT> &body );
   STMT eachSequence( const EACH &each, STMT loop );
   void eachEpilogue( const EACH &each, STMT &statement );
   STMT eachBreak( const EACH &each );
   bool parseForEach( STMT &statement );
   const ENUM_VAR *findEnumVar( const std::string &name ) const;
   EXPR_PTR enumSetIndex( const ENUM_VAR &var, const EXPR &receiver, EXPR_PTR argument ) const;
   EXPR_PTR enumLinkTarget( const ENUM_VAR &var, const EXPR &receiver, EXPR_PTR expr );
   EXPR_PTR enumSetBase( const ENUM_VAR &var, const EXPR &receiver, EXPR_PTR argument );
   EXPR_PTR enumProperty( const ENUM_VAR &var, const EXPR &receiver, const std::string &key ) const;
   EXPR_PTR enumMessage( const EXPR &receiver, const char *message, EXPR_PTR argument = nullptr );

   /* ---------------------------------------------------------------------------------------------
      FOR, LOCAL, STATIC, FIELD
      --------------------------------------------------------------------------------------------- */

   bool parseFor( STMT &statement );
   bool parseDeclaration( LOCAL_DECL &decl, const char *missing );
   bool parseLocal( STMT &statement );
   bool parseArrayDimensions( LOCAL_DECL &decl );
   bool constantArgs( const EXPR &expr ) const;
   bool isConstantExpr( const EXPR &expr ) const;
   bool parseStaticInit( LOCAL_DECL &decl );
   bool parseStatic( STMT &statement );
   bool parseRequest( STMT &statement );
   bool parseAnnounce( PROGRAM &program );
   bool parseFieldDeclaration( STMT &statement );

   /* ---------------------------------------------------------------------------------------------
      FIELD binding
      --------------------------------------------------------------------------------------------- */

   bool fieldDeclarations( const std::vector<STMT> &body, FIELD_MAP &fields, NAME_TABLE &declared );
   bool fieldCollision( const NAME_TABLE &declared, const NAME_TABLE &names );
   bool bindExpr( EXPR &expr, const FIELD_MAP &fields, const NAME_TABLE &shadow, bool areaContext );
   bool bindBody( std::vector<STMT> &body, const FIELD_MAP &fields, const NAME_TABLE &shadow );
   bool bindFunctionFields( FUNCTION &function, const FIELD_MAP &moduleFields, const NAME_TABLE &statics );
   bool bindFields( PROGRAM &program );

   /* ---------------------------------------------------------------------------------------------
      Statement
      --------------------------------------------------------------------------------------------- */

   bool parseRecover( STMT &statement );
   bool parseSequence( STMT &statement );
   bool parseBreak( STMT &statement );
   bool parseExitLoop( STMT &statement );
   bool parseReturn( STMT &statement );
   bool parseDo( STMT &statement );
   bool parseExpressionStatement( STMT &statement );
   const char *misplacedWord() const;
   bool parseStatement( STMT &statement );

   /* ---------------------------------------------------------------------------------------------
      Functions
      --------------------------------------------------------------------------------------------- */

   bool nameTaken( const std::string &upper ) const;
   bool parseResult( std::optional<DECL_TYPE> &result, std::string &typeName );
   bool atCallback() const;
   bool parseCallbackParams( CALLBACK_DECL &callback );
   bool parseCallback( PROGRAM &program );
   bool atDllFunction() const;
   bool atEllipsis() const;
   bool parseDllParams( DLL_FUNCTION &function );
   bool parseDllLibrary( DLL_FUNCTION &function );
   bool parseDllFunction( DLL_FUNCTION &function );
   bool atMethodWord() const;
   bool atFunctionEnd() const;
   bool parseParams( FUNCTION &function );
   bool methodClass( FUNCTION &function );
   const char *lateDeclaration() const;
   bool parseBodyStatement( FUNCTION &function, bool &sawExecutable );
   void eachLocals( FUNCTION &function );
   bool parseFunctionBody( FUNCTION &function, bool method );
   bool parseFunction( FUNCTION &function, bool isStatic );

   /* ---------------------------------------------------------------------------------------------
      Classes
      --------------------------------------------------------------------------------------------- */

   bool parseClassHead( CLASS_DECL &cls, const PROGRAM &program );
   bool parseMemberName( CLASS_BUILD &build, CLASS_MEMBER &member );
   bool parseData( CLASS_BUILD &build, CLASS_MEMBER &member, PROGRAM &program );
   bool parseMemberParams( CLASS_MEMBER &member );
   bool parseOperator( CLASS_BUILD &build, CLASS_MEMBER &member );
   bool parseDelegate( CLASS_MEMBER &member );
   bool parseModifiers( CLASS_MEMBER &member );
   bool parseMember( CLASS_BUILD &build, CLASS_MEMBER &member, PROGRAM &program );
   bool parseClassLine( CLASS_BUILD &build, PROGRAM &program );
   bool parseClass( PROGRAM &program );

   /* ---------------------------------------------------------------------------------------------
      ENUM and STRUCT
      --------------------------------------------------------------------------------------------- */

   bool bindName( const std::string &name );
   bool enumBinary( const std::string &op, int64_t left, int64_t right, int64_t &value );
   bool enumValue( const EXPR &expr, int64_t &value );
   bool parseEnumConstant( int64_t &number, bool first );
   bool parseEnum();
   bool parseFieldCount( STRUCT_FIELD &field );
   bool parseStructField( const STRUCT_DECL &structure, STRUCT_FIELD &field );
   bool parseStruct( PROGRAM &program );

   /* ---------------------------------------------------------------------------------------------
      Program
      --------------------------------------------------------------------------------------------- */

   bool parseDll( PROGRAM &program );
   bool parseModuleDeclaration( PROGRAM &program );
   bool parseModuleFunction( PROGRAM &program, bool isStatic, PROC_ROLE role );
   bool parseModuleStatement( PROGRAM &program );
   bool parseModuleItem( PROGRAM &program );
   bool parseTopLevel( PROGRAM &program );
   void onErrorHandler( PROGRAM &program, const CLASS_DECL &cls, const CLASS_MEMBER &member );
   void onErrorHandlers( PROGRAM &program );
};

#endif /* PARSER_HPP */
