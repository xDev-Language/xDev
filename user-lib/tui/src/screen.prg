/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev TUI
 * File......: screen.prg
 *
 */

#include "inkey.ch"
#include "tui.ch"
#include "internal.ch"

/* ---------------------------------------------------------------------------------------------
   Drawing, colors and the names of keys. Inside xDev TUI; programs use App().
   --------------------------------------------------------------------------------------------- */

// The colors of a new App, by the name of the part of the screen; a program changes them in app:colors
FUNCTION __TuiColors()

   RETURN { ;
      "desktop"   => "N/W", ;
      "client"    => "N/W*", ;
      "title"     => "W+/B", ;
      "titleOff"  => "N/W", ;
      "titleBox"  => "N/W", ;
      "menu"      => "N/W*", ;
      "menuHot"   => "B/W*", ;
      "menuSel"   => "W+/B", ;
      "menuOff"   => "N+/W*", ;
      "status"    => "N/W", ;
      "label"     => "N/W*", ;
      "off"       => "N+/W*", ;
      "field"     => "N/W,W+/B", ;
      "spin"      => "N/W", ;
      "button"    => "N/W", ;
      "buttonOn"  => "W+/B", ;
      "buttonOff" => "N+/W", ;
      "list"      => "N/W", ;
      "listOn"    => "W+/B", ;
      "listSel"   => "W+/N+", ;
      "browse"    => "N/W*,W+/B,N+/W*,W/B" }

// The colors of the palette a new App changes on a screen with pictures, { nIndex, nColor } with
// nColor as 0x00BBGGRR: the blue of the title bars, the two grays and the white of Windows 3. A
// program changes them in app:palette; an empty array leaves the palette alone
FUNCTION __TuiPalette()

   RETURN { { 1, 0x800000 }, { 7, 0xC0C0C0 }, { 8, 0x808080 }, { 15, 0xFFFFFF } }

// Write cText at nRow, nCol; with nWidth it takes that many cells, cut or filled with spaces.
// What goes beyond the screen is left out
FUNCTION __TuiOut( nRow, nCol, cText, nWidth, cColor )

   IF nWidth != NIL
      cText := PadR( cText, Max( nWidth, 0 ) )
   ENDIF

   IF nRow < 0 .OR. nRow > MaxRow() .OR. nCol < 0 .OR. nCol > MaxCol()
      RETURN NIL
   ENDIF

   cText := Left( cText, MaxCol() - nCol + 1 )
   IF ! cText == ""
      DispOutAt( nRow, nCol, cText, cColor )
   ENDIF

   RETURN NIL

// Fill the area with spaces in cColor
FUNCTION __TuiFill( nTop, nLeft, nBottom, nRight, cColor )

   LOCAL nRow

   FOR nRow := nTop TO nBottom
      __TuiOut( nRow, nLeft, "", nRight - nLeft + 1, cColor )
   NEXT

   RETURN NIL

// The lower case letter of a key of Alt with a letter; "" when the key is not one
FUNCTION __TuiAltLetter( nKey )

   LOCAL aKeys := { ;
      K_ALT_A, K_ALT_B, K_ALT_C, K_ALT_D, K_ALT_E, K_ALT_F, K_ALT_G, K_ALT_H, K_ALT_I, ;
      K_ALT_J, K_ALT_K, K_ALT_L, K_ALT_M, K_ALT_N, K_ALT_O, K_ALT_P, K_ALT_Q, K_ALT_R, ;
      K_ALT_S, K_ALT_T, K_ALT_U, K_ALT_V, K_ALT_W, K_ALT_X, K_ALT_Y, K_ALT_Z }
   LOCAL nPos := AScan( aKeys, nKey )

   RETURN IIF( nPos > 0, Chr( 96 + nPos ), "" )

