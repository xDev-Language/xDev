/*
 * $DOC$
 * $NAME$
 * Commands of std.ch
 *
 * $ONELINER$
 * Tests the commands of std.ch that need no screen and no keyboard.
 *
 * $DESCRIPTION$
 * The program runs the commands and compares what they did with what is expected. Each check is one
 * line that ends with OK or ERROR. The checks are in sections: settings, variables, databases, files,
 * output and printer. A runtime error ends its section with a line that names the error, and the next
 * section starts. The printer is the file of SET PRINTER TO, no printer port is used. The files have
 * the names stdcmd1 to stdcmd11 and are removed at the end.
 *
 * Not tested here, because they need a screen or a keyboard: @ ... CLEAR, @ ... BOX, @ ... TO, CLS,
 * CLEAR, SAVE SCREEN, RESTORE SCREEN, @ ... PROMPT, MENU TO, KEYBOARD, WAIT, ACCEPT, @ ... GET, READ
 * and DIR. RUN, QUIT and CANCEL are not tested either.
 *
 * $EXAMPLES$
 * StdCommands
 *
 * $OUTPUT$
 * SET EXACT ON                              OK
 * SET EXACT OFF                             OK
 * SET WRAP ON                               OK
 * SET MESSAGE TO 23 CENTER                  OK
 * SET MESSAGE TO                            OK
 * SET DELIMITERS TO characters              OK
 * SET DELIMITERS TO DEFAULT                 OK
 * SET TYPEAHEAD TO 100                      OK
 * SET DECIMALS TO 4                         OK
 * SET MARGIN TO 6                           OK
 * SET MARGIN TO -3                          OK
 * SET DEVICE TO PRINTER                     OK
 * SET DEVICE TO SCREEN                      OK
 * STORE                                     OK
 * USE ... NEW ALIAS                         OK
 * APPEND BLANK and REPLACE                  OK
 * GO TOP and SKIP 2                         OK
 * SKIP -1                                   OK
 * GO BOTTOM                                 OK
 * COUNT                                     OK
 * COUNT FOR                                 OK
 * COUNT REST                                OK
 * COUNT NEXT 2                              OK
 * SUM                                       OK
 * SUM of two expressions                    OK
 * AVERAGE                                   OK
 * LOCATE                                    OK
 * CONTINUE finds                            OK
 * CONTINUE ends                             OK
 * DELETE RECORD 2                           OK
 * RECALL ALL                                OK
 * DELETE FOR and SET DELETED ON             OK
 * REPLACE ... ALL                           OK
 * INDEX ON: GO TOP                          OK
 * INDEX ON: GO BOTTOM                       OK
 * SEEK finds                                OK
 * SEEK misses                               OK
 * FIND                                      OK
 * SET ORDER TO 0                            OK
 * SET ORDER TO 1                            OK
 * CLOSE INDEXES                             OK
 * COPY TO ... FOR                           OK
 * SELECT alias                              OK
 * SELECT 2                                  OK
 * CLOSE                                     OK
 * SORT TO ... ON AGE /D                     OK
 * COPY STRUCTURE                            OK
 * APPEND FROM                               OK
 * ZAP                                       OK
 * LIST ... TO FILE: lines                   OK
 * LIST ... TO FILE: text                    OK
 * LIST ... TO PRINTER: SET PRINTER is back  OK
 * LIST ... TO PRINTER: lines                OK
 * PACK                                      OK
 * CLOSE ALL                                 OK
 * COPY FILE                                 OK
 * RENAME                                    OK
 * ERASE                                     OK
 * TYPE ... TO FILE                          OK
 * DELETE FILE                               OK
 * SET ALTERNATE: text of ? and ??           OK
 * CLOSE ALTERNATE                           OK
 * SET ALTERNATE TO ... ADDITIVE             OK
 * SET CONSOLE OFF keeps the setting         OK
 * @ SAY on the printer: PRow() and PCol()   OK
 * @ SAY PICTURE on the printer              OK
 * @ SAY above the printhead: new page       OK
 * EJECT                                     OK
 * SET MARGIN and @ SAY                      OK
 * SET PRINTER ON and ?                      OK
 * text of the printer file                  OK
 *
 * $DOCEND$
 */

