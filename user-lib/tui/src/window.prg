/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: window.prg
 *
 */

#include "box.ch"
#include "inkey.ch"
#include "setcurs.ch"
#include "tui.ch"
#include "internal.ch"

/* ---------------------------------------------------------------------------------------------
   __Window: a window with a title, menus, a status bar and controls. The App is the window that
   takes the whole screen; app:Dialog() makes a window over it. Run() shows the window and reads
   the keys until Close() or Esc; while it runs, the windows under it get no keys. The row and the
   col of a control count from the client area: under the title and the menu, inside the border.

   The keys: Tab and Down go to the next control, Shift+Tab and Up to the previous one, Enter to
   the next one unless the control uses it, Esc closes the window, F10 opens the first menu. The
   key of a menu, of a menu item or of a control works from every control of the window.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Window

   DATA app
   // NIL: no title bar
   DATA title
   // NIL: no status bar
   DATA status
   // A block asked before the window closes; .F. keeps it open
   DATA onClose
   // A block that gets the keys nobody used, before Tab, Enter and Esc work; .T.: it took the key
   DATA onKey
   DATA top       AS INT     INIT 0
   DATA left      AS INT     INIT 0
   DATA bottom    AS INT     INIT 0
   DATA right     AS INT     INIT 0
   // .T.: the window takes the whole screen
   DATA full      AS LOGIC   INIT .F.
   DATA border    AS LOGIC   INIT .T.
   DATA menuBar
   DATA controls  AS ARRAY
   // The position of the control that should have the focus; 0: none yet
   DATA focus     AS INT     INIT 0
   // The control that has the focus now
   DATA focused
   DATA running   AS LOGIC   INIT .F.
   DATA result
   // .T.: the window is as large as the client area of the App; normal keeps its place from before
   DATA maximized AS LOGIC   INIT .F.
   DATA normal    AS ARRAY
   // .T.: the window is rolled up to its title bar
   DATA minimized AS LOGIC   INIT .F.
   // .T.: a window inside the App, shown by Show(); origin is the corner of the client area of the
   // App its place counts from
   DATA child     AS LOGIC   INIT .F.
   DATA origin    AS ARRAY

   METHOD New( oApp, nTop, nLeft, nBottom, nRight, cTitle )

   METHOD Browse( nRow, nCol, nHeight, nWidth )
   METHOD Button( nRow, nCol, cLabel, nKey, bAction )
   METHOD Check( nRow, nCol, cLabel, nKey, bVar )
   METHOD Close( xResult )
   METHOD Combo( nRow, nCol, nWidth, aItems, bVar )
   METHOD Field( nRow, nCol, bVar, cPicture )
   METHOD Label( nRow, nCol, cText )
   METHOD List( nRow, nCol, nHeight, nWidth, aItems, bVar )
   METHOD Memo( nRow, nCol, nHeight, nWidth, bVar )
   METHOD Menu( cLabel, nKey, bAction )
   METHOD Radio( nRow, nCol, cLabel, nKey, bVar, xChoice )
   METHOD Refresh()
   METHOD Run()
   METHOD Show()
   METHOD Spin( nRow, nCol, bVar, nLow, nHigh )
   METHOD Tabs( nRow, nCol, nHeight, nWidth )

   // Inside xDev TUI
   METHOD Action( bAction )
   METHOD Add( oControl )
   METHOD Blur()
   METHOD CanClose()
   METHOD Client()
   METHOD ControlAt( nRow, nCol )
   METHOD Cursor()
   METHOD Draw( lActive )
   METHOD DrawControls( lFull )
   METHOD FocusFind( nFrom, nStep, lWrap )
   METHOD FocusStep( nStep )
   METHOD FocusSync()
   METHOD FrameDraw( lActive )
   METHOD HandleKey( nKey )
   METHOD Layout()
   METHOD MenuOpen( nPos )
   METHOD MenuRow()
   METHOD Mouse( nKey )
   METHOD Press( nPos )
   METHOD Ring()
   METHOD Shortcut( nKey )

   // The title bar
   METHOD Drag( nCol )
   METHOD IsLarge()
   METHOD Maximize()
   METHOD Minimize()
   METHOD Resize( lLeft, lRight, lBottom )
   METHOD SystemMenu()
   METHOD TitleBoxes()
   METHOD TitleClick( nCol, lTwice )
   METHOD TitleDraw( lActive )

ENDCLASS

// A window of oApp at its place on the screen; without cTitle it has no title bar
METHOD New( oApp, nTop, nLeft, nBottom, nRight, cTitle ) CLASS __Window

   ::app      := oApp
   ::top      := nTop
   ::left     := nLeft
   ::bottom   := nBottom
   ::right    := nRight
   ::title    := cTitle
   ::controls := {}
   ::result   := .F.

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   The menus and the controls of the window
   --------------------------------------------------------------------------------------------- */

