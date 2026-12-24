/*
 * $DOC$
 * $NAME$
 * GtSetGlyph() example
 *
 * $ONELINER$
 * Shows a picture drawn in place of a character: "F" over "5" in one cell of a bar of keys.
 *
 * $DESCRIPTION$
 * GtSetGlyph() gives the character 0xE100 a picture of 10 by 20 pixels. The bar at the bottom of the screen
 * writes this character before "Copy", and the same character is shown again in other colors: the ink takes
 * the foreground color of the cell. In a text terminal GtSetGlyph() returns .F. and the bar shows "F5" as text.
 *
 * $EXAMPLES$
 * GtSetGlyph
 *
 * $IMAGE$
 *
 * $DOCEND$
 */

#include "inkey.ch"

#if OS_LINUX
   REQUEST GTXWC
#else
   REQUEST GTWVT
#endif

// A character of the private area of Unicode: no font has it
#define GLYPH_F5  0xE100

PROCEDURE Main()

   // "F" over "5" in one cell: "#" is the ink, "." is the background
   LOCAL cPicture := ;
      ".........." + ;
      "..######.." + ;
      "..##......" + ;
      "..##......" + ;
      "..#####..." + ;
      "..##......" + ;
      "..##......" + ;
      "..##......" + ;
      "..##......" + ;
      ".........." + ;
      ".........." + ;
      "..######.." + ;
      "..##......" + ;
      "..#####..." + ;
      "......##.." + ;
      "......##.." + ;
      "......##.." + ;
      "..##..##.." + ;
      "...####..." + ;
      ".........."
   LOCAL lDrawn := GtSetGlyph( GLYPH_F5, 10, 20, cPicture )
   LOCAL cKey := IIF( lDrawn, Chr( GLYPH_F5 ), "F5 " )

   GtSetTitle( "GtSetGlyph() example" )
   SetColor( "W/N" )
   Scroll()

   DispOutAt( 0, 0, "GtSetGlyph() returned " + IIF( lDrawn, ".T.: the picture is drawn", ".F.: the driver draws no pictures" ) )

   // The same character in other colors
   DispOutAt( 2, 0, cKey, "W+/B" )
   DispOutAt( 2, 4, cKey, "N/W" )
   DispOutAt( 2, 8, cKey, "GR+/R" )

   // The bar of keys
   DispOutAt( MaxRow(), 0, cKey, "W/N" )
   DispOutAt( MaxRow(), Len( cKey ), "Copy  ", "N/BG" )

   DispOutAt( 4, 0, "Press any key to exit." )
   Inkey( 0, INKEY_KEYBOARD )

RETURN
