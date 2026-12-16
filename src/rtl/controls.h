/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: controls.h
 *
 */

#ifndef CONTROLS_H
#define CONTROLS_H

#include "classes.h"
#include "screen.h"
#include "terminal.h"

#define HTNOWHERE           0
#define HTTOPLEFT          -1
#define HTTOP              -2
#define HTTOPRIGHT         -3
#define HTRIGHT            -4
#define HTBOTTOMRIGHT      -5
#define HTBOTTOM           -6
#define HTBOTTOMLEFT       -7
#define HTLEFT             -8
#define HTCAPTION          -1025
#define HTCLIENT           -2049
#define HTCELL             -5121
#define HTHEADING          -5122
#define HTFOOTING          -5123
#define HTHEADSEP          -5124
#define HTFOOTSEP          -5125
#define HTCOLSEP           -5126
#define HTSCROLLTHUMBDRAG  -3073
#define HTSCROLLUNITDEC    -3074
#define HTSCROLLUNITINC    -3075
#define HTSCROLLBLOCKDEC   -3076
#define HTSCROLLBLOCKINC   -3077
#define HTDROPBUTTON       -4097
#define HTSEPARATOR        -4098


typedef struct CheckBox CheckBox;

typedef void ( *CheckBoxBlock )( CheckBox *checkBox );

typedef struct
{
   xBool         buffer;
   const char   *colorSpec;
   const char   *message;
   const char   *style;
   CheckBoxBlock fBlock;
   CheckBoxBlock sBlock;
   void         *cargo;
} CheckBoxInstance;

xBool         CheckBoxDisplay( CheckBox *checkBox );
void          CheckBoxFree( CheckBox *checkBox );
xBool         CheckBoxGetBuffer( const CheckBox *checkBox );
int           CheckBoxGetCapCol( const CheckBox *checkBox );
int           CheckBoxGetCapRow( const CheckBox *checkBox );
const char   *CheckBoxGetCaption( const CheckBox *checkBox );
void         *CheckBoxGetCargo( const CheckBox *checkBox );
int           CheckBoxGetCol( const CheckBox *checkBox );
const char   *CheckBoxGetColorSpec( const CheckBox *checkBox );
xBool         CheckBoxGetHasFocus( const CheckBox *checkBox );
const char   *CheckBoxGetMessage( const CheckBox *checkBox );
int           CheckBoxGetRow( const CheckBox *checkBox );
const char   *CheckBoxGetStyle( const CheckBox *checkBox );
xBool         CheckBoxGetTypeOut( const CheckBox *checkBox );
int           CheckBoxHitTest( CheckBox *checkBox, int row, int col );
xBool         CheckBoxKillFocus( CheckBox *checkBox );
CheckBox     *CheckBoxNew( int row, int col, const char *caption, const CheckBoxInstance *instance );
xBool         CheckBoxSelect( CheckBox *checkBox, int newState );
xBool         CheckBoxSetCapCol( CheckBox *checkBox, int capCol );
xBool         CheckBoxSetCapRow( CheckBox *checkBox, int capRow );
xBool         CheckBoxSetCaption( CheckBox *checkBox, const char *caption );
xBool         CheckBoxSetCargo( CheckBox *checkBox, void *cargo );
xBool         CheckBoxSetCol( CheckBox *checkBox, int col );
xBool         CheckBoxSetColorSpec( CheckBox *checkBox, const char *colorSpec );
xBool         CheckBoxSetFBlock( CheckBox *checkBox, CheckBoxBlock fBlock );
xBool         CheckBoxSetFocus( CheckBox *checkBox );
xBool         CheckBoxSetMessage( CheckBox *checkBox, const char *message );
xBool         CheckBoxSetRow( CheckBox *checkBox, int row );
xBool         CheckBoxSetSBlock( CheckBox *checkBox, CheckBoxBlock sBlock );
xBool         CheckBoxSetStyle( CheckBox *checkBox, const char *style );



#define SCROLL_VERTICAL    1
#define SCROLL_HORIZONTAL  2

typedef struct ScrollBar ScrollBar;

typedef void ( *ScrollBarBlock )( ScrollBar *scrollBar );

typedef struct
{
   const char *colorSpec;
   const char *style;
   int         current;
   int         total;
   void       *cargo;
} ScrollBarInstance;

