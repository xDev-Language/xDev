/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: menuto.prg
 *
 */

#include "inkey.ch"
#include "set.ch"

// the places of a menu item in the list of items
#define ITEM_ROW        1
#define ITEM_COL        2
#define ITEM_PROMPT     3
#define ITEM_MESSAGE    4

// the items painted by @ ... PROMPT that wait for MENU TO
STATIC s_aItems

// Paint a menu item and keep it for MENU TO: the command @ ... PROMPT. MENU TO shows the message
// of the highlighted item in the row of SET MESSAGE
// __AtPrompt( nRow, nCol, cPrompt, [cMessage] ) --> NIL
FUNCTION __AtPrompt( nRow, nCol, cPrompt, cMessage )

   IF s_aItems == NIL
      s_aItems := {}
   ENDIF

   AAdd( s_aItems, { nRow, nCol, cPrompt, cMessage } )
   DispOutAt( nRow, nCol, cPrompt )

   RETURN NIL

// Let the user choose one of the items painted by @ ... PROMPT: the command MENU TO. bVariable
// gives the value of the variable of the command, it is the item highlighted first. cVariable is
// the name of the variable for a SET KEY procedure. The arrows, Home and End move the highlight,
// Enter, PgUp, PgDn and the first letter of an item choose, Esc gives 0. With SET WRAP ON the
// highlight goes from the last item to the first and back. The items are forgotten when the menu
// starts, so a menu of a SET KEY procedure has its own items
// __MenuTo( bVariable, cVariable ) --> nChoice
FUNCTION __MenuTo( bVariable, cVariable )

   LOCAL aItems := IIF( s_aItems == NIL, {}, s_aItems )
   LOCAL nCount := Len( aItems )
   LOCAL nChoice := Eval( bVariable )
   LOCAL nNew
   LOCAL nKey
   LOCAL bKey
   LOCAL lDone := .F.

   s_aItems := NIL

   IF nCount == 0
      RETURN 0
   ENDIF

   IF ValType( nChoice ) != "N" .OR. nChoice < 1 .OR. nChoice > nCount
      nChoice := 1
   ENDIF
   nChoice := Int( nChoice )

   DO WHILE ! lDone
      ShowItem( aItems[ nChoice ], .T. )
      nKey := Inkey( 0 )
      nNew := nChoice
      bKey := SetKey( nKey )

      DO CASE
      CASE bKey != NIL
         // as in READ: the procedure is "" and the line 0
         Eval( bKey, "", 0, Upper( cVariable ) )
      CASE nKey == K_ESC
         nNew := 0
         lDone := .T.
      CASE nKey == K_ENTER .OR. nKey == K_PGUP .OR. nKey == K_PGDN
         lDone := .T.
      CASE nKey == K_UP .OR. nKey == K_LEFT
         nNew := IIF( nChoice > 1, nChoice - 1, IIF( Set( _SET_WRAP ), nCount, 1 ) )
      CASE nKey == K_DOWN .OR. nKey == K_RIGHT
         nNew := IIF( nChoice < nCount, nChoice + 1, IIF( Set( _SET_WRAP ), 1, nCount ) )
      CASE nKey == K_HOME
         nNew := 1
      CASE nKey == K_END
         nNew := nCount
      CASE FirstLetter( aItems, nKey ) > 0
         nNew := FirstLetter( aItems, nKey )
         lDone := .T.
      ENDCASE

      IF nNew != nChoice
         ShowItem( aItems[ nChoice ], .F. )
         IF nNew > 0
            ShowItem( aItems[ nNew ], .T. )
         ENDIF
         nChoice := nNew
      ENDIF
   ENDDO

   RETURN nChoice

// An item in the standard color or, highlighted, in the enhanced color and with its message. With
// SET INTENSITY OFF the highlighted item keeps the standard color. The cursor stays at the item
STATIC FUNCTION ShowItem( aItem, lHighlight )

   LOCAL lEnhanced := lHighlight .AND. Set( _SET_INTENSITY )

   IF lHighlight
      ShowMessage( aItem[ ITEM_MESSAGE ] )
   ENDIF

   IF lEnhanced
      ColorSelect( 1 )
   ENDIF

   DispOutAt( aItem[ ITEM_ROW ], aItem[ ITEM_COL ], aItem[ ITEM_PROMPT ] )

   IF lEnhanced
      ColorSelect( 0 )
   ENDIF

   SetPos( aItem[ ITEM_ROW ], aItem[ ITEM_COL ] )

   RETURN NIL

// The message of an item in the row of SET MESSAGE, in the middle of the row with CENTER. The row
// is cleared first. Row 0 means that messages are not shown
STATIC FUNCTION ShowMessage( cMessage )

   LOCAL nRow := Set( _SET_MESSAGE )
   LOCAL nCol := 0

   IF nRow > 0
      Scroll( nRow, 0, nRow, MaxCol() )
      IF ValType( cMessage ) == "C"
         IF Set( _SET_MCENTER )
            nCol := Max( Int( ( MaxCol() + 1 - Len( cMessage ) ) / 2 ), 0 )
         ENDIF
         DispOutAt( nRow, nCol, cMessage )
      ENDIF
   ENDIF

   RETURN NIL

// The first item that starts with the character of the key, letter case ignored, 0 when none
STATIC FUNCTION FirstLetter( aItems, nKey )

   LOCAL cKey
   LOCAL i

   IF nKey < 33 .OR. nKey == 127
      RETURN 0
   ENDIF

   cKey := Upper( Chr( nKey ) )

   FOR i := 1 TO Len( aItems )
      IF Upper( Left( LTrim( aItems[ i ][ ITEM_PROMPT ] ), 1 ) ) == cKey
         RETURN i
      ENDIF
   NEXT

   RETURN 0
