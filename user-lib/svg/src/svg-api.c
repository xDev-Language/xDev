/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev SVG
 * File......: svg-api.c
 *
 */

#include "internal-svg.h"

/* ---------------------------------------------------------------------------------------------
   xDev SVG API
   --------------------------------------------------------------------------------------------- */

// An arc of a circle drawn with the pen. Angles in degrees, 0 right, 90 down. cColor overrides the pen color
// svgArc( nSvg, nCx, nCy, nR, nStartAngle, nEndAngle, [cColor] ) --> NIL
FUNC( SVGARC )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGARC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGARC" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 5 ) && ARG_ISNUM( ctx, 6 ), "SVGARC" );
   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISCHAR( ctx, 7 ), "SVGARC" );

   SvgArc( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parnd( ctx, 6 ), parcx( ctx, 7 ) );
}

// The outline of a circle drawn with the pen. cColor overrides the pen color
// svgCircle( nSvg, nCx, nCy, nR, [cColor] ) --> NIL
FUNC( SVGCIRCLE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGCIRCLE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGCIRCLE" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISCHAR( ctx, 5 ), "SVGCIRCLE" );

   /* A full arc is written as a circle */
   SvgArc( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), 0, 360, parcx( ctx, 5 ) );
}

// End the drawing and close the file. .F. when the file is not complete, e.g. on a full disk
// svgClose( nSvg ) --> lWritten
FUNC( SVGCLOSE )
{
   ARGCHECK( ctx, svgHandle( parni( ctx, 1 ) ) != NULL, "SVGCLOSE" );

   retl( ctx, svgHandleClose( parni( ctx, 1 ) ) );
}

// A comment in the file. "--" gets a space between, as XML does not allow it in a comment
// svgComment( nSvg, cComment ) --> NIL
FUNC( SVGCOMMENT )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGCOMMENT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "SVGCOMMENT" );

   SvgComment( svg, parc( ctx, 2 ) );
}

// The outline of an ellipse with the radii nRx across and nRy down. cColor overrides the pen color
// svgEllipse( nSvg, nCx, nCy, nRx, nRy, [cColor] ) --> NIL
FUNC( SVGELLIPSE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGELLIPSE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGELLIPSE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && ARG_ISNUM( ctx, 5 ), "SVGELLIPSE" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ), "SVGELLIPSE" );

   SvgEllipse( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parcx( ctx, 6 ) );
}

// A circle filled with cColor
// svgFilledCircle( nSvg, nCx, nCy, nR, cColor ) --> NIL
FUNC( SVGFILLEDCIRCLE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDCIRCLE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGFILLEDCIRCLE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 5 ), "SVGFILLEDCIRCLE" );

   SvgFilledCircle( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parc( ctx, 5 ) );
}

// An ellipse with the radii nRx across and nRy down, filled with cColor
// svgFilledEllipse( nSvg, nCx, nCy, nRx, nRy, cColor ) --> NIL
FUNC( SVGFILLEDELLIPSE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDELLIPSE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGFILLEDELLIPSE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && ARG_ISNUM( ctx, 5 ), "SVGFILLEDELLIPSE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 6 ), "SVGFILLEDELLIPSE" );

   SvgFilledEllipse( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parc( ctx, 6 ) );
}

// A regular hexagon filled with cColor. nR is the distance from the centre to a corner, nType is
// SVG_HEXAGON_POINTY (default) or SVG_HEXAGON_FLAT of svg.ch
// svgFilledHexagon( nSvg, nCx, nCy, nR, cColor, [nType] ) --> NIL
FUNC( SVGFILLEDHEXAGON )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDHEXAGON" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGFILLEDHEXAGON" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 5 ), "SVGFILLEDHEXAGON" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "SVGFILLEDHEXAGON" );

   SvgFilledHexagon( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parc( ctx, 5 ), parni( ctx, 6 ) );
}

// A shape of lines, arcs and curves filled with cColor. cPath is SVG path data as in svgPath()
// svgFilledPath( nSvg, cPath, cColor ) --> NIL
FUNC( SVGFILLEDPATH )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDPATH" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ) && ARG_ISCHAR( ctx, 3 ), "SVGFILLEDPATH" );

   SvgFilledPath( svg, parc( ctx, 2 ), parc( ctx, 3 ) );
}

