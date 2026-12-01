/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-wtui-core.h
 *
 */

/* The core of the screen drivers. The drivers come 1:1 from xDev-WTUI and use the names without X_ and x_;
   this file gives them the names of xDev until the rebuild of xDev removes the prefixes. */

#ifndef XDEV_WTUI_CORE_H
#define XDEV_WTUI_CORE_H

#include "platform.h"
#include "terminal.h"
#include "gtinfo.h"
#include "gfxdef.h"
#include "../../include/xdev/inkey.ch"
#include "../../include/xdev/setcurs.ch"

/* ---------------------------------------------------------------------------------------------
   Names without X_ and x_
   --------------------------------------------------------------------------------------------- */

#define OS_WINDOWS X_OS_WINDOWS
#define OS_LINUX   X_OS_LINUX

#define MIN X_MIN
#define MAX X_MAX

#define ITEM          X_ITEM
#define ITEM_NIL_INIT X_ITEM_NIL_INIT
#define ITEM_TYPERAW  X_ITEM_TYPERAW
#define IT_ARRAY      X_IT_ARRAY
#define IT_LOGICAL    X_IT_LOGICAL
#define IT_NUMERIC    X_IT_NUMERIC
#define IT_STRING     X_IT_STRING
#define IS_ARRAY      X_IS_ARRAY
#define IS_LOGICAL    X_IS_LOGICAL
#define IS_NIL        X_IS_NIL
#define IS_NUMERIC    X_IS_NUMERIC
#define IS_STRING     X_IS_STRING

#define ItemArrayNew    x_itemArrayNew
#define ItemClear       x_itemClear
#define ItemGetCLen     x_itemGetCLen
#define ItemGetCPtr     x_itemGetCPtr
#define ItemGetL        x_itemGetL
#define ItemGetND       x_itemGetND
#define ItemGetNI       x_itemGetNI
#define ItemGetPtr      x_itemGetPtr
#define itemGetStrUTF8  x_itemGetStrUTF8
#define ItemNew         x_itemNew
#define ItemPutC        x_itemPutC
#define ItemPutCL       x_itemPutCL
#define ItemPutCLPtr    x_itemPutCLPtr
#define ItemPutL        x_itemPutL
#define ItemPutND       x_itemPutND
#define ItemPutNI       x_itemPutNI
#define ItemPutNInt     x_itemPutNInt
#define ItemPutPtr      x_itemPutPtr
#define ItemPutStrUTF8  x_itemPutStrUTF8
#define ItemRelease     x_itemRelease
#define ArrayAdd        x_arrayAdd
#define ArrayGetItemPtr x_arrayGetItemPtr
#define ArrayGetNI      x_arrayGetNI
#define arrayGetStrUTF8 x_arrayGetStrUTF8
#define ArrayLen        x_arrayLen
#define ArrayNew        x_arrayNew
#define ArraySet        x_arraySet
#define ArraySetNI      x_arraySetNI
#define arraySetStrUTF8 x_arraySetStrUTF8

#define xfree       x_xfree
#define xgrab       x_xgrab
#define xgrabArray  x_xgrabArray
#define xgrabz      x_xgrabz
#define xgrabzArray x_xgrabzArray
#define xmemdup     x_xmemdup
#define xrealloc    x_xrealloc
#define xstrdup     x_strdup

#define utf16ToUtf8Alloc x_utf16ToUtf8Alloc
#define utf8Decode       x_utf8Decode
#define utf8Encode       x_utf8Encode
#define utf8ToU16        x_utf8ToU16
#define utf8ToUtf16Alloc x_utf8ToUtf16Alloc
#define utf8Validate     x_utf8Validate

#define quitRaise x_quitRaise

#define GT_BASE          X_GT_BASE
#define GT_CELL          X_GT_CELL
#define GT_FUNCS         X_GT_FUNCS
#define GT_INFO          X_GT_INFO
#define GT_INIT          X_GT_INIT
#define GT_RGB_DEFAULT   X_GT_RGB_DEFAULT
#define GT_CURSOR_BLINK  X_GT_CURSOR_BLINK
#define gtRegister       x_gtRegister

