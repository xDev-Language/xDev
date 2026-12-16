/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: popupmenu.c
 *
 */

#include "controls.h"

#define POPUP_COLOR  "N/W,W/N,W+/W,W+/N,N+/W,W/N"
#define POPUP_BORDER_DEFAULT B_SINGLE SEPARATOR_SINGLE

static const int popupParts[ 6 ] = { 5, 2, 4, 2, 1, 3 };

/* ---------------------------------------------------------------------------------------------
   PopUpMenu: creating and freeing
   --------------------------------------------------------------------------------------------- */

void PopUpFree( PopUpMenu *popUp )
{
   if( !popUp )
      return;

   for( int i = 0; i < popUp->itemCount; ++i )
      MenuItemFree( popUp->items[ i ] );

   xfree( popUp->items );
   xfree( popUp->border );
   xfree( popUp->colorSpec );
   xfree( popUp->screen );
   xfree( popUp );
}

// T when the border has 0 or 11 characters
static xBool popupBorderValid( const char *border )
{
   int length = classesLength( border );

   return IIF( length == 0 || length == 11, T, F );
}

// Create a new PopUpMenu object, closed and without items; every coordinate may be NIL, and then
// the first display places the menu by the other coordinates or in the middle of the screen;
// instance NULL, or its NULL texts, keep the defaults (a border not of 0 or 11 characters gives
// the default border)
PopUpMenu *PopUpNew( int top, int left, int bottom, int right, const PopUpInstance *instance )
{
   static const PopUpInstance standard;
   PopUpMenu                 *popUp = xgrabz( sizeof( PopUpMenu ) );

   if( !instance )
      instance = &standard;

   popUp->top = top;
   popUp->left = left;
   popUp->bottom = bottom;
   popUp->right = right;
   popUp->border = xstrdup( IIF( instance->border && popupBorderValid( instance->border ), instance->border, POPUP_BORDER_DEFAULT ) );
   popUp->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( POPUP_COLOR, popupParts, 6 ) );
   popUp->cargo = instance->cargo;

   return popUp;
}

/* ---------------------------------------------------------------------------------------------
   PopUpMenu: instance variables
   --------------------------------------------------------------------------------------------- */

const char *PopUpGetBorder( const PopUpMenu *popUp )
{
   return popUp ? popUp->border : NULL;
}

// The bottom screen row of the menu; NIL until the first display when not given; 0 with no menu
int PopUpGetBottom( const PopUpMenu *popUp )
{
   return popUp ? popUp->bottom : 0;
}

// The cargo of the menu; NULL with no menu
void *PopUpGetCargo( const PopUpMenu *popUp )
{
   return popUp ? popUp->cargo : NULL;
}

// The colors of the menu; NULL with no menu
const char *PopUpGetColorSpec( const PopUpMenu *popUp )
{
   return popUp ? popUp->colorSpec : NULL;
}

// The selected item, from 1; 0 when the menu is closed or with no menu
int PopUpGetCurrent( const PopUpMenu *popUp )
{
   return popUp ? popUp->current : 0;
}

// The number of items of the menu; 0 with no menu
int PopUpGetItemCount( const PopUpMenu *popUp )
{
   return popUp ? popUp->itemCount : 0;
}

// The left screen column of the menu; NIL until the first display when not given; 0 with no
// menu
int PopUpGetLeft( const PopUpMenu *popUp )
{
   return popUp ? popUp->left : 0;
}

// The right screen column of the menu; NIL until the first display when not given; 0 with no
// menu
int PopUpGetRight( const PopUpMenu *popUp )
{
   return popUp ? popUp->right : 0;
}

// The top screen row of the menu; NIL until the first display when not given; 0 with no menu
int PopUpGetTop( const PopUpMenu *popUp )
{
   return popUp ? popUp->top : 0;
}

