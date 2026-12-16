/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: textedit.prg
 *
 */

#include "inkey.ch"
#include "setcurs.ch"

#define TAB        Chr( 9 )
#define LINE_FEED  Chr( 10 )

/* The number of changes that can be taken back */
#define UNDO_MAX   64

/* ---------------------------------------------------------------------------------------------
   __TextEdit: the text of TextEdit(). The text is an array of lines. A place in the text is a
   line, counted from 1, and the number of characters before it in the line, counted from 0.
   A range is { nFromLine, nFromCol, nToLine, nToCol }.
   --------------------------------------------------------------------------------------------- */

CREATE CLASS __TextEdit

   DATA lines
   DATA line      AS INT    INIT 1
   DATA col       AS INT    INIT 0
   // The other end of the marked text, markLine 0 when nothing is marked
   DATA markLine  AS INT    INIT 0
   DATA markCol   AS INT    INIT 0
   // The column Up and Down try to keep, -1 when there is none
   DATA wanted    AS INT    INIT 0
   // The first line shown, from 1, and the first column shown, from 0
   DATA first     AS INT    INIT 1
   DATA leftCol   AS INT    INIT 0
   DATA top       AS INT    INIT 0
   DATA left      AS INT    INIT 0
   DATA rows      AS INT    INIT 1
   DATA cols      AS INT    INIT 1
   DATA tabSize   AS INT    INIT 4
   DATA editable  AS LOGIC  INIT .T.
   DATA insert    AS LOGIC  INIT .T.
   DATA saved     AS LOGIC  INIT .F.
   DATA finished  AS LOGIC  INIT .F.
   DATA drag      AS LOGIC  INIT .F.
   // The last change was a character typed into a word
   DATA typing    AS LOGIC  INIT .F.
   DATA lastKey   AS INT    INIT 0
   DATA undo
   DATA redo
   DATA colorStd  AS STRING INIT ""
   DATA colorMark AS STRING INIT ""

   METHOD New( cText, nTop, nLeft, nBottom, nRight, lEditMode, nTabSize )
   METHOD Clamp()
   METHOD Display()
   METHOD OnKey( nCode )
   METHOD Text( aRange, cEol )

   METHOD IsMarked()
   METHOD Range()
   METHOD GoTo( aPos, lMark )
   METHOD PosAt( nRow, nCol )
   METHOD PosNext( nLine, nCol )
   METHOD PosPrev( nLine, nCol )
   METHOD Vertical( nLine, nCol, nLines )
   METHOD WordLeft( nLine, nCol )
   METHOD WordRight( nLine, nCol )

   METHOD Change( lTyping )
   METHOD Keep( aStates )
   METHOD Step( aFrom, aTo )
   METHOD Replace( aRange, cText )
   METHOD Delete( aRange )
   METHOD TypeChar( cChar )
   METHOD Copy()
   METHOD Paste()

ENDCLASS

METHOD New( cText, nTop, nLeft, nBottom, nRight, lEditMode, nTabSize ) CLASS __TextEdit

   ::lines     := Split( Normalize( cText ) )
   ::wanted    := -1
   ::top       := nTop
   ::left      := nLeft
   ::rows      := nBottom - nTop + 1
   ::cols      := nRight - nLeft + 1
   ::tabSize   := nTabSize
   ::editable  := lEditMode
   ::undo      := {}
   ::redo      := {}
   ::colorStd  := ColorPart( 1 )
   ::colorMark := ColorPart( 2 )

   IF ::colorMark == ""
      ::colorMark := "N/W"
   ENDIF

   RETURN Self

// The text of a range with cEol between the lines
METHOD Text( aRange, cEol ) CLASS __TextEdit

   LOCAL cText
   LOCAL i

   IF aRange[ 1 ] == aRange[ 3 ]
      RETURN SubStr( ::lines[ aRange[ 1 ] ], aRange[ 2 ] + 1, aRange[ 4 ] - aRange[ 2 ] )
   ENDIF

   cText := SubStr( ::lines[ aRange[ 1 ] ], aRange[ 2 ] + 1 )
   FOR i := aRange[ 1 ] + 1 TO aRange[ 3 ] - 1
      cText += cEol + ::lines[ i ]
   NEXT

   RETURN cText + cEol + Left( ::lines[ aRange[ 3 ] ], aRange[ 4 ] )