// A browse of the current work area; without a place it fills the client area. Its columns:
// oBrowse:Column( cHeading, bValue, nWidth ); oBrowse:action is called by Enter, oBrowse:dimmed
// gives .T. for a row shown dimmed
METHOD Browse( nRow, nCol, nHeight, nWidth ) CLASS __Window

   RETURN ::Add( __Browse():New( Self, nRow, nCol, nHeight, nWidth ) )

// A push button: Enter, Space or nKey calls bAction
METHOD Button( nRow, nCol, cLabel, nKey, bAction ) CLASS __Window

   RETURN ::Add( __Button():New( Self, nRow, nCol, cLabel, nKey, bAction ) )

// A check box of the logical variable of bVar: Space or nKey changes it
METHOD Check( nRow, nCol, cLabel, nKey, bVar ) CLASS __Window

   RETURN ::Add( __Check():New( Self, nRow, nCol, cLabel, nKey, bVar ) )

// A field of text of the variable of bVar, with the picture of a Get
METHOD Field( nRow, nCol, bVar, cPicture ) CLASS __Window

   RETURN ::Add( __Field():New( Self, nRow, nCol, bVar, cPicture ) )

// A text
METHOD Label( nRow, nCol, cText ) CLASS __Window

   RETURN ::Add( __Label():New( Self, nRow, nCol, cText ) )

// A menu at the end of the menu bar; nKey opens it. Its items: oMenu:Item( cLabel, nKey, bAction,
// [bWhen] ) and oMenu:Line(). A menu without items calls bAction
METHOD Menu( cLabel, nKey, bAction ) CLASS __Window

   IF ::menuBar == NIL
      ::menuBar := __MenuBar():New( Self )
   ENDIF

   RETURN ::menuBar:Add( __Menu():New( cLabel, nKey, bAction ) )

// A radio button: the buttons of one variable make a group, each puts its xChoice into it
METHOD Radio( nRow, nCol, cLabel, nKey, bVar, xChoice ) CLASS __Window

   RETURN ::Add( __Radio():New( Self, nRow, nCol, cLabel, nKey, bVar, xChoice ) )

// A whole number from nLow to nHigh in the variable of bVar
METHOD Spin( nRow, nCol, bVar, nLow, nHigh ) CLASS __Window

   RETURN ::Add( __Spin():New( Self, nRow, nCol, bVar, nLow, nHigh ) )

// A combo: one row with the chosen item of aItems; the variable of bVar holds its position.
// Without nWidth it is as wide as the longest item
METHOD Combo( nRow, nCol, nWidth, aItems, bVar ) CLASS __Window

   RETURN ::Add( __Combo():New( Self, nRow, nCol, nWidth, aItems, bVar ) )

// A list of the texts of aItems; the variable of bVar holds the position of the chosen one.
// oList:action is called by Enter and by a double click
METHOD List( nRow, nCol, nHeight, nWidth, aItems, bVar ) CLASS __Window

   RETURN ::Add( __List():New( Self, nRow, nCol, nHeight, nWidth, aItems, bVar ) )

// A text of many lines in the variable of bVar
METHOD Memo( nRow, nCol, nHeight, nWidth, bVar ) CLASS __Window

   RETURN ::Add( __Memo():New( Self, nRow, nCol, nHeight, nWidth, bVar ) )

// Tabs; their pages: oPage := oTabs:Page( cLabel, nKey ), and the controls of a page come from
// the page: oPage:Field( nRow, nCol, bVar )
METHOD Tabs( nRow, nCol, nHeight, nWidth ) CLASS __Window

   RETURN ::Add( __Tabs():New( Self, nRow, nCol, nHeight, nWidth ) )

// Add a control at the end of the window
METHOD Add( oControl ) CLASS __Window

   AAdd( ::controls, oControl )

   RETURN oControl

/* ---------------------------------------------------------------------------------------------
   Running and closing
   --------------------------------------------------------------------------------------------- */

// Show the window and read the keys until it is closed; the result is the value of Close(), .F.
// after Esc. A window that runs already is not run again, also when an action has just closed it
METHOD Run() CLASS __Window

   LOCAL oApp := ::app

   IF oApp:Position( Self ) > 0
      RETURN ::result
   ENDIF

   oApp:Enter( Self )
   ::running := .T.
   ::result  := .F.

   DO WHILE ::running
      DispBegin()
      ::Layout()
      ::FocusSync()
      IF oApp:dirty
         oApp:DrawAll()
      ELSE
         ::DrawControls( .F. )
      ENDIF

      DispEnd()
      ::Cursor()
      ::HandleKey( oApp:ReadKey() )
   ENDDO

   ::Blur()
   oApp:Leave( Self )

   RETURN ::result

