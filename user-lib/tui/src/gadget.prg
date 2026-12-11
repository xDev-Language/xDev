/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: gadget.prg
 *
 */

#include "tui.ch"
#include "internal.ch"

// The pictures take characters of the private area of Unicode, one for each cell
#define GADGET_FIRST   0xE000

// The pixels from the outer line of the frame of a window to its inner line
#define FRAME_BAND     3

// A gadget: its name, the characters of the font, the cells of its picture
#define GADGET_NAME    1
#define GADGET_SYMBOL  2
#define GADGET_CELLS   3

/* ---------------------------------------------------------------------------------------------
   The gadgets: the boxes of a title bar, the check box, the radio button and the frame of
   a window. On a driver that draws in pixels they are pictures, made here for the cell of the
   screen and given to the driver with GtSetGlyph(); in a terminal they are characters of the
   font. Inside xDev TUI.
   --------------------------------------------------------------------------------------------- */

STATIC lReady := .F.
STATIC lDrawn := .F.
STATIC hText

// .T.: the gadgets are pictures; .F.: characters of the font
FUNCTION __TuiPictures()

   IF ! lReady
      GadgetInit()
   ENDIF

   RETURN lDrawn

// The text of a gadget, by its name
FUNCTION __TuiGadget( cName )

   IF ! lReady
      GadgetInit()
   ENDIF

   RETURN hText[ cName ]

// Make the text of every gadget; where the driver draws in pixels, give it the pictures, the part
// of each cell as the glyph of its own character
STATIC PROCEDURE GadgetInit()

   LOCAL aGadgets := { ;
      { "system",      "[─]", 2 }, ;
      { "minimize",    "[▼]", 2 }, ;
      { "maximize",    "[▲]", 2 }, ;
      { "restore",     "[↕]", 2 }, ;
      { "checkOff",    "[ ]", 2 }, ;
      { "checkOn",     "[x]", 2 }, ;
      { "radioOff",    "( )", 2 }, ;
      { "radioOn",     "(•)", 2 }, ;
      { "left",        "│",   1 }, ;
      { "right",       "│",   1 }, ;
      { "top",         "─",   1 }, ;
      { "bottom",      "─",   1 }, ;
      { "topLeft",     "┌",   1 }, ;
      { "topRight",    "┐",   1 }, ;
      { "bottomLeft",  "└",   1 }, ;
      { "bottomRight", "┘",   1 } }
   LOCAL nWidth  := 0
   LOCAL nHeight := 0
   LOCAL nCode   := GADGET_FIRST
   LOCAL aGadget
   LOCAL aPicture
   LOCAL cText
   LOCAL nPart

   lReady := .T.
   lDrawn := GtIsGraphic()
   hText  := { "none" => "" }

   IF lDrawn
      nWidth  := GtGetFontWidth()
      nHeight := GtGetFontSize()
      lDrawn  := nWidth >= 6 .AND. nHeight >= 10
   ENDIF

   FOR EACH aGadget IN aGadgets
      cText := ""
      IF lDrawn
         aPicture := Picture( aGadget[ GADGET_NAME ], nWidth * aGadget[ GADGET_CELLS ], nHeight )
      ENDIF

      FOR nPart := 0 TO aGadget[ GADGET_CELLS ] - 1
         IF lDrawn
            lDrawn := GtSetGlyph( nCode, nWidth, nHeight, CellOf( aPicture, nPart * nWidth, nWidth ) )
            cText  += Chr( nCode )
            nCode++
         ENDIF
      NEXT

      hText[ aGadget[ GADGET_NAME ] ] := cText
   NEXT

   // one picture the driver did not take: every gadget is characters
   IF ! lDrawn
      FOR EACH aGadget IN aGadgets
         hText[ aGadget[ GADGET_NAME ] ] := aGadget[ GADGET_SYMBOL ]
      NEXT
   ENDIF

   RETURN

/* ---------------------------------------------------------------------------------------------
   The pictures: an array of rows, each a text of "#" for the ink and "." for the background
   --------------------------------------------------------------------------------------------- */