/* ---------------------------------------------------------------------------------------------
   Places in the text
   --------------------------------------------------------------------------------------------- */

METHOD IsMarked() CLASS __TextEdit

   RETURN ::markLine > 0 .AND. ( ::markLine != ::line .OR. ::markCol != ::col )

// The marked range, or the empty range at the cursor
METHOD Range() CLASS __TextEdit

   IF ! ::IsMarked()
      RETURN { ::line, ::col, ::line, ::col }
   ENDIF

   IF ::markLine < ::line .OR. ( ::markLine == ::line .AND. ::markCol < ::col )
      RETURN { ::markLine, ::markCol, ::line, ::col }
   ENDIF

   RETURN { ::line, ::col, ::markLine, ::markCol }

// Move the cursor. With lMark the text from the place where marking began stays marked
METHOD GoTo( aPos, lMark ) CLASS __TextEdit

   IF ! lMark
      ::markLine := 0
   ELSEIF ::markLine == 0
      ::markLine := ::line
      ::markCol  := ::col
   ENDIF

   ::line := aPos[ 1 ]
   ::col  := aPos[ 2 ]

   RETURN NIL

// The place in the text at a row and a column of the screen
METHOD PosAt( nRow, nCol ) CLASS __TextEdit

   LOCAL nLine := Min( Len( ::lines ), ::first + Max( 0, Min( nRow - ::top, ::rows - 1 ) ) )

   nCol := Max( 0, Min( nCol - ::left, ::cols - 1 ) ) + ::leftCol

   RETURN { nLine, IndexAt( ::lines[ nLine ], nCol, ::tabSize ) }

// One character to the right, also over the end of a line
METHOD PosNext( nLine, nCol ) CLASS __TextEdit

   IF nCol < Len( ::lines[ nLine ] )
      RETURN { nLine, nCol + 1 }
   ENDIF

   IF nLine < Len( ::lines )
      RETURN { nLine + 1, 0 }
   ENDIF

   RETURN { nLine, nCol }

// One character to the left, also over the beginning of a line
METHOD PosPrev( nLine, nCol ) CLASS __TextEdit

   IF nCol > 0
      RETURN { nLine, nCol - 1 }
   ENDIF

   IF nLine > 1
      RETURN { nLine - 1, Len( ::lines[ nLine - 1 ] ) }
   ENDIF

   RETURN { nLine, nCol }

// nLines lines up or down, in the column the movement began in
METHOD Vertical( nLine, nCol, nLines ) CLASS __TextEdit

   IF ::wanted < 0
      ::wanted := ScreenCol( ::lines[ nLine ], nCol, ::tabSize )
   ENDIF

   nLine := Max( 1, Min( Len( ::lines ), nLine + nLines ) )

   RETURN { nLine, IndexAt( ::lines[ nLine ], ::wanted, ::tabSize ) }

// The beginning of the next word. The end of a line counts as a blank
METHOD WordRight( nLine, nCol ) CLASS __TextEdit

   DO WHILE nCol < Len( ::lines[ nLine ] ) .AND. ! IsBlank( SubStr( ::lines[ nLine ], nCol + 1, 1 ) )
      nCol++
   ENDDO

   DO WHILE .T.
      IF nCol < Len( ::lines[ nLine ] )
         IF ! IsBlank( SubStr( ::lines[ nLine ], nCol + 1, 1 ) )
            EXIT
         ENDIF

         nCol++
      ELSEIF nLine < Len( ::lines )
         nLine++
         nCol := 0
      ELSE
         EXIT
      ENDIF
   ENDDO

   RETURN { nLine, nCol }

// The beginning of the word to the left
METHOD WordLeft( nLine, nCol ) CLASS __TextEdit

   DO WHILE .T.
      IF nCol > 0
         IF ! IsBlank( SubStr( ::lines[ nLine ], nCol, 1 ) )
            EXIT
         ENDIF

         nCol--
      ELSEIF nLine > 1
         nLine--
         nCol := Len( ::lines[ nLine ] )
      ELSE
         EXIT
      ENDIF
   ENDDO

   DO WHILE nCol > 0 .AND. ! IsBlank( SubStr( ::lines[ nLine ], nCol, 1 ) )
      nCol--
   ENDDO

   RETURN { nLine, nCol }

