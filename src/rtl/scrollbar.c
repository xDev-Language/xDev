/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: scrollbar.c
 *
 */

#include "controls.h"

#define SCROLLBAR_STYLE_VERTICAL   "↑░▓↓"
#define SCROLLBAR_STYLE_HORIZONTAL "←░▓→"

static const int scrollbarParts[ 2 ] = { 5, 2 };

/* ---------------------------------------------------------------------------------------------
   ScrollBar: creating and freeing
   --------------------------------------------------------------------------------------------- */

// Release a ScrollBar object and its texts
void ScrollBarFree( ScrollBar *scrollBar )
{
   if( !scrollBar )
      return;

   xfree( scrollBar->colorSpec );
   xfree( scrollBar->style );
   xfree( scrollBar );
}

// Create a new ScrollBar object from start to end (rows of a vertical scroll bar, columns of a
// horizontal one) at offset (its column or row); sBlock may be NULL, orient NIL is
// SCROLL_VERTICAL; instance NULL, or its NULL texts and zero numbers, keep the defaults (current
// below 1 gives 1, total below 1 gives 100, a style not of 4 characters gives the default of the
// orientation); NULL when start, end or offset is NIL or orient is not valid
ScrollBar *ScrollBarNew( int start, int end, int offset, ScrollBarBlock sBlock, int orient, const ScrollBarInstance *instance )
{
   static const ScrollBarInstance standard;
   ScrollBar                     *scrollBar;
   const char                    *style;

   orient = IIF( orient == NIL, SCROLL_VERTICAL, orient );
   if( start == NIL || end == NIL || offset == NIL || ( orient != SCROLL_VERTICAL && orient != SCROLL_HORIZONTAL ) )
      return NULL;

   if( !instance )
      instance = &standard;

   style = IIF( orient == SCROLL_VERTICAL, SCROLLBAR_STYLE_VERTICAL, SCROLLBAR_STYLE_HORIZONTAL );
   if( instance->style && classesLength( instance->style ) == 4 )
      style = instance->style;

   scrollBar = xgrabz( sizeof( ScrollBar ) );
   scrollBar->start = start;
   scrollBar->end = end;
   scrollBar->offset = offset;
   scrollBar->orient = orient;
   scrollBar->sBlock = sBlock;
   scrollBar->barLength = end - start - 1;
   scrollBar->current = IIF( instance->current < 1, 1, instance->current );
   scrollBar->total = IIF( instance->total < 1, 100, instance->total );
   scrollBar->thumbPos = 1;
   scrollBar->style = xstrdup( style );
   scrollBar->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( NULL, scrollbarParts, 2 ) );
   scrollBar->cargo = instance->cargo;

   return scrollBar;
}

/* ---------------------------------------------------------------------------------------------
   ScrollBar: instance variables
   --------------------------------------------------------------------------------------------- */

int ScrollBarGetBarLength( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->barLength : 0;
}

// The cargo of the scroll bar, a slot of the program
void *ScrollBarGetCargo( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->cargo : NULL;
}

// The colors of the scroll bar: client area, arrows and thumb
const char *ScrollBarGetColorSpec( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->colorSpec : NULL;
}

// The current item, from 1, that the scroll bar shows
int ScrollBarGetCurrent( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->current : 0;
}

// The row (vertical) or column (horizontal) of the next arrow; 0 with no scroll bar
int ScrollBarGetEnd( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->end : 0;
}

// The column (vertical) or row (horizontal) of the scroll bar; 0 with no scroll bar
int ScrollBarGetOffset( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->offset : 0;
}

// SCROLL_VERTICAL or SCROLL_HORIZONTAL; 0 with no scroll bar
int ScrollBarGetOrient( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->orient : 0;
}

// The row (vertical) or column (horizontal) of the previous arrow; 0 with no scroll bar
int ScrollBarGetStart( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->start : 0;
}

// The four characters of the scroll bar: previous arrow, client area, thumb, next arrow
const char *ScrollBarGetStyle( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->style : NULL;
}