#define GTSELF_DISPBEGIN                X_GTSELF_DISPBEGIN
#define GTSELF_DISPCOUNT                X_GTSELF_DISPCOUNT
#define GTSELF_DISPEND                  X_GTSELF_DISPEND
#define GTSELF_EXPOSEAREA               X_GTSELF_EXPOSEAREA
#define GTSELF_GETSCRCHAR               X_GTSELF_GETSCRCHAR
#define GTSELF_GETSCRCURSOR             X_GTSELF_GETSCRCURSOR
#define GTSELF_MOUSEGETDOUBLECLICKSPEED X_GTSELF_MOUSEGETDOUBLECLICKSPEED
#define GTSELF_RESIZE                   X_GTSELF_RESIZE
#define GTSELF_SEMICOLD                 X_GTSELF_SEMICOLD
#define GTSELF_SETFLAG                  X_GTSELF_SETFLAG

/* The settings of gtInfo() under the names of xDev-WTUI */
#define GT_ALTENTER              GTI_ALTENTER
#define GT_CARGO                 GTI_CARGO
#define GT_CLIPBOARDDATA         GTI_CLIPBOARDDATA
#define GT_CLIPBOARDPASTE        GTI_CLIPBOARDPASTE
#define GT_CLOSABLE              GTI_CLOSABLE
#define GT_CLOSEMODE             GTI_CLOSEMODE
#define GT_COMPATBUFFER          GTI_COMPATBUFFER
#define GT_CONTENTSCALE          GTI_CONTENTSCALE
#define GT_CURSORBLINKRATE       GTI_CURSORBLINKRATE
#define GT_DESKTOPCOLS           GTI_DESKTOPCOLS
#define GT_DESKTOPDEPTH          GTI_DESKTOPDEPTH
#define GT_DESKTOPHEIGHT         GTI_DESKTOPHEIGHT
#define GT_DESKTOPROWS           GTI_DESKTOPROWS
#define GT_DESKTOPWIDTH          GTI_DESKTOPWIDTH
#define GT_DISPIMAGE             GTI_DISPIMAGE
#define GT_DISPLAYSCALE          GTI_DISPLAYSCALE
#define GT_ERRORFD               GTI_ERRORFD
#define GT_EXPOSEAREA            GTI_EXPOSEAREA
#define GT_FILEDIALOG            GTI_FILEDIALOG
#define GT_FONTATTRIBUTE         GTI_FONTATTRIBUTE
#define GT_FONTA_CLRBKG          GTI_FONTA_CLRBKG
#define GT_FONTA_CTRLCHARS       GTI_FONTA_CTRLCHARS
#define GT_FONTA_DRAWBOX         GTI_FONTA_DRAWBOX
#define GT_FONTA_FIXMETRIC       GTI_FONTA_FIXMETRIC
#define GT_FONTA_NOSTRETCH       GTI_FONTA_NOSTRETCH
#define GT_FONTNAME              GTI_FONTNAME
#define GT_FONTQUALITY           GTI_FONTQUALITY
#define GT_FONTQ_DRAFT           GTI_FONTQ_DRAFT
#define GT_FONTQ_HIGH            GTI_FONTQ_HIGH
#define GT_FONTQ_NORMAL          GTI_FONTQ_NORMAL
#define GT_FONTSEL               GTI_FONTSEL
#define GT_FONTSIZE              GTI_FONTSIZE
#define GT_FONTWEIGHT            GTI_FONTWEIGHT
#define GT_FONTWIDTH             GTI_FONTWIDTH
#define GT_FONTW_BOLD            GTI_FONTW_BOLD
#define GT_FONTW_NORMAL          GTI_FONTW_NORMAL
#define GT_FONTW_THIN            GTI_FONTW_THIN
#define GT_GETWIN                GTI_GETWIN
#define GT_ICONFILE              GTI_ICONFILE
#define GT_ICONRES               GTI_ICONRES
#define GT_INKEYFILTER           GTI_INKEYFILTER
#define GT_INKEYREAD             GTI_INKEYREAD
#define GT_INPUTFD               GTI_INPUTFD
#define GT_ISCTWIN               GTI_ISCTWIN
#define GT_ISFULLSCREEN          GTI_ISFULLSCREEN
#define GT_ISGRAPHIC             GTI_ISGRAPHIC
#define GT_ISMULTIWIN            GTI_ISMULTIWIN
#define GT_ISSCREENPOS           GTI_ISSCREENPOS
#define GT_ISUNICODE             GTI_ISUNICODE
#define GT_KBDSHIFTS             GTI_KBDSHIFTS
#define GT_KBDSUPPORT            GTI_KBDSUPPORT
#define GT_KBD_ALT               GTI_KBD_ALT
#define GT_KBD_CAPSLOCK          GTI_KBD_CAPSLOCK
#define GT_KBD_CTRL              GTI_KBD_CTRL
#define GT_KBD_INSERT            GTI_KBD_INSERT
#define GT_KBD_KEYPAD            GTI_KBD_KEYPAD
#define GT_KBD_LALT              GTI_KBD_LALT
#define GT_KBD_LCTRL             GTI_KBD_LCTRL
#define GT_KBD_LSHIFT            GTI_KBD_LSHIFT
#define GT_KBD_LWIN              GTI_KBD_LWIN
#define GT_KBD_MENU              GTI_KBD_MENU
#define GT_KBD_NUMLOCK           GTI_KBD_NUMLOCK
#define GT_KBD_RALT              GTI_KBD_RALT
#define GT_KBD_RCTRL             GTI_KBD_RCTRL
#define GT_KBD_RSHIFT            GTI_KBD_RSHIFT
#define GT_KBD_RWIN              GTI_KBD_RWIN
#define GT_KBD_SCROLOCK          GTI_KBD_SCROLOCK
#define GT_KBD_SHIFT             GTI_KBD_SHIFT
#define GT_LOGICALHEIGHT         GTI_LOGICALHEIGHT
#define GT_LOGICALWIDTH          GTI_LOGICALWIDTH
#define GT_MAXIMIZED             GTI_MAXIMIZED
#define GT_MINIMIZED             GTI_MINIMIZED
#define GT_MOUSEPOS_XY           GTI_MOUSEPOS_XY
#define GT_MOUSESTATUS           GTI_MOUSESTATUS
#define GT_MSGBOX                GTI_MSGBOX
#define GT_NEWWIN                GTI_NEWWIN
#define GT_ONLINE                GTI_ONLINE
#define GT_OPENURL               GTI_OPENURL
#define GT_OUTPUTFD              GTI_OUTPUTFD
#define GT_OUTPUTHEIGHT          GTI_OUTPUTHEIGHT
#define GT_OUTPUTWIDTH           GTI_OUTPUTWIDTH
#define GT_PALETTE               GTI_PALETTE
#define GT_PIXELDENSITY          GTI_PIXELDENSITY
#define GT_REDRAWMAX             GTI_REDRAWMAX
#define GT_RENDERERNAME          GTI_RENDERERNAME
#define GT_RESIZABLE             GTI_RESIZABLE
#define GT_RESIZEBLOCK           GTI_RESIZEBLOCK
#define GT_RESIZEFONT            GTI_RESIZEFONT
#define GT_RESIZEMODE_FONT       X_GTI_RESIZEMODE_FONT
#define GT_RESIZEMODE_ROWS       X_GTI_RESIZEMODE_ROWS
#define GT_RESIZESTEP            GTI_RESIZESTEP
#define GT_SCREENDEPTH           GTI_SCREENDEPTH
#define GT_SCREENHEIGHT          GTI_SCREENHEIGHT
#define GT_SCREENSIZE            GTI_SCREENSIZE
#define GT_SCREENWIDTH           GTI_SCREENWIDTH
#define GT_SELECTCOPY            GTI_SELECTCOPY
#define GT_SETPOS_ROWCOL         GTI_SETPOS_ROWCOL
#define GT_SETPOS_XY             GTI_SETPOS_XY
#define GT_SETWIN                GTI_SETWIN
#define GT_SOUND                 GTI_SOUND
#define GT_STDERRCON             GTI_STDERRCON
#define GT_STDOUTCON             GTI_STDOUTCON
#define GT_SYSMENUADD            GTI_SYSMENUADD
#define GT_SYSTEMTHEME           GTI_SYSTEMTHEME
#define GT_VERSION               GTI_VERSION
#define GT_VIEWMAXHEIGHT         GTI_VIEWMAXHEIGHT
#define GT_VIEWMAXWIDTH          GTI_VIEWMAXWIDTH
#define GT_VIEWPORTHEIGHT        GTI_VIEWPORTHEIGHT
#define GT_VIEWPORTWIDTH         GTI_VIEWPORTWIDTH
#define GT_WINDOWALWAYSONTOP     GTI_WINDOWALWAYSONTOP
#define GT_WINDOWBORDERED        GTI_WINDOWBORDERED
#define GT_WINDOWHEIGHT          GTI_WINDOWHEIGHT
#define GT_WINDOWOPACITY         GTI_WINDOWOPACITY
#define GT_WINDOWWIDTH           GTI_WINDOWWIDTH
#define GT_WINHANDLE             GTI_WINHANDLE
#define GT_WINTITLE              GTI_WINTITLE

