/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev SVG
 * File......: internal-svg.h
 *
 */

#ifndef INTERNAL_SVG_H
#define INTERNAL_SVG_H

#include "platform.h"
#include "internal.h"

#include "xdev/svg.ch"

/* An open drawing */
typedef struct Svg Svg;

/* A point of a polygon: x and y */
typedef double SVG_POINT[2];

typedef struct SvgTextStyle
{
   const char *font;
   double      size;
   int         weight;
   const char *color;
   int         align;
   double      letterSpacing; /* Extra spacing in pixels. Zero uses the SVG default. */
} SvgTextStyle;

/* ---------------------------------------------------------------------------------------------
   SVG
   --------------------------------------------------------------------------------------------- */

Svg *SvgInit( const char *path, int width, int height, double viewSize );
int SvgClose( Svg *svg );
void SvgSetBackground( Svg *svg, const char *color );
void SvgPen( Svg *svg, double width, const char *color, int round );
void SvgComment( Svg *svg, const char *comment );
void SvgLine( Svg *svg, double x1, double y1, double x2, double y2, const char *color );
void SvgFilledRect( Svg *svg, double x, double y, double width, double height, const char *color, double radius );
void SvgRect( Svg *svg, double x, double y, double width, double height, double radius, const char *color );
void SvgFilledCircle( Svg *svg, double cx, double cy, double r, const char *color );
void SvgFilledTriangle( Svg *svg, double x1, double y1, double x2, double y2, double x3, double y3,
                        const char *color );
void SvgHexagon( Svg *svg, double cx, double cy, double r, int type, const char *color );
void SvgFilledHexagon( Svg *svg, double cx, double cy, double r, const char *color, int type );
void SvgFilledEllipse( Svg *svg, double cx, double cy, double rx, double ry, const char *color );
void SvgEllipse( Svg *svg, double cx, double cy, double rx, double ry, const char *color );
void SvgFilledPolygon( Svg *svg, SVG_POINT *points, int count, const char *color, double radius );
void SvgPolygon( Svg *svg, SVG_POINT *points, int count, double radius, const char *color );
void SvgFilledPath( Svg *svg, const char *path, const char *color );
void SvgPath( Svg *svg, const char *path, const char *color );
void SvgArc( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color );
void SvgFilledPie( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle,
                   const char *color );
void SvgPie( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color );
void SvgTextEx( Svg *svg, double x, double y, const char *text, const SvgTextStyle *style );

/* ---------------------------------------------------------------------------------------------
   For the functions of the API
   --------------------------------------------------------------------------------------------- */

int svgOpen( const char *path, int width, int height, double viewSize );
Svg *svgHandle( int handle );
int svgHandleClose( int handle );
SVG_POINT *svgPoints( const ITEM *array, int *count );

#endif
