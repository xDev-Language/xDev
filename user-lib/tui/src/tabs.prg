/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: tabs.prg
 *
 */

#include "inkey.ch"
#include "tui.ch"
#include "internal.ch"

/* ---------------------------------------------------------------------------------------------
   __Tabs: pages of controls, one shown at a time. The first row has the labels of the pages;
   Left and Right on it, the key of a page and a click on a label show another page.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Tabs FROM __Control

   DATA pages    AS ARRAY
   // The position of the page shown
   DATA current  AS INT  INIT 1
   // The page whose key was pressed
   DATA pressed  AS INT  INIT 0

   METHOD New( oWindow, nRow, nCol, nHeight, nWidth )
   METHOD Page( cLabel, nKey )

   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD OwnsKey( nKey )
   METHOD Press()
   METHOD Select( nPos )

ENDCLASS

// Tabs without pages; nHeight and nWidth of 0 or less go to the edge of the client area
METHOD New( oWindow, nRow, nCol, nHeight, nWidth ) CLASS __Tabs

   Super:New( oWindow, nRow, nCol )
   ::height   := IIF( nHeight == NIL, 0, nHeight )
   ::width    := IIF( nWidth == NIL, 0, nWidth )
   ::pages    := {}
   ::canFocus := .T.

   RETURN Self

// A page at the end of the tabs; nKey shows it. Its controls come from its methods, as those of a
// window: oPage:Field( nRow, nCol, bVar ); nRow and nCol count from the area under the labels
METHOD Page( cLabel, nKey ) CLASS __Tabs

   LOCAL oPage := __Page():New( Self, cLabel, nKey )

   AAdd( ::pages, oPage )

   RETURN oPage

// Show the page at nPos
METHOD Select( nPos ) CLASS __Tabs

   IF nPos >= 1 .AND. nPos <= Len( ::pages ) .AND. nPos != ::current
      ::current := nPos
      ::window:app:dirty := .T.
   ENDIF

   RETURN Self

// Draw the labels; the one of the page shown has the color of the client area, or of the focus
METHOD Display( lFull ) CLASS __Tabs

   LOCAL nCol := ::left
   LOCAL cColor
   LOCAL i

   Unused( lFull )
   __TuiOut( ::top, ::left, "", ::right - ::left + 1, ::Color( "client" ) )
   FOR i := 1 TO Len( ::pages )
      cColor := ::Color( IIF( i != ::current, "button", IIF( ::hasFocus, "buttonOn", "client" ) ) )
      __TuiOut( ::top, nCol, " " + ::pages[ i ]:title + " ", Min( Len( ::pages[ i ]:title ) + 2, ::right - nCol + 1 ), cColor )
      nCol += Len( ::pages[ i ]:title ) + 2
   NEXT

   RETURN Self

// Left and Right show the page before and after, around the ends
METHOD OnKey( nKey ) CLASS __Tabs

   LOCAL nCount := Len( ::pages )

   DO CASE
   CASE nCount == 0
      RETURN KEY_IGNORED
   CASE nKey == K_LEFT
      ::Select( IIF( ::current > 1, ::current - 1, nCount ) )
   CASE nKey == K_RIGHT
      ::Select( IIF( ::current < nCount, ::current + 1, 1 ) )
   OTHERWISE
      RETURN KEY_IGNORED
   ENDCASE

   RETURN KEY_HANDLED

// .T.: nKey is the key of a page; Press() shows that page
METHOD OwnsKey( nKey ) CLASS __Tabs

   LOCAL i

   FOR i := 1 TO Len( ::pages )
      IF ::pages[ i ]:key == nKey
         ::pressed := i
         RETURN .T.
      ENDIF
   NEXT

   RETURN .F.

// The key of a page was pressed
METHOD Press() CLASS __Tabs

   RETURN ::Select( ::pressed )

// A click on a label shows its page
METHOD Click( nRow, nCol, lTwice ) CLASS __Tabs

   LOCAL nLeft := ::left
   LOCAL i

   Unused( lTwice )
   IF nRow != ::top
      RETURN Self
   ENDIF

   FOR i := 1 TO Len( ::pages )
      IF nCol >= nLeft .AND. nCol < nLeft + Len( ::pages[ i ]:title ) + 2
         ::Select( i )
         EXIT
      ENDIF

      nLeft += Len( ::pages[ i ]:title ) + 2
   NEXT

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Page: a page of tabs. Its methods make the controls of the window that lie on the page.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Page

   DATA tabs
   DATA title  AS STRING  INIT ""
   DATA key    AS INT     INIT 0

   METHOD New( oTabs, cLabel, nKey )

   METHOD Browse( nRow, nCol, nHeight, nWidth )
   METHOD Button( nRow, nCol, cLabel, nKey, bAction )
   METHOD Check( nRow, nCol, cLabel, nKey, bVar )
   METHOD Combo( nRow, nCol, nWidth, aItems, bVar )
   METHOD Field( nRow, nCol, bVar, cPicture )
   METHOD Label( nRow, nCol, cText )
   METHOD List( nRow, nCol, nHeight, nWidth, aItems, bVar )
   METHOD Memo( nRow, nCol, nHeight, nWidth, bVar )
   METHOD Radio( nRow, nCol, cLabel, nKey, bVar, xChoice )
   METHOD Spin( nRow, nCol, bVar, nLow, nHigh )

   // Inside xDev TUI
   METHOD Own( oControl )
   METHOD Place( oControl )

ENDCLASS

// A page of oTabs
METHOD New( oTabs, cLabel, nKey ) CLASS __Page

   ::tabs  := oTabs
   ::title := cLabel
   IF nKey != NIL
      ::key := nKey
   ENDIF

   RETURN Self

// The control lies on this page
METHOD Own( oControl ) CLASS __Page

   oControl:owner := Self

   RETURN oControl

// Put a control of the page into the area under the labels; it is shown with its page only
METHOD Place( oControl ) CLASS __Page

   LOCAL oTabs := ::tabs

   oControl:Place( oTabs:top + 1, oTabs:left, oTabs:bottom, oTabs:right )
   IF ! oTabs:visible .OR. ! ( oTabs:pages[ oTabs:current ] == Self )
      oControl:visible := .F.
   ENDIF

   RETURN Self

// The controls of a page, as those of a window
METHOD Browse( nRow, nCol, nHeight, nWidth ) CLASS __Page

   RETURN ::Own( ::tabs:window:Browse( nRow, nCol, nHeight, nWidth ) )

METHOD Button( nRow, nCol, cLabel, nKey, bAction ) CLASS __Page

   RETURN ::Own( ::tabs:window:Button( nRow, nCol, cLabel, nKey, bAction ) )

METHOD Check( nRow, nCol, cLabel, nKey, bVar ) CLASS __Page

   RETURN ::Own( ::tabs:window:Check( nRow, nCol, cLabel, nKey, bVar ) )

METHOD Combo( nRow, nCol, nWidth, aItems, bVar ) CLASS __Page

   RETURN ::Own( ::tabs:window:Combo( nRow, nCol, nWidth, aItems, bVar ) )

METHOD Field( nRow, nCol, bVar, cPicture ) CLASS __Page

   RETURN ::Own( ::tabs:window:Field( nRow, nCol, bVar, cPicture ) )

METHOD Label( nRow, nCol, cText ) CLASS __Page

   RETURN ::Own( ::tabs:window:Label( nRow, nCol, cText ) )

METHOD List( nRow, nCol, nHeight, nWidth, aItems, bVar ) CLASS __Page

   RETURN ::Own( ::tabs:window:List( nRow, nCol, nHeight, nWidth, aItems, bVar ) )

METHOD Memo( nRow, nCol, nHeight, nWidth, bVar ) CLASS __Page

   RETURN ::Own( ::tabs:window:Memo( nRow, nCol, nHeight, nWidth, bVar ) )

METHOD Radio( nRow, nCol, cLabel, nKey, bVar, xChoice ) CLASS __Page

   RETURN ::Own( ::tabs:window:Radio( nRow, nCol, cLabel, nKey, bVar, xChoice ) )

METHOD Spin( nRow, nCol, bVar, nLow, nHigh ) CLASS __Page

   RETURN ::Own( ::tabs:window:Spin( nRow, nCol, bVar, nLow, nHigh ) )
