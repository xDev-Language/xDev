/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: TuiTest.prg
 *
 */

/*
 * $DOC$
 * $NAME$
 * TuiTest
 *
 * $ONELINER$
 * Tests xDev TUI with scripts of keys and of the mouse: the App, menus, a browse, dialogs and controls.
 *
 * $DESCRIPTION$
 * Every test builds a screen and runs it; the keys come from a script through GtSetKeyRead(). A block
 * in a script looks at the screen or at a variable while the window is open. The program gives 0 when
 * every check passed.
 *
 * $EXAMPLES$
 * xdev tests/TuiTest.prg libxtui.a -I include/xdev
 *
 * $OUTPUT$
 * xDev TUI test: 135 checks, 0 errors
 *
 * $DOCEND$
 */

#include "inkey.ch"
#include "tui.ch"

REQUEST GTANSI

STATIC aScript
STATIC nStep   := 1
STATIC nOver   := 0
STATIC nChecks := 0
STATIC nErrors := 0
STATIC cLog    := ""
STATIC nAskedApp    := 0
STATIC nAskedDialog := 0
STATIC lLetApp      := .F.

PROCEDURE Main()

   SetMode( 25, 80 )
   GtSetKeyRead( {|| NextKey() } )

   TestApp()
   TestMenu()
   TestBrowse()
   TestDialog()
   TestControls()
   TestClosing()
   TestMouse()
   TestSize()
   TestTitle()
   TestTitleApp()
   TestResize()
   TestChildren()
   TestMemo()
   TestList()
   TestTabs()

   GtSetKeyRead()
   OutStd( "xDev TUI test: " + LTrim( Str( nChecks ) ) + " checks, " + LTrim( Str( nErrors ) ) + " errors" + Chr( 10 ) )
   ErrorLevel( IIF( nErrors == 0, 0, 1 ) )

   RETURN

