/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: app.prg
 *
 */

#include "inkey.ch"
#include "setcurs.ch"
#include "tui.ch"
#include "internal.ch"

// What Enter() keeps of the screen of the program, in saved
#define SAVED_COLOR        1
#define SAVED_CURSOR       2
#define SAVED_BLINK        3
#define SAVED_CLOSEMODE    4
#define SAVED_MAXROW       5
#define SAVED_MAXCOL       6
#define SAVED_SCREEN       7
#define SAVED_ROW          8
#define SAVED_COL          9
#define SAVED_PALETTE     10

/* ---------------------------------------------------------------------------------------------
   App: the program on the screen, the only public name of xDev TUI. It is the window that takes
   the whole screen; its menus, its status bar and its controls are made with the methods of
   __Window, its dialogs with Dialog().

      app := App():New( "Customers" )
      app:status := "Esc ends"
      menu := app:Menu( "File", K_ALT_F )
      menu:Item( "Exit", K_ALT_X, {|| app:Close() } )
      app:Run()

   Run() hides the settings of the screen, the loop of Inkey() and the cleaning up: the screen and
   the settings of the program come back when the last window closes. The close button of the
   window of the system closes every open window, and each of them is asked with its onClose.
   The colors of the parts of the screen are in the hash colors, by name.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS App FROM __Window

   DATA colors
   // The colors of the palette a program changes on a screen with pictures, { nIndex, nColor } with
   // nColor as 0x00BBGGRR; empty: the palette of the screen stays
   DATA palette AS ARRAY
   // The windows that run, from the bottom to the top; the last one reads the keys
   DATA stack   AS ARRAY
   // .T.: draw the whole screen again
   DATA dirty   AS LOGIC  INIT .T.
   // The settings of the screen from before the first window ran
   DATA saved
   // The windows shown inside the App, from the bottom to the top; the last one gets the keys
   DATA children AS ARRAY
   // A window left out when the screen is drawn: the one the mouse moves
   DATA hidden

   METHOD New( cTitle )
   METHOD Dialog( nTop, nLeft, nBottom, nRight, cTitle )
   METHOD Window( nTop, nLeft, nBottom, nRight, cTitle )

   // Inside xDev TUI
   METHOD CanClose()
   METHOD ChildActive()
   METHOD ChildAt( nRow, nCol )
   METHOD ChildClose( oChild, xResult )
   METHOD ChildNext()
   METHOD ChildOpen( oChild )
   METHOD CloseAll()
   METHOD Cursor()
   METHOD Draw( lActive )
   METHOD DrawControls( lFull )
   METHOD FocusSync()
   METHOD HandleKey( nKey )
   METHOD Layout()
   METHOD Mouse( nKey )
   METHOD DrawAll()
   METHOD DrawUnder( oWindow )
   METHOD Enter( oWindow )
   METHOD Leave( oWindow )
   METHOD SetPalette( lOn )
   METHOD Position( oWindow )
   METHOD ReadKey()

ENDCLASS

// An App with the default colors; without cTitle it has no title bar
METHOD New( cTitle ) CLASS App

   Super:New( Self, 0, 0, 0, 0, cTitle )
   ::full   := .T.
   ::border := .F.
   ::stack  := {}
   ::children := {}
   ::colors := __TuiColors()
   ::palette := {}

   RETURN Self

// A window over the App, at its place on the screen: it gets its controls like the App, and its
// Run() gives the value of its Close(), .F. after Esc
METHOD Dialog( nTop, nLeft, nBottom, nRight, cTitle ) CLASS App

   RETURN __TuiWindow( Self, nTop, nLeft, nBottom, nRight, cTitle )

// The window of the system is being closed: every window that runs is asked and closed
METHOD CloseAll() CLASS App

   IF Len( ::stack ) > 0
      ::stack[ 1 ]:Close()
   ENDIF

   RETURN Self

// Draw the screen without oWindow and give it as SaveScreen() does: a window that is moved is
// drawn over it, without drawing the others again
METHOD DrawUnder( oWindow ) CLASS App

   LOCAL nCount := Len( ::stack )
   LOCAL cScreen
   LOCAL i

   ::hidden := oWindow
   DispBegin()
   __TuiFill( 0, 0, MaxRow(), MaxCol(), ::colors[ "desktop" ] )
   IF ::Position( Self ) == 0
      ::Layout()
      ::Draw( .F. )
   ENDIF

   FOR i := 1 TO nCount
      IF ! ( ::stack[ i ] == oWindow )
         ::stack[ i ]:Layout()
         ::stack[ i ]:Draw( i == nCount )
      ENDIF
   NEXT

   cScreen := SaveScreen( 0, 0, MaxRow(), MaxCol() )
   DispEnd()
   ::hidden := NIL

   RETURN cScreen

// Draw the whole screen: the App and the windows that run over it
METHOD DrawAll() CLASS App

   LOCAL nCount := Len( ::stack )
   LOCAL i

   DispBegin()
   // the desktop shows around an App that does not take the whole screen
   IF ! ::full .OR. ::minimized
      __TuiFill( 0, 0, MaxRow(), MaxCol(), ::colors[ "desktop" ] )
   ENDIF

   IF ::Position( Self ) == 0
      ::Layout()
      ::Draw( .F. )
   ENDIF

   FOR i := 1 TO nCount
      ::stack[ i ]:Layout()
      ::stack[ i ]:Draw( i == nCount )
   NEXT

   ::dirty := .F.
   DispEnd()

   RETURN Self

// oWindow begins to run, over the windows that run already; the first one sets the screen
METHOD Enter( oWindow ) CLASS App

   IF Len( ::stack ) == 0
      ::saved := { SetColor(), SetCursor(), SetBlink( .F. ), GtGetCloseMode(), MaxRow(), MaxCol(), ;
                   SaveScreen(), Row(), Col(), {} }
      ::SetPalette( .T. )
      GtSetCloseMode( CLOSE_KEY )
      SetColor( ::colors[ "client" ] )
   ENDIF

   AAdd( ::stack, oWindow )
   ::dirty := .T.

   RETURN Self

// oWindow ran to its end; after the last one the screen and the settings of the program come back
METHOD Leave( oWindow ) CLASS App

   LOCAL nPos := ::Position( oWindow )

   IF nPos > 0
      ADel( ::stack, nPos )
      ASize( ::stack, Len( ::stack ) - 1 )
   ENDIF

   ::dirty := .T.
   IF Len( ::stack ) > 0
      RETURN Self
   ENDIF

   ::SetPalette( .F. )
   GtSetCloseMode( ::saved[ SAVED_CLOSEMODE ] )
   SetBlink( ::saved[ SAVED_BLINK ] )
   SetColor( ::saved[ SAVED_COLOR ] )

   // a screen of another size has other contents
   IF MaxRow() == ::saved[ SAVED_MAXROW ] .AND. MaxCol() == ::saved[ SAVED_MAXCOL ]
      RestScreen( 0, 0, MaxRow(), MaxCol(), ::saved[ SAVED_SCREEN ] )
      SetPos( ::saved[ SAVED_ROW ], ::saved[ SAVED_COL ] )
   ELSE
      Scroll()
      SetPos( 0, 0 )
   ENDIF

   SetCursor( ::saved[ SAVED_CURSOR ] )
   ::saved := NIL

   RETURN Self

// lOn: put the colors of palette into the palette of the screen and keep those of the program;
// else give them back. A terminal keeps its own palette
METHOD SetPalette( lOn ) CLASS App

   LOCAL aColor

   IF ! GtIsGraphic()
      RETURN Self
   ENDIF

   IF lOn
      FOR EACH aColor IN ::palette
         AAdd( ::saved[ SAVED_PALETTE ], { aColor[ 1 ], GtGetPalette( aColor[ 1 ] ) } )
         GtSetPalette( aColor[ 1 ], aColor[ 2 ] )
      NEXT
   ELSE
      FOR EACH aColor IN ::saved[ SAVED_PALETTE ]
         GtSetPalette( aColor[ 1 ], aColor[ 2 ] )
      NEXT
   ENDIF

   RETURN Self

// The position of oWindow among the windows that run, from the bottom; 0: it does not run
METHOD Position( oWindow ) CLASS App

   LOCAL i

   FOR i := 1 TO Len( ::stack )
      IF ::stack[ i ] == oWindow
         RETURN i
      ENDIF
   NEXT

   RETURN 0

// Wait for a key or an event of the window of the system
METHOD ReadKey() CLASS App

   RETURN Inkey( 0, INKEY_ALLEVENTS )

/* ---------------------------------------------------------------------------------------------
   The windows inside the App. They are shown together and stay inside its client area; the one
   on the top gets the keys. Ctrl+F6 and Ctrl+Tab go to the next one, a click on a window brings
   it to the top. The menus of the App work from every one of them; the controls of the App itself
   get no keys while a window is shown
   --------------------------------------------------------------------------------------------- */

