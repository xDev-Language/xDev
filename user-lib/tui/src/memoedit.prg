/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: memoedit.prg
 *
 */

#include "inkey.ch"
#include "setcurs.ch"
#include "memoedit.ch"
#include "internal.ch"

/* A line broken by the editor ends with a soft carriage return and a line feed */
#define SOFT_CR    Chr( 141 )
#define LINE_FEED  Chr( 10 )

/* ---------------------------------------------------------------------------------------------
   __MemoEdit: the __Memo of MemoEdit(). It works without a window, on its own place of the
   screen. The lines are as long as nLineLength and are broken as MemoLine() breaks them. A text
   wider than the place is scrolled left and right.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __MemoEdit FROM __Memo

   DATA lineLength AS INT    INIT 1
   DATA tabSize    AS INT    INIT 4
   DATA wordWrap   AS LOGIC  INIT .T.
   // Up and Down move the text in the window and the cursor stays in its row
   DATA scroll     AS LOGIC  INIT .F.
   DATA editable   AS LOGIC  INIT .T.
   // The first column shown, from 0
   DATA leftCol    AS INT    INIT 0
   // The other end of the marked text, the cursor is the first one. Paragraph 0: nothing is marked
   DATA markParagraph AS INT INIT 0
   DATA markChar      AS INT INIT 0

   METHOD New( bVar, nTop, nLeft, nBottom, nRight, nLineLength, nTabSize, lWrap )
   METHOD Cursor()
   METHOD Display( lFull )
   METHOD OnKey( nKey )
   METHOD Paste( cText )
   METHOD Show()
   METHOD Wrap()

   METHOD MarkKey( nKey, lShift )
   METHOD Copy()
   METHOD DeleteMarked()
   METHOD Range()

   METHOD Column()
   METHOD DeleteLine()
   METHOD DeleteWord()
   METHOD GetText()
   METHOD InsertText( cText )
   METHOD MoveTo( nLine, nCol )
   METHOD WordLeft()
   METHOD WordRight()

ENDCLASS

// An editor of the text of bVar in the given place of the screen
METHOD New( bVar, nTop, nLeft, nBottom, nRight, nLineLength, nTabSize, lWrap ) CLASS __MemoEdit

   ::bind       := bVar
   ::canFocus   := .T.
   ::hasFocus   := .T.
   ::visible    := .T.
   ::top        := nTop
   ::left       := nLeft
   ::bottom     := nBottom
   ::right      := nRight
   ::lineLength := nLineLength
   ::tabSize    := nTabSize
   ::wordWrap   := lWrap
   ::Load()

   RETURN Self

// Make the lines of the screen from the paragraphs. MLCount() and MLPos() break a paragraph, so
// the lines are the same as those of MemoLine(). Without word wrap a paragraph is one line
METHOD Wrap() CLASS __MemoEdit

   LOCAL aLines := {}
   LOCAL cText
   LOCAL nCount
   LOCAL nStart
   LOCAL nNext
   LOCAL i
   LOCAL j

   FOR i := 1 TO Len( ::paragraphs )
      cText  := ::paragraphs[ i ]
      nCount := IIF( ::wordWrap, MLCount( cText, ::lineLength, ::tabSize, .T. ), 1 )
      nStart := 1
      FOR j := 2 TO nCount
         nNext := MLPos( cText, ::lineLength, j, ::tabSize, .T. )
         AAdd( aLines, { i, nStart, nNext - nStart } )
         nStart := nNext
      NEXT

      AAdd( aLines, { i, nStart, Len( cText ) - nStart + 1 } )
   NEXT

   ::lines := aLines

   RETURN Self

// The column of the cursor in its line, from 0
METHOD Column() CLASS __MemoEdit

   RETURN ::char - ::lines[ ::Line() ][ LINE_START ]

// Put the cursor in the line nLine of the text, from 1, and in its column nCol, from 0
METHOD MoveTo( nLine, nCol ) CLASS __MemoEdit

   nLine       := Max( 1, Min( nLine, Len( ::lines ) ) )
   ::paragraph := ::lines[ nLine ][ LINE_PARAGRAPH ]
   ::char      := Min( ::lines[ nLine ][ LINE_START ] + Max( nCol, 0 ), ::LastOf( nLine ) )

   RETURN Self

// Scroll the text down and right so the cursor is shown
METHOD Show() CLASS __MemoEdit

   LOCAL nWidth := ::right - ::left + 1
   LOCAL nCol

   Super:Show()
   nCol := ::Column()
   IF nCol < ::leftCol
      ::leftCol := nCol
   ELSEIF nCol > ::leftCol + nWidth - 1
      ::leftCol := nCol - nWidth + 1
   ENDIF

   RETURN Self

// Draw the lines in the current color and the marked text in the enhanced one
METHOD Display( lFull ) CLASS __MemoEdit

   LOCAL nWidth := ::right - ::left + 1
   LOCAL aRange := ::Range()
   LOCAL cMark  := EnhancedColor()
   LOCAL aLine
   LOCAL cLine
   LOCAL cText
   LOCAL nRow
   LOCAL nAt
   LOCAL nFrom
   LOCAL nTo

   Unused( lFull )
   DispBegin()
   FOR nRow := ::top TO ::bottom
      cLine := ""
      cText := ""
      nFrom := 0
      nTo   := 0
      IF ::first + nRow - ::top <= Len( ::lines )
         aLine := ::lines[ ::first + nRow - ::top ]
         nAt   := aLine[ LINE_PARAGRAPH ]
         cLine := StrTran( SubStr( ::paragraphs[ nAt ], aLine[ LINE_START ], aLine[ LINE_LENGTH ] ), SOFT_CR, "" )
         cText := SubStr( cLine, ::leftCol + 1, nWidth )
         IF ValType( aRange ) == "A" .AND. nAt >= aRange[ 1 ] .AND. nAt <= aRange[ 3 ]
            // the marked columns of the line, from 0. The column nTo is the first one not marked
            nFrom := IIF( nAt == aRange[ 1 ], aRange[ 2 ] - aLine[ LINE_START ], 0 )
            nTo   := IIF( nAt == aRange[ 3 ], aRange[ 4 ] - aLine[ LINE_START ], Len( cLine ) )
            nFrom := Max( nFrom, ::leftCol )
            nTo   := Min( nTo, Min( Len( cLine ), ::leftCol + nWidth ) )
         ENDIF
      ENDIF

      __TuiOut( nRow, ::left, cText, nWidth )
      IF nTo > nFrom
         __TuiOut( nRow, ::left + nFrom - ::leftCol, SubStr( cLine, nFrom + 1, nTo - nFrom ), NIL, cMark )
      ENDIF
   NEXT

   DispEnd()

   RETURN Self

// The cursor in the text
METHOD Cursor() CLASS __MemoEdit

   SetPos( ::top + ::Line() - ::first, ::left + ::Column() - ::leftCol )
   SetCursor( IIF( ReadInsert(), SC_INSERT, SC_NORMAL ) )

   RETURN Self

// The keys of the cursor and of the text. Esc and Ctrl+W are left to MemoEdit()
METHOD OnKey( nKey ) CLASS __MemoEdit

   LOCAL nHeight := ::bottom - ::top + 1
   LOCAL nStep   := IIF( nKey == K_UP, -1, 1 )
   LOCAL lEdited := .F.

   DO CASE
   CASE nKey == K_CTRL_HOME
      ::MoveTo( ::first, 0 )
   CASE nKey == K_CTRL_LEFT
      ::WordLeft()
   CASE nKey == K_CTRL_RIGHT
      ::WordRight()
   CASE ( nKey == K_UP .OR. nKey == K_DOWN ) .AND. ::scroll
      IF ::MoveLine( nStep )
         ::first := Max( 1, Min( ::first + nStep, Len( ::lines ) - nHeight + 1 ) )
      ENDIF
   CASE AScan( { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_HOME, K_END, K_PGUP, K_PGDN, K_CTRL_PGUP, K_CTRL_PGDN, K_INS }, nKey ) > 0
      Super:OnKey( nKey )
   CASE ! ::editable
      // a text that is only shown takes no other key
   CASE nKey == K_TAB
      ::InsertText( Space( ::tabSize - ::Column() % ::tabSize ) )
      lEdited := .T.
   CASE nKey == K_CTRL_Y
      ::DeleteLine()
      lEdited := .T.
   CASE nKey == K_CTRL_T
      ::DeleteWord()
      lEdited := .T.
   OTHERWISE
      RETURN Super:OnKey( nKey )
   ENDCASE

   IF lEdited
      ::changed := .T.
      ::Wrap()
   ENDIF

   ::Show()

   RETURN KEY_HANDLED

// The marked text as { first paragraph, first character, last paragraph, character after the
// last one }, NIL when nothing is marked
METHOD Range() CLASS __MemoEdit

   IF ::markParagraph == 0 .OR. ::markParagraph > Len( ::paragraphs )
      RETURN NIL
   ENDIF

   IF ::markParagraph == ::paragraph .AND. ::markChar == ::char
      RETURN NIL
   ENDIF

   IF ::markParagraph < ::paragraph .OR. ( ::markParagraph == ::paragraph .AND. ::markChar < ::char )
      RETURN { ::markParagraph, ::markChar, ::paragraph, ::char }
   ENDIF

   RETURN { ::paragraph, ::char, ::markParagraph, ::markChar }

// The marked text goes to the clipboard. The line end of the system ends a paragraph, a line the
// editor broke is not ended. .F.: nothing is marked
METHOD Copy() CLASS __MemoEdit

   LOCAL aRange := ::Range()
   LOCAL cText  := ""
   LOCAL cLine
   LOCAL nFrom
   LOCAL nTo
   LOCAL i

   IF ValType( aRange ) != "A"
      RETURN .F.
   ENDIF

   FOR i := aRange[ 1 ] TO aRange[ 3 ]
      cLine := ::paragraphs[ i ]
      nFrom := IIF( i == aRange[ 1 ], aRange[ 2 ], 1 )
      nTo   := IIF( i == aRange[ 3 ], aRange[ 4 ] - 1, Len( cLine ) )
      cText += StrTran( SubStr( cLine, nFrom, nTo - nFrom + 1 ), SOFT_CR, "" )
      IF i < aRange[ 3 ] .AND. ! Right( cLine, 1 ) == SOFT_CR
         cText += Eol()
      ENDIF
   NEXT

   GtSetClipboard( cText )

   RETURN .T.

// Delete the marked text, the cursor goes to its place. .F.: nothing is marked
METHOD DeleteMarked() CLASS __MemoEdit

   LOCAL aRange := ::Range()
   LOCAL aText  := ::paragraphs
   LOCAL i

   ::markParagraph := 0
   IF ValType( aRange ) != "A"
      RETURN .F.
   ENDIF

   aText[ aRange[ 1 ] ] := Left( aText[ aRange[ 1 ] ], aRange[ 2 ] - 1 ) + SubStr( aText[ aRange[ 3 ] ], aRange[ 4 ] )
   FOR i := aRange[ 3 ] TO aRange[ 1 ] + 1 STEP -1
      ADel( aText, i, .T. )
   NEXT

   ::paragraph := aRange[ 1 ]
   ::char      := aRange[ 2 ]

   RETURN .T.

// Put cText into the text at the cursor. The tabs become spaces and the soft carriage returns go
METHOD Paste( cText ) CLASS __MemoEdit

   RETURN Super:Paste( ExpandTabs( StrTran( StrTran( cText, SOFT_CR + LINE_FEED, "" ), SOFT_CR, "" ), ::tabSize ) )

// The keys of the marked text and of the clipboard, an xDev extension. Shift with a key of the
// cursor marks, Ctrl+Ins copies, Shift+Ins pastes, Shift+Del cuts, Del and Backspace delete the
// marked text and a typed character takes its place. Any other key takes the mark off.
// .T.: nKey is done
METHOD MarkKey( nKey, lShift ) CLASS __MemoEdit

   LOCAL lDone := .F.

   DO CASE
   CASE nKey == K_CTRL_INS
      // the mark stays
      ::Copy()
      RETURN .T.
   CASE nKey == K_INS .AND. lShift
      IF ::editable
         ::DeleteMarked()
         ::Paste( GtGetClipboard() )
      ENDIF

      lDone := .T.
   CASE ! ::editable .OR. ValType( ::Range() ) != "A"
      // nothing to delete
   CASE nKey == K_DEL .OR. nKey == K_BS
      IF nKey == K_DEL .AND. lShift
         ::Copy()
      ENDIF

      ::DeleteMarked()
      lDone := .T.
   CASE nKey >= 32 .AND. ! GtKeyChar( nKey ) == ""
      // the character is typed by OnKey() in the place of the marked text
      ::DeleteMarked()
      ::changed := .T.
      ::Wrap()
   ENDCASE

   IF lDone
      ::markParagraph := 0
      IF ::editable
         ::changed := .T.
         ::Wrap()
      ENDIF

      ::Show()
      RETURN .T.
   ENDIF

   IF lShift .AND. AScan( { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_HOME, K_END, K_PGUP, K_PGDN, K_CTRL_LEFT, K_CTRL_RIGHT, K_CTRL_HOME, K_CTRL_PGUP, K_CTRL_PGDN }, nKey ) > 0
      IF ::markParagraph == 0
         ::markParagraph := ::paragraph
         ::markChar      := ::char
      ENDIF
   ELSE
      ::markParagraph := 0
   ENDIF

   RETURN .F.

// Put cText into the text at the cursor
METHOD InsertText( cText ) CLASS __MemoEdit

   LOCAL cLine := ::paragraphs[ ::paragraph ]

   ::paragraphs[ ::paragraph ] := Left( cLine, ::char - 1 ) + cText + SubStr( cLine, ::char )
   ::char += Len( cText )

   RETURN Self

// Delete the line of the screen with the cursor
METHOD DeleteLine() CLASS __MemoEdit

   LOCAL aLine := ::lines[ ::Line() ]
   LOCAL cText := ::paragraphs[ aLine[ LINE_PARAGRAPH ] ]

   IF aLine[ LINE_LENGTH ] == Len( cText )
      // the line is the whole paragraph
      ::Edit( K_CTRL_Y )
   ELSE
      ::paragraphs[ aLine[ LINE_PARAGRAPH ] ] := Left( cText, aLine[ LINE_START ] - 1 ) + SubStr( cText, aLine[ LINE_START ] + aLine[ LINE_LENGTH ] )
      ::char := aLine[ LINE_START ]
   ENDIF

   RETURN Self

// Delete from the cursor to the beginning of the next word. At the end of a paragraph the next
// paragraph is joined to it
METHOD DeleteWord() CLASS __MemoEdit

   LOCAL cText := ::paragraphs[ ::paragraph ]
   LOCAL nEnd  := ::char

   IF nEnd > Len( cText )
      ::Edit( K_DEL )
      RETURN Self
   ENDIF

   DO WHILE nEnd <= Len( cText ) .AND. ! SubStr( cText, nEnd, 1 ) == " "
      nEnd++
   ENDDO

   DO WHILE nEnd <= Len( cText ) .AND. SubStr( cText, nEnd, 1 ) == " "
      nEnd++
   ENDDO

   ::paragraphs[ ::paragraph ] := Left( cText, ::char - 1 ) + SubStr( cText, nEnd )

   RETURN Self

// Move the cursor to the beginning of the word on the left
METHOD WordLeft() CLASS __MemoEdit

   LOCAL cText := ::paragraphs[ ::paragraph ]
   LOCAL nChar := ::char

   IF nChar == 1
      IF ::paragraph > 1
         ::paragraph--
         ::char := Len( ::paragraphs[ ::paragraph ] ) + 1
      ENDIF

      RETURN Self
   ENDIF

   DO WHILE nChar > 1 .AND. SubStr( cText, nChar - 1, 1 ) == " "
      nChar--
   ENDDO

   DO WHILE nChar > 1 .AND. ! SubStr( cText, nChar - 1, 1 ) == " "
      nChar--
   ENDDO

   ::char := nChar

   RETURN Self

// Move the cursor to the beginning of the word on the right
METHOD WordRight() CLASS __MemoEdit

   LOCAL cText := ::paragraphs[ ::paragraph ]
   LOCAL nChar := ::char

   DO WHILE nChar <= Len( cText ) .AND. ! SubStr( cText, nChar, 1 ) == " "
      nChar++
   ENDDO

   DO WHILE nChar <= Len( cText ) .AND. SubStr( cText, nChar, 1 ) == " "
      nChar++
   ENDDO

   IF nChar > Len( cText ) .AND. ::paragraph < Len( ::paragraphs )
      ::paragraph++
      nChar := 1
   ENDIF

   ::char := nChar

   RETURN Self

// The text of the editor. A soft carriage return and a line feed end a line the editor broke, the
// line end of the text ends a paragraph
METHOD GetText() CLASS __MemoEdit

   LOCAL cText := ""
   LOCAL aLine
   LOCAL i

   FOR i := 1 TO Len( ::lines )
      aLine := ::lines[ i ]
      IF i > 1
         IF ::lines[ i - 1 ][ LINE_PARAGRAPH ] == aLine[ LINE_PARAGRAPH ]
            cText += SOFT_CR + LINE_FEED
         ELSEIF Right( cText, 1 ) == SOFT_CR
            // without word wrap the soft carriage returns of the text stay where they were
            cText += LINE_FEED
         ELSE
            cText += ::lineEnd
         ENDIF
      ENDIF

      cText += SubStr( ::paragraphs[ aLine[ LINE_PARAGRAPH ] ], aLine[ LINE_START ], aLine[ LINE_LENGTH ] )
   NEXT

   RETURN cText

/* ---------------------------------------------------------------------------------------------
   MemoEdit()
   --------------------------------------------------------------------------------------------- */

