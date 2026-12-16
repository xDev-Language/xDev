/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: get.prg
 *
 */

#include "inkey.ch"
#include "set.ch"
#include "button.ch"
#include "getexit.ch"

// Template characters that take a character of the value; the other characters are shown as they are
#define SLOTS           "9#ANXLY!$*"

/* ---------------------------------------------------------------------------------------------
   Get
   --------------------------------------------------------------------------------------------- */

CREATE CLASS Get

   // Screen position of the first character
   DATA row        AS INT       INIT 0
   DATA col        AS INT       INIT 0

   // Block that reads the variable without an argument and assigns it with one
   DATA block      AS CODEBLOCK
   DATA name       AS STRING    INIT ""
   DATA picture    AS STRING    INIT ""

   // Display attributes string: the color without and the color with the input focus
   DATA colorSpec  AS STRING    INIT ""

   // Blocks of WHEN, VALID and of a special READ behavior; each gets the Get object
   DATA preBlock   AS CODEBLOCK
   DATA postBlock  AS CODEBLOCK
   DATA reader     AS CODEBLOCK

   DATA cargo
   DATA message    AS STRING    INIT ""
   DATA subscript
   DATA exitState  AS INT       INIT GE_NOEXIT

   DATA hasFocus   AS LOGIC     INIT .F.  READONLY
   DATA changed    AS LOGIC     INIT .F.  READONLY
   DATA clear      AS LOGIC     INIT .F.
   DATA minus      AS LOGIC     INIT .F.
   DATA badDate    AS LOGIC     INIT .F.  READONLY
   DATA rejected   AS LOGIC     INIT .F.  READONLY
   DATA typeOut    AS LOGIC     INIT .F.  READONLY

   // Editing state, NIL without the input focus. pos and decPos count characters
   ACCESS buffer
   ASSIGN buffer( cText )
   ACCESS decPos
   ACCESS original
   ACCESS pos
   ACCESS type

   METHOD Assign()
   METHOD ColorDisp( cColorSpec )
   METHOD Display()
   METHOD HitTest( nRow, nCol )
   METHOD KillFocus()
   METHOD Reset()
   METHOD SetFocus()
   METHOD Undo()
   METHOD UnTransform()
   METHOD UpdateBuffer()
   METHOD VarGet()
   METHOD VarPut( xValue )

   METHOD End()
   METHOD Home()
   METHOD Left()
   METHOD Right()
   METHOD ToDecPos()
   METHOD WordLeft()
   METHOD WordRight()

   METHOD BackSpace()
   METHOD Delete()
   METHOD DelEnd()
   METHOD DelLeft()
   METHOD DelRight()
   METHOD DelWordLeft()
   METHOD DelWordRight()

   METHOD Insert( cChar )
   METHOD OverStrike( cChar )

HIDDEN:

   DATA cBuffer    AS STRING    INIT ""
   DATA xOriginal
   DATA cType      AS STRING    INIT ""
   DATA nPos       AS INT       INIT 0
   DATA nDecPos    AS INT       INIT 0

   // Characters of the buffer hidden on the left of the @S<n> window
   DATA nOffset    AS INT       INIT 0

   // Picture functions after @ and the template, one template character for each buffer character
   DATA functions  AS STRING    INIT ""
   DATA mask       AS STRING    INIT ""

   METHOD Edit( cChar, lInsert )
   METHOD Editable( nPos )
   METHOD FirstPos()
   METHOD LastPos()
   METHOD Format( xValue )
   METHOD Prepare()
   METHOD ScrollWidth()

ENDCLASS

/* ---------------------------------------------------------------------------------------------
   Editing state
   --------------------------------------------------------------------------------------------- */

ACCESS buffer CLASS Get

   RETURN IIF( ::hasFocus, ::cBuffer, NIL )

// Ignored without the input focus
ASSIGN buffer( cText ) CLASS Get

   IF ::hasFocus
      ::cBuffer := cText
   ENDIF

   RETURN cText

ACCESS decPos CLASS Get

   RETURN IIF( ::hasFocus .AND. ::cType == "N", ::nDecPos, NIL )

