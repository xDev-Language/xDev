/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: control.prg
 *
 */

#include "button.ch"
#include "getexit.ch"
#include "inkey.ch"
#include "setcurs.ch"
#include "tui.ch"
#include "internal.ch"

/* ---------------------------------------------------------------------------------------------
   __Control: what every control of a window has. row and col count from the client area of the
   window; top, left, bottom and right are the place on the screen, set by Place(). Inside
   xDev TUI; a program gets its controls from the methods of a window.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Control

   DATA window
   DATA row       AS INT     INIT 0
   DATA col       AS INT     INIT 0
   // 0 or less: to the edge of the client area, less that many cells
   DATA height    AS INT     INIT 1
   DATA width     AS INT     INIT 0
   DATA top       AS INT     INIT 0
   DATA left      AS INT     INIT 0
   DATA bottom    AS INT     INIT 0
   DATA right     AS INT     INIT 0
   // .T.: the control lies inside the client area
   DATA visible   AS LOGIC   INIT .F.
   DATA label     AS STRING  INIT ""
   DATA key       AS INT     INIT 0
   DATA enabled   AS LOGIC   INIT .T.
   DATA canFocus  AS LOGIC   INIT .F.
   DATA hasFocus  AS LOGIC   INIT .F.
   DATA action
   // The block of the variable of the control, BIND()
   DATA bind
   // The page of tabs the control lies on; NIL: none
   DATA owner

   METHOD New( oWindow, nRow, nCol, cLabel, nKey )
   METHOD Cancel()
   METHOD Color( cName )
   METHOD Commit()
   METHOD Cursor()
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD OwnsKey( nKey )
   METHOD Place( nTop, nLeft, nBottom, nRight )
   METHOD Press()
   METHOD Reload()
   METHOD SetFocus( lOn )
   METHOD Wheel( nStep )

ENDCLASS

// A control of oWindow, as wide as its label
METHOD New( oWindow, nRow, nCol, cLabel, nKey ) CLASS __Control

   ::window := oWindow
   ::row    := nRow
   ::col    := nCol
   IF cLabel != NIL
      ::label := cLabel
      ::width := Len( cLabel )
   ENDIF

   IF nKey != NIL
      ::key := nKey
   ENDIF

   RETURN Self

// Esc closes the window: the value being edited is given up
METHOD Cancel() CLASS __Control

   RETURN Self

// The color of a part of the screen, from the colors of the App
METHOD Color( cName ) CLASS __Control

   RETURN ::window:app:colors[ cName ]

// The value being edited goes to the variable, before an action is called
METHOD Commit() CLASS __Control

   RETURN Self

// Put the cursor of the control with the focus; no cursor here
METHOD Cursor() CLASS __Control

   SetCursor( SC_NONE )

   RETURN Self

// Draw the control; lFull: the whole window is drawn again
METHOD Display( lFull ) CLASS __Control

   Unused( lFull )

   RETURN Self

// A key for the control with the focus; the result is KEY_...
METHOD OnKey( nKey ) CLASS __Control

   Unused( nKey )

   RETURN KEY_IGNORED

// .T.: nKey is the key of the control
METHOD OwnsKey( nKey ) CLASS __Control

   RETURN ::key == nKey

// The place on the screen, from the client area of the window
METHOD Place( nTop, nLeft, nBottom, nRight ) CLASS __Control

   LOCAL nHeight
   LOCAL nWidth

   ::top    := nTop + ::row
   ::left   := nLeft + ::col
   nHeight  := IIF( ::height > 0, ::height, nBottom - ::top + 1 + ::height )
   nWidth   := IIF( ::width > 0, ::width, nRight - ::left + 1 + ::width )
   ::bottom := ::top + nHeight - 1
   ::right  := ::left + nWidth - 1
   ::visible := nHeight > 0 .AND. nWidth > 0 .AND. ::row >= 0 .AND. ::col >= 0 .AND. ;
                ::bottom <= nBottom .AND. ::right <= nRight

   RETURN Self

// The key of the control was pressed
METHOD Press() CLASS __Control

   RETURN Self

// The variable may have changed in an action: show it again
METHOD Reload() CLASS __Control

   RETURN Self

// The focus comes or goes
METHOD SetFocus( lOn ) CLASS __Control

   ::hasFocus := lOn

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Label: a text.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Label FROM __Control

   METHOD Display( lFull )

ENDCLASS

// Draw the text
METHOD Display( lFull ) CLASS __Label

   Unused( lFull )
   __TuiOut( ::top, ::left, ::label, ::right - ::left + 1, ::Color( IIF( ::enabled, "label", "off" ) ) )

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Button: a push button, as wide as its label and two cells on each side. Enter, Space or its
   key calls the action.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Button FROM __Control

   METHOD New( oWindow, nRow, nCol, cLabel, nKey, bAction )
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Press()

ENDCLASS

// A button that takes the focus
METHOD New( oWindow, nRow, nCol, cLabel, nKey, bAction ) CLASS __Button

   Super:New( oWindow, nRow, nCol, cLabel, nKey )
   ::width    := Len( ::label ) + 4
   ::canFocus := .T.
   ::action   := bAction

   RETURN Self

// Draw the button, in another color when it has the focus or is not enabled
METHOD Display( lFull ) CLASS __Button

   LOCAL cColor := ::Color( IIF( ! ::enabled, "buttonOff", IIF( ::hasFocus, "buttonOn", "button" ) ) )

   Unused( lFull )
   __TuiOut( ::top, ::left, "  " + ::label, ::right - ::left + 1, cColor )

   RETURN Self

// Enter or Space calls the action, Left and Right go to the control before and after
METHOD OnKey( nKey ) CLASS __Button

   DO CASE
   CASE nKey == K_ENTER .OR. nKey == K_SPACE
      ::Press()
      RETURN KEY_HANDLED
   CASE nKey == K_LEFT
      RETURN KEY_PREV
   CASE nKey == K_RIGHT
      RETURN KEY_NEXT
   ENDCASE

   RETURN KEY_IGNORED

// Call the action of the button
METHOD Press() CLASS __Button

   ::window:Action( ::action )

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Check: a check box of a logical variable. Space or its key changes the value.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Check FROM __Control

   METHOD New( oWindow, nRow, nCol, cLabel, nKey, bVar )
   METHOD Cursor()
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Press()

ENDCLASS

// A check box of the variable of bVar
METHOD New( oWindow, nRow, nCol, cLabel, nKey, bVar ) CLASS __Check

   Super:New( oWindow, nRow, nCol, cLabel, nKey )
   ::width    := Len( ::label ) + 4
   ::canFocus := .T.
   ::bind     := bVar

   RETURN Self

// The cursor inside the box
METHOD Cursor() CLASS __Check

   SetPos( ::top, ::left + IIF( __TuiPictures(), 0, 1 ) )
   SetCursor( SC_NORMAL )

   RETURN Self

// Draw the box and its label
METHOD Display( lFull ) CLASS __Check

   // the picture of the box has its own margin on the right
   LOCAL cBox := __TuiGadget( IIF( Eval( ::bind ), "checkOn", "checkOff" ) ) + IIF( __TuiPictures(), "", " " )

   Unused( lFull )
   __TuiOut( ::top, ::left, cBox + ::label, ::right - ::left + 1, ::Color( IIF( ::enabled, "label", "off" ) ) )

   RETURN Self

// Space changes the value
METHOD OnKey( nKey ) CLASS __Check

   IF nKey != K_SPACE
      RETURN KEY_IGNORED
   ENDIF

   ::Press()

   RETURN KEY_HANDLED

// Change the value to the other one
METHOD Press() CLASS __Check

   Eval( ::bind, ! Eval( ::bind ) )

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Radio: a radio button. The buttons of one variable make a group; each puts its choice into
   the variable. Space or its key chooses the button.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Radio FROM __Control

   DATA choice

   METHOD New( oWindow, nRow, nCol, cLabel, nKey, bVar, xChoice )
   METHOD Cursor()
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Press()

ENDCLASS

// A radio button that puts xChoice into the variable of bVar
METHOD New( oWindow, nRow, nCol, cLabel, nKey, bVar, xChoice ) CLASS __Radio

   Super:New( oWindow, nRow, nCol, cLabel, nKey )
   ::width    := Len( ::label ) + 4
   ::canFocus := .T.
   ::bind     := bVar
   ::choice   := xChoice

   RETURN Self

// The cursor inside the button
METHOD Cursor() CLASS __Radio

   SetPos( ::top, ::left + IIF( __TuiPictures(), 0, 1 ) )
   SetCursor( SC_NORMAL )

   RETURN Self

// Draw the button and its label
METHOD Display( lFull ) CLASS __Radio

   // the picture of the button has its own margin on the right
   LOCAL cBox := __TuiGadget( IIF( Eval( ::bind ) == ::choice, "radioOn", "radioOff" ) ) + IIF( __TuiPictures(), "", " " )

   Unused( lFull )
   __TuiOut( ::top, ::left, cBox + ::label, ::right - ::left + 1, ::Color( IIF( ::enabled, "label", "off" ) ) )

   RETURN Self

// Space chooses the button, Left and Right go to the control before and after
METHOD OnKey( nKey ) CLASS __Radio

   DO CASE
   CASE nKey == K_SPACE
      ::Press()
      RETURN KEY_HANDLED
   CASE nKey == K_LEFT
      RETURN KEY_PREV
   CASE nKey == K_RIGHT
      RETURN KEY_NEXT
   ENDCASE

   RETURN KEY_IGNORED

// Put the choice of the button into the variable
METHOD Press() CLASS __Radio

   Eval( ::bind, ::choice )

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Spin: a whole number from low to high. Up and +, Down and - change it.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Spin FROM __Control

   DATA low     AS INT  INIT 0
   DATA high    AS INT  INIT 0
   DATA digits  AS INT  INIT 1

   METHOD New( oWindow, nRow, nCol, bVar, nLow, nHigh )
   METHOD Cursor()
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Place( nTop, nLeft, nBottom, nRight )
   METHOD Step( nStep )
   METHOD Wheel( nStep )

ENDCLASS

// A number in the variable of bVar, with as many digits as the longer of its limits
METHOD New( oWindow, nRow, nCol, bVar, nLow, nHigh ) CLASS __Spin

   Super:New( oWindow, nRow, nCol )
   ::bind     := bVar
   ::low      := nLow
   ::high     := nHigh
   ::digits   := Max( Len( LTrim( Str( nLow ) ) ), Len( LTrim( Str( nHigh ) ) ) )
   ::canFocus := .T.

   RETURN Self

// As wide as its digits and its two arrows: a picture of an arrow takes two cells, a character one
METHOD Place( nTop, nLeft, nBottom, nRight ) CLASS __Spin

   ::width := ::digits + 2 * Len( __TuiGadget( "spinDown" ) )

   RETURN Super:Place( nTop, nLeft, nBottom, nRight )

// The cursor on the last digit
METHOD Cursor() CLASS __Spin

   SetPos( ::top, ::left + ::digits - 1 )
   SetCursor( SC_NORMAL )

   RETURN Self

// Draw the number and its two arrows
METHOD Display( lFull ) CLASS __Spin

   Unused( lFull )
   __TuiOut( ::top, ::left, Str( Eval( ::bind ), ::digits ), ::digits, ::Color( IIF( ::enabled, "spin", "buttonOff" ) ) )
   __TuiOut( ::top, ::left + ::digits, __TuiGadget( "spinDown" ) + __TuiGadget( "spinUp" ), NIL, ::Color( "button" ) )

   RETURN Self

// Up and + make the number larger, Down and - smaller
METHOD OnKey( nKey ) CLASS __Spin

   DO CASE
   CASE nKey == K_UP .OR. nKey == Asc( "+" )
      ::Step( 1 )
   CASE nKey == K_DOWN .OR. nKey == Asc( "-" )
      ::Step( -1 )
   OTHERWISE
      RETURN KEY_IGNORED
   ENDCASE

   RETURN KEY_HANDLED

// Change the number by nStep, inside low and high
METHOD Step( nStep ) CLASS __Spin

   LOCAL nValue := Max( ::low, Min( ::high, Eval( ::bind ) + nStep ) )

   IF nValue != Eval( ::bind )
      Eval( ::bind, nValue )
   ENDIF

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   __Field: a field of text, a Get of xDev on the variable. The value goes to the variable when
   the field loses the focus and before an action is called.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Field FROM __Control

   // The Get of the field
   DATA get

   METHOD New( oWindow, nRow, nCol, bVar, cPicture )
   METHOD Cancel()
   METHOD Commit()
   METHOD Cursor()
   METHOD Click( nRow, nCol, lTwice )
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Place( nTop, nLeft, nBottom, nRight )
   METHOD Reload()
   METHOD SetFocus( lOn )

ENDCLASS

// A field of the variable of bVar, as wide as its value shown with cPicture
METHOD New( oWindow, nRow, nCol, bVar, cPicture ) CLASS __Field

   Super:New( oWindow, nRow, nCol )
   ::bind     := bVar
   ::get      := GetNew( 0, 0, bVar, "", cPicture, ::Color( "field" ) )
   ::width    := __TuiValueWidth( Eval( bVar ), cPicture )
   ::canFocus := .T.

   RETURN Self

// The value from before the editing back in the variable, as Esc in READ
METHOD Cancel() CLASS __Field

   IF ::get:hasFocus
      ::get:Undo()
   ENDIF

   RETURN Self

// The edited text goes to the variable
METHOD Commit() CLASS __Field

   IF ::get:hasFocus .AND. ::get:changed
      ::get:Assign()
   ENDIF

   RETURN Self

// The Get puts the cursor when it draws itself
METHOD Cursor() CLASS __Field

   IF ::get:hasFocus
      ::get:Display()
      SetCursor( IIF( ReadInsert(), SC_INSERT, SC_NORMAL ) )
   ELSE
      SetCursor( SC_NONE )
   ENDIF

   RETURN Self

// Draw the Get
METHOD Display( lFull ) CLASS __Field

   Unused( lFull )
   ::get:Display()

   RETURN Self

// The keys of a Get go through GetApplyKey(); the way the Get was left tells where the focus goes.
// Esc is left to the window
METHOD OnKey( nKey ) CLASS __Field

   LOCAL nExit

   IF ! ::get:hasFocus .OR. nKey == K_ESC
      RETURN KEY_IGNORED
   ENDIF

   IF GtKeyChar( nKey ) == "" .AND. ! IsFieldKey( nKey )
      RETURN KEY_IGNORED
   ENDIF

   GetApplyKey( ::get, nKey )
   nExit := ::get:exitState
   ::get:exitState := GE_NOEXIT

   DO CASE
   CASE nExit == GE_UP
      RETURN KEY_PREV
   CASE nExit == GE_DOWN .OR. nExit == GE_ENTER
      RETURN KEY_NEXT
   ENDCASE

   RETURN KEY_HANDLED

// Give the Get its place on the screen
METHOD Place( nTop, nLeft, nBottom, nRight ) CLASS __Field

   Super:Place( nTop, nLeft, nBottom, nRight )
   ::get:row := ::top
   ::get:col := ::left

   RETURN Self

// Show the value of the variable, which an action may have changed
METHOD Reload() CLASS __Field

   IF ::get:hasFocus
      ::get:UpdateBuffer()
   ENDIF

   RETURN Self

// The focus comes: the Get begins to edit; it goes: a changed text goes to the variable
METHOD SetFocus( lOn ) CLASS __Field

   ::hasFocus := lOn
   IF lOn
      ::get:exitState := GE_NOEXIT
      ::get:SetFocus()
   ELSEIF ::get:hasFocus
      ::Commit()
      ::get:KillFocus()
   ENDIF

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   A click of the mouse on a control, at nRow, nCol of the screen; lTwice: the second click of a
   double click. The window gives the control the focus first
   --------------------------------------------------------------------------------------------- */

