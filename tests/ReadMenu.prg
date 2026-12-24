/*
 * $DOC$
 * $NAME$
 * READ with a menu test
 *
 * $ONELINER$
 * A program to try ReadModal() with a top bar menu and IsShortCut() by hand.
 *
 * $DESCRIPTION$
 * The program shows a top bar with the menus File and Help and three Gets under it. It checks nothing by
 * itself. The bottom row is the row of the messages: it shows the message of the current Get, and the
 * message of a menu item while the menu is open. Row 12 shows the last item whose block ran and how many
 * blocks have run.
 *
 * To try while a Get is edited: Alt+F opens the menu File and Alt+H runs Help. A click on the top bar opens
 * the menu too. After the menu closes the cursor must be back in the same Get, at the same place, and the
 * bottom row must show the message of that Get again. Text typed before the menu was opened must still be
 * in the Get.
 *
 * F2 is the shortcut key of Save and works without opening the menu: row 12 must show Save and the counter
 * must go up by one for each press. F5 is the shortcut of no item and must do nothing.
 *
 * The item Quit calls ReadKill( .T. ), so READ must end at once, from the menu and with its shortcut Alt+X.
 * Esc in a Get ends READ as usual. After READ the program shows the values of the three variables and
 * whether READ changed them.
 *
 * $EXAMPLES$
 * ReadMenu
 *
 * $DOCEND$
 */

#include "inkey.ch"
#include "button.ch"

REQUEST GTSDL3

// The last item whose block ran and the number of blocks that ran
STATIC s_cLast
STATIC s_nRuns

PROCEDURE Main()

   LOCAL GetList := {}
   LOCAL oBar    := TopBar( 0, 0, 79 )
   LOCAL oFile   := PopUp()
   LOCAL cName   := Space( 20 )
   LOCAL cCity   := Space( 20 )
   LOCAL nAge    := 0
   LOCAL lUpdated

   s_cLast := ""
   s_nRuns := 0

   GtSetTitle( "READ with a menu test" )
   SetMode( 25, 80 )
   SetColor( "W/N,N/W" )
   Scroll()

   oFile:addItem( MenuItem( "&Save   F2", {|| s_Ran( "Save" ) }, K_F2, "Saves the form, also with F2", 11 ) )
   oFile:addItem( MenuItem( "&Print", {|| s_Ran( "Print" ) }, 0, "Prints the form", 12 ) )
   oFile:addItem( MenuItem( MENU_SEPARATOR ) )
   oFile:addItem( MenuItem( "&Quit   Alt+X", {|| s_Ran( "Quit" ), ReadKill( .T. ) }, K_ALT_X, "Ends READ", 13 ) )
   oBar:addItem( MenuItem( "&File", oFile, 0, "The menu of the form", 1 ) )
   oBar:addItem( MenuItem( "&Help", {|| s_Ran( "Help" ) }, 0, "An item of the top bar without a submenu", 2 ) )
   oBar:display()

   DispOutAt( 3, 2, "Alt+F and Alt+H open the menu, F2 saves, Alt+X or Esc ends" )
   s_Ran( "" )

   GetAdd( GetList, 6, 12, @cName, NIL, NIL, NIL, "Name", "The name, any text" )
   GetAdd( GetList, 7, 12, @cCity, NIL, NIL, NIL, "City", "The city, any text" )
   GetAdd( GetList, 8, 12, @nAge, "999", NIL, NIL, "Age", "The age, a number" )

   lUpdated := ReadModal( GetList, 1, oBar, 24, 0, 79, "N/W" )

   DispOutAt( 15, 2, "READ ended. Updated: " + IIF( lUpdated, "yes", "no" ) )
   DispOutAt( 16, 2, "Name: [" + cName + "]" )
   DispOutAt( 17, 2, "City: [" + cCity + "]" )
   DispOutAt( 18, 2, "Age:  " + LTrim( Str( nAge ) ) )
   DispOutAt( 20, 2, "Press a key" )
   Inkey( 0 )

RETURN

// The block of an item: show its name and count the blocks that ran
STATIC FUNCTION s_Ran( cName )

   IF ! cName == ""
      s_cLast := cName
      s_nRuns++
   ENDIF

   DispOutAt( 12, 2, PadR( "The last block: " + s_cLast + ", blocks run: " + LTrim( Str( s_nRuns ) ), 60 ) )

RETURN NIL