// The place of the thumb in the client area, from 1 to barLength
int ScrollBarGetThumbPos( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->thumbPos : 0;
}

// The number of items that the scroll bar shows
int ScrollBarGetTotal( const ScrollBar *scrollBar )
{
   return scrollBar ? scrollBar->total : 0;
}

// Set the cargo of the scroll bar
xBool ScrollBarSetCargo( ScrollBar *scrollBar, void *cargo )
{
   if( !scrollBar )
      return F;

   scrollBar->cargo = cargo;

   return T;
}

xBool ScrollBarSetColorSpec( ScrollBar *scrollBar, const char *colorSpec )
{
   if( !scrollBar )
      return F;

   if( colorSpec )
      classesText( &scrollBar->colorSpec, colorSpec, NULL );
   else
   {
      xfree( scrollBar->colorSpec );
      scrollBar->colorSpec = classesDefaultColor( NULL, scrollbarParts, 2 );
   }

   return T;
}

xBool ScrollBarSetCurrent( ScrollBar *scrollBar, int current )
{
   if( !scrollBar )
      return F;

   scrollBar->current = current;

   return T;
}

xBool ScrollBarSetEnd( ScrollBar *scrollBar, int end )
{
   if( !scrollBar )
      return F;

   scrollBar->end = end;
   scrollBar->barLength = scrollBar->end - scrollBar->start - 1;

   return T;
}

xBool ScrollBarSetOffset( ScrollBar *scrollBar, int offset )
{
   if( !scrollBar )
      return F;

   scrollBar->offset = offset;

   return T;
}

xBool ScrollBarSetOrient( ScrollBar *scrollBar, int orient )
{
   if( !scrollBar || ( orient != SCROLL_VERTICAL && orient != SCROLL_HORIZONTAL ) )
      return F;

   scrollBar->orient = orient;

   return T;
}

xBool ScrollBarSetSBlock( ScrollBar *scrollBar, ScrollBarBlock sBlock )
{
   if( !scrollBar )
      return F;

   scrollBar->sBlock = sBlock;

   return T;
}

xBool ScrollBarSetStart( ScrollBar *scrollBar, int start )
{
   if( !scrollBar )
      return F;

   scrollBar->start = start;
   scrollBar->barLength = scrollBar->end - scrollBar->start - 1;

   return T;
}

xBool ScrollBarSetStyle( ScrollBar *scrollBar, const char *style )
{
   if( !scrollBar || ( style && classesLength( style ) != 4 ) )
      return F;

   classesText( &scrollBar->style, style, IIF( scrollBar->orient == SCROLL_VERTICAL, SCROLLBAR_STYLE_VERTICAL, SCROLLBAR_STYLE_HORIZONTAL ) );

   return T;
}

xBool ScrollBarSetTotal( ScrollBar *scrollBar, int total )
{
   if( !scrollBar )
      return F;

   scrollBar->total = total;

   return T;
}


static xBool scrollbarThumb( ScrollBar *scrollBar )
{
   double position;

   scrollBar->barLength = scrollBar->end - scrollBar->start - 1;
   if( scrollBar->barLength < 2 || scrollBar->total < 2 )
      return F;

   position = round( scrollBar->current * ( ( scrollBar->barLength - 1 ) / ( double )scrollBar->total ) + 1 );
   position = IIF( position < 1, 1, position );
   scrollBar->thumbPos = ( int )IIF( position > scrollBar->barLength, scrollBar->barLength, position );

   return T;
}

static void scrollbarChar( const ScrollBar *scrollBar, int position, int index, const char *color )
{
   char text[ 5 ];

   classesCharAt( scrollBar->style, index, text );
   if( scrollBar->orient == SCROLL_VERTICAL )
      classesWrite( position, scrollBar->offset, text, color );
   else
      classesWrite( scrollBar->offset, position, text, color );
}

