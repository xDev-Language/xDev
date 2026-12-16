/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: menusys.prg
 *
 */

#include "inkey.ch"
#include "setcurs.ch"

/* The row of the messages of MenuModal(), aMsg */
#define MSG_ROW     1
#define MSG_LEFT    2
#define MSG_RIGHT   3
#define MSG_COLOR   4
#define MSG_SCREEN  5

/* The cursor from before MenuModal(), aCursor. The block of an item runs with it */
#define CURSOR_ROW    1
#define CURSOR_COL    2
#define CURSOR_SHAPE  3

/* A place of the mouse in the open menus, the result of MenuHit() */
#define HIT_LEVEL  1
#define HIT_ITEM   2

/* ---------------------------------------------------------------------------------------------
   MenuModal(). aMenus holds the open menus: the top menu and the submenus opened from it, the
   last one takes the keys.
   --------------------------------------------------------------------------------------------- */

// Activate a top bar menu. It takes one menu event and returns the ID of the chosen item, 0 when
// the selected item of the top menu is disabled and -1 after Esc
// MenuModal( oTopBar, nSelection, [nMsgRow], [nMsgLeft], [nMsgRight], [cMsgColor], [GetList] ) --> nMenuItemID
FUNCTION MenuModal( oTopBar, nSelection, nMsgRow, nMsgLeft, nMsgRight, cMsgColor, GetList )

   LOCAL aMenus  := { oTopBar }
   LOCAL aCursor := { Row(), Col(), SetCursor( SC_NONE ) }
   LOCAL nReturn := 0
   LOCAL lDone   := .F.
   LOCAL aMsg
   LOCAL lLeftDown
   LOCAL lSubMenu
   LOCAL oMenu
   LOCAL oItem
   LOCAL aHit
   LOCAL nItem
   LOCAL nKey
   LOCAL bKey

   Unused( GetList )

   IF ValType( nMsgRow ) == "N" .AND. ValType( nMsgLeft ) == "N" .AND. ValType( nMsgRight ) == "N"
      IF ValType( cMsgColor ) != "C"
         cMsgColor := GetClrPair( SetColor(), 1 )
      ENDIF

      Scroll( nMsgRow, nMsgLeft, nMsgRow, nMsgRight )
      aMsg := { nMsgRow, nMsgLeft, nMsgRight, cMsgColor, SaveScreen( nMsgRow, nMsgLeft, nMsgRow, nMsgRight ) }
   ENDIF

   IF ValType( nSelection ) != "N"
      nSelection := 0
   ENDIF

   oTopBar:Select( nSelection )
   IF ! IsTopBar( oTopBar ) .AND. ! oTopBar:IsOpen()
      oTopBar:Open()
   ELSE
      oTopBar:Display()
   ENDIF

   // without a selected item the first key or click selects one
   DO WHILE nSelection <= 0 .AND. ! lDone
      nKey := Inkey( 0, INKEY_KEYBOARD + INKEY_LDOWN )
      IF nKey == K_LBUTTONDOWN .OR. nKey == K_LDBLCLK
         nSelection := oTopBar:HitTest( MRow(), MCol() )
      ELSE
         nSelection := oTopBar:GetAccel( nKey )
         IF nSelection == 0
            oItem := FindShortCut( oTopBar, nKey )
            IF oItem == NIL
               nSelection := 1
            ELSE
               nReturn := RunItem( oItem, aCursor )
               lDone   := .T.
            ENDIF
         ENDIF
      ENDIF
   ENDDO

   IF ! lDone
      oTopBar:Select( nSelection )
      oTopBar:Display()
      lDone     := ! oTopBar:GetItem( nSelection ):enabled
      lLeftDown := MLeftDown()
      ShowMessage( aMsg, oTopBar )
   ENDIF

   DO WHILE ! lDone
      oMenu := aMenus[ Len( aMenus ) ]
      nKey  := Inkey( 0, INKEY_ALL )
      bKey  := SetKey( nKey )

      DO CASE
      CASE bKey != NIL
         Eval( bKey, "", 0, "" )
      CASE nKey == K_MOUSEMOVE
         // a drag with the button down selects the item under the mouse
         aHit := IIF( lLeftDown, MenuHit( aMenus ), NIL )
         IF aHit != NIL
            IF aHit[ HIT_ITEM ] != aMenus[ aHit[ HIT_LEVEL ] ]:current
               PopTo( aMenus, aHit[ HIT_LEVEL ] )
               SelectItem( aMenus, aHit[ HIT_ITEM ] )
               ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
            ENDIF
         ENDIF
      CASE nKey == K_DOWN
         IF IsTopBar( oMenu )
            PushMenu( aMenus )
         ELSE
            nItem := oMenu:GetNext()
            oMenu:Select( IIF( nItem == 0, oMenu:GetFirst(), nItem ) )
            oMenu:Display()
         ENDIF

         ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
      CASE nKey == K_UP
         IF ! IsTopBar( oMenu )
            nItem := oMenu:GetPrev()
            oMenu:Select( IIF( nItem == 0, oMenu:GetLast(), nItem ) )
            oMenu:Display()
            ShowMessage( aMsg, oMenu )
         ENDIF
      CASE nKey == K_LEFT .OR. nKey == K_RIGHT
         // in a submenu of the top bar the neighbour item of the bar opens its own submenu
         lSubMenu := PopMenu( aMenus )
         oMenu    := aMenus[ Len( aMenus ) ]
         IF IsTopBar( oMenu )
            nItem := IIF( nKey == K_LEFT, oMenu:GetPrev(), oMenu:GetNext() )
            IF nItem == 0
               nItem := IIF( nKey == K_LEFT, oMenu:GetLast(), oMenu:GetFirst() )
            ENDIF

            oMenu:Select( nItem )
            oMenu:Display()
            IF lSubMenu
               PushMenu( aMenus )
            ENDIF
         ENDIF

         ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
      CASE nKey == K_ENTER
         IF ! PushMenu( aMenus )
            ShowMessage( aMsg, NIL )
            nReturn := Execute( aMenus, aCursor )
            lDone   := nReturn != 0
         ENDIF

         IF ! lDone
            ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
         ENDIF
      CASE nKey == K_ESC
         IF PopMenu( aMenus )
            aMenus[ Len( aMenus ) ]:Display()
            ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
         ELSE
            IF ! IsTopBar( oMenu )
               oMenu:Close()
            ENDIF

            nReturn := -1
            lDone   := .T.
         ENDIF
      CASE nKey == K_LBUTTONDOWN
         aHit := MenuHit( aMenus )
         IF aHit == NIL
            PopMenu( aMenus )
         ELSE
            // a click on the item of an upper menu that is already selected only closes its submenu
            lSubMenu := aHit[ HIT_LEVEL ] < Len( aMenus )
            PopTo( aMenus, aHit[ HIT_LEVEL ] )
            IF ! lSubMenu .OR. aHit[ HIT_ITEM ] != aMenus[ Len( aMenus ) ]:current
               SelectItem( aMenus, aHit[ HIT_ITEM ] )
            ENDIF

            ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
         ENDIF

         lLeftDown := .T.
      CASE nKey == K_LBUTTONUP
         // the button released over the selected item chooses it
         lLeftDown := .F.
         aHit      := MenuHit( aMenus )
         IF aHit != NIL
            IF aHit[ HIT_LEVEL ] == Len( aMenus ) .AND. aHit[ HIT_ITEM ] == oMenu:current
               ShowMessage( aMsg, NIL )
               nReturn := Execute( aMenus, aCursor )
               lDone   := nReturn != 0
            ENDIF
         ENDIF
      CASE oMenu:GetAccel( nKey ) != 0
         // the letter of an item of the current menu
         nItem := oMenu:GetAccel( nKey )
         IF oMenu:GetItem( nItem ):enabled
            nReturn := Choose( aMenus, nItem, aMsg, aCursor )
            lDone   := nReturn != 0
         ENDIF
      OTHERWISE
         oItem := FindShortCut( oTopBar, nKey )
         IF oItem != NIL
            // the shortcut key of an item anywhere in the menus
            nReturn := RunItem( oItem, aCursor )
            lDone   := nReturn != 0
         ELSE
            // the letter of an item of the top menu
            nItem := oTopBar:GetAccel( nKey )
            IF nItem != 0
               IF oTopBar:GetItem( nItem ):enabled
                  PopTo( aMenus, 1 )
                  nReturn := Choose( aMenus, nItem, aMsg, aCursor )
                  lDone   := nReturn != 0
               ENDIF
            ENDIF
         ENDIF
      ENDCASE
   ENDDO

   IF aMsg != NIL
      RestScreen( aMsg[ MSG_ROW ], aMsg[ MSG_LEFT ], aMsg[ MSG_ROW ], aMsg[ MSG_RIGHT ], aMsg[ MSG_SCREEN ] )
   ENDIF

   PopTo( aMenus, 1 )
   SetPos( aCursor[ CURSOR_ROW ], aCursor[ CURSOR_COL ] )
   SetCursor( aCursor[ CURSOR_SHAPE ] )

   RETURN nReturn