ACCESS original CLASS Get

   RETURN IIF( ::hasFocus, ::xOriginal, NIL )

ACCESS pos CLASS Get

   RETURN IIF( ::hasFocus, ::nPos, NIL )

ACCESS type CLASS Get

   RETURN IIF( ::hasFocus, ::cType, IIF( ::block == NIL, "U", ValType( ::VarGet() ) ) )

/* ---------------------------------------------------------------------------------------------
   State change
   --------------------------------------------------------------------------------------------- */

// Put the value of the buffer into the variable
METHOD Assign() CLASS Get

   IF ::hasFocus
      ::VarPut( ::UnTransform() )
   ENDIF

   RETURN Self

// Set the colors and show the Get again
METHOD ColorDisp( cColorSpec ) CLASS Get

   IF cColorSpec != NIL
      ::colorSpec := cColorSpec
   ENDIF

   RETURN ::Display()

// The buffer while editing, otherwise the formatted value; the cursor stands at pos;
// with @S<n> only n characters are shown and the window follows the cursor
METHOD Display() CLASS Get

   LOCAL cColor := ColorIndex( ::colorSpec, IIF( ::hasFocus, 1, 0 ) )
   LOCAL cText  := IIF( ::hasFocus, ::cBuffer, ::Format( ::VarGet() ) )
   LOCAL nWidth := ::ScrollWidth()

   IF ! ::hasFocus .OR. nWidth == 0
      ::nOffset := 0
   ELSEIF ::nPos - 1 < ::nOffset
      ::nOffset := ::nPos - 1
   ELSEIF ::nPos > ::nOffset + nWidth
      ::nOffset := ::nPos - nWidth
   ENDIF

   IF nWidth > 0
      cText := PadR( SubStr( cText, ::nOffset + 1, nWidth ), nWidth )
   ENDIF

   // A colorSpec with one color shows the Get in it with the input focus too
   IF cColor == ""
      cColor := ColorIndex( ::colorSpec, 0 )
   ENDIF

   DispOutAt( ::row, ::col, cText, cColor )
   IF ::hasFocus
      SetPos( ::row, ::col + TextWidth( SubStr( ::cBuffer, ::nOffset + 1, ::nPos - 1 - ::nOffset ) ) )
   ENDIF

   RETURN Self

// HTCLIENT when the screen position is on the Get, otherwise HTNOWHERE
METHOD HitTest( nRow, nCol ) CLASS Get

   LOCAL nWidth := TextWidth( IIF( ::hasFocus, ::cBuffer, ::Format( ::VarGet() ) ) )

   IF ::ScrollWidth() > 0
      nWidth := Min( nWidth - ::nOffset, ::ScrollWidth() )
   ENDIF

   IF nRow == ::row .AND. nCol >= ::col .AND. nCol < ::col + nWidth
      RETURN HTCLIENT
   ENDIF

   RETURN HTNOWHERE

// The Get leaves editing and shows the value of the variable
METHOD KillFocus() CLASS Get

   ::hasFocus := .F.
   ::cBuffer   := ""
   ::nPos      := 0
   ::Display()

   RETURN Self

// The buffer again from the variable
METHOD Reset() CLASS Get

   ::Prepare()
   ::Display()

   RETURN Self

// The Get starts editing: the buffer from the variable, the cursor on the first place
METHOD SetFocus() CLASS Get

   ::hasFocus  := .T.
   ::xOriginal  := ::VarGet()
   ::cType      := ValType( ::xOriginal )
   ::exitState := GE_NOEXIT
   ::changed   := .F.
   ::Prepare()
   ::Display()

   RETURN Self

// The value from before the editing back in the variable and in the buffer
METHOD Undo() CLASS Get

   IF ::hasFocus
      ::VarPut( ::xOriginal )
      ::Prepare()
      ::changed := .F.
      ::Display()
   ENDIF

   RETURN Self