xBool          ScrollBarDisplay( ScrollBar *scrollBar );
void           ScrollBarFree( ScrollBar *scrollBar );
int            ScrollBarGetBarLength( const ScrollBar *scrollBar );
void          *ScrollBarGetCargo( const ScrollBar *scrollBar );
const char    *ScrollBarGetColorSpec( const ScrollBar *scrollBar );
int            ScrollBarGetCurrent( const ScrollBar *scrollBar );
int            ScrollBarGetEnd( const ScrollBar *scrollBar );
int            ScrollBarGetOffset( const ScrollBar *scrollBar );
int            ScrollBarGetOrient( const ScrollBar *scrollBar );
int            ScrollBarGetStart( const ScrollBar *scrollBar );
const char    *ScrollBarGetStyle( const ScrollBar *scrollBar );
int            ScrollBarGetThumbPos( const ScrollBar *scrollBar );
int            ScrollBarGetTotal( const ScrollBar *scrollBar );
int            ScrollBarHitTest( const ScrollBar *scrollBar, int row, int col );
ScrollBar     *ScrollBarNew( int start, int end, int offset, ScrollBarBlock sBlock, int orient, const ScrollBarInstance *instance );
xBool          ScrollBarSetCargo( ScrollBar *scrollBar, void *cargo );
xBool          ScrollBarSetColorSpec( ScrollBar *scrollBar, const char *colorSpec );
xBool          ScrollBarSetCurrent( ScrollBar *scrollBar, int current );
xBool          ScrollBarSetEnd( ScrollBar *scrollBar, int end );
xBool          ScrollBarSetOffset( ScrollBar *scrollBar, int offset );
xBool          ScrollBarSetOrient( ScrollBar *scrollBar, int orient );
xBool          ScrollBarSetSBlock( ScrollBar *scrollBar, ScrollBarBlock sBlock );
xBool          ScrollBarSetStart( ScrollBar *scrollBar, int start );
xBool          ScrollBarSetStyle( ScrollBar *scrollBar, const char *style );
xBool          ScrollBarSetTotal( ScrollBar *scrollBar, int total );
xBool          ScrollBarUpdate( ScrollBar *scrollBar );



typedef struct RadioButto RadioButto;

typedef void ( *RadioButtoBlock )( RadioButto *radioButto );

typedef struct
{
   const char     *colorSpec;
   const char     *style;
   RadioButtoBlock fBlock;
   RadioButtoBlock sBlock;
   void           *cargo;
} RadioButtoInstance;

xBool           RadioButtoDisplay( RadioButto *radioButto );
void            RadioButtoFree( RadioButto *radioButto );
xBool           RadioButtoGetBuffer( const RadioButto *radioButto );
int             RadioButtoGetCapCol( const RadioButto *radioButto );
int             RadioButtoGetCapRow( const RadioButto *radioButto );
const char     *RadioButtoGetCaption( const RadioButto *radioButto );
void           *RadioButtoGetCargo( const RadioButto *radioButto );
int             RadioButtoGetCol( const RadioButto *radioButto );
const char     *RadioButtoGetColorSpec( const RadioButto *radioButto );
xBool           RadioButtoGetHasFocus( const RadioButto *radioButto );
int             RadioButtoGetRow( const RadioButto *radioButto );
const char     *RadioButtoGetStyle( const RadioButto *radioButto );
int             RadioButtoHitTest( RadioButto *radioButto, int row, int col );
xBool           RadioButtoIsAccel( RadioButto *radioButto, int key );
xBool           RadioButtoKillFocus( RadioButto *radioButto );
RadioButto     *RadioButtoNew( int row, int col, const char *caption, const RadioButtoInstance *instance );
xBool           RadioButtoSelect( RadioButto *radioButto, int newState );
xBool           RadioButtoSetCapCol( RadioButto *radioButto, int capCol );
xBool           RadioButtoSetCapRow( RadioButto *radioButto, int capRow );
xBool           RadioButtoSetCaption( RadioButto *radioButto, const char *caption );
xBool           RadioButtoSetCargo( RadioButto *radioButto, void *cargo );
xBool           RadioButtoSetCol( RadioButto *radioButto, int col );
xBool           RadioButtoSetColorSpec( RadioButto *radioButto, const char *colorSpec );
xBool           RadioButtoSetFBlock( RadioButto *radioButto, RadioButtoBlock fBlock );
xBool           RadioButtoSetFocus( RadioButto *radioButto );
xBool           RadioButtoSetRow( RadioButto *radioButto, int row );
xBool           RadioButtoSetSBlock( RadioButto *radioButto, RadioButtoBlock sBlock );
xBool           RadioButtoSetStyle( RadioButto *radioButto, const char *style );



typedef struct RadioGroup RadioGroup;

typedef void ( *RadioGroupBlock )( RadioGroup *radioGroup );

typedef struct
{
   const char     *caption;
   const char     *colorSpec;
   const char     *coldBox;
   const char     *hotBox;
   const char     *message;
   RadioGroupBlock fBlock;
   void           *cargo;
} RadioGroupInstance;

