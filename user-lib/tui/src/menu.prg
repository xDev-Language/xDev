/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: menu.prg
 *
 */

#include "box.ch"
#include "inkey.ch"
#include "setcurs.ch"
#include "tui.ch"
#include "internal.ch"

/* ---------------------------------------------------------------------------------------------
   __Menu: a menu of the menu bar of a window. Its key opens it; a menu without items calls its
   action. The key of an item calls the action of the item also when the menu is closed, and the
   name of the key is shown beside the label. A label is plain text: no character of it is
   special.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Menu

   DATA label   AS STRING  INIT ""
   DATA key     AS INT     INIT 0
   DATA action
   // { { cLabel, nKey, bAction, bWhen }, ... }; a line has no label
   DATA items   AS ARRAY
   // The first column in the menu bar, set when the bar is drawn
   DATA col     AS INT     INIT 0

   METHOD New( cLabel, nKey, bAction )
   METHOD Item( cLabel, nKey, bAction, bWhen )
   METHOD Line()

   METHOD CanChoose( nPos )
   METHOD Hot( nPos )
   METHOD Step( nFrom, nStep )

ENDCLASS

// A menu without items
METHOD New( cLabel, nKey, bAction ) CLASS __Menu

   ::items  := {}
   ::label  := cLabel
   ::action := bAction
   IF nKey != NIL
      ::key := nKey
   ENDIF

   RETURN Self

// Add an item; nKey 0: no key; without bWhen the item is always enabled, with it when it gives .T.
METHOD Item( cLabel, nKey, bAction, bWhen ) CLASS __Menu

   AAdd( ::items, { cLabel, IIF( nKey == NIL, 0, nKey ), bAction, bWhen } )

   RETURN Self

// Add a line between the items
METHOD Line() CLASS __Menu

   AAdd( ::items, { NIL, 0, NIL, NIL } )

   RETURN Self

// .T.: the item at nPos can be chosen
METHOD CanChoose( nPos ) CLASS __Menu

   LOCAL aItem

   IF nPos < 1 .OR. nPos > Len( ::items )
      RETURN .F.
   ENDIF

   aItem := ::items[ nPos ]
   IF aItem[ ITEM_LABEL ] == NIL
      RETURN .F.
   ENDIF

   RETURN aItem[ ITEM_WHEN ] == NIL .OR. Eval( aItem[ ITEM_WHEN ] )

// The position in its label of the letter that chooses the item at nPos while the menu is open:
// the first letter or digit that no item before it has; 0: none
METHOD Hot( nPos ) CLASS __Menu

   LOCAL cUsed := ""
   LOCAL nHot  := 0
   LOCAL cLabel
   LOCAL cChar
   LOCAL i
   LOCAL n

   FOR i := 1 TO nPos
      nHot   := 0
      cLabel := ::items[ i ][ ITEM_LABEL ]
      IF cLabel == NIL
         LOOP
      ENDIF

      FOR n := 1 TO Len( cLabel )
         cChar := Lower( SubStr( cLabel, n, 1 ) )
         IF ( IsAlpha( cChar ) .OR. IsDigit( cChar ) ) .AND. ! cChar $ cUsed
            cUsed += cChar
            nHot  := n
            EXIT
         ENDIF
      NEXT
   NEXT

   RETURN nHot

// The next item that can be chosen, by nStep 1 or -1 from nFrom, around the ends; 0: there is none
METHOD Step( nFrom, nStep ) CLASS __Menu

   LOCAL nPos := nFrom
   LOCAL i

   FOR i := 1 TO Len( ::items )
      nPos += nStep
      IF nPos < 1
         nPos := Len( ::items )
      ELSEIF nPos > Len( ::items )
         nPos := 1
      ENDIF

      IF ::CanChoose( nPos )
         RETURN nPos
      ENDIF
   NEXT

   RETURN 0

/* ---------------------------------------------------------------------------------------------
   __MenuBar: the menus of a window, in the row under its title.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __MenuBar

   DATA window
   DATA menus    AS ARRAY
   // The first item shown of an open menu that is longer than the screen
   DATA first    AS INT  INIT 1
   // The key that ended Run()
   DATA lastKey  AS INT  INIT 0
   // { nTop, nLeft, nBottom, nRight } of the box of the open menu
   DATA box      AS ARRAY
   // 0 or more: the menu bar is not shown and its menu opens under this row, as the menu of the
   // system of a window does
   DATA popupRow AS INT  INIT -1

   METHOD New( oWindow )
   METHOD Add( oMenu )
   METHOD Draw( nSelected )
   METHOD DrawItems( oMenu, nCurrent )
   METHOD ItemAt( oMenu, nRow, nCol )
   METHOD ItemOfKey( nKey )
   METHOD MenuAt( nCol )
   METHOD MenuOfKey( nKey )
   METHOD Run( nPos )

ENDCLASS

// The menu bar of oWindow, without menus
METHOD New( oWindow ) CLASS __MenuBar

   ::window := oWindow
   ::menus  := {}
   ::box    := { 0, 0, 0, 0 }

   RETURN Self

// Add a menu at the end of the bar
METHOD Add( oMenu ) CLASS __MenuBar

   AAdd( ::menus, oMenu )

   RETURN oMenu

// Draw the bar; nSelected is the position of the open menu, 0: none. The letter of a key of Alt
// with a letter is shown in another color when the label has it
METHOD Draw( nSelected ) CLASS __MenuBar

   LOCAL oWindow := ::window
   LOCAL hColors := oWindow:app:colors
   LOCAL nRow    := oWindow:MenuRow()
   LOCAL nLeft   := oWindow:left + IIF( oWindow:border, 1, 0 )
   LOCAL nRight  := oWindow:right - IIF( oWindow:border, 1, 0 )
   LOCAL nCol    := nLeft + 1
   LOCAL oMenu
   LOCAL cLetter
   LOCAL nHot
   LOCAL i

   IF ::popupRow >= 0
      RETURN Self
   ENDIF

   __TuiOut( nRow, nLeft, "", nRight - nLeft + 1, hColors[ "menu" ] )
   FOR i := 1 TO Len( ::menus )
      oMenu     := ::menus[ i ]
      oMenu:col := nCol
      __TuiOut( nRow, nCol, Left( " " + oMenu:label + " ", Max( nRight - nCol + 1, 0 ) ), NIL, ;
                hColors[ IIF( i == nSelected, "menuSel", "menu" ) ] )

      cLetter := __TuiAltLetter( oMenu:key )
      nHot    := IIF( cLetter == "", 0, At( cLetter, Lower( oMenu:label ) ) )
      IF i != nSelected .AND. nHot > 0 .AND. nCol + nHot <= nRight
         __TuiOut( nRow, nCol + nHot, SubStr( oMenu:label, nHot, 1 ), NIL, hColors[ "menuHot" ] )
      ENDIF

      nCol += Len( oMenu:label ) + 2
   NEXT

   RETURN Self

// Draw the items of the open menu in a box under the bar, kept on the screen, the names of their
// keys on the right; nCurrent is the item under the bar of the menu. An arrow in the box shows
// that there are more items before or after the ones shown
METHOD DrawItems( oMenu, nCurrent ) CLASS __MenuBar

   LOCAL hColors := ::window:app:colors
   LOCAL nCount  := Len( oMenu:items )
   LOCAL nLabel  := 0
   LOCAL nKeys   := 0
   LOCAL aItem
   LOCAL cColor
   LOCAL cKey
   LOCAL nInner
   LOCAL nTop
   LOCAL nLeft
   LOCAL nBottom
   LOCAL nRight
   LOCAL nRows
   LOCAL nRow
   LOCAL nHot
   LOCAL i

   FOR EACH aItem IN oMenu:items
      IF aItem[ ITEM_LABEL ] != NIL
         nLabel := Max( nLabel, Len( aItem[ ITEM_LABEL ] ) )
         nKeys  := Max( nKeys, Len( __TuiKeyName( aItem[ ITEM_KEY ] ) ) )
      ENDIF
   NEXT

   nInner  := nLabel + IIF( nKeys > 0, nKeys + 2, 0 ) + 2
   nTop    := IIF( ::popupRow >= 0, ::popupRow, ::window:MenuRow() ) + 1
   nLeft   := Max( 0, IIF( oMenu:col + nInner + 1 > MaxCol(), MaxCol() - nInner - 1, oMenu:col ) )
   nBottom := Max( nTop + 2, Min( nTop + nCount + 1, MaxRow() ) )
   nRight  := nLeft + nInner + 1
   nRows   := nBottom - nTop - 1

   IF nCurrent >= ::first + nRows
      ::first := nCurrent - nRows + 1
   ENDIF

   IF nCurrent > 0 .AND. nCurrent < ::first
      ::first := nCurrent
   ENDIF

   ::first := Max( 1, Min( ::first, nCount - nRows + 1 ) )

   ::box := { nTop, nLeft, nBottom, nRight }
   DispBox( nTop, nLeft, nBottom, nRight, B_SINGLE, hColors[ "menu" ] )
   IF ::first > 1
      __TuiOut( nTop, nRight - 1, "▲", NIL, hColors[ "menu" ] )
   ENDIF

   IF ::first + nRows - 1 < nCount
      __TuiOut( nBottom, nRight - 1, "▼", NIL, hColors[ "menu" ] )
   ENDIF

   FOR i := ::first TO Min( ::first + nRows - 1, nCount )
      aItem := oMenu:items[ i ]
      nRow  := nTop + 1 + i - ::first

      IF aItem[ ITEM_LABEL ] == NIL
         __TuiOut( nRow, nLeft, "├" + Replicate( "─", nInner ) + "┤", NIL, hColors[ "menu" ] )
         LOOP
      ENDIF

      cColor := hColors[ IIF( i == nCurrent, "menuSel", IIF( oMenu:CanChoose( i ), "menu", "menuOff" ) ) ]
      cKey   := __TuiKeyName( aItem[ ITEM_KEY ] )
      __TuiOut( nRow, nLeft + 1, " " + aItem[ ITEM_LABEL ], nInner, cColor )
      __TuiOut( nRow, nRight - 1 - Len( cKey ), cKey, NIL, cColor )

      nHot := oMenu:Hot( i )
      IF i != nCurrent .AND. nHot > 0 .AND. oMenu:CanChoose( i )
         __TuiOut( nRow, nLeft + 1 + nHot, SubStr( aItem[ ITEM_LABEL ], nHot, 1 ), NIL, hColors[ "menuHot" ] )
      ENDIF
   NEXT

   RETURN Self

// The position of the item of the open menu at nRow, nCol of the screen that can be chosen; 0: none
METHOD ItemAt( oMenu, nRow, nCol ) CLASS __MenuBar

   LOCAL nItem := ::first + nRow - ::box[ 1 ] - 1

   IF nRow > ::box[ 1 ] .AND. nRow < ::box[ 3 ] .AND. nCol > ::box[ 2 ] .AND. nCol < ::box[ 4 ] .AND. oMenu:CanChoose( nItem )
      RETURN nItem
   ENDIF

   RETURN 0

// The position of the menu at the column nCol of the bar; 0: none
METHOD MenuAt( nCol ) CLASS __MenuBar

   LOCAL i

   IF nCol > ::window:right - IIF( ::window:border, 1, 0 )
      RETURN 0
   ENDIF

   FOR i := 1 TO Len( ::menus )
      IF nCol >= ::menus[ i ]:col .AND. nCol <= ::menus[ i ]:col + Len( ::menus[ i ]:label ) + 1
         RETURN i
      ENDIF
   NEXT

   RETURN 0

// The item of the menus that has the key and can be chosen; NIL: none
METHOD ItemOfKey( nKey ) CLASS __MenuBar

   LOCAL oMenu
   LOCAL i

   IF nKey == 0
      RETURN NIL
   ENDIF

   FOR EACH oMenu IN ::menus
      FOR i := 1 TO Len( oMenu:items )
         IF oMenu:items[ i ][ ITEM_KEY ] == nKey .AND. oMenu:CanChoose( i )
            RETURN oMenu:items[ i ]
         ENDIF
      NEXT
   NEXT

   RETURN NIL

// The position of the menu that the key opens; 0: none
METHOD MenuOfKey( nKey ) CLASS __MenuBar

   LOCAL i

   FOR i := 1 TO Len( ::menus )
      IF nKey != 0 .AND. ::menus[ i ]:key == nKey
         RETURN i
      ENDIF
   NEXT

   RETURN 0

// Open the menu at nPos and read the keys until an item is chosen or the menu is left: Up, Down,
// Home and End change the item, Left, Right and the keys of the menus change the menu, Enter, the
// letter of an item or the key of an item chooses it, Esc leaves. The result is the action of the
// chosen item, or of a menu without items; NIL: nothing was chosen
METHOD Run( nPos ) CLASS __MenuBar

   LOCAL oApp     := ::window:app
   LOCAL oMenu    := ::menus[ nPos ]
   LOCAL nCurrent := oMenu:Step( 0, 1 )
   LOCAL lOpen    := .T.
   LOCAL lDraw    := .T.
   LOCAL bChosen
   LOCAL aItem
   LOCAL cChar
   LOCAL nBefore
   LOCAL nWas
   LOCAL nKey
   LOCAL i

   ::first   := 1
   ::lastKey := 0
   IF Len( oMenu:items ) == 0
      RETURN oMenu:action
   ENDIF

   DO WHILE lOpen
      nBefore := nPos
      nWas    := nCurrent

      IF lDraw
         DispBegin()
         oApp:DrawAll()
         ::Draw( nPos )
         IF Len( oMenu:items ) > 0
            ::DrawItems( oMenu, nCurrent )
         ENDIF

         DispEnd()
         SetCursor( SC_NONE )
      ENDIF

      nKey      := oApp:ReadKey()
      ::lastKey := nKey

      DO CASE
      CASE nKey == K_ESC .OR. nKey == K_CLOSE
         lOpen := .F.
      CASE nKey == K_LEFT .AND. ::popupRow < 0
         nPos := IIF( nPos > 1, nPos - 1, Len( ::menus ) )
      CASE nKey == K_RIGHT .AND. ::popupRow < 0
         nPos := IIF( nPos < Len( ::menus ), nPos + 1, 1 )
      CASE nKey == K_UP
         nCurrent := oMenu:Step( nCurrent, -1 )
      CASE nKey == K_DOWN
         nCurrent := oMenu:Step( nCurrent, 1 )
      CASE nKey == K_HOME
         nCurrent := oMenu:Step( 0, 1 )
      CASE nKey == K_END
         nCurrent := oMenu:Step( Len( oMenu:items ) + 1, -1 )
      CASE nKey == K_ENTER
         IF Len( oMenu:items ) == 0
            bChosen := oMenu:action
         ELSEIF oMenu:CanChoose( nCurrent )
            bChosen := oMenu:items[ nCurrent ][ ITEM_ACTION ]
         ENDIF

         lOpen := .F.
      CASE nKey == K_LBUTTONDOWN .OR. nKey == K_LDBLCLK
         // a click on the bar changes the menu, on an item chooses it, beside the menu leaves
         i := IIF( MRow() == ::window:MenuRow(), ::MenuAt( MCol() ), 0 )
         IF ::popupRow >= 0
            // a menu without a bar: a click on its row or beside the menu leaves it
            IF ::ItemAt( oMenu, MRow(), MCol() ) > 0
               bChosen := oMenu:items[ ::ItemAt( oMenu, MRow(), MCol() ) ][ ITEM_ACTION ]
            ENDIF

            lOpen := .F.
         ELSEIF i > 0
            nPos := i
            IF Len( ::menus[ i ]:items ) == 0
               bChosen := ::menus[ i ]:action
               lOpen   := .F.
            ENDIF
         ELSEIF ::ItemAt( oMenu, MRow(), MCol() ) > 0
            bChosen := oMenu:items[ ::ItemAt( oMenu, MRow(), MCol() ) ][ ITEM_ACTION ]
            lOpen   := .F.
         ELSEIF MRow() < ::box[ 1 ] .OR. MRow() > ::box[ 3 ] .OR. MCol() < ::box[ 2 ] .OR. MCol() > ::box[ 4 ]
            lOpen := .F.
         ENDIF
      CASE nKey == K_MOUSEMOVE
         IF ::ItemAt( oMenu, MRow(), MCol() ) > 0
            nCurrent := ::ItemAt( oMenu, MRow(), MCol() )
         ENDIF
      CASE nKey == K_MWFORWARD
         nCurrent := oMenu:Step( nCurrent, -1 )
      CASE nKey == K_MWBACKWARD
         nCurrent := oMenu:Step( nCurrent, 1 )
      CASE ::MenuOfKey( nKey ) > 0
         nPos := ::MenuOfKey( nKey )
      OTHERWISE
         aItem := ::ItemOfKey( nKey )
         cChar := Lower( GtKeyChar( nKey ) )
         FOR i := 1 TO Len( oMenu:items )
            IF aItem == NIL .AND. ! cChar == "" .AND. oMenu:CanChoose( i ) .AND. oMenu:Hot( i ) > 0 .AND. ;
               Lower( SubStr( oMenu:items[ i ][ ITEM_LABEL ], oMenu:Hot( i ), 1 ) ) == cChar
               aItem := oMenu:items[ i ]
            ENDIF
         NEXT

         IF aItem != NIL
            bChosen := aItem[ ITEM_ACTION ]
            lOpen   := .F.
         ENDIF
      ENDCASE

      IF nPos != nBefore
         oMenu    := ::menus[ nPos ]
         nCurrent := oMenu:Step( 0, 1 )
         ::first  := 1
      ENDIF

      lDraw := nPos != nBefore .OR. nCurrent != nWas .OR. nKey == K_RESIZE
   ENDDO

   RETURN bChosen