// The width needed by the widest item inside the border: the caption without '&', the check
// mark column and the mark of a submenu; 0 with no items or no menu
int PopUpGetWidth( const PopUpMenu *popUp )
{
   int width = 0;

   if( !popUp )
      return 0;

   for( int i = 0; i < popUp->itemCount; ++i )
   {
      const MenuItem *item = popUp->items[ i ];
      int             itemWidth = classesCaptionLength( item->caption ) + IIF( item->popUp, 3, 2 );

      width = IIF( itemWidth > width, itemWidth, width );
   }

   return width;
}

xBool PopUpSetBorder( PopUpMenu *popUp, const char *border )
{
   if( !popUp || ( border && !popupBorderValid( border ) ) )
      return F;

   classesText( &popUp->border, border, POPUP_BORDER_DEFAULT );

   return T;
}

xBool PopUpSetBottom( PopUpMenu *popUp, int bottom )
{
   if( !popUp )
      return F;

   popUp->bottom = bottom;

   return T;
}

xBool PopUpSetCargo( PopUpMenu *popUp, void *cargo )
{
   if( !popUp )
      return F;

   popUp->cargo = cargo;

   return T;
}

xBool PopUpSetColorSpec( PopUpMenu *popUp, const char *colorSpec )
{
   if( !popUp )
      return F;

   if( colorSpec )
      classesText( &popUp->colorSpec, colorSpec, NULL );
   else
   {
      xfree( popUp->colorSpec );
      popUp->colorSpec = classesDefaultColor( POPUP_COLOR, popupParts, 6 );
   }

   return T;
}

xBool PopUpSetLeft( PopUpMenu *popUp, int left )
{
   if( !popUp )
      return F;

   popUp->left = left;

   return T;
}

xBool PopUpSetRight( PopUpMenu *popUp, int right )
{
   if( !popUp )
      return F;

   popUp->right = right;

   return T;
}

xBool PopUpSetTop( PopUpMenu *popUp, int top )
{
   if( !popUp )
      return F;

   popUp->top = top;

   return T;
}


static xBool popupIsSeparator( const MenuItem *item )
{
   return strcmp( item->caption, MENU_SEPARATOR ) == 0;
}

// The first selectable item (enabled, not a separator) from position from, step 1 or -1; 0 when
// there is none
static int popupSelectable( const PopUpMenu *popUp, int from, int step )
{
   for( int position = from; position >= 1 && position <= popUp->itemCount; position += step )
   {
      const MenuItem *item = popUp->items[ position - 1 ];

      if( item->enabled && !popupIsSeparator( item ) )
         return position;
   }

   return 0;
}


static void popupInsert( PopUpMenu *popUp, int index, MenuItem *item )
{
   if( popUp->itemCount >= popUp->capacity )
   {
      popUp->capacity += 8;
      popUp->items = xrealloc( popUp->items, ( size_t )popUp->capacity * sizeof( MenuItem * ) );
   }

   memmove( &popUp->items[ index + 1 ], &popUp->items[ index ], ( size_t )( popUp->itemCount - index ) * sizeof( MenuItem * ) );
   popUp->items[ index ] = item;
   ++popUp->itemCount;
}

// Append a menu item to the menu; from now on the menu owns it and PopUpFree() releases it; F
// when item is NULL
xBool PopUpAddItem( PopUpMenu *popUp, MenuItem *item )
{
   if( !popUp || !item )
      return F;

   popupInsert( popUp, popUp->itemCount, item );

   return T;
}

MenuItem *PopUpRemoveItem( PopUpMenu *popUp, int position )
{
   MenuItem *item;

   if( !popUp || position < 1 || position > popUp->itemCount )
      return NULL;

   item = popUp->items[ position - 1 ];
   memmove( &popUp->items[ position - 1 ], &popUp->items[ position ], ( size_t )( popUp->itemCount - position ) * sizeof( MenuItem * ) );
   --popUp->itemCount;
   if( position < popUp->current )
      --popUp->current;
   else if( position == popUp->current )
   {
      popUp->current = popupSelectable( popUp, position, 1 );
      if( popUp->current == 0 )
         popUp->current = popupSelectable( popUp, position - 1, -1 );
   }

   return item;
}

