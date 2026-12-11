# xDev 7.0.0 RDD

DBF table library for the [xDev](https://github.com/xDev-Language) language. It provides the database functions known from the xBase family: `DbUseArea()`, `DbSkip()`, `DbSeek()`, `RLock()` and others.

## Key features

- Text in UTF-8 only. No code pages and no conversions.
- xDev 7 format: field names up to 32 characters, DBT memo, binary field `P`.
- NTX and CDX indexes.
- Text keys sort by a collation computed from the Unicode Character Database: letters with
  diacritics stay next to their base letter (`a`, `A`, `ą`, `Ą`, `b`), not after `z`. `DbSort()`,
  `DbUpdate()` and the other bulk operations use the same order.
- An index of text keys created by an older version is in the order of bytes. It is built again when
  it is opened in a table used exclusively; in a shared or read-only table opening it is error 6032.
- Concurrent access to the same files from several workstations, with record and file locking; short internal locks wait instead of raising an error.
- A write error does not block the table permanently. A work area can always be closed.

## Building

```
make
make install
```

`make` builds `libxrdd.a`. `make install` installs the library into the xDev directory. Libraries in `lib/xdev` are linked automatically.

## Example

```xBase
PROCEDURE Main()

   dbCreate( "klienci", { { "NAZWA", "C", 40, 0 }, { "MIASTO", "C", 20, 0 } } )
   dbUseArea( .T., NIL, "klienci" )
   dbAppend()
   klienci->NAZWA  := "Zakład Usług Wiśniewski"
   klienci->MIASTO := "Gdańsk"
   dbCloseArea()

RETURN
```

An existing index is opened with compiled key blocks, because xDev has no `&` macro:

```
dbSetIndex( "klienci", { { NIL, "NAZWA", {|| klienci->NAZWA }, NIL, NIL } } )
```

## License

xDev jest na licencji GNU GPL v3, patrz plik LICENSE.
Unicode data used for the collation: Unicode License V3 (`src/LICENSE-Unicode.txt`).
