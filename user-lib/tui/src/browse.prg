/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: browse.prg
 *
 */

#include "button.ch"
#include "inkey.ch"
#include "setcurs.ch"
#include "tbrowse.ch"
#include "tui.ch"
#include "internal.ch"

// The cells between the left edge of the control and its first column
#define BROWSE_MARGIN   1

// The cells between two columns
#define BROWSE_GAP      2

/* ---------------------------------------------------------------------------------------------
   __Browse: a browse of the current work area, a TBrowse of xDev. Enter calls the action; a row
   for which the block dimmed gives .T. is shown in other colors. The columns stand at the left
   edge of the control, one beside the other.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Browse FROM __Control

   // The TBrowse of the control
   DATA browse
   DATA dimmed
   DATA columns AS INT INIT 0
   // The cells of all the columns and of the gaps between them
   DATA total   AS INT INIT 0

   METHOD New( oWindow, nRow, nCol, nHeight, nWidth )
   METHOD Align()
   METHOD Column( cHeading, bValue, nWidth )
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Place( nTop, nLeft, nBottom, nRight )
   METHOD RowColors()
   METHOD Wheel( nStep )

ENDCLASS

// A browse of the work area that is current now; without a size it fills the client area
METHOD New( oWindow, nRow, nCol, nHeight, nWidth ) CLASS __Browse

   Super:New( oWindow, IIF( nRow == NIL, 0, nRow ), IIF( nCol == NIL, 0, nCol ) )
   ::height   := IIF( nHeight == NIL, 0, nHeight )
   ::width    := IIF( nWidth == NIL, 0, nWidth )
   ::canFocus := .T.

   ::browse           := TBrowseDB( 0, 0, 0, 0 )
   ::browse:colorSpec := ::Color( "browse" )
   ::browse:headSep   := Replicate( "─", BROWSE_GAP )
   ::browse:colSep    := Space( BROWSE_GAP )

   RETURN Self

// A click puts the cursor on the cell at the mouse, a double click on a cell calls the action
METHOD Click( nRow, nCol, lTwice ) CLASS __Browse

   LOCAL lCell

   IF ::columns == 0
      RETURN Self
   ENDIF

   lCell := ::browse:HitTest( nRow, nCol ) == HTCELL
   ::browse:ApplyKey( K_LBUTTONDOWN )
   ::browse:ForceStable()
   IF lTwice .AND. lCell .AND. ! Eof()
      ::window:Action( ::action )
   ENDIF

   RETURN Self

// Add a column: the heading, the block of the value and the width in cells; without nWidth the
// column is as wide as the value of the current record, or as its heading. A number stands at the
// right edge of its column: a TBrowse would cut the end of a number wider than the column
METHOD Column( cHeading, bValue, nWidth ) CLASS __Browse

   LOCAL oSelf   := Self
   LOCAL xValue  := Eval( bValue )
   LOCAL oColumn

   IF nWidth == NIL
      nWidth := Max( Len( cHeading ), __TuiValueWidth( xValue ) )
   ENDIF

   IF ValType( xValue ) == "N"
      oColumn := TBColumnNew( cHeading, {|| PadL( LTrim( Str( Eval( bValue ) ) ), nWidth ) } )
   ELSE
      oColumn := TBColumnNew( cHeading, bValue )
   ENDIF

   oColumn:width      := nWidth
   oColumn:colorBlock := {|| oSelf:RowColors() }
   ::browse:AddColumn( oColumn )

   ::total   += nWidth + IIF( ::columns > 0, BROWSE_GAP, 0 )
   ::columns += 1

   RETURN Self

// The record of the cursor goes down in the browse when rows under the last record are empty and
// records over the first row are not shown, as after a record was added at the end of the table
METHOD Align() CLASS __Browse

   LOCAL nRows  := ::browse:rowCount
   LOCAL nPos   := ::browse:rowPos
   LOCAL nRec   := RecNo()
   LOCAL nBelow := 0
   LOCAL nAbove := 0
   LOCAL i

   IF LastRec() == 0 .OR. Eof()
      RETURN Self
   ENDIF

   DO WHILE nBelow < nRows - nPos
      dbSkip( 1 )
      IF Eof()
         EXIT
      ENDIF

      nBelow++
   ENDDO

   dbGoto( nRec )
   IF nBelow >= nRows - nPos
      RETURN Self
   ENDIF

   DO WHILE nAbove < nRows - nBelow - 1
      dbSkip( -1 )
      IF Bof()
         EXIT
      ENDIF

      nAbove++
   ENDDO

   dbGoto( nRec )
   IF nAbove + 1 <= nPos
      RETURN Self
   ENDIF

   // the last record in the last row that it can take, then up to the record of the cursor
   ::browse:GoBottom()
   ::browse:ForceStable()
   FOR i := 1 TO nBelow
      ::browse:Up()
   NEXT

   ::browse:ForceStable()

   RETURN Self

// Draw the browse; lFull: also what is beside the columns, and every row is read again from the
// work area
METHOD Display( lFull ) CLASS __Browse

   LOCAL cColor := ::Color( "client" )
   LOCAL nAfter := ::browse:nRight + 1

   IF ::columns == 0
      RETURN Self
   ENDIF

   IF lFull
      // the margin and the cells after the last column are empty; the line under the headings goes on in them
      __TuiFill( ::top, ::left, ::bottom, ::left + BROWSE_MARGIN - 1, cColor )
      __TuiOut( ::top + 1, ::left, Replicate( "─", BROWSE_MARGIN ), NIL, cColor )
      IF nAfter <= ::right
         __TuiFill( ::top, nAfter, ::bottom, ::right, cColor )
         __TuiOut( ::top + 1, nAfter, Replicate( "─", ::right - nAfter + 1 ), NIL, cColor )
      ENDIF

      ::Align()
      ::browse:Invalidate()
      ::browse:RefreshAll()
   ENDIF

   ::browse:ForceStable()

   RETURN Self

// The keys of a TBrowse move in the browse, Enter calls the action; Esc is left to the window
METHOD OnKey( nKey ) CLASS __Browse

   IF ::columns == 0 .OR. nKey == K_ESC
      RETURN KEY_IGNORED
   ENDIF

   IF nKey == K_ENTER .AND. ::action != NIL
      IF ! Eof()
         ::window:Action( ::action )
      ENDIF

      RETURN KEY_HANDLED
   ENDIF

   IF ::browse:ApplyKey( nKey ) != TBR_CONTINUE
      RETURN KEY_IGNORED
   ENDIF

   RETURN KEY_HANDLED

// Give the TBrowse its place on the screen: as wide as its columns, inside the control. A TBrowse
// puts its columns in the middle of its area, so a wider one would move them from the left edge
METHOD Place( nTop, nLeft, nBottom, nRight ) CLASS __Browse

   Super:Place( nTop, nLeft, nBottom, nRight )
   ::browse:nTop    := ::top
   ::browse:nLeft   := ::left + BROWSE_MARGIN
   ::browse:nBottom := ::bottom
   ::browse:nRight  := Min( ::right, ::left + BROWSE_MARGIN + ::total - 1 )

   RETURN Self

// The colors of the row being drawn: the third and the fourth of the browse for a dimmed row
METHOD RowColors() CLASS __Browse

   IF ::dimmed != NIL .AND. Eval( ::dimmed )
      RETURN { 3, 4 }
   ENDIF

   RETURN { 1, 2 }

// The wheel of the mouse moves the cursor by a row, nStep -1 up or 1 down
METHOD Wheel( nStep ) CLASS __Browse

   IF ::columns > 0
      ::browse:ApplyKey( IIF( nStep < 0, K_UP, K_DOWN ) )
      ::browse:ForceStable()
   ENDIF

   RETURN Self