// Show a window made by app:Window() inside the App and give it the keys; the program goes on.
// The window is closed by Close(), Esc, Ctrl+F4 and its menu of the system
METHOD Show() CLASS __Window

   IF ::child
      ::app:ChildOpen( Self )
   ENDIF

   RETURN Self

// Close the window and the windows opened over it: each of them is asked with its onClose, from the
// top, and one .F. keeps them all open. xResult is what Run() gives. .T.: the window closes
METHOD Close( xResult ) CLASS __Window

   LOCAL aStack := ::app:stack
   LOCAL nPos   := ::app:Position( Self )
   LOCAL i

   IF nPos == 0
      // a window inside the App is not among the windows that run
      RETURN ::child .AND. ::app:ChildClose( Self, xResult )
   ENDIF

   ::app:dirty := .T.
   FOR i := Len( aStack ) TO nPos STEP -1
      IF ! aStack[ i ]:CanClose()
         RETURN .F.
      ENDIF
   NEXT

   FOR i := Len( aStack ) TO nPos STEP -1
      aStack[ i ]:running := .F.
   NEXT

   IF xResult != NIL
      ::result := xResult
   ENDIF

   RETURN .T.

// .F.: the block onClose keeps the window open
METHOD CanClose() CLASS __Window

   LOCAL xAnswer

   IF ::onClose == NIL
      RETURN .T.
   ENDIF

   xAnswer := Eval( ::onClose )

   RETURN ValType( xAnswer ) != "L" .OR. xAnswer

// Draw the whole screen again before the next key
METHOD Refresh() CLASS __Window

   ::app:dirty := .T.

   RETURN Self

// Call the action of a control or of a menu item. The value being edited goes to its variable
// first and is shown again after; then the whole screen is drawn again
METHOD Action( bAction ) CLASS __Window

   IF bAction == NIL
      RETURN Self
   ENDIF

   IF ::focused != NIL
      ::focused:Commit()
   ENDIF

   Eval( bAction )

   IF ::focused != NIL
      ::focused:Reload()
   ENDIF

   ::app:dirty := .T.

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   The place on the screen and drawing
   --------------------------------------------------------------------------------------------- */

// { nTop, nLeft, nBottom, nRight } of the client area: under the title and the menu, inside the
// border and over the status bar
METHOD Client() CLASS __Window

   LOCAL nEdge := IIF( ::border, 1, 0 )

   RETURN { ::MenuRow() + IIF( ::menuBar == NIL, 0, 1 ), ::left + nEdge, ;
            ::bottom - nEdge - IIF( ::status == NIL, 0, 1 ), ::right - nEdge }

// The row of the menu bar: under the title bar, which is the top of the border
METHOD MenuRow() CLASS __Window

   RETURN ::top + IIF( ::title != NIL .OR. ::border, 1, 0 )

// Put the window on the screen and its controls in its client area. A window that goes beyond
// the screen, also when the screen gets smaller, is moved onto it
METHOD Layout() CLASS __Window

   LOCAL aClient
   LOCAL oControl
   LOCAL nMove
   LOCAL aBounds := { 0, 0, MaxRow(), MaxCol() }

   IF ::child
      // the place counts from the client area of the App and follows it
      aBounds := ::app:Client()
      IF ::origin == NIL
         ::origin := { 0, 0 }
      ENDIF

      nMove    := aBounds[ 1 ] - ::origin[ 1 ]
      ::top    += nMove
      ::bottom += nMove
      IF ::normal != NIL
         ::normal[ 1 ] += nMove
         ::normal[ 3 ] += nMove
      ENDIF

      nMove    := aBounds[ 2 ] - ::origin[ 2 ]
      ::left   += nMove
      ::right  += nMove
      IF ::normal != NIL
         ::normal[ 2 ] += nMove
         ::normal[ 4 ] += nMove
      ENDIF

      ::origin := { aBounds[ 1 ], aBounds[ 2 ] }
   ENDIF

   IF ::full
      ::top    := 0
      ::left   := 0
      ::bottom := MaxRow()
      ::right  := MaxCol()
   ELSEIF ::maximized .AND. ! ::minimized
      aClient  := ::app:Client()
      ::top    := aClient[ 1 ]
      ::left   := aClient[ 2 ]
      ::bottom := aClient[ 3 ]
      ::right  := aClient[ 4 ]
   ELSE
      // a window that goes beyond its area is moved into it, and cut when it is larger
      nMove    := Max( aBounds[ 1 ] - ::top, 0 )
      ::top    += nMove
      ::bottom += nMove
      nMove    := Min( Max( ::bottom - aBounds[ 3 ], 0 ), ::top - aBounds[ 1 ] )
      ::top    -= nMove
      ::bottom := Min( ::bottom - nMove, aBounds[ 3 ] )
      nMove    := Max( aBounds[ 2 ] - ::left, 0 )
      ::left   += nMove
      ::right  += nMove
      nMove    := Min( Max( ::right - aBounds[ 4 ], 0 ), ::left - aBounds[ 2 ] )
      ::left   -= nMove
      ::right  := Min( ::right - nMove, aBounds[ 4 ] )
   ENDIF

   aClient := ::Client()
   FOR EACH oControl IN ::controls
      IF oControl:owner == NIL
         oControl:Place( aClient[ 1 ], aClient[ 2 ], aClient[ 3 ], aClient[ 4 ] )
      ELSE
         // the tabs of the page come before it and have their place already
         oControl:owner:Place( oControl )
      ENDIF

      // a window rolled up is its title bar alone
      IF ::minimized
         oControl:visible := .F.
      ENDIF
   NEXT

   RETURN Self