// The value of the buffer in the type of the variable, the inverse of Transform()
METHOD UnTransform() CLASS Get

   LOCAL cText := ""
   LOCAL cChar
   LOCAL nPos

   SWITCH ::cType
   CASE "C"
      IF "R" $ ::functions
         FOR nPos := 1 TO Len( ::cBuffer )
            IF ::Editable( nPos )
               cText += SubStr( ::cBuffer, nPos, 1 )
            ENDIF
         NEXT
         RETURN cText
      ENDIF
      RETURN ::cBuffer
   CASE "N"
      FOR nPos := 1 TO Len( ::cBuffer )
         cChar := SubStr( ::cBuffer, nPos, 1 )
         IF IsDigit( cChar ) .OR. cChar == "."
            cText += cChar
         ENDIF
      NEXT
      RETURN IIF( ::minus .OR. "-" $ ::cBuffer .OR. "(" $ ::cBuffer, -Val( cText ), Val( cText ) )
   CASE "D"
      RETURN CToD( ::cBuffer )
   CASE "L"
      RETURN Upper( Left( AllTrim( ::cBuffer ), 1 ) ) $ "TY"
   ENDSWITCH

   RETURN ::cBuffer

// The buffer again from the variable, after the variable changed outside the Get
METHOD UpdateBuffer() CLASS Get

   IF ::hasFocus
      ::Prepare()
   ENDIF

   RETURN ::Display()

// The value of the variable
METHOD VarGet() CLASS Get

   RETURN Eval( ::block )

// Set the variable
METHOD VarPut( xValue ) CLASS Get

   Eval( ::block, xValue )

   RETURN xValue

/* ---------------------------------------------------------------------------------------------
   Cursor movement; the cursor stops only at characters that can be edited
   --------------------------------------------------------------------------------------------- */

// The cursor after the last character that is not a space
METHOD End() CLASS Get

   LOCAL nPos := ::LastPos()

   // After the last character that is not a space, if there is room
   DO WHILE nPos > ::FirstPos() .AND. SubStr( ::cBuffer, nPos, 1 ) == " "
      IF ::Editable( nPos - 1 ) .AND. !( SubStr( ::cBuffer, nPos - 1, 1 ) == " " )
         EXIT
      ENDIF

      nPos--
   ENDDO

   ::nPos   := nPos
   ::clear := .F.

   RETURN ::Display()

// The cursor on the first editable character
METHOD Home() CLASS Get

   ::nPos   := ::FirstPos()
   ::clear := .F.

   RETURN ::Display()

// The cursor one editable character to the left; typeOut at the start
METHOD Left() CLASS Get

   LOCAL nPos := ::nPos - 1

   DO WHILE nPos >= 1 .AND. ! ::Editable( nPos )
      nPos--
   ENDDO

   ::typeOut := nPos < 1
   IF ! ::typeOut
      ::nPos := nPos
   ENDIF

   ::clear := .F.

   RETURN ::Display()

// The cursor one editable character to the right; typeOut at the end
METHOD Right() CLASS Get

   LOCAL nPos := ::nPos + 1

   DO WHILE nPos <= Len( ::cBuffer ) .AND. ! ::Editable( nPos )
      nPos++
   ENDDO

   ::typeOut := nPos > Len( ::cBuffer )
   IF ! ::typeOut
      ::nPos := nPos
   ENDIF

   ::clear := .F.

   RETURN ::Display()

// The cursor after the decimal point of a number
METHOD ToDecPos() CLASS Get

   IF ::nDecPos > 0
      ::nPos   := ::nDecPos + 1
      ::clear := .F.
   ENDIF

   RETURN ::Display()

// The cursor to the start of the previous word
METHOD WordLeft() CLASS Get

   LOCAL nPos := ::nPos - 1

   DO WHILE nPos > 1 .AND. SubStr( ::cBuffer, nPos, 1 ) == " "
      nPos--
   ENDDO

   DO WHILE nPos > 1 .AND. ! SubStr( ::cBuffer, nPos - 1, 1 ) == " "
      nPos--
   ENDDO

   ::nPos   := Max( nPos, ::FirstPos() )
   ::clear := .F.

   RETURN ::Display()

