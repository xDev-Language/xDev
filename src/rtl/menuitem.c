/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: menuitem.c
 *
 */

#include "controls.h"

#define MENUITEM_STYLE_DEFAULT "√►"


static MenuItem *menuitemNew( const char *caption, MenuItemBlock block, PopUpMenu *popUp, int shortcut, const char *message, int id, const MenuItemInstance *instance )
{
   static const MenuItemInstance standard;
   MenuItem                     *item;
   xBool                         separator;

   if( !caption )
      return NULL;

   separator = strcmp( caption, MENU_SEPARATOR ) == 0;
   if( ( !separator && !block && !popUp ) || ( separator && popUp ) )
      return NULL;

   if( !instance )
      instance = &standard;

   item = xgrabz( sizeof( MenuItem ) );
   item->caption = xstrdup( caption );
   item->message = xstrdup( IIF( message, message, "" ) );
   item->style = xstrdup( IIF( instance->style && classesLength( instance->style ) == 2, instance->style, MENUITEM_STYLE_DEFAULT ) );
   item->shortcut = IIF( shortcut == NIL, 0, shortcut );
   item->id = IIF( id == NIL, 0, id );
   item->checked = IIF( instance->checked, T, F );
   item->enabled = !separator;
   item->cargo = instance->cargo;
   if( !separator )
   {
      item->block = block;
      item->popUp = popUp;
   }

   return item;
}

void MenuItemFree( MenuItem *item )
{
   if( !item )
      return;

   PopUpFree( item->popUp );
   xfree( item->caption );
   xfree( item->message );
   xfree( item->style );
   xfree( item );
}

// Create a new MenuItem that calls block when it is selected; the caption MENU_SEPARATOR makes
// a separator, which needs no block; shortcut and id NIL give 0, message NULL gives "", instance
// NULL the defaults
MenuItem *MenuItemNewB( const char *caption, MenuItemBlock block, int shortcut, const char *message, int id, const MenuItemInstance *instance )
{
   return menuitemNew( caption, block, NULL, shortcut, message, id, instance );
}

// Create a new MenuItem that opens the submenu popUp; the item owns the submenu and
// MenuItemFree() releases it; the caption MENU_SEPARATOR makes a separator, which takes no
// submenu (popUp NULL); instance NULL gives the defaults; NULL leaves popUp with the caller
MenuItem *MenuItemNewO( const char *caption, PopUpMenu *popUp, int shortcut, const char *message, int id, const MenuItemInstance *instance )
{
   return menuitemNew( caption, NULL, popUp, shortcut, message, id, instance );
}

/* ---------------------------------------------------------------------------------------------
   MenuItem: instance variables
   --------------------------------------------------------------------------------------------- */

static xBool menuitemIsSeparator( const MenuItem *item )
{
   return strcmp( item->caption, MENU_SEPARATOR ) == 0;
}

// The block called when the item is selected; NULL with a submenu, a separator or no item
MenuItemBlock MenuItemGetBlock( const MenuItem *item )
{
   return item ? item->block : NULL;
}

// The caption of the item; '&' marks the accelerator key; NULL with no item
const char *MenuItemGetCaption( const MenuItem *item )
{
   return item ? item->caption : NULL;
}

// The cargo of the item; NULL with no item
void *MenuItemGetCargo( const MenuItem *item )
{
   return item ? item->cargo : NULL;
}

// T when the item shows the check mark
xBool MenuItemGetChecked( const MenuItem *item )
{
   return item ? item->checked : F;
}

// T when the item can be selected
xBool MenuItemGetEnabled( const MenuItem *item )
{
   return item ? item->enabled : F;
}

// The number that identifies the item; 0 with no item
int MenuItemGetId( const MenuItem *item )
{
   return item ? item->id : 0;
}

// The message shown when the item is current; NULL with no item
const char *MenuItemGetMessage( const MenuItem *item )
{
   return item ? item->message : NULL;
}

// The submenu opened when the item is selected; NULL with a block, a separator or no item
PopUpMenu *MenuItemGetPopUp( const MenuItem *item )
{
   return item ? item->popUp : NULL;
}

