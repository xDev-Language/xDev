/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev HPDF
 * File......: internal-hpdf.c
 *
 */

#include "internal-hpdf.h"

/* ---------------------------------------------------------------------------------------------
   Arguments and results
   --------------------------------------------------------------------------------------------- */

/* A string argument, NULL when it is not a string */
const char *hpdfString( CALL_CTX *ctx, int n )
{
   return IIF( ARG_ISCHAR( ctx, n ), parc( ctx, n ), NULL );
}

/* HPDF_TRUE for .T. or a number other than zero */
HPDF_BOOL hpdfBool( CALL_CTX *ctx, int n )
{
   return IIF( ARG_ISLOG( ctx, n ), ( HPDF_BOOL )parl( ctx, n ), ( HPDF_BOOL )( parnint( ctx, n ) != 0 ) );
}

/* Numbers of an array as HPDF_REAL, released by xfree(); NULL for an empty or missing array */
HPDF_REAL *hpdfReals( const ITEM *array )
{
   int64_t count = IIF( array != NULL && IS_ARRAY( array ), ArrayLen( array ), 0 );
   HPDF_REAL *values = IIF( count > 0, ( HPDF_REAL * )xgrabArray( ( size_t )count, sizeof( HPDF_REAL ) ), NULL );
   int64_t i;

   for( i = 0; i < count; i++ )
      values[i] = ( HPDF_REAL )ItemGetND( ArrayGetItemPtr( array, ( size_t )i + 1 ) );

   return values;
}

/* Store a value into an argument passed by reference */
void hpdfStore( CALL_CTX *ctx, int n, const ITEM *value )
{
   if( n >= 1 && n <= ctx->argc && ctx->args[n - 1].byReference )
      ItemCopy( ( ITEM * )ctx->args[n - 1].value, value );
}

/* Store a point as { nX, nY } in the argument n passed by reference */
void hpdfStorePoint( CALL_CTX *ctx, int n, HPDF_Point point )
{
   ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   hpdfPutPoint( &value, point );
   hpdfStore( ctx, n, &value );
}

/* Return a handle as a pointer, NIL for NULL */
void hpdfRetHandle( CALL_CTX *ctx, void *handle )
{
   if( handle != NULL )
      retptr( ctx, handle );
}

/* Return a string, NIL for NULL */
void hpdfRetString( CALL_CTX *ctx, const char *value )
{
   if( value != NULL )
      retc( ctx, value );
}

/* ---------------------------------------------------------------------------------------------
   Structures as arrays of numbers in the order of their fields
   --------------------------------------------------------------------------------------------- */

/* The first count numbers of an array; missing ones are 0 */
static void reals( const ITEM *array, HPDF_REAL *values, size_t count )
{
   int64_t length = IIF( array != NULL && IS_ARRAY( array ), ArrayLen( array ), 0 );
   size_t i;

   for( i = 0; i < count; i++ )
      values[i] = ( HPDF_REAL )IIF( ( int64_t )i < length, ItemGetND( ArrayGetItemPtr( array, i + 1 ) ), 0 );
}

/* Numbers into a new array */
static void putReals( ITEM *result, const HPDF_REAL *values, size_t count )
{
   size_t i;

   ArrayNew( result, ( int64_t )count );

   for( i = 0; i < count; i++ )
   {
      ITEM number = ITEM_NIL_INIT;

      ItemPutND( &number, ( double )values[i] );
      ArraySet( result, i + 1, &number );
   }
}

/* Return numbers as an array */
static void retReals( CALL_CTX *ctx, const HPDF_REAL *values, size_t count )
{
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   putReals( &result, values, count );
   ItemReturn( ctx, &result );
}

/* A point from { nX, nY } */
HPDF_Point hpdfPoint( const ITEM *array )
{
   HPDF_REAL v[2];

   reals( array, v, 2 );

   return ( HPDF_Point ){ v[0], v[1] };
}

/* A 3D point from { nX, nY, nZ } */
HPDF_Point3D hpdfPoint3D( const ITEM *array )
{
   HPDF_REAL v[3];

   reals( array, v, 3 );

   return ( HPDF_Point3D ){ v[0], v[1], v[2] };
}

/* A rectangle from { nLeft, nBottom, nRight, nTop } */
HPDF_Rect hpdfRect( const ITEM *array )
{
   HPDF_REAL v[4];

   reals( array, v, 4 );

   return ( HPDF_Rect ){ v[0], v[1], v[2], v[3] };
}