// The cursor to the start of the next word
METHOD WordRight() CLASS Get

   LOCAL nLen := Len( ::cBuffer )
   LOCAL nPos := ::nPos

   DO WHILE nPos < nLen .AND. ! SubStr( ::cBuffer, nPos, 1 ) == " "
      nPos++
   ENDDO

   DO WHILE nPos < nLen .AND. SubStr( ::cBuffer, nPos, 1 ) == " "
      nPos++
   ENDDO

   ::nPos   := Min( nPos, ::LastPos() )
   ::clear := .F.

   RETURN ::Display()

/* ---------------------------------------------------------------------------------------------
   Editing; a deleted character pulls the rest of its group of editable characters to the left
   --------------------------------------------------------------------------------------------- */

// Delete the character left of the cursor
METHOD BackSpace() CLASS Get

   LOCAL nPos := ::nPos

   ::Left()
   IF ::nPos < nPos
      ::Delete()
   ENDIF

   RETURN Self

// Delete the character under the cursor
METHOD Delete() CLASS Get

   LOCAL nEnd := ::nPos

   IF ::Editable( ::nPos )
      DO WHILE nEnd < Len( ::cBuffer ) .AND. ::Editable( nEnd + 1 )
         nEnd++
      ENDDO

      ::cBuffer  := Stuff( ::cBuffer, ::nPos, nEnd - ::nPos + 1, SubStr( ::cBuffer, ::nPos + 1, nEnd - ::nPos ) + " " )
      ::changed := .T.
   ENDIF

   RETURN ::Display()

// Delete from the cursor to the end
METHOD DelEnd() CLASS Get

   LOCAL nPos

   FOR nPos := ::nPos TO Len( ::cBuffer )
      IF ::Editable( nPos )
         ::cBuffer := Stuff( ::cBuffer, nPos, 1, " " )
      ENDIF
   NEXT

   ::changed := .T.

   RETURN ::Display()

// Delete the character left of the cursor, as BackSpace()
METHOD DelLeft() CLASS Get

   RETURN ::BackSpace()

// Delete the next editable character right of the cursor
METHOD DelRight() CLASS Get

   LOCAL nPos := ::nPos

   ::Right()
   IF ::nPos > nPos
      ::Delete()
   ENDIF

   RETURN Self

// Delete the word left of the cursor
METHOD DelWordLeft() CLASS Get

   LOCAL nPos := ::nPos

   ::WordLeft()
   DO WHILE ::nPos < nPos
      ::Delete()
      nPos--
   ENDDO

   RETURN Self

// Delete the word under the cursor and the spaces after it
METHOD DelWordRight() CLASS Get

   DO WHILE ::Editable( ::nPos ) .AND. ! SubStr( ::cBuffer, ::nPos, 1 ) == " "
      ::Delete()
   ENDDO

   DO WHILE ::Editable( ::nPos ) .AND. SubStr( ::cBuffer, ::nPos, 1 ) == " "
      IF Empty( SubStr( ::cBuffer, ::nPos ) )
         EXIT
      ENDIF

      ::Delete()
   ENDDO

   RETURN Self

/* ---------------------------------------------------------------------------------------------
   Text entry; cChar is one UTF-8 character
   --------------------------------------------------------------------------------------------- */

// Insert cChar at the cursor
METHOD Insert( cChar ) CLASS Get

   RETURN ::Edit( cChar, .T. )

// Write cChar over the character under the cursor
METHOD OverStrike( cChar ) CLASS Get

   RETURN ::Edit( cChar, .F. )