#include "std.ch"

PROCEDURE Main()

   s_Remove()

   s_Section( "settings", {|| s_Settings() } )
   s_Section( "variables", {|| s_Variables() } )
   s_Section( "databases", {|| s_Databases() } )
   s_Section( "files", {|| s_Files() } )
   s_Section( "output", {|| s_Output() } )
   s_Section( "printer", {|| s_Printer() } )

   s_Remove()

RETURN

// SET commands, each is read back with Set()
STATIC PROCEDURE s_Settings()

   SET EXACT ON
   s_Check( "SET EXACT ON", Set( _SET_EXACT ), .T. )
   SET EXACT OFF
   s_Check( "SET EXACT OFF", Set( _SET_EXACT ), .F. )

   SET WRAP ON
   s_Check( "SET WRAP ON", Set( _SET_WRAP ), .T. )
   SET WRAP OFF

   SET MESSAGE TO 23 CENTER
   s_Check( "SET MESSAGE TO 23 CENTER", Set( _SET_MESSAGE ) == 23 .AND. Set( _SET_MCENTER ), .T. )
   SET MESSAGE TO
   s_Check( "SET MESSAGE TO", Set( _SET_MESSAGE ) == 0 .AND. ! Set( _SET_MCENTER ), .T. )

   SET DELIMITERS TO "[]"
   s_Check( "SET DELIMITERS TO characters", Set( _SET_DELIMCHARS ), "[]" )
   SET DELIMITERS TO DEFAULT
   s_Check( "SET DELIMITERS TO DEFAULT", Set( _SET_DELIMCHARS ), "::" )

   SET TYPEAHEAD TO 100
   s_Check( "SET TYPEAHEAD TO 100", Set( _SET_TYPEAHEAD ), 100 )
   SET TYPEAHEAD TO 50

   SET DECIMALS TO 4
   s_Check( "SET DECIMALS TO 4", Set( _SET_DECIMALS ), 4 )
   SET DECIMALS TO 2

   SET MARGIN TO 6
   s_Check( "SET MARGIN TO 6", Set( _SET_MARGIN ), 6 )
   SET MARGIN TO -3
   s_Check( "SET MARGIN TO -3", Set( _SET_MARGIN ), 0 )

   SET DEVICE TO PRINTER
   s_Check( "SET DEVICE TO PRINTER", Set( _SET_DEVICE ), "PRINTER" )
   SET DEVICE TO SCREEN
   s_Check( "SET DEVICE TO SCREEN", Set( _SET_DEVICE ), "SCREEN" )

RETURN

STATIC PROCEDURE s_Variables()

   LOCAL nFirst
   LOCAL nSecond
   LOCAL nThird

   STORE 7 TO nFirst, nSecond, nThird
   s_Check( "STORE", nFirst + nSecond + nThird, 21 )

RETURN

