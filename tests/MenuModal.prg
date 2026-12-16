/*
 * $DOC$
 * $NAME$
 * MenuModal() test
 *
 * $ONELINER$
 * A program to try MenuModal() by hand, with the keys and with the mouse.
 *
 * $DESCRIPTION$
 * The program shows a top bar with the menus File, Edit and Help and checks nothing by itself. MenuModal() is
 * called in a loop until the item Exit is chosen. Row 10 shows what MenuModal() returned last and row 11 the
 * last item whose block ran. The bottom row is the row of the messages of the items.
 *
 * To try with the keys: Left and Right go round the top bar, also with a submenu open. Down and Enter open a
 * submenu, Up and Down go round it and pass the separator and the disabled item Paste. Enter on Recent opens
 * a submenu of the second level. Esc closes one level, Esc on the top bar returns -1. The letters of the
 * items work in the current menu, Alt and a letter in the top bar. F2 is the shortcut key of Save and Alt+X
 * of Exit, they work from any place of the menus.
 *
 * To try with the mouse: a click on an item of the top bar opens its submenu, a second click on it closes
 * the submenu. A click on an item of a submenu chooses it. A drag with the button down selects the items
 * under the mouse. A click outside the menus closes a submenu.
 *
 * $EXAMPLES$
 * MenuModal
 *
 * $DOCEND$
 */

#include "inkey.ch"
#include "button.ch"

REQUEST GTSDL3

/* The ID of the item that ends the program */
#define ID_EXIT  19

// The last item whose block ran
STATIC s_cLast

PROCEDURE Main()

   LOCAL oBar    := TopBar( 0, 0, 79 )
   LOCAL oFile   := PopUp()
   LOCAL oRecent := PopUp()
   LOCAL oEdit   := PopUp()
   LOCAL nId     := 0

   s_cLast := ""

   GtSetTitle( "MenuModal() test" )
   SetMode( 25, 80 )
   SetColor( "W/N" )
   Scroll()

   oRecent:addItem( MenuItem( "&First.prg", {|| s_Ran( "First.prg" ) }, 0, "Opens the first file", 111 ) )
   oRecent:addItem( MenuItem( "&Second.prg", {|| s_Ran( "Second.prg" ) }, 0, "Opens the second file", 112 ) )

   oFile:addItem( MenuItem( "&Open", {|| s_Ran( "Open" ) }, 0, "Opens a file", 11 ) )
   oFile:addItem( MenuItem( "&Save   F2", {|| s_Ran( "Save" ) }, K_F2, "Saves the file", 12 ) )
   oFile:addItem( MenuItem( "&Recent", oRecent, 0, "The files opened last", 13 ) )
   oFile:addItem( MenuItem( MENU_SEPARATOR ) )
   oFile:addItem( MenuItem( "E&xit   Alt+X", {|| s_Ran( "Exit" ) }, K_ALT_X, "Ends the program", ID_EXIT ) )

   oEdit:addItem( MenuItem( "&Copy", {|| s_Ran( "Copy" ) }, 0, "Copies the text", 21 ) )
   oEdit:addItem( MenuItem( "&Paste", {|| s_Ran( "Paste" ) }, 0, "This item is disabled", 22 ) )
   oEdit:getItem( 2 ):enabled := .F.

   oBar:addItem( MenuItem( "&File", oFile, 0, "The menu of the files", 1 ) )
   oBar:addItem( MenuItem( "&Edit", oEdit, 0, "The menu of the text", 2 ) )
   oBar:addItem( MenuItem( "&Help", {|| s_Ran( "Help" ) }, 0, "An item of the top bar without a submenu", 3 ) )

   DispOutAt( 8, 2, "MenuModal() runs in a loop until Exit is chosen" )
   DO WHILE nId != ID_EXIT
      DispOutAt( 10, 2, PadR( "MenuModal() returned: " + LTrim( Str( nId ) ), 40 ) )
      DispOutAt( 11, 2, PadR( "The last block: " + s_cLast, 40 ) )
      nId := MenuModal( oBar, 1, 24, 0, 79, "N/W" )
   ENDDO

RETURN

// The block of an item: remember its name
STATIC FUNCTION s_Ran( cName )

   s_cLast := cName

RETURN NIL