/* ---------------------------------------------------------------------------------------------
   Screen
   --------------------------------------------------------------------------------------------- */

// Scroll the window so that it shows the cursor
METHOD Clamp() CLASS __TextEdit

   LOCAL nCol := ScreenCol( ::lines[ ::line ], ::col, ::tabSize )

   ::first := Max( 1, Min( ::first, Len( ::lines ) ) )
   IF ::line < ::first
      ::first := ::line
   ELSEIF ::line > ::first + ::rows - 1
      ::first := ::line - ::rows + 1
   ENDIF

   IF nCol < ::leftCol
      ::leftCol := nCol
   ELSEIF nCol > ::leftCol + ::cols - 1
      ::leftCol := nCol - ::cols + 1
   ENDIF

   RETURN NIL

// Draw the window: the text in the standard color, the marked text in the enhanced color
METHOD Display() CLASS __TextEdit

   LOCAL aRange  := ::Range()
   LOCAL lMarked := ::IsMarked()
   LOCAL nRow
   LOCAL nLine
   LOCAL cLine
   LOCAL cShow
   LOCAL nFrom
   LOCAL nTo

   DispBegin()
   FOR nRow := 0 TO ::rows - 1
      nLine := ::first + nRow
      IF nLine > Len( ::lines )
         DispOutAt( ::top + nRow, ::left, Space( ::cols ), ::colorStd )
         LOOP
      ENDIF

      cLine := ::lines[ nLine ]
      cShow := PadR( SubStr( ShownLine( cLine, ::tabSize ), ::leftCol + 1 ), ::cols )
      DispOutAt( ::top + nRow, ::left, cShow, ::colorStd )

      IF lMarked .AND. nLine >= aRange[ 1 ] .AND. nLine <= aRange[ 3 ]
         // a marked end of line is shown as one marked column after the line
         nFrom := IIF( nLine == aRange[ 1 ], ScreenCol( cLine, aRange[ 2 ], ::tabSize ), 0 )
         nTo   := IIF( nLine == aRange[ 3 ], ScreenCol( cLine, aRange[ 4 ], ::tabSize ), ScreenCol( cLine, Len( cLine ), ::tabSize ) + 1 )
         nFrom := Max( nFrom - ::leftCol, 0 )
         nTo   := Min( nTo - ::leftCol, ::cols )
         IF nTo > nFrom
            DispOutAt( ::top + nRow, ::left + nFrom, SubStr( cShow, nFrom + 1, nTo - nFrom ), ::colorMark )
         ENDIF
      ENDIF
   NEXT

   SetPos( ::top + ::line - ::first, ::left + ScreenCol( ::lines[ ::line ], ::col, ::tabSize ) - ::leftCol )
   DispEnd()

   RETURN NIL

/* ---------------------------------------------------------------------------------------------
   Changes
   --------------------------------------------------------------------------------------------- */

// Remember the text, the cursor and the mark in aStates
METHOD Keep( aStates ) CLASS __TextEdit

   IF Len( aStates ) == UNDO_MAX
      ADel( aStates, 1 )
      ASize( aStates, UNDO_MAX - 1 )
   ENDIF

   AAdd( aStates, { AClone( ::lines ), ::line, ::col, ::markLine, ::markCol } )

   RETURN NIL

// Take the last state of aFrom back. The present state goes to aTo
METHOD Step( aFrom, aTo ) CLASS __TextEdit

   LOCAL aState

   IF Len( aFrom ) == 0
      RETURN NIL
   ENDIF

   ::Keep( aTo )
   aState := ATail( aFrom )
   ASize( aFrom, Len( aFrom ) - 1 )

   ::lines    := aState[ 1 ]
   ::line     := aState[ 2 ]
   ::col      := aState[ 3 ]
   ::markLine := aState[ 4 ]
   ::markCol  := aState[ 5 ]

   RETURN NIL

// Called before every change. Characters typed one after another into a word are one change
METHOD Change( lTyping ) CLASS __TextEdit

   IF ! ( lTyping .AND. ::typing )
      ::Keep( ::undo )
   ENDIF

   ::redo   := {}
   ::typing := lTyping

   RETURN NIL