xBool           RadioGroupAddItem( RadioGroup *radioGroup, RadioButto *radioButto );
xBool           RadioGroupDisplay( RadioGroup *radioGroup );
void            RadioGroupFree( RadioGroup *radioGroup );
int             RadioGroupGetAccel( const RadioGroup *radioGroup, int key );
int             RadioGroupGetBottom( const RadioGroup *radioGroup );
int             RadioGroupGetBuffer( const RadioGroup *radioGroup );
int             RadioGroupGetCapCol( const RadioGroup *radioGroup );
int             RadioGroupGetCapRow( const RadioGroup *radioGroup );
const char     *RadioGroupGetCaption( const RadioGroup *radioGroup );
void           *RadioGroupGetCargo( const RadioGroup *radioGroup );
const char     *RadioGroupGetColdBox( const RadioGroup *radioGroup );
const char     *RadioGroupGetColorSpec( const RadioGroup *radioGroup );
xBool           RadioGroupGetHasFocus( const RadioGroup *radioGroup );
const char     *RadioGroupGetHotBox( const RadioGroup *radioGroup );
int             RadioGroupGetItemCount( const RadioGroup *radioGroup );
int             RadioGroupGetLeft( const RadioGroup *radioGroup );
const char     *RadioGroupGetMessage( const RadioGroup *radioGroup );
int             RadioGroupGetRight( const RadioGroup *radioGroup );
int             RadioGroupGetTop( const RadioGroup *radioGroup );
xBool           RadioGroupGetTypeOut( const RadioGroup *radioGroup );
int             RadioGroupHitTest( const RadioGroup *radioGroup, int row, int col );
xBool           RadioGroupInsItem( RadioGroup *radioGroup, int position, RadioButto *radioButto );
xBool           RadioGroupKillFocus( RadioGroup *radioGroup );
RadioGroup     *RadioGroupNew( int top, int left, int bottom, int right, const RadioGroupInstance *instance );
xBool           RadioGroupNextItem( RadioGroup *radioGroup );
xBool           RadioGroupPrevItem( RadioGroup *radioGroup );
RadioButto     *RadioGroupRemoveItem( RadioGroup *radioGroup, int position );
xBool           RadioGroupSelect( RadioGroup *radioGroup, int position );
xBool           RadioGroupSetBottom( RadioGroup *radioGroup, int bottom );
xBool           RadioGroupSetBuffer( RadioGroup *radioGroup, int position );
xBool           RadioGroupSetCapCol( RadioGroup *radioGroup, int capCol );
xBool           RadioGroupSetCapRow( RadioGroup *radioGroup, int capRow );
xBool           RadioGroupSetCaption( RadioGroup *radioGroup, const char *caption );
xBool           RadioGroupSetCargo( RadioGroup *radioGroup, void *cargo );
xBool           RadioGroupSetColdBox( RadioGroup *radioGroup, const char *coldBox );
xBool           RadioGroupSetColor( RadioGroup *radioGroup, const char *colorSpec );
xBool           RadioGroupSetColorSpec( RadioGroup *radioGroup, const char *colorSpec );
xBool           RadioGroupSetFBlock( RadioGroup *radioGroup, RadioGroupBlock fBlock );
xBool           RadioGroupSetFocus( RadioGroup *radioGroup );
xBool           RadioGroupSetHotBox( RadioGroup *radioGroup, const char *hotBox );
xBool           RadioGroupSetLeft( RadioGroup *radioGroup, int left );
xBool           RadioGroupSetMessage( RadioGroup *radioGroup, const char *message );
xBool           RadioGroupSetRight( RadioGroup *radioGroup, int right );
xBool           RadioGroupSetStyle( RadioGroup *radioGroup, const char *style );
xBool           RadioGroupSetTop( RadioGroup *radioGroup, int top );
xBool           RadioGroupSetTypeOut( RadioGroup *radioGroup, xBool typeOut );



typedef struct PushButton PushButton;

typedef void ( *PushButtonBlock )( PushButton *pushButton );

typedef struct
{
   const char     *colorSpec;
   const char     *message;
   const char     *style;
   PushButtonBlock fBlock;
   PushButtonBlock sBlock;
   void           *cargo;
} PushButtonInstance;

xBool           PushButtonDisplay( PushButton *pushButton );
void            PushButtonFree( PushButton *pushButton );
xBool           PushButtonGetBuffer( const PushButton *pushButton );
const char     *PushButtonGetCaption( const PushButton *pushButton );
void           *PushButtonGetCargo( const PushButton *pushButton );
int             PushButtonGetCol( const PushButton *pushButton );
const char     *PushButtonGetColorSpec( const PushButton *pushButton );
xBool           PushButtonGetHasFocus( const PushButton *pushButton );
const char     *PushButtonGetMessage( const PushButton *pushButton );
int             PushButtonGetRow( const PushButton *pushButton );
const char     *PushButtonGetStyle( const PushButton *pushButton );
xBool           PushButtonGetTypeOut( const PushButton *pushButton );
int             PushButtonHitTest( PushButton *pushButton, int row, int col );
xBool           PushButtonKillFocus( PushButton *pushButton );
PushButton     *PushButtonNew( int row, int col, const char *caption, const PushButtonInstance *instance );
xBool           PushButtonSelect( PushButton *pushButton, int key );
xBool           PushButtonSetCaption( PushButton *pushButton, const char *caption );
xBool           PushButtonSetCargo( PushButton *pushButton, void *cargo );
xBool           PushButtonSetCol( PushButton *pushButton, int col );
xBool           PushButtonSetColorSpec( PushButton *pushButton, const char *colorSpec );
xBool           PushButtonSetFBlock( PushButton *pushButton, PushButtonBlock fBlock );
xBool           PushButtonSetFocus( PushButton *pushButton );
xBool           PushButtonSetMessage( PushButton *pushButton, const char *message );
xBool           PushButtonSetRow( PushButton *pushButton, int row );
xBool           PushButtonSetSBlock( PushButton *pushButton, PushButtonBlock sBlock );
xBool           PushButtonSetStyle( PushButton *pushButton, const char *style );



