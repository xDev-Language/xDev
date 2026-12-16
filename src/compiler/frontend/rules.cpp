/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: rules.cpp
 *
 */

#include "internal.h"

#include "internal.hpp"

#include <algorithm>
#include <cctype>

/* Kinds of rule items: a token, a clause in [ ], the match markers and the result markers */
enum
{
   RULE_LITERAL,
   RULE_CLAUSE,
   RULE_REGULAR,
   RULE_LIST,
   RULE_RESTRICTED,
   RULE_WILD,
   RULE_EXTENDED,
   RULE_DUMB,
   RULE_NORMAL,
   RULE_SMART,
   RULE_BLOCK,
   RULE_LOGIC
};

/* Values of the markers: one token list for each time a marker matched */
using RULE_VALUES = std::vector<std::vector<PP_TOKENS>>;

/* Operators between two operands */
static const char *const binaryOperators[] = {
   "+", "-", "*", "/", "%", "^", "**", "=", "==", "!=", "<>", "<", "<=", ">", ">=", "$", ":=", "+=", "-=",
   "*=", "/=", "%=", "^=", "->", ":", ".AND.", ".OR."
};

/* Operators before an operand. The two characters :: come as two tokens */
static const char *const prefixOperators[] = { "-", "+", "!", "++", "--", "@", ":", ".NOT." };

/* ---------------------------------------------------------------------------------------------
   Tokens
   --------------------------------------------------------------------------------------------- */

/* word is the beginning of keyword, letter case ignored */
static bool startsKeyword( const std::string &word, const std::string &keyword )
{
   if( word.size() > keyword.size() )
      return false;

   for( size_t i = 0; i < word.size(); ++i )
   {
      if( std::toupper( ( unsigned char )word[i] ) != std::toupper( ( unsigned char )keyword[i] ) )
         return false;
   }

   return true;
}

/* Equal texts, letter case ignored */
static bool sameText( const std::string &left, const std::string &right )
{
   return left.size() == right.size() && startsKeyword( left, right );
}

static bool binaryOperator( const std::string &text )
{
   for( const char *op : binaryOperators )
   {
      if( sameText( text, op ) )
         return true;
   }

   return false;
}

static bool prefixOperator( const std::string &text )
{
   for( const char *op : prefixOperators )
   {
      if( sameText( text, op ) )
         return true;
   }

   return false;
}

/* A "..." or '...' literal */
static bool plainString( const PP_TOKEN &token )
{
   return token.text.size() >= 2 && ( token.text[0] == '"' || token.text[0] == '\'' );
}

/* Any string literal, also e"..." */
static bool stringToken( const PP_TOKEN &token )
{
   const std::string &text = token.text;

   if( plainString( token ) )
      return true;

   return text.size() >= 3 && ( text[0] == 'e' || text[0] == 'E' ) && ( text[1] == '"' || text[1] == '\'' );
}

/* A word between dots, for example .AND. or the field .name of a structure */
static bool dottedToken( const PP_TOKEN &token )
{
   const std::string &text = token.text;

   return text.size() >= 2 && text[0] == '.' && ( std::isalpha( ( unsigned char )text[1] ) || text[1] == '_' );
}

/* A name, a number, a string, .T. or .F. */
static bool operandToken( const PP_TOKEN &token )
{
   const std::string &text = token.text;

   if( token.identifier || stringToken( token ) || std::isdigit( ( unsigned char )text[0] ) )
      return true;

   if( text.size() >= 2 && text[0] == '.' && std::isdigit( ( unsigned char )text[1] ) )
      return true;

   return sameText( text, ".T." ) || sameText( text, ".F." );
}

/* The closing bracket of an opening one, 0 for other tokens */
static char closingBracket( const std::string &text )
{
   if( text == "(" )
      return ')';

   if( text == "[" )
      return ']';

   if( text == "{" )
      return '}';

   return 0;
}

static bool closingToken( const std::string &text )
{
   return text == ")" || text == "]" || text == "}";
}

