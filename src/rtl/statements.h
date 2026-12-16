/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: statements.h
 *
 */

#ifndef STATEMENTS_H
#define STATEMENTS_H

#ifdef __cplusplus
extern "C"
{
#endif

/* The statements of xDev that the compiler writes as calls, statements.c */
int getExact( void );
int ArrayDimensions( ITEM *dest, int32_t count, const ARG *dimensions );
int ArrayDimensionLength( const ITEM *dimension, int64_t *length );
ARG *initArgs( int32_t count, const char *const *values );
void initArgsFree( int32_t count, ARG *args );
int switchValue( ITEM *dest, const ITEM *value );
int switchMatch( const ITEM *value, const ITEM *label );
int forTest( CALL_CTX *ctx, ITEM *dest, const ITEM *counter, const ITEM *limit, const ITEM *step );
int forIncrement( CALL_CTX *ctx, ITEM *dest, const ITEM *counter );

/* FOR EACH */
void eachBase( CALL_CTX *ctx );
void eachCount( CALL_CTX *ctx );
void eachPos( CALL_CTX *ctx );
void eachGet( CALL_CTX *ctx );
void eachIndex( CALL_CTX *ctx );
void eachKey( CALL_CTX *ctx );
void eachPut( CALL_CTX *ctx );
void eachSwap( CALL_CTX *ctx );

#ifdef __cplusplus
}
#endif

#endif /* STATEMENTS_H */