typedef struct MenuItem  MenuItem;
typedef struct PopUpMenu PopUpMenu;

typedef void ( *MenuItemBlock )( MenuItem *item );

#define MENU_SEPARATOR "─"

typedef struct
{
   xBool       checked;
   const char *style;
   void       *cargo;
} MenuItemInstance;

void          MenuItemFree( MenuItem *item );
MenuItemBlock MenuItemGetBlock( const MenuItem *item );
const char   *MenuItemGetCaption( const MenuItem *item );
void         *MenuItemGetCargo( const MenuItem *item );
xBool         MenuItemGetChecked( const MenuItem *item );
xBool         MenuItemGetEnabled( const MenuItem *item );
int           MenuItemGetId( const MenuItem *item );
const char   *MenuItemGetMessage( const MenuItem *item );
PopUpMenu    *MenuItemGetPopUp( const MenuItem *item );
int           MenuItemGetShortcut( const MenuItem *item );
const char   *MenuItemGetStyle( const MenuItem *item );
xBool         MenuItemIsPopUp( const MenuItem *item );
MenuItem     *MenuItemNewB( const char *caption, MenuItemBlock block, int shortcut, const char *message, int id, const MenuItemInstance *instance );
MenuItem     *MenuItemNewO( const char *caption, PopUpMenu *popUp, int shortcut, const char *message, int id, const MenuItemInstance *instance );
PopUpMenu    *MenuItemRemovePopUp( MenuItem *item );
xBool         MenuItemSetBlock( MenuItem *item, MenuItemBlock block );
xBool         MenuItemSetCaption( MenuItem *item, const char *caption );
xBool         MenuItemSetCargo( MenuItem *item, void *cargo );
xBool         MenuItemSetChecked( MenuItem *item, xBool checked );
xBool         MenuItemSetEnabled( MenuItem *item, xBool enabled );
xBool         MenuItemSetId( MenuItem *item, int id );
xBool         MenuItemSetMessage( MenuItem *item, const char *message );
xBool         MenuItemSetPopUp( MenuItem *item, PopUpMenu *popUp );
xBool         MenuItemSetShortcut( MenuItem *item, int shortcut );
xBool         MenuItemSetStyle( MenuItem *item, const char *style );



typedef struct PopUpMenu PopUpMenu;

#define SEPARATOR_DOUBLE        "╠═╣"
#define SEPARATOR_SINGLE        "├" MENU_SEPARATOR "┤"
#define SEPARATOR_DOUBLE_SINGLE "╟" MENU_SEPARATOR "╢"

typedef struct
{
   const char *border;    /* B_SINGLE SEPARATOR_SINGLE, "" no border, not 0 or 11 characters:
                             the default */
   const char *colorSpec; /* NULL: from SetColor() */
   void       *cargo;     /* NULL */
} PopUpInstance;

xBool       PopUpAddItem( PopUpMenu *popUp, MenuItem *item );
xBool       PopUpClose( PopUpMenu *popUp, int closeChild );
xBool       PopUpDisplay( PopUpMenu *popUp );
void        PopUpFree( PopUpMenu *popUp );
int         PopUpGetAccel( const PopUpMenu *popUp, int key );
const char *PopUpGetBorder( const PopUpMenu *popUp );
int         PopUpGetBottom( const PopUpMenu *popUp );
void       *PopUpGetCargo( const PopUpMenu *popUp );
const char *PopUpGetColorSpec( const PopUpMenu *popUp );
int         PopUpGetCurrent( const PopUpMenu *popUp );
int         PopUpGetFirst( const PopUpMenu *popUp );
MenuItem   *PopUpGetItem( const PopUpMenu *popUp, int position );
int         PopUpGetItemCount( const PopUpMenu *popUp );
int         PopUpGetLast( const PopUpMenu *popUp );
int         PopUpGetLeft( const PopUpMenu *popUp );
int         PopUpGetNext( const PopUpMenu *popUp );
int         PopUpGetPrev( const PopUpMenu *popUp );
int         PopUpGetRight( const PopUpMenu *popUp );
int         PopUpGetShortct( const PopUpMenu *popUp, int key );
int         PopUpGetTop( const PopUpMenu *popUp );
int         PopUpGetWidth( const PopUpMenu *popUp );
int         PopUpHitTest( const PopUpMenu *popUp, int row, int col );
xBool       PopUpInsItem( PopUpMenu *popUp, int position, MenuItem *item );
xBool       PopUpIsOpen( const PopUpMenu *popUp );
PopUpMenu  *PopUpNew( int top, int left, int bottom, int right, const PopUpInstance *instance );
xBool       PopUpOpen( PopUpMenu *popUp );
MenuItem   *PopUpRemoveItem( PopUpMenu *popUp, int position );
MenuItem   *PopUpReplaceItem( PopUpMenu *popUp, int position, MenuItem *item );
xBool       PopUpSelect( PopUpMenu *popUp, int position );
xBool       PopUpSetBorder( PopUpMenu *popUp, const char *border );
xBool       PopUpSetBottom( PopUpMenu *popUp, int bottom );
xBool       PopUpSetCargo( PopUpMenu *popUp, void *cargo );
xBool       PopUpSetColorSpec( PopUpMenu *popUp, const char *colorSpec );
xBool       PopUpSetLeft( PopUpMenu *popUp, int left );
xBool       PopUpSetRight( PopUpMenu *popUp, int right );
xBool       PopUpSetTop( PopUpMenu *popUp, int top );