/* A token of the input against a token of the pattern. A word may be shortened to 4 letters unless exact */
static bool sameToken( const PP_TOKEN &pattern, const PP_TOKEN &token, bool exact )
{
   if( plainString( pattern ) && plainString( token ) )
      return pattern.text.compare( 1, pattern.text.size() - 2, token.text, 1, token.text.size() - 2 ) == 0;

   if( pattern.text.size() == token.text.size() )
      return startsKeyword( token.text, pattern.text );

   if( exact || !pattern.identifier || !token.identifier || token.text.size() < 4 )
      return false;

   return startsKeyword( token.text, pattern.text );
}

/* The tokens as they were written: the blanks between them are kept */
static std::string sourceText( const PP_TOKENS &tokens )
{
   std::string text;

   for( const PP_TOKEN &token : tokens )
   {
      if( !text.empty() && !token.attached )
         text.append( ( size_t )std::max( token.spaces, 1 ), ' ' );

      text += token.text;
   }

   return text;
}

/* A string literal with the text: "..." or '...', and e"..." when the text has both quotes */
static std::string quotedText( const std::string &text )
{
   std::string result = "e\"";

   if( text.find( '"' ) == std::string::npos )
      return '"' + text + '"';

   if( text.find( '\'' ) == std::string::npos )
      return '\'' + text + '\'';

   for( char ch : text )
   {
      if( ch == '"' || ch == '\\' )
         result += '\\';

      result += ch;
   }

   return result + '"';
}

/* The parts of a value between the commas that stand outside brackets */
static std::vector<PP_TOKENS> valueParts( const PP_TOKENS &value )
{
   std::vector<PP_TOKENS> parts( 1 );
   int nesting = 0;

   for( const PP_TOKEN &token : value )
   {
      if( closingBracket( token.text ) )
         ++nesting;
      else if( closingToken( token.text ) )
         --nesting;

      if( nesting == 0 && token.text == "," )
         parts.emplace_back();
      else
         parts.back().push_back( token );
   }

   return parts;
}

/* ---------------------------------------------------------------------------------------------
   Matching
   --------------------------------------------------------------------------------------------- */

namespace
{

/* One attempt to match the pattern of a rule at a place of a statement */
class RULE_MATCH
{
private:
   const PP_RULE &m_rule;
   const PP_TOKENS &m_tokens;

   /* Index after the bracket group opened at i, or npos when it is not closed */
   size_t groupEnd( size_t i ) const
   {
      std::vector<char> nesting;

      for( ; i < m_tokens.size(); ++i )
      {
         const std::string &text = m_tokens[i].text;

         if( closingBracket( text ) )
            nesting.push_back( closingBracket( text ) );
         else if( closingToken( text ) )
         {
            if( nesting.back() != text[0] )
               return std::string::npos;

            nesting.pop_back();

            if( nesting.empty() )
               return i + 1;
         }
      }

      return std::string::npos;
   }

   /* Index after the expression that starts at i, or i when there is none. stop is the pattern token
      after the marker: it ends a complete expression */
   size_t expressionEnd( size_t i, const PP_TOKEN *stop ) const
   {
      size_t end = i;
      bool operand = false;

      while( i < m_tokens.size() )
      {
         const PP_TOKEN &token = m_tokens[i];
         const std::string &text = token.text;

         if( !operand )
         {
            if( text == "(" || text == "{" )
            {
               i = groupEnd( i );
               operand = true;
            }
            else if( operandToken( token ) )
            {
               ++i;
               operand = true;
            }
            else if( prefixOperator( text ) )
               ++i;
            else
               break;
         }
         else if( stop != nullptr && sameToken( *stop, token, m_rule.exact ) )
            break;
         else if( text == "(" || text == "[" )
            i = groupEnd( i );
         else if( text == "++" || text == "--" )
            ++i;
         else if( binaryOperator( text ) )
         {
            ++i;
            operand = false;
         }
         else if( dottedToken( token ) && !operandToken( token ) )
         {
            /* A field of a structure: a.b is a and .b, a.b.c is a, .b. and c */
            ++i;
            operand = text.back() != '.';
         }
         else
            break;

         if( i == std::string::npos )
            break;

         if( operand )
            end = i;
      }

      return end;
   }

   /* Expressions separated by commas. An element may be empty */
   size_t listEnd( size_t pos, const PP_TOKEN *stop ) const
   {
      size_t end = expressionEnd( pos, stop );

      while( end < m_tokens.size() && m_tokens[end].text == "," )
         end = expressionEnd( end + 1, stop );

      return end;
   }

