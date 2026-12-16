/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: topbarmenu.c
 *
 */

#include "controls.h"

#define TOPBAR_COLOR "N/W,W/N,W+/W,W+/N,N+/W,W/N"

static const int topbarParts[ 6 ] = { 5, 2, 4, 2, 1, 3 };

/* ---------------------------------------------------------------------------------------------
   TopBarMenu: creating and freeing
   --------------------------------------------------------------------------------------------- */

// Release a TopBarMenu object, its texts and its items with their submenus
void TopBarFree( TopBarMenu *topBar )
{
   if( !topBar )
      return;

   for( int i = 0; i < topBar->itemCount; ++i )
      MenuItemFree( topBar->items[ i ] );

   xfree( topBar->items );
   xfree( topBar->colorSpec );
   xfree( topBar );
}

// Create a new TopBarMenu object on the screen row from column left to right, without items and
// without a selected item; instance NULL, or its NULL texts, keep the defaults; NULL when row,
// left or right is NIL
TopBarMenu *TopBarNew( int row, int left, int right, const TopBarInstance *instance )
{
   static const TopBarInstance standard;
   TopBarMenu                 *topBar;

   if( row == NIL || left == NIL || right == NIL )
      return NULL;

   if( !instance )
      instance = &standard;

   topBar = xgrabz( sizeof( TopBarMenu ) );
   topBar->row = row;
   topBar->left = left;
   topBar->right = right;
   topBar->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( TOPBAR_COLOR, topbarParts, 6 ) );
   topBar->cargo = instance->cargo;

   return topBar;
}

/* ---------------------------------------------------------------------------------------------
   TopBarMenu: helpers
   --------------------------------------------------------------------------------------------- */

static int topbarSelectable( const TopBarMenu *topBar, int from, int step )
{
   for( int position = from; position >= 1 && position <= topBar->itemCount; position += step )
   {
      const MenuItem *item = topBar->items[ position - 1 ];

      if( item->enabled && strcmp( item->caption, MENU_SEPARATOR ) != 0 )
         return position;
   }

   return 0;
}


// The colors of the menu; NULL with no menu
const char *TopBarGetColorSpec( const TopBarMenu *topBar )
{
   return topBar ? topBar->colorSpec : NULL;
}

// The selected item, from 1; 0 with none or no menu
int TopBarGetCurrent( const TopBarMenu *topBar )
{
   return topBar ? topBar->current : 0;
}

// The number of items of the menu; 0 with no menu
int TopBarGetItemCount( const TopBarMenu *topBar )
{
   return topBar ? topBar->itemCount : 0;
}

// The left screen column of the menu; 0 with no menu
int TopBarGetLeft( const TopBarMenu *topBar )
{
   return topBar ? topBar->left : 0;
}

// The right screen column of the menu; 0 with no menu
int TopBarGetRight( const TopBarMenu *topBar )
{
   return topBar ? topBar->right : 0;
}

// The screen row of the menu; 0 with no menu
int TopBarGetRow( const TopBarMenu *topBar )
{
   return topBar ? topBar->row : 0;
}

// Set the cargo of the menu
xBool TopBarSetCargo( TopBarMenu *topBar, void *cargo )
{
   if( !topBar )
      return F;

   topBar->cargo = cargo;

   return T;
}

xBool TopBarSetColorSpec( TopBarMenu *topBar, const char *colorSpec )
{
   if( !topBar )
      return F;

   if( colorSpec )
      classesText( &topBar->colorSpec, colorSpec, NULL );
   else
   {
      xfree( topBar->colorSpec );
      topBar->colorSpec = classesDefaultColor( TOPBAR_COLOR, topbarParts, 6 );
   }

   return T;
}

xBool TopBarSetCurrent( TopBarMenu *topBar, int current )
{
   if( !topBar || ( current != 0 && topbarSelectable( topBar, current, 1 ) != current ) )
      return F;

   topBar->current = current;

   return T;
}

xBool TopBarSetLeft( TopBarMenu *topBar, int left )
{
   if( !topBar )
      return F;

   topBar->left = left;

   return T;
}

xBool TopBarSetRight( TopBarMenu *topBar, int right )
{
   if( !topBar )
      return F;

   topBar->right = right;

   return T;
}

