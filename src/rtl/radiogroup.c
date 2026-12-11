/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: radiogroup.c
 *
 */

#include "controls.h"

#define RADIOGROUP_COLOR "W/N,W/N,W+/N"

static const int radiogroupParts[ 3 ] = { 3, 1, 4 };

/* The RadioGroup object: only this file sees its fields */
struct RadioGroup
{
   int             top;
   int             left;
   int             bottom;
   int             right;
   char           *caption;
   int             capRow;
   int             capCol;
   char           *colorSpec;   /* border, caption, accelerator */
   char           *coldBox;     /* the box without the focus */
   char           *hotBox;      /* the box with the focus */
   char           *message;
   int             buffer;      /* the selected radio button, from 1, 0: none */
   xBool           hasFocus;
   xBool           typeOut;     /* T: no radio buttons, or buffer past them */
   RadioGroupBlock fBlock;      /* called when the focus changes */
   void           *cargo;
   RadioButto    **items;       /* the RadioGroup owns them, RadioGroupFree() releases them */
   int             itemCount;
   int             capacity;
   int             cursor;
};

/* ---------------------------------------------------------------------------------------------
   RadioGroup: creating and freeing
   --------------------------------------------------------------------------------------------- */

// Release a RadioGroup object, its texts and its radio buttons
void RadioGroupFree( RadioGroup *radioGroup )
{
   if( !radioGroup )
      return;

   for( int i = 0; i < radioGroup->itemCount; ++i )
      RadioButtoFree( radioGroup->items[ i ] );

   xfree( radioGroup->items );
   xfree( radioGroup->caption );
   xfree( radioGroup->coldBox );
   xfree( radioGroup->colorSpec );
   xfree( radioGroup->hotBox );
   xfree( radioGroup->message );
   xfree( radioGroup );
}

// Create a new RadioGroup object with the box top, left, bottom, right and no radio buttons;
// instance NULL, or its NULL texts and blocks, keep the defaults (a box not of 0, 8 or 9
// characters gives the default box); NULL when a coordinate is NIL
RadioGroup *RadioGroupNew( int top, int left, int bottom, int right, const RadioGroupInstance *instance )
{
   static const RadioGroupInstance standard;
   RadioGroup                     *radioGroup;

   if( top == NIL || left == NIL || bottom == NIL || right == NIL )
      return NULL;

   if( !instance )
      instance = &standard;

   radioGroup = xgrabz( sizeof( RadioGroup ) );
   radioGroup->top = top;
   radioGroup->left = left;
   radioGroup->bottom = bottom;
   radioGroup->right = right;
   radioGroup->caption = xstrdup( IIF( instance->caption, instance->caption, "" ) );
   radioGroup->capRow = top;
   radioGroup->capCol = left + 2;
   radioGroup->message = xstrdup( IIF( instance->message, instance->message, "" ) );
   radioGroup->coldBox = xstrdup( IIF( instance->coldBox && classesBoxValid( instance->coldBox ), instance->coldBox, B_SINGLE ) );
   radioGroup->hotBox = xstrdup( IIF( instance->hotBox && classesBoxValid( instance->hotBox ), instance->hotBox, B_DOUBLE ) );
   radioGroup->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( RADIOGROUP_COLOR, radiogroupParts, 3 ) );
   radioGroup->fBlock = instance->fBlock;
   radioGroup->cargo = instance->cargo;
   radioGroup->typeOut = T;

   return radioGroup;
}

/* ---------------------------------------------------------------------------------------------
   RadioGroup: instance variables
   --------------------------------------------------------------------------------------------- */

int RadioGroupGetBottom( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->bottom : 0;
}

// The selected radio button, from 1; 0: none
int RadioGroupGetBuffer( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->buffer : 0;
}

// The screen column of the caption; 0 with no radio group
int RadioGroupGetCapCol( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->capCol : 0;
}

// The screen row of the caption; 0 with no radio group
int RadioGroupGetCapRow( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->capRow : 0;
}

// The caption of the radio group; '&' marks the accelerator key
const char *RadioGroupGetCaption( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->caption : NULL;
}

// The cargo of the radio group, a slot of the program
void *RadioGroupGetCargo( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->cargo : NULL;
}

// The box drawn around the radio group without the input focus
const char *RadioGroupGetColdBox( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->coldBox : NULL;
}