/* ---------------------------------------------------------------------------------------------
   The App: the title, the status bar, Run(), Close() and onClose
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestApp()

   LOCAL app := App():New( "Test" )
   LOCAL cScreen
   LOCAL lTitle  := .F.
   LOCAL lStatus := .F.
   LOCAL xAgain

   app:status := "Ready"
   DispOutAt( 3, 3, "before", "W/N" )
   SetPos( 4, 5 )
   cScreen := SaveScreen()

   Keys( { {|| lTitle := "Test" $ ScreenText( 0, 0, 80 ) }, {|| lStatus := ScreenText( MaxRow(), 0, 6 ) == " Ready" }, K_ESC } )
   Check( "Esc ends Run() with .F.", app:Run(), .F. )
   Check( "title in the first row", lTitle, .T. )
   Check( "status in the last row", lStatus, .T. )
   Check( "screen back after Run()", SaveScreen() == cScreen, .T. )
   Check( "cursor back after Run()", Row() == 4 .AND. Col() == 5, .T. )

   // a menu without items calls its action
   app:Menu( "Seven", K_F5, {|| app:Close( 7 ) } )
   Keys( { K_F5 } )
   Check( "Close( 7 ) ends Run() with 7", app:Run(), 7 )
   Check( "Close() of an App that does not run", app:Close(), .F. )

   nAskedApp   := 0
   app:onClose := {|| AskApp() > 1 }
   Keys( { K_ESC, K_ESC } )
   app:Run()
   Check( "onClose .F. keeps the App open", nAskedApp, 2 )
   app:onClose := NIL

   // Run() of an App that runs, also after Close() in the same action
   app:Menu( "Again", K_F6, {|| xAgain := app:Run() } )
   Keys( { K_F6, K_ESC } )
   app:Run()
   Check( "Run() inside an action does not run again", xAgain, .F. )

   app:Menu( "Twice", K_F7, {|| CloseAndRun( app ) } )
   Keys( { K_F7 } )
   Check( "Run() after Close() in one action", app:Run(), 5 )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

STATIC PROCEDURE CloseAndRun( app )

   app:Close( 5 )
   app:Run()

   RETURN

STATIC FUNCTION AskApp()

   nAskedApp++

   RETURN nAskedApp

/* ---------------------------------------------------------------------------------------------
   Menus: the keys of the menus and of the items, bWhen, the letters, Left and Right
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestMenu()

   LOCAL app      := App():New( "Menu" )
   LOCAL lCanSave := .F.
   LOCAL lItems   := .F.
   LOCAL lKeyName := .F.
   LOCAL menu

   menu := app:Menu( "File", K_ALT_F )
   menu:Item( "Open", K_F3, {|| Note( "open" ) } )
   menu:Item( "Save", K_F2, {|| Note( "save" ) }, {|| lCanSave } )
   menu:Line()
   menu:Item( "Exit", K_ALT_X, {|| app:Close( .T. ) } )

   menu := app:Menu( "Edit", K_ALT_E )
   menu:Item( "Copy", 0, {|| Note( "copy" ) } )
   menu:Item( "Clear", 0, {|| Note( "clear" ) } )

   cLog := ""
   Keys( { ;
      K_ALT_F, {|| lItems := ScreenText( 3, 2, 5 ) == " Open" }, {|| lKeyName := "Alt+X" $ ScreenText( 6, 0, 30 ) }, K_ENTER, ;
      K_F3, ;
      K_F2, ;
      K_ALT_F, K_DOWN, K_ENTER } )
   Check( "Down goes over a disabled item and a line", app:Run(), .T. )
   Check( "the items of the open menu", lItems, .T. )
   Check( "the name of the key beside the item", lKeyName, .T. )
   Check( "Enter and the key of an item", cLog, "open open " )

   cLog := ""
   Keys( { ;
      K_ALT_F, K_ESC, ;
      K_ALT_F, K_RIGHT, "l", ;
      K_ALT_E, K_LEFT, K_END, K_UP, K_ENTER, ;
      K_F10, K_ALT_E, K_ENTER, ;
      {|| lCanSave := .T. }, K_F2, ;
      K_ALT_F, K_DOWN, K_ENTER, ;
      K_ALT_X } )
   app:Run()
   Check( "Esc, Left, Right, letters, F10 and bWhen", cLog, "clear open copy save save " )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

// A key of the App adds a record at the end of the table; .T.: the key was used
STATIC FUNCTION AddRow()

   dbAppend()
   FIELD->NAME := "five"
   FIELD->QTY  := 5

   RETURN .T.

STATIC PROCEDURE Note( cText )

   cLog += cText + " "

   RETURN

/* ---------------------------------------------------------------------------------------------
   A browse of a table: the columns, the keys, the action and the dimmed rows
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestBrowse()

   LOCAL app     := App():New( "Browse" )
   LOCAL nChosen := 0
   LOCAL lHead   := .F.
   LOCAL lCells  := .F.
   LOCAL lColors := .F.
   LOCAL lDimmed := .F.
   LOCAL lMoved  := .F.
   LOCAL lAdded  := .F.
   LOCAL browse
   LOCAL aRow

   FErase( "tuitest.dbf" )
   dbCreate( "tuitest", { { "NAME", "C", 10, 0 }, { "QTY", "N", 3, 0 } } )
   dbUseArea( .T., NIL, "tuitest", "TUITEST", .F. )
   FOR EACH aRow IN { { "one", 1 }, { "two", 2 }, { "three", 3 }, { "four", 4 } }
      dbAppend()
      FIELD->NAME := aRow[ 1 ]
      FIELD->QTY  := aRow[ 2 ]
   NEXT

   dbGoto( 2 )
   dbDelete()
   dbGoTop()

   browse := app:Browse()
   browse:Column( "Name", {|| FIELD->NAME }, 10 )
   browse:Column( "Qty", {|| FIELD->QTY }, 5 )
   browse:action := {|| nChosen := RecNo() }
   browse:dimmed := {|| Deleted() }
   app:onKey     := {| nKey | nKey == K_F8 .AND. AddRow() }

   Keys( { ;
      {|| lHead := ScreenText( 1, 1, 17 ) == "Name        Qty  " .AND. ScreenText( 2, 0, 80 ) == Replicate( "─", 80 ) }, ;
      {|| lCells := ScreenText( 3, 1, 17 ) == "one             1" .AND. ScreenText( 6, 1, 17 ) == "four            4" }, ;
      {|| lColors := ScreenAttr( 3, 1 ) == ColorToN( "W+/B" ) .AND. ScreenAttr( 3, 13 ) == ColorToN( "N/W*" ) }, ;
      {|| lDimmed := ScreenAttr( 4, 1 ) == ColorToN( "N+/W*" ) }, ;
      K_DOWN, {|| lMoved := ScreenAttr( 4, 1 ) == ColorToN( "W/B" ) .AND. ScreenAttr( 3, 1 ) == ColorToN( "N/W*" ) }, ;
      K_DOWN, K_ENTER, ;
      K_F8, {|| lAdded := ScreenText( 3, 1, 3 ) == "one" .AND. ScreenText( 7, 1, 4 ) == "five" .AND. ScreenAttr( 7, 1 ) == ColorToN( "W+/B" ) }, ;
      K_ESC } )
   app:Run()
   dbCloseArea()
   FErase( "tuitest.dbf" )

   Check( "headings and the line under them", lHead, .T. )
   Check( "cells, a number at the right edge", lCells, .T. )
   Check( "colors of the current cell and row", lColors, .T. )
   Check( "colors of a dimmed row", lDimmed, .T. )
   Check( "Down moves to a dimmed row", lMoved, .T. )
   Check( "Enter calls the action on the record", nChosen, 3 )
   Check( "a record added by an action is shown with the others", lAdded, .T. )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   A dialog with fields and buttons, opened from an action of the App
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestDialog()

   LOCAL app    := App():New( "Dialog" )
   LOCAL cName  := PadR( "Anna", 10 )
   LOCAL cCode  := Space( 4 )
   LOCAL lOk    := .F.
   LOCAL lFrame := .F.
   LOCAL lField := .F.
   LOCAL lUnder := .F.
   LOCAL lStill := .F.

   app:Menu( "Ask", K_F4, {|| lOk := Ask( app, @cName, @cCode ) } )

   Keys( { K_F4, {|| lFrame := "Name" $ ScreenText( 5, 10, 41 ) .AND. ScreenText( 6, 10, 1 ) == "│" .AND. ScreenText( 12, 10, 1 ) == "└" }, ;
      {|| lField := ScreenText( 7, 13, 5 ) == "Name:" .AND. ScreenText( 7, 20, 10 ) == "Anna      " .AND. Row() == 7 .AND. Col() == 20 }, ;
      "B", "o", K_F2, K_ESC } )
   app:Run()
   Check( "the frame and the title of a dialog", lFrame, .T. )
   Check( "a label, a field and its cursor", lField, .T. )
   Check( "the key of a button ends the dialog", lOk, .T. )
   Check( "the typed text is in the variable", cName, "Bona      " )

   // Esc closes the dialog alone; the App under it goes on
   Keys( { K_F4, "X", K_ESC, {|| lStill := .T. }, {|| lUnder := ! "Name:" $ ScreenText( 7, 0, 80 ) }, K_ESC } )
   app:Run()
   Check( "Esc ends the dialog with .F.", lOk, .F. )
   Check( "Esc gives up the typed text", cName, "Bona      " )
   Check( "the App goes on after the dialog", lStill, .T. )
   Check( "the dialog is gone from the screen", lUnder, .T. )

   Keys( { K_F4, "Z", K_TAB, K_TAB, K_ENTER, K_ESC } )
   app:Run()
   Check( "Tab to OK, Enter presses it", lOk, .T. )
   Check( "the text went to the variable with the focus", cName, "Zona      " )

   Keys( { K_F4, K_TAB, K_TAB, K_RIGHT, K_SPACE, K_ESC } )
   app:Run()
   Check( "Right to Cancel, Space presses it", lOk, .F. )

   Keys( { K_F4, K_ENTER, "a", "b", K_SH_TAB, "Q", K_DOWN, K_DOWN, K_ENTER, K_ESC } )
   app:Run()
   Check( "Enter, Shift+Tab and Down move the focus", lOk, .T. )
   Check( "a picture of a field", cCode, "AB  " )
   Check( "a field left with Shift+Tab", cName, "Qona      " )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

// A dialog of two fields; .T.: it was left with OK
STATIC FUNCTION Ask( app, cName, cCode )

   LOCAL dlg := app:Dialog( 5, 10, 12, 50, "Name" )

   dlg:Label( 1, 2, "Name:" )
   dlg:Field( 1, 9, BIND( cName ) )
   dlg:Label( 2, 2, "Code:" )
   dlg:Field( 2, 9, BIND( cCode ), "@!" )
   dlg:Button( 4, 9, "OK", K_F2, {|| dlg:Close( .T. ) } )
   dlg:Button( 4, 17, "Cancel", 0, {|| dlg:Close( .F. ) } )

   RETURN dlg:Run()

/* ---------------------------------------------------------------------------------------------
   A check box, radio buttons and a spin, in a dialog that runs without the App
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestControls()

   LOCAL app     := App():New( "Controls" )
   LOCAL dlg     := app:Dialog( 5, 10, 13, 50, "Controls" )
   LOCAL lActive := .T.
   LOCAL nKind   := 1
   LOCAL nCount  := 1
   LOCAL lDrawn  := .F.
   LOCAL lSpace  := .F.
   LOCAL lKey    := .F.
   LOCAL lRadio  := .F.
   LOCAL lHigh   := .F.
   LOCAL lLow    := .F.
   LOCAL lApp    := .F.

   dlg:Check( 1, 2, "Active", K_ALT_A, BIND( lActive ) )
   dlg:Radio( 2, 2, "One", 0, BIND( nKind ), 1 )
   dlg:Radio( 2, 11, "Two", 0, BIND( nKind ), 2 )
   dlg:Radio( 2, 20, "Three", K_ALT_T, BIND( nKind ), 3 )
   dlg:Spin( 3, 2, BIND( nCount ), 0, 3 )
   dlg:Button( 5, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   Keys( { ;
      {|| lApp := "Controls" $ ScreenText( 0, 0, 80 ) }, ;
      {|| lDrawn := ScreenText( 7, 13, 10 ) == "[x] Active" .AND. ScreenText( 8, 13, 7 ) == "(•) One" .AND. ScreenText( 9, 13, 3 ) == "1▼▲" }, ;
      K_SPACE, {|| lSpace := ! lActive .AND. ScreenText( 7, 13, 3 ) == "[ ]" }, ;
      K_ALT_A, {|| lKey := lActive }, ;
      K_TAB, K_RIGHT, K_SPACE,{|| lRadio := nKind == 2 .AND. ScreenText( 8, 13, 3 ) == "( )" .AND. ScreenText( 8, 22, 3 ) == "(•)" }, ;
      K_ALT_T, K_TAB, ;
      K_UP, K_UP, K_UP, "+", {|| lHigh := nCount == 3 }, ;
      "-", K_DOWN, K_DOWN, K_DOWN, K_DOWN, {|| lLow := nCount == 0 }, ;
      K_UP, K_F2 } )
   Check( "a dialog runs without the App", dlg:Run(), .T. )
   Check( "the App is drawn under the dialog", lApp, .T. )
   Check( "a check box, a radio button and a spin", lDrawn, .T. )
   Check( "Space changes a check box", lSpace, .T. )
   Check( "the key of a check box", lKey, .T. )
   Check( "Space chooses a radio button", lRadio, .T. )
   Check( "the key of a radio button", nKind, 3 )
   Check( "a spin stops at its high limit", lHigh, .T. )
   Check( "a spin stops at its low limit", lLow, .T. )
   Check( "Up makes a spin larger", nCount, 1 )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   Closing: the close button of the window of the system and Close() of a window under a dialog
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestClosing()

   LOCAL app   := App():New( "Closing" )
   LOCAL lOpen := .F.
   LOCAL xDialog
   LOCAL xApp

   app:onClose := {|| AskApp() > 0 .AND. lLetApp }
   app:Menu( "Open", K_F4, {|| xDialog := Inner( app ) } )

   // the App says no: the dialog stays open too
   nAskedApp    := 0
   nAskedDialog := 0
   lLetApp      := .F.
   Keys( { K_F4, K_CLOSE, {|| lOpen := "Inner" $ ScreenText( 5, 10, 31 ) }, {|| lLetApp := .T. }, K_CLOSE } )
   xApp := app:Run()
   Check( "K_CLOSE asks the dialog", nAskedDialog, 2 )
   Check( "K_CLOSE asks the App under the dialog", nAskedApp, 2 )
   Check( "one .F. keeps every window open", lOpen, .T. )
   Check( "K_CLOSE ends the dialog with .F.", xDialog, .F. )
   Check( "K_CLOSE ends the App with .F.", xApp, .F. )

   // Close() of the App from an action of the dialog closes both
   nAskedApp    := 0
   nAskedDialog := 0
   Keys( { K_F4, K_F9 } )
   Check( "Close( 9 ) of the App under a dialog", app:Run(), 9 )
   Check( "the dialog over it was asked", nAskedDialog, 1 )
   Check( "the dialog over it ended with .F.", xDialog, .F. )

   // K_CLOSE while a menu is open
   lLetApp := .T.
   app:Menu( "More", K_ALT_M ):Item( "Nothing", 0, {|| Note( "nothing" ) } )
   Keys( { K_ALT_M, K_CLOSE } )
   Check( "K_CLOSE in an open menu ends the App", app:Run(), .F. )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

// A dialog that counts how often it is asked before it closes
STATIC FUNCTION Inner( app )

   LOCAL dlg := app:Dialog( 5, 10, 10, 40, "Inner" )

   dlg:onClose := {|| AskDialog() > 0 }
   dlg:Button( 1, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )
   dlg:Button( 1, 10, "Quit", K_F9, {|| app:Close( 9 ) } )

   RETURN dlg:Run()

STATIC FUNCTION AskDialog()

   nAskedDialog++

   RETURN nAskedDialog

/* ---------------------------------------------------------------------------------------------
   The mouse: the menu bar, the items of a menu, a browse and the controls of a dialog
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestMouse()

   LOCAL app     := App():New( "Mouse" )
   LOCAL dlg     := app:Dialog( 5, 10, 13, 50, "Controls" )
   LOCAL nChosen := 0
   LOCAL lActive := .T.
   LOCAL nKind   := 1
   LOCAL nCount  := 1
   LOCAL lItems  := .F.
   LOCAL lClick  := .F.
   LOCAL lWheel  := .F.
   LOCAL lSpin   := .F.
   LOCAL browse
   LOCAL menu
   LOCAL aRow

   FErase( "tuitest.dbf" )
   dbCreate( "tuitest", { { "NAME", "C", 10, 0 }, { "QTY", "N", 3, 0 } } )
   dbUseArea( .T., NIL, "tuitest", "TUITEST", .F. )
   FOR EACH aRow IN { { "one", 1 }, { "two", 2 }, { "three", 3 }, { "four", 4 } }
      dbAppend()
      FIELD->NAME := aRow[ 1 ]
      FIELD->QTY  := aRow[ 2 ]
   NEXT

   dbGoTop()

   menu := app:Menu( "File", K_ALT_F )
   menu:Item( "Open", 0, {|| Note( "open" ) } )
   menu:Item( "Exit", 0, {|| app:Close( .T. ) } )

   browse := app:Browse()
   browse:Column( "Name", {|| FIELD->NAME }, 10 )
   browse:Column( "Qty", {|| FIELD->QTY }, 5 )
   browse:action := {|| nChosen := RecNo() }

   // the menu bar is the row 1, the first record the row 4
   cLog := ""
   Keys( { ;
      {|| Mouse( 1, 2, K_LBUTTONDOWN ) }, {|| lItems := ScreenText( 3, 2, 5 ) == " Open" }, {|| Mouse( 3, 3, K_LBUTTONDOWN ) }, ;
      {|| Mouse( 1, 2, K_LBUTTONDOWN ) }, {|| Mouse( 10, 40, K_LBUTTONDOWN ) }, ;
      {|| Mouse( 6, 3, K_LBUTTONDOWN ) }, {|| lClick := RecNo() == 3 }, ;
      {|| Mouse( 5, 3, K_MWBACKWARD ) }, {|| lWheel := RecNo() == 4 }, ;
      {|| Mouse( 5, 3, K_LBUTTONDOWN ) }, {|| Mouse( 5, 3, K_LDBLCLK ) }, ;
      {|| Mouse( 1, 2, K_LBUTTONDOWN ) }, {|| Mouse( 4, 3, K_LBUTTONDOWN ) } } )
   Check( "a click on an item of a menu", app:Run(), .T. )
   Check( "a click on the menu bar opens the menu", lItems, .T. )
   Check( "a click beside an open menu leaves it", cLog, "open " )
   Check( "a click on a row of a browse", lClick, .T. )
   Check( "the wheel moves the cursor of a browse", lWheel, .T. )
   Check( "a double click calls the action of a browse", nChosen, 2 )

   dlg:Check( 1, 2, "Active", 0, BIND( lActive ) )
   dlg:Radio( 2, 2, "One", 0, BIND( nKind ), 1 )
   dlg:Radio( 2, 11, "Two", 0, BIND( nKind ), 2 )
   dlg:Spin( 3, 2, BIND( nCount ), 0, 3 )
   dlg:Button( 5, 2, "OK", 0, {|| dlg:Close( .T. ) } )

   // the client area of the dialog begins at the row 6 and the column 11
   Keys( { ;
      {|| Mouse( 7, 14, K_LBUTTONDOWN ) }, ;
      {|| Mouse( 8, 23, K_LBUTTONDOWN ) }, ;
      {|| Mouse( 9, 15, K_LBUTTONDOWN ) }, {|| Mouse( 9, 15, K_LBUTTONDOWN ) }, {|| Mouse( 9, 14, K_LBUTTONDOWN ) }, {|| lSpin := nCount == 2 }, ;
      {|| Mouse( 9, 13, K_MWFORWARD ) }, ;
      {|| Mouse( 2, 2, K_LBUTTONDOWN ) }, ;
      {|| Mouse( 11, 14, K_LBUTTONDOWN ) } } )
   Check( "a click on a button", dlg:Run(), .T. )
   Check( "a click on a check box", lActive, .F. )
   Check( "a click on a radio button", nKind, 2 )
   Check( "a click on the arrows of a spin", lSpin, .T. )
   Check( "the wheel on a spin", nCount, 3 )
   dbCloseArea()
   FErase( "tuitest.dbf" )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

// Put the mouse at nRow, nCol; the result is nKey, the event the window gets
STATIC FUNCTION Mouse( nRow, nCol, nKey )

   MSetPos( nRow, nCol )

   RETURN nKey

/* ---------------------------------------------------------------------------------------------
   A dialog that goes beyond the screen and a menu longer than the screen
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestSize()

   LOCAL app    := App():New( "Size" )
   LOCAL dlg    := app:Dialog( 20, 70, 27, 95, "Corner" )
   LOCAL menu   := app:Menu( "Long", K_ALT_L )
   LOCAL lMoved := .F.
   LOCAL lFirst := .F.
   LOCAL lLast  := .F.
   LOCAL i

   FOR i := 1 TO 40
      menu:Item( "Item " + LTrim( Str( i ) ), 0, {|| Note( "item" ) } )
   NEXT

   menu:Item( "Last", 0, {|| Note( "last" ) } )
   app:Menu( "Corner", K_F4, {|| dlg:Run() } )
   dlg:Button( 1, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   cLog := ""
   Keys( { ;
      K_F4, {|| lMoved := ScreenText( 24, 79, 1 ) == "┘" .AND. "Corner" $ ScreenText( 17, 54, 26 ) }, K_F2, ;
      K_ALT_L, {|| lFirst := ScreenText( 3, 2, 7 ) == " Item 1" .AND. ScreenText( 24, 10, 1 ) == "▼" }, ;
      K_END, {|| lLast := ScreenText( 23, 2, 5 ) == " Last" .AND. ScreenText( 2, 10, 1 ) == "▲" }, K_ENTER, ;
      K_ESC } )
   app:Run()
   Check( "a dialog beyond the screen is moved onto it", lMoved, .T. )
   Check( "a long menu is cut to the screen", lFirst, .T. )
   Check( "a long menu scrolls to its last item", lLast, .T. )
   Check( "the last item of a long menu", cLog, "last " )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   The title bar: its boxes, the menu of the system, a window rolled up, made large and moved
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestTitle()

   LOCAL app     := App():New( "Title" )
   LOCAL dlg     := app:Dialog( 5, 10, 12, 50, "Inner" )
   LOCAL lBoxes  := .F.
   LOCAL lRolled := .F.
   LOCAL lDown   := .F.
   LOCAL lLarge  := .F.
   LOCAL lNormal := .F.
   LOCAL lMenu   := .F.
   LOCAL lMoved  := .F.
   LOCAL xDialog

   app:status := "Ready"
   app:Menu( "Open", K_F4, {|| xDialog := dlg:Run() } )
   dlg:Button( 1, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   // the boxes of the dialog: the system at the column 10, the two of the size at 45 and 48
   Keys( { K_F4, ;
      {|| lBoxes := ScreenText( 0, 0, 3 ) == "[─]" .AND. ScreenText( 0, 74, 6 ) == "[▼][↕]" .AND. ScreenText( 5, 10, 3 ) == "[─]" .AND. ScreenText( 5, 45, 6 ) == "[▼][▲]" }, ;
      {|| Mouse( 5, 46, K_LBUTTONDOWN ) }, {|| lRolled := ScreenText( 5, 45, 3 ) == "[↕]" .AND. ScreenText( 6, 10, 1 ) == " " }, ;
      {|| Mouse( 5, 46, K_LBUTTONDOWN ) }, {|| lDown := ScreenText( 6, 10, 1 ) == "│" .AND. "OK" $ ScreenText( 7, 10, 20 ) }, ;
      {|| Mouse( 5, 49, K_LBUTTONDOWN ) }, {|| lLarge := ScreenText( 2, 0, 3 ) == "[─]" .AND. ScreenText( 2, 77, 3 ) == "[↕]" .AND. ScreenText( 23, 79, 1 ) == "┘" }, ;
      {|| Mouse( 2, 30, K_LDBLCLK ) }, {|| lNormal := ScreenText( 5, 10, 3 ) == "[─]" .AND. ScreenText( 12, 50, 1 ) == "┘" }, ;
      K_ALT_MINUS, {|| lMenu := ScreenText( 8, 11, 9 ) == " Minimize" .AND. ScreenText( 11, 11, 6 ) == " Close" }, K_ESC, ;
      {|| Mouse( 5, 30, K_LBUTTONDOWN ) }, {|| Mouse( 8, 40, K_MOUSEMOVE ) }, K_LBUTTONUP, ;
      {|| lMoved := ScreenText( 8, 20, 3 ) == "[─]" .AND. ScreenText( 15, 60, 1 ) == "┘" .AND. ScreenText( 5, 10, 3 ) == "   " }, ;
      K_ALT_MINUS, "c", ;
      K_F4, {|| Mouse( 8, 21, K_LBUTTONDOWN ) }, {|| Mouse( 8, 21, K_LDBLCLK ) }, ;
      K_ALT_MINUS, K_END, K_ENTER } )
   app:Run()
   Check( "the boxes of the title bars", lBoxes, .T. )
   Check( "a box rolls the window up", lRolled, .T. )
   Check( "the box rolls it down again", lDown, .T. )
   Check( "a box makes the window large", lLarge, .T. )
   Check( "a double click on the title gives the size back", lNormal, .T. )
   Check( "Alt+- opens the menu of the system", lMenu, .T. )
   Check( "the title moves the window", lMoved, .T. )
   Check( "Close of the menu of the system", xDialog, .F. )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   The title bar of the App: it rolls up inside the screen and becomes a window on the desktop; a double click
   on the box of the system closes a window
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestTitleApp()

   LOCAL app     := App():New( "Roll" )
   LOCAL dlg     := app:Dialog( 5, 10, 12, 50, "Inner" )
   LOCAL lShown  := .F.
   LOCAL lRolled := .F.
   LOCAL lDown   := .F.
   LOCAL lSize   := .F.
   LOCAL lMoved  := .F.
   LOCAL lFull   := .F.
   LOCAL lOpen   := .F.
   LOCAL lClosed := .F.

   app:Menu( "Open", K_F4, {|| dlg:Run() } )
   app:Label( 1, 2, "Hello" )
   dlg:Button( 1, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   Keys( { ;
      {|| lShown := ScreenText( 3, 2, 5 ) == "Hello" .AND. ScreenText( 0, 74, 6 ) == "[▼][↕]" }, ;
      {|| Mouse( 0, 75, K_LBUTTONDOWN ) }, {|| lRolled := ScreenText( 0, 74, 3 ) == "[↕]" .AND. ScreenText( 1, 0, 6 ) == "      " .AND. ScreenText( 3, 2, 5 ) == "     " }, ;
      {|| Mouse( 0, 75, K_LBUTTONDOWN ) }, {|| lDown := ScreenText( 3, 2, 5 ) == "Hello" .AND. ScreenText( 1, 0, 6 ) == "  Open" }, ;
      {|| Mouse( 0, 78, K_LBUTTONDOWN ) }, {|| lSize := ScreenText( 2, 4, 3 ) == "[─]" .AND. ScreenText( 2, 70, 6 ) == "[▼][▲]" .AND. ScreenText( 5, 7, 5 ) == "Hello" .AND. ScreenText( 0, 0, 3 ) == "   " }, ;
      {|| Mouse( 2, 30, K_LBUTTONDOWN ) }, {|| Mouse( 1, 29, K_MOUSEMOVE ) }, K_LBUTTONUP, {|| lMoved := ScreenText( 1, 3, 3 ) == "[─]" .AND. ScreenText( 2, 4, 3 ) != "[─]" }, ;
      {|| Mouse( 1, 73, K_LBUTTONDOWN ) }, {|| lFull := ScreenText( 0, 74, 6 ) == "[▼][↕]" .AND. ScreenText( 3, 2, 5 ) == "Hello" }, ;
      K_F4, {|| lOpen := ScreenText( 5, 10, 3 ) == "[─]" }, ;
      {|| Mouse( 5, 11, K_LBUTTONDOWN ) }, {|| Mouse( 5, 11, K_LDBLCLK ) }, ;
      {|| lClosed := ! ( ScreenText( 5, 10, 3 ) == "[─]" ) }, ;
      K_ALT_MINUS, "c" } )
   app:Run()
   Check( "the App with its title bar", lShown, .T. )
   Check( "a box rolls the App up inside the screen", lRolled, .T. )
   Check( "the box rolls the App down again", lDown, .T. )
   Check( "a box makes the App a window on the desktop", lSize, .T. )
   Check( "the title moves the App", lMoved, .T. )
   Check( "the box gives the App the whole screen back", lFull, .T. )
   Check( "a dialog over the App", lOpen, .T. )
   Check( "a double click on the box of the system closes", lClosed, .T. )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   The frame makes a window larger and smaller
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestResize()

   LOCAL app    := App():New( "Resize" )
   LOCAL dlg    := app:Dialog( 5, 10, 12, 50, "Inner" )
   LOCAL lRight := .F.
   LOCAL lBoth  := .F.
   LOCAL lLeft  := .F.
   LOCAL lSmall := .F.

   dlg:Button( 1, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   Keys( { ;
      {|| Mouse( 8, 50, K_LBUTTONDOWN ) }, {|| Mouse( 8, 55, K_MOUSEMOVE ) }, K_LBUTTONUP, ;
      {|| lRight := ScreenText( 12, 55, 1 ) == "┘" .AND. ScreenText( 5, 50, 6 ) == "[▼][▲]" .AND. ScreenText( 12, 10, 1 ) == "└" }, ;
      {|| Mouse( 12, 55, K_LBUTTONDOWN ) }, {|| Mouse( 15, 60, K_MOUSEMOVE ) }, K_LBUTTONUP, ;
      {|| lBoth := ScreenText( 15, 60, 1 ) == "┘" .AND. ScreenText( 15, 10, 1 ) == "└" }, ;
      {|| Mouse( 9, 10, K_LBUTTONDOWN ) }, {|| Mouse( 9, 20, K_MOUSEMOVE ) }, K_LBUTTONUP, ;
      {|| lLeft := ScreenText( 5, 20, 3 ) == "[─]" .AND. ScreenText( 15, 20, 1 ) == "└" .AND. "OK" $ ScreenText( 7, 20, 20 ) }, ;
      {|| Mouse( 15, 60, K_LBUTTONDOWN ) }, {|| Mouse( 0, 0, K_MOUSEMOVE ) }, K_LBUTTONUP, ;
      {|| lSmall := ScreenText( 7, 20, 1 ) == "└" .AND. ScreenText( 7, 31, 1 ) == "┘" .AND. ScreenText( 5, 20, 3 ) == "[─]" }, ;
      K_ESC } )
   Check( "Esc closes the small dialog of the frame", dlg:Run(), .F. )
   Check( "the right side of the frame follows the mouse", lRight, .T. )
   Check( "a corner moves the bottom and the side", lBoth, .T. )
   Check( "the left side of the frame follows the mouse", lLeft, .T. )
   Check( "a window keeps its title bar and one row", lSmall, .T. )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   The windows inside the App: shown together, the one on the top gets the keys
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestChildren()

   LOCAL app     := App():New( "MDI" )
   LOCAL one     := app:Window( 1, 2, 8, 30, "One" )
   LOCAL two     := app:Window( 3, 10, 10, 40, "Two" )
   LOCAL cName   := "aaa  "
   LOCAL lFlag   := .F.
   LOCAL lInsert := ReadInsert( .T. )
   LOCAL lShown  := .F.
   LOCAL lColors := .F.
   LOCAL lSpace  := .F.
   LOCAL lNext   := .F.
   LOCAL lClick  := .F.
   LOCAL lInside := .F.
   LOCAL lClosed := .F.
   LOCAL nLeft   := -1

   app:Menu( "Exit", K_ALT_X, {|| app:Close() } )
   one:Field( 1, 2, BIND( cName ) )
   two:Check( 1, 2, "Flag", 0, BIND( lFlag ) )
   one:Show()
   two:Show()

   Keys( { ;
      {|| lShown := ScreenText( 3, 2, 3 ) == "[─]" .AND. ScreenText( 5, 10, 3 ) == "[─]" .AND. ScreenText( 7, 13, 8 ) == "[ ] Flag" }, ;
      {|| lColors := ScreenAttr( 5, 20 ) == ColorToN( "W+/B" ) .AND. ScreenAttr( 3, 8 ) == ColorToN( "N/W" ) }, ;
      K_SPACE, {|| lSpace := lFlag }, ;
      K_CTRL_F6, {|| lNext := ScreenAttr( 3, 8 ) == ColorToN( "W+/B" ) .AND. ScreenText( 5, 5, 3 ) == "aaa" }, ;
      "b", {|| Mouse( 11, 35, K_LBUTTONDOWN ) }, {|| lClick := Left( cName, 1 ) == "b" .AND. ScreenAttr( 5, 20 ) == ColorToN( "W+/B" ) }, ;
      {|| Mouse( 5, 20, K_LBUTTONDOWN ) }, {|| Mouse( 0, 0, K_MOUSEMOVE ) }, K_LBUTTONUP, ;
      {|| lInside := ScreenText( 2, 0, 3 ) == "[─]" .AND. ScreenText( 5, 10, 3 ) != "[─]" }, ;
      K_ESC, {|| lClosed := ScreenText( 2, 0, 3 ) != "[─]" .AND. ScreenAttr( 3, 8 ) == ColorToN( "W+/B" ) }, ;
      K_CTRL_F4, {|| nLeft := Len( app:children ), NIL }, ;
      K_ALT_X } )
   app:Run()
   Check( "two windows inside the App", lShown, .T. )
   Check( "the window on the top has the color of the title", lColors, .T. )
   Check( "the window on the top gets the keys", lSpace, .T. )
   Check( "Ctrl+F6 brings the next window to the top", lNext, .T. )
   Check( "a click brings a window to the top", lClick, .T. )
   Check( "a window stays inside the App", lInside, .T. )
   Check( "Esc closes the window on the top", lClosed, .T. )
   Check( "Ctrl+F4 closes the last window", nLeft, 0 )
   Check( "every key of the scripts was read", Done(), .T. )
   ReadInsert( lInsert )

   RETURN

/* ---------------------------------------------------------------------------------------------
   A memo: its lines, the keys of the text, the text in the variable
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestMemo()

   LOCAL app     := App():New( "Memo" )
   LOCAL dlg     := app:Dialog( 5, 10, 15, 60, "Memo" )
   LOCAL cText   := "one twó three four five"
   LOCAL lInsert := ReadInsert( .T. )
   LOCAL lDrawn  := .F.
   LOCAL lScroll := .F.
   LOCAL cAfter  := ""

   dlg:Memo( 1, 2, 3, 10, BIND( cText ) )
   dlg:Button( 5, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   Keys( { ;
      {|| lDrawn := ScreenText( 7, 13, 7 ) == "one twó" .AND. ScreenText( 8, 13, 5 ) == "three" .AND. ScreenText( 9, 13, 9 ) == "four five" }, ;
      "X", K_CTRL_HOME, K_DOWN, K_DOWN, "!", K_CTRL_END, K_ENTER, "w", "q", K_BS, ;
      {|| lScroll := ScreenText( 7, 13, 5 ) == "!four" .AND. ScreenText( 8, 13, 4 ) == "five" .AND. ScreenText( 9, 13, 2 ) == "w " }, ;
      K_TAB, {|| cAfter := cText }, K_SH_TAB, "Q", K_ESC } )
   Check( "Esc closes the dialog of the memo", dlg:Run(), .F. )
   Check( "a memo breaks its lines after a space", lDrawn, .T. )
   Check( "a memo scrolls to its cursor", lScroll, .T. )
   Check( "the text of a memo goes to the variable", cAfter, "Xone twó three !four five" + Chr( 13 ) + Chr( 10 ) + "w" )
   Check( "Esc gives the editing of a memo up", cText, cAfter )
   Check( "every key of the scripts was read", Done(), .T. )
   ReadInsert( lInsert )

   RETURN

/* ---------------------------------------------------------------------------------------------
   A list and a combo
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestList()

   LOCAL app     := App():New( "List" )
   LOCAL dlg     := app:Dialog( 5, 10, 15, 60, "List" )
   LOCAL aItems  := { "Alpha", "Beta", "Gamma", "Delta", "Epsilon", "Zeta" }
   LOCAL nItem   := 1
   LOCAL nCombo  := 2
   LOCAL nAction := 0
   LOCAL lDrawn  := .F.
   LOCAL lScroll := .F.
   LOCAL lLetter := .F.
   LOCAL lStep   := .F.
   LOCAL lOpen   := .F.
   LOCAL lChosen := .F.
   LOCAL lMouse  := .F.
   LOCAL oList

   oList := dlg:List( 1, 2, 3, 12, aItems, BIND( nItem ) )
   oList:action := {|| nAction := nItem }
   dlg:Combo( 5, 2, NIL, aItems, BIND( nCombo ) )
   dlg:Button( 7, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   Keys( { ;
      {|| lDrawn := ScreenText( 7, 13, 6 ) == " Alpha" .AND. ScreenText( 11, 13, 5 ) == " Beta" .AND. ScreenText( 11, 22, 1 ) == "▼" }, ;
      K_DOWN, K_DOWN, K_DOWN, {|| lScroll := nItem == 4 .AND. ScreenText( 7, 13, 5 ) == " Beta" .AND. ScreenText( 9, 13, 6 ) == " Delta" }, ;
      "e", {|| lLetter := nItem == 5 }, K_ENTER, ;
      K_TAB, K_DOWN, {|| lStep := nCombo == 3 .AND. ScreenText( 11, 13, 6 ) == " Gamma" }, ;
      K_F4, {|| lOpen := ScreenText( 12, 13, 6 ) == " Alpha" .AND. ScreenText( 17, 13, 5 ) == " Zeta" }, ;
      K_END, K_ENTER, {|| lChosen := nCombo == 6 .AND. ScreenText( 11, 13, 5 ) == " Zeta" }, ;
      {|| Mouse( 11, 15, K_LBUTTONDOWN ) }, {|| Mouse( 13, 15, K_LBUTTONDOWN ) }, {|| lMouse := nCombo == 2 }, ;
      K_F4, K_DOWN, K_ESC, K_F2 } )
   Check( "the dialog of the list", dlg:Run(), .T. )
   Check( "a list and a combo", lDrawn, .T. )
   Check( "a list scrolls to the chosen item", lScroll, .T. )
   Check( "a letter chooses an item of a list", lLetter, .T. )
   Check( "Enter calls the action of a list", nAction, 5 )
   Check( "Down chooses the next item of a combo", lStep, .T. )
   Check( "F4 opens the list of a combo", lOpen, .T. )
   Check( "Enter chooses an item of the open list", lChosen, .T. )
   Check( "the mouse opens a combo and chooses", lMouse, .T. )
   Check( "Esc leaves the choice of a combo", nCombo, 2 )
   Check( "every key of the scripts was read", Done(), .T. )

   RETURN

/* ---------------------------------------------------------------------------------------------
   Tabs and the controls of their pages
   --------------------------------------------------------------------------------------------- */

