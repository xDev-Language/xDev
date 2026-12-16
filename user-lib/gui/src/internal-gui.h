/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui.h
 *
 */

#ifndef INTERNAL_GUI_H
#define INTERNAL_GUI_H

#ifndef UNICODE
   #define UNICODE
#endif
#ifndef _UNICODE
   #define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>

#include "platform.h"
#include "internal.h"
#include "classes.h"

#if !OS_WINDOWS
   #error "xDev GUI requires Windows"
#endif

/* ---------------------------------------------------------------------------------------------
   Types
   --------------------------------------------------------------------------------------------- */

/* Kinds of controls */
typedef enum
{
   GUI_LABEL = 1,
   GUI_EDIT,
   GUI_MEMO,
   GUI_BUTTON,
   GUI_CHECKBOX,
   GUI_RADIO,
   GUI_GROUPBOX,
   GUI_LISTBOX,
   GUI_COMBOBOX,
   GUI_PROGRESSBAR,
   GUI_STATUSBAR,
   GUI_DATEPICKER,
   GUI_SLIDER,
   GUI_TABCONTROL,
   GUI_LISTVIEW,
   GUI_TREEVIEW,
   GUI_TOOLBAR,
   GUI_BROWSE,
   GUI_GETMEMO
} GUI_KIND;

/* Colors of a window or a control */
typedef enum
{
   GUI_COLOR_FOREGROUND,
   GUI_COLOR_BACKGROUND,
   GUI_COLOR_HOVERFOREGROUND,
   GUI_COLOR_HOVERBACKGROUND,
   GUI_COLOR_PRESSFOREGROUND,
   GUI_COLOR_PRESSBACKGROUND,
   GUI_COLOR_COUNT
} GUI_COLOR;

/* Colors of a browse */
typedef enum
{
   GUI_GRID_HEADBACKGROUND,
   GUI_GRID_HEADFOREGROUND,
   GUI_GRID_HEADLINE,
   GUI_GRID_BACKGROUND,
   GUI_GRID_ALTERNATEBACKGROUND,
   GUI_GRID_FOREGROUND,
   GUI_GRID_LINE,
   GUI_GRID_CURSORBACKGROUND,
   GUI_GRID_CURSORFOREGROUND,
   GUI_GRID_INACTIVECURSOR,
   GUI_GRID_CHECKFOREGROUND,
   GUI_GRID_COLORS
} GUI_GRID_COLOR;

/* Colors of a sidebar */
typedef enum
{
   GUI_SIDEBAR_COLOR_BAR,
   GUI_SIDEBAR_COLOR_ACCENT,
   GUI_SIDEBAR_COLOR_COUNT
} GUI_SIDEBAR_COLOR;

/* Kinds of windows */
typedef enum
{
   GUI_WINDOW_TOP,
   GUI_WINDOW_DIALOG,
   GUI_WINDOW_PAGE,
   GUI_WINDOW_PANEL
} GUI_WINDOW_KIND;

/* Values of a slider */
typedef enum
{
   GUI_RANGE_VALUE,
   GUI_RANGE_MINIMUM,
   GUI_RANGE_MAXIMUM
} GUI_RANGE;

/* Position and size */
typedef enum
{
   GUI_X,
   GUI_Y,
   GUI_WIDTH,
   GUI_HEIGHT
} GUI_BOUND;

/* Kinds of message boxes */
typedef enum
{
   GUI_MESSAGE_INFO = 1,
   GUI_MESSAGE_WARNING,
   GUI_MESSAGE_ERROR,
   GUI_MESSAGE_YESNO
} GUI_MESSAGE;

/* Menus drawn in the extended style: a picture strip at the left of drop-down menus and a gradient under the
   commands of the menu bar; the colors of the selection are those of Office XP */
typedef struct
{
   wchar_t *text;
   wchar_t *shortcut;
   HIMAGELIST image;
   int bar;
   int separator;
} GUI_MENUITEM;

/* A running timer and its xDev object */
typedef struct
{
   HWND window;
   UINT_PTR id;
   ITEM *timer;
} GUI_TIMER;