// The colors of the radio group: border, caption, accelerator
const char *RadioGroupGetColorSpec( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->colorSpec : NULL;
}

// T when the radio group has the input focus
xBool RadioGroupGetHasFocus( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->hasFocus : F;
}

// The box drawn around the radio group with the input focus
const char *RadioGroupGetHotBox( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->hotBox : NULL;
}

// The number of radio buttons in the radio group
int RadioGroupGetItemCount( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->itemCount : 0;
}

// The left column of the radio group; 0 with no radio group
int RadioGroupGetLeft( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->left : 0;
}

// The text shown on the message row of READ while the radio group has the focus
const char *RadioGroupGetMessage( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->message : NULL;
}

// The right column of the radio group; 0 with no radio group
int RadioGroupGetRight( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->right : 0;
}

// The top row of the radio group; 0 with no radio group
int RadioGroupGetTop( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->top : 0;
}

// T when the radio group has no radio buttons, or no valid one is selected
xBool RadioGroupGetTypeOut( const RadioGroup *radioGroup )
{
   return radioGroup ? radioGroup->typeOut : F;
}

// Set the bottom row of the radio group
xBool RadioGroupSetBottom( RadioGroup *radioGroup, int bottom )
{
   if( !radioGroup )
      return F;

   radioGroup->bottom = bottom;

   return T;
}

xBool RadioGroupSetCapCol( RadioGroup *radioGroup, int capCol )
{
   if( !radioGroup )
      return F;

   radioGroup->capCol = capCol;

   return T;
}

xBool RadioGroupSetCapRow( RadioGroup *radioGroup, int capRow )
{
   if( !radioGroup )
      return F;

   radioGroup->capRow = capRow;

   return T;
}

xBool RadioGroupSetCaption( RadioGroup *radioGroup, const char *caption )
{
   if( !radioGroup )
      return F;

   classesText( &radioGroup->caption, caption, "" );

   return T;
}

xBool RadioGroupSetCargo( RadioGroup *radioGroup, void *cargo )
{
   if( !radioGroup )
      return F;

   radioGroup->cargo = cargo;

   return T;
}

xBool RadioGroupSetColdBox( RadioGroup *radioGroup, const char *coldBox )
{
   if( !radioGroup || ( coldBox && !classesBoxValid( coldBox ) ) )
      return F;

   classesText( &radioGroup->coldBox, coldBox, B_SINGLE );

   return T;
}

xBool RadioGroupSetColorSpec( RadioGroup *radioGroup, const char *colorSpec )
{
   if( !radioGroup )
      return F;

   if( colorSpec )
      classesText( &radioGroup->colorSpec, colorSpec, NULL );
   else
   {
      xfree( radioGroup->colorSpec );
      radioGroup->colorSpec = classesDefaultColor( RADIOGROUP_COLOR, radiogroupParts, 3 );
   }

   return T;
}

xBool RadioGroupSetFBlock( RadioGroup *radioGroup, RadioGroupBlock fBlock )
{
   if( !radioGroup )
      return F;

   radioGroup->fBlock = fBlock;

   return T;
}

xBool RadioGroupSetHotBox( RadioGroup *radioGroup, const char *hotBox )
{
   if( !radioGroup || ( hotBox && !classesBoxValid( hotBox ) ) )
      return F;

   classesText( &radioGroup->hotBox, hotBox, B_DOUBLE );

   return T;
}

xBool RadioGroupSetLeft( RadioGroup *radioGroup, int left )
{
   if( !radioGroup )
      return F;

   radioGroup->left = left;

   return T;
}

xBool RadioGroupSetMessage( RadioGroup *radioGroup, const char *message )
{
   if( !radioGroup )
      return F;

   classesText( &radioGroup->message, message, "" );

   return T;
}

xBool RadioGroupSetRight( RadioGroup *radioGroup, int right )
{
   if( !radioGroup )
      return F;

   radioGroup->right = right;

   return T;
}

xBool RadioGroupSetTop( RadioGroup *radioGroup, int top )
{
   if( !radioGroup )
      return F;

   radioGroup->top = top;

   return T;
}


static void radiogroupTypeOut( RadioGroup *radioGroup )
{
   radioGroup->typeOut = radioGroup->itemCount == 0 || radioGroup->buffer > radioGroup->itemCount;
}