// A window inside the App; its place counts from the client area of the App. oWindow:Show() shows
// it and the program goes on: the window lives in the loop of app:Run()
METHOD Window( nTop, nLeft, nBottom, nRight, cTitle ) CLASS App

   LOCAL oWindow := __TuiWindow( Self, nTop, nLeft, nBottom, nRight, cTitle )

   oWindow:child := .T.

   RETURN oWindow

// The window that gets the keys; NIL: none is shown
METHOD ChildActive() CLASS App

   RETURN IIF( Len( ::children ) == 0, NIL, ATail( ::children ) )

// The window on the top at nRow, nCol of the screen; NIL: none
METHOD ChildAt( nRow, nCol ) CLASS App

   LOCAL oChild
   LOCAL nBottom
   LOCAL i

   FOR i := Len( ::children ) TO 1 STEP -1
      oChild  := ::children[ i ]
      nBottom := IIF( oChild:minimized, oChild:top, oChild:bottom )
      IF nRow >= oChild:top .AND. nRow <= nBottom .AND. nCol >= oChild:left .AND. nCol <= oChild:right
         RETURN oChild
      ENDIF
   NEXT

   RETURN NIL

// Show oChild on the top of the windows of the App
METHOD ChildOpen( oChild ) CLASS App

   LOCAL nPos := AScan( ::children, {| o | o == oChild } )

   IF nPos > 0
      ADel( ::children, nPos, .T. )
   ENDIF

   AAdd( ::children, oChild )
   oChild:running := .T.
   ::dirty := .T.

   RETURN Self