MenuItem *PopUpReplaceItem( PopUpMenu *popUp, int position, MenuItem *item )
{
   MenuItem *old;

   if( !popUp || !item || position < 1 || position > popUp->itemCount )
      return NULL;

   old = popUp->items[ position - 1 ];
   popUp->items[ position - 1 ] = item;

   return old;
}

MenuItem *PopUpGetItem( const PopUpMenu *popUp, int position )
{
   if( !popUp || position < 1 || position > popUp->itemCount )
      return NULL;

   return popUp->items[ position - 1 ];
}

// Insert a menu item at position, from 1 to itemCount; the items from there move down and the
// menu owns the new one; F when item is NULL or position is not in the menu, then the item stays
// with the caller
xBool PopUpInsItem( PopUpMenu *popUp, int position, MenuItem *item )
{
   if( !popUp || !item || position < 1 || position > popUp->itemCount )
      return F;

   popupInsert( popUp, position - 1, item );
   if( position <= popUp->current )
      ++popUp->current;

   return T;
}


static void popupBorder( const PopUpMenu *popUp, int from, int count, const char *fill, char *out )
{
   char   letter[ 5 ];
   size_t used = 0;

   *out = 0;
   for( int i = 0; i < count; ++i )
   {
      size_t length;

      if( *popUp->border )
         classesCharAt( popUp->border, from + i, letter );
      else
         snprintf( letter, sizeof( letter ), "%s", IIF( fill, fill, " " ) );

      length = strlen( letter );
      memcpy( out + used, letter, length + 1 );
      used += length;
   }
}

// Place the menu: a NIL top or left follows bottom or right, or centers the menu; bottom and
// right follow the items; the menu is moved to stay on the screen
static void popupPlace( PopUpMenu *popUp )
{
   int width = PopUpGetWidth( popUp );
   int height = popUp->itemCount;

   if( popUp->top == NIL )
      popUp->top = IIF( popUp->bottom == NIL, ( MaxRow() + 1 - ( height + 2 ) ) / 2, popUp->bottom - height - 1 );

   if( popUp->left == NIL )
      popUp->left = IIF( popUp->right == NIL, ( MaxCol() + 1 - ( width + 2 ) ) / 2, popUp->right - width - 1 );

   if( popUp->top + height + 1 > MaxRow() )
      popUp->top = MaxRow() - height - 1;

   if( popUp->left + width + 1 > MaxCol() )
      popUp->left = MaxCol() - width - 1;

   popUp->top = IIF( popUp->top < 0, 0, popUp->top );
   popUp->left = IIF( popUp->left < 0, 0, popUp->left );
   popUp->bottom = popUp->top + height + 1;
   popUp->right = popUp->left + width + 1;
}

// Draw the separator at row: the left, middle and right characters of the border in the border
// color; a border "" draws MENU_SEPARATOR between spaces
static void popupSeparator( const PopUpMenu *popUp, int row, int width, const char *color )
{
   char   end[ 5 ];
   char   middle[ 5 ];
   char  *line = xgrab( ( size_t )width * 4 + 1 );
   size_t length;

   popupBorder( popUp, 8, 1, NULL, end );
   classesWrite( row, popUp->left, end, color );
   popupBorder( popUp, 9, 1, MENU_SEPARATOR, middle );
   length = strlen( middle );
   *line = 0;
   for( int i = 0; i < width; ++i )
      memcpy( line + ( size_t )i * length, middle, length + 1 );

   classesWrite( row, popUp->left + 1, line, color );
   popupBorder( popUp, 10, 1, NULL, end );
   classesWrite( row, popUp->right, end, color );
   xfree( line );
}

