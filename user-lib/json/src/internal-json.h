/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev JSON
 * File......: internal-json.h
 *
 */

#ifndef INTERNAL_JSON_H
#define INTERNAL_JSON_H

#include "platform.h"
#include "internal.h"

/* The deepest nesting of arrays and objects; it also stops a cycle of arrays */
#define JSON_DEPTH 512

char *jsonEncode( const ITEM *value, int pretty, size_t *length );
int jsonDecode( const char *text, size_t length, ITEM *result );
const char *jsonError( void );

#endif