   /* Index after the words of a restricted marker found at pos, or pos */
   size_t wordsEnd( const PP_RULE_ITEM &item, size_t pos ) const
   {
      for( const PP_TOKENS &word : item.words )
      {
         size_t count = 0;

         while( count < word.size() && pos + count < m_tokens.size() &&
                sameToken( word[count], m_tokens[pos + count], m_rule.exact ) )
            ++count;

         if( count == word.size() )
            return pos + count;
      }

      return pos;
   }

   /* An expression in ( ) or a string. Other text, for example a file name, ends at the first blank
      or comma */
   size_t extendedEnd( size_t pos, const PP_TOKEN *stop ) const
   {
      size_t end = pos + 1;

      if( pos == m_tokens.size() )
         return pos;

      if( m_tokens[pos].text == "(" || stringToken( m_tokens[pos] ) )
         return expressionEnd( pos, stop );

      while( end < m_tokens.size() && m_tokens[end].attached && m_tokens[end].text != "," )
         ++end;

      return end;
   }

   /* One item of the pattern that is not a clause */
   bool single( const PP_RULE_ITEM &item, size_t &pos, const PP_TOKEN *stop )
   {
      size_t end = pos;

      switch( item.kind )
      {
         case RULE_LITERAL:
            if( pos == m_tokens.size() || !sameToken( item.token, m_tokens[pos], m_rule.exact ) )
               return false;

            ++pos;
            return true;

         case RULE_REGULAR:
            end = expressionEnd( pos, stop );
            break;

         case RULE_LIST:
            end = listEnd( pos, stop );
            break;

         case RULE_RESTRICTED:
            end = wordsEnd( item, pos );
            break;

         case RULE_EXTENDED:
            end = extendedEnd( pos, stop );
            break;

         case RULE_WILD:
            values[item.marker].emplace_back( m_tokens.begin() + pos, m_tokens.end() );
            pos = m_tokens.size();
            return true;
      }

      if( end == pos )
         return false;

      values[item.marker].emplace_back( m_tokens.begin() + pos, m_tokens.begin() + end );
      pos = end;

      return true;
   }

   /* One clause. After a failure the marker values are as before */
   bool clause( const std::vector<PP_RULE_ITEM> &items, size_t &pos )
   {
      const PP_RULE_ITEM &first = items.front();
      std::vector<size_t> counts;
      size_t end = pos;

      if( first.kind == RULE_LITERAL )
      {
         if( pos == m_tokens.size() || !sameToken( first.token, m_tokens[pos], m_rule.exact ) )
            return false;
      }

      for( const std::vector<PP_TOKENS> &value : values )
         counts.push_back( value.size() );

      if( sequence( items, end ) && end > pos )
      {
         pos = end;
         return true;
      }

      for( size_t i = 0; i < values.size(); ++i )
         values[i].resize( counts[i] );

      return false;
   }

   /* A clause that starts with a word */
   static bool keywordClause( const PP_RULE_ITEM &item )
   {
      const int kind = item.clause.front().kind;

      return kind == RULE_LITERAL || kind == RULE_RESTRICTED;
   }

   /* Clauses that stand side by side: each may match many times, in any order. A clause that starts
      with a word is tried before a clause that starts with an expression */
   void clauses( const std::vector<PP_RULE_ITEM> &items, size_t first, size_t last, size_t &pos )
   {
      bool matched = true;

      while( matched )
      {
         matched = false;

         for( int pass = 0; pass < 2 && !matched; ++pass )
         {
            for( size_t i = first; i < last && !matched; ++i )
            {
               if( keywordClause( items[i] ) == ( pass == 0 ) )
                  matched = clause( items[i].clause, pos );
            }
         }
      }
   }

public:
   RULE_VALUES values;

   RULE_MATCH( const PP_RULE &rule, const PP_TOKENS &tokens )
      : m_rule( rule ), m_tokens( tokens ), values( rule.markers.size() )
   {
   }

