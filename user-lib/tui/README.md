# xDev TUI

Windows, menus and controls for xDev programs on the text screen, with the look of Windows 3.
The library is written in xDev (`.prg`) and works in the graphic drivers (GTWVT, GTXWC) and in a terminal.

`App()` is the only public name. Everything else is made by methods, so a program may have its own
`Menu()`, `Window()` or `Button()`.

## Building

`make` in the main folder of xDev builds the library and puts it into `lib/xdev`, where `xdev` finds it:

```
cd xDev
make
cd user-lib/tui/examples
xdev customers.prg
```

`make` in `user-lib/tui` only builds `libxtui.a` in that folder.

## A program

```
#include "inkey.ch"
#include "tui.ch"

PROCEDURE Main()

   LOCAL app  := App():New( "Hello" )
   LOCAL menu := app:Menu( "File", K_ALT_F )
   LOCAL cName := Space( 20 )

   menu:Item( "Exit", K_ALT_X, {|| app:Close() } )
   app:Label( 1, 2, "Name:" )
   app:Field( 1, 9, BIND( cName ) )
   app:status := "Alt+X ends"
   app:Run()

   RETURN
```

`BIND( xVar )` of `tui.ch` gives a control its variable. Rows and columns of a control count from
the client area of its window. `Run()` keeps the screen, reads the keys and gives the screen back.

## Windows

| Call | What it makes |
|---|---|
| `App():New( cTitle )` | The main window. `app:Run()` runs the program. |
| `app:Dialog( nTop, nLeft, nBottom, nRight, cTitle )` | A modal window. `dlg:Run()` returns the value of `dlg:Close( xResult )`, `.F.` after Esc. |
| `app:Window( nTop, nLeft, nBottom, nRight, cTitle )` | A window inside the App. `win:Show()` shows it and the program goes on. |

Every window has `title`, `status`, `onClose` (a block; `.F.` keeps the window open), `onKey`
(a block that gets the keys nobody used; `.T.`: it took the key), `Close( xResult )` and `Refresh()`.

The title bar has the box of the system menu on the left and the boxes that roll the window up and
make it large on the right. The title bar moves a window, the frame at its sides and bottom makes
it larger and smaller. The App takes the whole screen; its right box turns it into a window on the desktop.

## Menus

```
menu := win:Menu( cLabel, nKey, [bAction] )
menu:Item( cLabel, nKey, bAction, [bWhen] )
menu:Line()
```

A menu without items calls `bAction`. `bWhen` giving `.F.` disables an item.

## Controls

| Method of a window | Control |
|---|---|
| `Label( nRow, nCol, cText )` | A text. |
| `Field( nRow, nCol, bVar, [cPicture] )` | A field of text, a Get. |
| `Memo( nRow, nCol, nHeight, nWidth, bVar )` | A text of many lines. |
| `Check( nRow, nCol, cLabel, nKey, bVar )` | A check box of a logical variable. |
| `Radio( nRow, nCol, cLabel, nKey, bVar, xChoice )` | A radio button; the buttons of one variable make a group. |
| `Spin( nRow, nCol, bVar, nLow, nHigh )` | A whole number from `nLow` to `nHigh`. |
| `List( nRow, nCol, nHeight, nWidth, aItems, bVar )` | A list; the variable holds the position. `list:action` is called by Enter and a double click. |
| `Combo( nRow, nCol, [nWidth], aItems, bVar )` | One row with the chosen item; Space, F4 and a click open the list. |
| `Button( nRow, nCol, cLabel, nKey, bAction )` | A push button. |
| `Browse( [nRow], [nCol], [nHeight], [nWidth] )` | A browse of the current work area: `browse:Column( cHeading, bValue, nWidth )`, `browse:action`, `browse:dimmed`. |
| `Tabs( nRow, nCol, nHeight, nWidth )` | Pages of controls: `page := tabs:Page( cLabel, nKey )`, then `page:Field( ... )` and the other methods above. |

A height or a width of 0 or less goes to the edge of the client area, less that many cells.

## Keys

| Key | What it does |
|---|---|
| Tab, Down, Enter | The next control (Enter unless the control uses it). |
| Shift+Tab, Up | The previous control. |
| Esc | Closes the window. |
| F10 | Opens the first menu. |
| Alt+- | Opens the system menu of the window. |
| Ctrl+F6, Ctrl+Tab | The next window inside the App. |
| Ctrl+F4 | Closes the window inside the App. |

The key of a menu, of a menu item or of a control works from every control of the window.

## Colors

`app:colors` is a hash of color strings by the name of the part of the screen: `desktop`, `client`,
`title`, `titleOff`, `titleBox`, `menu`, `menuHot`, `menuSel`, `menuOff`, `status`, `label`, `off`,
`field`, `spin`, `button`, `buttonOn`, `buttonOff`, `list`, `listOn`, `listSel`, `browse`.

On a graphic screen the App changes four colors of the palette to the shades of Windows 3 and gives
them back when it ends. `app:palette` holds them as `{ nIndex, nColor }`; an empty array leaves the palette alone.

## Examples and tests

- `examples/customers.prg`: a browse of a table with menus and a dialog.
- `examples/controls.prg`: windows inside the App with tabs, a memo, a list and a combo.
- `tests/TuiTest.prg`: the test of the library; it runs on GTANSI with scripted keys and prints the number of checks and errors.