#define DEFAULT_INKEY_BUFSIZE X_DEFAULT_INKEY_BUFSIZE
#define INKEY_EXT_VALMASK     X_INKEY_EXT_VALMASK
#define INKEY_ISMOUSEKEY      X_INKEY_ISMOUSEKEY
#define INKEY_ISMOUSEPOS      X_INKEY_ISMOUSEPOS
#define INKEY_NEW_KEY         X_INKEY_NEW_KEY
#define INKEY_NEW_MKEY        X_INKEY_NEW_MKEY
#define INKEY_NEW_MPOS        X_INKEY_NEW_MPOS
#define INKEY_NEW_UNICODEF    X_INKEY_NEW_UNICODEF

#define MBUTTON_LEFT   X_MBUTTON_LEFT
#define MBUTTON_MIDDLE X_MBUTTON_MIDDLE
#define MBUTTON_RIGHT  X_MBUTTON_RIGHT

/* ---------------------------------------------------------------------------------------------
   Shared by the drivers (core.c)
   --------------------------------------------------------------------------------------------- */

/* The driver of a program built with one driver; xDev chooses the driver with gtRegister() */
extern const GT_INIT *const gtDriver;

/* GTI_FONTA_DRAWBOX: the arms of the box drawing characters U+2500 to U+257F, two bits for each arm
   (up, right, down, left from the lowest bits): 0 none, 1 light, 2 heavy, 3 double */