/* An RGB color from { nR, nG, nB } */
HPDF_RGBColor hpdfRGBColor( const ITEM *array )
{
   HPDF_REAL v[3];

   reals( array, v, 3 );

   return ( HPDF_RGBColor ){ v[0], v[1], v[2] };
}

/* A CMYK color from { nC, nM, nY, nK } */
HPDF_CMYKColor hpdfCMYKColor( const ITEM *array )
{
   HPDF_REAL v[4];

   reals( array, v, 4 );

   return ( HPDF_CMYKColor ){ v[0], v[1], v[2], v[3] };
}

/* A date from { nYear, nMonth, nDay, nHour, nMinutes, nSeconds, cInd ("+", "-", "Z" or " "), nOffHour, nOffMinutes } */
HPDF_Date hpdfDate( const ITEM *array )
{
   HPDF_Date date = { 0, 0, 0, 0, 0, 0, ' ', 0, 0 };
   int64_t length = IIF( array != NULL && IS_ARRAY( array ), ArrayLen( array ), 0 );
   int *fields[] = { &date.year, &date.month, &date.day, &date.hour, &date.minutes, &date.seconds };
   ITEM *ind = NULL;
   size_t i;

   for( i = 0; i < 6 && ( int64_t )i < length; i++ )
      *fields[i] = ( int )ItemGetNInt( ArrayGetItemPtr( array, i + 1 ) );

   if( length >= 7 )
      ind = ArrayGetItemPtr( array, 7 );

   if( ind != NULL && IS_STRING( ind ) && ItemGetCLen( ind ) > 0 )
      date.ind = ItemGetCPtr( ind )[0];

   if( length >= 8 )
      date.off_hour = ( int )ItemGetNInt( ArrayGetItemPtr( array, 8 ) );

   if( length >= 9 )
      date.off_minutes = ( int )ItemGetNInt( ArrayGetItemPtr( array, 9 ) );

   return date;
}

/* A point into a new array { nX, nY } */
void hpdfPutPoint( ITEM *result, HPDF_Point value )
{
   HPDF_REAL v[2] = { value.x, value.y };

   putReals( result, v, 2 );
}

/* Return a point as { nX, nY } */
void hpdfRetPoint( CALL_CTX *ctx, HPDF_Point value )
{
   HPDF_REAL v[2] = { value.x, value.y };

   retReals( ctx, v, 2 );
}

/* Return a rectangle as { nLeft, nBottom, nRight, nTop } */
void hpdfRetRect( CALL_CTX *ctx, HPDF_Rect value )
{
   HPDF_REAL v[4] = { value.left, value.bottom, value.right, value.top };

   retReals( ctx, v, 4 );
}

/* Return an RGB color as { nR, nG, nB } */
void hpdfRetRGBColor( CALL_CTX *ctx, HPDF_RGBColor value )
{
   HPDF_REAL v[3] = { value.r, value.g, value.b };

   retReals( ctx, v, 3 );
}

/* Return a CMYK color as { nC, nM, nY, nK } */
void hpdfRetCMYKColor( CALL_CTX *ctx, HPDF_CMYKColor value )
{
   HPDF_REAL v[4] = { value.c, value.m, value.y, value.k };

   retReals( ctx, v, 4 );
}

/* Return a transformation matrix as { nA, nB, nC, nD, nX, nY } */
void hpdfRetTransMatrix( CALL_CTX *ctx, HPDF_TransMatrix value )
{
   HPDF_REAL v[6] = { value.a, value.b, value.c, value.d, value.x, value.y };

   retReals( ctx, v, 6 );
}

/* Return a text width as { nNumChars, nNumWords, nWidth, nNumSpace } */
void hpdfRetTextWidth( CALL_CTX *ctx, HPDF_TextWidth value )
{
   HPDF_REAL v[4];

   v[0] = ( HPDF_REAL )value.numchars;
   v[1] = ( HPDF_REAL )value.numwords;
   v[2] = ( HPDF_REAL )value.width;
   v[3] = ( HPDF_REAL )value.numspace;

   retReals( ctx, v, 4 );
}

/* Return a dash mode as { aPattern, nPhase } */
void hpdfRetDashMode( CALL_CTX *ctx, HPDF_DashMode value )
{
   ITEM *array = ItemArrayNew( 2 );
   ITEM item = ITEM_NIL_INIT;

   putReals( &item, value.ptn, IIF( value.num_ptn <= 8, value.num_ptn, 8 ) );
   ArraySet( array, 1, &item );
   ItemClear( &item );
   ItemPutND( &item, ( double )value.phase );
   ArraySet( array, 2, &item );

   ItemReturn( ctx, array );
   ItemRelease( array );
}