// Draw the item at position, from 1, on its row: the check mark, the caption with its
// accelerator key and the mark of a submenu; the current item in colors 2 and 4, a disabled one
// in color 5, the others in colors 1 and 3; a submenu is placed right of the item
static void popupItem( const PopUpMenu *popUp, int position, int width )
{
   const MenuItem *item = popUp->items[ position - 1 ];
   int             row = popUp->top + position;
   char            color[ CLRSTR_LEN ];
   char            accelColor[ CLRSTR_LEN ];
   char            mark[ 5 ];
   char           *blank = xgrab( ( size_t )width + 1 );

   if( position == popUp->current )
   {
      classesColor( popUp->colorSpec, 2, color, sizeof( color ) );
      classesColor( popUp->colorSpec, 4, accelColor, sizeof( accelColor ) );
   }
   else if( !item->enabled )
   {
      classesColor( popUp->colorSpec, 5, color, sizeof( color ) );
      snprintf( accelColor, sizeof( accelColor ), "%s", color );
   }
   else
   {
      classesColor( popUp->colorSpec, 1, color, sizeof( color ) );
      classesColor( popUp->colorSpec, 3, accelColor, sizeof( accelColor ) );
   }

   memset( blank, ' ', ( size_t )width );
   blank[ width ] = 0;
   classesWrite( row, popUp->left + 1, blank, color );
   xfree( blank );
   if( item->checked )
   {
      classesCharAt( item->style, 0, mark );
      classesWrite( row, popUp->left + 1, mark, color );
   }

   classesDrawCaption( row, popUp->left + 2, item->caption, color, accelColor );
   if( item->popUp )
   {
      classesCharAt( item->style, 1, mark );
      classesWrite( row, popUp->right - 1, mark, color );
      item->popUp->top = row;
      item->popUp->left = popUp->right + 1;
      item->popUp->bottom = NIL;
      item->popUp->right = NIL;
   }
}

static void popupSave( PopUpMenu *popUp )
{
   if( popUp->screen )
      RestScreen( popUp->screenTop, popUp->screenLeft, popUp->screenBottom, popUp->screenRight, popUp->screen );

   xfree( popUp->screen );
   popUp->screenTop = popUp->top;
   popUp->screenLeft = popUp->left;
   popUp->screenBottom = popUp->bottom;
   popUp->screenRight = popUp->right;
   popUp->screen = SaveScreen( popUp->screenTop, popUp->screenLeft, popUp->screenBottom, popUp->screenRight );
}

// Close an open menu: with closeChild not F (NIL: T) the open submenu of the current item is
// closed first, and so on down; the screen under the menu comes back and current is 0; nothing
// for a closed menu
xBool PopUpClose( PopUpMenu *popUp, int closeChild )
{
   PopUpMenu *child;

   if( !popUp )
      return F;

   if( !popUp->isOpen )
      return T;

   if( closeChild != F && popUp->current >= 1 && popUp->current <= popUp->itemCount )
   {
      child = popUp->items[ popUp->current - 1 ]->popUp;
      if( child && child->isOpen )
         PopUpClose( child, closeChild );
   }

   if( popUp->screen )
      RestScreen( popUp->screenTop, popUp->screenLeft, popUp->screenBottom, popUp->screenRight, popUp->screen );

   xfree( popUp->screen );
   popUp->screen = NULL;
   popUp->isOpen = F;
   popUp->current = 0;

   return T;
}

xBool PopUpDisplay( PopUpMenu *popUp )
{
   char frame[ 8 * 4 + 1 ];
   char color[ CLRSTR_LEN ];
   int  width;

   if( !popUp )
      return F;

   if( !popUp->isOpen )
      return T;

   popupPlace( popUp );
   width = popUp->right - popUp->left - 1;
   classesColor( popUp->colorSpec, 6, color, sizeof( color ) );
   popupBorder( popUp, 0, 8, NULL, frame );
   DispBegin();
   if( popUp->top != popUp->screenTop || popUp->left != popUp->screenLeft || popUp->bottom != popUp->screenBottom || popUp->right != popUp->screenRight )
      popupSave( popUp );

   DispBox( popUp->top, popUp->left, popUp->bottom, popUp->right, frame, color );
   for( int position = 1; position <= popUp->itemCount; ++position )
   {
      if( popupIsSeparator( popUp->items[ position - 1 ] ) )
         popupSeparator( popUp, popUp->top + position, width, color );
      else
         popupItem( popUp, position, width );
   }

   DispEnd();

   return T;
}