xBool TopBarSetRow( TopBarMenu *topBar, int row )
{
   if( !topBar )
      return F;

   topBar->row = row;

   return T;
}


static void topbarInsert( TopBarMenu *topBar, int index, MenuItem *item )
{
   if( topBar->itemCount >= topBar->capacity )
   {
      topBar->capacity += 8;
      topBar->items = xrealloc( topBar->items, ( size_t )topBar->capacity * sizeof( MenuItem * ) );
   }

   memmove( &topBar->items[ index + 1 ], &topBar->items[ index ], ( size_t )( topBar->itemCount - index ) * sizeof( MenuItem * ) );
   topBar->items[ index ] = item;
   ++topBar->itemCount;
}

// Append a menu item to the menu; from now on the menu owns it and TopBarFree() releases it; F
// when item is NULL
xBool TopBarAddItem( TopBarMenu *topBar, MenuItem *item )
{
   if( !topBar || !item )
      return F;

   topbarInsert( topBar, topBar->itemCount, item );

   return T;
}

MenuItem *TopBarRemoveItem( TopBarMenu *topBar, int position )
{
   MenuItem *item;

   if( !topBar || position < 1 || position > topBar->itemCount )
      return NULL;

   item = topBar->items[ position - 1 ];
   memmove( &topBar->items[ position - 1 ], &topBar->items[ position ], ( size_t )( topBar->itemCount - position ) * sizeof( MenuItem * ) );
   --topBar->itemCount;
   if( position < topBar->current )
      --topBar->current;
   else if( position == topBar->current )
   {
      topBar->current = topbarSelectable( topBar, position, 1 );
      if( topBar->current == 0 )
         topBar->current = topbarSelectable( topBar, position - 1, -1 );
   }

   return item;
}

MenuItem *TopBarReplaceItem( TopBarMenu *topBar, int position, MenuItem *item )
{
   MenuItem *old;

   if( !topBar || !item || position < 1 || position > topBar->itemCount )
      return NULL;

   old = topBar->items[ position - 1 ];
   topBar->items[ position - 1 ] = item;

   return old;
}

MenuItem *TopBarGetItem( const TopBarMenu *topBar, int position )
{
   if( !topBar || position < 1 || position > topBar->itemCount )
      return NULL;

   return topBar->items[ position - 1 ];
}

// Insert a menu item at position, from 1 to itemCount; the items from there move right and the
// menu owns the new one; F when item is NULL or position is not in the menu, then the item stays
// with the caller
xBool TopBarInsItem( TopBarMenu *topBar, int position, MenuItem *item )
{
   if( !topBar || !item || position < 1 || position > topBar->itemCount )
      return F;

   topbarInsert( topBar, position - 1, item );
   if( position <= topBar->current )
      ++topBar->current;

   return T;
}


static int topbarWidth( const TopBarMenu *topBar, int position )
{
   return classesCaptionLength( topBar->items[ position - 1 ]->caption ) + 2;
}

// The screen column of the item at position, from 1: the items follow each other from left; an
// item that would pass right is moved left to end at right
static int topbarColumn( const TopBarMenu *topBar, int position )
{
   int col = topBar->left;

   for( int i = 1; i <= position; ++i )
   {
      int width = topbarWidth( topBar, i );

      if( col > topBar->right - width + 1 )
         col = topBar->right - width + 1;

      if( i < position )
         col += width;
   }

   return col;
}