typedef struct TopBarMenu TopBarMenu;

typedef struct
{
   const char *colorSpec;
   void       *cargo;
} TopBarInstance;

xBool       TopBarAddItem( TopBarMenu *topBar, MenuItem *item );
xBool       TopBarDisplay( TopBarMenu *topBar );
void        TopBarFree( TopBarMenu *topBar );
int         TopBarGetAccel( const TopBarMenu *topBar, int key );
const char *TopBarGetColorSpec( const TopBarMenu *topBar );
int         TopBarGetCurrent( const TopBarMenu *topBar );
int         TopBarGetFirst( const TopBarMenu *topBar );
MenuItem   *TopBarGetItem( const TopBarMenu *topBar, int position );
int         TopBarGetItemCount( const TopBarMenu *topBar );
int         TopBarGetLast( const TopBarMenu *topBar );
int         TopBarGetLeft( const TopBarMenu *topBar );
int         TopBarGetNext( const TopBarMenu *topBar );
int         TopBarGetPrev( const TopBarMenu *topBar );
int         TopBarGetRight( const TopBarMenu *topBar );
int         TopBarGetRow( const TopBarMenu *topBar );
int         TopBarHitTest( const TopBarMenu *topBar, int row, int col );
xBool       TopBarInsItem( TopBarMenu *topBar, int position, MenuItem *item );
TopBarMenu *TopBarNew( int row, int left, int right, const TopBarInstance *instance );
MenuItem   *TopBarRemoveItem( TopBarMenu *topBar, int position );
MenuItem   *TopBarReplaceItem( TopBarMenu *topBar, int position, MenuItem *item );
xBool       TopBarSelect( TopBarMenu *topBar, int position );
xBool       TopBarSetCargo( TopBarMenu *topBar, void *cargo );
xBool       TopBarSetColorSpec( TopBarMenu *topBar, const char *colorSpec );
xBool       TopBarSetCurrent( TopBarMenu *topBar, int current );
xBool       TopBarSetLeft( TopBarMenu *topBar, int left );
xBool       TopBarSetRight( TopBarMenu *topBar, int right );
xBool       TopBarSetRow( TopBarMenu *topBar, int row );



typedef struct ListBox   ListBox;
typedef struct ScrollBar ScrollBar;

typedef void ( *ListBoxBlock )( ListBox *listBox );

typedef struct
{
   const char  *caption;
   const char  *colorSpec;
   const char  *coldBox;
   const char  *hotBox;
   const char  *message;
   ListBoxBlock fBlock;
   ListBoxBlock sBlock;
   void        *cargo;
} ListBoxInstance;

typedef struct
{
   const char *text;
   const char *data;
} ListBoxItem;