// Put radioButto into the items at index, from 0; the items grow when they are full
static void radiogroupInsert( RadioGroup *radioGroup, int index, RadioButto *radioButto )
{
   if( radioGroup->itemCount >= radioGroup->capacity )
   {
      radioGroup->capacity += 8;
      radioGroup->items = xrealloc( radioGroup->items, ( size_t )radioGroup->capacity * sizeof( RadioButto * ) );
   }

   memmove( &radioGroup->items[ index + 1 ], &radioGroup->items[ index ], ( size_t )( radioGroup->itemCount - index ) * sizeof( RadioButto * ) );
   radioGroup->items[ index ] = radioButto;
   ++radioGroup->itemCount;
   radiogroupTypeOut( radioGroup );
}

// Append a radio button to the radio group; from now on the radio group owns it and
// RadioGroupFree() releases it; F when radioButto is NULL
xBool RadioGroupAddItem( RadioGroup *radioGroup, RadioButto *radioButto )
{
   if( !radioGroup || !radioButto )
      return F;

   radiogroupInsert( radioGroup, radioGroup->itemCount, radioButto );

   return T;
}

RadioButto *RadioGroupRemoveItem( RadioGroup *radioGroup, int position )
{
   RadioButto *radioButto;

   if( !radioGroup || position < 1 || position > radioGroup->itemCount )
      return NULL;

   radioButto = radioGroup->items[ position - 1 ];
   memmove( &radioGroup->items[ position - 1 ], &radioGroup->items[ position ], ( size_t )( radioGroup->itemCount - position ) * sizeof( RadioButto * ) );
   --radioGroup->itemCount;
   if( position < radioGroup->buffer )
      --radioGroup->buffer;
   else if( position == radioGroup->buffer )
      radioGroup->buffer = 0;

   radiogroupTypeOut( radioGroup );

   return radioButto;
}

// Insert a radio button at position, from 1 to itemCount; the radio buttons from there move down
// and the radio group owns the new one; F when radioButto is NULL or position is not in the
// radio group, then the radio button stays with the caller
xBool RadioGroupInsItem( RadioGroup *radioGroup, int position, RadioButto *radioButto )
{
   if( !radioGroup || !radioButto || position < 1 || position > radioGroup->itemCount )
      return F;

   radiogroupInsert( radioGroup, position - 1, radioButto );
   if( position <= radioGroup->buffer )
      ++radioGroup->buffer;

   return T;
}


// Select the radio button at position, from 1, without drawing, 0 is none
xBool RadioGroupSetBuffer( RadioGroup *radioGroup, int position )
{
   int old;

   if( !radioGroup || position < 0 || position > radioGroup->itemCount )
      return F;

   old = radioGroup->buffer;
   radioGroup->buffer = position;
   radiogroupTypeOut( radioGroup );
   if( old != position )
   {
      if( old >= 1 && old <= radioGroup->itemCount )
         RadioButtoSelect( radioGroup->items[ old - 1 ], F );

      if( position >= 1 && position <= radioGroup->itemCount )
         RadioButtoSelect( radioGroup->items[ position - 1 ], T );
   }

   return T;
}

// Set typeOut, the next change of the radio buttons sets it again
xBool RadioGroupSetTypeOut( RadioGroup *radioGroup, xBool typeOut )
{
   if( !radioGroup )
      return F;

   radioGroup->typeOut = typeOut;

   return T;
}

static void radiogroupChange( RadioGroup *radioGroup, int unselect, int select )
{
   if( unselect == select )
      return;

   /* The blocks of the radio buttons run before the display is held: an error in a block must not skip DispEnd() */
   if( unselect >= 1 && unselect <= radioGroup->itemCount )
      RadioButtoSelect( radioGroup->items[ unselect - 1 ], F );

   if( select >= 1 && select <= radioGroup->itemCount )
      RadioButtoSelect( radioGroup->items[ select - 1 ], T );

   DispBegin();
   if( unselect >= 1 && unselect <= radioGroup->itemCount )
      RadioButtoDisplay( radioGroup->items[ unselect - 1 ] );

   if( select >= 1 && select <= radioGroup->itemCount )
      RadioButtoDisplay( radioGroup->items[ select - 1 ] );

   DispEnd();
   radioGroup->buffer = select;
   radiogroupTypeOut( radioGroup );
}