// A slice of a circle from nStartAngle to nEndAngle filled with cColor. Angles as in svgArc()
// svgFilledPie( nSvg, nCx, nCy, nR, nStartAngle, nEndAngle, cColor ) --> NIL
FUNC( SVGFILLEDPIE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDPIE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGFILLEDPIE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 5 ) && ARG_ISNUM( ctx, 6 ), "SVGFILLEDPIE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 7 ), "SVGFILLEDPIE" );

   SvgFilledPie( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parnd( ctx, 6 ),
                 parc( ctx, 7 ) );
}

// A polygon through the points { { nX, nY }, ... } filled with cColor. nRadius rounds the corners
// svgFilledPolygon( nSvg, aPoints, cColor, [nRadius] ) --> NIL
FUNC( SVGFILLEDPOLYGON )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );
   SVG_POINT *points;
   int count = 0;

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDPOLYGON" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 2 ), "SVGFILLEDPOLYGON" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ), "SVGFILLEDPOLYGON" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISNUM( ctx, 4 ), "SVGFILLEDPOLYGON" );

   points = svgPoints( paritem( ctx, 2 ), &count );
   ARGCHECK( ctx, points != NULL, "SVGFILLEDPOLYGON" );

   SvgFilledPolygon( svg, points, count, parc( ctx, 3 ), parnd( ctx, 4 ) );
   xfree( points );
}

// A rectangle filled with cColor. nRadius rounds the corners
// svgFilledRect( nSvg, nX, nY, nWidth, nHeight, cColor, [nRadius] ) --> NIL
FUNC( SVGFILLEDRECT )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDRECT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGFILLEDRECT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && ARG_ISNUM( ctx, 5 ), "SVGFILLEDRECT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 6 ), "SVGFILLEDRECT" );
   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISNUM( ctx, 7 ), "SVGFILLEDRECT" );

   SvgFilledRect( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parc( ctx, 6 ),
                  parnd( ctx, 7 ) );
}

// A triangle through three points filled with cColor
// svgFilledTriangle( nSvg, nX1, nY1, nX2, nY2, nX3, nY3, cColor ) --> NIL
FUNC( SVGFILLEDTRIANGLE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGFILLEDTRIANGLE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGFILLEDTRIANGLE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && ARG_ISNUM( ctx, 5 ), "SVGFILLEDTRIANGLE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 6 ) && ARG_ISNUM( ctx, 7 ), "SVGFILLEDTRIANGLE" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 8 ), "SVGFILLEDTRIANGLE" );

   SvgFilledTriangle( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parnd( ctx, 6 ),
                      parnd( ctx, 7 ), parc( ctx, 8 ) );
}

// The outline of a regular hexagon drawn with the pen. nR is the distance from the centre to a corner, nType
// is SVG_HEXAGON_POINTY (default) or SVG_HEXAGON_FLAT of svg.ch, cColor overrides the pen color
// svgHexagon( nSvg, nCx, nCy, nR, [nType], [cColor] ) --> NIL
FUNC( SVGHEXAGON )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGHEXAGON" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGHEXAGON" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "SVGHEXAGON" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ), "SVGHEXAGON" );

   SvgHexagon( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parni( ctx, 5 ), parcx( ctx, 6 ) );
}

// Create an SVG file of nWidth x nHeight, drawn in 0 to nViewSize. 0 when the file cannot be created
// svgInit( cFilename, nWidth, nHeight, [nViewSize] ) --> nSvg | 0
FUNC( SVGINIT )
{
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "SVGINIT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGINIT" );

   /* A view size that is not a number above zero gives the coordinates of the pixels */
   retni( ctx, svgOpen( parc( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ),
                        IIF( ARG_ISNUM( ctx, 4 ), parnd( ctx, 4 ), 0 ) ) );
}

// A line drawn with the pen. cColor overrides its color for this line
// svgLine( nSvg, nX1, nY1, nX2, nY2, [cColor] ) --> NIL
FUNC( SVGLINE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGLINE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGLINE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && ARG_ISNUM( ctx, 5 ), "SVGLINE" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISCHAR( ctx, 6 ), "SVGLINE" );

   SvgLine( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parcx( ctx, 6 ) );
}

// The outline of a path. cPath is SVG path data, cColor overrides the pen color
// svgPath( nSvg, cPath, [cColor] ) --> NIL
FUNC( SVGPATH )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGPATH" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "SVGPATH" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "SVGPATH" );

   SvgPath( svg, parc( ctx, 2 ), parcx( ctx, 3 ) );
}

// Set the pen for the outlines drawn after it. lRound gives round line ends and corners
// svgPen( nSvg, nStrokeWidth, cColor, [lRound] ) --> NIL
FUNC( SVGPEN )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGPEN" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ), "SVGPEN" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 3 ), "SVGPEN" );

   SvgPen( svg, parnd( ctx, 2 ), parc( ctx, 3 ), ARG_ISLOG( ctx, 4 ) && parl( ctx, 4 ) );
}