// Run the enabled item of oMenu or of its submenus that has the shortcut key nKey. READ calls it
// for the keys of its menu. nID passed by reference gets the ID of the item. The key 0 is the
// shortcut of no item
// IsShortCut( oMenu, nKey, [@nID] ) --> lFound
FUNCTION IsShortCut( oMenu, nKey, nID )

   LOCAL nCursor := SetCursor()
   LOCAL aCursor
   LOCAL oItem

   IF nKey == 0
      RETURN .F.
   ENDIF

   oItem := FindShortCut( oMenu, nKey )
   IF oItem == NIL
      RETURN .F.
   ENDIF

   // RunItem() hides the cursor after the block and the block may move it, here it stays as it was
   aCursor := { Row(), Col(), nCursor }
   nID     := RunItem( oItem, aCursor )
   SetPos( aCursor[ CURSOR_ROW ], aCursor[ CURSOR_COL ] )
   SetCursor( nCursor )

   RETURN .T.

// .T.: oMenu is a top bar, not a pop-up menu
STATIC FUNCTION IsTopBar( oMenu )

   RETURN oMenu:ClassName() == "TOPBARMENU"

// Open the submenu of the selected item of the current menu, with its first item selected.
// .F.: the item has no submenu
STATIC FUNCTION PushMenu( aMenus )

   LOCAL oMenu := aMenus[ Len( aMenus ) ]
   LOCAL oItem

   IF oMenu:current == 0
      RETURN .F.
   ENDIF

   oItem := oMenu:GetItem( oMenu:current )
   IF ! oItem:IsPopUp()
      RETURN .F.
   ENDIF

   oMenu := oItem:data
   AAdd( aMenus, oMenu )
   oMenu:Select( oMenu:GetFirst() )
   IF ! oMenu:IsOpen()
      oMenu:Open()
   ENDIF

   RETURN .T.