// Draw the radio group: the hotBox with the focus or the coldBox without it (the other one when
// that one is ""), in color 1, the caption in color 2 with its accelerator letter in color 3,
// then the radio buttons
xBool RadioGroupDisplay( RadioGroup *radioGroup )
{
   const char *box;
   char        color[ CLRSTR_LEN ];
   char        accel[ CLRSTR_LEN ];

   if( !radioGroup )
      return F;

   box = IIF( radioGroup->hasFocus, radioGroup->hotBox, radioGroup->coldBox );
   if( !*box )
      box = IIF( radioGroup->hasFocus, radioGroup->coldBox, radioGroup->hotBox );

   DispBegin();
   if( *box )
      DispBox( radioGroup->top, radioGroup->left, radioGroup->bottom, radioGroup->right, box,
               classesColor( radioGroup->colorSpec, 1, color, sizeof( color ) ) );

   if( *radioGroup->caption )
      classesDrawCaption( radioGroup->capRow, radioGroup->capCol, radioGroup->caption,
                          classesColor( radioGroup->colorSpec, 2, color, sizeof( color ) ),
                          classesColor( radioGroup->colorSpec, 3, accel, sizeof( accel ) ) );

   for( int i = 0; i < radioGroup->itemCount; ++i )
      RadioButtoDisplay( radioGroup->items[ i ] );

   DispEnd();

   return T;
}

int RadioGroupGetAccel( const RadioGroup *radioGroup, int key )
{
   if( !radioGroup )
      return 0;

   for( int i = 0; i < radioGroup->itemCount; ++i )
   {
      if( RadioButtoIsAccel( radioGroup->items[ i ], key ) )
         return i + 1;
   }

   return 0;
}

int RadioGroupHitTest( const RadioGroup *radioGroup, int row, int col )
{
   int hit;

   if( !radioGroup )
      return HTNOWHERE;

   if( classesCaptionHit( radioGroup->caption, radioGroup->capRow, radioGroup->capCol, row, col ) )
      return HTCAPTION;

   if( *radioGroup->coldBox || *radioGroup->hotBox )
   {
      hit = classesFrameHit( radioGroup->top, radioGroup->left, radioGroup->bottom, radioGroup->right, row, col );
      if( hit != HTNOWHERE )
         return hit;
   }

   if( row < radioGroup->top || row > radioGroup->bottom || col < radioGroup->left || col > radioGroup->right )
      return HTNOWHERE;

   for( int i = 0; i < radioGroup->itemCount; ++i )
   {
      if( RadioButtoHitTest( radioGroup->items[ i ], row, col ) != HTNOWHERE )
         return i + 1;
   }

   return HTCLIENT;
}

xBool RadioGroupKillFocus( RadioGroup *radioGroup )
{
   if( !radioGroup )
      return F;

   if( !radioGroup->hasFocus )
      return T;

   radioGroup->hasFocus = F;
   if( radioGroup->fBlock )
      radioGroup->fBlock( radioGroup );

   DispBegin();
   for( int i = 0; i < radioGroup->itemCount; ++i )
      RadioButtoKillFocus( radioGroup->items[ i ] );

   RadioGroupDisplay( radioGroup );
   DispEnd();
   SetCursorShape( radioGroup->cursor );

   return T;
}

xBool RadioGroupNextItem( RadioGroup *radioGroup )
{
   if( !radioGroup )
      return F;

   if( radioGroup->hasFocus && radioGroup->itemCount > 0 )
      radiogroupChange( radioGroup, radioGroup->buffer, IIF( radioGroup->buffer >= radioGroup->itemCount, 1, radioGroup->buffer + 1 ) );

   return T;
}

xBool RadioGroupPrevItem( RadioGroup *radioGroup )
{
   int position;

   if( !radioGroup )
      return F;

   if( !radioGroup->hasFocus || radioGroup->itemCount == 0 )
      return T;

   if( radioGroup->buffer < 1 || radioGroup->buffer > radioGroup->itemCount )
      position = 1;
   else if( radioGroup->buffer == 1 )
      position = radioGroup->itemCount;
   else
      position = radioGroup->buffer - 1;

   radiogroupChange( radioGroup, radioGroup->buffer, position );

   return T;
}