   /* The items in order from pos. pos moves past the matched tokens */
   bool sequence( const std::vector<PP_RULE_ITEM> &items, size_t &pos )
   {
      size_t i = 0;

      while( i < items.size() )
      {
         const PP_TOKEN *stop = nullptr;
         size_t last = i;

         while( last < items.size() && items[last].kind == RULE_CLAUSE )
            ++last;

         if( last > i )
         {
            clauses( items, i, last, pos );
            i = last;
            continue;
         }

         if( i + 1 < items.size() && items[i + 1].kind == RULE_LITERAL )
            stop = &items[i + 1].token;

         if( !single( items[i], pos, stop ) )
            return false;

         ++i;
      }

      return true;
   }
};

/* ---------------------------------------------------------------------------------------------
   Result
   --------------------------------------------------------------------------------------------- */

/* Builds the text that replaces a matched rule. New tokens get the place of origin */
class RULE_RESULT
{
private:
   const RULE_VALUES &m_values;
   const PP_TOKEN &m_origin;
   bool m_afterValue = false;

   /* A token made by the rule. first is set for the first token of a marker */
   void addToken( const std::string &text, bool attached, bool first )
   {
      PP_TOKEN token = { text, false, attached, {} };

      if( first )
         token.attached = attached && !tokens.empty() && openingText( tokens.back().text );

      token.line = m_origin.line;
      token.column = m_origin.column;
      token.spaces = IIF( token.attached, 0, 1 );
      tokens.push_back( token );
   }

   /* After ( [ { @ and a comma the text of a marker may stand without a blank */
   static bool openingText( const std::string &text )
   {
      return closingBracket( text ) != 0 || text == "," || text == "@";
   }

   /* The tokens of a value, as they were matched */
   void addValue( const PP_TOKENS &value, bool attached )
   {
      const size_t first = tokens.size();

      if( value.empty() )
         return;

      attached = attached && first > 0 && openingText( tokens[first - 1].text );
      tokens.insert( tokens.end(), value.begin(), value.end() );
      tokens[first].attached = attached;
      tokens[first].spaces = IIF( attached, 0, 1 );
   }

   /* One element of a value as a string or as a code block */
   void addPart( const PP_RULE_ITEM &item, const PP_TOKENS &part, bool attached )
   {
      const bool block = part.size() > 1 && part[0].text == "{" && part[1].text == "|";

      if( item.kind == RULE_NORMAL )
         addToken( quotedText( sourceText( part ) ), attached, true );
      else if( item.kind == RULE_SMART && part[0].text != "(" && !stringToken( part[0] ) )
         addToken( quotedText( sourceText( part ) ), attached, true );
      else if( item.kind == RULE_SMART || block )
         addValue( part, attached );
      else
      {
         addToken( "{", attached, true );
         addToken( "|", true, false );
         addToken( "|", true, false );
         addValue( part, false );
         addToken( "}", false, false );
      }
   }

   /* A result marker. value is null when its match marker did not match */
   void addMarker( const PP_RULE_ITEM &item, const PP_TOKENS *value )
   {
      const bool attached = item.token.attached;
      std::vector<PP_TOKENS> parts;

      if( item.kind == RULE_LOGIC )
         addToken( IIF( value != nullptr, ".T.", ".F." ), attached, true );
      else if( item.kind == RULE_DUMB && value == nullptr )
         addToken( "\"\"", attached, true );
      else if( item.kind == RULE_DUMB )
         addToken( quotedText( sourceText( *value ) ), attached, true );
      else if( value == nullptr )
         return;
      else if( item.kind == RULE_REGULAR )
         addValue( *value, attached );
      else
      {
         parts = valueParts( *value );

         for( size_t i = 0; i < parts.size(); ++i )
         {
            if( i > 0 )
               addToken( ",", true, false );

            if( !parts[i].empty() )
               addPart( item, parts[i], attached && i == 0 );
         }
      }

      m_afterValue = true;
   }

   /* A token of the rule. After a marker only a comma and a closing bracket stay attached */
   void addLiteral( const PP_TOKEN &literal )
   {
      PP_TOKEN token = literal;

      if( m_afterValue && token.text != "," && !closingToken( token.text ) )
         token.attached = false;

      token.line = m_origin.line;
      token.column = m_origin.column;
      token.spaces = IIF( token.attached, 0, 1 );
      tokens.push_back( token );
      m_afterValue = false;
   }

