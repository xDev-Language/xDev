/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: stdcmd.prg
 *
 */

#include "set.ch"

// Functions that the commands of std.ch call. A command cannot call a function of its own name:
// the call would be taken for the command again

// the screen kept by SAVE SCREEN without TO
STATIC s_cScreen

// List files on the console: the command DIR. With cFileSpec the files of the mask are listed with
// their size and date. Without it the database files are listed with the number of records and
// the date of the last update, each file is opened for a moment to read them. A mask without a
// path is looked for in the directory of SET DEFAULT
// __Dir( [cFileSpec] ) --> NIL
FUNCTION __Dir( cFileSpec )

   LOCAL lTables := ValType( cFileSpec ) != "C" .OR. Empty( cFileSpec )
   LOCAL cPath := ""
   LOCAL aFiles
   LOCAL cName
   LOCAL nPath
   LOCAL nArea
   LOCAL i

   IF lTables
      cFileSpec := "*.dbf"
   ENDIF

   nPath := Max( Max( RAt( "\", cFileSpec ), RAt( "/", cFileSpec ) ), RAt( ":", cFileSpec ) )

   IF nPath > 0
      cPath := Left( cFileSpec, nPath )
   ELSEIF ! Empty( Set( _SET_DEFAULT ) )
      cPath := Set( _SET_DEFAULT )
      IF ! ( Right( cPath, 1 ) $ "\/:" )
         cPath += PS()
      ENDIF
      cFileSpec := cPath + cFileSpec
   ENDIF

   aFiles := Directory( cFileSpec )

   FOR i := 1 TO Len( aFiles )
      cName := PadR( aFiles[ i ][ 1 ], Max( 15, Len( aFiles[ i ][ 1 ] ) ) )
      IF lTables
         nArea := Select()
         dbUseArea( .T., , cPath + aFiles[ i ][ 1 ], "__DIR", .T., .T. )
         QOut( cName, Str( LastRec(), 12 ), DToC( LUpdate() ) )
         dbCloseArea()
         dbSelectArea( nArea )
      ELSE
         QOut( cName, Str( aFiles[ i ][ 2 ], 12 ), DToC( aFiles[ i ][ 3 ] ) )
      ENDIF
   NEXT

   RETURN NIL

// Read a line of keyboard input: the command ACCEPT
// __Accept( [xPrompt] ) --> cString
FUNCTION __Accept( xPrompt )

   IF xPrompt == NIL
      RETURN Accept()
   ENDIF

   RETURN Accept( xPrompt )

// Stuff a string into the keyboard buffer, clearing any pending keystrokes: the command KEYBOARD.
// Without a string the buffer is only emptied: the command CLEAR TYPEAHEAD
// __Keyboard( [cString] ) --> NIL
FUNCTION __Keyboard( cString )

   Keyboard( cString )

   RETURN NIL

// Execute an operating system command: the commands RUN and !
// __Run( cCommand ) --> NIL
FUNCTION __Run( cCommand )

   Run( cCommand )

   RETURN NIL

// Show a file on the console and, with lPrint, on the printer too: the command TYPE. cToFile names
// a file that gets a copy of the text, a name without an extension gets ".txt". Both names without
// a directory get the directory of SET DEFAULT. A copy that fails raises error 2018 when there is
// no cFile, else error 2013
// __TypeFile( cFile, [lPrint], [cToFile] ) --> NIL
FUNCTION __TypeFile( cFile, lPrint, cToFile )

   LOCAL cSource
   LOCAL nName
   LOCAL nError

   TypeFile( cFile, ValType( lPrint ) == "L" .AND. lPrint )

   IF ValType( cToFile ) == "C" .AND. ! Empty( cToFile )
      // the extension is looked for in the last part of the name
      nName := Max( RAt( "\", cToFile ), RAt( "/", cToFile ) ) + 1
      IF At( ".", SubStr( cToFile, nName ) ) == 0
         cToFile += ".txt"
      ENDIF

      cSource := DefaultName( cFile )
      cToFile := DefaultName( cToFile )
      IF FileCopy( cSource, cToFile ) != 0
         nError := FError()
         IF FileExists( cSource )
            ThrowFile( 20, 2013, "Create error", cToFile, nError )
         ELSE
            ThrowFile( 21, 2018, "Open error", cSource, nError )
         ENDIF
      ENDIF
   ENDIF

   RETURN NIL

// A file name without a directory gets the directory of SET DEFAULT, as in TypeFile()
STATIC FUNCTION DefaultName( cFile )

   LOCAL cPath := Set( _SET_DEFAULT )

   IF "\" $ cFile .OR. "/" $ cFile .OR. ":" $ cFile .OR. Empty( cPath )
      RETURN cFile
   ENDIF

   IF ! ( Right( cPath, 1 ) $ "\/:" )
      cPath += PS()
   ENDIF

   RETURN cPath + cFile

// Raise the error of a file that __TypeFile() cannot open or create
STATIC FUNCTION ThrowFile( nGenCode, nSubCode, cDescription, cFile, nError )

   LOCAL oError := ErrorNew( "BASE", nGenCode, nSubCode, "__TYPEFILE", cDescription )

   oError:severity := 2
   oError:fileName := cFile
   oError:osCode := nError
   Throw( oError )

   RETURN NIL

// Wait for a keypress: the command WAIT
// __Wait( [xPrompt] ) --> cKey
FUNCTION __Wait( xPrompt )

   RETURN Wait( xPrompt )

// Keep the whole screen in the buffer of the runtime: the command SAVE SCREEN
// __XSaveScreen( ) --> NIL
FUNCTION __XSaveScreen()

   s_cScreen := SaveScreen( 0, 0, MaxRow(), MaxCol() )

   RETURN NIL

// Show the screen kept by __XSaveScreen() and empty the buffer: the command RESTORE SCREEN
// __XRestScreen( ) --> NIL
FUNCTION __XRestScreen()

   IF s_cScreen != NIL
      RestScreen( 0, 0, MaxRow(), MaxCol(), s_cScreen )
      s_cScreen := NIL
   ENDIF

   RETURN NIL
