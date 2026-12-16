/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: dblist.prg
 *
 */

#include "set.ch"

// List records to the console: the commands LIST and DISPLAY. abList holds code blocks, each of
// them gives one value of a line. A line starts with the record number unless lOff is set, and a
// deleted record has "*" after the number. Without lAll and without a scope only the current
// record is listed. cToFile names a text file that gets the same lines. A name without an
// extension gets ".txt", a file that cannot be created raises error 2013. With lToPrint the lines
// go to the printer too, as with SET PRINTER ON
// __dbList( [lOff], [abList], [lAll], [bFor], [bWhile], [nNext], [nRecord], [lRest], [lToPrint],
//           [cToFile] ) --> NIL
FUNCTION __dbList( lOff, abList, lAll, bFor, bWhile, nNext, nRecord, lRest, lToPrint, cToFile )

   LOCAL lNumbers := ! IsTrue( lOff )
   LOCAL nHandle := -1
   LOCAL lPrinter := .T.
   LOCAL lBreak := .F.
   LOCAL xBreak

   IF ValType( abList ) != "A"
      abList := {}
   ENDIF

   IF ! IsTrue( lAll ) .AND. ! IsTrue( lRest ) .AND. bFor == NIL .AND. bWhile == NIL .AND. ;
      nNext == NIL .AND. nRecord == NIL
      nNext := 1
   ENDIF

   IF ValType( cToFile ) == "C" .AND. ! Empty( cToFile )
      nHandle := ListCreate( ListFile( cToFile ) )
   ENDIF

   IF IsTrue( lToPrint )
      lPrinter := Set( _SET_PRINTER, .T. )
   ENDIF

   // A BREAK from a block, also one of ErrorBlock(), waits until the printer and the file are done
   BEGIN SEQUENCE
      dbEval( {|| ListLine( abList, lNumbers, nHandle ) }, bFor, bWhile, nNext, nRecord, lRest )
   RECOVER USING xBreak
      lBreak := .T.
   ENDSEQUENCE

   IF ! lPrinter
      Set( _SET_PRINTER, .F. )
   ENDIF

   IF nHandle != -1
      FClose( nHandle )
   ENDIF

   IF lBreak
      Break( xBreak )
   ENDIF

   RETURN NIL

STATIC FUNCTION IsTrue( xValue )

   RETURN ValType( xValue ) == "L" .AND. xValue

// The file name with ".txt" when its last part has no dot. A name without a directory gets the
// directory of SET DEFAULT, as in SET ALTERNATE TO
STATIC FUNCTION ListFile( cFile )

   LOCAL cPath := Set( _SET_DEFAULT )
   LOCAL nName := Max( RAt( "\", cFile ), RAt( "/", cFile ) ) + 1

   IF At( ".", SubStr( cFile, nName ) ) == 0
      cFile += ".txt"
   ENDIF

   IF nName == 1 .AND. ! ( ":" $ cFile ) .AND. ! Empty( cPath )
      IF ! ( Right( cPath, 1 ) $ "\/:" )
         cPath += PS()
      ENDIF
      cFile := cPath + cFile
   ENDIF

   RETURN cFile

// Create the file of the list and return its handle
STATIC FUNCTION ListCreate( cFile )

   LOCAL nHandle := FCreate( cFile )
   LOCAL nError := FError()
   LOCAL oError

   IF nHandle == -1
      oError := ErrorNew( "BASE", 20, 2013, "__DBLIST", "Create error" )
      oError:severity := 2
      oError:fileName := cFile
      oError:osCode := nError
      Throw( oError )
   ENDIF

   RETURN nHandle

// The line of the current record goes to the console and to the file
STATIC FUNCTION ListLine( abList, lNumbers, nHandle )

   LOCAL cLine := ""
   LOCAL i

   IF lNumbers
      cLine := Str( RecNo(), 7 ) + IIF( Deleted(), "*", " " )
   ENDIF

   FOR i := 1 TO Len( abList )
      IF i > 1 .OR. lNumbers
         cLine += " "
      ENDIF
      cLine += ListText( Eval( abList[ i ] ) )
   NEXT

   QOut( cLine )

   IF nHandle != -1
      FWrite( nHandle, cLine + OsNewLine() )
   ENDIF

   RETURN NIL

// A value as the text of a column
STATIC FUNCTION ListText( xValue )

   LOCAL cType := ValType( xValue )
   LOCAL cText := ""

   DO CASE
   CASE cType == "C" .OR. cType == "M"
      cText := xValue
   CASE cType == "N"
      cText := Str( xValue )
   CASE cType == "D"
      cText := DToC( xValue )
   CASE cType == "L"
      cText := IIF( xValue, ".T.", ".F." )
   CASE cType == "U"
      cText := "NIL"
   ENDCASE

   RETURN cText