// Puts cChar at pos when the template allows it, and moves the cursor to the next editable character
METHOD Edit( cChar, lInsert ) CLASS Get

   LOCAL cSlot
   LOCAL nEnd
   LOCAL nPos

   ::rejected := .F.
   IF ! ::hasFocus .OR. ! ::Editable( ::nPos )
      ::rejected := .T.
      RETURN Self
   ENDIF

   IF ::cType == "N" .AND. cChar == "-"
      ::minus := .T.
   ENDIF

   cSlot := Upper( SubStr( ::mask, ::nPos, 1 ) )
   cChar := Accepted( cChar, cSlot, ::cType, "!" $ ::functions )
   IF cChar == NIL
      ::rejected := .T.
      RETURN Self
   ENDIF

   // @K, and the first key of a number: a new value instead of the old one
   IF ::clear
      FOR nPos := 1 TO Len( ::cBuffer )
         IF ::Editable( nPos )
            ::cBuffer := Stuff( ::cBuffer, nPos, 1, " " )
         ENDIF
      NEXT

      ::nPos   := ::FirstPos()
      ::clear := .F.

      // The old value is gone, its sign too
      ::minus := ::cType == "N" .AND. cChar == "-"
   ENDIF

   IF lInsert
      nEnd := ::nPos
      DO WHILE nEnd < Len( ::cBuffer ) .AND. ::Editable( nEnd + 1 )
         nEnd++
      ENDDO

      ::cBuffer := Stuff( ::cBuffer, ::nPos, nEnd - ::nPos + 1, cChar + SubStr( ::cBuffer, ::nPos, nEnd - ::nPos ) )
   ELSE
      ::cBuffer := Stuff( ::cBuffer, ::nPos, 1, cChar )
   ENDIF

   ::changed := .T.
   IF ::cType == "D"
      ::badDate := Empty( CToD( ::cBuffer ) ) .AND. ! Empty( StrTran( ::cBuffer, "/" ) )
   ENDIF

   RETURN ::Right()

/* ---------------------------------------------------------------------------------------------
   Helpers
   --------------------------------------------------------------------------------------------- */

// .T. when the template takes a character at nPos
METHOD Editable( nPos ) CLASS Get

   RETURN nPos >= 1 .AND. nPos <= Len( ::mask ) .AND. Upper( SubStr( ::mask, nPos, 1 ) ) $ SLOTS

// The first editable position
METHOD FirstPos() CLASS Get

   LOCAL nPos := 1

   DO WHILE nPos < Len( ::cBuffer ) .AND. ! ::Editable( nPos )
      nPos++
   ENDDO

   RETURN nPos

// The last editable position
METHOD LastPos() CLASS Get

   LOCAL nPos := Len( ::cBuffer )

   DO WHILE nPos > 1 .AND. ! ::Editable( nPos )
      nPos--
   ENDDO

   RETURN nPos

// The value as it is shown: through Transform() with a picture, otherwise in the usual form
METHOD Format( xValue ) CLASS Get

   IF ! Empty( ::picture )
      RETURN Transform( xValue, ::picture )
   ENDIF

   SWITCH ValType( xValue )
   CASE "N"
      RETURN Str( xValue )
   CASE "D"
      RETURN DToC( xValue )
   CASE "L"
      RETURN IIF( xValue, "T", "F" )
   CASE "C"
      RETURN xValue
   ENDSWITCH

   RETURN ""

// Buffer, template and positions from the current value of the variable
METHOD Prepare() CLASS Get

   LOCAL cPicture := ::picture
   LOCAL cChar
   LOCAL nPos

   ::functions := ""
   IF Left( cPicture, 1 ) == "@"
      nPos := At( " ", cPicture )
      ::functions := Upper( SubStr( cPicture, 2, IIF( nPos > 0, nPos - 2, Len( cPicture ) ) ) )
      cPicture := IIF( nPos > 0, SubStr( cPicture, nPos + 1 ), "" )
   ENDIF

   ::cBuffer := ::Format( ::VarGet() )

   // Without a template every character of the buffer can be edited, a number keeps its point
   IF Empty( cPicture )
      cPicture := ""
      FOR nPos := 1 TO Len( ::cBuffer )
         cChar := SubStr( ::cBuffer, nPos, 1 )
         DO CASE
         CASE ::cType == "N"
            cPicture += IIF( cChar == ".", ".", "9" )
         CASE ::cType == "D"
            // From SET DATE FORMAT, also for an empty date: y, m and d take a digit
            cPicture += IIF( Upper( SubStr( Set( _SET_DATEFORMAT ), nPos, 1 ) ) $ "YMD", "9", cChar )
         CASE ::cType == "L"
            cPicture += "L"
         OTHERWISE
            cPicture += "X"
         ENDCASE
      NEXT
   ENDIF

   ::mask := Left( cPicture + Replicate( "X", Max( Len( ::cBuffer ) - Len( cPicture ), 0 ) ), Len( ::cBuffer ) )

   ::nDecPos  := IIF( ::cType == "N", At( ".", ::mask ), 0 )
   ::minus   := ::cType == "N" .AND. ValType( ::VarGet() ) == "N" .AND. ::VarGet() < 0
   ::clear   := "K" $ ::functions .OR. ::cType == "N"
   ::badDate := .F.
   ::typeOut := .F.
   ::nPos     := ::FirstPos()
   ::nOffset  := 0

   RETURN Self