   /* instance selects one of the values of a marker that matched many times */
   void addItem( const PP_RULE_ITEM &item, size_t instance )
   {
      if( item.kind == RULE_LITERAL )
         addLiteral( item.token );
      else if( instance < m_values[item.marker].size() )
         addMarker( item, &m_values[item.marker][instance] );
      else
         addMarker( item, nullptr );
   }

   /* A clause in [ ] is repeated for each value of its markers */
   void addClause( const std::vector<PP_RULE_ITEM> &items )
   {
      size_t count = 0;

      for( const PP_RULE_ITEM &item : items )
      {
         if( item.kind != RULE_LITERAL )
            count = std::max( count, m_values[item.marker].size() );
      }

      for( size_t instance = 0; instance < count; ++instance )
      {
         for( const PP_RULE_ITEM &item : items )
            addItem( item, instance );
      }
   }

public:
   PP_TOKENS tokens;

   /* Outside a clause a marker that matched many times gives its last value */
   RULE_RESULT( const PP_RULE &rule, const RULE_VALUES &values, const PP_TOKEN &origin )
      : m_values( values ), m_origin( origin )
   {
      for( const PP_RULE_ITEM &item : rule.result )
      {
         if( item.kind == RULE_CLAUSE )
            addClause( item.clause );
         else if( item.kind == RULE_LITERAL || values[item.marker].empty() )
            addItem( item, 0 );
         else
            addItem( item, values[item.marker].size() - 1 );
      }
   }
};

/* ---------------------------------------------------------------------------------------------
   Reading a rule
   --------------------------------------------------------------------------------------------- */

/* Reads the pattern and the result of a rule from the tokens of its directive */
class RULE_READER
{
private:
   PP_RULE &m_rule;
   std::string &m_error;
   std::string m_directive;

   bool fail( const std::string &message )
   {
      m_error = message + " in #" + m_directive;
      return false;
   }

   /* Index of a marker name, npos when the name is unknown and add is not set */
   size_t markerIndex( const std::string &name, bool add )
   {
      for( size_t i = 0; i < m_rule.markers.size(); ++i )
      {
         if( sameText( m_rule.markers[i], name ) )
            return i;
      }

      if( !add )
         return std::string::npos;

      m_rule.markers.push_back( name );

      return m_rule.markers.size() - 1;
   }

   /* tokens[i] ends a marker. The two characters >= after a marker name are > and = */
   static bool markerEnd( PP_TOKENS &tokens, size_t i )
   {
      if( i < tokens.size() && tokens[i].text == ">=" )
      {
         const PP_TOKEN equals = { "=", false, true, {} };

         tokens[i].text = ">";
         tokens.insert( tokens.begin() + i + 1, equals );
      }

      return i < tokens.size() && tokens[i].text == ">";
   }

   /* The word lists of <name: A, B C> from tokens[i]. i becomes the index after > */
   static bool restrictedWords( const PP_TOKENS &tokens, size_t &i, std::vector<PP_TOKENS> &words )
   {
      PP_TOKENS word;

      for( ; i < tokens.size() && tokens[i].text != ">"; ++i )
      {
         if( tokens[i].text != "," )
            word.push_back( tokens[i] );
         else if( !word.empty() )
         {
            words.push_back( word );
            word.clear();
         }
      }

      if( i == tokens.size() )
         return false;

      if( !word.empty() )
         words.push_back( word );

      /* There are no macro expressions, so the word & never matches */
      words.erase( std::remove_if( words.begin(), words.end(), []( const PP_TOKENS &entry )
      {
         return entry.size() == 1 && entry[0].text == "&";
      } ), words.end() );

      ++i;

      return true;
   }