STATIC PROCEDURE TestTabs()

   LOCAL app     := App():New( "Tabs" )
   LOCAL dlg     := app:Dialog( 5, 10, 15, 60, "Tabs" )
   LOCAL cName   := "Anna      "
   LOCAL lActive := .T.
   LOCAL lInsert := ReadInsert( .T. )
   LOCAL lFirst  := .F.
   LOCAL lSecond := .F.
   LOCAL lSpace  := .F.
   LOCAL lBack   := .F.
   LOCAL lClick  := .F.
   LOCAL oTabs
   LOCAL oPage

   oTabs := dlg:Tabs( 0, 0, 5, 0 )
   oPage := oTabs:Page( "General", K_ALT_G )
   oPage:Field( 1, 2, BIND( cName ) )
   oPage := oTabs:Page( "Notes", K_ALT_N )
   oPage:Check( 1, 2, "Active", 0, BIND( lActive ) )
   dlg:Button( 7, 2, "OK", K_F2, {|| dlg:Close( .T. ) } )

   Keys( { ;
      {|| lFirst := ScreenText( 6, 11, 16 ) == " General  Notes " .AND. ScreenText( 8, 13, 4 ) == "Anna" }, ;
      K_RIGHT, {|| lSecond := ScreenText( 8, 13, 10 ) == "[x] Active" }, ;
      K_TAB, K_SPACE, {|| lSpace := ! lActive }, ;
      K_ALT_G, {|| lBack := ScreenText( 8, 13, 4 ) == "Anna" }, ;
      K_TAB, "B", {|| Mouse( 6, 22, K_LBUTTONDOWN ) }, ;
      {|| lClick := ScreenText( 8, 13, 3 ) == "[ ]" .AND. Left( cName, 1 ) == "B" }, ;
      K_F2 } )
   Check( "the dialog of the tabs", dlg:Run(), .T. )
   Check( "the labels and the first page of tabs", lFirst, .T. )
   Check( "Right shows the next page", lSecond, .T. )
   Check( "Tab goes to a control of the page shown", lSpace, .T. )
   Check( "the key of a page shows it", lBack, .T. )
   Check( "a click on a label shows its page", lClick, .T. )
   Check( "every key of the scripts was read", Done(), .T. )
   ReadInsert( lInsert )

   RETURN

