/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: operators.h
 *
 */

#ifndef OPERATORS_H
#define OPERATORS_H

#ifdef __cplusplus
extern "C"
{
#endif

/* The operators of xDev, operators.c, the result goes to destination */
int ItemContains( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemMod( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemMul( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemPow( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemAdd( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemAddAssign( CALL_CTX *ctx, ITEM *destination, ITEM *target, ITEM *left, const ITEM *right );
int stringAddAssign( CALL_CTX *ctx, ITEM *destination, ITEM_TEXT *target, ITEM *snapshot, ITEM *left,
                     const ITEM *right );
int ItemInc( CALL_CTX *ctx, ITEM *destination, const ITEM *value );
int ItemSub( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemNeg( CALL_CTX *ctx, ITEM *destination, const ITEM *value );
int ItemDec( CALL_CTX *ctx, ITEM *destination, const ITEM *value );
int ItemNot( CALL_CTX *ctx, ITEM *destination, const ITEM *value );
int ItemDiv( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemLt( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemLe( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemNe( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemEqS( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemEq( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemGt( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );
int ItemGe( CALL_CTX *ctx, ITEM *destination, const ITEM *left, const ITEM *right );

#ifdef __cplusplus
}
#endif

#endif /* OPERATORS_H */