/* Events the library gives to the C functions of its classes; they are not messages of the classes */
typedef enum
{
   GUI_EVENT_CREATE,
   GUI_EVENT_DETACH,
   GUI_EVENT_COMMAND,
   GUI_EVENT_NOTIFY,
   GUI_EVENT_VALID,
   GUI_EVENT_KEY,
   GUI_EVENT_MENUWHEN,
   GUI_EVENT_POPUP,
   GUI_EVENT_NAVIGATE,
   GUI_EVENT_ROW,
   GUI_EVENT_BROWSE,
   GUI_EVENT_TOGGLE,
   GUI_EVENT_CHANGE,
   GUI_EVENT_TIMER,
   GUI_EVENT_ITEM,
   GUI_EVENT_COUNT
} GUI_EVENT;

/* ---------------------------------------------------------------------------------------------
   Arguments, results and errors
   --------------------------------------------------------------------------------------------- */

void guiRaise( CALL_CTX *ctx, const char *operation );
void guiRaiseWin32( CALL_CTX *ctx, const char *operation, DWORD error );
wchar_t *guiText( CALL_CTX *ctx, const ITEM *item, const char *operation );
void guiReturnSelf( CALL_CTX *ctx );
void guiReturnWindowText( CALL_CTX *ctx, HWND window );
HWND guiSelfHandle( CALL_CTX *ctx, const char *operation );
HWND guiObjectWindow( CALL_CTX *ctx, const ITEM *object, const char *operation );
HWND guiObjectControl( CALL_CTX *ctx, const ITEM *object, const char *operation );
HMENU guiObjectMenu( CALL_CTX *ctx, const ITEM *object, const char *operation );
void guiEvent( CALL_CTX *ctx, size_t slot );
void guiHandlerAdd( CLASS_HANDLE classHandle, GUI_EVENT event, METHODPTR function );
int guiHandlerCall( ITEM *result, ITEM *object, GUI_EVENT event, int32_t argc, const ARG *args );
int guiNotify( ITEM *object, const char *message, ITEM *result, int argc, const int64_t *values );
int guiNotifyEvent( ITEM *object, GUI_EVENT event, ITEM *result, int argc, const int64_t *values );

/* ---------------------------------------------------------------------------------------------
   DPI, fonts and colors
   --------------------------------------------------------------------------------------------- */

int guiScale( int value, UINT dpi );
HFONT guiFont( UINT dpi );
COLORREF guiMix( COLORREF first, COLORREF second, int amount );

/* ---------------------------------------------------------------------------------------------
   Windows
   --------------------------------------------------------------------------------------------- */

void guiWindowNew( CALL_CTX *ctx );
void guiWindowCreate( CALL_CTX *ctx );
void guiDialogNew( CALL_CTX *ctx );
void guiPanelNew( CALL_CTX *ctx );
void guiWindowSetKey( CALL_CTX *ctx, HWND window, ITEM *blocks );
void guiWindowFocusNext( HWND window, int previous );
int guiWindowRead( HWND window, const HWND *gets, size_t count, int first );
void guiWindowEndRead( int save );
int guiWindowControl( CALL_CTX *ctx, HWND window, const char *name );
void guiDialogRun( CALL_CTX *ctx, HWND dialog );
void guiWindowSetMenu( CALL_CTX *ctx, HWND window, HMENU menu );
int guiWindowSizable( HWND window );
void guiWindowSetSizable( HWND window, int sizable );
void guiWindowRunMenu( CALL_CTX *ctx, int id );
int guiClientSize( HWND window, GUI_BOUND part );
void guiSetClientSize( CALL_CTX *ctx, HWND window, GUI_BOUND part, int value );
void guiWindowColor( CALL_CTX *ctx, GUI_COLOR part );
void guiWindowSetColor( CALL_CTX *ctx, GUI_COLOR part );
void guiCenter( HWND window );
void guiWindowSetIcon( CALL_CTX *ctx, HWND window, const ITEM *file );
void guiShow( HWND window, int visible );
void guiDestroy( HWND window );
void guiRun( CALL_CTX *ctx, HWND window );

/* ---------------------------------------------------------------------------------------------
   Menus
   --------------------------------------------------------------------------------------------- */

HMENU guiMenuCreate( CALL_CTX *ctx, int popup );
int guiMenuAdd( CALL_CTX *ctx, HMENU menu, const ITEM *text, const ITEM *action, const ITEM *shortcut,
                const ITEM *image, const ITEM *when );