// Put cText in place of a range. The lines of cText end with a line feed. The cursor goes after cText
METHOD Replace( aRange, cText ) CLASS __TextEdit

   LOCAL cHead := Left( ::lines[ aRange[ 1 ] ], aRange[ 2 ] )
   LOCAL cTail := SubStr( ::lines[ aRange[ 3 ] ], aRange[ 4 ] + 1 )
   LOCAL aNew  := Split( cHead + cText + cTail )
   LOCAL aAll
   LOCAL i

   IF aRange[ 1 ] == aRange[ 3 ] .AND. Len( aNew ) == 1
      ::lines[ aRange[ 1 ] ] := aNew[ 1 ]
   ELSE
      aAll := {}
      FOR i := 1 TO aRange[ 1 ] - 1
         AAdd( aAll, ::lines[ i ] )
      NEXT

      FOR i := 1 TO Len( aNew )
         AAdd( aAll, aNew[ i ] )
      NEXT

      FOR i := aRange[ 3 ] + 1 TO Len( ::lines )
         AAdd( aAll, ::lines[ i ] )
      NEXT

      ::lines := aAll
   ENDIF

   ::line     := aRange[ 1 ] + Len( aNew ) - 1
   ::col      := Len( ATail( aNew ) ) - Len( cTail )
   ::markLine := 0

   RETURN NIL

METHOD Delete( aRange ) CLASS __TextEdit

   IF aRange[ 1 ] == aRange[ 3 ] .AND. aRange[ 2 ] == aRange[ 4 ]
      RETURN NIL
   ENDIF

   ::Change( .F. )
   ::Replace( aRange, "" )

   RETURN NIL

// Type a character in place of the marked text. Without insert mode it replaces the character at the cursor
METHOD TypeChar( cChar ) CLASS __TextEdit

   LOCAL aRange  := ::Range()
   LOCAL lMarked := ::IsMarked()

   IF ! lMarked .AND. ! ::insert .AND. ! cChar == LINE_FEED .AND. aRange[ 4 ] < Len( ::lines[ aRange[ 3 ] ] )
      aRange[ 4 ] := aRange[ 4 ] + 1
   ENDIF

   ::Change( ! lMarked .AND. ! IsBlank( cChar ) )
   ::Replace( aRange, cChar )

   RETURN NIL

// Copy the marked text to the clipboard
METHOD Copy() CLASS __TextEdit

   IF ::IsMarked()
      GtSetClipboard( ::Text( ::Range(), Eol() ) )
   ENDIF

   RETURN NIL

// Put the text of the clipboard in place of the marked text
METHOD Paste() CLASS __TextEdit

   LOCAL cText := GtGetClipboard()

   IF cText == ""
      RETURN NIL
   ENDIF

   ::Change( .F. )
   ::Replace( ::Range(), Normalize( cText ) )

   RETURN NIL

/* ---------------------------------------------------------------------------------------------
   Keys
   --------------------------------------------------------------------------------------------- */