extern const uint8_t gtBoxArms[0x80];

/* GTI_FONTA_DRAWBOX: quadrants of U+2596 to U+259F, 1 upper left, 2 upper right, 4 lower left, 8 lower right */
extern const uint8_t gtBoxQuadrants[10];

/* The default palette of the drivers: red, green and blue of the 16 colors */
extern const uint8_t gtDefaultColors[16][3];

/* The four neighbours visited by GFX_FLOODFILL */
extern const int gtFloodDX[4];
extern const int gtFloodDY[4];

/* The screen of a new window and the limits of its size */
#define GT_DEFAULT_ROWS 25
#define GT_DEFAULT_COLS 80
#define GT_MIN_ROWS     1
#define GT_MIN_COLS     1
#define GT_MAX_ROWS     256
#define GT_MAX_COLS     256

int     gtPaletteValue( const uint8_t color[3] );
int     gtSetPaletteValue( uint8_t color[3], int64_t value );
int     gtInfoPalette( GT_INFO *info, uint8_t colors[16][3] );
void    gtCellColors( GT_BASE *gt, uint8_t colors[16][3], int row, int col, int color, uint32_t *fore, uint32_t *back );
int     gtInfoInteger( ITEM *item, int minimum, int maximum, int64_t *value );
void    gtInfoPairResult( GT_INFO *info, int first, int second );
int64_t gtEllipseOffset( int64_t position, int center, int radius, int otherRadius );
void    gtResizeNotify( GT_BASE *gt );

#endif /* XDEV_WTUI_CORE_H */
