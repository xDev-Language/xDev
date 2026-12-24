/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: list.prg
 *
 */

#include "inkey.ch"
#include "setcurs.ch"
#include "tui.ch"
#include "internal.ch"

/* The most rows of the list a combo opens */
#define COMBO_ROWS  8

/* ---------------------------------------------------------------------------------------------
   __List: a list of texts; the variable holds the position of the chosen one, 0 for none. The
   keys of the cursor and the first letter of an item choose; Enter and a double click call the
   action of the list.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __List FROM __Control

   DATA items  AS ARRAY
   // The first item shown
   DATA first  AS INT  INIT 1
   // The chosen item the list was scrolled to
   DATA shown  AS INT  INIT 0

   METHOD New( oWindow, nRow, nCol, nHeight, nWidth, aItems, bVar )
   METHOD Click( nRow, nCol, lTwice )
   METHOD Current()
   METHOD Display( lFull )
   METHOD Find( cChar, nFrom )
   METHOD Move( nPos )
   METHOD OnKey( nKey )
   METHOD Wheel( nStep )

ENDCLASS

// A list of aItems with the position of the chosen one in the variable of bVar; nHeight and nWidth
// of 0 or less go to the edge of the client area
METHOD New( oWindow, nRow, nCol, nHeight, nWidth, aItems, bVar ) CLASS __List

   Super:New( oWindow, nRow, nCol )
   ::height   := IIF( nHeight == NIL, 0, nHeight )
   ::width    := IIF( nWidth == NIL, 0, nWidth )
   ::items    := aItems
   ::bind     := bVar
   ::canFocus := .T.

   RETURN Self

// The position of the chosen item; 0: none
METHOD Current() CLASS __List

   LOCAL nPos := Eval( ::bind )

   IF ValType( nPos ) != "N" .OR. nPos < 1 .OR. nPos > Len( ::items )
      RETURN 0
   ENDIF

   RETURN Int( nPos )

// Choose the item at nPos, or the nearest one of the list
METHOD Move( nPos ) CLASS __List

   nPos := Max( 1, Min( nPos, Len( ::items ) ) )
   IF Len( ::items ) > 0 .AND. nPos != ::Current()
      Eval( ::bind, nPos )
   ENDIF

   RETURN Self

// The position of the next item after nFrom that begins with cChar, around the end of the list;
// 0: there is none
METHOD Find( cChar, nFrom ) CLASS __List

   LOCAL nCount := Len( ::items )
   LOCAL nPos
   LOCAL i

   FOR i := 1 TO nCount
      nPos := ( nFrom + i - 1 ) % nCount + 1
      IF Lower( Left( LTrim( ::items[ nPos ] ), 1 ) ) == Lower( cChar )
         RETURN nPos
      ENDIF
   NEXT

   RETURN 0

// Draw the items; the list scrolls to a newly chosen item
METHOD Display( lFull ) CLASS __List

   LOCAL nCurrent := ::Current()
   LOCAL nHeight  := ::bottom - ::top + 1

   Unused( lFull )
   IF nCurrent != ::shown
      ::shown := nCurrent
      ::first := __TuiScroll( ::first, nCurrent, nHeight )
   ENDIF

   __TuiItems( ::items, ::top, ::left, ::bottom, ::right, ::first, nCurrent, ::Color( "list" ), ;
               ::Color( IIF( ::hasFocus, "listOn", "listSel" ) ) )

   RETURN Self

// The keys of the cursor, Enter for the action and the first letter of an item
METHOD OnKey( nKey ) CLASS __List

   LOCAL nCurrent := ::Current()
   LOCAL nHeight  := ::bottom - ::top + 1
   LOCAL cChar
   LOCAL nPos

   DO CASE
   CASE nKey == K_UP
      ::Move( nCurrent - 1 )
   CASE nKey == K_DOWN
      ::Move( nCurrent + 1 )
   CASE nKey == K_PGUP
      ::Move( nCurrent - nHeight )
   CASE nKey == K_PGDN
      ::Move( nCurrent + nHeight )
   CASE nKey == K_HOME
      ::Move( 1 )
   CASE nKey == K_END
      ::Move( Len( ::items ) )
   CASE nKey == K_ENTER .AND. ::action != NIL
      IF Len( ::items ) > 0
         ::window:Action( ::action )
      ENDIF
   OTHERWISE
      cChar := GtKeyChar( nKey )
      nPos  := IIF( Len( cChar ) == 0 .OR. Asc( cChar ) <= 32, 0, ::Find( cChar, nCurrent ) )
      IF nPos == 0
         RETURN KEY_IGNORED
      ENDIF

      ::Move( nPos )
   ENDCASE

   RETURN KEY_HANDLED

// A click chooses the item, the second click of a double click calls the action
METHOD Click( nRow, nCol, lTwice ) CLASS __List

   LOCAL nPos := ::first + nRow - ::top

   Unused( nCol )
   IF nPos <= Len( ::items )
      ::Move( nPos )
      IF lTwice
         ::window:Action( ::action )
      ENDIF
   ENDIF

   RETURN Self

// The wheel scrolls the list; the chosen item stays
METHOD Wheel( nStep ) CLASS __List

   LOCAL nHeight := ::bottom - ::top + 1

   ::first := Max( 1, Min( ::first + nStep, Len( ::items ) - nHeight + 1 ) )

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Combo: one row with the chosen item of a list. Up, Down and the first letter of an item
   choose; Space, F4, Alt+Down and a click open the list under the control.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Combo FROM __List

   METHOD New( oWindow, nRow, nCol, nWidth, aItems, bVar )
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Open()
   METHOD Wheel( nStep )

ENDCLASS

// A combo of aItems; without nWidth it is as wide as the longest item and its arrow
METHOD New( oWindow, nRow, nCol, nWidth, aItems, bVar ) CLASS __Combo

   LOCAL cItem

   Super:New( oWindow, nRow, nCol, 1, nWidth, aItems, bVar )
   IF nWidth == NIL
      FOR EACH cItem IN aItems
         ::width := Max( ::width, Len( cItem ) + 3 )
      NEXT
   ENDIF

   RETURN Self

// Draw the chosen item and the arrow
METHOD Display( lFull ) CLASS __Combo

   LOCAL nCurrent := ::Current()
   LOCAL nWidth   := ::right - ::left

   Unused( lFull )
   __TuiOut( ::top, ::left, " " + IIF( nCurrent > 0, ::items[ nCurrent ], "" ), nWidth, ;
             ::Color( IIF( ! ::enabled, "buttonOff", IIF( ::hasFocus, "listOn", "list" ) ) ) )
   __TuiOut( ::top, ::right, "▼", 1, ::Color( "button" ) )

   RETURN Self

// Space, F4 and Alt+Down open the list; Enter goes to the next control
METHOD OnKey( nKey ) CLASS __Combo

   DO CASE
   CASE nKey == K_SPACE .OR. nKey == K_F4 .OR. nKey == K_ALT_DOWN
      ::Open()
      RETURN KEY_HANDLED
   CASE nKey == K_ENTER .OR. nKey == K_PGUP .OR. nKey == K_PGDN
      RETURN KEY_IGNORED
   ENDCASE

   RETURN Super:OnKey( nKey )

// A click opens the list
METHOD Click( nRow, nCol, lTwice ) CLASS __Combo

   Unused( nRow, nCol )
   IF ! lTwice
      ::Open()
   ENDIF

   RETURN Self

// The wheel chooses the item before or after
METHOD Wheel( nStep ) CLASS __Combo

   RETURN ::Move( ::Current() + nStep )

// Show the list under the control, or over it when there is no room, and read the keys until an
// item is chosen: Enter, Space or a click. Esc, F4 and a click beside the list leave the choice
METHOD Open() CLASS __Combo

   LOCAL oApp     := ::window:app
   LOCAL nCount   := Len( ::items )
   LOCAL nHeight  := Min( nCount, COMBO_ROWS )
   LOCAL nTop     := ::top + 1
   LOCAL nCurrent := Max( ::Current(), 1 )
   LOCAL nFirst   := 1
   LOCAL nChosen  := 0
   LOCAL lClose   := .F.
   LOCAL cChar
   LOCAL nKey
   LOCAL nPos

   IF nCount == 0
      RETURN Self
   ENDIF

   IF nTop + nHeight - 1 > MaxRow()
      nTop := Max( ::top - nHeight, 0 )
   ENDIF

   DO WHILE .T.
      nFirst := __TuiScroll( nFirst, nCurrent, nHeight )
      DispBegin()
      __TuiItems( ::items, nTop, ::left, nTop + nHeight - 1, ::right, nFirst, nCurrent, ::Color( "list" ), ::Color( "listOn" ) )
      DispEnd()
      SetCursor( SC_NONE )

      nKey := oApp:ReadKey()
      DO CASE
      CASE nKey == K_UP .OR. nKey == K_MWFORWARD
         nCurrent := Max( nCurrent - 1, 1 )
      CASE nKey == K_DOWN .OR. nKey == K_MWBACKWARD
         nCurrent := Min( nCurrent + 1, nCount )
      CASE nKey == K_PGUP
         nCurrent := Max( nCurrent - nHeight, 1 )
      CASE nKey == K_PGDN
         nCurrent := Min( nCurrent + nHeight, nCount )
      CASE nKey == K_HOME
         nCurrent := 1
      CASE nKey == K_END
         nCurrent := nCount
      CASE nKey == K_ENTER .OR. nKey == K_SPACE
         nChosen := nCurrent
         EXIT
      CASE nKey == K_ESC .OR. nKey == K_F4 .OR. nKey == K_TAB .OR. nKey == K_RESIZE
         EXIT
      CASE nKey == K_CLOSE
         lClose := .T.
         EXIT
      CASE nKey == K_LBUTTONDOWN .OR. nKey == K_LDBLCLK
         IF MRow() >= nTop .AND. MRow() < nTop + nHeight .AND. MCol() >= ::left .AND. MCol() <= ::right
            nChosen := nFirst + MRow() - nTop
         ENDIF

         EXIT
      OTHERWISE
         cChar := GtKeyChar( nKey )
         nPos  := IIF( Len( cChar ) == 0 .OR. Asc( cChar ) <= 32, 0, ::Find( cChar, nCurrent ) )
         IF nPos > 0
            nCurrent := nPos
         ENDIF
      ENDCASE
   ENDDO

   oApp:dirty := .T.
   IF nChosen > 0
      ::Move( nChosen )
   ENDIF

   IF lClose
      oApp:CloseAll()
   ENDIF

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   Functions of the lists
   --------------------------------------------------------------------------------------------- */

// Draw the items of aItems from nFirst in the area, one in a row; the one at nCurrent in cColorOn
FUNCTION __TuiItems( aItems, nTop, nLeft, nBottom, nRight, nFirst, nCurrent, cColor, cColorOn )

   LOCAL nWidth := nRight - nLeft + 1
   LOCAL nRow
   LOCAL nPos

   FOR nRow := nTop TO nBottom
      nPos := nFirst + nRow - nTop
      __TuiOut( nRow, nLeft, IIF( nPos <= Len( aItems ), " " + aItems[ nPos ], "" ), nWidth, ;
                IIF( nPos == nCurrent, cColorOn, cColor ) )
   NEXT

   RETURN NIL

// The first row shown of a list of nHeight rows, from nFirst, so the row nCurrent is shown
FUNCTION __TuiScroll( nFirst, nCurrent, nHeight )

   IF nCurrent < 1
      RETURN nFirst
   ENDIF

   nFirst := Min( nFirst, nCurrent )
   IF nCurrent > nFirst + nHeight - 1
      nFirst := nCurrent - nHeight + 1
   ENDIF

   RETURN Max( nFirst, 1 )
