/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: internal.hpp
 *
 */

#ifndef INTERNAL_HPP
#define INTERNAL_HPP

#include <string>
#include <vector>
#include <unordered_set>

/* line and column (from 1, in characters) are the place of the token in its source file.
   spaces is the number of blanks written before the token */
struct PP_TOKEN
{
   std::string text;
   bool identifier;
   bool attached;
   std::unordered_set<std::string> disabled;
   int line = 0;
   int column = 0;
   int spaces = 0;
};

using PP_TOKENS = std::vector<PP_TOKEN>;

/* One part of a rule: a token, a marker or a clause in [ ] */
struct PP_RULE_ITEM
{
   int kind;
   PP_TOKEN token;
   size_t marker;
   std::vector<PP_TOKENS> words;
   std::vector<PP_RULE_ITEM> clause;
};

/* A #command or #translate rule. exact is set for #xcommand and #xtranslate */
struct PP_RULE
{
   bool command;
   bool exact;
   std::vector<std::string> markers;
   std::vector<PP_RULE_ITEM> match;
   std::vector<PP_RULE_ITEM> result;
};

bool ppCondition( const PP_TOKENS &tokens, bool &value, std::string &error );

/* tokens of ppRuleDefine is the whole directive line. ppRuleApply makes one replacement in a statement */
bool ppRuleDefine( const PP_TOKENS &tokens, PP_RULE &rule, std::string &error );
bool ppRuleApply( const std::vector<PP_RULE> &rules, PP_TOKENS &tokens );

#endif /* INTERNAL_HPP */