int PopUpHitTest( const PopUpMenu *popUp, int row, int col )
{
   int hit;

   if( !popUp || !popUp->isOpen )
      return HTNOWHERE;

   hit = classesFrameHit( popUp->top, popUp->left, popUp->bottom, popUp->right, row, col );
   if( hit != HTNOWHERE )
      return hit;

   if( row <= popUp->top || row >= popUp->bottom || col <= popUp->left || col >= popUp->right )
      return HTNOWHERE;

   /* top and bottom are assignable and DelItem() does not redraw: the row must still be an item */
   if( row - popUp->top > popUp->itemCount )
      return HTNOWHERE;

   return IIF( popupIsSeparator( popUp->items[ row - popUp->top - 1 ] ), HTSEPARATOR, row - popUp->top );
}

// T when the menu is open: after PopUpOpen() and before PopUpClose()
xBool PopUpIsOpen( const PopUpMenu *popUp )
{
   return popUp ? popUp->isOpen : F;
}

// Open a closed menu: it is placed, the screen under it is saved and it is drawn; nothing for an
// open menu
xBool PopUpOpen( PopUpMenu *popUp )
{
   if( !popUp )
      return F;

   if( popUp->isOpen )
      return T;

   popupPlace( popUp );
   popupSave( popUp );
   popUp->isOpen = T;
   PopUpDisplay( popUp );

   return T;
}


int PopUpGetAccel( const PopUpMenu *popUp, int key )
{
   if( !popUp )
      return 0;

   for( int position = 1; position <= popUp->itemCount; ++position )
   {
      if( classesIsAccel( popUp->items[ position - 1 ]->caption, key ) )
         return position;
   }

   return 0;
}

int PopUpGetFirst( const PopUpMenu *popUp )
{
   return popUp ? popupSelectable( popUp, 1, 1 ) : 0;
}

// The last selectable item, from 1; 0 when there is none
int PopUpGetLast( const PopUpMenu *popUp )
{
   return popUp ? popupSelectable( popUp, popUp->itemCount, -1 ) : 0;
}

// The next selectable item after the current one, from 1; 0 when there is none
int PopUpGetNext( const PopUpMenu *popUp )
{
   return popUp ? popupSelectable( popUp, popUp->current + 1, 1 ) : 0;
}

// The previous selectable item before the current one, from 1; 0 when there is none
int PopUpGetPrev( const PopUpMenu *popUp )
{
   return popUp ? popupSelectable( popUp, popUp->current - 1, -1 ) : 0;
}

// The first item, from 1, whose shortcut key is key; 0 when there is none or key is 0
int PopUpGetShortct( const PopUpMenu *popUp, int key )
{
   if( !popUp || key == 0 )
      return 0;

   for( int position = 1; position <= popUp->itemCount; ++position )
   {
      if( popUp->items[ position - 1 ]->shortcut == key )
         return position;
   }

   return 0;
}

xBool PopUpSelect( PopUpMenu *popUp, int position )
{
   if( !popUp )
      return F;

   if( position != 0 && popupSelectable( popUp, position, 1 ) != position )
      return F;

   popUp->current = position;

   return T;
}

enum
{
   POPUP_HANDLE = 1,
   POPUP_CARGO
};


static void popUpDrop( PopUpMenu *popUp )
{
   int position;

   for( position = PopUpGetItemCount( popUp ); position > 0; --position )
      menuItemGiveBack( PopUpRemoveItem( popUp, position ) );

   PopUpFree( popUp );
}

void popUpGiveBack( PopUpMenu *popUp )
{
   PopUpObject *object;

   if( popUp == NULL )
      return;

   object = ( PopUpObject * )PopUpGetCargo( popUp );
   if( object != NULL )
      object->owned = 0;
   else
      popUpDrop( popUp );
}