// Close the current submenu and go back to the menu above it. .F.: the current menu is the top menu
STATIC FUNCTION PopMenu( aMenus )

   LOCAL oMenu := aMenus[ Len( aMenus ) ]

   IF Len( aMenus ) == 1
      RETURN .F.
   ENDIF

   oMenu:Select( 0 )
   oMenu:Close()
   ASize( aMenus, Len( aMenus ) - 1 )

   RETURN .T.

// Close the submenus below the level nLevel, the top menu is the level 1
STATIC FUNCTION PopTo( aMenus, nLevel )

   DO WHILE Len( aMenus ) > nLevel
      PopMenu( aMenus )
   ENDDO

   RETURN NIL

// Select the item nItem of the current menu and open its submenu. .F.: the item has no submenu
STATIC FUNCTION SelectItem( aMenus, nItem )

   LOCAL oMenu := aMenus[ Len( aMenus ) ]

   oMenu:Select( nItem )
   oMenu:Display()

   RETURN PushMenu( aMenus )

// Select the item nItem of the current menu. Its submenu is opened, an item without a submenu is
// run. Returns the ID of the item that was run, 0 when none was
STATIC FUNCTION Choose( aMenus, nItem, aMsg, aCursor )

   LOCAL nReturn := 0

   IF ! SelectItem( aMenus, nItem )
      ShowMessage( aMsg, NIL )
      nReturn := Execute( aMenus, aCursor )
   ENDIF

   IF nReturn == 0
      ShowMessage( aMsg, aMenus[ Len( aMenus ) ] )
   ENDIF

   RETURN nReturn