xBool        ListBoxAddItem( ListBox *listBox, const char *text, const char *data );
xBool        ListBoxClose( ListBox *listBox );
xBool        ListBoxDelItem( ListBox *listBox, int position );
xBool        ListBoxDisplay( ListBox *listBox );
int          ListBoxFindText( const ListBox *listBox, const char *text, int position, int caseSensitive, int exact );
void         ListBoxFree( ListBox *listBox );
int          ListBoxGetBottom( const ListBox *listBox );
int          ListBoxGetBuffer( const ListBox *listBox );
int          ListBoxGetCapCol( const ListBox *listBox );
int          ListBoxGetCapRow( const ListBox *listBox );
const char  *ListBoxGetCaption( const ListBox *listBox );
void        *ListBoxGetCargo( const ListBox *listBox );
const char  *ListBoxGetColdBox( const ListBox *listBox );
const char  *ListBoxGetColorSpec( const ListBox *listBox );
xBool        ListBoxGetDropDown( const ListBox *listBox );
xBool        ListBoxGetHasFocus( const ListBox *listBox );
const char  *ListBoxGetHotBox( const ListBox *listBox );
xBool        ListBoxGetIsOpen( const ListBox *listBox );
int          ListBoxGetItemCount( const ListBox *listBox );
int          ListBoxGetLeft( const ListBox *listBox );
const char  *ListBoxGetMessage( const ListBox *listBox );
int          ListBoxGetRight( const ListBox *listBox );
const char  *ListBoxGetText( const ListBox *listBox, int position );
int          ListBoxGetTop( const ListBox *listBox );
int          ListBoxGetTopItem( const ListBox *listBox );
xBool        ListBoxGetTypeOut( const ListBox *listBox );
ScrollBar   *ListBoxGetVScroll( const ListBox *listBox );
int          ListBoxHitTest( const ListBox *listBox, int row, int col );
xBool        ListBoxInsItem( ListBox *listBox, int position, const char *text, const char *data );
xBool        ListBoxKillFocus( ListBox *listBox );
ListBox     *ListBoxNew( int top, int left, int bottom, int right, int dropDown, const ListBoxInstance *instance );
xBool        ListBoxNextItem( ListBox *listBox );
xBool        ListBoxOpen( ListBox *listBox );
xBool        ListBoxPrevItem( ListBox *listBox );
ScrollBar   *ListBoxRemoveVScroll( ListBox *listBox );
xBool        ListBoxScroll( ListBox *listBox, int method );
xBool        ListBoxSelect( ListBox *listBox, int position );
xBool        ListBoxSetBottom( ListBox *listBox, int bottom );
xBool        ListBoxSetCapCol( ListBox *listBox, int capCol );
xBool        ListBoxSetCapRow( ListBox *listBox, int capRow );
xBool        ListBoxSetCaption( ListBox *listBox, const char *caption );
xBool        ListBoxSetCargo( ListBox *listBox, void *cargo );
xBool        ListBoxSetColdBox( ListBox *listBox, const char *coldBox );
xBool        ListBoxSetColorSpec( ListBox *listBox, const char *colorSpec );
xBool        ListBoxSetFBlock( ListBox *listBox, ListBoxBlock fBlock );
xBool        ListBoxSetFocus( ListBox *listBox );
xBool        ListBoxSetHotBox( ListBox *listBox, const char *hotBox );
xBool        ListBoxSetLeft( ListBox *listBox, int left );
xBool        ListBoxSetMessage( ListBox *listBox, const char *message );
xBool        ListBoxSetRight( ListBox *listBox, int right );
xBool        ListBoxSetSBlock( ListBox *listBox, ListBoxBlock sBlock );
xBool        ListBoxSetText( ListBox *listBox, int position, const char *text );
xBool        ListBoxSetTop( ListBox *listBox, int top );
xBool        ListBoxSetTopItem( ListBox *listBox, int topItem );
xBool        ListBoxSetVScroll( ListBox *listBox, ScrollBar *vScroll );


typedef struct TBColumn TBColumn;

typedef const char *( *TBColumnBlock )( TBColumn *column );
typedef void ( *TBColumnColorBlock )( TBColumn *column, int colors[ 4 ] );

void               TBColumnFree( TBColumn *column );
void              *TBColumnGetCargo( const TBColumn *column );
const char        *TBColumnGetColSep( const TBColumn *column );
xBool              TBColumnGetDefColor( const TBColumn *column, int colors[ 4 ] );
const char        *TBColumnGetFooting( const TBColumn *column );
const char        *TBColumnGetFootSep( const TBColumn *column );
const char        *TBColumnGetHeading( const TBColumn *column );
const char        *TBColumnGetHeadSep( const TBColumn *column );
int                TBColumnGetWidth( const TBColumn *column );
TBColumn          *TBColumnNew( const char *heading, TBColumnBlock block );
xBool              TBColumnSetCargo( TBColumn *column, void *cargo );
xBool              TBColumnSetColorBlock( TBColumn *column, TBColumnColorBlock block );
xBool              TBColumnSetColSep( TBColumn *column, const char *colSep );
xBool              TBColumnSetDefColor( TBColumn *column, const int colors[ 4 ] );
xBool              TBColumnSetFooting( TBColumn *column, const char *footing );
xBool              TBColumnSetFootSep( TBColumn *column, const char *footSep );
xBool              TBColumnSetHeading( TBColumn *column, const char *heading );
xBool              TBColumnSetHeadSep( TBColumn *column, const char *headSep );
xBool              TBColumnSetStyle( TBColumn *column, int style, int setting );
xBool              TBColumnSetWidth( TBColumn *column, int width );



typedef struct TBrowse TBrowse;

typedef void ( *TBrowseGoBlock )( TBrowse *browse );
typedef int ( *TBrowseSkipBlock )( TBrowse *browse, int rows );

typedef int ( *TBrowseKeyBlock )( TBrowse *browse, int key );

typedef struct
{
   const char      *colorSpec;
   const char      *border;
   const char      *colSep;
   const char      *headSep;
   const char      *footSep;
   const char      *message;
   int              freeze;
   int              rowPos;
   int              colPos;
   TBrowseGoBlock   goTopBlock;
   TBrowseGoBlock   goBottomBlock;
   TBrowseSkipBlock skipBlock;
   void            *cargo;
} TBrowseInstance;