xBool TopBarDisplay( TopBarMenu *topBar )
{
   char  color[ CLRSTR_LEN ];
   char  accelColor[ CLRSTR_LEN ];
   int   width;
   char *blank;

   if( !topBar )
      return F;

   width = topBar->right - topBar->left + 1;
   width = IIF( width > 0, width, 0 );
   blank = xgrab( ( size_t )width + 1 );
   memset( blank, ' ', ( size_t )width );
   blank[ width ] = 0;
   DispBegin();
   classesWrite( topBar->row, topBar->left, blank, classesColor( topBar->colorSpec, 1, color, sizeof( color ) ) );
   xfree( blank );
   for( int position = 1; position <= topBar->itemCount; ++position )
   {
      const MenuItem *item = topBar->items[ position - 1 ];
      int             col = topbarColumn( topBar, position );

      if( position == topBar->current )
      {
         classesColor( topBar->colorSpec, 2, color, sizeof( color ) );
         classesColor( topBar->colorSpec, 4, accelColor, sizeof( accelColor ) );
      }
      else if( !item->enabled )
      {
         classesColor( topBar->colorSpec, 5, color, sizeof( color ) );
         snprintf( accelColor, sizeof( accelColor ), "%s", color );
      }
      else
      {
         classesColor( topBar->colorSpec, 1, color, sizeof( color ) );
         classesColor( topBar->colorSpec, 3, accelColor, sizeof( accelColor ) );
      }

      classesWrite( topBar->row, col, " ", color );
      classesDrawCaption( topBar->row, col + 1, item->caption, color, accelColor );
      classesWrite( topBar->row, col + topbarWidth( topBar, position ) - 1, " ", color );
      if( item->popUp )
      {
         item->popUp->top = topBar->row + 1;
         item->popUp->left = col;
         item->popUp->bottom = NIL;
         item->popUp->right = NIL;
      }
   }

   DispEnd();

   return T;
}

int TopBarHitTest( const TopBarMenu *topBar, int row, int col )
{
   if( !topBar || row != topBar->row )
      return HTNOWHERE;

   for( int position = 1; position <= topBar->itemCount; ++position )
   {
      int itemCol = topbarColumn( topBar, position );

      if( col >= itemCol && col < itemCol + topbarWidth( topBar, position ) )
         return position;
   }

   return HTNOWHERE;
}


int TopBarGetAccel( const TopBarMenu *topBar, int key )
{
   char letter = classesAltLetter( key );

   if( !topBar || !letter )
      return 0;

   for( int position = 1; position <= topBar->itemCount; ++position )
   {
      if( classesIsAccel( topBar->items[ position - 1 ]->caption, ( unsigned char )letter ) )
         return position;
   }

   return 0;
}

int TopBarGetFirst( const TopBarMenu *topBar )
{
   return topBar ? topbarSelectable( topBar, 1, 1 ) : 0;
}

// The last selectable item, from 1; 0 when there is none
int TopBarGetLast( const TopBarMenu *topBar )
{
   return topBar ? topbarSelectable( topBar, topBar->itemCount, -1 ) : 0;
}

// The next selectable item after the current one, from 1; 0 when there is none
int TopBarGetNext( const TopBarMenu *topBar )
{
   return topBar ? topbarSelectable( topBar, topBar->current + 1, 1 ) : 0;
}

// The previous selectable item before the current one, from 1; 0 when there is none
int TopBarGetPrev( const TopBarMenu *topBar )
{
   return topBar ? topbarSelectable( topBar, topBar->current - 1, -1 ) : 0;
}

// Make the item at position, from 1, the current one (0: none); the menu is not drawn; F for a
// position not in the menu, a disabled item or a separator
xBool TopBarSelect( TopBarMenu *topBar, int position )
{
   return TopBarSetCurrent( topBar, position );
}

enum
{
   TOPBAR_HANDLE = 1,
   TOPBAR_CARGO
};

typedef struct
{
   TopBarMenu *topBar;
   ITEM items;
} TopBarObject;


static void topBarRelease( void *cargo )
{
   TopBarObject *object = ( TopBarObject * )cargo;
   int position;

   for( position = TopBarGetItemCount( object->topBar ); position > 0; --position )
      menuItemGiveBack( TopBarRemoveItem( object->topBar, position ) );

   TopBarFree( object->topBar );
   object->topBar = NULL;
   ItemClear( &object->items );
}

static void topBarMark( void *cargo )
{
   TopBarObject *object = ( TopBarObject * )cargo;

   gcMarkItem( &object->items );
}

static const GC_FUNCS topBarGC = { topBarRelease, topBarMark };

static TopBarObject *topBarSelf( CALL_CTX *ctx )
{
   TopBarObject *object = ( TopBarObject * )ItemGetPtrGC( ArrayGetItemPtr( ctx->self, TOPBAR_HANDLE ), &topBarGC );

   if( object == NULL || object->topBar == NULL )
   {
      errorRaiseNamed( ctx->result, 3000, "TOPBARMENU" );
      return NULL;
   }

   return object;
}


FUNC_STATIC( TOPBAR_COLORSPEC )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "TOPBARMENU:COLORSPEC" );
      GTCHECK( ctx, "TOPBARMENU:COLORSPEC" );
      TopBarSetColorSpec( object->topBar, parc( ctx, 1 ) );
   }

   retc( ctx, TopBarGetColorSpec( object->topBar ) );
}