xBool RadioGroupSelect( RadioGroup *radioGroup, int position )
{
   if( !radioGroup || position < 1 || position > radioGroup->itemCount )
      return F;

   radiogroupChange( radioGroup, radioGroup->buffer, position );

   return T;
}

xBool RadioGroupSetColor( RadioGroup *radioGroup, const char *colorSpec )
{
   if( !radioGroup )
      return F;

   for( int i = 0; i < radioGroup->itemCount; ++i )
      RadioButtoSetColorSpec( radioGroup->items[ i ], colorSpec );

   return T;
}

xBool RadioGroupSetFocus( RadioGroup *radioGroup )
{
   if( !radioGroup )
      return F;

   if( radioGroup->hasFocus )
      return T;

   radioGroup->cursor = SetCursorShape( SC_NONE );
   radioGroup->hasFocus = T;
   DispBegin();
   for( int i = 0; i < radioGroup->itemCount; ++i )
      RadioButtoSetFocus( radioGroup->items[ i ] );

   RadioGroupDisplay( radioGroup );
   DispEnd();
   if( radioGroup->fBlock )
      radioGroup->fBlock( radioGroup );

   return T;
}

xBool RadioGroupSetStyle( RadioGroup *radioGroup, const char *style )
{
   if( !radioGroup || ( style && classesLength( style ) != 4 ) )
      return F;

   for( int i = 0; i < radioGroup->itemCount; ++i )
      RadioButtoSetStyle( radioGroup->items[ i ], style );

   return T;
}

enum
{
   RADIOGROUP_HANDLE = 1,
   RADIOGROUP_CARGO
};

typedef struct
{
   RadioGroup *radioGroup;
   ITEM fBlock;
   ITEM items;
} RadioGroupObject;


static void radioGroupGiveBack( RadioGroupObject *object, int position )
{
   RadioButto *radioButto = RadioGroupRemoveItem( object->radioGroup, position );
   RadioButtoObject *button = NULL;

   if( radioButto == NULL )
      return;

   if( IS_ARRAY( &object->items ) )
      button = radioButtoObject( ArrayGetItemPtr( &object->items, ( size_t )position ) );

   if( button != NULL )
      button->owned = 0;
   else
      RadioButtoFree( radioButto );
}

static void radioGroupRelease( void *cargo )
{
   RadioGroupObject *object = ( RadioGroupObject * )cargo;
   int position;

   for( position = RadioGroupGetItemCount( object->radioGroup ); position > 0; --position )
      radioGroupGiveBack( object, position );

   RadioGroupFree( object->radioGroup );
   object->radioGroup = NULL;
   ItemClear( &object->fBlock );
   ItemClear( &object->items );
}

static void radioGroupMark( void *cargo )
{
   RadioGroupObject *object = ( RadioGroupObject * )cargo;

   gcMarkItem( &object->fBlock );
   gcMarkItem( &object->items );
}

static const GC_FUNCS radioGroupGC = { radioGroupRelease, radioGroupMark };

static RadioGroupObject *radioGroupSelf( CALL_CTX *ctx )
{
   RadioGroupObject *object = ( RadioGroupObject * )ItemGetPtrGC( ArrayGetItemPtr( ctx->self, RADIOGROUP_HANDLE ), &radioGroupGC );

   if( object == NULL || object->radioGroup == NULL )
   {
      errorRaiseNamed( ctx->result, 3000, "RADIOGROUP" );
      return NULL;
   }

   return object;
}

static void radioGroupFocusBlock( RadioGroup *radioGroup )
{
   controlEval( &( ( RadioGroupObject * )RadioGroupGetCargo( radioGroup ) )->fBlock );
}


