/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: dbedit.prg
 *
 */

#include "inkey.ch"
#include "dbedit.ch"

// Browse records in a table layout. An element of acColumns is the name of a field, also as
// alias->field, or a code block that gives the value of the column. The user function is a code
// block. It gets the mode DE_... and the index of the current column and returns DE_...
// DBEdit( [nTop], [nLeft], [nBottom], [nRight], [acColumns], [bUserFunction],
//         [acColumnSayPictures | cColumnSayPicture], [acColumnHeaders | cColumnHeader],
//         [acHeadingSeparators | cHeadingSeparator], [acColumnSeparators | cColumnSeparator],
//         [acFootingSeparators | cFootingSeparator], [acColumnFootings | cColumnFooting] ) --> NIL
FUNCTION DBEdit( nTop, nLeft, nBottom, nRight, acColumns, bUserFunction, xPictures, xHeaders, xHeadSeps, xColSeps, ;
                 xFootSeps, xFootings )

   LOCAL bUser := IIF( ValType( bUserFunction ) == "B", bUserFunction, NIL )
   LOCAL oBrowse
   LOCAL nAction
   LOCAL nMode
   LOCAL nKey
   LOCAL bKey
   LOCAL i

   nTop    := IIF( ValType( nTop ) == "N", nTop, 0 )
   nLeft   := IIF( ValType( nLeft ) == "N", nLeft, 0 )
   nBottom := IIF( ValType( nBottom ) == "N", nBottom, MaxRow() )
   nRight  := IIF( ValType( nRight ) == "N", nRight, MaxCol() )

   IF ValType( acColumns ) != "A"
      acColumns := Array( FCount() )
      FOR i := 1 TO Len( acColumns )
         acColumns[ i ] := FieldName( i )
      NEXT
   ENDIF

   oBrowse := TBrowseDB( nTop, nLeft, nBottom, nRight )
   FOR i := 1 TO Len( acColumns )
      oBrowse:AddColumn( NewColumn( acColumns[ i ], i, xPictures, xHeaders, xHeadSeps, xColSeps, xFootSeps, xFootings ) )
   NEXT

   DO WHILE .T.
      // a key that waits is taken before the rows are drawn to the end
      nKey := Inkey()
      DO WHILE nKey == 0 .AND. ! oBrowse:Stabilize()
         nKey := Inkey()
      ENDDO

      IF nKey == 0
         // the rows are drawn and no key waits: one call of the user function, then a key
         IF bUser != NIL
            DO CASE
            CASE LastRec() == 0 .OR. ( Bof() .AND. Eof() )
               nMode := DE_EMPTY
            CASE oBrowse:hitTop
               nMode := DE_HITTOP
            CASE oBrowse:hitBottom
               nMode := DE_HITBOTTOM
            OTHERWISE
               nMode := DE_IDLE
            ENDCASE

            nAction := UserCall( bUser, nMode, oBrowse:colPos )
            IF nAction == DE_ABORT
               EXIT
            ELSEIF nAction == DE_REFRESH
               oBrowse:RefreshAll()
               LOOP
            ENDIF
         ENDIF

         nKey := Inkey( 0 )
      ENDIF

      bKey := SetKey( nKey )
      IF bKey != NIL
         Eval( bKey, "", 0, "" )
         LOOP
      ENDIF

      DO CASE
      CASE nKey == K_DOWN
         oBrowse:Down()
      CASE nKey == K_UP
         oBrowse:Up()
      CASE nKey == K_PGDN
         oBrowse:PageDown()
      CASE nKey == K_PGUP
         oBrowse:PageUp()
      CASE nKey == K_CTRL_PGUP
         oBrowse:GoTop()
      CASE nKey == K_CTRL_PGDN
         oBrowse:GoBottom()
      CASE nKey == K_RIGHT
         oBrowse:Right()
      CASE nKey == K_LEFT
         oBrowse:Left()
      CASE nKey == K_HOME
         oBrowse:Home()
      CASE nKey == K_END
         oBrowse:End()
      CASE nKey == K_CTRL_LEFT
         oBrowse:PanLeft()
      CASE nKey == K_CTRL_RIGHT
         oBrowse:PanRight()
      CASE nKey == K_CTRL_HOME
         oBrowse:PanHome()
      CASE nKey == K_CTRL_END
         oBrowse:PanEnd()
      CASE bUser == NIL
         IF nKey == K_ENTER .OR. nKey == K_ESC .OR. nKey == K_CLOSE
            EXIT
         ENDIF
      OTHERWISE
         // a key exception: the record of the current row is the current record
         oBrowse:ForceStable()
         nAction := UserCall( bUser, DE_EXCEPT, oBrowse:colPos )
         IF nAction == DE_ABORT
            EXIT
         ELSEIF nAction == DE_REFRESH
            oBrowse:RefreshAll()
         ELSE
            oBrowse:RefreshCurrent()
         ENDIF
      ENDCASE
   ENDDO

   RETURN NIL

// Call the user function. A result that is not a number continues DBEdit()
STATIC FUNCTION UserCall( bUser, nMode, nColumn )

   LOCAL xResult := Eval( bUser, nMode, nColumn )

   RETURN IIF( ValType( xResult ) == "N", xResult, DE_CONT )

// The column nIndex of DBEdit() for xColumn, the name of a field or a code block
STATIC FUNCTION NewColumn( xColumn, nIndex, xPictures, xHeaders, xHeadSeps, xColSeps, xFootSeps, xFootings )

   LOCAL oColumn
   LOCAL xValue
   LOCAL nAlias

   IF ValType( xColumn ) == "B"
      oColumn := TBColumnNew( "", xColumn )
   ELSE
      nAlias := At( "->", xColumn )
      IF nAlias > 0
         oColumn := TBColumnNew( xColumn, FieldWBlock( AllTrim( SubStr( xColumn, nAlias + 2 ) ), Select( AllTrim( Left( xColumn, nAlias - 1 ) ) ) ) )
      ELSE
         oColumn := TBColumnNew( xColumn, FieldBlock( AllTrim( xColumn ) ) )
      ENDIF
   ENDIF

   xValue := Pick( xHeaders, nIndex, NIL )
   IF xValue != NIL
      oColumn:heading := xValue
   ENDIF

   xValue := Pick( xPictures, nIndex, NIL )
   IF xValue != NIL
      oColumn:picture := xValue
   ENDIF

   xValue := Pick( xFootings, nIndex, NIL )
   IF xValue != NIL
      oColumn:footing := xValue
   ENDIF

   xValue := Pick( xFootSeps, nIndex, NIL )
   IF xValue != NIL
      oColumn:footSep := xValue
   ENDIF

   oColumn:headSep := Pick( xHeadSeps, nIndex, "═╤═" )
   oColumn:colSep  := Pick( xColSeps, nIndex, " │ " )

   RETURN oColumn

// The text of the column nIndex from xValue, an array with a text for each column or one text for
// all the columns. xDefault when there is none
STATIC FUNCTION Pick( xValue, nIndex, xDefault )

   IF ValType( xValue ) == "C"
      RETURN xValue
   ENDIF

   IF ValType( xValue ) == "A" .AND. nIndex <= Len( xValue ) .AND. ValType( xValue[ nIndex ] ) == "C"
      RETURN xValue[ nIndex ]
   ENDIF

   RETURN xDefault