/* ---------------------------------------------------------------------------------------------
   The script of keys and the checks
   --------------------------------------------------------------------------------------------- */

// The keys of the next Run(): a number is a key, a text its first character, a block is called
// while the window is open
STATIC PROCEDURE Keys( aKeys )

   aScript := aKeys
   nStep   := 1

   RETURN

// The block of GtSetKeyRead(): the next key of the script. After a block the window gets an event
// of the mouse, which it leaves alone. A script that ran out gives Esc, so no window waits for ever
STATIC FUNCTION NextKey()

   LOCAL xStep

   IF nStep > Len( aScript )
      nOver++
      IF nOver > 50
         OutStd( "xDev TUI test: a window does not close" + Chr( 10 ) )
         ErrorLevel( 2 )
         Quit()
      ENDIF

      RETURN K_ESC
   ENDIF

   xStep := aScript[ nStep ]
   nStep++

   // a block gives the key itself, as Mouse() does, or looks at the screen: then the window gets an
   // event of the mouse that it leaves alone
   IF ValType( xStep ) == "B"
      xStep := Eval( xStep )
      RETURN IIF( ValType( xStep ) == "N", xStep, K_MOUSEMOVE )
   ENDIF

   RETURN IIF( ValType( xStep ) == "C", Asc( xStep ), xStep )

// .T.: the last script was read to its end and no script ran out
STATIC FUNCTION Done()

   RETURN nStep == Len( aScript ) + 1 .AND. nOver == 0

// The characters of nLength cells of the screen
STATIC FUNCTION ScreenText( nRow, nCol, nLength )

   LOCAL cScreen := SaveScreen( nRow, nCol, nRow, nCol + nLength - 1 )
   LOCAL cText   := ""
   LOCAL n

   // a cell is 12 bytes; the first two are its character
   FOR n := 0 TO nLength - 1
      cText += Chr( Bin2W( BSubStr( cScreen, n * 12 + 1, 2 ) ) )
   NEXT

   RETURN cText

STATIC PROCEDURE Check( cTitle, xResult, xExpected )

   nChecks++
   IF ! ( ValType( xResult ) == ValType( xExpected ) .AND. xResult == xExpected )
      nErrors++
      OutStd( "  ERROR  " + cTitle + Chr( 10 ) )
   ENDIF

   RETURN