// Columns of the @S<n> window, 0 without @S
METHOD ScrollWidth() CLASS Get

   LOCAL cFunctions
   LOCAL nPos

   IF ! Left( ::picture, 1 ) == "@"
      RETURN 0
   ENDIF

   nPos       := At( " ", ::picture )
   cFunctions := Upper( SubStr( ::picture, 2, IIF( nPos > 0, nPos - 2, Len( ::picture ) ) ) )
   nPos       := At( "S", cFunctions )

   RETURN IIF( nPos > 0, Val( SubStr( cFunctions, nPos + 1 ) ), 0 )

/* ---------------------------------------------------------------------------------------------
   Functions of this file
   --------------------------------------------------------------------------------------------- */

// Create a Get for the variable of bBlock. Without cColorSpec it has the unselected and the enhanced
// color of SetColor()
// GetNew( [nRow], [nCol], [bBlock], [cVarName], [cPicture], [cColorSpec] ) --> oGet
FUNCTION GetNew( nRow, nCol, bBlock, cVarName, cPicture, cColorSpec )

   LOCAL oGet := Get()

   oGet:row   := IIF( nRow == NIL, Row(), nRow )
   oGet:col   := IIF( nCol == NIL, Col(), nCol )
   oGet:block := bBlock
   oGet:name  := IIF( cVarName == NIL, "", cVarName )
   IF cPicture != NIL
      oGet:picture := cPicture
   ENDIF

   oGet:colorSpec := IIF( cColorSpec == NIL, DefaultColor(), cColorSpec )

   RETURN oGet

STATIC FUNCTION DefaultColor()

   LOCAL cUnselected := ColorIndex( SetColor(), 4 )

   IF cUnselected == ""
      cUnselected := ColorIndex( SetColor(), 0 )
   ENDIF

   RETURN cUnselected + "," + ColorIndex( SetColor(), 1 )

STATIC FUNCTION Accepted( cChar, cSlot, cType, lUpper )

   LOCAL lLetter := IsAlpha( cChar )

   IF cType == "N" .AND. cSlot $ "9#$*"
      RETURN IIF( IsDigit( cChar ) .OR. cChar $ "+-", cChar, NIL )
   ENDIF

   SWITCH cSlot
   CASE "9"
      RETURN IIF( IsDigit( cChar ), cChar, NIL )
   CASE "#"
      RETURN IIF( IsDigit( cChar ) .OR. cChar $ " +-", cChar, NIL )
   CASE "A"
      IF ! lLetter
         RETURN NIL
      ENDIF

      RETURN IIF( lUpper, Upper( cChar ), cChar )
   CASE "N"
      IF ! lLetter .AND. ! IsDigit( cChar )
         RETURN NIL
      ENDIF

      RETURN IIF( lUpper, Upper( cChar ), cChar )
   CASE "L"
      IF !( Upper( cChar ) $ "TFYN" )
         RETURN NIL
      ENDIF

      RETURN IIF( Upper( cChar ) $ "TY", "T", "F" )
   CASE "Y"
      IF !( Upper( cChar ) $ "YNTF" )
         RETURN NIL
      ENDIF

      RETURN IIF( Upper( cChar ) $ "YT", "Y", "N" )
   CASE "!"
      RETURN Upper( cChar )
   ENDSWITCH

   RETURN IIF( lUpper, Upper( cChar ), cChar )

// Screen columns of a text; the only place that measures text
STATIC FUNCTION TextWidth( cText )

   RETURN Len( cText )