xBool            TBrowseAddColumn( TBrowse *browse, TBColumn *column );
int              TBrowseApplyKey( TBrowse *browse, int key );
xBool            TBrowseColorRect( TBrowse *browse, const int rect[ 4 ], const int colors[ 2 ] );
int              TBrowseColWidth( TBrowse *browse, int column );
xBool            TBrowseConfigure( TBrowse *browse );
xBool            TBrowseDeHilite( TBrowse *browse );
TBColumn        *TBrowseDelColumn( TBrowse *browse, int position );
xBool            TBrowseDown( TBrowse *browse );
xBool            TBrowseEnd( TBrowse *browse );
xBool            TBrowseForceStable( TBrowse *browse );
void             TBrowseFree( TBrowse *browse );
xBool            TBrowseGetAutoLite( const TBrowse *browse );
const char      *TBrowseGetBorder( const TBrowse *browse );
void            *TBrowseGetCargo( const TBrowse *browse );
int              TBrowseGetColCount( const TBrowse *browse );
const char      *TBrowseGetColorSpec( const TBrowse *browse );
int              TBrowseGetColPos( const TBrowse *browse );
const char      *TBrowseGetColSep( const TBrowse *browse );
TBColumn        *TBrowseGetColumn( const TBrowse *browse, int position );
const char      *TBrowseGetFootSep( const TBrowse *browse );
int              TBrowseGetFreeze( const TBrowse *browse );
const char      *TBrowseGetHeadSep( const TBrowse *browse );
xBool            TBrowseGetHitBottom( const TBrowse *browse );
xBool            TBrowseGetHitTop( const TBrowse *browse );
int              TBrowseGetLeftVisible( const TBrowse *browse );
int              TBrowseGetMColPos( const TBrowse *browse );
const char      *TBrowseGetMessage( const TBrowse *browse );
int              TBrowseGetMRowPos( const TBrowse *browse );
int              TBrowseGetNBottom( const TBrowse *browse );
int              TBrowseGetNLeft( const TBrowse *browse );
int              TBrowseGetNRight( const TBrowse *browse );
int              TBrowseGetNTop( const TBrowse *browse );
int              TBrowseGetRightVisible( const TBrowse *browse );
int              TBrowseGetRowCount( const TBrowse *browse );
int              TBrowseGetRowPos( const TBrowse *browse );
xBool            TBrowseGetStable( const TBrowse *browse );
xBool            TBrowseGoBottom( TBrowse *browse );
xBool            TBrowseGoTop( TBrowse *browse );
xBool            TBrowseHilite( TBrowse *browse );
int              TBrowseHitTest( TBrowse *browse, int row, int col );
xBool            TBrowseHome( TBrowse *browse );
TBColumn        *TBrowseInsColumn( TBrowse *browse, int position, TBColumn *column );
xBool            TBrowseInvalidate( TBrowse *browse );
xBool            TBrowseLeft( TBrowse *browse );
TBrowse         *TBrowseNew( int top, int left, int bottom, int right, const TBrowseInstance *instance );
xBool            TBrowsePageDown( TBrowse *browse );
xBool            TBrowsePageUp( TBrowse *browse );
xBool            TBrowsePanEnd( TBrowse *browse );
xBool            TBrowsePanHome( TBrowse *browse );
xBool            TBrowsePanLeft( TBrowse *browse );
xBool            TBrowsePanRight( TBrowse *browse );
xBool            TBrowseRefreshAll( TBrowse *browse );
xBool            TBrowseRefreshCurrent( TBrowse *browse );
xBool            TBrowseRight( TBrowse *browse );
xBool            TBrowseSetAutoLite( TBrowse *browse, xBool autoLite );
xBool            TBrowseSetBorder( TBrowse *browse, const char *border );
xBool            TBrowseSetCargo( TBrowse *browse, void *cargo );
xBool            TBrowseSetColorSpec( TBrowse *browse, const char *colorSpec );
xBool            TBrowseSetColPos( TBrowse *browse, int colPos );
xBool            TBrowseSetColSep( TBrowse *browse, const char *colSep );
TBColumn        *TBrowseSetColumn( TBrowse *browse, int position, TBColumn *column );
xBool            TBrowseSetFootSep( TBrowse *browse, const char *footSep );
xBool            TBrowseSetFreeze( TBrowse *browse, int freeze );
xBool            TBrowseSetGoBottomBlock( TBrowse *browse, TBrowseGoBlock block );
xBool            TBrowseSetGoTopBlock( TBrowse *browse, TBrowseGoBlock block );
xBool            TBrowseSetHeadSep( TBrowse *browse, const char *headSep );
xBool            TBrowseSetHitBottom( TBrowse *browse, xBool hitBottom );
xBool            TBrowseSetHitTop( TBrowse *browse, xBool hitTop );
TBrowseKeyBlock  TBrowseSetKey( TBrowse *browse, int key, TBrowseKeyBlock block );
xBool            TBrowseSetMColPos( TBrowse *browse, int mColPos );
xBool            TBrowseSetMessage( TBrowse *browse, const char *message );
xBool            TBrowseSetMRowPos( TBrowse *browse, int mRowPos );
xBool            TBrowseSetNBottom( TBrowse *browse, int nBottom );
xBool            TBrowseSetNLeft( TBrowse *browse, int nLeft );
xBool            TBrowseSetNRight( TBrowse *browse, int nRight );
xBool            TBrowseSetNTop( TBrowse *browse, int nTop );
xBool            TBrowseSetRowPos( TBrowse *browse, int rowPos );
xBool            TBrowseSetSkipBlock( TBrowse *browse, TBrowseSkipBlock block );
xBool            TBrowseSetStable( TBrowse *browse, xBool stable );
xBool            TBrowseSetStyle( TBrowse *browse, int style, int setting );
xBool            TBrowseStabilize( TBrowse *browse );
xBool            TBrowseUp( TBrowse *browse );