FUNC_STATIC( TOPBAR_CURRENT )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:CURRENT" );
      TopBarSetCurrent( object->topBar, parni( ctx, 1 ) );
   }

   retni( ctx, TopBarGetCurrent( object->topBar ) );
}

FUNC_STATIC( TOPBAR_ITEMCOUNT )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, TopBarGetItemCount( object->topBar ) );
}

FUNC_STATIC( TOPBAR_LEFT )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:LEFT" );
      TopBarSetLeft( object->topBar, parni( ctx, 1 ) );
   }

   retni( ctx, TopBarGetLeft( object->topBar ) );
}

FUNC_STATIC( TOPBAR_RIGHT )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:RIGHT" );
      TopBarSetRight( object->topBar, parni( ctx, 1 ) );
   }

   retni( ctx, TopBarGetRight( object->topBar ) );
}

FUNC_STATIC( TOPBAR_ROW )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:ROW" );
      TopBarSetRow( object->topBar, parni( ctx, 1 ) );
   }

   retni( ctx, TopBarGetRow( object->topBar ) );
}


FUNC_STATIC( TOPBAR_ADDITEM )
{
   TopBarObject *object = topBarSelf( ctx );
   MenuItemObject *item;

   if( object == NULL )
      return;

   item = menuItemObject( paritem( ctx, 1 ) );
   ARGCHECK( ctx, item != NULL && !item->owned, "TOPBARMENU:ADDITEM" );
   if( TopBarAddItem( object->topBar, item->item ) )
   {
      item->owned = 1;
      ArrayAdd( &object->items, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TOPBAR_DELITEM )
{
   TopBarObject *object = topBarSelf( ctx );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:DELITEM" );
   position = parni( ctx, 1 );
   if( position >= 1 && position <= TopBarGetItemCount( object->topBar ) )
   {
      menuItemGiveBack( TopBarRemoveItem( object->topBar, position ) );
      ArrayDel( &object->items, ( size_t )position );
      ArraySize( &object->items, ( size_t )TopBarGetItemCount( object->topBar ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TOPBAR_DISPLAY )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "TOPBARMENU:DISPLAY" );
   TopBarDisplay( object->topBar );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TOPBAR_GETACCEL )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:GETACCEL" );
   retni( ctx, TopBarGetAccel( object->topBar, parni( ctx, 1 ) ) );
}

FUNC_STATIC( TOPBAR_GETFIRST )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, TopBarGetFirst( object->topBar ) );
}

FUNC_STATIC( TOPBAR_GETITEM )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:GETITEM" );
   ret( ctx );
   if( parni( ctx, 1 ) >= 1 )
      ArrayGet( &object->items, ( size_t )parni( ctx, 1 ), ctx->result );
}

FUNC_STATIC( TOPBAR_GETLAST )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, TopBarGetLast( object->topBar ) );
}

FUNC_STATIC( TOPBAR_GETNEXT )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, TopBarGetNext( object->topBar ) );
}

FUNC_STATIC( TOPBAR_GETPREV )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, TopBarGetPrev( object->topBar ) );
}