void guiWindowMenuWhen( CALL_CTX *ctx, HMENU menu );
void guiMenuAddMenu( CALL_CTX *ctx, HMENU menu, const ITEM *text, HMENU submenu, const ITEM *image );
void guiMenuAddSubmenu( CALL_CTX *ctx, HMENU menu, const ITEM *text, const ITEM *image );
int guiMenuStyle( int extended, int imageSize );
void guiMenuSeparator( CALL_CTX *ctx, HMENU menu );
void guiSetContextMenu( CALL_CTX *ctx, size_t slot, const char *operation );

/* ---------------------------------------------------------------------------------------------
   Controls
   --------------------------------------------------------------------------------------------- */

LRESULT guiSend( HWND window, UINT message, WPARAM wParam, LPARAM lParam );
void guiControlNew( CALL_CTX *ctx, GUI_KIND kind, int width, int height, int hasText );
void guiGetNew( CALL_CTX *ctx );
void guiSayNew( CALL_CTX *ctx );
void guiStatusBarNew( CALL_CTX *ctx );
int guiStatusBarAdd( CALL_CTX *ctx, HWND status, int width, const ITEM *text, int raised );
void guiStatusBarSetText( CALL_CTX *ctx, HWND status, int panel, const ITEM *text );
void guiControlCreate( CALL_CTX *ctx );
void guiControlDestroy( HWND control );
int guiLabelBorder( HWND label );
void guiLabelSetBorder( HWND label, int border );
void guiLabelAddLineAfter( HWND label, int color );
int guiLabelAlign( HWND label );
void guiLabelSetAlign( HWND label, int align );
int guiControlColor( HWND control );
void guiGetColor( CALL_CTX *ctx, const char *operation );
void guiSetColor( CALL_CTX *ctx, const char *operation );
void guiControlDetach( CALL_CTX *ctx );
void guiWindowDetach( CALL_CTX *ctx );
void guiSetText( CALL_CTX *ctx, HWND window, const ITEM *text );
void guiSetFont( CALL_CTX *ctx, HWND window, const ITEM *font );
int guiFocused( HWND window );
void guiSetVisible( HWND window, int visible );
void guiSetEnabled( HWND window, int enabled );
void guiSetFocus( HWND window );
int guiBounds( HWND window, GUI_BOUND part );
void guiSetBounds( CALL_CTX *ctx, HWND window, GUI_BOUND part, int value );
void guiSetToolTip( CALL_CTX *ctx, HWND control, const ITEM *text );
int guiReadOnly( HWND window );
void guiSetReadOnly( HWND window, int readOnly );
int guiMaxLength( HWND window );
void guiSetMaxLength( HWND window, int length );
void guiGetAnchor( CALL_CTX *ctx, HWND window );
void guiSetAnchor( CALL_CTX *ctx, HWND window, const ITEM *anchor );
void guiEditPicture( CALL_CTX *ctx, HWND edit );
void guiEditSetPicture( CALL_CTX *ctx, HWND edit, const ITEM *picture );
void guiEditValue( CALL_CTX *ctx, HWND edit );
void guiEditSetValue( CALL_CTX *ctx, HWND edit, const ITEM *value );
int guiGetCheck( HWND window );
void guiSetCheck( HWND window, int checked );
int guiButtonRole( HWND button, int cancel );
void guiSetButtonRole( HWND button, int cancel, int enabled );

/* ---------------------------------------------------------------------------------------------
   Lists
   --------------------------------------------------------------------------------------------- */

int guiListAdd( CALL_CTX *ctx, HWND window, const ITEM *text );
void guiListClear( HWND window );
int guiListCount( HWND window );
int guiListSelected( HWND window );
void guiListSetSelected( CALL_CTX *ctx, HWND window, int index );
void guiListItem( CALL_CTX *ctx, HWND window, int index );

/* ---------------------------------------------------------------------------------------------
   Progress bars
   --------------------------------------------------------------------------------------------- */

int guiProgressValue( HWND window );
void guiProgressSetValue( HWND window, int value );
int guiProgressMaximum( HWND window );
void guiProgressSetMaximum( HWND window, int maximum );

/* ---------------------------------------------------------------------------------------------
   Date pickers and sliders
   --------------------------------------------------------------------------------------------- */