// The outline of a slice of a circle. Angles as in svgArc(), cColor overrides the pen color
// svgPie( nSvg, nCx, nCy, nR, nStartAngle, nEndAngle, [cColor] ) --> NIL
FUNC( SVGPIE )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGPIE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ) && ARG_ISNUM( ctx, 4 ), "SVGPIE" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 5 ) && ARG_ISNUM( ctx, 6 ), "SVGPIE" );
   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISCHAR( ctx, 7 ), "SVGPIE" );

   SvgPie( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parnd( ctx, 6 ), parcx( ctx, 7 ) );
}

// The outline of a polygon through the points { { nX, nY }, ... }. nRadius rounds the corners, cColor
// overrides the pen color
// svgPolygon( nSvg, aPoints, [nRadius], [cColor] ) --> NIL
FUNC( SVGPOLYGON )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );
   SVG_POINT *points;
   int count = 0;

   ARGCHECK( ctx, svg != NULL, "SVGPOLYGON" );
   ARGCHECK( ctx, ARG_ISARRAY( ctx, 2 ), "SVGPOLYGON" );
   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "SVGPOLYGON" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "SVGPOLYGON" );

   points = svgPoints( paritem( ctx, 2 ), &count );
   ARGCHECK( ctx, points != NULL, "SVGPOLYGON" );

   SvgPolygon( svg, points, count, parnd( ctx, 3 ), parcx( ctx, 4 ) );
   xfree( points );
}

// The outline of a rectangle drawn with the pen. nRadius rounds the corners, cColor overrides the pen color
// svgRect( nSvg, nX, nY, nWidth, nHeight, [nRadius], [cColor] ) --> NIL
FUNC( SVGRECT )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGRECT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGRECT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 4 ) && ARG_ISNUM( ctx, 5 ), "SVGRECT" );
   ARGCHECK_OPT( ctx, 6, ARG_ISNIL( ctx, 6 ) || ARG_ISNUM( ctx, 6 ), "SVGRECT" );
   ARGCHECK_OPT( ctx, 7, ARG_ISNIL( ctx, 7 ) || ARG_ISCHAR( ctx, 7 ), "SVGRECT" );

   SvgRect( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parnd( ctx, 4 ), parnd( ctx, 5 ), parnd( ctx, 6 ), parcx( ctx, 7 ) );
}

// Fill the whole image with cColor. It covers what was drawn before it
// svgSetBackground( nSvg, cColor ) --> NIL
FUNC( SVGSETBACKGROUND )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );

   ARGCHECK( ctx, svg != NULL, "SVGSETBACKGROUND" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 2 ), "SVGSETBACKGROUND" );

   SvgSetBackground( svg, parc( ctx, 2 ) );
}

// A text at nX, nY. nAlign is SVG_ALIGN_LEFT (default), SVG_ALIGN_CENTER or SVG_ALIGN_RIGHT of svg.ch,
// nLetterSpacing is the extra space between the letters in SVG units
// svgText( nSvg, nX, nY, cText, cFont, nSize, nFontWeight, cColor, [nAlign], [nLetterSpacing] ) --> NIL
FUNC( SVGTEXT )
{
   Svg *svg = svgHandle( parni( ctx, 1 ) );
   SvgTextStyle style = { parc( ctx, 5 ), parnd( ctx, 6 ), parni( ctx, 7 ),
                          parc( ctx, 8 ), parni( ctx, 9 ), parnd( ctx, 10 ) };

   ARGCHECK( ctx, svg != NULL, "SVGTEXT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 2 ) && ARG_ISNUM( ctx, 3 ), "SVGTEXT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 4 ) && ARG_ISCHAR( ctx, 5 ), "SVGTEXT" );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 6 ) && ARG_ISNUM( ctx, 7 ), "SVGTEXT" );
   ARGCHECK( ctx, ARG_ISCHAR( ctx, 8 ), "SVGTEXT" );
   ARGCHECK_OPT( ctx, 9, ARG_ISNIL( ctx, 9 ) || ARG_ISNUM( ctx, 9 ), "SVGTEXT" );
   ARGCHECK_OPT( ctx, 10, ARG_ISNIL( ctx, 10 ) || ARG_ISNUM( ctx, 10 ), "SVGTEXT" );

   SvgTextEx( svg, parnd( ctx, 2 ), parnd( ctx, 3 ), parc( ctx, 4 ), &style );
}