// One key or one event of the mouse, as Inkey() gives it with INKEY_EXT. .T. when the window has to be drawn
METHOD OnKey( nCode ) CLASS __TextEdit

   LOCAL nKey    := GtKeyStd( nCode )
   LOCAL nFlags  := GtKeyMod( nCode )
   LOCAL lMark   := BitAnd( nFlags, KF_SHIFT ) != 0
   LOCAL lCtrl   := BitAnd( nFlags, KF_CTRL ) != 0 .OR. IsCtrlKey( nKey )
   LOCAL lTyping := ::typing
   LOCAL nWanted := ::wanted
   LOCAL aRange  := ::Range()
   LOCAL lMarked := ::IsMarked()
   LOCAL aPos    := { ::line, ::col }
   LOCAL cLetter
   LOCAL cChar
   LOCAL cLine
   LOCAL nFrom
   LOCAL nTo
   LOCAL nKx

   IF nKey == K_LBUTTONUP
      ::drag := .F.
   ENDIF

   IF nKey == K_LBUTTONUP .OR. ( nKey == K_MOUSEMOVE .AND. ! ::drag )
      RETURN .F.
   ENDIF

   ::wanted  := -1
   ::typing  := .F.
   ::lastKey := nKey

   DO CASE
   CASE nKey == K_MOUSEMOVE
      // the mouse above or under the window scrolls the text by one line
      aPos := ::PosAt( MRow(), MCol() )
      IF MRow() < ::top
         aPos := ::Vertical( aPos[ 1 ], aPos[ 2 ], -1 )
      ELSEIF MRow() >= ::top + ::rows
         aPos := ::Vertical( aPos[ 1 ], aPos[ 2 ], 1 )
      ENDIF

      ::wanted := -1
      ::GoTo( aPos, .T. )
      RETURN .T.

   CASE nKey == K_LBUTTONDOWN .OR. nKey == K_LDBLCLK
      IF MRow() < ::top .OR. MRow() >= ::top + ::rows .OR. MCol() < ::left .OR. MCol() >= ::left + ::cols
         RETURN .F.
      ENDIF

      aPos := ::PosAt( MRow(), MCol() )
      IF nKey == K_LBUTTONDOWN
         ::GoTo( aPos, lMark )
         ::drag := .T.
         RETURN .T.
      ENDIF

      // a double click marks the word
      cLine := ::lines[ aPos[ 1 ] ]
      nFrom := aPos[ 2 ]
      nTo   := aPos[ 2 ]
      DO WHILE nFrom > 0 .AND. ! IsBlank( SubStr( cLine, nFrom, 1 ) )
         nFrom--
      ENDDO

      DO WHILE nTo < Len( cLine ) .AND. ! IsBlank( SubStr( cLine, nTo + 1, 1 ) )
         nTo++
      ENDDO

      ::markLine := aPos[ 1 ]
      ::markCol  := nFrom
      ::line     := aPos[ 1 ]
      ::col      := nTo
      RETURN .T.

   CASE nKey == K_MWFORWARD .OR. nKey == K_MWBACKWARD
      ::wanted := nWanted
      ::GoTo( ::Vertical( ::line, ::col, IIF( nKey == K_MWFORWARD, -3, 3 ) ), .F. )
      RETURN .T.

   CASE nKey == K_CLOSE
      ::finished := .T.
      RETURN .F.

   CASE nKey >= K_MINMOUSE .AND. nKey <= K_MENU
      // other events of the mouse and of the window. A character beyond ASCII has a greater code
      RETURN .F.
   ENDCASE

   cLetter := CtrlLetter( nCode, nKey, nFlags )
   DO CASE
   CASE cLetter == "a"
      ::markLine := 1
      ::markCol  := 0
      ::line     := Len( ::lines )
      ::col      := Len( ATail( ::lines ) )
      RETURN .T.

   CASE cLetter == "c"
      ::Copy()
      RETURN .F.

   CASE cLetter == "x"
      IF ::editable .AND. lMarked
         ::Copy()
         ::Delete( aRange )
      ENDIF

      RETURN .T.

   CASE cLetter == "v"
      IF ::editable
         ::Paste()
      ENDIF

      RETURN .T.

   CASE cLetter == "z" .OR. cLetter == "y"
      // Ctrl+Shift+Z makes the change again, as Ctrl+Y does
      IF cLetter == "z" .AND. ! lMark
         ::Step( ::undo, ::redo )
      ELSE
         ::Step( ::redo, ::undo )
      ENDIF

      RETURN .T.

   CASE cLetter == "s"
      ::saved    := .T.
      ::finished := .T.
      RETURN .F.

   CASE ! cLetter == ""
      RETURN .F.
   ENDCASE

   nKx := KeyKx( nKey )
   DO CASE
   CASE nKx == KX_LEFT
      IF lCtrl
         aPos := ::WordLeft( ::line, ::col )
      ELSEIF lMarked .AND. ! lMark
         aPos := { aRange[ 1 ], aRange[ 2 ] }
      ELSE
         aPos := ::PosPrev( ::line, ::col )
      ENDIF

   CASE nKx == KX_RIGHT
      IF lCtrl
         aPos := ::WordRight( ::line, ::col )
      ELSEIF lMarked .AND. ! lMark
         aPos := { aRange[ 3 ], aRange[ 4 ] }
      ELSE
         aPos := ::PosNext( ::line, ::col )
      ENDIF

   CASE nKx == KX_UP .OR. nKx == KX_DOWN
      ::wanted := nWanted
      aPos     := ::Vertical( ::line, ::col, IIF( nKx == KX_UP, -1, 1 ) )

   CASE nKx == KX_PGUP .OR. nKx == KX_PGDN
      ::wanted := nWanted
      aPos     := ::Vertical( ::line, ::col, IIF( nKx == KX_PGUP, -1, 1 ) * ::rows )

   CASE nKx == KX_HOME
      aPos := { IIF( lCtrl, 1, ::line ), 0 }

   CASE nKx == KX_END
      IF lCtrl
         aPos := { Len( ::lines ), Len( ATail( ::lines ) ) }
      ELSE
         aPos := { ::line, Len( ::lines[ ::line ] ) }
      ENDIF

   CASE nKx == KX_ESC
      ::finished := .T.
      RETURN .F.

   CASE nKx == KX_INS
      IF lCtrl
         ::Copy()
      ELSEIF lMark .AND. ::editable
         ::Paste()
      ELSEIF ::editable
         ::insert := ! ::insert
         SetCursor( IIF( ::insert, SC_NORMAL, SC_SPECIAL1 ) )
      ENDIF

      RETURN .T.

   CASE nKx == KX_DEL .OR. nKx == KX_BS
      IF ! ::editable
         RETURN .F.
      ENDIF

      // Shift+Del cuts the marked text
      IF lMarked .AND. lMark .AND. nKx == KX_DEL
         ::Copy()
      ENDIF

      IF ! lMarked .AND. nKx == KX_DEL
         aPos        := IIF( lCtrl, ::WordRight( ::line, ::col ), ::PosNext( ::line, ::col ) )
         aRange[ 3 ] := aPos[ 1 ]
         aRange[ 4 ] := aPos[ 2 ]
      ELSEIF ! lMarked
         aPos        := IIF( lCtrl, ::WordLeft( ::line, ::col ), ::PosPrev( ::line, ::col ) )
         aRange[ 1 ] := aPos[ 1 ]
         aRange[ 2 ] := aPos[ 2 ]
      ENDIF

      ::Delete( aRange )
      RETURN .T.

   CASE nKx == KX_ENTER .OR. nKx == KX_TAB
      IF ::editable .AND. ( nKx == KX_ENTER .OR. ! ( lMark .OR. lCtrl ) )
         ::TypeChar( IIF( nKx == KX_ENTER, LINE_FEED, TAB ) )
      ENDIF

      RETURN .T.

   OTHERWISE
      cChar := KeyCharacter( nCode, nFlags )
      IF cChar == "" .OR. ! ::editable
         RETURN .F.
      ENDIF

      ::typing := lTyping
      ::TypeChar( cChar )
      RETURN .T.
   ENDCASE

   ::GoTo( aPos, lMark )

   RETURN .T.

