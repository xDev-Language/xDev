/*
 * $DOC$
 * $NAME$
 * Customers
 *
 * $ONELINER$
 * A browse of a table with menus and a dialog.
 *
 * $DESCRIPTION$
 * An example of xDev TUI.
 *
 * App() is the only public name of the library. Windows, menus and controls are made by methods,
 * so a program may have its own Menu(), Window() or Button().
 *
 * $EXAMPLES$
 * user-lib/tui/examples/customers.prg
 *
 * $OUTPUT$
 * ┌─┬──────────────────────────── Customers ───────────────────────┬─┬─┐
 * │-│                                                              │▼│▲│
 * ├─┴──────────────────────────────────────────────────────────────┴─┴─┤
 * │ File  Record                                                       │
 * │ State      ┌─┬─────────────── Edit customer ──────────────┬─┬─┐    │
 * │ ───────────│-│                                            │▼│▲│    │
 * │ Alabama    ├─┴────────────────────────────────────────────┴─┴─┤    │
 * │ Alaska     │  State:    Alabama                               │    │
 * │ Arizona    │  Contact:  S.S. Innervy                          │    │
 * │ Georgia    │  Title:    (•) Mr.   ( ) Ms.   ( ) Dr.           │    │
 * │ Texas      │  Terms:    30 ▼▲     [x] Active                  │    │
 * │            │                                                  │    │
 * │            │              OK          Cancel                  │    │
 * │            └──────────────────────────────────────────────────┘    │
 * │ Enter edits, Ins adds, Del deletes                                 │
 * └────────────────────────────────────────────────────────────────────┘
 *
 * $DOCEND$
 */

#include "inkey.ch"
#include "tui.ch"

#if OS_LINUX
   REQUEST GTXWC
#else
   REQUEST GTWVT
#endif

PROCEDURE Main()

   LOCAL app, menu, browse

   OpenTable()

   app := App():New( "Customers" )
   app:status  := "Enter edits, Ins adds, Del deletes"
   app:onClose := {|| Alert( "Quit?", { "Yes", "No" } ) == 1 }

   // Item( cLabel, nKey, bAction, [bWhen] ): without bWhen the item is always enabled
   menu := app:Menu( "File", K_ALT_F )
   menu:Item( "Exit", K_ALT_X, {|| app:Close() } )

   menu := app:Menu( "Record", K_ALT_R )
   menu:Item( "Edit...", K_ENTER, {|| Edit( app ) }, {|| ! Eof() } )
   menu:Item( "Add...", K_INS, {|| Add( app ) } )
   menu:Line()
   menu:Item( "Delete", K_DEL, {|| dbDelete() }, {|| ! Eof() .AND. ! Deleted() } )
   menu:Item( "Recall", 0, {|| dbRecall() }, {|| Deleted() } )

   // The current work area, in the whole window
   browse := app:Browse()
   browse:Column( "State", {|| FIELD->STATE }, 20 )
   browse:Column( "Contact", {|| FIELD->CONTACT }, 30 )
   browse:Column( "Terms", {|| FIELD->TERMS }, 5 )
   browse:action := {|| Edit( app ) }
   browse:dimmed := {|| Deleted() }

   app:Run()
   dbCloseArea()

   RETURN

// Edit the current customer
STATIC PROCEDURE Edit( app )

   LOCAL cState   := FIELD->STATE
   LOCAL cContact := FIELD->CONTACT
   LOCAL nTitle   := FIELD->TITLE
   LOCAL nTerms   := FIELD->TERMS
   LOCAL lActive  := FIELD->ACTIVE

   IF Dialog( app, "Edit customer", @cState, @cContact, @nTitle, @nTerms, @lActive )
      Save( cState, cContact, nTitle, nTerms, lActive )
   ENDIF

   RETURN

// Add a customer; the record is appended only after OK
STATIC PROCEDURE Add( app )

   LOCAL cState   := Space( 20 )
   LOCAL cContact := Space( 30 )
   LOCAL nTitle   := 1
   LOCAL nTerms   := 30
   LOCAL lActive  := .T.

   IF Dialog( app, "Add customer", @cState, @cContact, @nTitle, @nTerms, @lActive )
      dbAppend()
      Save( cState, cContact, nTitle, nTerms, lActive )
   ENDIF

   RETURN

// The dialog of one customer; .T.: it was left with OK, .F.: with Cancel or Esc
STATIC FUNCTION Dialog( app, cTitle, cState, cContact, nTitle, nTerms, lActive )

   LOCAL dlg := app:Dialog( 5, 13, 16, 64, cTitle )

   dlg:Label( 1, 2, "State:" )
   dlg:Field( 1, 12, BIND( cState ) )

   dlg:Label( 2, 2, "Contact:" )
   dlg:Field( 2, 12, BIND( cContact ) )

   dlg:Label( 3, 2, "Title:" )
   dlg:Radio( 3, 12, "Mr.", 0, BIND( nTitle ), 1 )
   dlg:Radio( 3, 21, "Ms.", 0, BIND( nTitle ), 2 )
   dlg:Radio( 3, 30, "Dr.", 0, BIND( nTitle ), 3 )

   dlg:Label( 4, 2, "Terms:" )
   dlg:Spin( 4, 12, BIND( nTerms ), 0, 90 )
   dlg:Check( 4, 23, "Active", K_ALT_A, BIND( lActive ) )

   dlg:Button( 6, 12, "OK", K_F2, {|| dlg:Close( .T. ) } )
   dlg:Button( 6, 24, "Cancel", 0, {|| dlg:Close( .F. ) } )

   RETURN dlg:Run()

// Write the values to the current record
STATIC PROCEDURE Save( cState, cContact, nTitle, nTerms, lActive )

   FIELD->STATE   := cState
   FIELD->CONTACT := cContact
   FIELD->TITLE   := nTitle
   FIELD->TERMS   := nTerms
   FIELD->ACTIVE  := lActive

   RETURN

// Open customer.dbf; the first run creates it with a few customers
STATIC PROCEDURE OpenTable()

   LOCAL lNew := ! File( "customer.dbf" )
   LOCAL aRow

   IF lNew
      dbCreate( "customer", { ;
         { "STATE",   "C", 20, 0 }, ;
         { "CONTACT", "C", 30, 0 }, ;
         { "TITLE",   "N",  1, 0 }, ;
         { "TERMS",   "N",  2, 0 }, ;
         { "ACTIVE",  "L",  1, 0 } } )
   ENDIF

   dbUseArea( .T., NIL, "customer", "CUSTOMER", .F. )

   IF lNew
      FOR EACH aRow IN { ;
         { "Alabama", "S.S. Innervy", 1, 30, .T. }, ;
         { "Alaska",  "V.K. Young",   2, 60, .T. }, ;
         { "Arizona", "L.E. Young",   3, 30, .F. }, ;
         { "Georgia", "P.T. Xavier",  1,  0, .T. }, ;
         { "Texas",   "C.B. Engles",  2, 90, .T. } }
         dbAppend()
         Save( aRow[ 1 ], aRow[ 2 ], aRow[ 3 ], aRow[ 4 ], aRow[ 5 ] )
      NEXT
      dbGoTop()
   ENDIF

   RETURN