char        classesAltLetter( int key );
xBool       classesBoxValid( const char *box );
int         classesCaptionLength( const char *caption );
xBool       classesCaptionHit( const char *caption, int capRow, int capCol, int row, int col );
void        classesCharAt( const char *text, int index, char *out );
const char *classesColor( const char *spec, int index, char *color, size_t size );
char       *classesDefaultColor( const char *standard, const int *parts, int count );
void        classesDrawCaption( int row, int col, const char *caption, const char *color, const char *accelColor );
int         classesFrameHit( int top, int left, int bottom, int right, int row, int col );
xBool       classesIsAccel( const char *caption, int key );
int         classesLength( const char *text );
void        classesText( char **field, const char *text, const char *standard );
void        classesWrite( int row, int col, const char *text, const char *color );


struct ScrollBar
{
   int            start;
   int            end;
   int            offset;
   int            orient;
   char          *colorSpec;
   char          *style;
   int            barLength;
   int            current;
   int            total;
   int            thumbPos;
   ScrollBarBlock sBlock;
   void          *cargo;
};


struct MenuItem
{
   char          *caption;
   char          *message;
   char          *style;
   int            shortcut;
   int            id;
   xBool          checked;
   xBool          enabled;
   MenuItemBlock  block;
   PopUpMenu     *popUp;
   void          *cargo;
};

struct PopUpMenu
{
   int            top;
   int            left;
   int            bottom;
   int            right;
   char          *border;
   char          *colorSpec;
   int            current;
   xBool          isOpen;
   void          *cargo;
   MenuItem     **items;
   int            itemCount;
   int            capacity;
   char          *screen;
   int            screenTop;
   int            screenLeft;
   int            screenBottom;
   int            screenRight;
};

struct TopBarMenu
{
   int            row;
   int            left;
   int            right;
   char          *colorSpec;
   int            current;
   void          *cargo;
   MenuItem     **items;
   int            itemCount;
   int            capacity;
};


typedef struct
{
   char *text;
   char *data;
} ListBoxEntry;

struct ListBox
{
   int           top;
   int           left;
   int           bottom;
   int           right;
   char         *caption;
   int           capRow;
   int           capCol;
   char         *colorSpec;
   char         *coldBox;
   char         *hotBox;
   char         *message;
   int           buffer;
   int           topItem;
   xBool         dropDown;
   xBool         isOpen;
   xBool         hasFocus;
   xBool         typeOut;
   ListBoxBlock  fBlock;
   ListBoxBlock  sBlock;
   void         *cargo;
   ScrollBar    *vScroll;
   ListBoxEntry *items;
   int           itemCount;
   int           capacity;
   char         *screen;
   int           screenTop;
   int           screenLeft;
   int           screenBottom;
   int           screenRight;
   int           cursor;
};


struct TBColumn
{
   TBColumnBlock block;
   char   type;    /* of the last value: C, D, L or N */
   char  *heading;
   char  *footing;
   char  *colSep;
   char  *headSep;
   char  *footSep;
   int    width;
   int    defColor[ 4 ];
   void  *cargo;
   TBColumnColorBlock colorBlock;
   xBool      *styles;
   int         styleCount;
};


typedef struct
{
   RadioButto *radioButto;
   int owned;
   ITEM fBlock;
   ITEM sBlock;
} RadioButtoObject;

typedef struct
{
   MenuItem *item;
   int owned;
   ITEM data;
} MenuItemObject;

typedef struct
{
   PopUpMenu *popUp;
   int owned;
   ITEM items;
} PopUpObject;

typedef struct
{
   ScrollBar *scrollBar;
   int owned;
   ITEM sBlock;
} ScrollBarObject;

typedef struct
{
   TBColumn *column;
   int owned;
   ITEM block;
   ITEM colorBlock;
   ITEM preBlock;
   ITEM postBlock;
   ITEM picture;
   ITEM value;
   ITEM text;
} TBColumnObject;

void controlEval( const ITEM *code );
void controlEvalInto( const ITEM *code, ITEM *result, int32_t argc, const ARG *args );
void controlRetText( CALL_CTX *ctx, const char *text );
void tbColumnGiveBack( TBColumn *column );
TBColumnObject *tbColumnObject( const ITEM *object );
void menuItemGiveBack( MenuItem *item );
MenuItemObject *menuItemObject( const ITEM *object );
void popUpGiveBack( PopUpMenu *popUp );
PopUpObject *popUpObject( const ITEM *object );
RadioButtoObject *radioButtoObject( const ITEM *object );
void scrollBarGiveBack( ScrollBar *scrollBar );
ScrollBarObject *scrollBarObject( const ITEM *object );

#endif