/* ---------------------------------------------------------------------------------------------
   TextEdit()
   --------------------------------------------------------------------------------------------- */

// Edit or browse a text with marking, the clipboard and undo. Shift with a movement key marks
// text, Ctrl+C, Ctrl+X and Ctrl+V work with the clipboard, Ctrl+Z and Ctrl+Y take a change back
// and make it again, Ctrl+S ends and gives the edited text, Esc gives cString back. Lines do
// not wrap. With lEditMode .F. the text can be marked and copied but not changed
// TextEdit( [cString], [nTop], [nLeft], [nBottom], [nRight], [lEditMode], [nTabSize] ) --> cTextBuffer
FUNCTION TextEdit( cString, nTop, nLeft, nBottom, nRight, lEditMode, nTabSize )

   LOCAL oEdit
   LOCAL nCursor
   LOCAL nCode
   LOCAL nKey
   LOCAL bKey

   cString   := IIF( ValType( cString ) == "C" .OR. ValType( cString ) == "M", cString, "" )
   nTop      := IIF( ValType( nTop ) == "N" .AND. nTop >= 0, nTop, 0 )
   nLeft     := IIF( ValType( nLeft ) == "N" .AND. nLeft >= 0, nLeft, 0 )
   nBottom   := IIF( ValType( nBottom ) == "N" .AND. nBottom <= MaxRow(), nBottom, MaxRow() )
   nRight    := IIF( ValType( nRight ) == "N" .AND. nRight <= MaxCol(), nRight, MaxCol() )
   lEditMode := IIF( ValType( lEditMode ) == "L", lEditMode, .T. )
   nTabSize  := IIF( ValType( nTabSize ) == "N" .AND. nTabSize >= 1, Int( nTabSize ), 4 )

   IF nBottom < nTop .OR. nRight < nLeft
      RETURN cString
   ENDIF

   oEdit   := __TextEdit():New( cString, nTop, nLeft, nBottom, nRight, lEditMode, nTabSize )
   nCursor := SetCursor( SC_NORMAL )
   oEdit:Display()

   DO WHILE ! oEdit:finished
      nCode := Inkey( 0, INKEY_ALL + INKEY_EXT )
      nKey  := GtKeyStd( nCode )

      IF nKey < K_MINMOUSE .OR. nKey > K_MENU
         bKey := SetKey( nKey )
         IF bKey != NIL
            Eval( bKey, ProcName(), ProcLine(), "" )
            LOOP
         ENDIF
      ENDIF

      IF oEdit:OnKey( nCode )
         oEdit:Clamp()
         oEdit:Display()
      ENDIF
   ENDDO

   SetCursor( nCursor )
   SetLastKey( IIF( oEdit:saved, K_CTRL_S, oEdit:lastKey ) )

   IF ! oEdit:saved
      RETURN cString
   ENDIF

   RETURN oEdit:Text( { 1, 0, Len( oEdit:lines ), Len( ATail( oEdit:lines ) ) }, Eol( cString ) )