// Close oChild when its onClose lets it; xResult is kept in its result. .T.: it is closed
METHOD ChildClose( oChild, xResult ) CLASS App

   LOCAL nPos := AScan( ::children, {| o | o == oChild } )

   ::dirty := .T.
   IF nPos == 0 .OR. ! oChild:CanClose()
      RETURN .F.
   ENDIF

   oChild:Blur()
   oChild:running := .F.
   IF xResult != NIL
      oChild:result := xResult
   ENDIF

   ADel( ::children, nPos, .T. )

   RETURN .T.

// The window at the bottom comes to the top: every window gets its turn
METHOD ChildNext() CLASS App

   LOCAL oChild

   IF Len( ::children ) > 1
      oChild := ::children[ 1 ]
      ::children[ 1 ]:Blur()
      ADel( ::children, 1, .T. )
      AAdd( ::children, oChild )
      ::dirty := .T.
   ENDIF

   RETURN Self

// The App closes when its windows let it
METHOD CanClose() CLASS App

   LOCAL i

   FOR i := Len( ::children ) TO 1 STEP -1
      IF ! ::children[ i ]:CanClose()
         RETURN .F.
      ENDIF
   NEXT

   RETURN Super:CanClose()

// The App and its windows take their places
METHOD Layout() CLASS App

   LOCAL oChild

   Super:Layout()
   FOR EACH oChild IN ::children
      oChild:Layout()
   NEXT

   RETURN Self