long guiDateValue( HWND window );
int guiDateSetValue( HWND window, long julian );
int guiSliderGet( HWND window, GUI_RANGE part );
void guiSliderSet( HWND window, GUI_RANGE part, int value );

/* ---------------------------------------------------------------------------------------------
   Tab controls
   --------------------------------------------------------------------------------------------- */

void guiTabAddPage( CALL_CTX *ctx, HWND tab, const ITEM *title, ITEM *page );
void guiTabRefresh( HWND tab );
void guiTabPage( CALL_CTX *ctx, HWND tab, int index );
int guiTabCount( HWND tab );
int guiTabSelected( HWND tab );
void guiTabSelect( CALL_CTX *ctx, HWND tab, int index );

/* ---------------------------------------------------------------------------------------------
   List views
   --------------------------------------------------------------------------------------------- */

int guiListViewAddColumn( CALL_CTX *ctx, HWND window, const ITEM *title, int width, int align );
int guiListViewColumnCount( HWND window );
int guiListViewAddRow( CALL_CTX *ctx, HWND window, const ITEM *values );
void guiListViewCell( CALL_CTX *ctx, HWND window, int row, int column );
void guiListViewSetCell( CALL_CTX *ctx, HWND window, int row, int column, const ITEM *text );
void guiListViewDelete( CALL_CTX *ctx, HWND window, int row );
void guiListViewClear( HWND window );
int guiListViewCount( HWND window );
int guiListViewSelected( HWND window );
void guiListViewSetSelected( CALL_CTX *ctx, HWND window, int row );

/* ---------------------------------------------------------------------------------------------
   Tree views
   --------------------------------------------------------------------------------------------- */

void guiTreeAdd( CALL_CTX *ctx, HWND window, const ITEM *text, const ITEM *parent );
void guiTreeText( CALL_CTX *ctx, HWND window, const ITEM *item );
void guiTreeSetText( CALL_CTX *ctx, HWND window, const ITEM *item, const ITEM *text );
void guiTreeExpand( CALL_CTX *ctx, HWND window, const ITEM *item, int expand );
void guiTreeSelected( CALL_CTX *ctx, HWND window );
void guiTreeSelect( CALL_CTX *ctx, HWND window, const ITEM *item );
void guiTreeClear( HWND window );
int guiTreeCount( HWND window );

/* ---------------------------------------------------------------------------------------------
   Pictures
   --------------------------------------------------------------------------------------------- */

int guiIsPicture( const ITEM *item );
HBITMAP guiPicture( CALL_CTX *ctx, const ITEM *file, const char *operation );
int guiHasAlpha( const BITMAP *info );
COLORREF guiCornerColor( HBITMAP picture );

/* ---------------------------------------------------------------------------------------------
   Toolbars
   --------------------------------------------------------------------------------------------- */

void guiToolbarNew( CALL_CTX *ctx );
int guiToolbarAdd( CALL_CTX *ctx, HWND toolbar, const ITEM *text, const ITEM *bitmap, const ITEM *toolTip,
                   const ITEM *shortcut, int dropDown );
void guiToolbarPopup( HWND toolbar, int button, HMENU menu );
void guiToolbarSeparator( CALL_CTX *ctx, HWND toolbar );
void guiToolbarClear( HWND toolbar );
int guiToolbarEnable( HWND toolbar, int button, int enable );
void guiStatusBarScoreboard( CALL_CTX *ctx );
void guiStatusBarSetScoreboard( CALL_CTX *ctx );
void guiStatusBarColor( CALL_CTX *ctx, GUI_COLOR part );
void guiStatusBarSetColor( CALL_CTX *ctx, GUI_COLOR part );
void guiToolbarColor( CALL_CTX *ctx, GUI_COLOR part );
void guiToolbarSetColor( CALL_CTX *ctx, GUI_COLOR part );

/* ---------------------------------------------------------------------------------------------
   Sidebars
   --------------------------------------------------------------------------------------------- */