// Draw the window: the border, the title, the menu bar, the status bar and the controls;
// lActive: the window reads the keys
METHOD Draw( lActive ) CLASS __Window

   LOCAL hColors := ::app:colors
   LOCAL aClient := ::Client()

   IF ::minimized .AND. ::title != NIL
      IF ::full
         // the App rolled up leaves the screen empty under its title bar
         __TuiFill( ::top + 1, ::left, ::bottom, ::right, ::app:colors[ "desktop" ] )
      ENDIF
      ::TitleDraw( lActive )
      RETURN Self
   ENDIF

   IF ::Ring() > 0
      // the frame comes first: its cells keep the background of what lies under the window
      ::FrameDraw( lActive )
      __TuiFill( ::top + 1, ::left + 1, ::bottom - 1, ::right - 1, hColors[ "client" ] )
   ELSE
      __TuiFill( ::top, ::left, ::bottom, ::right, hColors[ "client" ] )
      IF ::border .AND. ::bottom > ::top .AND. ::right > ::left
         DispBox( ::top, ::left, ::bottom, ::right, B_SINGLE, hColors[ "client" ] )
      ENDIF
   ENDIF

   IF ::title != NIL
      ::TitleDraw( lActive )
   ENDIF

   IF ::menuBar != NIL
      ::menuBar:Draw( 0 )
   ENDIF

   IF ::status != NIL
      __TuiOut( aClient[ 3 ] + 1, aClient[ 2 ], " " + ::status, aClient[ 4 ] - aClient[ 2 ] + 1, hColors[ "status" ] )
   ENDIF

   ::DrawControls( .T. )

   RETURN Self

// 1: the frame is pictures, one cell around the window, and the title bar lies inside it; 0: the
// frame is characters, or the window has none
METHOD Ring() CLASS __Window

   RETURN IIF( ::border .AND. ! ::minimized .AND. ::bottom - ::top >= 2 .AND. ::right - ::left >= 2 .AND. __TuiPictures(), 1, 0 )

// Draw the frame of pictures: a line in the color of the title bar at the inner side of the cells.
// Beside a title bar the lines of the sides go up to the top
METHOD FrameDraw( lActive ) CLASS __Window

   LOCAL nInk := Int( ColorToN( ::app:colors[ IIF( lActive, "title", "titleOff" ) ] ) / 16 )
   LOCAL nRow
   LOCAL nCol

   FOR nRow := ::top + 1 TO ::bottom - 1
      FrameCell( nRow, ::left, "left", nInk )
      FrameCell( nRow, ::right, "right", nInk )
   NEXT

   FOR nCol := ::left + 1 TO ::right - 1
      FrameCell( ::bottom, nCol, "bottom", nInk )
      IF ::title == NIL
         FrameCell( ::top, nCol, "top", nInk )
      ENDIF
   NEXT

   FrameCell( ::top, ::left, IIF( ::title == NIL, "topLeft", "left" ), nInk )
   FrameCell( ::top, ::right, IIF( ::title == NIL, "topRight", "right" ), nInk )
   FrameCell( ::bottom, ::left, "bottomLeft", nInk )
   FrameCell( ::bottom, ::right, "bottomRight", nInk )

   RETURN Self

// .T.: the title bar has room for its boxes
METHOD TitleBoxes() CLASS __Window

   RETURN ::title != NIL .AND. ;
          ::right - ::left + 1 - 2 * ::Ring() >= Len( __TuiGadget( "system" ) ) + 2 * Len( __TuiGadget( "maximize" ) ) + 3

