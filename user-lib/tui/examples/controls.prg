/*
 * $DOC$
 * $NAME$
 * Controls
 *
 * $ONELINER$
 * Windows inside the App with tabs, a memo, a list and a combo.
 *
 * $DESCRIPTION$
 * An example of xDev TUI.
 *
 * app:Window() makes a window inside the App and Show() shows it; the program goes on and the
 * windows live in the loop of app:Run(). Ctrl+F6 goes to the next window, Esc and Ctrl+F4 close
 * the one on the top. The title bar moves a window, its frame makes it larger and smaller.
 *
 * $EXAMPLES$
 * user-lib/tui/examples/controls.prg
 *
 * $OUTPUT$
 * ┌─┬──────────────────────────── Controls ────────────────────────┬─┬─┐
 * │-│                                                              │▼│▲│
 * ├─┴──────────────────────────────────────────────────────────────┴─┴─┤
 * │ File  Window                                                       │
 * │ ┌─┬───────── Settings ─────────┬─┬─┐                               │
 * │ │-│                            │▼│▲│  ┌─┬────── Colors ──────┬─┬─┐ │
 * │ ├─┴────────────────────────────┴─┴─┤  │-│                    │▼│▲│ │
 * │ │ General  Notes                   │  ├─┴────────────────────┴─┴─┤ │
 * │ │                                  │  │ The desktop:             │ │
 * │ │  Name:      Anna                 │  │                          │ │
 * │ │                                  │  │ Gray                     │ │
 * │ │  Language:  English ▼            │  │ Blue                     │ │
 * │ │                                  │  │ Green                    │ │
 * │ │  [x] Show hints                  │  │                          │ │
 * │ │                                  │  │ Enter sets the color     │ │
 * │ │    Close                         │  └──────────────────────────┘ │
 * │ └──────────────────────────────────┘                               │
 * │ Ctrl+F6 next window, Esc closes it                                 │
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

   LOCAL app, menu, settings, colors

   app := App():New( "Controls" )
   app:status := "Ctrl+F6 next window, Esc closes it"

   settings := Settings( app )
   colors   := Colors( app )

   menu := app:Menu( "File", K_ALT_F )
   menu:Item( "Exit", K_ALT_X, {|| app:Close() } )

   // Show() of a window that is shown brings it to the top
   menu := app:Menu( "Window", K_ALT_W )
   menu:Item( "Settings", K_F2, {|| settings:Show() } )
   menu:Item( "Colors", K_F3, {|| colors:Show() } )

   colors:Show()
   settings:Show()

   app:Run()

   RETURN

// A window with two pages of tabs; the controls of a page are made by the page
STATIC FUNCTION Settings( app )

   STATIC cName  := "Anna                "
   STATIC nLang  := 1
   STATIC lHints := .T.
   STATIC cNotes := "A memo breaks its lines after a space. Enter begins a new paragraph and Tab leaves the memo."

   LOCAL win := app:Window( 1, 2, 13, 44, "Settings" )
   LOCAL tabs, page

   tabs := win:Tabs( 0, 0, 8, 0 )

   page := tabs:Page( "General", K_ALT_G )
   page:Label( 1, 2, "Name:" )
   page:Field( 1, 13, BIND( cName ) )
   page:Label( 3, 2, "Language:" )
   page:Combo( 3, 13, NIL, { "English", "Polski", "Deutsch", "Français" }, BIND( nLang ) )
   page:Check( 5, 2, "Show hints", K_ALT_H, BIND( lHints ) )

   // a height or a width of 0 or less goes to the edge, less that many cells
   page := tabs:Page( "Notes", K_ALT_N )
   page:Memo( 1, 2, 5, -2, BIND( cNotes ) )

   win:Button( 9, 2, "Close", 0, {|| win:Close() } )

   RETURN win

// A window with a list; Enter and a double click call the action of the list
STATIC FUNCTION Colors( app )

   STATIC nColor := 1

   LOCAL aColors := { "N/W", "W+/B", "W+/G", "W+/BG", "W+/R", "N/GR*" }
   LOCAL win     := app:Window( 3, 48, 14, 76, "Colors" )
   LOCAL list

   win:Label( 0, 1, "The desktop:" )
   list := win:List( 2, 1, 6, 0, { "Gray", "Blue", "Green", "Cyan", "Red", "Yellow" }, BIND( nColor ) )
   list:action := {|| app:colors[ "desktop" ] := aColors[ nColor ], app:Refresh() }
   win:Label( 9, 1, "Enter sets the color" )

   RETURN win