FUNC_STATIC( RADIOGROUP_BOTTOM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:BOTTOM" );
      RadioGroupSetBottom( object->radioGroup, parni( ctx, 1 ) );
   }

   retni( ctx, RadioGroupGetBottom( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_BUFFER )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && RadioGroupSetBuffer( object->radioGroup, parni( ctx, 1 ) ), "RADIOGROUP:BUFFER" );
   }

   retni( ctx, RadioGroupGetBuffer( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_CAPCOL )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:CAPCOL" );
      RadioGroupSetCapCol( object->radioGroup, parni( ctx, 1 ) );
   }

   retni( ctx, RadioGroupGetCapCol( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_CAPROW )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:CAPROW" );
      RadioGroupSetCapRow( object->radioGroup, parni( ctx, 1 ) );
   }

   retni( ctx, RadioGroupGetCapRow( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_CAPTION )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RADIOGROUP:CAPTION" );
      RadioGroupSetCaption( object->radioGroup, parc( ctx, 1 ) );
   }

   retc( ctx, RadioGroupGetCaption( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_COLDBOX )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && RadioGroupSetColdBox( object->radioGroup, parc( ctx, 1 ) ), "RADIOGROUP:COLDBOX" );
   }

   retc( ctx, RadioGroupGetColdBox( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_COLORSPEC )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "RADIOGROUP:COLORSPEC" );
      GTCHECK( ctx, "RADIOGROUP:COLORSPEC" );
      RadioGroupSetColorSpec( object->radioGroup, parc( ctx, 1 ) );
   }

   retc( ctx, RadioGroupGetColorSpec( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_FBLOCK )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "RADIOGROUP:FBLOCK" );
      ItemCopy( &object->fBlock, paritem( ctx, 1 ) );
      RadioGroupSetFBlock( object->radioGroup, IIF( ARG_ISBLOCK( ctx, 1 ), radioGroupFocusBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->fBlock );
}

FUNC_STATIC( RADIOGROUP_HASFOCUS )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, RadioGroupGetHasFocus( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_HOTBOX )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && RadioGroupSetHotBox( object->radioGroup, parc( ctx, 1 ) ), "RADIOGROUP:HOTBOX" );
   }

   retc( ctx, RadioGroupGetHotBox( object->radioGroup ) );
}

// A smaller itemCount leaves out the last radio buttons
FUNC_STATIC( RADIOGROUP_ITEMCOUNT )
{
   RadioGroupObject *object = radioGroupSelf( ctx );
   int position;

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      position = RadioGroupGetItemCount( object->radioGroup );
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && parni( ctx, 1 ) >= 0 && parni( ctx, 1 ) <= position, "RADIOGROUP:ITEMCOUNT" );
      for( ; position > parni( ctx, 1 ); --position )
         radioGroupGiveBack( object, position );

      ArraySize( &object->items, ( size_t )position );
   }

   retni( ctx, RadioGroupGetItemCount( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_LEFT )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:LEFT" );
      RadioGroupSetLeft( object->radioGroup, parni( ctx, 1 ) );
   }

   retni( ctx, RadioGroupGetLeft( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_MESSAGE )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RADIOGROUP:MESSAGE" );
      RadioGroupSetMessage( object->radioGroup, parc( ctx, 1 ) );
   }

   retc( ctx, RadioGroupGetMessage( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_RIGHT )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:RIGHT" );
      RadioGroupSetRight( object->radioGroup, parni( ctx, 1 ) );
   }

   retni( ctx, RadioGroupGetRight( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_TOP )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:TOP" );
      RadioGroupSetTop( object->radioGroup, parni( ctx, 1 ) );
   }

   retni( ctx, RadioGroupGetTop( object->radioGroup ) );
}

FUNC_STATIC( RADIOGROUP_TYPEOUT )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISLOG( ctx, 1 ), "RADIOGROUP:TYPEOUT" );
      RadioGroupSetTypeOut( object->radioGroup, IIF( parl( ctx, 1 ), T, F ) );
   }

   retl( ctx, RadioGroupGetTypeOut( object->radioGroup ) );
}