// Draw the title bar: the title in the middle, the box of the system on the left; on the right
// the box that rolls the window up to its title bar and the box that makes it large. A box that
// gives the size back shows it
METHOD TitleDraw( lActive ) CLASS __Window

   LOCAL cColor := ::app:colors[ IIF( lActive, "title", "titleOff" ) ]
   LOCAL cBox   := ::app:colors[ IIF( lActive, "titleBox", "titleBoxOff" ) ]
   LOCAL nLeft  := ::left + ::Ring()
   LOCAL nRight := ::right - ::Ring()
   LOCAL nWidth := nRight - nLeft + 1
   LOCAL nSize  := Len( __TuiGadget( "maximize" ) )
   LOCAL lLarge := ::IsLarge()

   __TuiOut( ::top, nLeft, PadC( Left( ::title, nWidth ), nWidth ), nWidth, cColor )
   IF ::TitleBoxes()
      __TuiOut( ::top, nLeft, __TuiGadget( "system" ), NIL, cBox )
      __TuiOut( ::top, nRight - 2 * nSize + 1, __TuiGadget( IIF( ::minimized, "restore", "minimize" ) ), NIL, cBox )
      __TuiOut( ::top, nRight - nSize + 1, __TuiGadget( IIF( lLarge, "restore", "maximize" ) ), NIL, cBox )
   ENDIF

   RETURN Self

// A click on the title bar at the column nCol: the box of the system opens the menu of the
// system and a double click on it closes the window; the other boxes roll the window up and
// make it large, as a double click on the title does; the title moves the window
METHOD TitleClick( nCol, lTwice ) CLASS __Window

   LOCAL lBoxes := ::TitleBoxes()
   LOCAL nSize  := Len( __TuiGadget( "maximize" ) )
   LOCAL nLeft  := ::left + ::Ring()
   LOCAL nRight := ::right - ::Ring()

   DO CASE
   CASE lBoxes .AND. nCol >= nLeft .AND. nCol < nLeft + Len( __TuiGadget( "system" ) )
      IF lTwice
         ::Close()
      ELSE
         ::SystemMenu()
      ENDIF
   CASE lBoxes .AND. nCol > nRight - nSize .AND. nCol <= nRight
      ::Maximize()
   CASE lBoxes .AND. nCol > nRight - 2 * nSize .AND. nCol <= nRight
      ::Minimize()
   CASE lTwice
      ::Maximize()
   CASE ! ::full .AND. ! ( ::maximized .AND. ! ::minimized )
      ::Drag( nCol )
   ENDCASE

   RETURN Self

// .T.: the window has its large size: the App the whole screen, another window the client area
// of the App
METHOD IsLarge() CLASS __Window

   RETURN IIF( ::app == Self, ::full, ::maximized ) .AND. ! ::minimized

// Make the window as large as the client area of the App, or as it was before. The App takes the
// whole screen, or becomes a window on the desktop that the mouse moves by its title bar
METHOD Maximize() CLASS __Window

   DO CASE
   CASE ::app == Self
      IF ::full .AND. ! ::minimized
         IF ::normal == NIL
            ::normal := { DESKTOP_ROWS, DESKTOP_COLS, MaxRow() - DESKTOP_ROWS, MaxCol() - DESKTOP_COLS }
         ENDIF

         ::full   := .F.
         ::border := .T.
         ::top    := ::normal[ 1 ]
         ::left   := ::normal[ 2 ]
         ::bottom := ::normal[ 3 ]
         ::right  := ::normal[ 4 ]
      ELSE
         IF ! ::full
            ::normal := { ::top, ::left, ::bottom, ::right }
         ENDIF

         ::full      := .T.
         ::border    := .F.
         ::minimized := .F.
      ENDIF
   CASE ::maximized .AND. ! ::minimized
      ::maximized := .F.
      ::top       := ::normal[ 1 ]
      ::left      := ::normal[ 2 ]
      ::bottom    := ::normal[ 3 ]
      ::right     := ::normal[ 4 ]
   OTHERWISE
      IF ! ::maximized
         ::normal := { ::top, ::left, ::bottom, ::right }
      ENDIF

      ::maximized := .T.
      ::minimized := .F.
   ENDCASE

   ::app:dirty := .T.

   RETURN Self

// Roll the window up to its title bar, or down again
METHOD Minimize() CLASS __Window

   IF ::title != NIL
      ::minimized := ! ::minimized
   ENDIF

   ::app:dirty := .T.

   RETURN Self

// The title bar was pressed at the column nCol: the window follows the mouse until the button goes up
METHOD Drag( nCol ) CLASS __Window

   LOCAL nOffset := nCol - ::left
   LOCAL nHeight := ::bottom - ::top
   LOCAL nWidth  := ::right - ::left
   LOCAL cUnder
   LOCAL nTop
   LOCAL nLeft
   LOCAL nKey

   DO WHILE .T.
      nKey := ::app:ReadKey()
      IF nKey != K_MOUSEMOVE
         EXIT
      ENDIF

      nTop  := Max( 0, Min( MRow(), MaxRow() - nHeight ) )
      nLeft := Max( 0, Min( MCol() - nOffset, MaxCol() - nWidth ) )
      IF nTop == ::top .AND. nLeft == ::left
         LOOP
      ENDIF

      // the other windows are drawn once; every move puts their picture back and draws this one
      IF cUnder == NIL
         cUnder := ::app:DrawUnder( Self )
      ENDIF

      ::top    := nTop
      ::left   := nLeft
      ::bottom := nTop + nHeight
      ::right  := nLeft + nWidth

      DispBegin()
      RestScreen( 0, 0, MaxRow(), MaxCol(), cUnder )
      ::Layout()
      ::Draw( .T. )
      DispEnd()
   ENDDO

   ::app:dirty := .T.

   RETURN Self