static void popUpRelease( void *cargo )
{
   PopUpObject *object = ( PopUpObject * )cargo;

   if( object->owned )
      PopUpSetCargo( object->popUp, NULL );
   else if( object->popUp != NULL )
      popUpDrop( object->popUp );

   object->popUp = NULL;
   ItemClear( &object->items );
}

static void popUpMark( void *cargo )
{
   PopUpObject *object = ( PopUpObject * )cargo;

   gcMarkItem( &object->items );
}

static const GC_FUNCS popUpGC = { popUpRelease, popUpMark };

PopUpObject *popUpObject( const ITEM *object )
{
   PopUpObject *handle = NULL;

   if( object != NULL && IS_ARRAY( object ) )
      handle = ( PopUpObject * )ItemGetPtrGC( ArrayGetItemPtr( object, POPUP_HANDLE ), &popUpGC );

   if( handle == NULL || handle->popUp == NULL )
      return NULL;

   return handle;
}

static PopUpObject *popUpSelf( CALL_CTX *ctx )
{
   PopUpObject *object = popUpObject( ctx->self );

   if( object == NULL )
      errorRaiseNamed( ctx->result, 3000, "POPUPMENU" );

   return object;
}

static void popUpRetCoordinate( CALL_CTX *ctx, int value )
{
   if( value == NIL )
      ret( ctx );
   else
      retni( ctx, value );
}


FUNC_STATIC( POPUP_BORDER )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && PopUpSetBorder( object->popUp, parc( ctx, 1 ) ), "POPUPMENU:BORDER" );
   }

   retc( ctx, PopUpGetBorder( object->popUp ) );
}

FUNC_STATIC( POPUP_BOTTOM )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "POPUPMENU:BOTTOM" );
      PopUpSetBottom( object->popUp, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) );
   }

   popUpRetCoordinate( ctx, PopUpGetBottom( object->popUp ) );
}

FUNC_STATIC( POPUP_COLORSPEC )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "POPUPMENU:COLORSPEC" );
      GTCHECK( ctx, "POPUPMENU:COLORSPEC" );
      PopUpSetColorSpec( object->popUp, parc( ctx, 1 ) );
   }

   retc( ctx, PopUpGetColorSpec( object->popUp ) );
}

FUNC_STATIC( POPUP_CURRENT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetCurrent( object->popUp ) );
}

FUNC_STATIC( POPUP_ITEMCOUNT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetItemCount( object->popUp ) );
}

FUNC_STATIC( POPUP_LEFT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "POPUPMENU:LEFT" );
      PopUpSetLeft( object->popUp, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) );
   }

   popUpRetCoordinate( ctx, PopUpGetLeft( object->popUp ) );
}

FUNC_STATIC( POPUP_RIGHT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "POPUPMENU:RIGHT" );
      PopUpSetRight( object->popUp, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) );
   }

   popUpRetCoordinate( ctx, PopUpGetRight( object->popUp ) );
}

FUNC_STATIC( POPUP_TOP )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "POPUPMENU:TOP" );
      PopUpSetTop( object->popUp, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) );
   }

   popUpRetCoordinate( ctx, PopUpGetTop( object->popUp ) );
}

FUNC_STATIC( POPUP_WIDTH )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetWidth( object->popUp ) );
}


FUNC_STATIC( POPUP_ADDITEM )
{
   PopUpObject *object = popUpSelf( ctx );
   MenuItemObject *item;

   if( object == NULL )
      return;

   item = menuItemObject( paritem( ctx, 1 ) );
   ARGCHECK( ctx, item != NULL && !item->owned, "POPUPMENU:ADDITEM" );
   if( PopUpAddItem( object->popUp, item->item ) )
   {
      item->owned = 1;
      ArrayAdd( &object->items, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_CLOSE )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "POPUPMENU:CLOSE" );
   GTCHECK( ctx, "POPUPMENU:CLOSE" );
   PopUpClose( object->popUp, IIF( ARG_ISLOG( ctx, 1 ), parl( ctx, 1 ), NIL ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_DELITEM )
{
   PopUpObject *object = popUpSelf( ctx );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "POPUPMENU:DELITEM" );
   position = parni( ctx, 1 );
   if( position >= 1 && position <= PopUpGetItemCount( object->popUp ) )
   {
      menuItemGiveBack( PopUpRemoveItem( object->popUp, position ) );
      ArrayDel( &object->items, ( size_t )position );
      ArraySize( &object->items, ( size_t )PopUpGetItemCount( object->popUp ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_DISPLAY )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "POPUPMENU:DISPLAY" );
   PopUpDisplay( object->popUp );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_GETACCEL )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "POPUPMENU:GETACCEL" );
   retni( ctx, PopUpGetAccel( object->popUp, parni( ctx, 1 ) ) );
}