// The key that selects the item from anywhere in the menu; 0 with none or no item
int MenuItemGetShortcut( const MenuItem *item )
{
   return item ? item->shortcut : 0;
}

// The style of the item: the check mark and the mark of a submenu; NULL with no item
const char *MenuItemGetStyle( const MenuItem *item )
{
   return item ? item->style : NULL;
}

// T when the item opens a submenu
xBool MenuItemIsPopUp( const MenuItem *item )
{
   return item ? item->popUp != NULL : F;
}

// Take the submenu out of the item without releasing it; the caller owns it from now on; NULL
// with a block, a separator or no item
PopUpMenu *MenuItemRemovePopUp( MenuItem *item )
{
   PopUpMenu *popUp;

   if( !item )
      return NULL;

   popUp = item->popUp;
   item->popUp = NULL;

   return popUp;
}

// Make the item call block when it is selected; a submenu of the item is released; F for a
// NULL block or a separator
xBool MenuItemSetBlock( MenuItem *item, MenuItemBlock block )
{
   if( !item || !block || menuitemIsSeparator( item ) )
      return F;

   PopUpFree( item->popUp );
   item->popUp = NULL;
   item->block = block;

   return T;
}

xBool MenuItemSetCaption( MenuItem *item, const char *caption )
{
   if( !item )
      return F;

   classesText( &item->caption, caption, "" );
   if( menuitemIsSeparator( item ) )
   {
      PopUpFree( item->popUp );
      item->popUp = NULL;
      item->block = NULL;
      item->enabled = F;
   }

   return T;
}

xBool MenuItemSetCargo( MenuItem *item, void *cargo )
{
   if( !item )
      return F;

   item->cargo = cargo;

   return T;
}

xBool MenuItemSetChecked( MenuItem *item, xBool checked )
{
   if( !item )
      return F;

   item->checked = checked;

   return T;
}

xBool MenuItemSetEnabled( MenuItem *item, xBool enabled )
{
   if( !item )
      return F;

   item->enabled = enabled;

   return T;
}

xBool MenuItemSetId( MenuItem *item, int id )
{
   if( !item )
      return F;

   item->id = id;

   return T;
}

xBool MenuItemSetMessage( MenuItem *item, const char *message )
{
   if( !item )
      return F;

   classesText( &item->message, message, "" );

   return T;
}

xBool MenuItemSetPopUp( MenuItem *item, PopUpMenu *popUp )
{
   if( !item || !popUp || menuitemIsSeparator( item ) )
      return F;

   if( popUp != item->popUp )
   {
      PopUpFree( item->popUp );
      item->popUp = popUp;
   }
   item->block = NULL;

   return T;
}

xBool MenuItemSetShortcut( MenuItem *item, int shortcut )
{
   if( !item )
      return F;

   item->shortcut = shortcut;

   return T;
}

xBool MenuItemSetStyle( MenuItem *item, const char *style )
{
   if( !item || ( style && classesLength( style ) != 2 ) )
      return F;

   classesText( &item->style, style, MENUITEM_STYLE_DEFAULT );

   return T;
}

enum
{
   MENUITEM_HANDLE = 1,
   MENUITEM_CARGO
};


static void menuItemDrop( MenuItem *item )
{
   popUpGiveBack( MenuItemRemovePopUp( item ) );
   MenuItemFree( item );
}

void menuItemGiveBack( MenuItem *item )
{
   MenuItemObject *object;

   if( item == NULL )
      return;

   object = ( MenuItemObject * )MenuItemGetCargo( item );
   if( object != NULL )
      object->owned = 0;
   else
      menuItemDrop( item );
}

static void menuItemRelease( void *cargo )
{
   MenuItemObject *object = ( MenuItemObject * )cargo;

   if( object->owned )
      MenuItemSetCargo( object->item, NULL );
   else if( object->item != NULL )
      menuItemDrop( object->item );

   object->item = NULL;
   ItemClear( &object->data );
}

static void menuItemMark( void *cargo )
{
   MenuItemObject *object = ( MenuItemObject * )cargo;

   gcMarkItem( &object->data );
}