// The table stdcmd1 has four records: Jan 40 Lodz, Adam 30 Krakow, Ola 35 Lodz, Ewa 25 Gdansk
STATIC PROCEDURE s_Databases()

   LOCAL nCount
   LOCAL nSum
   LOCAL nSum2
   LOCAL nAverage
   LOCAL cText

   dbCreate( "stdcmd1", { { "NAME", "C", 10, 0 }, { "AGE", "N", 3, 0 }, { "CITY", "C", 10, 0 } } )

   USE stdcmd1 NEW ALIAS CMD EXCLUSIVE
   s_Check( "USE ... NEW ALIAS", Alias(), "CMD" )

   APPEND BLANK
   REPLACE NAME WITH "Jan", AGE WITH 40, CITY WITH "Lodz"
   APPEND BLANK
   REPLACE NAME WITH "Adam", AGE WITH 30, CITY WITH "Krakow"
   APPEND BLANK
   REPLACE NAME WITH "Ola", AGE WITH 35, CITY WITH "Lodz"
   APPEND BLANK
   REPLACE NAME WITH "Ewa", AGE WITH 25, CITY WITH "Gdansk"
   s_Check( "APPEND BLANK and REPLACE", LastRec() == 4 .AND. RTrim( CMD->NAME ) == "Ewa" .AND. CMD->AGE == 25, .T. )

   // The record pointer
   GO TOP
   SKIP 2
   s_Check( "GO TOP and SKIP 2", RecNo(), 3 )
   SKIP -1
   s_Check( "SKIP -1", RecNo(), 2 )
   GO BOTTOM
   s_Check( "GO BOTTOM", RecNo(), 4 )

   // Commands with a scope
   COUNT TO nCount
   s_Check( "COUNT", nCount, 4 )
   COUNT TO nCount FOR CMD->AGE > 28
   s_Check( "COUNT FOR", nCount, 3 )
   GO 2
   COUNT TO nCount REST
   s_Check( "COUNT REST", nCount, 3 )
   GO 2
   COUNT TO nCount NEXT 2
   s_Check( "COUNT NEXT 2", nCount, 2 )

   SUM CMD->AGE TO nSum
   s_Check( "SUM", nSum, 130 )
   SUM CMD->AGE, CMD->AGE * 2 TO nSum, nSum2
   s_Check( "SUM of two expressions", nSum == 130 .AND. nSum2 == 260, .T. )
   AVERAGE CMD->AGE TO nAverage
   s_Check( "AVERAGE", nAverage, 32.5 )

   LOCATE FOR RTrim( CMD->CITY ) == "Lodz"
   s_Check( "LOCATE", Found() .AND. RecNo() == 1, .T. )
   CONTINUE
   s_Check( "CONTINUE finds", Found() .AND. RecNo() == 3, .T. )
   CONTINUE
   s_Check( "CONTINUE ends", Found(), .F. )

   DELETE RECORD 2
   GO 2
   s_Check( "DELETE RECORD 2", Deleted(), .T. )
   RECALL ALL
   GO 2
   s_Check( "RECALL ALL", Deleted(), .F. )

   DELETE FOR CMD->AGE > 38
   SET DELETED ON
   COUNT TO nCount
   SET DELETED OFF
   RECALL ALL
   s_Check( "DELETE FOR and SET DELETED ON", nCount, 3 )

   REPLACE AGE WITH CMD->AGE + 1 ALL
   SUM CMD->AGE TO nSum
   REPLACE AGE WITH CMD->AGE - 1 ALL
   s_Check( "REPLACE ... ALL", nSum, 134 )

   // The index
   INDEX ON Upper( CMD->NAME ) TO stdcmd1
   GO TOP
   s_Check( "INDEX ON: GO TOP", RTrim( CMD->NAME ), "Adam" )
   GO BOTTOM
   s_Check( "INDEX ON: GO BOTTOM", RTrim( CMD->NAME ), "Ola" )
   SEEK "EWA"
   s_Check( "SEEK finds", Found() .AND. RecNo() == 4, .T. )
   SEEK "XX"
   s_Check( "SEEK misses", Found(), .F. )
   FIND JAN
   s_Check( "FIND", Found() .AND. RecNo() == 1, .T. )
   SET ORDER TO 0
   GO TOP
   s_Check( "SET ORDER TO 0", RecNo(), 1 )
   SET ORDER TO 1
   GO TOP
   s_Check( "SET ORDER TO 1", RecNo(), 2 )
   CLOSE INDEXES
   GO TOP
   s_Check( "CLOSE INDEXES", RecNo(), 1 )

   // Work areas
   COPY TO stdcmd2 FOR CMD->AGE > 28
   USE stdcmd2 NEW ALIAS CMD2 READONLY
   s_Check( "COPY TO ... FOR", LastRec(), 3 )
   SELECT CMD
   s_Check( "SELECT alias", Alias(), "CMD" )
   SELECT 2
   s_Check( "SELECT 2", Alias(), "CMD2" )
   CLOSE
   s_Check( "CLOSE", Select( "CMD2" ), 0 )
   SELECT CMD

   // Other files
   SORT TO stdcmd3 ON AGE /D
   s_Check( "SORT TO ... ON AGE /D", s_Table( "stdcmd3", {|| FieldGet( 2 ) } ), 40 )

   COPY STRUCTURE TO stdcmd4
   USE stdcmd4 NEW ALIAS CMD4 EXCLUSIVE
   s_Check( "COPY STRUCTURE", LastRec() == 0 .AND. FCount() == 3, .T. )
   APPEND FROM stdcmd2
   s_Check( "APPEND FROM", LastRec(), 3 )
   ZAP
   s_Check( "ZAP", LastRec(), 0 )
   USE
   SELECT CMD

   // LIST writes four lines, the screen is switched off for that time
   SET CONSOLE OFF
   LIST CMD->NAME, CMD->AGE OFF TO FILE stdcmd5
   SET CONSOLE ON
   cText := s_Text( "stdcmd5.txt" )
   s_Check( "LIST ... TO FILE: lines", s_Lines( cText ), 4 )
   s_Check( "LIST ... TO FILE: text", At( "Jan", cText ) > 0 .AND. At( "Ewa", cText ) > 0, .T. )

   SET PRINTER TO stdcmd6
   SET CONSOLE OFF
   LIST CMD->NAME OFF TO PRINTER
   SET CONSOLE ON
   s_Check( "LIST ... TO PRINTER: SET PRINTER is back", Set( _SET_PRINTER ), .F. )
   SET PRINTER TO
   cText := s_Text( "stdcmd6.prn" )
   s_Check( "LIST ... TO PRINTER: lines", s_Lines( cText ) == 4 .AND. At( "Ola", cText ) > 0, .T. )

   DELETE RECORD 4
   PACK
   s_Check( "PACK", LastRec(), 3 )

   CLOSE ALL
   s_Check( "CLOSE ALL", Select( "CMD" ), 0 )