void guiSidebarNew( CALL_CTX *ctx );
int guiSidebarAdd( CALL_CTX *ctx, HWND sidebar, ITEM *page, HMENU menu );
void guiSidebarPanel( CALL_CTX *ctx, HWND sidebar, int page );
int guiSidebarAddButton( CALL_CTX *ctx, HWND sidebar, int page, const ITEM *bitmap, const ITEM *toolTip );
int guiSidebarBadge( HWND sidebar, int page, int count );
void guiSidebarAddSection( CALL_CTX *ctx, HWND sidebar, ITEM *section );
int guiSidebarToggle( HWND sidebar );
int guiSidebarPage( HWND sidebar );
void guiSidebarSelect( CALL_CTX *ctx, HWND sidebar, int page );
int guiSidebarWidth( HWND sidebar );
void guiSidebarSetWidth( HWND sidebar, int width );
void guiSidebarColor( CALL_CTX *ctx, GUI_SIDEBAR_COLOR part );
void guiSidebarSetColor( CALL_CTX *ctx, GUI_SIDEBAR_COLOR part );
void guiSidebarColors( HWND sidebar, COLORREF *back, COLORREF *fore );

/* ---------------------------------------------------------------------------------------------
   Menus in a panel of a sidebar
   --------------------------------------------------------------------------------------------- */

void guiSideMenu( HWND panel, HMENU menu );
HIMAGELIST guiSidePicture( HBITMAP picture );

/* ---------------------------------------------------------------------------------------------
   Lists of rows in a panel of a sidebar
   --------------------------------------------------------------------------------------------- */

int guiSidebarAddItem( CALL_CTX *ctx, HWND sidebar, int page );
int guiSidebarClearItems( HWND sidebar, int page );

/* ---------------------------------------------------------------------------------------------
   Browses
   --------------------------------------------------------------------------------------------- */

int guiBrowseAddColumn( CALL_CTX *ctx, HWND browse, const ITEM *title, int width, int align );
int guiBrowseTextWidth( const ITEM *title, const ITEM *value, const char *picture );
void guiBrowseColor( CALL_CTX *ctx, GUI_GRID_COLOR part );
void guiBrowseSetColor( CALL_CTX *ctx, GUI_GRID_COLOR part );
void guiBrowseToggle( CALL_CTX *ctx, const ITEM *columns, int number );
void guiBrowseFreeze( CALL_CTX *ctx );
void guiBrowseSetFreeze( CALL_CTX *ctx );
void guiBrowseColPos( CALL_CTX *ctx );
void guiBrowseSetColPos( CALL_CTX *ctx );
void guiBrowseRefresh( HWND browse );
void guiBrowseNavigate( CALL_CTX *ctx, const ITEM *goTop, const ITEM *goBottom, const ITEM *skip,
                        const ITEM *position, const ITEM *empty );
void guiBrowseRow( CALL_CTX *ctx, const ITEM *columns );

/* ---------------------------------------------------------------------------------------------
   Timers
   --------------------------------------------------------------------------------------------- */

GUI_TIMER *guiTimerFind( UINT_PTR id );
void guiTimersRelease( HWND window );
UINT_PTR guiTimerStart( CALL_CTX *ctx, HWND window, UINT_PTR id, int interval );
void guiTimerStop( UINT_PTR id );
int guiTimerActive( UINT_PTR id );
void guiTimersShutdown( void );

/* ---------------------------------------------------------------------------------------------
   Dialogs
   --------------------------------------------------------------------------------------------- */

void guiMessage( CALL_CTX *ctx, GUI_MESSAGE kind );
void guiFileDialog( CALL_CTX *ctx, int save );
void guiOpenFile( CALL_CTX *ctx );

/* ---------------------------------------------------------------------------------------------
   Types shared by the files of the library
   --------------------------------------------------------------------------------------------- */

/* Ranges of the identifiers of controls and of menu commands */
enum
{
   GUI_CONTROL_FIRST = 100,
   GUI_CONTROL_LAST = 0x7FFF,
   GUI_MENU_FIRST = 0x8000,
   GUI_MENU_LAST = 0xFFFF
};

/* Sides a control is anchored to */
enum
{
   GUI_ANCHOR_LEFT = 1,
   GUI_ANCHOR_TOP = 2,
   GUI_ANCHOR_RIGHT = 4,
   GUI_ANCHOR_BOTTOM = 8
};

/* The anchored sides of a control and its distances from them */
typedef struct
{
   int flags, left, top, right, bottom;
} GUI_ANCHOR;

/* A command of a menu; when is NIL or a block telling whether the command can be chosen now */
typedef struct
{
   int id;
   UINT key;
   UINT modifiers;
   ITEM *action;
   ITEM *when;
} GUI_ACTION;