// Display or edit character strings and memo fields. The user function is a code block. It gets
// the mode ME_..., the line of the cursor from 1 and its column from 0, and returns ME_... or
// the code of a key. .F. in its place shows the text and returns at once. The keys are those of
// Clipper 5.3. An xDev extension: Shift with a key of the cursor marks the text, Ctrl+Ins copies
// it to the clipboard, Shift+Del cuts it and Shift+Ins pastes the clipboard
// MemoEdit( [cString], [nTop], [nLeft], [nBottom], [nRight], [lEditMode], [bUserFunction],
//           [nLineLength], [nTabSize], [nTextBufferRow], [nTextBufferColumn], [nWindowRow],
//           [nWindowColumn] ) --> cTextBuffer
FUNCTION MemoEdit( cString, nTop, nLeft, nBottom, nRight, lEditMode, xUserFunction, nLineLength, nTabSize, ;
                   nTextBufferRow, nTextBufferColumn, nWindowRow, nWindowColumn )

   LOCAL bUser   := IIF( ValType( xUserFunction ) == "B", xUserFunction, NIL )
   LOCAL lWrap   := .T.
   LOCAL lSave   := .F.
   LOCAL nCursor := SetCursor()
   LOCAL cBuffer
   LOCAL lScroll
   LOCAL oMemo
   LOCAL nRequest
   LOCAL nKey
   LOCAL bKey
   LOCAL cChar

   cString           := ArgOr( cString, "C", "" )
   nTop              := Int( ArgOr( nTop, "N", 0 ) )
   nLeft             := Int( ArgOr( nLeft, "N", 0 ) )
   nBottom           := Int( ArgOr( nBottom, "N", MaxRow() ) )
   nRight            := Int( ArgOr( nRight, "N", MaxCol() ) )
   lEditMode         := ArgOr( lEditMode, "L", .T. )
   nLineLength       := Max( Int( ArgOr( nLineLength, "N", nRight - nLeft ) ), 1 )
   nTabSize          := Max( Int( ArgOr( nTabSize, "N", 4 ) ), 1 )
   nTextBufferRow    := Int( ArgOr( nTextBufferRow, "N", 1 ) )
   nTextBufferColumn := Int( ArgOr( nTextBufferColumn, "N", 0 ) )
   nWindowRow        := Int( ArgOr( nWindowRow, "N", 0 ) )
   nWindowColumn     := Int( ArgOr( nWindowColumn, "N", nTextBufferColumn ) )
   lScroll           := ! lEditMode

   IF bUser != NIL
      // the user function sets the modes until it asks for nothing more
      DO WHILE .T.
         nRequest := UserCall( bUser, ME_INIT, nTextBufferRow, nTextBufferColumn )
         DO CASE
         CASE nRequest == ME_TOGGLEWRAP
            lWrap := ! lWrap
         CASE nRequest == ME_TOGGLESCROLL
            lScroll := ! lScroll
         CASE nRequest == K_INS
            ReadInsert( ! ReadInsert() )
         OTHERWISE
            EXIT
         ENDCASE
      ENDDO
   ENDIF

   // with word wrap the editor breaks the lines again, so the earlier soft carriage returns go
   cBuffer := ExpandTabs( IIF( lWrap, StrTran( cString, SOFT_CR + LINE_FEED, "" ), cString ), nTabSize )
   oMemo   := __MemoEdit():New( {|| cBuffer }, nTop, nLeft, nBottom, nRight, nLineLength, nTabSize, lWrap )

   oMemo:editable := lEditMode
   oMemo:scroll   := lScroll
   oMemo:MoveTo( nTextBufferRow, nTextBufferColumn )
   oMemo:first   := Max( 1, oMemo:Line() - Max( nWindowRow, 0 ) )
   oMemo:leftCol := Max( 0, oMemo:Column() - Max( nWindowColumn, 0 ) )
   oMemo:Show()

   IF ValType( xUserFunction ) == "L" .AND. ! xUserFunction
      oMemo:Display()
      RETURN cString
   ENDIF

   DO WHILE .T.
      oMemo:Display()
      IF bUser != NIL .AND. NextKey() == 0
         UserCall( bUser, ME_IDLE, oMemo:Line(), oMemo:Column() )
      ENDIF

      // the user function may write on the screen, so the cursor is put after it
      oMemo:Cursor()
      nKey := Inkey( 0 )
      bKey := SetKey( nKey )
      IF bKey != NIL
         Eval( bKey, "", 0, "" )
         LOOP
      ENDIF

      // Shift+Ins and Shift+Del have the codes of Ins and Del, so Shift is read from the keyboard
      IF oMemo:MarkKey( nKey, GtIsShift() )
         LOOP
      ENDIF

      IF bUser != NIL .AND. IsException( nKey )
         nRequest := UserCall( bUser, IIF( oMemo:changed, ME_UNKEYX, ME_UNKEY ), oMemo:Line(), oMemo:Column() )
         DO CASE
         CASE nRequest == ME_DEFAULT
            // the key does what it does without a user function
         CASE nRequest == K_CTRL_B
            // reform the paragraph: its lines are made again
            oMemo:Wrap()
            nKey := 0
         CASE nRequest >= 1 .AND. nRequest <= 31
            nKey := nRequest
         CASE nRequest == ME_DATA
            cChar := GtKeyChar( nKey )
            IF cChar == "" .AND. nKey > 0 .AND. nKey < 256
               cChar := Chr( nKey )
            ENDIF

            IF lEditMode .AND. ! cChar == ""
               oMemo:InsertText( cChar )
               oMemo:changed := .T.
               oMemo:Wrap()
            ENDIF

            nKey := 0
         CASE nRequest == ME_TOGGLEWRAP
            oMemo:wordWrap := ! oMemo:wordWrap
            oMemo:Wrap()
            nKey := 0
         CASE nRequest == ME_TOGGLESCROLL
            oMemo:scroll := ! oMemo:scroll
            nKey := 0
         CASE nRequest == ME_WORDRIGHT
            nKey := K_CTRL_RIGHT
         CASE nRequest == ME_BOTTOMRIGHT
            oMemo:MoveTo( oMemo:first + nBottom - nTop, oMemo:leftCol + nRight - nLeft )
            nKey := 0
         OTHERWISE
            nKey := 0
         ENDCASE

         oMemo:Show()
      ENDIF

      DO CASE
      CASE nKey == 0
         // the user function has dealt with the key
      CASE nKey == K_ESC .OR. nKey == K_CLOSE
         EXIT
      CASE nKey == K_CTRL_W
         lSave := .T.
         EXIT
      OTHERWISE
         oMemo:OnKey( nKey )
      ENDCASE
   ENDDO

   SetCursor( nCursor )

   RETURN IIF( lSave, oMemo:GetText(), cString )