RETURN

// The text file stdcmd5.txt of the section databases is copied, renamed and removed
STATIC PROCEDURE s_Files()

   COPY FILE stdcmd5.txt TO stdcmd7.txt
   s_Check( "COPY FILE", s_Text( "stdcmd7.txt" ) == s_Text( "stdcmd5.txt" ) .AND. FileExists( "stdcmd7.txt" ), .T. )

   RENAME stdcmd7.txt TO stdcmd8.txt
   s_Check( "RENAME", FileExists( "stdcmd8.txt" ) .AND. ! FileExists( "stdcmd7.txt" ), .T. )

   ERASE stdcmd8.txt
   s_Check( "ERASE", FileExists( "stdcmd8.txt" ), .F. )

   // The name of the copy has no extension, so it gets .txt
   SET CONSOLE OFF
   TYPE stdcmd5.txt TO FILE stdcmd9
   SET CONSOLE ON
   s_Check( "TYPE ... TO FILE", s_Text( "stdcmd9.txt" ) == s_Text( "stdcmd5.txt" ) .AND. FileExists( "stdcmd9.txt" ), .T. )

   DELETE FILE stdcmd9.txt
   s_Check( "DELETE FILE", FileExists( "stdcmd9.txt" ), .F. )

RETURN

// The text of ? and ?? goes to the file of SET ALTERNATE TO, the screen is switched off for that time
STATIC PROCEDURE s_Output()

   LOCAL lConsole

   SET ALTERNATE TO stdcmd10
   SET ALTERNATE ON
   SET CONSOLE OFF
   ? "alpha", 12
   ?? "beta"
   SET CONSOLE ON
   SET ALTERNATE OFF
   CLOSE ALTERNATE
   s_Check( "SET ALTERNATE: text of ? and ??", s_Text( "stdcmd10.txt" ), Chr( 10 ) + "alpha 12beta" )
   s_Check( "CLOSE ALTERNATE", Set( _SET_ALTFILE ), "" )

   SET ALTERNATE TO stdcmd10 ADDITIVE
   SET ALTERNATE ON
   SET CONSOLE OFF
   ?? "!"
   lConsole := Set( _SET_CONSOLE )
   SET CONSOLE ON
   SET ALTERNATE OFF
   SET ALTERNATE TO
   s_Check( "SET ALTERNATE TO ... ADDITIVE", s_Text( "stdcmd10.txt" ), Chr( 10 ) + "alpha 12beta!" )
   s_Check( "SET CONSOLE OFF keeps the setting", lConsole, .F. )

RETURN