FUNC_STATIC( RADIOGROUP_ADDITEM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );
   RadioButtoObject *button;

   if( object == NULL )
      return;

   button = radioButtoObject( paritem( ctx, 1 ) );
   ARGCHECK( ctx, button != NULL && !button->owned, "RADIOGROUP:ADDITEM" );
   if( RadioGroupAddItem( object->radioGroup, button->radioButto ) )
   {
      button->owned = 1;
      ArrayAdd( &object->items, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_DELITEM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );
   int position;

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:DELITEM" );
   position = parni( ctx, 1 );
   if( position >= 1 && position <= RadioGroupGetItemCount( object->radioGroup ) )
   {
      radioGroupGiveBack( object, position );
      ArrayDel( &object->items, ( size_t )position );
      ArraySize( &object->items, ( size_t )RadioGroupGetItemCount( object->radioGroup ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_DISPLAY )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOGROUP:DISPLAY" );
   RadioGroupDisplay( object->radioGroup );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_GETACCEL )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:GETACCEL" );
   retni( ctx, RadioGroupGetAccel( object->radioGroup, parni( ctx, 1 ) ) );
}

FUNC_STATIC( RADIOGROUP_GETITEM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:GETITEM" );
   ret( ctx );
   if( parni( ctx, 1 ) >= 1 )
      ArrayGet( &object->items, ( size_t )parni( ctx, 1 ), ctx->result );
}

FUNC_STATIC( RADIOGROUP_HITTEST )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "RADIOGROUP:HITTEST" );
   retni( ctx, RadioGroupHitTest( object->radioGroup, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( RADIOGROUP_INSITEM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );
   RadioButtoObject *button;
   int position;

   if( object == NULL )
      return;

   button = radioButtoObject( paritem( ctx, 2 ) );
   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && button != NULL && !button->owned, "RADIOGROUP:INSITEM" );
   position = parni( ctx, 1 );
   if( RadioGroupInsItem( object->radioGroup, position, button->radioButto ) )
   {
      button->owned = 1;
      ArraySize( &object->items, ( size_t )RadioGroupGetItemCount( object->radioGroup ) );
      ArrayIns( &object->items, ( size_t )position );
      ArraySet( &object->items, ( size_t )position, paritem( ctx, 2 ) );
   }

   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_KILLFOCUS )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOGROUP:KILLFOCUS" );
   RadioGroupKillFocus( object->radioGroup );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_NEXTITEM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOGROUP:NEXTITEM" );
   RadioGroupNextItem( object->radioGroup );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_PREVITEM )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOGROUP:PREVITEM" );
   RadioGroupPrevItem( object->radioGroup );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_SELECT )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOGROUP:SELECT" );
   GTCHECK( ctx, "RADIOGROUP:SELECT" );
   RadioGroupSelect( object->radioGroup, parni( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_SETCOLOR )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "RADIOGROUP:SETCOLOR" );
   GTCHECK( ctx, "RADIOGROUP:SETCOLOR" );
   RadioGroupSetColor( object->radioGroup, parc( ctx, 1 ) );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_SETFOCUS )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOGROUP:SETFOCUS" );
   RadioGroupSetFocus( object->radioGroup );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOGROUP_SETSTYLE )
{
   RadioGroupObject *object = radioGroupSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "RADIOGROUP:SETSTYLE" );
   ARGCHECK( ctx, RadioGroupSetStyle( object->radioGroup, parc( ctx, 1 ) ), "RADIOGROUP:SETSTYLE" );
   ItemCopy( ctx->result, ctx->self );
}


