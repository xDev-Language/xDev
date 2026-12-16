/*
 * $DOC$
 * $NAME$
 * DBEdit() test
 *
 * $ONELINER$
 * A program to try DBEdit() by hand, without and with a user function.
 *
 * $DESCRIPTION$
 * The program makes the file dbetest.dbf with 40 records, has two steps and checks nothing by itself. At the
 * end it erases the file.
 *
 * Step 1 calls DBEdit() with the window only: all the fields are columns and their names are the headings.
 * To try: the keys of the cursor, PgUp and PgDn, Ctrl+PgUp and Ctrl+PgDn, Home and End, Ctrl+Home and
 * Ctrl+End, Ctrl+Left and Ctrl+Right. Enter or Esc ends the step.
 *
 * Step 2 gives the columns, a user function, a picture, headings, a footing separator and a footing. The third
 * column is a code block, the fourth a field with its alias. The bottom row shows the mode, the column and the
 * record the user function got. Enter changes the field PAID of the current record and returns DE_CONT, so the
 * current row must show the new value. F5 adds a record and returns DE_REFRESH, so the new record must come
 * into the rows. Esc returns DE_ABORT. Up in the first record must show the mode "top" and Down in the last
 * one the mode "bottom".
 *
 * $EXAMPLES$
 * DBEdit
 *
 * $DOCEND$
 */

#include "inkey.ch"
#include "dbedit.ch"

REQUEST GTSDL3

PROCEDURE Main()

   LOCAL i

   GtSetTitle( "DBEdit() test" )
   SetMode( 25, 80 )
   SetColor( "W/N" )
   Scroll()

   dbCreate( "dbetest", { { "NUMBER", "N", 4, 0 }, { "NAME", "C", 20, 0 }, { "DAY", "D", 8, 0 }, { "PAID", "L", 1, 0 } } )
   dbUseArea( .T., NIL, "dbetest", "TRY", .F. )
   FOR i := 1 TO 40
      dbAppend()
      FieldPut( 1, i )
      FieldPut( 2, "Name " + LTrim( Str( i ) ) )
      FieldPut( 3, Date() + i )
      FieldPut( 4, i % 2 == 0 )
   NEXT

   dbGoTop()

   // Step 1: the window only
   DispOutAt( 0, 0, "1. All the fields. Enter or Esc ends" )
   DBEdit( 2, 5, 15, 60 )

   // Step 2: columns, a user function and the texts of the columns
   Scroll()
   dbGoTop()
   DispOutAt( 0, 0, "2. Enter changes Paid, F5 adds a record, Esc ends" )
   DBEdit( 2, 5, 15, 74, { "NUMBER", "NAME", {|| IIF( FieldGet( 4 ), "yes", "no " ) }, "TRY->DAY" }, {| nMode, nColumn | s_User( nMode, nColumn ) }, { "9999" }, { "No", "Name", "Paid", "Day" }, NIL, NIL, "─", { "", "", "", "footing" } )

   dbCloseArea()
   FErase( "dbetest.dbf" )

RETURN

// The user function of step 2: the mode, the column and the record in the bottom row
STATIC FUNCTION s_User( nMode, nColumn )

   LOCAL aModes := { "idle", "top", "bottom", "empty", "key" }

   DispOutAt( 24, 0, PadR( "Mode " + aModes[ nMode + 1 ] + ", column " + LTrim( Str( nColumn ) ) + ", record " + LTrim( Str( RecNo() ) ), 80 ), "N/W" )
   IF nMode == DE_EXCEPT
      DO CASE
      CASE LastKey() == K_ESC
         RETURN DE_ABORT
      CASE LastKey() == K_ENTER
         FieldPut( 4, ! FieldGet( 4 ) )
      CASE LastKey() == K_F5
         dbAppend()
         FieldPut( 1, RecNo() )
         FieldPut( 2, "New record" )
         RETURN DE_REFRESH
      ENDCASE
   ENDIF

RETURN DE_CONT