// The printer is the file stdcmd11.prn. PRow() and PCol() follow what is printed
STATIC PROCEDURE s_Printer()

   LOCAL cPage := Chr( 12 )
   LOCAL cLine := Chr( 10 )
   LOCAL cExpected

   SET PRINTER TO stdcmd11
   SetPRC( 0, 0 )
   SET DEVICE TO PRINTER

   @ 2, 5 SAY "abc"
   s_Check( "@ SAY on the printer: PRow() and PCol()", PRow() == 2 .AND. PCol() == 8, .T. )
   cExpected := cLine + cLine + Space( 5 ) + "abc"

   @ 2, 10 SAY 7 PICTURE "999"
   s_Check( "@ SAY PICTURE on the printer", PRow() == 2 .AND. PCol() == 13, .T. )
   cExpected += Space( 2 ) + "  7"

   // Row 1 is above the printhead, so a new page starts
   @ 1, 0 SAY "top"
   s_Check( "@ SAY above the printhead: new page", PRow() == 1 .AND. PCol() == 3, .T. )
   cExpected += cPage + cLine + "top"

   EJECT
   s_Check( "EJECT", PRow() == 0 .AND. PCol() == 0, .T. )
   cExpected += cPage

   // The margin is added to the column
   SET MARGIN TO 4
   @ 0, 1 SAY "m"
   s_Check( "SET MARGIN and @ SAY", PRow() == 0 .AND. PCol() == 6, .T. )
   cExpected += Space( 5 ) + "m"
   SET DEVICE TO SCREEN

   // A line of ? on the printer starts with the margin
   SET PRINTER ON
   SET CONSOLE OFF
   ? "line"
   SET CONSOLE ON
   SET PRINTER OFF
   s_Check( "SET PRINTER ON and ?", PRow() == 1 .AND. PCol() == 8, .T. )
   cExpected += cLine + Space( 4 ) + "line"

   SET MARGIN TO
   SET PRINTER TO
   s_Check( "text of the printer file", s_Text( "stdcmd11.prn" ), cExpected )

RETURN

// Run a section. A runtime error ends the section: the output goes back to the screen, the tables
// are closed and a line names the error
STATIC PROCEDURE s_Section( cName, bSection )

   LOCAL oError
   LOCAL bError := ErrorBlock( {| oCaught | Break( oCaught ) } )

   BEGIN SEQUENCE
      Eval( bSection )
   RECOVER USING oError
      Set( _SET_CONSOLE, .T. )
      Set( _SET_ALTERNATE, .F. )
      Set( _SET_PRINTER, .F. )
      Set( _SET_DEVICE, "SCREEN" )
      Set( _SET_ALTFILE, "" )
      Set( _SET_PRINTFILE, "" )
      dbCloseAll()
      s_Check( "section " + cName + ": runtime error", .T., .F. )
      IF ValType( oError ) == "O"
         QOut( "   " + oError:description + ": " + oError:operation )
      ENDIF
   ENDSEQUENCE
   ErrorBlock( bError )

RETURN

// Open a table read-only in a new area, evaluate the block and close the table
STATIC FUNCTION s_Table( cFile, bAction )

   LOCAL nOld := Select()
   LOCAL xResult

   dbUseArea( .T., NIL, cFile, "CMDT", .T., .T. )
   xResult := Eval( bAction )
   dbCloseArea()
   dbSelectArea( nOld )

RETURN xResult

// The text of a file without the carriage returns
STATIC FUNCTION s_Text( cFile )

RETURN StrTran( MemoRead( cFile ), Chr( 13 ), "" )

// The number of lines of a text
STATIC FUNCTION s_Lines( cText )

RETURN Len( cText ) - Len( StrTran( cText, Chr( 10 ), "" ) )

// Remove the files of the test
STATIC PROCEDURE s_Remove()

   LOCAL i
   LOCAL cName

   FOR i := 1 TO 11
      cName := "stdcmd" + LTrim( Str( i ) )
      FErase( cName + ".dbf" )
      FErase( cName + ".ntx" )
      FErase( cName + ".txt" )
      FErase( cName + ".prn" )
   NEXT

RETURN

STATIC PROCEDURE s_Check( cTitle, xResult, xExpected )

   QOut( PadR( cTitle, 42 ) + IIF( ValType( xResult ) == ValType( xExpected ) .AND. xResult == xExpected, "OK", "ERROR" ) )

RETURN