// xValue when it has the type cType, xDefault when not
STATIC FUNCTION ArgOr( xValue, cType, xDefault )

   RETURN IIF( ValType( xValue ) == cType, xValue, xDefault )

// Call the user function. A result that is not a number asks for the default action
STATIC FUNCTION UserCall( bUser, nMode, nLine, nCol )

   LOCAL xResult := Eval( bUser, nMode, nLine, nCol )

   RETURN IIF( ValType( xResult ) == "N", xResult, ME_DEFAULT )

// .T.: with a user function nKey goes to it first. The keys of the cursor, Enter, Del, Backspace,
// Tab, the characters and the events of the mouse and of the window do not
STATIC FUNCTION IsException( nKey )

   IF AScan( { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_CTRL_LEFT, K_CTRL_RIGHT, K_HOME, K_END, K_CTRL_HOME, K_PGUP, K_PGDN, K_CTRL_PGUP, K_CTRL_PGDN, K_ENTER, K_DEL, K_BS, K_TAB }, nKey ) > 0
      RETURN .F.
   ENDIF

   IF nKey >= 32 .AND. ! GtKeyChar( nKey ) == ""
      RETURN .F.
   ENDIF

   RETURN nKey < K_MOUSEMOVE .OR. nKey > K_CLOSE

// The enhanced color of SetColor(), the one of the marked text
STATIC FUNCTION EnhancedColor()

   LOCAL cColor := SetColor() + ","

   cColor := SubStr( cColor, At( ",", cColor ) + 1 )
   cColor := Left( cColor, Max( At( ",", cColor ) - 1, 0 ) )

   RETURN IIF( cColor == "", "N/W", cColor )

// Replace every tab of cText with spaces up to the next tab stop of its line
STATIC FUNCTION ExpandTabs( cText, nTabSize )

   LOCAL cResult := ""
   LOCAL nTab    := At( Chr( 9 ), cText )
   LOCAL nCol

   DO WHILE nTab > 0
      cResult += Left( cText, nTab - 1 )
      nCol    := Len( cResult ) - RAt( LINE_FEED, cResult )
      cResult += Space( nTabSize - nCol % nTabSize )
      cText   := SubStr( cText, nTab + 1 )
      nTab    := At( Chr( 9 ), cText )
   ENDDO

   RETURN cResult + cText