/* Modifier keys of a shortcut */
enum
{
   GUI_SHIFT = 1,
   GUI_CTRL = 2,
   GUI_ALT = 4
};

/* Side of the parent a toolbar stands at; a bar of a sidebar is placed by the sidebar */
typedef enum
{
   GUI_SIDE_TOP,
   GUI_SIDE_BOTTOM,
   GUI_SIDE_LEFT,
   GUI_SIDE_RIGHT,
   GUI_SIDE_NONE
} GUI_SIDE;

/* The picture of a button as a character of a font, from a gui_Icon: the family of the font, the character, its
   color 0xRRGGBB or -1 for the color of the text and its size in pixels at 96 DPI; an empty family for a picture
   from a file */
typedef struct
{
   wchar_t family[LF_FACESIZE];
   unsigned code;
   int color;
   int size;
} GUI_GLYPH;

/* A toolbar stands right in its window, at a side of it; glyphs holds the character of every button with a
   gui_Icon, which a sidebar draws as text */
typedef struct
{
   GUI_SIDE side;
   int colors[GUI_COLOR_COUNT];
   HIMAGELIST images;
   HWND grip;
   wchar_t **tips;
   UINT *keys;
   UINT *modifiers;
   GUI_GLYPH *glyphs;
   size_t count;
} GUI_BAR;

/* Sizes of a sidebar at 96 DPI: the strip of pictures, the header of the panel with actions,
   the gap at the right of the actions, the buttons of the actions, the mark of the shown page, the edge dragged
   by the mouse, the first and the smallest width of the panel; the opacity
   of the pictures of pages not shown; the header of a section, the place of its arrow and of its title; the place of
   the title of the shown page in the header */
enum
{
   GUI_SIDEBAR_STRIP = 48,
   GUI_SIDEBAR_HEADER = 35,
   GUI_SIDEBAR_GAP = 8,
   GUI_SIDEBAR_ACTION = 22,
   GUI_SIDEBAR_MARK = 2,
   GUI_SIDEBAR_EDGE = 4,
   GUI_SIDEBAR_WIDTH = 260,
   GUI_SIDEBAR_MINWIDTH = 170,
   GUI_SIDEBAR_PALE = 150,
   GUI_SIDEBAR_SECTION = 22,
   GUI_SIDEBAR_ARROW = 10,
   GUI_SIDEBAR_CAPTION = 20,
   GUI_SIDEBAR_TITLE = 20
};

/* A section of a page of a sidebar: its panel under its header with the title, open while the panel is shown */
typedef struct
{
   HWND panel;
   wchar_t *title;
   int open;
} GUI_SIDESECTION;

/* A row of the list of a page: its picture, its title, the text under it, the line at the bottom and the button of
   the settings at the right of that line when the row has bSettings */
typedef struct
{
   HIMAGELIST image;
   wchar_t *title;
   wchar_t *text;
   wchar_t *info;
   int settings;
} GUI_SIDEROW;

/* The list of rows of a page: the row under the mouse and its part (1 the row, 2 the button of the settings), the
   row clicked last, -1 for none; scroll is the distance of the list scrolled up in pixels, tracking set while the
   panel waits for the mouse to leave it */
typedef struct
{
   GUI_SIDEROW *rows;
   size_t count;
   int hot;
   int part;
   int chosen;
   int scroll;
   int tracking;
} GUI_SIDELIST;

/* A page of a sidebar: its panel, the bar of its actions in the header, its title, the count on its picture, its
   sections and its list of rows, NULL without rows */
typedef struct
{
   HWND panel;
   HWND actions;
   wchar_t *title;
   int badge;
   GUI_SIDESECTION *sections;
   size_t sectionCount;
   GUI_SIDELIST *list;
} GUI_SIDEPAGE;

/* A sidebar: the bar of pages at the top of the strip, the bar of buttons at its bottom and the panel of the shown
   page; width of the panel at 96 DPI, page 0 when the panel is hidden, last the page shown last, colors -1 for the
   system ones, drag set while the mouse drags the edge, before the width before the drag; grab the place of the
   picture under the pressed mouse, -1 without it, start the point of the press and moving set while the mouse
   moves the picture */