// The frame was pressed: the sides named follow the mouse until the button goes up. The window
// keeps its title bar with the boxes and one row under it
METHOD Resize( lLeft, lRight, lBottom ) CLASS __Window

   LOCAL nWidth := Len( __TuiGadget( "system" ) ) + 2 * Len( __TuiGadget( "maximize" ) ) + 3 + 2 * ::Ring()
   LOCAL cUnder
   LOCAL nLeft
   LOCAL nRight
   LOCAL nBottom
   LOCAL nKey

   DO WHILE .T.
      nKey := ::app:ReadKey()
      IF nKey != K_MOUSEMOVE
         EXIT
      ENDIF

      nLeft   := IIF( lLeft, Max( 0, Min( MCol(), ::right - nWidth + 1 ) ), ::left )
      nRight  := IIF( lRight, Min( MaxCol(), Max( MCol(), ::left + nWidth - 1 ) ), ::right )
      nBottom := IIF( lBottom, Min( MaxRow(), Max( MRow(), ::top + 2 ) ), ::bottom )
      IF nLeft == ::left .AND. nRight == ::right .AND. nBottom == ::bottom
         LOOP
      ENDIF

      // the other windows are drawn once; every move puts their picture back and draws this one
      IF cUnder == NIL
         cUnder := ::app:DrawUnder( Self )
      ENDIF

      ::left   := nLeft
      ::right  := nRight
      ::bottom := nBottom

      DispBegin()
      RestScreen( 0, 0, MaxRow(), MaxCol(), cUnder )
      ::Layout()
      ::Draw( .T. )
      DispEnd()
   ENDDO

   ::app:dirty := .T.

   RETURN Self

// Open the menu of the system under the title bar: Restore, Minimize, Maximize and Close
METHOD SystemMenu() CLASS __Window

   LOCAL oSelf  := Self
   LOCAL oBar   := __MenuBar():New( Self )
   LOCAL oMenu  := oBar:Add( __Menu():New( "", 0 ) )
   LOCAL lLarge := ::IsLarge()
   LOCAL bAction

   oMenu:Item( "Restore", 0, {|| IIF( oSelf:minimized, oSelf:Minimize(), oSelf:Maximize() ) }, {|| lLarge .OR. oSelf:minimized } )
   oMenu:Item( "Minimize", 0, {|| oSelf:Minimize() }, {|| ! oSelf:minimized } )
   oMenu:Item( "Maximize", 0, {|| oSelf:Maximize() }, {|| ! lLarge } )
   oMenu:Line()
   oMenu:Item( "Close", 0, {|| oSelf:Close() } )

   oMenu:col    := ::left + ::Ring()
   oBar:popupRow := ::top
   bAction      := oBar:Run( 1 )
   ::app:dirty  := .T.

   DO CASE
   CASE oBar:lastKey == K_CLOSE
      ::app:CloseAll()
   CASE bAction != NIL
      Eval( bAction )
   CASE oBar:lastKey == K_LDBLCLK .AND. MRow() == ::top
      // the second click of a double click on the box of the system
      ::Close()
   ENDCASE

   RETURN Self

// Draw the controls that lie inside the client area; lFull: the whole window is drawn again
METHOD DrawControls( lFull ) CLASS __Window

   LOCAL oControl

   FOR EACH oControl IN ::controls
      IF oControl:visible
         oControl:Display( lFull )
      ENDIF
   NEXT

   RETURN Self

// The cursor of the control with the focus, or none
METHOD Cursor() CLASS __Window

   IF ::focused != NIL .AND. ::focused:visible
      ::focused:Cursor()
   ELSE
      SetCursor( SC_NONE )
   ENDIF

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   The focus
   --------------------------------------------------------------------------------------------- */

// The position of the next control that can take the focus, by nStep 1 or -1 from nFrom; lWrap: around
// the ends of the window; 0: there is none
METHOD FocusFind( nFrom, nStep, lWrap ) CLASS __Window

   LOCAL nCount := Len( ::controls )
   LOCAL nPos   := nFrom
   LOCAL i

   FOR i := 1 TO nCount
      nPos += nStep
      IF nPos < 1 .OR. nPos > nCount
         IF ! lWrap
            RETURN 0
         ENDIF

         nPos := IIF( nPos < 1, nCount, 1 )
      ENDIF

      IF CanFocus( ::controls[ nPos ] )
         RETURN nPos
      ENDIF
   NEXT

   RETURN 0

