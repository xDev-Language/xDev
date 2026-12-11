/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Frontend
 * File......: typecheck.hpp
 *
 */

#ifndef TYPECHECK_HPP
#define TYPECHECK_HPP

#include "ast.hpp"

#include <string>

bool checkTypes( PROGRAM &program, std::string &error, const LOCATION &location = {} );

#endif /* TYPECHECK_HPP */
