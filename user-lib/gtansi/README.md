# xDev GTANSI

Terminal driver (GT) for the [xDev](https://github.com/xDev-Language) language. It shows the screen in the terminal the program runs in, with escape sequences, without another library: the console of Windows 10 and later (also Windows Terminal), any terminal on Linux and macOS, also over SSH. `DispOutAt()`, `Inkey()`, `SetColor()`, `DispBox()`, and the other screen functions work.

## Key features

- UTF-8 text on the screen and from the keyboard, keys with Shift, Ctrl and Alt.
- The normal screen of the terminal, as in xBase: what the program wrote stays after it ends. `GtSetAltScreen( .T. )` draws on the alternate screen; the screen of the shell then comes back at the end.
- Colors as exact RGB on Windows and with `COLORTERM=truecolor`, else the nearest of 256 colors or of 16; `GT_PALETTE` works.
- Mouse with the wheel, pasting, a new size of the terminal, window title, the clipboard (on Linux and macOS through the terminal, OSC 52).
- On Linux and macOS the terminal is given back also when the program ends on a signal.
- A terminal has no pixels: the graphics functions draw nothing.

## Platforms

- [x] Windows 10 and later
- [x] Linux
- [x] macOS

## Building

```
make
make install
```

`make` builds `libxgtansi.a`. `make install` installs the library into the xDev directory. Libraries in `lib/xdev` are linked automatically. A program with this driver is a console program.

## Example

```xBase
REQUEST GTANSI

PROCEDURE Main()

   SetColor( "W+/B" )
   Scroll()
   DispOutAt( 10, 20, "Zażółć gęślą jaźń – press any key" )
   Inkey( 0 )

RETURN
```

## License

xDev jest na licencji GNU GPL v3, patrz plik LICENSE.