enum
{
   RADIOGROUP_METHOD,
   RADIOGROUP_READONLY,
   RADIOGROUP_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} radioGroupMessages[] = {
   { "BOTTOM", FUNCNAME( RADIOGROUP_BOTTOM ), RADIOGROUP_ASSIGNABLE },
   { "BUFFER", FUNCNAME( RADIOGROUP_BUFFER ), RADIOGROUP_ASSIGNABLE },
   { "CAPCOL", FUNCNAME( RADIOGROUP_CAPCOL ), RADIOGROUP_ASSIGNABLE },
   { "CAPROW", FUNCNAME( RADIOGROUP_CAPROW ), RADIOGROUP_ASSIGNABLE },
   { "CAPTION", FUNCNAME( RADIOGROUP_CAPTION ), RADIOGROUP_ASSIGNABLE },
   { "COLDBOX", FUNCNAME( RADIOGROUP_COLDBOX ), RADIOGROUP_ASSIGNABLE },
   { "COLORSPEC", FUNCNAME( RADIOGROUP_COLORSPEC ), RADIOGROUP_ASSIGNABLE },
   { "FBLOCK", FUNCNAME( RADIOGROUP_FBLOCK ), RADIOGROUP_ASSIGNABLE },
   { "HASFOCUS", FUNCNAME( RADIOGROUP_HASFOCUS ), RADIOGROUP_READONLY },
   { "HOTBOX", FUNCNAME( RADIOGROUP_HOTBOX ), RADIOGROUP_ASSIGNABLE },
   { "ITEMCOUNT", FUNCNAME( RADIOGROUP_ITEMCOUNT ), RADIOGROUP_ASSIGNABLE },
   { "LEFT", FUNCNAME( RADIOGROUP_LEFT ), RADIOGROUP_ASSIGNABLE },
   { "MESSAGE", FUNCNAME( RADIOGROUP_MESSAGE ), RADIOGROUP_ASSIGNABLE },
   { "RIGHT", FUNCNAME( RADIOGROUP_RIGHT ), RADIOGROUP_ASSIGNABLE },
   { "TOP", FUNCNAME( RADIOGROUP_TOP ), RADIOGROUP_ASSIGNABLE },
   { "TYPEOUT", FUNCNAME( RADIOGROUP_TYPEOUT ), RADIOGROUP_ASSIGNABLE },
   { "ADDITEM", FUNCNAME( RADIOGROUP_ADDITEM ), RADIOGROUP_METHOD },
   { "DELITEM", FUNCNAME( RADIOGROUP_DELITEM ), RADIOGROUP_METHOD },
   { "DISPLAY", FUNCNAME( RADIOGROUP_DISPLAY ), RADIOGROUP_METHOD },
   { "GETACCEL", FUNCNAME( RADIOGROUP_GETACCEL ), RADIOGROUP_METHOD },
   { "GETITEM", FUNCNAME( RADIOGROUP_GETITEM ), RADIOGROUP_METHOD },
   { "HITTEST", FUNCNAME( RADIOGROUP_HITTEST ), RADIOGROUP_METHOD },
   { "INSITEM", FUNCNAME( RADIOGROUP_INSITEM ), RADIOGROUP_METHOD },
   { "KILLFOCUS", FUNCNAME( RADIOGROUP_KILLFOCUS ), RADIOGROUP_METHOD },
   { "NEXTITEM", FUNCNAME( RADIOGROUP_NEXTITEM ), RADIOGROUP_METHOD },
   { "PREVITEM", FUNCNAME( RADIOGROUP_PREVITEM ), RADIOGROUP_METHOD },
   { "SELECT", FUNCNAME( RADIOGROUP_SELECT ), RADIOGROUP_METHOD },
   { "SETCOLOR", FUNCNAME( RADIOGROUP_SETCOLOR ), RADIOGROUP_METHOD },
   { "SETFOCUS", FUNCNAME( RADIOGROUP_SETFOCUS ), RADIOGROUP_METHOD },
   { "SETSTYLE", FUNCNAME( RADIOGROUP_SETSTYLE ), RADIOGROUP_METHOD }
};

static CLASS_HANDLE radioGroupClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( radioGroupMessages ) / sizeof( radioGroupMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( RADIOGROUP_CARGO, "RADIOGROUP" );
      clsAddData( handle, "CARGO", RADIOGROUP_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( radioGroupMessages[i].kind == RADIOGROUP_METHOD )
            clsAdd( handle, radioGroupMessages[i].name, radioGroupMessages[i].function );
         else
            clsAddAccess( handle, radioGroupMessages[i].name, radioGroupMessages[i].function );

         if( radioGroupMessages[i].kind == RADIOGROUP_ASSIGNABLE )
            clsAddAssign( handle, radioGroupMessages[i].name, radioGroupMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( RADIOGROUP )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = radioGroupClass();
   RadioGroupObject *object;
   RadioGroup *radioGroup;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) || !ARG_ISNUM( ctx, 3 ) || !ARG_ISNUM( ctx, 4 ) )
      return;

   GTCHECK( ctx, "RADIOGROUP" );

   radioGroup = RadioGroupNew( parni( ctx, 1 ), parni( ctx, 2 ), parni( ctx, 3 ), parni( ctx, 4 ), NULL );
   if( radioGroup == NULL )
      return;

   object = ( RadioGroupObject * )gcAllocate( sizeof( RadioGroupObject ), &radioGroupGC );
   object->radioGroup = radioGroup;
   RadioGroupSetCargo( radioGroup, object );
   ItemPutPtrGC( &pointer, object );
   ArrayNew( &object->items, 0 );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "RADIOGROUP" );
      return;
   }

   ArraySet( ctx->result, RADIOGROUP_HANDLE, &pointer );
}