// The focus is in the window on the top; without windows in the App itself
METHOD FocusSync() CLASS App

   LOCAL nCount := Len( ::children )
   LOCAL i

   IF nCount == 0
      RETURN Super:FocusSync()
   ENDIF

   ::Blur()
   FOR i := 1 TO nCount - 1
      ::children[ i ]:Blur()
   NEXT

   ::children[ nCount ]:FocusSync()

   RETURN Self

// Draw the App and its windows over it
METHOD Draw( lActive ) CLASS App

   LOCAL nCount := Len( ::children )
   LOCAL i

   Super:Draw( lActive )
   IF ::minimized
      RETURN Self
   ENDIF

   FOR i := 1 TO nCount
      IF ::hidden == NIL .OR. ! ( ::children[ i ] == ::hidden )
         ::children[ i ]:Draw( lActive .AND. i == nCount )
      ENDIF
   NEXT

   RETURN Self

// Between the keys only the window on the top draws its controls: those of the App lie under
// the windows
METHOD DrawControls( lFull ) CLASS App

   IF lFull .OR. Len( ::children ) == 0
      RETURN Super:DrawControls( lFull )
   ENDIF

   IF ! ::minimized .AND. ! ATail( ::children ):minimized
      ATail( ::children ):DrawControls( .F. )
   ENDIF

   RETURN Self

// The cursor of the window on the top
METHOD Cursor() CLASS App

   IF Len( ::children ) == 0 .OR. ::minimized
      RETURN Super:Cursor()
   ENDIF

   RETURN ATail( ::children ):Cursor()

// A key goes to the window on the top, after the menus and the keys of the App
METHOD HandleKey( nKey ) CLASS App

   LOCAL oChild := ::ChildActive()

   IF oChild == NIL .OR. ::minimized .OR. nKey == 0 .OR. nKey == K_CLOSE .OR. nKey == K_RESIZE .OR. ;
      ( nKey >= K_MINMOUSE .AND. nKey <= K_MENU )
      RETURN Super:HandleKey( nKey )
   ENDIF

   DO CASE
   CASE nKey == K_CTRL_F6 .OR. nKey == K_CTRL_TAB
      ::ChildNext()
   CASE nKey == K_CTRL_F4
      oChild:Close()
   CASE nKey == K_F10 .AND. ::menuBar != NIL
      ::MenuOpen( 1 )
   CASE GtKeyChar( nKey ) == "" .AND. ( nKey < 0 .OR. nKey > 255 ) .AND. ::Shortcut( nKey )
      // a menu or a key of the App
   OTHERWISE
      oChild:HandleKey( nKey )
   ENDCASE

   RETURN Self

// An event of the mouse on a window of the App goes to it, and a click brings it to the top
METHOD Mouse( nKey ) CLASS App

   LOCAL oChild := IIF( ::minimized, NIL, ::ChildAt( MRow(), MCol() ) )

   IF oChild == NIL
      // the wheel beside the windows works on the one on the top
      IF ( nKey == K_MWFORWARD .OR. nKey == K_MWBACKWARD ) .AND. ::ChildActive() != NIL .AND. ! ::minimized
         RETURN ::ChildActive():Mouse( nKey )
      ENDIF

      RETURN Super:Mouse( nKey )
   ENDIF

   IF ( nKey == K_LBUTTONDOWN .OR. nKey == K_LDBLCLK ) .AND. ! ( oChild == ::ChildActive() )
      ::ChildOpen( oChild )
      ::Layout()
      ::FocusSync()
   ENDIF

   RETURN oChild:Mouse( nKey )
