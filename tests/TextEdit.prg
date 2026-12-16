/*
 * $DOC$
 * $NAME$
 * TextEdit() test
 *
 * $ONELINER$
 * A program to try TextEdit(), its marking, the clipboard and undo by hand.
 *
 * $DESCRIPTION$
 * The program has four steps and checks nothing by itself.
 *
 * Step 1 edits a text of four lines in a window of 40 columns. One line is longer than the window, one has
 * a tab and one has letters of more than one byte. F2 is set with SetKey() and writes the time of the last
 * press in the top row, it must work while the editor waits for a key. Ctrl+S saves the text, Esc gives it up.
 * To try: Shift with the keys of the cursor, Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+Ins, Shift+Del,
 * Shift+Ins, Ctrl+Z, Ctrl+Y, Ctrl+Shift+Z, Ins, Ctrl+Del, Ctrl+Backspace, Tab, typing over a marked text,
 * Left and Right with a marked text, the long line scrolled left and right, a click, Shift+click, dragging,
 * a double click on a word and the wheel of the mouse.
 *
 * Step 2 shows what TextEdit() returned: LastKey(), whether the text was changed, its length, its number of
 * lines and the lines themselves. After Ctrl+S LastKey() is K_CTRL_S, after Esc it is K_ESC and the text is
 * the same as before.
 *
 * Step 3 shows the same text with lEditMode .F.: the keys that change it must do nothing, marking and
 * copying must work. Esc ends.
 *
 * Step 4 shows the clipboard. After a copy in step 3 it must have the marked text.
 *
 * $EXAMPLES$
 * TextEdit
 *
 * $DOCEND$
 */

#include "inkey.ch"

REQUEST GTSDL3

#define CRLF  Chr( 13 ) + Chr( 10 )

PROCEDURE Main()

   LOCAL cText := "The first line is longer than the window of the editor, so the text scrolls left and right." + CRLF + "Zażółć gęślą jaźń: letters of more than one byte." + CRLF + "One" + Chr( 9 ) + "tab between two words." + CRLF + "The last line."
   LOCAL cResult
   LOCAL nLast
   LOCAL nLines
   LOCAL i

   GtSetTitle( "TextEdit() test" )
   SetMode( 25, 80 )
   SetColor( "W/N,N/W" )
   Scroll()

   // Step 1: editing, with a SetKey() block on F2
   DispOutAt( 0, 0, "1. Edit. Ctrl+S save, Esc abort, F2 SetKey() block" )
   DispOutAt( 24, 0, "Shift+keys mark, Ctrl+C/X/V clipboard, Ctrl+Z/Y undo and redo, Ctrl+A all" )
   DispBox( 2, 9, 13, 50 )
   SetKey( K_F2, {|| DispOutAt( 1, 0, PadR( "F2 pressed at " + Time(), 40 ), "N/W" ) } )
   cResult := TextEdit( cText, 3, 10, 12, 49, .T., 4 )
   nLast   := LastKey()
   SetKey( K_F2, NIL )

   // Step 2: the text that came back
   nLines := MLCount( cResult, 254, 4, .F. )
   Scroll()
   DispOutAt( 0, 0, "2. LastKey(): " + LTrim( Str( nLast ) ) + IIF( nLast == K_ESC, " (Esc)", IIF( nLast == K_CTRL_S, " (Ctrl+S)", "" ) ) )
   DispOutAt( 1, 0, "Changed: " + IIF( cResult == cText, "no", "yes" ) + ", " + LTrim( Str( Len( cResult ) ) ) + " characters, " + LTrim( Str( nLines ) ) + " lines" )
   FOR i := 1 TO Min( nLines, 18 )
      DispOutAt( 3 + i, 0, MemoLine( cResult, 79, i, 4, .F. ), "N/W" )
   NEXT

   DispOutAt( 24, 0, "Press a key" )
   Inkey( 0 )

   // Step 3: the text is only shown
   Scroll()
   DispOutAt( 0, 0, "3. Browse only: mark with Shift, copy with Ctrl+C, Esc ends" )
   DispBox( 2, 9, 9, 50 )
   TextEdit( cResult, 3, 10, 8, 49, .F. )

   // Step 4: the clipboard
   Scroll()
   DispOutAt( 0, 0, "4. Clipboard: " + LTrim( Str( Len( GtGetClipboard() ) ) ) + " characters" )
   DispOutAt( 2, 0, Left( StrTran( StrTran( GtGetClipboard(), Chr( 13 ), "" ), Chr( 10 ), "|" ), 80 ), "N/W" )
   DispOutAt( 24, 0, "Press a key" )
   Inkey( 0 )

RETURN