static const GC_FUNCS menuItemGC = { menuItemRelease, menuItemMark };

MenuItemObject *menuItemObject( const ITEM *object )
{
   MenuItemObject *handle = NULL;

   if( object != NULL && IS_ARRAY( object ) )
      handle = ( MenuItemObject * )ItemGetPtrGC( ArrayGetItemPtr( object, MENUITEM_HANDLE ), &menuItemGC );

   if( handle == NULL || handle->item == NULL )
      return NULL;

   return handle;
}

static MenuItemObject *menuItemSelf( CALL_CTX *ctx )
{
   MenuItemObject *object = menuItemObject( ctx->self );

   if( object == NULL )
      errorRaiseNamed( ctx->result, 3000, "MENUITEM" );

   return object;
}

static void menuItemBlock( MenuItem *item )
{
   MenuItemObject *object = ( MenuItemObject * )MenuItemGetCargo( item );

   if( object != NULL )
      controlEval( &object->data );
}

static void menuItemGiveBackPopUp( MenuItemObject *object )
{
   popUpGiveBack( MenuItemRemovePopUp( object->item ) );
}

static int menuItemSetData( MenuItemObject *object, const ITEM *data )
{
   int separator = strcmp( MenuItemGetCaption( object->item ), MENU_SEPARATOR ) == 0;
   PopUpObject *popUp = popUpObject( data );

   if( separator )
      return data == NULL || IS_NIL( data );

   if( data != NULL && IS_BLOCK( data ) )
   {
      menuItemGiveBackPopUp( object );
      MenuItemSetBlock( object->item, menuItemBlock );
   }
   else if( popUp != NULL && popUp->popUp == MenuItemGetPopUp( object->item ) )
      return 1;
   else if( popUp != NULL && !popUp->owned )
   {
      menuItemGiveBackPopUp( object );
      MenuItemSetPopUp( object->item, popUp->popUp );
      popUp->owned = 1;
   }
   else
      return 0;

   ItemCopy( &object->data, data );

   return 1;
}


FUNC_STATIC( MENUITEM_CAPTION )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MENUITEM:CAPTION" );
      if( strcmp( parc( ctx, 1 ), MENU_SEPARATOR ) == 0 )
      {
         menuItemGiveBackPopUp( object );
         ItemClear( &object->data );
      }

      MenuItemSetCaption( object->item, parc( ctx, 1 ) );
   }

   retc( ctx, MenuItemGetCaption( object->item ) );
}

FUNC_STATIC( MENUITEM_CHECKED )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "MENUITEM:CHECKED" );
      MenuItemSetChecked( object->item, parl( ctx, 1 ) );
   }

   retl( ctx, MenuItemGetChecked( object->item ) );
}

FUNC_STATIC( MENUITEM_DATA )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, menuItemSetData( object, paritem( ctx, 1 ) ), "MENUITEM:DATA" );
   }

   ItemCopy( ctx->result, &object->data );
}

FUNC_STATIC( MENUITEM_ENABLED )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "MENUITEM:ENABLED" );
      if( strcmp( MenuItemGetCaption( object->item ), MENU_SEPARATOR ) != 0 )
         MenuItemSetEnabled( object->item, parl( ctx, 1 ) );
   }

   retl( ctx, MenuItemGetEnabled( object->item ) );
}

FUNC_STATIC( MENUITEM_ID )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MENUITEM:ID" );
      MenuItemSetId( object->item, parni( ctx, 1 ) );
   }

   retni( ctx, MenuItemGetId( object->item ) );
}

FUNC_STATIC( MENUITEM_MESSAGE )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "MENUITEM:MESSAGE" );
      MenuItemSetMessage( object->item, parc( ctx, 1 ) );
   }

   retc( ctx, MenuItemGetMessage( object->item ) );
}

FUNC_STATIC( MENUITEM_SHORTCUT )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "MENUITEM:SHORTCUT" );
      MenuItemSetShortcut( object->item, parni( ctx, 1 ) );
   }

   retni( ctx, MenuItemGetShortcut( object->item ) );
}

