/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: constant.hpp
 *
 */

#ifndef CONSTANT_HPP
#define CONSTANT_HPP

#include "ast.hpp"
#include "internal.h"

/* An ITEM released when it goes out of scope */
struct OWNED_ITEM
{
   ITEM value = ITEM_NIL_INIT;

   ~OWNED_ITEM()
   {
      ItemClear( &value );
   }
};

bool foldConstant( const EXPR &expr, ITEM *result );
bool validateConstants( const PROGRAM &program, std::string &error, const LOCATION &location = {} );

#endif /* CONSTANT_HPP */