// The picture of a gadget, nWidth by nHeight pixels
STATIC FUNCTION Picture( cName, nWidth, nHeight )

   LOCAL aPicture := Array( nHeight )
   LOCAL nMiddle  := Int( nWidth / 2 )
   LOCAL nCenter  := Int( nHeight / 2 )
   LOCAL nHalf    := Max( 2, Int( Min( nWidth, nHeight ) / 4 ) )
   LOCAL nSide    := Min( nWidth, nHeight ) - 6
   LOCAL nLeft    := Int( ( nWidth - nSide ) / 2 )
   LOCAL nTop     := Int( ( nHeight - nSide ) / 2 )
   LOCAL lLeft
   LOCAL lRight
   LOCAL lTop
   LOCAL lBottom
   LOCAL nFirst
   LOCAL nLast
   LOCAL nUpper
   LOCAL nLower
   LOCAL i

   AFill( aPicture, Replicate( ".", nWidth ) )

   DO CASE
   CASE cName == "system"
      Outline( aPicture, 0, 0, nWidth - 1, nHeight - 1 )
      Fill( aPicture, nMiddle - nHalf, nCenter - 1, nMiddle + nHalf - 1, nCenter )
   CASE cName == "minimize"
      Outline( aPicture, 0, 0, nWidth - 1, nHeight - 1 )
      Triangle( aPicture, nMiddle, nCenter - Int( nHalf / 2 ), nHalf, 1 )
   CASE cName == "maximize"
      Outline( aPicture, 0, 0, nWidth - 1, nHeight - 1 )
      Triangle( aPicture, nMiddle, nCenter + Int( nHalf / 2 ) - 1, nHalf, -1 )
   CASE cName == "restore"
      Outline( aPicture, 0, 0, nWidth - 1, nHeight - 1 )
      Triangle( aPicture, nMiddle, nCenter - 2, nHalf - 1, -1 )
      Triangle( aPicture, nMiddle, nCenter + 1, nHalf - 1, 1 )
   CASE cName == "checkOff" .OR. cName == "checkOn"
      Outline( aPicture, nLeft, nTop, nLeft + nSide - 1, nTop + nSide - 1 )
      IF cName == "checkOn"
         // the two diagonals of the square, two pixels thick
         FOR i := 2 TO nSide - 3
            Fill( aPicture, nLeft + i, nTop + i, nLeft + Min( i + 1, nSide - 3 ), nTop + i )
            Fill( aPicture, nLeft + Max( nSide - 2 - i, 2 ), nTop + i, nLeft + nSide - 1 - i, nTop + i )
         NEXT
      ENDIF
   CASE cName == "radioOff" .OR. cName == "radioOn"
      Circle( aPicture, nLeft, nTop, nSide, .F. )
      IF cName == "radioOn"
         Circle( aPicture, nLeft + 3, nTop + 3, nSide - 6, .T. )
      ENDIF
   OTHERWISE
      // the frame of a window: a line at the outer side of the cells and a second one inside it
      lLeft   := "eft" $ cName
      lRight  := "ight" $ cName
      lTop    := "top" $ cName
      lBottom := "bottom" $ cName
      nFirst  := IIF( lLeft, FRAME_BAND, 0 )
      nLast   := IIF( lRight, nWidth - 1 - FRAME_BAND, nWidth - 1 )
      nUpper  := IIF( lTop, FRAME_BAND, 0 )
      nLower  := IIF( lBottom, nHeight - 1 - FRAME_BAND, nHeight - 1 )

      IF lLeft
         Fill( aPicture, 0, 0, 0, nHeight - 1 )
         Fill( aPicture, FRAME_BAND, nUpper, FRAME_BAND, nLower )
      ENDIF

      IF lRight
         Fill( aPicture, nWidth - 1, 0, nWidth - 1, nHeight - 1 )
         Fill( aPicture, nWidth - 1 - FRAME_BAND, nUpper, nWidth - 1 - FRAME_BAND, nLower )
      ENDIF

      IF lTop
         Fill( aPicture, 0, 0, nWidth - 1, 0 )
         Fill( aPicture, nFirst, FRAME_BAND, nLast, FRAME_BAND )
      ENDIF

      IF lBottom
         Fill( aPicture, 0, nHeight - 1, nWidth - 1, nHeight - 1 )
         Fill( aPicture, nFirst, nHeight - 1 - FRAME_BAND, nLast, nHeight - 1 - FRAME_BAND )
      ENDIF
   ENDCASE

   RETURN aPicture

// The pixels of one cell of a picture, from the column nFrom, row after row
STATIC FUNCTION CellOf( aPicture, nFrom, nWidth )

   LOCAL cCell := ""
   LOCAL cRow

   FOR EACH cRow IN aPicture
      cCell += SubStr( cRow, nFrom + 1, nWidth )
   NEXT

   RETURN cCell

// Ink in the pixels from nLeft, nTop to nRight, nBottom, counted from 0; what lies beside the
// picture is left out
STATIC PROCEDURE Fill( aPicture, nLeft, nTop, nRight, nBottom )

   LOCAL nWidth := Len( aPicture[ 1 ] )
   LOCAL nRow

   nLeft  := Max( nLeft, 0 )
   nRight := Min( nRight, nWidth - 1 )
   IF nRight < nLeft
      RETURN
   ENDIF

   FOR nRow := Max( nTop, 0 ) TO Min( nBottom, Len( aPicture ) - 1 )
      aPicture[ nRow + 1 ] := Stuff( aPicture[ nRow + 1 ], nLeft + 1, nRight - nLeft + 1, Replicate( "#", nRight - nLeft + 1 ) )
   NEXT

   RETURN

// The four sides of a rectangle, one pixel thick
STATIC PROCEDURE Outline( aPicture, nLeft, nTop, nRight, nBottom )

   Fill( aPicture, nLeft, nTop, nRight, nTop )
   Fill( aPicture, nLeft, nBottom, nRight, nBottom )
   Fill( aPicture, nLeft, nTop, nLeft, nBottom )
   Fill( aPicture, nRight, nTop, nRight, nBottom )

   RETURN

// A triangle of nRows rows around the column nMiddle; its widest row is nTop, the next rows go
// down with nStep 1 or up with -1 and get narrower
STATIC PROCEDURE Triangle( aPicture, nMiddle, nTop, nRows, nStep )

   LOCAL i

   FOR i := 0 TO nRows - 1
      Fill( aPicture, nMiddle - nRows + i, nTop + i * nStep, nMiddle + nRows - 1 - i, nTop + i * nStep )
   NEXT

   RETURN

// A circle in the square of nSide pixels at nLeft, nTop; lFilled: a disc
STATIC PROCEDURE Circle( aPicture, nLeft, nTop, nSide, lFilled )

   LOCAL nRadius := ( nSide - 1 ) / 2
   LOCAL nDistance
   LOCAL nX
   LOCAL nY

   FOR nY := 0 TO nSide - 1
      FOR nX := 0 TO nSide - 1
         nDistance := Sqrt( ( nX - nRadius ) ^ 2 + ( nY - nRadius ) ^ 2 )
         IF IIF( lFilled, nDistance <= nRadius + 0.3, Abs( nDistance - nRadius ) < 0.6 )
            Fill( aPicture, nLeft + nX, nTop + nY, nLeft + nX, nTop + nY )
         ENDIF
      NEXT
   NEXT

   RETURN