typedef struct
{
   HWND activity;
   HWND buttons;
   GUI_SIDEPAGE *pages;
   size_t count;
   int page;
   int last;
   int width;
   int colors[GUI_SIDEBAR_COLOR_COUNT];
   int drag;
   int before;
   int grab;
   POINT start;
   int moving;
} GUI_SIDEBAR;

/* Panels of a status bar: width in pixels at 96 DPI, 0 shares the rest of the bar; SBT_POPOUT is raised;
   colors of GUI_COLOR_FOREGROUND and GUI_COLOR_BACKGROUND, -1 for the system color; scoreboard is the
   panel showing the insert mode during ReadModal(), 0 none */
typedef struct
{
   int *widths;
   int *styles;
   size_t count;
   int colors[2];
   int scoreboard;
} GUI_STATUS;

/* Picture of an edit field: type 'C', 'N' or 'D' of :value, the functions after @ and the template */
typedef struct
{
   char type;
   int upper;
   int clear;
   int remove;
   int typed;
   char *picture;
   wchar_t *mask;
   size_t length;
   int digits;
   int decimals;
   double number;
} GUI_MASK;

/* Column of a browse; its block and picture stay in the xDev object; a column of logical values shows
   a tick */
typedef struct
{
   wchar_t *title;
   int width;
   int align;
   int shown;
   int logical;
} GUI_COLUMN;

/* The rows on the screen of a browse; the record of the cursor row is the current record of the data */
typedef struct
{
   GUI_COLUMN *columns;
   size_t columnCount;
   wchar_t **cells;
   int cellRows;
   int rows;
   int rowPos;
   int offset;
   int valid;
   int hitTop;
   int hitBottom;
   int position;
   int colPos;
   int freeze;
   int colors[GUI_GRID_COLORS];
} GUI_GRID;

/* Font of a control given by a gui_Font: size in points (0 = system size), name ("" = system font) */
typedef struct
{
   int size;
   int bold;
   int italic;
   wchar_t name[LF_FACESIZE];
   UINT dpi;
   HFONT font;
} GUI_OWNFONT;

/* Keys of oWindow:SetKey(); their blocks stay in the xDev object, in the same order */
typedef struct
{
   UINT *keys;
   UINT *modifiers;
   size_t count;
} GUI_KEYS;

/* Colors of a window chosen by the program; -1 keeps the system color */
typedef struct
{
   int colors[GUI_COLOR_BACKGROUND + 1];
   HBRUSH brush;
} GUI_PAINT;

/* The pages of a tab control: placed in area and shown by selected (1-based), or with find only looked up */
typedef struct
{
   HWND tab;
   RECT area;
   int selected;
   int find;
   HWND found;
} GUI_TABS;

/* ---------------------------------------------------------------------------------------------
   State shared by the files of the library
   --------------------------------------------------------------------------------------------- */

extern const wchar_t guiBrowseClassName[];
extern const wchar_t guiAnchorProperty[];
extern const wchar_t guiDefaultProperty[];
extern const wchar_t guiCancelProperty[];
extern const wchar_t guiToolTipProperty[];
extern const wchar_t guiSidebarProperty[];
extern const wchar_t guiPaintProperty[];
extern const wchar_t guiFontProperty[];
extern const wchar_t guiColorProperty[];
extern const wchar_t guiKeysProperty[];
extern const wchar_t guiVarProperty[];
extern const wchar_t guiGetProperty[];
extern const wchar_t guiRowsProperty[];
extern ATOM guiWindowClass;
extern int guiRunning;
extern GUI_ACTION *guiActions;
extern size_t guiActionCount;
extern size_t guiActionCapacity;
extern int guiQuiet;
extern int guiValidating;
extern int guiReading;
extern int guiReadEnd;
extern HWND guiReadWindow;
extern HWND guiReadClose;
extern int guiMenuExtended;
extern const wchar_t guiXfontName[];

/* ---------------------------------------------------------------------------------------------
   Functions shared by the files of the library
   --------------------------------------------------------------------------------------------- */