// Draw the scroll bar: the client area in color 1, the arrows and the thumb in color 2; nothing
// when the client area has less than 2 positions or total is less than 2
xBool ScrollBarDisplay( ScrollBar *scrollBar )
{
   char area[ CLRSTR_LEN ];
   char arrows[ CLRSTR_LEN ];

   if( !scrollBar )
      return F;

   if( !scrollbarThumb( scrollBar ) )
      return T;

   classesColor( scrollBar->colorSpec, 1, area, sizeof( area ) );
   classesColor( scrollBar->colorSpec, 2, arrows, sizeof( arrows ) );
   DispBegin();
   for( int position = scrollBar->start + 1; position < scrollBar->end; ++position )
      scrollbarChar( scrollBar, position, 1, area );

   scrollbarChar( scrollBar, scrollBar->start, 0, arrows );
   scrollbarChar( scrollBar, scrollBar->start + scrollBar->thumbPos, 2, arrows );
   scrollbarChar( scrollBar, scrollBar->end, 3, arrows );
   DispEnd();

   return T;
}

int ScrollBarHitTest( const ScrollBar *scrollBar, int row, int col )
{
   int along;
   int across;
   int thumb;

   if( !scrollBar )
      return HTNOWHERE;

   along = IIF( scrollBar->orient == SCROLL_VERTICAL, row, col );
   across = IIF( scrollBar->orient == SCROLL_VERTICAL, col, row );
   thumb = scrollBar->start + scrollBar->thumbPos;
   if( across != scrollBar->offset || along < scrollBar->start || along > scrollBar->end )
      return HTNOWHERE;

   if( along == scrollBar->start )
      return HTSCROLLUNITDEC;

   if( along == scrollBar->end )
      return HTSCROLLUNITINC;

   if( along < thumb )
      return HTSCROLLBLOCKDEC;

   if( along > thumb )
      return HTSCROLLBLOCKINC;

   return HTSCROLLTHUMBDRAG;
}

// Move the thumb to current: sBlock is called first, then thumbPos is computed again and, when
// it changed, the old place gets the client area character and the thumb is drawn at the new one
xBool ScrollBarUpdate( ScrollBar *scrollBar )
{
   char area[ CLRSTR_LEN ];
   char arrows[ CLRSTR_LEN ];
   int  old;

   if( !scrollBar )
      return F;

   old = scrollBar->thumbPos;
   if( scrollBar->sBlock )
      scrollBar->sBlock( scrollBar );

   if( !scrollbarThumb( scrollBar ) || old == scrollBar->thumbPos )
      return T;

   classesColor( scrollBar->colorSpec, 1, area, sizeof( area ) );
   classesColor( scrollBar->colorSpec, 2, arrows, sizeof( arrows ) );
   DispBegin();
   scrollbarChar( scrollBar, scrollBar->start + old, 1, area );
   scrollbarChar( scrollBar, scrollBar->start + scrollBar->thumbPos, 2, arrows );
   DispEnd();

   return T;
}

enum
{
   SCROLLBAR_HANDLE = 1,
   SCROLLBAR_BITMAPS,
   SCROLLBAR_CARGO
};


void scrollBarGiveBack( ScrollBar *scrollBar )
{
   ScrollBarObject *object;

   if( scrollBar == NULL )
      return;

   object = ( ScrollBarObject * )ScrollBarGetCargo( scrollBar );
   if( object != NULL )
      object->owned = 0;
   else
      ScrollBarFree( scrollBar );
}

static void scrollBarRelease( void *cargo )
{
   ScrollBarObject *object = ( ScrollBarObject * )cargo;

   if( object->owned )
      ScrollBarSetCargo( object->scrollBar, NULL );
   else
      ScrollBarFree( object->scrollBar );

   object->scrollBar = NULL;
   ItemClear( &object->sBlock );
}

static void scrollBarMark( void *cargo )
{
   gcMarkItem( &( ( ScrollBarObject * )cargo )->sBlock );
}

static const GC_FUNCS scrollBarGC = { scrollBarRelease, scrollBarMark };

ScrollBarObject *scrollBarObject( const ITEM *object )
{
   ScrollBarObject *handle = NULL;

   if( object != NULL && IS_ARRAY( object ) )
      handle = ( ScrollBarObject * )ItemGetPtrGC( ArrayGetItemPtr( object, SCROLLBAR_HANDLE ), &scrollBarGC );

   if( handle == NULL || handle->scrollBar == NULL )
      return NULL;

   return handle;
}