FUNC_STATIC( TOPBAR_HITTEST )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "TOPBARMENU:HITTEST" );
   retni( ctx, TopBarHitTest( object->topBar, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( TOPBAR_INSITEM )
{
   TopBarObject *object = topBarSelf( ctx );
   MenuItemObject *item;
   int position;

   if( object == NULL )
      return;

   item = menuItemObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && item != NULL && !item->owned, "TOPBARMENU:INSITEM" );
   position = parni( ctx, 1 );
   if( TopBarInsItem( object->topBar, position, item->item ) )
   {
      item->owned = 1;
      ArraySize( &object->items, ( size_t )TopBarGetItemCount( object->topBar ) );
      ArrayIns( &object->items, ( size_t )position );
      ArraySet( &object->items, ( size_t )position, paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TOPBAR_SELECT )
{
   TopBarObject *object = topBarSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TOPBARMENU:SELECT" );
   TopBarSelect( object->topBar, parni( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( TOPBAR_SETITEM )
{
   TopBarObject *object = topBarSelf( ctx );
   MenuItemObject *item;
   int position;

   if( object == NULL )
      return;

   item = menuItemObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && item != NULL, "TOPBARMENU:SETITEM" );
   position = parni( ctx, 1 );
   if( TopBarGetItem( object->topBar, position ) != NULL && TopBarGetItem( object->topBar, position ) != item->item )
   {
      ARGCHECK( ctx, !item->owned, "TOPBARMENU:SETITEM" );
      menuItemGiveBack( TopBarReplaceItem( object->topBar, position, item->item ) );
      item->owned = 1;
      ArraySet( &object->items, ( size_t )position, paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}


enum
{
   TOPBAR_METHOD,
   TOPBAR_READONLY,
   TOPBAR_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} topBarMessages[] = {
   { "COLORSPEC", FUNCNAME( TOPBAR_COLORSPEC ), TOPBAR_ASSIGNABLE },
   { "CURRENT", FUNCNAME( TOPBAR_CURRENT ), TOPBAR_ASSIGNABLE },
   { "ITEMCOUNT", FUNCNAME( TOPBAR_ITEMCOUNT ), TOPBAR_READONLY },
   { "LEFT", FUNCNAME( TOPBAR_LEFT ), TOPBAR_ASSIGNABLE },
   { "RIGHT", FUNCNAME( TOPBAR_RIGHT ), TOPBAR_ASSIGNABLE },
   { "ROW", FUNCNAME( TOPBAR_ROW ), TOPBAR_ASSIGNABLE },
   { "ADDITEM", FUNCNAME( TOPBAR_ADDITEM ), TOPBAR_METHOD },
   { "DELITEM", FUNCNAME( TOPBAR_DELITEM ), TOPBAR_METHOD },
   { "DISPLAY", FUNCNAME( TOPBAR_DISPLAY ), TOPBAR_METHOD },
   { "GETACCEL", FUNCNAME( TOPBAR_GETACCEL ), TOPBAR_METHOD },
   { "GETFIRST", FUNCNAME( TOPBAR_GETFIRST ), TOPBAR_METHOD },
   { "GETITEM", FUNCNAME( TOPBAR_GETITEM ), TOPBAR_METHOD },
   { "GETLAST", FUNCNAME( TOPBAR_GETLAST ), TOPBAR_METHOD },
   { "GETNEXT", FUNCNAME( TOPBAR_GETNEXT ), TOPBAR_METHOD },
   { "GETPREV", FUNCNAME( TOPBAR_GETPREV ), TOPBAR_METHOD },
   { "HITTEST", FUNCNAME( TOPBAR_HITTEST ), TOPBAR_METHOD },
   { "INSITEM", FUNCNAME( TOPBAR_INSITEM ), TOPBAR_METHOD },
   { "SELECT", FUNCNAME( TOPBAR_SELECT ), TOPBAR_METHOD },
   { "SETITEM", FUNCNAME( TOPBAR_SETITEM ), TOPBAR_METHOD }
};

static CLASS_HANDLE topBarClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( topBarMessages ) / sizeof( topBarMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( TOPBAR_CARGO, "TOPBARMENU" );
      clsAddData( handle, "CARGO", TOPBAR_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( topBarMessages[i].kind == TOPBAR_METHOD )
            clsAdd( handle, topBarMessages[i].name, topBarMessages[i].function );
         else
            clsAddAccess( handle, topBarMessages[i].name, topBarMessages[i].function );

         if( topBarMessages[i].kind == TOPBAR_ASSIGNABLE )
            clsAddAssign( handle, topBarMessages[i].name, topBarMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( TOPBAR )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = topBarClass();
   TopBarObject *object;
   TopBarMenu *topBar;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) || !ARG_ISNUM( ctx, 3 ) )
      return;

   GTCHECK( ctx, "TOPBAR" );

   topBar = TopBarNew( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), NULL );
   if( topBar == NULL )
      return;

   object = ( TopBarObject * )gcAllocate( sizeof( TopBarObject ), &topBarGC );
   object->topBar = topBar;
   TopBarSetCargo( topBar, object );
   ItemPutPtrGC( &pointer, object );
   ArrayNew( &object->items, 0 );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "TOPBAR" );
      return;
   }

   ArraySet( ctx->result, TOPBAR_HANDLE, &pointer );
}
