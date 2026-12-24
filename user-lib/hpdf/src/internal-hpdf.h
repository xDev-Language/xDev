/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev HPDF
 * File......: internal-hpdf.h
 *
 */

#ifndef INTERNAL_HPDF_H
#define INTERNAL_HPDF_H

#include "xdev.h"

#include "hpdf.h"

const char *hpdfString( CALL_CTX *ctx, int n );
HPDF_BOOL hpdfBool( CALL_CTX *ctx, int n );
HPDF_REAL *hpdfReals( const ITEM *array );
void hpdfStore( CALL_CTX *ctx, int n, const ITEM *value );
void hpdfStorePoint( CALL_CTX *ctx, int n, HPDF_Point point );

void hpdfRetHandle( CALL_CTX *ctx, void *handle );
void hpdfRetString( CALL_CTX *ctx, const char *value );

HPDF_Point hpdfPoint( const ITEM *array );
HPDF_Point3D hpdfPoint3D( const ITEM *array );
HPDF_Rect hpdfRect( const ITEM *array );
HPDF_RGBColor hpdfRGBColor( const ITEM *array );
HPDF_CMYKColor hpdfCMYKColor( const ITEM *array );
HPDF_Date hpdfDate( const ITEM *array );

void hpdfPutPoint( ITEM *result, HPDF_Point value );
void hpdfRetPoint( CALL_CTX *ctx, HPDF_Point value );
void hpdfRetRect( CALL_CTX *ctx, HPDF_Rect value );
void hpdfRetRGBColor( CALL_CTX *ctx, HPDF_RGBColor value );
void hpdfRetCMYKColor( CALL_CTX *ctx, HPDF_CMYKColor value );
void hpdfRetTransMatrix( CALL_CTX *ctx, HPDF_TransMatrix value );
void hpdfRetTextWidth( CALL_CTX *ctx, HPDF_TextWidth value );
void hpdfRetDashMode( CALL_CTX *ctx, HPDF_DashMode value );

#endif
