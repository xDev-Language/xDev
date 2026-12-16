/*
 * $DOC$
 * $NAME$
 * MemoEdit() test
 *
 * $ONELINER$
 * A program to try MemoEdit(), HardCR(), MemoTran(), MemoLine() and MLCount() by hand.
 *
 * $DESCRIPTION$
 * The program has four steps and checks nothing by itself.
 *
 * Step 1 edits a text of three paragraphs in a window of 40 columns with a user function. The bottom row shows
 * the line and the column of the cursor after every key. F2 turns word wrap off and on, Ctrl+W saves the text
 * and Esc gives it up. To try: the keys of the cursor, Ctrl+Left and Ctrl+Right, Home and End, PgUp and PgDn,
 * Ins, Enter, Del, Backspace, Tab, Ctrl+Y and Ctrl+T, and letters of more than one byte.
 *
 * Step 2 shows the text MemoEdit() returned: its length, the number of soft carriage returns, the text after
 * MemoTran() and its lines from MemoLine(). The lines must be the same as the lines of the editor in step 1.
 * The number of lines of HardCR() without word wrap must be the same as MLCount() with word wrap.
 *
 * Step 3 shows the same text without editing: Up and Down scroll the text, Esc ends.
 *
 * Step 4 gives .F. as the user function: the text is shown and MemoEdit() returns at once.
 *
 * $EXAMPLES$
 * MemoEdit
 *
 * $DOCEND$
 */

#include "inkey.ch"
#include "memoedit.ch"

REQUEST GTSDL3

#define CRLF     Chr( 13 ) + Chr( 10 )
#define SOFT_CR  Chr( 141 ) + Chr( 10 )

PROCEDURE Main()

   LOCAL cText := "The first paragraph is long enough to be broken into several lines of the window, so the editor puts soft carriage returns into it." + CRLF + "Zażółć gęślą jaźń: the second paragraph has characters of more than one byte." + CRLF + "One" + Chr( 9 ) + "tab and the last paragraph."
   LOCAL cResult
   LOCAL nSoft
   LOCAL i

   GtSetTitle( "MemoEdit() test" )
   SetMode( 25, 80 )
   SetColor( "W/N" )
   Scroll()

   // Step 1: editing with a user function
   DispOutAt( 0, 0, "1. Edit. F2 word wrap, Ctrl+W save, Esc abort" )
   DispBox( 2, 9, 13, 50 )
   cResult := MemoEdit( cText, 3, 10, 12, 49, .T., {| nMode, nLine, nCol | s_User( nMode, nLine, nCol ) } )

   // Step 2: the text that came back
   nSoft := Int( ( Len( cResult ) - Len( StrTran( cResult, SOFT_CR, "" ) ) ) / 2 )
   Scroll()
   DispOutAt( 0, 0, "2. Result: " + LTrim( Str( Len( cResult ) ) ) + " characters, " + LTrim( Str( nSoft ) ) + " soft carriage returns" )
   DispOutAt( 1, 0, "MLCount(): " + LTrim( Str( MLCount( cResult, 39 ) ) ) + ", lines of HardCR(): " + LTrim( Str( MLCount( HardCR( cResult ), 254, 4, .F. ) ) ) )
   DispOutAt( 2, 0, "MemoTran(): " + Left( MemoTran( cResult ), 66 ) )
   FOR i := 1 TO Min( MLCount( cResult, 39 ), 18 )
      DispOutAt( 3 + i, 10, MemoLine( cResult, 39, i ), "N/W" )
   NEXT

   DispOutAt( 24, 0, "Press a key" )
   Inkey( 0 )

   // Step 3: the text is only shown
   Scroll()
   DispOutAt( 0, 0, "3. Browse only: Up and Down scroll the text, Esc ends" )
   DispBox( 2, 9, 9, 50 )
   MemoEdit( cResult, 3, 10, 8, 49, .F. )

   // Step 4: .F. as the user function
   DispOutAt( 11, 0, "4. Shown without waiting for a key:" )
   DispBox( 12, 9, 18, 50 )
   MemoEdit( cResult, 13, 10, 17, 49, .F., .F. )
   DispOutAt( 24, 0, "Press a key" )
   Inkey( 0 )

RETURN

// The user function of step 1: the place of the cursor in the bottom row, F2 for word wrap
STATIC FUNCTION s_User( nMode, nLine, nCol )

   DO CASE
   CASE nMode == ME_IDLE
      DispOutAt( 24, 0, PadR( "Line " + LTrim( Str( nLine ) ) + ", column " + LTrim( Str( nCol ) ) + IIF( ReadInsert(), ", insert", ", overstrike" ), 80 ), "N/W" )
   CASE nMode == ME_INIT
      RETURN ME_DEFAULT
   CASE LastKey() == K_F2
      RETURN ME_TOGGLEWRAP
   ENDCASE

RETURN ME_DEFAULT