// Move the focus by nStep 1 or -1, around the ends of the window
METHOD FocusStep( nStep ) CLASS __Window

   LOCAL nPos := ::FocusFind( ::focus, nStep, .T. )

   IF nPos > 0
      ::focus := nPos
   ENDIF

   RETURN Self

// Give the focus to the control that should have it: the one at focus, or the first that can take it
METHOD FocusSync() CLASS __Window

   LOCAL oWanted

   IF ::focus < 1 .OR. ::focus > Len( ::controls ) .OR. ! CanFocus( ::controls[ ::focus ] )
      ::focus := ::FocusFind( 0, 1, .F. )
   ENDIF

   IF ::focus > 0
      oWanted := ::controls[ ::focus ]
   ENDIF

   IF ::focused == NIL .AND. oWanted == NIL
      RETURN Self
   ENDIF

   IF ::focused != NIL .AND. oWanted != NIL .AND. ::focused == oWanted
      RETURN Self
   ENDIF

   ::Blur()
   IF oWanted != NIL
      ::focused := oWanted
      oWanted:SetFocus( .T. )
   ENDIF

   RETURN Self

// Take the focus from the control that has it
METHOD Blur() CLASS __Window

   LOCAL oControl := ::focused

   IF oControl != NIL
      ::focused := NIL
      oControl:SetFocus( .F. )
   ENDIF

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   The keys
   --------------------------------------------------------------------------------------------- */

// One key of the window that reads the keys. A key that is no character goes to the menus and the
// keys of the controls first, a character to the control with the focus first
METHOD HandleKey( nKey ) CLASS __Window

   LOCAL nResult := KEY_IGNORED
   LOCAL lCommand

   IF nKey == 0
      RETURN Self
   ENDIF

   IF nKey == K_CLOSE
      ::app:CloseAll()
      RETURN Self
   ENDIF

   IF nKey == K_RESIZE
      ::app:dirty := .T.
      RETURN Self
   ENDIF

   // the mouse and the other events of the window of the system
   IF nKey >= K_MINMOUSE .AND. nKey <= K_MENU
      ::Mouse( nKey )
      RETURN Self
   ENDIF

   lCommand := GtKeyChar( nKey ) == "" .AND. ( nKey < 0 .OR. nKey > 255 .OR. nKey == K_F1 )
   IF lCommand .AND. ::Shortcut( nKey )
      RETURN Self
   ENDIF

   IF ::focused != NIL .AND. ::focused:enabled
      nResult := ::focused:OnKey( nKey )
   ENDIF

   IF nResult == KEY_IGNORED .AND. ! lCommand .AND. ::Shortcut( nKey )
      RETURN Self
   ENDIF

   IF nResult == KEY_IGNORED .AND. ::onKey != NIL .AND. Eval( ::onKey, nKey ) == .T.
      ::app:dirty := .T.
      RETURN Self
   ENDIF

   IF nResult == KEY_IGNORED
      DO CASE
      CASE nKey == K_TAB .OR. nKey == K_DOWN .OR. nKey == K_ENTER
         nResult := KEY_NEXT
      CASE nKey == K_SH_TAB .OR. nKey == K_UP
         nResult := KEY_PREV
      CASE nKey == K_ESC
         // the value being edited is given up only when the window does close
         IF ::Close() .AND. ::focused != NIL
            ::focused:Cancel()
         ENDIF
      CASE nKey == K_F10 .AND. ::menuBar != NIL .AND. ! ::minimized
         ::MenuOpen( 1 )
      CASE nKey == K_ALT_MINUS .AND. ::title != NIL
         ::SystemMenu()
      ENDCASE
   ENDIF

   DO CASE
   CASE nResult == KEY_NEXT
      ::FocusStep( 1 )
   CASE nResult == KEY_PREV
      ::FocusStep( -1 )
   ENDCASE

   RETURN Self

// The key of a menu item, of a menu or of a control of the window; .T.: the key was one of them
METHOD Shortcut( nKey ) CLASS __Window

   LOCAL aItem
   LOCAL nPos
   LOCAL i

   IF ::menuBar != NIL
      aItem := ::menuBar:ItemOfKey( nKey )
      IF aItem != NIL
         ::Action( aItem[ ITEM_ACTION ] )
         RETURN .T.
      ENDIF

      nPos := ::menuBar:MenuOfKey( nKey )
      IF nPos > 0
         ::MenuOpen( nPos )
         RETURN .T.
      ENDIF
   ENDIF

   FOR i := 1 TO Len( ::controls )
      IF ::controls[ i ]:enabled .AND. ::controls[ i ]:visible .AND. ::controls[ i ]:OwnsKey( nKey )
         ::Press( i )
         RETURN .T.
      ENDIF
   NEXT

   RETURN .F.

