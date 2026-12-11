/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Tests
 * File......: ClipperClasses.prg
 *
 */

/*
 * $DOC$
 * $NAME$
 * ClipperClasses
 *
 * $ONELINER$
 * Tests that the 13 classes of CA-Clipper 5.3 have the names, variables and methods of its documentation.
 *
 * $DESCRIPTION$
 * Reads every exported instance variable, assigns the ones marked (Assignable), checks that the others cannot be assigned and calls every method. Get:reader is assignable, the documentation describes it that way without the mark. The results go to the standard output.
 *
 * $EXAMPLES$
 *
 * $OUTPUT$
 * One line for each class, ending with OK, and a line for each difference.
 *
 * $DOCEND$
 */

#include "button.ch"
#include "inkey.ch"
#include "tbrowse.ch"

REQUEST GTANSI

STATIC s_cText := "abcdef"
STATIC s_nRow  := 1
STATIC s_nBad  := 0

PROCEDURE Main()

   LOCAL oGet
   LOCAL oGroup
   LOCAL oBrowse

   s_Class( "CHECKBOX", CheckBox( 1, 1, "Box" ), ;
      { ;
         { "bitmaps", {| o | o:bitmaps }, {| o, x | o:bitmaps := x } }, ;
         { "capCol", {| o | o:capCol }, {| o, x | o:capCol := x } }, ;
         { "capRow", {| o | o:capRow }, {| o, x | o:capRow := x } }, ;
         { "caption", {| o | o:caption }, {| o, x | o:caption := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "col", {| o | o:col }, {| o, x | o:col := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "fBlock", {| o | o:fBlock }, {| o, x | o:fBlock := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "row", {| o | o:row }, {| o, x | o:row := x } }, ;
         { "sBlock", {| o | o:sBlock }, {| o, x | o:sBlock := x } }, ;
         { "style", {| o | o:style }, {| o, x | o:style := x } } }, ;
      { ;
         { "buffer", {| o | o:buffer }, {| o, x | o:buffer := x } }, ;
         { "hasFocus", {| o | o:hasFocus }, {| o, x | o:hasFocus := x } }, ;
         { "typeOut", {| o | o:typeOut }, {| o, x | o:typeOut := x } } }, ;
      { ;
         { "display", {| o | o:display() } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "killFocus", {| o | o:killFocus() } }, ;
         { "select", {| o | o:select() } }, ;
         { "setFocus", {| o | o:setFocus() } } } )

   s_Class( "ERROR", ErrorNew(), ;
      { ;
         { "args", {| o | o:args }, {| o, x | o:args := x } }, ;
         { "canDefault", {| o | o:canDefault }, {| o, x | o:canDefault := x } }, ;
         { "canRetry", {| o | o:canRetry }, {| o, x | o:canRetry := x } }, ;
         { "canSubstitute", {| o | o:canSubstitute }, {| o, x | o:canSubstitute := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "description", {| o | o:description }, {| o, x | o:description := x } }, ;
         { "filename", {| o | o:filename }, {| o, x | o:filename := x } }, ;
         { "genCode", {| o | o:genCode }, {| o, x | o:genCode := x } }, ;
         { "operation", {| o | o:operation }, {| o, x | o:operation := x } }, ;
         { "osCode", {| o | o:osCode }, {| o, x | o:osCode := x } }, ;
         { "severity", {| o | o:severity }, {| o, x | o:severity := x } }, ;
         { "subCode", {| o | o:subCode }, {| o, x | o:subCode := x } }, ;
         { "subSystem", {| o | o:subSystem }, {| o, x | o:subSystem := x } }, ;
         { "tries", {| o | o:tries }, {| o, x | o:tries := x } } }, ;
      {}, ;
      {} )

   s_Class( "GET", s_NewGet(), ;
      { ;
         { "block", {| o | o:block }, {| o, x | o:block := x } }, ;
         { "buffer", {| o | o:buffer }, {| o, x | o:buffer := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "clear", {| o | o:clear }, {| o, x | o:clear := x } }, ;
         { "col", {| o | o:col }, {| o, x | o:col := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "exitState", {| o | o:exitState }, {| o, x | o:exitState := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "minus", {| o | o:minus }, {| o, x | o:minus := x } }, ;
         { "name", {| o | o:name }, {| o, x | o:name := x } }, ;
         { "picture", {| o | o:picture }, {| o, x | o:picture := x } }, ;
         { "postBlock", {| o | o:postBlock }, {| o, x | o:postBlock := x } }, ;
         { "preBlock", {| o | o:preBlock }, {| o, x | o:preBlock := x } }, ;
         { "reader", {| o | o:reader }, {| o, x | o:reader := x } }, ;
         { "row", {| o | o:row }, {| o, x | o:row := x } }, ;
         { "subscript", {| o | o:subscript }, {| o, x | o:subscript := x } } }, ;
      { ;
         { "badDate", {| o | o:badDate }, {| o, x | o:badDate := x } }, ;
         { "changed", {| o | o:changed }, {| o, x | o:changed := x } }, ;
         { "decPos", {| o | o:decPos }, {| o, x | o:decPos := x } }, ;
         { "hasFocus", {| o | o:hasFocus }, {| o, x | o:hasFocus := x } }, ;
         { "original", {| o | o:original }, {| o, x | o:original := x } }, ;
         { "pos", {| o | o:pos }, {| o, x | o:pos := x } }, ;
         { "rejected", {| o | o:rejected }, {| o, x | o:rejected := x } }, ;
         { "type", {| o | o:type }, {| o, x | o:type := x } }, ;
         { "typeOut", {| o | o:typeOut }, {| o, x | o:typeOut := x } } }, ;
      { ;
         { "assign", {| o | o:assign() } }, ;
         { "colorDisp", {| o | o:colorDisp( "W/N" ) } }, ;
         { "display", {| o | o:display() } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "killFocus", {| o | o:killFocus() } }, ;
         { "reset", {| o | o:reset() } }, ;
         { "setFocus", {| o | o:setFocus() } }, ;
         { "undo", {| o | o:undo() } }, ;
         { "unTransform", {| o | o:unTransform() } }, ;
         { "updateBuffer", {| o | o:updateBuffer() } }, ;
         { "varGet", {| o | o:varGet() } }, ;
         { "varPut", {| o | o:varPut( "abc" ) } }, ;
         { "end", {| o | o:end() } }, ;
         { "home", {| o | o:home() } }, ;
         { "left", {| o | o:left() } }, ;
         { "right", {| o | o:right() } }, ;
         { "toDecPos", {| o | o:toDecPos() } }, ;
         { "wordLeft", {| o | o:wordLeft() } }, ;
         { "wordRight", {| o | o:wordRight() } }, ;
         { "backspace", {| o | o:backspace() } }, ;
         { "delete", {| o | o:delete() } }, ;
         { "delEnd", {| o | o:delEnd() } }, ;
         { "delLeft", {| o | o:delLeft() } }, ;
         { "delRight", {| o | o:delRight() } }, ;
         { "delWordLeft", {| o | o:delWordLeft() } }, ;
         { "delWordRight", {| o | o:delWordRight() } }, ;
         { "insert", {| o | o:insert( "a" ) } }, ;
         { "overStrike", {| o | o:overStrike( "a" ) } } } )

   s_Class( "LISTBOX", s_NewList(), ;
      { ;
         { "bitmap", {| o | o:bitmap }, {| o, x | o:bitmap := x } }, ;
         { "bottom", {| o | o:bottom }, {| o, x | o:bottom := x } }, ;
         { "capCol", {| o | o:capCol }, {| o, x | o:capCol := x } }, ;
         { "capRow", {| o | o:capRow }, {| o, x | o:capRow := x } }, ;
         { "caption", {| o | o:caption }, {| o, x | o:caption := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "coldBox", {| o | o:coldBox }, {| o, x | o:coldBox := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "fBlock", {| o | o:fBlock }, {| o, x | o:fBlock := x } }, ;
         { "hotBox", {| o | o:hotBox }, {| o, x | o:hotBox := x } }, ;
         { "left", {| o | o:left }, {| o, x | o:left := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "right", {| o | o:right }, {| o, x | o:right := x } }, ;
         { "sBlock", {| o | o:sBlock }, {| o, x | o:sBlock := x } }, ;
         { "top", {| o | o:top }, {| o, x | o:top := x } }, ;
         { "topItem", {| o | o:topItem }, {| o, x | o:topItem := x } }, ;
         { "vScroll", {| o | o:vScroll }, {| o, x | o:vScroll := x } } }, ;
      { ;
         { "buffer", {| o | o:buffer }, {| o, x | o:buffer := x } }, ;
         { "dropDown", {| o | o:dropDown }, {| o, x | o:dropDown := x } }, ;
         { "hasFocus", {| o | o:hasFocus }, {| o, x | o:hasFocus := x } }, ;
         { "isOpen", {| o | o:isOpen }, {| o, x | o:isOpen := x } }, ;
         { "itemCount", {| o | o:itemCount }, {| o, x | o:itemCount := x } }, ;
         { "typeOut", {| o | o:typeOut }, {| o, x | o:typeOut := x } } }, ;
      { ;
         { "addItem", {| o | o:addItem( "B" ) } }, ;
         { "close", {| o | o:close() } }, ;
         { "delItem", {| o | o:delItem( 9 ) } }, ;
         { "display", {| o | o:display() } }, ;
         { "findText", {| o | o:findText( "B" ) } }, ;
         { "getData", {| o | o:getData( 1 ) } }, ;
         { "getItem", {| o | o:getItem( 1 ) } }, ;
         { "getText", {| o | o:getText( 1 ) } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "insItem", {| o | o:insItem( 1, "B" ) } }, ;
         { "killFocus", {| o | o:killFocus() } }, ;
         { "nextItem", {| o | o:nextItem() } }, ;
         { "open", {| o | o:open() } }, ;
         { "prevItem", {| o | o:prevItem() } }, ;
         { "scroll", {| o | o:scroll( HTSCROLLUNITDEC ) } }, ;
         { "select", {| o | o:select( 1 ) } }, ;
         { "setData", {| o | o:setData( 1, "d" ) } }, ;
         { "setFocus", {| o | o:setFocus() } }, ;
         { "setItem", {| o | o:setItem( 1, { "C", "C" } ) } }, ;
         { "setText", {| o | o:setText( 1, "B" ) } } } )

   s_Class( "MENUITEM", MenuItem( "Open", {|| NIL }, 0, "Opens", 1 ), ;
      { ;
         { "caption", {| o | o:caption }, {| o, x | o:caption := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "checked", {| o | o:checked }, {| o, x | o:checked := x } }, ;
         { "data", {| o | o:data }, {| o, x | o:data := x } }, ;
         { "enabled", {| o | o:enabled }, {| o, x | o:enabled := x } }, ;
         { "id", {| o | o:id }, {| o, x | o:id := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "shortcut", {| o | o:shortcut }, {| o, x | o:shortcut := x } }, ;
         { "style", {| o | o:style }, {| o, x | o:style := x } } }, ;
      {}, ;
      { ;
         { "isPopUp", {| o | o:isPopUp() } } } )

   s_Class( "POPUPMENU", s_NewMenu( PopUp( 1, 1, 6, 14 ) ), ;
      { ;
         { "border", {| o | o:border }, {| o, x | o:border := x } }, ;
         { "bottom", {| o | o:bottom }, {| o, x | o:bottom := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "left", {| o | o:left }, {| o, x | o:left := x } }, ;
         { "right", {| o | o:right }, {| o, x | o:right := x } }, ;
         { "top", {| o | o:top }, {| o, x | o:top := x } } }, ;
      { ;
         { "current", {| o | o:current }, {| o, x | o:current := x } }, ;
         { "itemCount", {| o | o:itemCount }, {| o, x | o:itemCount := x } }, ;
         { "width", {| o | o:width }, {| o, x | o:width := x } } }, ;
      { ;
         { "addItem", {| o | o:addItem( MenuItem( "B", {|| NIL } ) ) } }, ;
         { "close", {| o | o:close() } }, ;
         { "delItem", {| o | o:delItem( 9 ) } }, ;
         { "display", {| o | o:display() } }, ;
         { "getAccel", {| o | o:getAccel( 0 ) } }, ;
         { "getFirst", {| o | o:getFirst() } }, ;
         { "getItem", {| o | o:getItem( 1 ) } }, ;
         { "getLast", {| o | o:getLast() } }, ;
         { "getNext", {| o | o:getNext() } }, ;
         { "getPrev", {| o | o:getPrev() } }, ;
         { "getShortct", {| o | o:getShortct( 0 ) } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "insItem", {| o | o:insItem( 1, MenuItem( "C", {|| NIL } ) ) } }, ;
         { "isOpen", {| o | o:isOpen() } }, ;
         { "open", {| o | o:open() } }, ;
         { "select", {| o | o:select( 1 ) } }, ;
         { "setItem", {| o | o:setItem( 1, MenuItem( "D", {|| NIL } ) ) } } } )

   s_Class( "PUSHBUTTON", PushButton( 1, 1, "Ok" ), ;
      { ;
         { "bitmap", {| o | o:bitmap }, {| o, x | o:bitmap := x } }, ;
         { "bmpXOff", {| o | o:bmpXOff }, {| o, x | o:bmpXOff := x } }, ;
         { "bmpYOff", {| o | o:bmpYOff }, {| o, x | o:bmpYOff := x } }, ;
         { "caption", {| o | o:caption }, {| o, x | o:caption := x } }, ;
         { "capXOff", {| o | o:capXOff }, {| o, x | o:capXOff := x } }, ;
         { "capYOff", {| o | o:capYOff }, {| o, x | o:capYOff := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "col", {| o | o:col }, {| o, x | o:col := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "fBlock", {| o | o:fBlock }, {| o, x | o:fBlock := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "row", {| o | o:row }, {| o, x | o:row := x } }, ;
         { "sBlock", {| o | o:sBlock }, {| o, x | o:sBlock := x } }, ;
         { "sizeX", {| o | o:sizeX }, {| o, x | o:sizeX := x } }, ;
         { "sizeY", {| o | o:sizeY }, {| o, x | o:sizeY := x } }, ;
         { "style", {| o | o:style }, {| o, x | o:style := x } } }, ;
      { ;
         { "buffer", {| o | o:buffer }, {| o, x | o:buffer := x } }, ;
         { "hasFocus", {| o | o:hasFocus }, {| o, x | o:hasFocus := x } }, ;
         { "typeOut", {| o | o:typeOut }, {| o, x | o:typeOut := x } } }, ;
      { ;
         { "display", {| o | o:display() } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "killFocus", {| o | o:killFocus() } }, ;
         { "select", {| o | o:select() } }, ;
         { "setFocus", {| o | o:setFocus() } } } )

   s_Class( "RADIOBUTTO", RadioButto( 1, 1, "One" ), ;
      { ;
         { "bitmaps", {| o | o:bitmaps }, {| o, x | o:bitmaps := x } }, ;
         { "caption", {| o | o:caption }, {| o, x | o:caption := x } }, ;
         { "capCol", {| o | o:capCol }, {| o, x | o:capCol := x } }, ;
         { "capRow", {| o | o:capRow }, {| o, x | o:capRow := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "col", {| o | o:col }, {| o, x | o:col := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "fBlock", {| o | o:fBlock }, {| o, x | o:fBlock := x } }, ;
         { "row", {| o | o:row }, {| o, x | o:row := x } }, ;
         { "sBlock", {| o | o:sBlock }, {| o, x | o:sBlock := x } }, ;
         { "style", {| o | o:style }, {| o, x | o:style := x } } }, ;
      { ;
         { "buffer", {| o | o:buffer }, {| o, x | o:buffer := x } }, ;
         { "hasFocus", {| o | o:hasFocus }, {| o, x | o:hasFocus := x } } }, ;
      { ;
         { "display", {| o | o:display() } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "isAccel", {| o | o:isAccel( 0 ) } }, ;
         { "killFocus", {| o | o:killFocus() } }, ;
         { "select", {| o | o:select() } }, ;
         { "setFocus", {| o | o:setFocus() } } } )

   s_Class( "RADIOGROUP", s_NewGroup(), ;
      { ;
         { "bottom", {| o | o:bottom }, {| o, x | o:bottom := x } }, ;
         { "buffer", {| o | o:buffer }, {| o, x | o:buffer := x } }, ;
         { "capCol", {| o | o:capCol }, {| o, x | o:capCol := x } }, ;
         { "capRow", {| o | o:capRow }, {| o, x | o:capRow := x } }, ;
         { "caption", {| o | o:caption }, {| o, x | o:caption := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "coldBox", {| o | o:coldBox }, {| o, x | o:coldBox := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "fBlock", {| o | o:fBlock }, {| o, x | o:fBlock := x } }, ;
         { "hotBox", {| o | o:hotBox }, {| o, x | o:hotBox := x } }, ;
         { "itemCount", {| o | o:itemCount }, {| o, x | o:itemCount := x } }, ;
         { "left", {| o | o:left }, {| o, x | o:left := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "right", {| o | o:right }, {| o, x | o:right := x } }, ;
         { "top", {| o | o:top }, {| o, x | o:top := x } }, ;
         { "typeOut", {| o | o:typeOut }, {| o, x | o:typeOut := x } } }, ;
      { ;
         { "hasFocus", {| o | o:hasFocus }, {| o, x | o:hasFocus := x } } }, ;
      { ;
         { "addItem", {| o | o:addItem( RadioButto( 2, 2, "Two" ) ) } }, ;
         { "delItem", {| o | o:delItem( 9 ) } }, ;
         { "display", {| o | o:display() } }, ;
         { "getAccel", {| o | o:getAccel( 0 ) } }, ;
         { "getItem", {| o | o:getItem( 1 ) } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "insItem", {| o | o:insItem( 1, RadioButto( 3, 2, "Three" ) ) } }, ;
         { "killFocus", {| o | o:killFocus() } }, ;
         { "nextItem", {| o | o:nextItem() } }, ;
         { "prevItem", {| o | o:prevItem() } }, ;
         { "select", {| o | o:select( 1 ) } }, ;
         { "setColor", {| o | o:setColor( "W/N,W+/N,W/N,W+/N,W/N,W+/N,GR+/N" ) } }, ;
         { "setFocus", {| o | o:setFocus() } }, ;
         { "setStyle", {| o | o:setStyle( "(* )" ) } } } )

   s_Class( "SCROLLBAR", ScrollBar( 1, 8, 20 ), ;
      { ;
         { "bitmaps", {| o | o:bitmaps }, {| o, x | o:bitmaps := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "current", {| o | o:current }, {| o, x | o:current := x } }, ;
         { "end", {| o | o:end }, {| o, x | o:end := x } }, ;
         { "offset", {| o | o:offset }, {| o, x | o:offset := x } }, ;
         { "orient", {| o | o:orient }, {| o, x | o:orient := x } }, ;
         { "sBlock", {| o | o:sBlock }, {| o, x | o:sBlock := x } }, ;
         { "start", {| o | o:start }, {| o, x | o:start := x } }, ;
         { "style", {| o | o:style }, {| o, x | o:style := x } }, ;
         { "total", {| o | o:total }, {| o, x | o:total := x } } }, ;
      { ;
         { "barLength", {| o | o:barLength }, {| o, x | o:barLength := x } }, ;
         { "thumbPos", {| o | o:thumbPos }, {| o, x | o:thumbPos := x } } }, ;
      { ;
         { "display", {| o | o:display() } }, ;
         { "update", {| o | o:update() } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } } } )

   s_Class( "TBCOLUMN", TBColumnNew( "Head", {|| "x" } ), ;
      { ;
         { "block", {| o | o:block }, {| o, x | o:block := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "colorBlock", {| o | o:colorBlock }, {| o, x | o:colorBlock := x } }, ;
         { "colSep", {| o | o:colSep }, {| o, x | o:colSep := x } }, ;
         { "defColor", {| o | o:defColor }, {| o, x | o:defColor := x } }, ;
         { "footing", {| o | o:footing }, {| o, x | o:footing := x } }, ;
         { "footSep", {| o | o:footSep }, {| o, x | o:footSep := x } }, ;
         { "heading", {| o | o:heading }, {| o, x | o:heading := x } }, ;
         { "headSep", {| o | o:headSep }, {| o, x | o:headSep := x } }, ;
         { "picture", {| o | o:picture }, {| o, x | o:picture := x } }, ;
         { "postBlock", {| o | o:postBlock }, {| o, x | o:postBlock := x } }, ;
         { "preBlock", {| o | o:preBlock }, {| o, x | o:preBlock := x } }, ;
         { "width", {| o | o:width }, {| o, x | o:width := x } } }, ;
      {}, ;
      { ;
         { "setstyle", {| o | o:setstyle( 1, .T. ) } } } )

   s_Class( "TBROWSE", s_NewBrowse(), ;
      { ;
         { "autoLite", {| o | o:autoLite }, {| o, x | o:autoLite := x } }, ;
         { "border", {| o | o:border }, {| o, x | o:border := x } }, ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "colPos", {| o | o:colPos }, {| o, x | o:colPos := x } }, ;
         { "colSep", {| o | o:colSep }, {| o, x | o:colSep := x } }, ;
         { "footSep", {| o | o:footSep }, {| o, x | o:footSep := x } }, ;
         { "freeze", {| o | o:freeze }, {| o, x | o:freeze := x } }, ;
         { "goBottomBlock", {| o | o:goBottomBlock }, {| o, x | o:goBottomBlock := x } }, ;
         { "goTopBlock", {| o | o:goTopBlock }, {| o, x | o:goTopBlock := x } }, ;
         { "headSep", {| o | o:headSep }, {| o, x | o:headSep := x } }, ;
         { "hitBottom", {| o | o:hitBottom }, {| o, x | o:hitBottom := x } }, ;
         { "hitTop", {| o | o:hitTop }, {| o, x | o:hitTop := x } }, ;
         { "mColPos", {| o | o:mColPos }, {| o, x | o:mColPos := x } }, ;
         { "message", {| o | o:message }, {| o, x | o:message := x } }, ;
         { "mRowPos", {| o | o:mRowPos }, {| o, x | o:mRowPos := x } }, ;
         { "nBottom", {| o | o:nBottom }, {| o, x | o:nBottom := x } }, ;
         { "nLeft", {| o | o:nLeft }, {| o, x | o:nLeft := x } }, ;
         { "nRight", {| o | o:nRight }, {| o, x | o:nRight := x } }, ;
         { "nTop", {| o | o:nTop }, {| o, x | o:nTop := x } }, ;
         { "rowPos", {| o | o:rowPos }, {| o, x | o:rowPos := x } }, ;
         { "skipBlock", {| o | o:skipBlock }, {| o, x | o:skipBlock := x } }, ;
         { "stable", {| o | o:stable }, {| o, x | o:stable := x } } }, ;
      { ;
         { "colCount", {| o | o:colCount }, {| o, x | o:colCount := x } }, ;
         { "leftVisible", {| o | o:leftVisible }, {| o, x | o:leftVisible := x } }, ;
         { "rightVisible", {| o | o:rightVisible }, {| o, x | o:rightVisible := x } }, ;
         { "rowCount", {| o | o:rowCount }, {| o, x | o:rowCount := x } } }, ;
      { ;
         { "down", {| o | o:down() } }, ;
         { "end", {| o | o:end() } }, ;
         { "goBottom", {| o | o:goBottom() } }, ;
         { "goTop", {| o | o:goTop() } }, ;
         { "home", {| o | o:home() } }, ;
         { "left", {| o | o:left() } }, ;
         { "pageDown", {| o | o:pageDown() } }, ;
         { "pageUp", {| o | o:pageUp() } }, ;
         { "panEnd", {| o | o:panEnd() } }, ;
         { "panHome", {| o | o:panHome() } }, ;
         { "panLeft", {| o | o:panLeft() } }, ;
         { "panRight", {| o | o:panRight() } }, ;
         { "right", {| o | o:right() } }, ;
         { "up", {| o | o:up() } }, ;
         { "addColumn", {| o | o:addColumn( TBColumnNew( "B", {|| "b" } ) ) } }, ;
         { "applyKey", {| o | o:applyKey( K_DOWN ) } }, ;
         { "colorRect", {| o | o:colorRect( { 1, 1, 1, 1 }, { 1, 2 } ) } }, ;
         { "colWidth", {| o | o:colWidth( 1 ) } }, ;
         { "configure", {| o | o:configure() } }, ;
         { "deHilite", {| o | o:deHilite() } }, ;
         { "delColumn", {| o | o:delColumn( 1 ) } }, ;
         { "forceStable", {| o | o:forceStable() } }, ;
         { "getColumn", {| o | o:getColumn( 1 ) } }, ;
         { "hilite", {| o | o:hilite() } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "insColumn", {| o | o:insColumn( 1, TBColumnNew( "C", {|| "c" } ) ) } }, ;
         { "invalidate", {| o | o:invalidate() } }, ;
         { "refreshAll", {| o | o:refreshAll() } }, ;
         { "setColumn", {| o | o:setColumn( 1, TBColumnNew( "D", {|| "d" } ) ) } }, ;
         { "setKey", {| o | o:setKey( K_F2 ) } }, ;
         { "setstyle", {| o | o:setstyle( 1, .T. ) } }, ;
         { "stabilize", {| o | o:stabilize() } } } )

   s_Class( "TOPBARMENU", s_NewMenu( TopBar( 0, 0, 30 ) ), ;
      { ;
         { "cargo", {| o | o:cargo }, {| o, x | o:cargo := x } }, ;
         { "colorSpec", {| o | o:colorSpec }, {| o, x | o:colorSpec := x } }, ;
         { "current", {| o | o:current }, {| o, x | o:current := x } }, ;
         { "left", {| o | o:left }, {| o, x | o:left := x } }, ;
         { "right", {| o | o:right }, {| o, x | o:right := x } }, ;
         { "row", {| o | o:row }, {| o, x | o:row := x } } }, ;
      { ;
         { "itemCount", {| o | o:itemCount }, {| o, x | o:itemCount := x } } }, ;
      { ;
         { "addItem", {| o | o:addItem( MenuItem( "B", {|| NIL } ) ) } }, ;
         { "delItem", {| o | o:delItem( 9 ) } }, ;
         { "display", {| o | o:display() } }, ;
         { "getFirst", {| o | o:getFirst() } }, ;
         { "getItem", {| o | o:getItem( 1 ) } }, ;
         { "getLast", {| o | o:getLast() } }, ;
         { "getNext", {| o | o:getNext() } }, ;
         { "getPrev", {| o | o:getPrev() } }, ;
         { "getAccel", {| o | o:getAccel( 0 ) } }, ;
         { "hitTest", {| o | o:hitTest( 0, 0 ) } }, ;
         { "insItem", {| o | o:insItem( 1, MenuItem( "C", {|| NIL } ) ) } }, ;
         { "select", {| o | o:select( 1 ) } }, ;
         { "setItem", {| o | o:setItem( 1, MenuItem( "D", {|| NIL } ) ) } } } )

   // Values from the documentation
   oGet := s_NewGet()
   s_Check( "Get:pos after setFocus()", oGet:pos, 1 )
   s_Check( "Get:original after setFocus()", oGet:original, s_cText )
   s_Check( "Get:type", oGet:type, "C" )
   oGet:buffer := "xyzdef"
   s_Check( "Get:buffer with the focus", oGet:buffer, "xyzdef" )
   oGet:killFocus()
   oGet:buffer := "ignored"
   s_Check( "Get:buffer without the focus", oGet:buffer, NIL )
   s_Check( "Get:pos without the focus", oGet:pos, NIL )
   s_Check( "Get:original without the focus", oGet:original, NIL )
   s_Check( "Get:decPos without the focus", oGet:decPos, NIL )

   oGroup := s_NewGroup()
   oGroup:addItem( RadioButto( 3, 2, "Two" ) )
   oGroup:buffer := 2
   s_Check( "RadioGroup:buffer := 2", oGroup:buffer, 2 )
   s_Check( "RadioGroup:buffer := 2 selects the button", oGroup:getItem( 2 ):buffer, .T. )
   oGroup:buffer := 1
   s_Check( "RadioGroup:buffer := 1 leaves the button", oGroup:getItem( 2 ):buffer, .F. )
   oGroup:itemCount := 1
   s_Check( "RadioGroup:itemCount := 1", oGroup:itemCount, 1 )
   s_Check( "RadioGroup:itemCount := 5 is an error", s_Fails( {|| oGroup:itemCount := 5 } ), .T. )
   oGroup:typeOut := .T.
   s_Check( "RadioGroup:typeOut := .T.", oGroup:typeOut, .T. )

   oBrowse := s_NewBrowse()
   oBrowse:mRowPos := 3
   oBrowse:mColPos := 1
   s_Check( "TBrowse:mRowPos := 3", oBrowse:mRowPos, 3 )
   s_Check( "TBrowse:mColPos := 1", oBrowse:mColPos, 1 )

   oBrowse := TBrowseDB( 1, 1, 10, 30 )
   s_Check( "TBrowseDB(): class", oBrowse:className(), "TBROWSE" )
   s_Check( "TBrowseDB(): no columns", oBrowse:colCount, 0 )
   s_Check( "TBrowseDB(): skipBlock", ValType( oBrowse:skipBlock ), "B" )
   dbCreate( "clscls", { { "NUMBER", "N", 4, 0 } } )
   dbUseArea( .T., NIL, "clscls", "CLSCLS", .F. )
   s_Check( "TBrowseDB(): skip in an empty file", Eval( oBrowse:skipBlock, 1 ), 0 )
   dbAppend()
   dbAppend()
   dbAppend()
   Eval( oBrowse:goTopBlock )
   s_Check( "TBrowseDB(): goTopBlock", RecNo(), 1 )
   s_Check( "TBrowseDB(): skip past the end", Eval( oBrowse:skipBlock, 5 ), 2 )
   s_Check( "TBrowseDB(): the last record", RecNo(), 3 )
   s_Check( "TBrowseDB(): skip past the top", Eval( oBrowse:skipBlock, -5 ), -2 )
   s_Check( "TBrowseDB(): the first record", RecNo(), 1 )
   Eval( oBrowse:goBottomBlock )
   s_Check( "TBrowseDB(): goBottomBlock", RecNo(), 3 )
   dbCloseArea()
   FErase( "clscls.dbf" )

   OutStd( IIF( s_nBad == 0, "ALL OK", "ERRORS: " + LTrim( Str( s_nBad ) ) ) + Chr( 10 ) )

RETURN

// The name, the variables and the methods of one class
STATIC PROCEDURE s_Class( cClass, oObject, aAssignable, aReadOnly, aMethods )

   LOCAL nBad := s_nBad
   LOCAL aMember
   LOCAL xValue

   s_Check( cClass + ":className()", oObject:className(), cClass )

   FOR EACH aMember IN aAssignable
      IF s_Fails( {|| xValue := Eval( aMember[ 2 ], oObject ) } )
         s_Bad( cClass + ":" + aMember[ 1 ] + " is missing" )
      ELSE
         xValue := IIF( xValue == NIL, s_Value( aMember[ 1 ] ), xValue )
         IF s_Fails( {|| Eval( aMember[ 3 ], oObject, xValue ) } )
            s_Bad( cClass + ":" + aMember[ 1 ] + " is not assignable" )
         ENDIF
      ENDIF
   NEXT

   FOR EACH aMember IN aReadOnly
      IF s_Fails( {|| xValue := Eval( aMember[ 2 ], oObject ) } )
         s_Bad( cClass + ":" + aMember[ 1 ] + " is missing" )
      ELSEIF ! s_Fails( {|| Eval( aMember[ 3 ], oObject, xValue ) } )
         s_Bad( cClass + ":" + aMember[ 1 ] + " is assignable" )
      ENDIF
   NEXT

   FOR EACH aMember IN aMethods
      IF s_Fails( {|| Eval( aMember[ 2 ], oObject ) } )
         s_Bad( cClass + ":" + aMember[ 1 ] + "() fails" )
      ENDIF
   NEXT

   OutStd( PadR( cClass, 12 ) + IIF( nBad == s_nBad, "OK", "ERROR" ) + Chr( 10 ) )

RETURN

// A value for a variable that starts as NIL
STATIC FUNCTION s_Value( cName )

   IF Right( Upper( cName ), 5 ) == "BLOCK" .OR. cName == "reader"
      RETURN {|| NIL }
   ENDIF

   IF cName == "width"
      RETURN 10
   ENDIF

   IF cName == "vScroll"
      RETURN ScrollBar( 1, 4, 12 )
   ENDIF

RETURN IIF( cName $ "bitmaps,defColor,args,subscript", { 1, 2 }, "" )

STATIC FUNCTION s_NewGet()

   LOCAL oGet := GetNew( 2, 2, {| x | IIF( x == NIL, s_cText, s_cText := x ) }, "s_cText" )

   oGet:setFocus()

RETURN oGet

STATIC FUNCTION s_NewList()

   LOCAL oList := ListBox( 1, 1, 5, 12 )

   oList:addItem( "A" )

RETURN oList

STATIC FUNCTION s_NewGroup()

   LOCAL oGroup := RadioGroup( 1, 1, 6, 12 )

   oGroup:addItem( RadioButto( 2, 2, "One" ) )

RETURN oGroup

STATIC FUNCTION s_NewMenu( oMenu )

   oMenu:addItem( MenuItem( "A", {|| NIL } ) )

RETURN oMenu

STATIC FUNCTION s_NewBrowse()

   LOCAL oBrowse := TBrowseNew( 1, 1, 10, 30 )

   oBrowse:skipBlock     := {| n | s_Skip( n ) }
   oBrowse:goTopBlock    := {|| s_nRow := 1 }
   oBrowse:goBottomBlock := {|| s_nRow := 20 }
   oBrowse:addColumn( TBColumnNew( "A", {|| s_nRow } ) )
   oBrowse:forceStable()

RETURN oBrowse

STATIC FUNCTION s_Skip( nRows )

   LOCAL nOld := s_nRow

   s_nRow := Max( 1, Min( 20, s_nRow + nRows ) )

RETURN s_nRow - nOld

STATIC FUNCTION s_Fails( bAction )

   LOCAL lFails := .F.
   LOCAL bError := ErrorBlock( {| oError | Break( oError ) } )

   BEGIN SEQUENCE
      Eval( bAction )
   RECOVER
      lFails := .T.
   ENDSEQUENCE
   ErrorBlock( bError )

RETURN lFails

STATIC PROCEDURE s_Check( cTitle, xResult, xExpected )

   IF !( ValType( xResult ) == ValType( xExpected ) .AND. xResult == xExpected )
      s_Bad( cTitle )
   ENDIF

RETURN

STATIC PROCEDURE s_Bad( cText )

   s_nBad++
   OutStd( "  " + cText + Chr( 10 ) )

RETURN