// Run the selected item of the current menu and go back to the menu above it. Returns the ID of
// the item, 0 when the item is a submenu or no item is selected
STATIC FUNCTION Execute( aMenus, aCursor )

   LOCAL oMenu := aMenus[ Len( aMenus ) ]
   LOCAL oItem
   LOCAL nId

   IF oMenu:current == 0
      RETURN 0
   ENDIF

   oItem := oMenu:GetItem( oMenu:current )
   IF oItem:IsPopUp()
      RETURN 0
   ENDIF

   nId := RunItem( oItem, aCursor )
   IF ! PopMenu( aMenus )
      oMenu:Select( 0 )
   ENDIF

   RETURN nId

// Evaluate the block of oItem with the cursor from before MenuModal(). Returns the ID of the item
STATIC FUNCTION RunItem( oItem, aCursor )

   IF ValType( oItem:data ) == "B"
      SetPos( aCursor[ CURSOR_ROW ], aCursor[ CURSOR_COL ] )
      SetCursor( aCursor[ CURSOR_SHAPE ] )
      Eval( oItem:data, oItem )
      SetCursor( SC_NONE )
   ENDIF

   RETURN oItem:id

// The enabled item with the shortcut key nKey in oMenu or in its submenus, NIL when there is
// none. The item becomes the selected item of its menu
STATIC FUNCTION FindShortCut( oMenu, nKey )

   LOCAL oItem
   LOCAL oFound
   LOCAL i

   FOR i := 1 TO oMenu:itemCount
      oItem := oMenu:GetItem( i )
      IF oItem:enabled
         IF oItem:IsPopUp()
            oFound := FindShortCut( oItem:data, nKey )
            IF oFound != NIL
               RETURN oFound
            ENDIF
         ELSEIF oItem:shortcut == nKey
            oMenu:Select( i )
            RETURN oItem
         ENDIF
      ENDIF
   NEXT

   RETURN NIL

// The enabled item under the mouse in the open menus as { nLevel, nItem }, the deepest menu
// first. NIL: the mouse is on no item, or on a border or a separator
STATIC FUNCTION MenuHit( aMenus )

   LOCAL nLevel
   LOCAL nItem

   FOR nLevel := Len( aMenus ) TO 1 STEP -1
      nItem := aMenus[ nLevel ]:HitTest( MRow(), MCol() )
      IF nItem < 0
         RETURN NIL
      ENDIF

      IF nItem > 0
         IF aMenus[ nLevel ]:GetItem( nItem ):enabled
            RETURN { nLevel, nItem }
         ENDIF
      ENDIF
   NEXT

   RETURN NIL

// Erase the message row and show there the message of the selected item of oMenu. NIL as oMenu
// only erases the row
STATIC FUNCTION ShowMessage( aMsg, oMenu )

   LOCAL cMessage

   IF aMsg == NIL
      RETURN NIL
   ENDIF

   RestScreen( aMsg[ MSG_ROW ], aMsg[ MSG_LEFT ], aMsg[ MSG_ROW ], aMsg[ MSG_RIGHT ], aMsg[ MSG_SCREEN ] )
   IF oMenu != NIL
      IF oMenu:current != 0
         cMessage := oMenu:GetItem( oMenu:current ):message
         IF ! Empty( cMessage )
            DispOutAt( aMsg[ MSG_ROW ], aMsg[ MSG_LEFT ], PadC( cMessage, aMsg[ MSG_RIGHT ] - aMsg[ MSG_LEFT ] + 1 ), aMsg[ MSG_COLOR ] )
         ENDIF
      ENDIF
   ENDIF

   RETURN NIL