// The position of the control at nRow, nCol of the screen that is shown and enabled; 0: none
METHOD ControlAt( nRow, nCol ) CLASS __Window

   LOCAL oControl
   LOCAL i

   // the controls of a page lie over their tabs
   FOR i := Len( ::controls ) TO 1 STEP -1
      oControl := ::controls[ i ]
      IF oControl:visible .AND. oControl:enabled .AND. nRow >= oControl:top .AND. nRow <= oControl:bottom .AND. ;
         nCol >= oControl:left .AND. nCol <= oControl:right
         RETURN i
      ENDIF
   NEXT

   RETURN 0

// An event of the mouse. A click on the menu bar opens the menu; a click on a control gives it the
// focus and is its Click(). The wheel works on the control under the mouse, without giving it the
// focus, elsewhere on the control with the focus. A click beside the window does nothing
METHOD Mouse( nKey ) CLASS __Window

   LOCAL nRow := MRow()
   LOCAL nCol := MCol()
   LOCAL nPos := ::ControlAt( nRow, nCol )
   LOCAL oControl

   IF nKey == K_MWFORWARD .OR. nKey == K_MWBACKWARD
      oControl := IIF( nPos > 0, ::controls[ nPos ], ::focused )
      IF oControl != NIL
         oControl:Wheel( IIF( nKey == K_MWFORWARD, -1, 1 ) )
      ENDIF

      RETURN Self
   ENDIF

   IF nKey != K_LBUTTONDOWN .AND. nKey != K_LDBLCLK
      RETURN Self
   ENDIF

   IF ::title != NIL .AND. nRow == ::top .AND. nCol >= ::left .AND. nCol <= ::right
      ::TitleClick( nCol, nKey == K_LDBLCLK )
      RETURN Self
   ENDIF

   IF ::minimized
      RETURN Self
   ENDIF

   // the frame at the sides and the bottom makes the window larger or smaller; near a corner
   // the bottom takes its side along
   IF ::border .AND. ! ::full .AND. ! ::IsLarge() .AND. nRow > ::top .AND. nRow <= ::bottom .AND. ;
      nCol >= ::left .AND. nCol <= ::right .AND. ( nRow == ::bottom .OR. nCol == ::left .OR. nCol == ::right )
      ::Resize( nCol == ::left .OR. ( nRow == ::bottom .AND. nCol <= ::left + 1 ), ;
                nCol == ::right .OR. ( nRow == ::bottom .AND. nCol >= ::right - 1 ), nRow == ::bottom )
      RETURN Self
   ENDIF

   IF ::menuBar != NIL .AND. nRow == ::MenuRow()
      IF ::menuBar:MenuAt( nCol ) > 0
         ::MenuOpen( ::menuBar:MenuAt( nCol ) )
      ENDIF

      RETURN Self
   ENDIF

   IF nPos == 0
      RETURN Self
   ENDIF

   oControl := ::controls[ nPos ]
   IF CanFocus( oControl )
      ::focus := nPos
      ::FocusSync()
   ENDIF

   // the field left before may have put a new value into a variable
   IF ::running .AND. oControl:enabled
      oControl:Click( nRow, nCol, nKey == K_LDBLCLK )
   ENDIF

   RETURN Self

// Open the menu at nPos and call the action of the chosen item
METHOD MenuOpen( nPos ) CLASS __Window

   LOCAL bAction := ::menuBar:Run( nPos )

   ::app:dirty := .T.
   IF ::menuBar:lastKey == K_CLOSE
      ::app:CloseAll()
   ELSE
      ::Action( bAction )
   ENDIF

   RETURN Self

// The key of the control at nPos: the focus goes to the control and it is pressed
METHOD Press( nPos ) CLASS __Window

   LOCAL oControl := ::controls[ nPos ]

   IF CanFocus( oControl )
      ::focus := nPos
      ::FocusSync()
   ENDIF

   // the field left before may have put a new value into a variable
   IF ::running .AND. oControl:enabled
      oControl:Press()
   ENDIF

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   Functions of this file
   --------------------------------------------------------------------------------------------- */

// A window of oApp. The file of App cannot call __Window() itself: there the name is its base class
FUNCTION __TuiWindow( oApp, nTop, nLeft, nBottom, nRight, cTitle )

   RETURN __Window():New( oApp, nTop, nLeft, nBottom, nRight, cTitle )

// .T.: the control can take the focus now
STATIC FUNCTION CanFocus( oControl )

   RETURN oControl:canFocus .AND. oControl:enabled .AND. oControl:visible

// One cell of the frame of pictures: the ink nInk over the background the cell has on the screen
STATIC PROCEDURE FrameCell( nRow, nCol, cName, nInk )

   __TuiOut( nRow, nCol, __TuiGadget( cName ), NIL, NToColor( nInk + Int( ScreenAttr( nRow, nCol ) / 16 ) * 16, .T. ) )

   RETURN
