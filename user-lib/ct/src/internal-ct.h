/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev CT
 * File......: internal-ct.h
 *
 */

#ifndef X_INTERNAL_CT_H
#define X_INTERNAL_CT_H

#include "internal-private.h"

double x_mathDegToRad( double degrees );
double x_mathRadToDeg( double radians );
double x_mathRate( double loan, double payment, double periods );
void x_mathCounter( X_CALL_CTX *ctx );
int x_mathPrecision( void );
void x_mathSetPrecision( int decimals );
void x_mathBitToC( X_CALL_CTX *ctx );
void x_mathCToBit( X_CALL_CTX *ctx );
void x_mathCToN( X_CALL_CTX *ctx );
void x_mathFact( X_CALL_CTX *ctx );
void x_mathNToC( X_CALL_CTX *ctx );
void x_mathPeriods( X_CALL_CTX *ctx );
void x_mathRandom( X_CALL_CTX *ctx );
void x_mathSign( X_CALL_CTX *ctx );
void x_fsDeleteFileCall( X_CALL_CTX *ctx );
void x_fsDirNameCall( X_CALL_CTX *ctx );
void x_fsDiskFreeCall( X_CALL_CTX *ctx );
void x_fsDiskTotalCall( X_CALL_CTX *ctx );
void x_fsExeNameCall( X_CALL_CTX *ctx );
void x_fileAppendCall( X_CALL_CTX *ctx );
void x_fileAttrCall( X_CALL_CTX *ctx );
void x_fileDateCall( X_CALL_CTX *ctx );
void x_fileStrCall( X_CALL_CTX *ctx );
void x_fileTimeCall( X_CALL_CTX *ctx );
void x_fsSetFAttrCall( X_CALL_CTX *ctx );
void x_fsSetFDaTiCall( X_CALL_CTX *ctx );
void x_fsStrFileCall( X_CALL_CTX *ctx );
void x_fsTrueNameCall( X_CALL_CTX *ctx );
size_t x_textLines( const char *text, size_t length, size_t width, int longest );
int64_t x_fsDeleteMask( const char *mask, int attr );
int x_fsNameValid( const char *name, size_t length, int64_t maxName, int64_t maxExt, int noExt, int spaces );
void x_textXToC( X_CALL_CTX *ctx );
void x_tokenAtToken( X_CALL_CTX *ctx );
void x_tokenRestToken( X_CALL_CTX *ctx );
void x_tokenToken( X_CALL_CTX *ctx );
void x_tokenTokenAt( X_CALL_CTX *ctx );
void x_tokenTokenEnd( X_CALL_CTX *ctx );
void x_tokenTokenInit( X_CALL_CTX *ctx );
void x_tokenTokenLower( X_CALL_CTX *ctx );
void x_tokenTokenNext( X_CALL_CTX *ctx );
void x_tokenTokenUpper( X_CALL_CTX *ctx );
void x_screenCharWin( X_CALL_CTX *ctx );
void x_screenClearEol( X_CALL_CTX *ctx );
void x_screenClearSlow( X_CALL_CTX *ctx );
void x_screenClearWin( X_CALL_CTX *ctx );
void x_screenCSetCurs( X_CALL_CTX *ctx );
void x_screenInvertWin( X_CALL_CTX *ctx );
void x_screenKbdStat( X_CALL_CTX *ctx );
void x_screenKSet( X_CALL_CTX *ctx, int flag );
void x_screenNToColor( X_CALL_CTX *ctx );
void x_screenRestCursor( X_CALL_CTX *ctx );
void x_screenSaveCursor( X_CALL_CTX *ctx );
void x_screenSayDown( X_CALL_CTX *ctx );
void x_screenSayMoveIn( X_CALL_CTX *ctx );
void x_screenSayScreen( X_CALL_CTX *ctx );
void x_screenSaySpread( X_CALL_CTX *ctx );
void x_screenScreenMark( X_CALL_CTX *ctx );
int x_dateNameNumber( const char *text, size_t length, const char *( *nameOf )( int ), int count );
void x_dateAddMonth( X_CALL_CTX *ctx );
void x_dateDaysToMonth( X_CALL_CTX *ctx );
void x_dateDMY( X_CALL_CTX *ctx );
void x_dateEnd( X_CALL_CTX *ctx, int quarter );
void x_dateLastDayOM( X_CALL_CTX *ctx );
void x_dateMDY( X_CALL_CTX *ctx );
void x_timeSecToTime( X_CALL_CTX *ctx );
void x_dateSetDate( X_CALL_CTX *ctx );
void x_dateSetTime( X_CALL_CTX *ctx );
void x_dateWaitPeriod( X_CALL_CTX *ctx );
void x_dateWeek( X_CALL_CTX *ctx );
void x_dateWoM( X_CALL_CTX *ctx );
void x_atAdjust( X_CALL_CTX *ctx );
void x_atReplace( X_CALL_CTX *ctx );
void x_charCombine( X_CALL_CTX *ctx, char operation );
void x_charBits( X_CALL_CTX *ctx, int rotate, int left );
void x_charRemove( X_CALL_CTX *ctx, int left, int right );
void x_charReplaceSides( X_CALL_CTX *ctx, int left, int right );
void x_textCenter( X_CALL_CTX *ctx );
void x_textCharHist( X_CALL_CTX *ctx );
void x_textCharList( X_CALL_CTX *ctx );
void x_textCharMirr( X_CALL_CTX *ctx );
void x_textCharMix( X_CALL_CTX *ctx );
void x_textCharNoList( X_CALL_CTX *ctx );
void x_textCharOne( X_CALL_CTX *ctx );
void x_textCharPack( X_CALL_CTX *ctx );
void x_textCharRela( X_CALL_CTX *ctx );
void x_textCharRelRep( X_CALL_CTX *ctx );
void x_textCharRepl( X_CALL_CTX *ctx );
void x_textCharSList( X_CALL_CTX *ctx );
void x_textCharSort( X_CALL_CTX *ctx );
void x_textCharSpread( X_CALL_CTX *ctx );
void x_textCharUnpack( X_CALL_CTX *ctx );
void x_textPosChar( X_CALL_CTX *ctx );
void x_textPosDel( X_CALL_CTX *ctx );
void x_textPosDiff( X_CALL_CTX *ctx );
void x_textPosEqual( X_CALL_CTX *ctx );
void x_textPosIns( X_CALL_CTX *ctx );
void x_textPosRange( X_CALL_CTX *ctx );
void x_textPosRepl( X_CALL_CTX *ctx );
void x_textRangeRem( X_CALL_CTX *ctx );
void x_textRangeRepl( X_CALL_CTX *ctx );
void x_textAddASCII( X_CALL_CTX *ctx );
void x_textAfterAtNum( X_CALL_CTX *ctx );
void x_textASCIISum( X_CALL_CTX *ctx );
void x_textBlank( X_CALL_CTX *ctx );
void x_textComplement( X_CALL_CTX *ctx );
void x_textExpand( X_CALL_CTX *ctx );
void x_textJustLeft( X_CALL_CTX *ctx );
void x_textJustRight( X_CALL_CTX *ctx );
void x_textNumAt( X_CALL_CTX *ctx );
void x_textPadLeft( X_CALL_CTX *ctx );
void x_textStrDiff( X_CALL_CTX *ctx );
void x_textStrSwap( X_CALL_CTX *ctx );
void x_textTabExpand( X_CALL_CTX *ctx );
void x_textTabPack( X_CALL_CTX *ctx );

#endif /* X_INTERNAL_CT_H */