   /* A match marker at tokens[i]. false when the tokens are not a marker */
   bool matchMarker( PP_TOKENS &tokens, size_t &i, PP_RULE_ITEM &item )
   {
      const size_t size = tokens.size();
      size_t name = i + 1;
      size_t end = i + 3;

      if( i + 4 < size && tokens[i + 1].text == "*" && tokens[i + 2].identifier && tokens[i + 3].text == "*" &&
          markerEnd( tokens, i + 4 ) )
      {
         item.kind = RULE_WILD;
         name = i + 2;
         end = i + 5;
      }
      else if( i + 4 < size && tokens[i + 1].text == "(" && tokens[i + 2].identifier && tokens[i + 3].text == ")" &&
               markerEnd( tokens, i + 4 ) )
      {
         item.kind = RULE_EXTENDED;
         name = i + 2;
         end = i + 5;
      }
      else if( i + 2 >= size || !tokens[name].identifier )
         return false;
      else if( tokens[i + 2].text == ":" )
      {
         std::vector<PP_TOKENS> words;

         if( !restrictedWords( tokens, end, words ) )
            return false;

         item.kind = RULE_RESTRICTED;
         item.words = std::move( words );
      }
      else if( i + 4 < size && tokens[i + 2].text == "," && tokens[i + 3].text == "..." && markerEnd( tokens, i + 4 ) )
      {
         item.kind = RULE_LIST;
         end = i + 5;
      }
      else if( markerEnd( tokens, i + 2 ) )
         item.kind = RULE_REGULAR;
      else
         return false;

      item.marker = markerIndex( tokens[name].text, true );
      i = end;

      return true;
   }

   /* The items of a pattern up to its end, or up to the ] of a clause when nested */
   bool matchItems( PP_TOKENS &tokens, size_t &i, bool nested, std::vector<PP_RULE_ITEM> &items )
   {
      while( i < tokens.size() )
      {
         PP_RULE_ITEM item = { RULE_LITERAL, tokens[i], 0, {}, {} };
         const std::string text = tokens[i].text;

         if( text == "]" )
         {
            ++i;

            if( !nested )
               return fail( "] without [" );

            return !items.empty() || fail( "empty [ ]" );
         }

         if( text == "[" )
         {
            item.kind = RULE_CLAUSE;
            ++i;

            if( !matchItems( tokens, i, true, item.clause ) )
               return false;
         }
         else if( text != "<" || !matchMarker( tokens, i, item ) )
         {
            /* A token after \ stands for itself */
            if( text == "\\" && i + 1 < tokens.size() )
               item.token = tokens[++i];

            ++i;
         }

         items.push_back( std::move( item ) );
      }

      return !nested || fail( "missing ]" );
   }

   /* A result marker at tokens[i]. found stays false when the tokens are not a marker */
   bool resultMarker( PP_TOKENS &tokens, size_t &i, PP_RULE_ITEM &item, bool &found )
   {
      const size_t size = tokens.size();
      const bool dumb = tokens[i].text == "#";
      const size_t open = i + IIF( dumb, 1, 0 );
      std::string name;
      size_t end = open + 3;
      int kind = RULE_REGULAR;

      if( open + 2 >= size || tokens[open].text != "<" )
         return true;

      const std::string first = tokens[open + 1].text;

      if( plainString( tokens[open + 1] ) && markerEnd( tokens, open + 2 ) )
      {
         kind = RULE_NORMAL;
         name = first.substr( 1, first.size() - 2 );
      }
      else if( dottedToken( tokens[open + 1] ) && first.back() == '.' && markerEnd( tokens, open + 2 ) )
      {
         kind = RULE_LOGIC;
         name = first.substr( 1, first.size() - 2 );
      }
      else if( tokens[open + 1].identifier && markerEnd( tokens, open + 2 ) )
         name = first;
      else if( open + 4 < size && tokens[open + 2].identifier && closingBracket( first ) != 0 && first != "[" &&
               tokens[open + 3].text == std::string( 1, closingBracket( first ) ) && markerEnd( tokens, open + 4 ) )
      {
         kind = RULE_BLOCK;

         if( first == "(" )
            kind = RULE_SMART;

         name = tokens[open + 2].text;
         end = open + 5;
      }
      else
         return true;

      /* # makes a string only of the plain marker <name> */
      if( dumb && kind != RULE_REGULAR )
         return true;

      if( markerIndex( name, false ) == std::string::npos )
         return fail( "unknown result marker <" + name + ">" );

      if( dumb )
         kind = RULE_DUMB;

      item.kind = kind;
      item.marker = markerIndex( name, false );
      i = end;
      found = true;

      return true;
   }

