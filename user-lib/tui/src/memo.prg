/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: memo.prg
 *
 */

#include "inkey.ch"
#include "setcurs.ch"
#include "tui.ch"
#include "internal.ch"

/* The lines end with CR LF, or with LF alone when the text of the variable has such lines only */
#define LINE_END   Chr( 13 ) + Chr( 10 )
#define LINE_FEED  Chr( 10 )

/* ---------------------------------------------------------------------------------------------
   __Memo: a text of many lines in a variable. A paragraph longer than the control is shown in
   several lines, broken after a space. Enter begins a new paragraph, Tab leaves the control; Up
   in the first line and Down in the last one leave it too. Shift+Ins puts the text of the
   clipboard in. The text goes to the variable when
   the control loses the focus and before an action is called.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __Memo FROM __Control

   // The text of the variable that is shown
   DATA value      AS STRING  INIT ""
   DATA lineEnd    AS STRING  INIT ""
   DATA paragraphs AS ARRAY
   DATA lines      AS ARRAY
   // The width the lines were made for
   DATA wrapped    AS INT     INIT 0
   // The cursor: the paragraph and the character in it the next one is put before
   DATA paragraph  AS INT     INIT 1
   DATA char       AS INT     INIT 1
   // The first line shown
   DATA first      AS INT     INIT 1
   DATA changed    AS LOGIC   INIT .F.

   METHOD New( oWindow, nRow, nCol, nHeight, nWidth, bVar )
   METHOD Cancel()
   METHOD Click( nRow, nCol, lTwice )
   METHOD Commit()
   METHOD Cursor()
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Place( nTop, nLeft, nBottom, nRight )
   METHOD Reload()
   METHOD SetFocus( lOn )
   METHOD Wheel( nStep )

   METHOD Edit( nKey )
   METHOD Line()
   METHOD LastOf( nLine )
   METHOD Load()
   METHOD MoveLine( nStep )
   METHOD Paste( cText )
   METHOD Show()
   METHOD Wrap()

ENDCLASS

// A text in the variable of bVar; nHeight and nWidth of 0 or less go to the edge of the client area
METHOD New( oWindow, nRow, nCol, nHeight, nWidth, bVar ) CLASS __Memo

   Super:New( oWindow, nRow, nCol )
   ::height   := IIF( nHeight == NIL, 0, nHeight )
   ::width    := IIF( nWidth == NIL, 0, nWidth )
   ::bind     := bVar
   ::canFocus := .T.
   ::Load()

   RETURN Self

// Take the text of the variable; the cursor goes to its beginning
METHOD Load() CLASS __Memo

   LOCAL cText := Eval( ::bind )
   LOCAL nEnd

   IF ValType( cText ) != "C"
      cText := ""
   ENDIF

   ::value      := cText
   ::lineEnd    := IIF( LINE_FEED $ cText .AND. ! ( LINE_END $ cText ), LINE_FEED, LINE_END )
   ::paragraphs := {}
   cText        := StrTran( StrTran( cText, LINE_END, LINE_FEED ), Chr( 13 ), LINE_FEED )

   DO WHILE ( nEnd := At( LINE_FEED, cText ) ) > 0
      AAdd( ::paragraphs, Left( cText, nEnd - 1 ) )
      cText := SubStr( cText, nEnd + 1 )
   ENDDO

   AAdd( ::paragraphs, cText )
   ::paragraph := 1
   ::char      := 1
   ::first     := 1
   ::changed   := .F.
   ::Wrap()

   RETURN Self

// Make the lines of the screen from the paragraphs. A line is one cell shorter than the control,
// so the cursor after its last character stays inside
METHOD Wrap() CLASS __Memo

   LOCAL nLimit := Max( ::right - ::left, 1 )
   LOCAL aLines := {}
   LOCAL cText
   LOCAL nStart
   LOCAL nLength
   LOCAL nCut
   LOCAL i

   FOR i := 1 TO Len( ::paragraphs )
      cText   := ::paragraphs[ i ]
      nLength := Len( cText )
      nStart  := 1
      DO WHILE nLength - nStart + 1 > nLimit
         nCut := RAt( " ", SubStr( cText, nStart, nLimit ) )
         IF nCut == 0
            nCut := nLimit
         ENDIF

         AAdd( aLines, { i, nStart, nCut } )
         nStart += nCut
      ENDDO

      AAdd( aLines, { i, nStart, nLength - nStart + 1 } )
   NEXT

   ::lines   := aLines
   ::wrapped := ::right - ::left

   RETURN Self

// The line of the screen with the cursor
METHOD Line() CLASS __Memo

   LOCAL nLine := 1
   LOCAL i

   FOR i := 1 TO Len( ::lines )
      IF ::lines[ i ][ LINE_PARAGRAPH ] == ::paragraph .AND. ::lines[ i ][ LINE_START ] <= ::char
         nLine := i
      ELSEIF ::lines[ i ][ LINE_PARAGRAPH ] > ::paragraph
         EXIT
      ENDIF
   NEXT

   RETURN nLine

// The last place of the cursor in the line nLine: after the last character of a paragraph, on
// the last character of a line that is continued
METHOD LastOf( nLine ) CLASS __Memo

   LOCAL aLine := ::lines[ nLine ]
   LOCAL lLast := nLine == Len( ::lines ) .OR. ::lines[ nLine + 1 ][ LINE_PARAGRAPH ] != aLine[ LINE_PARAGRAPH ]

   RETURN aLine[ LINE_START ] + Max( aLine[ LINE_LENGTH ] - IIF( lLast, 0, 1 ), 0 )

// Move the cursor by nStep lines, in the same column when the line is long enough; .F.: there
// is no such line
METHOD MoveLine( nStep ) CLASS __Memo

   LOCAL nLine   := ::Line()
   LOCAL nOffset := ::char - ::lines[ nLine ][ LINE_START ]

   nLine += nStep
   IF nLine < 1 .OR. nLine > Len( ::lines )
      RETURN .F.
   ENDIF

   ::paragraph := ::lines[ nLine ][ LINE_PARAGRAPH ]
   ::char      := Min( ::lines[ nLine ][ LINE_START ] + nOffset, ::LastOf( nLine ) )

   RETURN .T.

// Scroll the text so the line of the cursor is shown
METHOD Show() CLASS __Memo

   LOCAL nLine   := ::Line()
   LOCAL nHeight := ::bottom - ::top + 1

   ::first := Min( ::first, nLine )
   IF nLine > ::first + nHeight - 1
      ::first := nLine - nHeight + 1
   ENDIF

   ::first := Max( ::first, 1 )

   RETURN Self

// The place on the screen; another width makes other lines
METHOD Place( nTop, nLeft, nBottom, nRight ) CLASS __Memo

   Super:Place( nTop, nLeft, nBottom, nRight )
   IF ::right - ::left != ::wrapped
      ::Wrap()
      ::Show()
   ENDIF

   RETURN Self

// Draw the lines; a text that is not edited follows its variable
METHOD Display( lFull ) CLASS __Memo

   LOCAL cColor := ::Color( "field" )
   LOCAL nWidth := ::right - ::left + 1
   LOCAL aLine
   LOCAL cText
   LOCAL nRow

   Unused( lFull )
   IF ! ::changed .AND. ! ( Eval( ::bind ) == ::value )
      ::Load()
   ENDIF

   IF "," $ cColor
      cColor := IIF( ::hasFocus, SubStr( cColor, At( ",", cColor ) + 1 ), Left( cColor, At( ",", cColor ) - 1 ) )
   ENDIF

   FOR nRow := ::top TO ::bottom
      cText := ""
      IF ::first + nRow - ::top <= Len( ::lines )
         aLine := ::lines[ ::first + nRow - ::top ]
         cText := SubStr( ::paragraphs[ aLine[ LINE_PARAGRAPH ] ], aLine[ LINE_START ], aLine[ LINE_LENGTH ] )
      ENDIF

      __TuiOut( nRow, ::left, cText, nWidth, cColor )
   NEXT

   RETURN Self

// The cursor in the text, when its line is shown
METHOD Cursor() CLASS __Memo

   LOCAL nLine := ::Line()
   LOCAL nRow  := ::top + nLine - ::first

   IF nRow >= ::top .AND. nRow <= ::bottom
      SetPos( nRow, ::left + ::char - ::lines[ nLine ][ LINE_START ] )
      SetCursor( IIF( ReadInsert(), SC_INSERT, SC_NORMAL ) )
   ELSE
      SetCursor( SC_NONE )
   ENDIF

   RETURN Self

// The keys of the cursor and of the text. Esc and Tab are left to the window
METHOD OnKey( nKey ) CLASS __Memo

   LOCAL nHeight := ::bottom - ::top + 1
   LOCAL nLine   := ::Line()
   LOCAL i

   DO CASE
   CASE nKey == K_ESC .OR. nKey == K_TAB .OR. nKey == K_SH_TAB
      RETURN KEY_IGNORED
   CASE nKey == K_UP .OR. nKey == K_DOWN
      IF ! ::MoveLine( IIF( nKey == K_UP, -1, 1 ) )
         RETURN KEY_IGNORED
      ENDIF
   CASE nKey == K_PGUP .OR. nKey == K_PGDN
      FOR i := 1 TO nHeight
         ::MoveLine( IIF( nKey == K_PGUP, -1, 1 ) )
      NEXT
   CASE nKey == K_LEFT
      IF ::char > 1
         ::char--
      ELSEIF ::paragraph > 1
         ::paragraph--
         ::char := Len( ::paragraphs[ ::paragraph ] ) + 1
      ENDIF
   CASE nKey == K_RIGHT
      IF ::char <= Len( ::paragraphs[ ::paragraph ] )
         ::char++
      ELSEIF ::paragraph < Len( ::paragraphs )
         ::paragraph++
         ::char := 1
      ENDIF
   CASE nKey == K_HOME
      ::char := ::lines[ nLine ][ LINE_START ]
   CASE nKey == K_END
      ::char := ::LastOf( nLine )
   CASE nKey == K_CTRL_HOME .OR. nKey == K_CTRL_PGUP
      ::paragraph := 1
      ::char      := 1
   CASE nKey == K_CTRL_END .OR. nKey == K_CTRL_PGDN
      ::paragraph := Len( ::paragraphs )
      ::char      := Len( ::paragraphs[ ::paragraph ] ) + 1
   CASE nKey == K_INS .AND. GtIsShift()
      // Shift+Ins puts the text of the clipboard in
      IF ::Paste( GtGetClipboard() )
         ::changed := .T.
         ::Wrap()
      ENDIF
   CASE nKey == K_INS
      ReadInsert( ! ReadInsert() )
   OTHERWISE
      IF ! ::Edit( nKey )
         RETURN KEY_IGNORED
      ENDIF

      ::changed := .T.
      ::Wrap()
   ENDCASE

   ::Show()

   RETURN KEY_HANDLED

// A key that changes the text; .F.: the key is not one of them
METHOD Edit( nKey ) CLASS __Memo

   LOCAL aText := ::paragraphs
   LOCAL nAt   := ::paragraph
   LOCAL cText := aText[ nAt ]
   LOCAL cChar

   DO CASE
   CASE nKey == K_ENTER
      aText[ nAt ] := Left( cText, ::char - 1 )
      AIns( aText, nAt + 1, SubStr( cText, ::char ), .T. )
      ::paragraph++
      ::char := 1
   CASE nKey == K_BS
      IF ::char > 1
         aText[ nAt ] := Left( cText, ::char - 2 ) + SubStr( cText, ::char )
         ::char--
      ELSEIF nAt > 1
         ::paragraph--
         ::char := Len( aText[ nAt - 1 ] ) + 1
         aText[ nAt - 1 ] += cText
         ADel( aText, nAt, .T. )
      ENDIF
   CASE nKey == K_DEL
      IF ::char <= Len( cText )
         aText[ nAt ] := Left( cText, ::char - 1 ) + SubStr( cText, ::char + 1 )
      ELSEIF nAt < Len( aText )
         aText[ nAt ] += aText[ nAt + 1 ]
         ADel( aText, nAt + 1, .T. )
      ENDIF
   CASE nKey == K_CTRL_Y
      // the whole paragraph goes
      IF Len( aText ) > 1
         ADel( aText, nAt, .T. )
         ::paragraph := Min( nAt, Len( aText ) )
      ELSE
         aText[ 1 ] := ""
      ENDIF

      ::char := 1
   OTHERWISE
      cChar := GtKeyChar( nKey )
      IF Len( cChar ) == 0 .OR. Asc( cChar ) < 32
         RETURN .F.
      ENDIF

      // without Ins the character takes the place of the one under the cursor
      aText[ nAt ] := Left( cText, ::char - 1 ) + cChar + SubStr( cText, ::char + IIF( ReadInsert(), 0, 1 ) )
      ::char += Len( cChar )
   ENDCASE

   RETURN .T.

// Put cText into the text at the cursor. Every line end of cText begins a new paragraph and a tab
// becomes a space. .F.: cText is empty
METHOD Paste( cText ) CLASS __Memo

   LOCAL aText := ::paragraphs
   LOCAL cLine := Left( aText[ ::paragraph ], ::char - 1 )
   LOCAL cTail := SubStr( aText[ ::paragraph ], ::char )
   LOCAL nEnd

   cText := StrTran( StrTran( cText, LINE_END, LINE_FEED ), Chr( 13 ), LINE_FEED )
   cText := StrTran( cText, Chr( 9 ), " " )
   IF cText == ""
      RETURN .F.
   ENDIF

   DO WHILE ( nEnd := At( LINE_FEED, cText ) ) > 0
      aText[ ::paragraph ] := cLine + Left( cText, nEnd - 1 )
      ::paragraph++
      AIns( aText, ::paragraph, "", .T. )
      cLine := ""
      cText := SubStr( cText, nEnd + 1 )
   ENDDO

   aText[ ::paragraph ] := cLine + cText + cTail
   ::char := Len( cLine ) + Len( cText ) + 1

   RETURN .T.

// The edited text goes to the variable
METHOD Commit() CLASS __Memo

   LOCAL cText := ""
   LOCAL i

   IF ! ::changed
      RETURN Self
   ENDIF

   FOR i := 1 TO Len( ::paragraphs )
      cText += IIF( i > 1, ::lineEnd, "" ) + ::paragraphs[ i ]
   NEXT

   ::value   := cText
   ::changed := .F.
   Eval( ::bind, cText )

   RETURN Self

// The text of the variable is shown again and the editing is given up
METHOD Cancel() CLASS __Memo

   IF ::changed
      ::Load()
   ENDIF

   RETURN Self

// Show the text of the variable, which an action may have changed
METHOD Reload() CLASS __Memo

   IF ! ( Eval( ::bind ) == ::value )
      ::Load()
   ENDIF

   RETURN Self

// The focus goes: a changed text goes to the variable
METHOD SetFocus( lOn ) CLASS __Memo

   ::hasFocus := lOn
   IF ! lOn
      ::Commit()
   ENDIF

   RETURN Self

// A click puts the cursor at the mouse
METHOD Click( nRow, nCol, lTwice ) CLASS __Memo

   LOCAL nLine := Min( ::first + nRow - ::top, Len( ::lines ) )

   Unused( lTwice )
   ::paragraph := ::lines[ nLine ][ LINE_PARAGRAPH ]
   ::char      := Min( ::lines[ nLine ][ LINE_START ] + nCol - ::left, ::LastOf( nLine ) )

   RETURN Self

// The wheel scrolls the text; the cursor stays in its line
METHOD Wheel( nStep ) CLASS __Memo

   LOCAL nHeight := ::bottom - ::top + 1

   ::first := Max( 1, Min( ::first + nStep, Len( ::lines ) - nHeight + 1 ) )

   RETURN Self