static ScrollBarObject *scrollBarSelf( CALL_CTX *ctx )
{
   ScrollBarObject *object = scrollBarObject( ctx->self );

   if( object == NULL )
      errorRaiseNamed( ctx->result, 3000, "SCROLLBAR" );

   return object;
}

static void scrollBarStateBlock( ScrollBar *scrollBar )
{
   ScrollBarObject *object = ( ScrollBarObject * )ScrollBarGetCargo( scrollBar );

   if( object != NULL )
      controlEval( &object->sBlock );
}


FUNC_STATIC( SCROLLBAR_BARLENGTH )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, ScrollBarGetBarLength( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_COLORSPEC )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "SCROLLBAR:COLORSPEC" );
      GTCHECK( ctx, "SCROLLBAR:COLORSPEC" );
      ScrollBarSetColorSpec( object->scrollBar, parc( ctx, 1 ) );
   }

   retc( ctx, ScrollBarGetColorSpec( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_CURRENT )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SCROLLBAR:CURRENT" );
      ScrollBarSetCurrent( object->scrollBar, parni( ctx, 1 ) );
   }

   retni( ctx, ScrollBarGetCurrent( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_END )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SCROLLBAR:END" );
      ScrollBarSetEnd( object->scrollBar, parni( ctx, 1 ) );
   }

   retni( ctx, ScrollBarGetEnd( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_OFFSET )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SCROLLBAR:OFFSET" );
      ScrollBarSetOffset( object->scrollBar, parni( ctx, 1 ) );
   }

   retni( ctx, ScrollBarGetOffset( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_ORIENT )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ScrollBarSetOrient( object->scrollBar, parni( ctx, 1 ) ), "SCROLLBAR:ORIENT" );
   }

   retni( ctx, ScrollBarGetOrient( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_SBLOCK )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "SCROLLBAR:SBLOCK" );
      ItemCopy( &object->sBlock, paritem( ctx, 1 ) );
      ScrollBarSetSBlock( object->scrollBar, IIF( ARG_ISBLOCK( ctx, 1 ), scrollBarStateBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->sBlock );
}

FUNC_STATIC( SCROLLBAR_START )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SCROLLBAR:START" );
      ScrollBarSetStart( object->scrollBar, parni( ctx, 1 ) );
   }

   retni( ctx, ScrollBarGetStart( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_STYLE )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && ScrollBarSetStyle( object->scrollBar, parc( ctx, 1 ) ), "SCROLLBAR:STYLE" );
   }

   retc( ctx, ScrollBarGetStyle( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_THUMBPOS )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   retni( ctx, ScrollBarGetThumbPos( object->scrollBar ) );
}

FUNC_STATIC( SCROLLBAR_TOTAL )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "SCROLLBAR:TOTAL" );
      ScrollBarSetTotal( object->scrollBar, parni( ctx, 1 ) );
   }

   retni( ctx, ScrollBarGetTotal( object->scrollBar ) );
}