// A control without a click of its own
METHOD Click( nRow, nCol, lTwice ) CLASS __Control

   Unused( nRow, nCol, lTwice )

   RETURN Self

// The first click of a double click calls the action, the second one does nothing
METHOD Click( nRow, nCol, lTwice ) CLASS __Button

   Unused( nRow, nCol )
   IF ! lTwice
      ::Press()
   ENDIF

   RETURN Self

// A click changes the value
METHOD Click( nRow, nCol, lTwice ) CLASS __Check

   Unused( nRow, nCol, lTwice )
   ::Press()

   RETURN Self

// A click chooses the button
METHOD Click( nRow, nCol, lTwice ) CLASS __Radio

   Unused( nRow, nCol, lTwice )
   ::Press()

   RETURN Self

// A click on an arrow changes the number
METHOD Click( nRow, nCol, lTwice ) CLASS __Spin

   LOCAL nArrow := Len( __TuiGadget( "spinDown" ) )

   Unused( nRow, lTwice )
   DO CASE
   CASE nCol < ::left + ::digits
      // the number
   CASE nCol < ::left + ::digits + nArrow
      ::Step( -1 )
   OTHERWISE
      ::Step( 1 )
   ENDCASE

   RETURN Self

// A click puts the cursor of the Get at the mouse
METHOD Click( nRow, nCol, lTwice ) CLASS __Field

   Unused( nRow, nCol, lTwice )
   IF ::get:hasFocus
      GetApplyKey( ::get, K_LBUTTONDOWN )
      ::get:exitState := GE_NOEXIT
   ENDIF

   RETURN Self

// The wheel of the mouse, nStep -1 up or 1 down; nothing for a control that does not scroll
METHOD Wheel( nStep ) CLASS __Control

   Unused( nStep )

   RETURN Self

// The wheel up makes the number larger, down smaller
METHOD Wheel( nStep ) CLASS __Spin

   RETURN ::Step( -nStep )

/* ---------------------------------------------------------------------------------------------
   Functions of this file
   --------------------------------------------------------------------------------------------- */

// .T.: the key edits a Get or leaves it to the next or the previous control
STATIC FUNCTION IsFieldKey( nKey )

   LOCAL aKeys := { K_UP, K_SH_TAB, K_DOWN, K_TAB, K_ENTER, K_CTRL_U, K_HOME, K_END, K_RIGHT, K_LEFT, ;
                    K_CTRL_RIGHT, K_CTRL_LEFT, K_BS, K_DEL, K_CTRL_T, K_CTRL_Y, K_CTRL_BS, K_INS }

   RETURN AScan( aKeys, nKey ) > 0