   /* The items of a result up to its end, or up to the ] of a clause when nested */
   bool resultItems( PP_TOKENS &tokens, size_t &i, bool nested, std::vector<PP_RULE_ITEM> &items )
   {
      while( i < tokens.size() )
      {
         PP_RULE_ITEM item = { RULE_LITERAL, tokens[i], 0, {}, {} };
         const std::string text = tokens[i].text;
         bool found = false;

         if( text == "]" )
         {
            ++i;

            return nested || fail( "] without [" );
         }

         if( text == "[" )
         {
            if( nested )
               return fail( "nested [ ] in the result" );

            item.kind = RULE_CLAUSE;
            ++i;

            if( !resultItems( tokens, i, true, item.clause ) )
               return false;
         }
         else
         {
            if( ( text == "<" || text == "#" ) && !resultMarker( tokens, i, item, found ) )
               return false;

            if( !found )
            {
               /* A token after \ stands for itself */
               if( text == "\\" && i + 1 < tokens.size() )
                  item.token = tokens[++i];

               ++i;
            }
         }

         items.push_back( std::move( item ) );
      }

      return !nested || fail( "missing ]" );
   }

public:
   RULE_READER( PP_RULE &rule, std::string &error ) : m_rule( rule ), m_error( error )
   {
   }

   /* #command pattern => result. The first => that does not follow \ divides the two parts */
   bool read( const PP_TOKENS &tokens )
   {
      size_t separator = 2;
      size_t i = 0;
      PP_TOKENS match;
      PP_TOKENS result;

      m_directive = tokens[1].text;
      m_rule = PP_RULE{};
      m_rule.command = sameText( m_directive, "COMMAND" ) || sameText( m_directive, "XCOMMAND" );
      m_rule.exact = m_directive[0] == 'x' || m_directive[0] == 'X';

      while( separator < tokens.size() && ( tokens[separator].text != "=>" || tokens[separator - 1].text == "\\" ) )
         ++separator;

      if( separator == tokens.size() )
         return fail( "missing =>" );

      match.assign( tokens.begin() + 2, tokens.begin() + separator );
      result.assign( tokens.begin() + separator + 1, tokens.end() );

      if( !matchItems( match, i, false, m_rule.match ) )
         return false;

      if( m_rule.match.empty() )
         return fail( "empty pattern" );

      i = 0;

      return resultItems( result, i, false, m_rule.result );
   }
};

} // namespace

/* ---------------------------------------------------------------------------------------------
   Interface
   --------------------------------------------------------------------------------------------- */

/* Replaces the tokens that a rule matches at pos. A command has to match the whole statement */
static bool applyRule( const PP_RULE &rule, PP_TOKENS &tokens, size_t pos )
{
   const PP_RULE_ITEM &first = rule.match.front();
   size_t end = pos;

   if( first.kind == RULE_LITERAL && !sameToken( first.token, tokens[pos], rule.exact ) )
      return false;

   RULE_MATCH match( rule, tokens );

   if( !match.sequence( rule.match, end ) || end == pos )
      return false;

   if( rule.command && end != tokens.size() )
      return false;

   RULE_RESULT result( rule, match.values, tokens[pos] );

   tokens.erase( tokens.begin() + pos, tokens.begin() + end );
   tokens.insert( tokens.begin() + pos, result.tokens.begin(), result.tokens.end() );

   return true;
}

bool ppRuleDefine( const PP_TOKENS &tokens, PP_RULE &rule, std::string &error )
{
   RULE_READER reader( rule, error );

   return reader.read( tokens );
}

/* #translate rules are tried at each token, then #command rules at the start. The newest rule goes first */
bool ppRuleApply( const std::vector<PP_RULE> &rules, PP_TOKENS &tokens )
{
   if( rules.empty() || tokens.empty() )
      return false;

   for( size_t pos = 0; pos < tokens.size(); ++pos )
   {
      for( auto rule = rules.rbegin(); rule != rules.rend(); ++rule )
      {
         if( !rule->command && applyRule( *rule, tokens, pos ) )
            return true;
      }
   }

   for( auto rule = rules.rbegin(); rule != rules.rend(); ++rule )
   {
      if( rule->command && applyRule( *rule, tokens, 0 ) )
         return true;
   }

   return false;
}