// The name of a key for a menu, as "Alt+F4" or "Enter"; "" for a key without a name
FUNCTION __TuiKeyName( nKey )

   LOCAL aNamed := { ;
      { K_ENTER, "Enter" }, { K_ESC, "Esc" }, { K_TAB, "Tab" }, { K_SH_TAB, "Shift+Tab" }, ;
      { K_SPACE, "Space" }, { K_INS, "Ins" }, { K_DEL, "Del" }, { K_BS, "Backspace" }, ;
      { K_HOME, "Home" }, { K_END, "End" }, { K_PGUP, "PgUp" }, { K_PGDN, "PgDn" }, ;
      { K_UP, "Up" }, { K_DOWN, "Down" }, { K_LEFT, "Left" }, { K_RIGHT, "Right" }, ;
      { K_CTRL_ENTER, "Ctrl+Enter" }, { K_ALT_ENTER, "Alt+Enter" }, { K_CTRL_INS, "Ctrl+Ins" }, ;
      { K_CTRL_DEL, "Ctrl+Del" }, { K_CTRL_BS, "Ctrl+Backspace" }, { K_ALT_BS, "Alt+Backspace" }, ;
      { K_ALT_INS, "Alt+Ins" }, { K_ALT_DEL, "Alt+Del" }, { K_CTRL_TAB, "Ctrl+Tab" }, ;
      { K_CTRL_HOME, "Ctrl+Home" }, { K_CTRL_END, "Ctrl+End" }, { K_CTRL_PGUP, "Ctrl+PgUp" }, ;
      { K_CTRL_PGDN, "Ctrl+PgDn" }, { K_CTRL_LEFT, "Ctrl+Left" }, { K_CTRL_RIGHT, "Ctrl+Right" }, ;
      { K_CTRL_UP, "Ctrl+Up" }, { K_CTRL_DOWN, "Ctrl+Down" } }
   LOCAL nPos
   LOCAL cName

   IF nKey == 0
      RETURN ""
   ENDIF

   nPos := AScan( aNamed, {| aKey | aKey[ 1 ] == nKey } )
   IF nPos > 0
      RETURN aNamed[ nPos ][ 2 ]
   ENDIF

   cName := FunctionKeyName( nKey )
   IF ! cName == ""
      RETURN cName
   ENDIF

   cName := __TuiAltLetter( nKey )
   IF ! cName == ""
      RETURN "Alt+" + Upper( cName )
   ENDIF

   IF nKey >= K_ALT_1 .AND. nKey <= K_ALT_0
      RETURN "Alt+" + LTrim( Str( ( nKey - K_ALT_1 + 1 ) % 10 ) )
   ENDIF

   IF nKey >= 1 .AND. nKey <= 26
      RETURN "Ctrl+" + Chr( 64 + nKey )
   ENDIF

   cName := GtKeyChar( nKey )

   RETURN IIF( nKey < 127, Upper( cName ), cName )

// "F5", "Shift+F1", "Ctrl+F12": the name of a function key; "" when the key is not one
STATIC FUNCTION FunctionKeyName( nKey )

   // F1 to F10 from the first number down, F11 and F12 from the second one down
   LOCAL aGroups := { { 0, -40, "" }, { -10, -42, "Shift+" }, { -20, -44, "Ctrl+" }, { -30, -46, "Alt+" } }
   LOCAL aGroup

   IF nKey == K_F1
      RETURN "F1"
   ENDIF

   FOR EACH aGroup IN aGroups
      IF nKey <= aGroup[ 1 ] .AND. nKey > aGroup[ 1 ] - 10 .AND. nKey != 0
         RETURN aGroup[ 3 ] + "F" + LTrim( Str( aGroup[ 1 ] - nKey + 1 ) )
      ENDIF

      IF nKey == aGroup[ 2 ] .OR. nKey == aGroup[ 2 ] - 1
         RETURN aGroup[ 3 ] + "F" + LTrim( Str( aGroup[ 2 ] - nKey + 11 ) )
      ENDIF
   NEXT

   RETURN ""

// The cells of xValue shown with cPicture: the number after S of "@S20", otherwise the length of
// the value as the picture shows it
FUNCTION __TuiValueWidth( xValue, cPicture )

   LOCAL cType := ValType( xValue )
   LOCAL cFunctions
   LOCAL nPos
   LOCAL nWidth

   IF cPicture != NIL .AND. Left( cPicture, 1 ) == "@"
      nPos       := At( " ", cPicture )
      cFunctions := Upper( SubStr( cPicture, 2, IIF( nPos > 0, nPos - 2, Len( cPicture ) ) ) )
      nPos       := At( "S", cFunctions )
      IF nPos > 0 .AND. Val( SubStr( cFunctions, nPos + 1 ) ) > 0
         RETURN Int( Val( SubStr( cFunctions, nPos + 1 ) ) )
      ENDIF
   ENDIF

   IF cPicture != NIL .AND. ! cPicture == ""
      nWidth := Len( Transform( xValue, cPicture ) )
      IF nWidth > 0
         RETURN nWidth
      ENDIF
   ENDIF

   DO CASE
   CASE cType == "C"
      RETURN Len( xValue )
   CASE cType == "N"
      RETURN Len( Str( xValue ) )
   CASE cType == "D"
      RETURN Len( DToC( xValue ) )
   ENDCASE

   RETURN 1