wchar_t *guiCrlf( wchar_t *text );
int guiHasClass( HWND window, const wchar_t *name );
int guiIsMultiline( HWND window );
int guiIsRadio( HWND window );
int guiIsChoice( HWND window );
HWND guiObjectHandle( CALL_CTX *ctx, ITEM *object );
void guiXfontAttach( HWND control );
HFONT guiOwnFontCreate( const GUI_OWNFONT *own, UINT dpi );
HFONT guiFontOf( HWND window, UINT dpi );
void guiFontRelease( HWND window );
void guiChildFrame( HWND child, RECT *frame );
BOOL CALLBACK guiRescaleChild( HWND child, LPARAM data );
void guiLayout( HWND window, int width, int height );
COLORREF guiColorRef( int rgb );
GUI_BAR *guiToolbarOf( HWND window );
GUI_SIDEBAR *guiSidebarOf( HWND window );
void guiSideListRelease( GUI_SIDELIST *list );
int guiFontIconGlyph( CALL_CTX *ctx, const ITEM *icon, GUI_GLYPH *glyph );
int guiGlyphText( unsigned code, wchar_t *text );
void guiToolbarInit( HWND toolbar );
void guiToolbarRelease( HWND toolbar );
GUI_STATUS *guiStatusOf( HWND window );
GUI_STATUS *guiStatusParts( HWND status );
void guiStatusRelease( HWND status );
void guiStatusLayout( HWND status );
LRESULT CALLBACK guiStatusProc( HWND status, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id,
                                DWORD_PTR data );
int guiShown( HWND window );
void guiBarsArea( HWND parent, RECT *area, int horizontal );
BOOL CALLBACK guiLayoutToolbar( HWND child, LPARAM parent );
BOOL CALLBACK guiLayoutSideToolbar( HWND child, LPARAM parent );
LRESULT guiToolbarDraw( NMTBCUSTOMDRAW *draw );
void guiToolbarTip( NMTBGETINFOTIPW *tip );
GUI_PAINT *guiPaintOf( HWND window );
void guiPaintRelease( HWND window );
void guiPaintTheme( HWND control );
LRESULT CALLBACK guiGroupProc( HWND group, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data );
BOOL CALLBACK guiPaintThemeChild( HWND child, LPARAM parent );
LRESULT guiPaintControl( HWND window, HDC dc, HWND control );
void guiDetach( HWND window );
BOOL CALLBACK guiDetachChild( HWND window, LPARAM unused );
BOOL CALLBACK guiTabPageEnum( HWND child, LPARAM data );
void guiTabLayout( HWND tab, int show );
BOOL CALLBACK guiLayoutPanel( HWND child, LPARAM parent );
void guiSidebarPlace( HWND sidebar );
BOOL CALLBACK guiLayoutSidebar( HWND child, LPARAM parent );
void guiDestroyWindow( HWND window );
void guiWindowSend( CALL_CTX *ctx, ITEM *target, const ITEM *owner, const ITEM *title, int width, int height,
                    GUI_WINDOW_KIND kind, int id );
void guiDispatchMessage( MSG *message );
void guiMenuMeasure( HWND window, MEASUREITEMSTRUCT *measure );
void guiMenuDraw( HWND window, const DRAWITEMSTRUCT *draw );
BOOL guiMenuAppend( HMENU menu, UINT flags, UINT_PTR id, const wchar_t *text );
int guiParseShortcut( const char *text, size_t length, UINT *key, UINT *modifiers, char *display, size_t size );
GUI_MASK *guiMaskOf( HWND edit );
void guiMaskParse( GUI_MASK *mask, char type );
void guiMaskStyle( HWND edit, const GUI_MASK *mask );
GUI_MASK *guiMaskEnsure( HWND edit, char type );
void guiEditCurrent( HWND edit, GUI_MASK *mask, ITEM *value );
void guiEditShow( HWND edit, GUI_MASK *mask, const ITEM *value );
int guiEditValid( HWND edit, HWND next, GUI_MASK *mask );
void guiReadScoreboard( HWND root, int reading );
void guiGetFit( HWND edit, int focused );
LRESULT CALLBACK guiEditProc( HWND edit, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data );
GUI_GRID *guiGridOf( HWND browse );
BOOL guiRegisterBrowseClass( HINSTANCE instance );
void guiInitCommonControls( void );
void guiControlSend( CALL_CTX *ctx, GUI_KIND kind, int textParam, int x, int y, int width, int height );
void guiStatusSetText( HWND status, int index, int style, const wchar_t *text );

#endif