FUNC_STATIC( MENUITEM_STYLE )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && MenuItemSetStyle( object->item, parc( ctx, 1 ) ), "MENUITEM:STYLE" );
   }

   retc( ctx, MenuItemGetStyle( object->item ) );
}


FUNC_STATIC( MENUITEM_ISPOPUP )
{
   MenuItemObject *object = menuItemSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, MenuItemIsPopUp( object->item ) );
}


enum
{
   MENUITEM_METHOD,
   MENUITEM_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} menuItemMessages[] = {
   { "CAPTION", FUNCNAME( MENUITEM_CAPTION ), MENUITEM_ASSIGNABLE },
   { "CHECKED", FUNCNAME( MENUITEM_CHECKED ), MENUITEM_ASSIGNABLE },
   { "DATA", FUNCNAME( MENUITEM_DATA ), MENUITEM_ASSIGNABLE },
   { "ENABLED", FUNCNAME( MENUITEM_ENABLED ), MENUITEM_ASSIGNABLE },
   { "ID", FUNCNAME( MENUITEM_ID ), MENUITEM_ASSIGNABLE },
   { "MESSAGE", FUNCNAME( MENUITEM_MESSAGE ), MENUITEM_ASSIGNABLE },
   { "SHORTCUT", FUNCNAME( MENUITEM_SHORTCUT ), MENUITEM_ASSIGNABLE },
   { "STYLE", FUNCNAME( MENUITEM_STYLE ), MENUITEM_ASSIGNABLE },
   { "ISPOPUP", FUNCNAME( MENUITEM_ISPOPUP ), MENUITEM_METHOD }
};

static CLASS_HANDLE menuItemClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( menuItemMessages ) / sizeof( menuItemMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( MENUITEM_CARGO, "MENUITEM" );
      clsAddData( handle, "CARGO", MENUITEM_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( menuItemMessages[i].kind == MENUITEM_METHOD )
            clsAdd( handle, menuItemMessages[i].name, menuItemMessages[i].function );
         else
         {
            clsAddAccess( handle, menuItemMessages[i].name, menuItemMessages[i].function );
            clsAddAssign( handle, menuItemMessages[i].name, menuItemMessages[i].function );
         }
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( MENUITEM )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = menuItemClass();
   MenuItemObject *object;
   PopUpObject *popUp = popUpObject( paritem( ctx, 2 ) );
   MenuItem *item;
   int shortcut = NIL;
   int id = NIL;

   ret( ctx );
   if( handle == 0 || !ARG_ISCHAR( ctx, 1 ) )
      return;

   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISNUM( ctx, 3 ), "MENUITEM" );
   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISCHAR( ctx, 4 ), "MENUITEM" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "MENUITEM" );
   ARGCHECK( ctx, popUp == NULL || !popUp->owned, "MENUITEM" );
   if( ARG_ISNUM( ctx, 3 ) )
      shortcut = parni( ctx, 3 );

   if( ARG_ISNUM( ctx, 5 ) )
      id = parni( ctx, 5 );

   if( popUp != NULL )
      item = MenuItemNewO( parc( ctx, 1 ), popUp->popUp, shortcut, parc( ctx, 4 ), id, NULL );
   else
      item = MenuItemNewB( parc( ctx, 1 ), IIF( ARG_ISBLOCK( ctx, 2 ), menuItemBlock, NULL ), shortcut, parc( ctx, 4 ), id, NULL );

   if( item == NULL )
      return;

   object = ( MenuItemObject * )gcAllocate( sizeof( MenuItemObject ), &menuItemGC );
   object->item = item;
   MenuItemSetCargo( item, object );
   ItemPutPtrGC( &pointer, object );
   if( MenuItemIsPopUp( item ) )
      popUp->owned = 1;

   if( MenuItemIsPopUp( item ) || MenuItemGetBlock( item ) != NULL )
      ItemCopy( &object->data, paritem( ctx, 2 ) );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "MENUITEM" );
      return;
   }

   ArraySet( ctx->result, MENUITEM_HANDLE, &pointer );
}
