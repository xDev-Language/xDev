# xDev CT

The CT functions of xDev: strings, tokens, numbers and bits, dates, files, screen and windows.

## Platforms

- [x] Windows
- [x] Linux

## Building

```
make
make install
```

`make` builds `libxct.a`. `make install` installs the library into the xDev directory. Libraries in `lib/xdev` are linked automatically.

## Example

```xBase
PROCEDURE Main()

   ? CharMirr( "xDev" )
   ? NumToken( "one two three" )

RETURN
```

## License

xDev jest na licencji GNU GPL v3, patrz plik LICENSE.