FUNC_STATIC( POPUP_GETFIRST )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetFirst( object->popUp ) );
}

FUNC_STATIC( POPUP_GETITEM )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "POPUPMENU:GETITEM" );
   ret( ctx );
   if( parni( ctx, 1 ) >= 1 )
      ArrayGet( &object->items, ( size_t )parni( ctx, 1 ), ctx->result );
}

FUNC_STATIC( POPUP_GETLAST )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetLast( object->popUp ) );
}

FUNC_STATIC( POPUP_GETNEXT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetNext( object->popUp ) );
}

FUNC_STATIC( POPUP_GETPREV )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, PopUpGetPrev( object->popUp ) );
}

FUNC_STATIC( POPUP_GETSHORTCT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "POPUPMENU:GETSHORTCT" );
   retni( ctx, PopUpGetShortct( object->popUp, parni( ctx, 1 ) ) );
}

FUNC_STATIC( POPUP_HITTEST )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "POPUPMENU:HITTEST" );
   retni( ctx, PopUpHitTest( object->popUp, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( POPUP_INSITEM )
{
   PopUpObject *object = popUpSelf( ctx );
   MenuItemObject *item;
   int position;

   if( object == NULL )
      return;

   item = menuItemObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && item != NULL && !item->owned, "POPUPMENU:INSITEM" );
   position = parni( ctx, 1 );
   if( PopUpInsItem( object->popUp, position, item->item ) )
   {
      item->owned = 1;
      ArraySize( &object->items, ( size_t )PopUpGetItemCount( object->popUp ) );
      ArrayIns( &object->items, ( size_t )position );
      ArraySet( &object->items, ( size_t )position, paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_ISOPEN )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, PopUpIsOpen( object->popUp ) );
}

FUNC_STATIC( POPUP_OPEN )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "POPUPMENU:OPEN" );
   PopUpOpen( object->popUp );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_SELECT )
{
   PopUpObject *object = popUpSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "POPUPMENU:SELECT" );
   PopUpSelect( object->popUp, parni( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( POPUP_SETITEM )
{
   PopUpObject *object = popUpSelf( ctx );
   MenuItemObject *item;
   int position;

   if( object == NULL )
      return;

   item = menuItemObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && item != NULL, "POPUPMENU:SETITEM" );
   position = parni( ctx, 1 );
   if( PopUpGetItem( object->popUp, position ) != NULL && PopUpGetItem( object->popUp, position ) != item->item )
   {
      ARGCHECK( ctx, !item->owned, "POPUPMENU:SETITEM" );
      menuItemGiveBack( PopUpReplaceItem( object->popUp, position, item->item ) );
      item->owned = 1;
      ArraySet( &object->items, ( size_t )position, paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}


enum
{
   POPUP_METHOD,
   POPUP_READONLY,
   POPUP_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} popUpMessages[] = {
   { "BORDER", FUNCNAME( POPUP_BORDER ), POPUP_ASSIGNABLE },
   { "BOTTOM", FUNCNAME( POPUP_BOTTOM ), POPUP_ASSIGNABLE },
   { "COLORSPEC", FUNCNAME( POPUP_COLORSPEC ), POPUP_ASSIGNABLE },
   { "CURRENT", FUNCNAME( POPUP_CURRENT ), POPUP_READONLY },
   { "ITEMCOUNT", FUNCNAME( POPUP_ITEMCOUNT ), POPUP_READONLY },
   { "LEFT", FUNCNAME( POPUP_LEFT ), POPUP_ASSIGNABLE },
   { "RIGHT", FUNCNAME( POPUP_RIGHT ), POPUP_ASSIGNABLE },
   { "TOP", FUNCNAME( POPUP_TOP ), POPUP_ASSIGNABLE },
   { "WIDTH", FUNCNAME( POPUP_WIDTH ), POPUP_READONLY },
   { "ADDITEM", FUNCNAME( POPUP_ADDITEM ), POPUP_METHOD },
   { "CLOSE", FUNCNAME( POPUP_CLOSE ), POPUP_METHOD },
   { "DELITEM", FUNCNAME( POPUP_DELITEM ), POPUP_METHOD },
   { "DISPLAY", FUNCNAME( POPUP_DISPLAY ), POPUP_METHOD },
   { "GETACCEL", FUNCNAME( POPUP_GETACCEL ), POPUP_METHOD },
   { "GETFIRST", FUNCNAME( POPUP_GETFIRST ), POPUP_METHOD },
   { "GETITEM", FUNCNAME( POPUP_GETITEM ), POPUP_METHOD },
   { "GETLAST", FUNCNAME( POPUP_GETLAST ), POPUP_METHOD },
   { "GETNEXT", FUNCNAME( POPUP_GETNEXT ), POPUP_METHOD },
   { "GETPREV", FUNCNAME( POPUP_GETPREV ), POPUP_METHOD },
   { "GETSHORTCT", FUNCNAME( POPUP_GETSHORTCT ), POPUP_METHOD },
   { "HITTEST", FUNCNAME( POPUP_HITTEST ), POPUP_METHOD },
   { "INSITEM", FUNCNAME( POPUP_INSITEM ), POPUP_METHOD },
   { "ISOPEN", FUNCNAME( POPUP_ISOPEN ), POPUP_METHOD },
   { "OPEN", FUNCNAME( POPUP_OPEN ), POPUP_METHOD },
   { "SELECT", FUNCNAME( POPUP_SELECT ), POPUP_METHOD },
   { "SETITEM", FUNCNAME( POPUP_SETITEM ), POPUP_METHOD }
};

static CLASS_HANDLE popUpClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( popUpMessages ) / sizeof( popUpMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( POPUP_CARGO, "POPUPMENU" );
      clsAddData( handle, "CARGO", POPUP_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( popUpMessages[i].kind == POPUP_METHOD )
            clsAdd( handle, popUpMessages[i].name, popUpMessages[i].function );
         else
            clsAddAccess( handle, popUpMessages[i].name, popUpMessages[i].function );

         if( popUpMessages[i].kind == POPUP_ASSIGNABLE )
            clsAddAssign( handle, popUpMessages[i].name, popUpMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( POPUP )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = popUpClass();
   PopUpObject *object;
   PopUpMenu *popUp;
   int rect[4];
   int i;

   ret( ctx );
   if( handle == 0 )
      return;

   for( i = 0; i < 4; ++i )
   {
      ARGCHECK_OPT( ctx, i + 1, ARG_ISNIL( ctx, i + 1 ) || ARG_ISNUM( ctx, i + 1 ), "POPUP" );
      rect[i] = IIF( ARG_ISNUM( ctx, i + 1 ), parni( ctx, i + 1 ), NIL );
   }

   GTCHECK( ctx, "POPUP" );

   popUp = PopUpNew( rect[0], rect[1], rect[2], rect[3], NULL );
   if( popUp == NULL )
      return;

   object = ( PopUpObject * )gcAllocate( sizeof( PopUpObject ), &popUpGC );
   object->popUp = popUp;
   PopUpSetCargo( popUp, object );
   ItemPutPtrGC( &pointer, object );
   ArrayNew( &object->items, 0 );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "POPUP" );
      return;
   }

   ArraySet( ctx->result, POPUP_HANDLE, &pointer );
}