/* ---------------------------------------------------------------------------------------------
   Helpers
   --------------------------------------------------------------------------------------------- */

// The text with a line feed at the end of every line and without soft carriage returns
STATIC FUNCTION Normalize( cText )

   cText := StrTran( cText, Chr( 141 ) + LINE_FEED, "" )
   cText := StrTran( cText, Chr( 13 ) + LINE_FEED, LINE_FEED )

   RETURN StrTran( cText, Chr( 13 ), LINE_FEED )

// The lines of a text as an array, at least one line
STATIC FUNCTION Split( cText )

   LOCAL aLines := {}
   LOCAL nStart := 1
   LOCAL nAt    := At( LINE_FEED, cText )

   DO WHILE nAt > 0
      AAdd( aLines, SubStr( cText, nStart, nAt - nStart ) )
      nStart := nAt + 1
      nAt    := At( LINE_FEED, cText, nStart )
   ENDDO

   AAdd( aLines, SubStr( cText, nStart ) )

   RETURN aLines

STATIC FUNCTION IsBlank( cChar )

   RETURN cChar == " " .OR. cChar == TAB .OR. cChar == LINE_FEED

// The column of the screen, from 0, of the place after nIndex characters of a line
STATIC FUNCTION ScreenCol( cLine, nIndex, nTabSize )

   LOCAL cLeft := Left( cLine, nIndex )
   LOCAL nCol  := 0
   LOCAL nAt   := At( TAB, cLeft )

   DO WHILE nAt > 0
      nCol  += nAt - 1
      nCol  += nTabSize - nCol % nTabSize
      cLeft := SubStr( cLeft, nAt + 1 )
      nAt   := At( TAB, cLeft )
   ENDDO

   RETURN nCol + Len( cLeft )

// The number of characters of a line that end at or before the column nCol of the screen
STATIC FUNCTION IndexAt( cLine, nCol, nTabSize )

   LOCAL nIndex := 0
   LOCAL nAt    := 0
   LOCAL nWidth

   IF At( TAB, cLine ) == 0
      RETURN Min( nCol, Len( cLine ) )
   ENDIF

   DO WHILE nIndex < Len( cLine )
      nWidth := IIF( SubStr( cLine, nIndex + 1, 1 ) == TAB, nTabSize - nAt % nTabSize, 1 )
      IF nAt + nWidth > nCol
         EXIT
      ENDIF

      nAt += nWidth
      nIndex++
   ENDDO

   RETURN nIndex