FUNC_STATIC( SCROLLBAR_DISPLAY )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "SCROLLBAR:DISPLAY" );
   ScrollBarDisplay( object->scrollBar );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( SCROLLBAR_HITTEST )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "SCROLLBAR:HITTEST" );
   retni( ctx, ScrollBarHitTest( object->scrollBar, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( SCROLLBAR_UPDATE )
{
   ScrollBarObject *object = scrollBarSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "SCROLLBAR:UPDATE" );
   ScrollBarUpdate( object->scrollBar );
   ItemCopy( ctx->result, ctx->self );
}


enum
{
   SCROLLBAR_METHOD,
   SCROLLBAR_READONLY,
   SCROLLBAR_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} scrollBarMessages[] = {
   { "BARLENGTH", FUNCNAME( SCROLLBAR_BARLENGTH ), SCROLLBAR_READONLY },
   { "COLORSPEC", FUNCNAME( SCROLLBAR_COLORSPEC ), SCROLLBAR_ASSIGNABLE },
   { "CURRENT", FUNCNAME( SCROLLBAR_CURRENT ), SCROLLBAR_ASSIGNABLE },
   { "END", FUNCNAME( SCROLLBAR_END ), SCROLLBAR_ASSIGNABLE },
   { "OFFSET", FUNCNAME( SCROLLBAR_OFFSET ), SCROLLBAR_ASSIGNABLE },
   { "ORIENT", FUNCNAME( SCROLLBAR_ORIENT ), SCROLLBAR_ASSIGNABLE },
   { "SBLOCK", FUNCNAME( SCROLLBAR_SBLOCK ), SCROLLBAR_ASSIGNABLE },
   { "START", FUNCNAME( SCROLLBAR_START ), SCROLLBAR_ASSIGNABLE },
   { "STYLE", FUNCNAME( SCROLLBAR_STYLE ), SCROLLBAR_ASSIGNABLE },
   { "THUMBPOS", FUNCNAME( SCROLLBAR_THUMBPOS ), SCROLLBAR_READONLY },
   { "TOTAL", FUNCNAME( SCROLLBAR_TOTAL ), SCROLLBAR_ASSIGNABLE },
   { "DISPLAY", FUNCNAME( SCROLLBAR_DISPLAY ), SCROLLBAR_METHOD },
   { "HITTEST", FUNCNAME( SCROLLBAR_HITTEST ), SCROLLBAR_METHOD },
   { "UPDATE", FUNCNAME( SCROLLBAR_UPDATE ), SCROLLBAR_METHOD }
};

static CLASS_HANDLE scrollBarClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( scrollBarMessages ) / sizeof( scrollBarMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( SCROLLBAR_CARGO, "SCROLLBAR" );
      clsAddData( handle, "BITMAPS", SCROLLBAR_BITMAPS );
      clsAddData( handle, "CARGO", SCROLLBAR_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( scrollBarMessages[i].kind == SCROLLBAR_METHOD )
            clsAdd( handle, scrollBarMessages[i].name, scrollBarMessages[i].function );
         else
            clsAddAccess( handle, scrollBarMessages[i].name, scrollBarMessages[i].function );

         if( scrollBarMessages[i].kind == SCROLLBAR_ASSIGNABLE )
            clsAddAssign( handle, scrollBarMessages[i].name, scrollBarMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( SCROLLBAR )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = scrollBarClass();
   ScrollBarObject *object;
   ScrollBar *scrollBar;
   int orient = NIL;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) || !ARG_ISNUM( ctx, 3 ) )
      return;

   ARGCHECK_OPT( ctx, 4, ARG_ISNIL( ctx, 4 ) || ARG_ISBLOCK( ctx, 4 ), "SCROLLBAR" );
   ARGCHECK_OPT( ctx, 5, ARG_ISNIL( ctx, 5 ) || ARG_ISNUM( ctx, 5 ), "SCROLLBAR" );
   GTCHECK( ctx, "SCROLLBAR" );
   if( ARG_ISNUM( ctx, 5 ) )
      orient = parni( ctx, 5 );

   ARGCHECK( ctx, orient == NIL || orient == SCROLL_VERTICAL || orient == SCROLL_HORIZONTAL, "SCROLLBAR" );

   scrollBar = ScrollBarNew( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), IIF( ARG_ISBLOCK( ctx, 4 ), scrollBarStateBlock, NULL ), orient, NULL );
   if( scrollBar == NULL )
      return;

   object = ( ScrollBarObject * )gcAllocate( sizeof( ScrollBarObject ), &scrollBarGC );
   object->scrollBar = scrollBar;
   ScrollBarSetCargo( scrollBar, object );
   ItemPutPtrGC( &pointer, object );
   if( ARG_ISBLOCK( ctx, 4 ) )
      ItemCopy( &object->sBlock, paritem( ctx, 4 ) );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "SCROLLBAR" );
      return;
   }

   ArraySet( ctx->result, SCROLLBAR_HANDLE, &pointer );
}
