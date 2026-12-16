/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev QRCODE
 * File......: qrcode-api.c
 *
 */

#include "internal-qrcode.h"

/* ---------------------------------------------------------------------------------------------
   QR code
   --------------------------------------------------------------------------------------------- */

// QR code of the text (UTF-8) as rows of "1" (dark) and "0" (light), without the quiet zone of four
// light modules that must surround it; nEcc is QR_ECC_* (default QR_ECC_MEDIUM), nMinVersion 1-40
// raises the size; NIL when the text does not fit
// QrEncode( cText, [nEcc], [nMinVersion] ) --> aRows | NIL
FUNC( QRENCODE )
{
   int ecc = QR_ECC_MEDIUM;
   uint8_t *modules;
   char row[QR_MAX_SIZE + 1];
   int size;
   int x;
   int y;
   ITEM *array;

   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "QRENCODE" );

   if( ARG_ISNUM( ctx, 2 ) && parni( ctx, 2 ) >= QR_ECC_LOW && parni( ctx, 2 ) <= QR_ECC_HIGH )
      ecc = parni( ctx, 2 );

   modules = ( uint8_t * )xgrab( QR_MAX_SIZE * QR_MAX_SIZE );
   size = qrEncode( parc( ctx, 1 ), parclen( ctx, 1 ), ecc, parni( ctx, 3 ), modules );

   if( size == 0 )
   {
      xfree( modules );
      return;
   }

   array = ItemArrayNew( ( size_t )size );

   for( y = 0; y < size; y++ )
   {
      for( x = 0; x < size; x++ )
         row[x] = ( char )( '0' + modules[y * size + x] );

      ArraySetCL( array, ( size_t )y + 1, row, ( size_t )size );
   }

   xfree( modules );
   ItemReturn( ctx, array );
   ItemRelease( array );
}