// A line as it is shown: every tab becomes spaces up to the next tab stop
STATIC FUNCTION ShownLine( cLine, nTabSize )

   LOCAL cResult := ""
   LOCAL nAt     := At( TAB, cLine )

   DO WHILE nAt > 0
      cResult += Left( cLine, nAt - 1 )
      cResult += Space( nTabSize - Len( cResult ) % nTabSize )
      cLine   := SubStr( cLine, nAt + 1 )
      nAt     := At( TAB, cLine )
   ENDDO

   RETURN cResult + cLine

// The color number nIndex of SetColor(), "" when there is none
STATIC FUNCTION ColorPart( nIndex )

   LOCAL cColor := SetColor() + ","
   LOCAL i

   FOR i := 2 TO nIndex
      cColor := SubStr( cColor, At( ",", cColor ) + 1 )
   NEXT

   RETURN Left( cColor, Max( At( ",", cColor ) - 1, 0 ) )

// The letter "a" to "z" of a key pressed with Ctrl and without Alt, "" for another key. A code
// from 1 to 26 is a letter only when the key has no other meaning, so Ctrl+Up is not Ctrl+M
STATIC FUNCTION CtrlLetter( nCode, nKey, nFlags )

   LOCAL nValue := GtKeyVal( nCode )

   IF BitAnd( nFlags, KF_CTRL ) == 0 .OR. BitAnd( nFlags, KF_ALT ) != 0
      RETURN ""
   ENDIF

   IF nValue >= 1 .AND. nValue <= 26 .AND. nValue == nKey
      nValue += 96
   ELSEIF nValue >= 65 .AND. nValue <= 90
      nValue += 32
   ENDIF

   RETURN IIF( nValue >= 97 .AND. nValue <= 122, Chr( nValue ), "" )

// The KX_... key of a key code of inkey.ch, 0 for another key
STATIC FUNCTION KeyKx( nKey )

   LOCAL aKeys := { { K_UP, KX_UP }, { K_DOWN, KX_DOWN }, { K_LEFT, KX_LEFT }, { K_RIGHT, KX_RIGHT }, ;
                    { K_HOME, KX_HOME }, { K_END, KX_END }, { K_PGUP, KX_PGUP }, { K_PGDN, KX_PGDN }, ;
                    { K_INS, KX_INS }, { K_DEL, KX_DEL }, { K_BS, KX_BS }, { K_TAB, KX_TAB }, ;
                    { K_ENTER, KX_ENTER }, { K_ESC, KX_ESC }, { K_SH_TAB, KX_TAB }, { K_SH_BS, KX_BS }, ;
                    { K_CTRL_UP, KX_UP }, { K_CTRL_DOWN, KX_DOWN }, { K_CTRL_LEFT, KX_LEFT }, ;
                    { K_CTRL_RIGHT, KX_RIGHT }, { K_CTRL_HOME, KX_HOME }, { K_CTRL_END, KX_END }, ;
                    { K_CTRL_PGUP, KX_PGUP }, { K_CTRL_PGDN, KX_PGDN }, { K_CTRL_INS, KX_INS }, ;
                    { K_CTRL_DEL, KX_DEL }, { K_CTRL_BS, KX_BS } }
   LOCAL nAt   := AScan( aKeys, {| aKey | aKey[ 1 ] == nKey } )

   RETURN IIF( nAt > 0, aKeys[ nAt ][ 2 ], 0 )

// .T. for a key code of inkey.ch that means a key pressed with Ctrl
STATIC FUNCTION IsCtrlKey( nKey )

   RETURN AScan( { K_CTRL_UP, K_CTRL_DOWN, K_CTRL_LEFT, K_CTRL_RIGHT, K_CTRL_HOME, K_CTRL_END, K_CTRL_PGUP, K_CTRL_PGDN, K_CTRL_INS, K_CTRL_DEL, K_CTRL_BS }, nKey ) > 0

// The character a key types, "" for a key pressed with Ctrl alone or with Alt alone
STATIC FUNCTION KeyCharacter( nCode, nFlags )

   LOCAL lCtrl := BitAnd( nFlags, KF_CTRL ) != 0
   LOCAL lAlt  := BitAnd( nFlags, KF_ALT ) != 0

   IF ( lCtrl .AND. ! lAlt ) .OR. ( lAlt .AND. ! lCtrl )
      RETURN ""
   ENDIF

   RETURN GtKeyChar( nCode )
