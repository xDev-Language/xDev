/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: radiobutto.c
 *
 */

#include "controls.h"

#define RADIOBUTTO_COLOR "W/N,W+/N,W+/N,N/W,W/N,W/N,W+/N"
#define RADIOBUTTO_STYLE_DEFAULT "(* )"

static const int radiobuttoParts[ 7 ] = { 5, 5, 2, 2, 1, 1, 4 };

/* The RadioButto object: only this file sees its fields */
struct RadioButto
{
   int             row;
   int             col;
   char           *caption;
   int             capRow;
   int             capCol;
   char           *colorSpec;   /* unselected, selected, unselected with focus, selected with focus,
                                   caption, accelerator, accelerator with focus */
   char           *style;       /* left delimiter, selected, unselected, right delimiter */
   xBool           buffer;      /* T: selected */
   xBool           hasFocus;
   RadioButtoBlock fBlock;      /* called when the focus changes */
   RadioButtoBlock sBlock;      /* called when the state changes */
   void           *cargo;
   char           *data;
};

/* ---------------------------------------------------------------------------------------------
   RadioButto: creating and freeing
   --------------------------------------------------------------------------------------------- */

// Release a RadioButto object and its texts
void RadioButtoFree( RadioButto *radioButto )
{
   if( !radioButto )
      return;

   xfree( radioButto->caption );
   xfree( radioButto->colorSpec );
   xfree( radioButto->style );
   xfree( radioButto->data );
   xfree( radioButto );
}

// Create a new RadioButto object at row, col, unselected; the caption goes right of the button;
// instance NULL, or its NULL texts and blocks, keep the defaults (a style not of 4 characters
// gives the default style); NULL when row or col is NIL
RadioButto *RadioButtoNew( int row, int col, const char *caption, const RadioButtoInstance *instance )
{
   static const RadioButtoInstance standard;
   RadioButto                     *radioButto;

   if( row == NIL || col == NIL )
      return NULL;

   if( !instance )
      instance = &standard;

   radioButto = xgrabz( sizeof( RadioButto ) );
   radioButto->row = row;
   radioButto->col = col;
   radioButto->caption = xstrdup( IIF( caption, caption, "" ) );
   radioButto->capRow = row;
   radioButto->capCol = col + 3 + 1;
   radioButto->style = xstrdup( IIF( instance->style && classesLength( instance->style ) == 4, instance->style, RADIOBUTTO_STYLE_DEFAULT ) );
   radioButto->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( RADIOBUTTO_COLOR, radiobuttoParts, 7 ) );
   radioButto->fBlock = instance->fBlock;
   radioButto->sBlock = instance->sBlock;
   radioButto->cargo = instance->cargo;

   return radioButto;
}

/* ---------------------------------------------------------------------------------------------
   RadioButto: instance variables
   --------------------------------------------------------------------------------------------- */

xBool RadioButtoGetBuffer( const RadioButto *radioButto )
{
   return radioButto ? radioButto->buffer : F;
}

// The screen column of the caption; 0 with no radio button
int RadioButtoGetCapCol( const RadioButto *radioButto )
{
   return radioButto ? radioButto->capCol : 0;
}

// The screen row of the caption; 0 with no radio button
int RadioButtoGetCapRow( const RadioButto *radioButto )
{
   return radioButto ? radioButto->capRow : 0;
}

// The caption of the radio button; '&' marks the accelerator key
const char *RadioButtoGetCaption( const RadioButto *radioButto )
{
   return radioButto ? radioButto->caption : NULL;
}

// The cargo of the radio button, a slot of the program
void *RadioButtoGetCargo( const RadioButto *radioButto )
{
   return radioButto ? radioButto->cargo : NULL;
}

// The screen column of the button; 0 with no radio button
int RadioButtoGetCol( const RadioButto *radioButto )
{
   return radioButto ? radioButto->col : 0;
}

// The colors of the radio button: unselected, selected, unselected with focus, selected with
// focus, caption, accelerator, accelerator with focus
const char *RadioButtoGetColorSpec( const RadioButto *radioButto )
{
   return radioButto ? radioButto->colorSpec : NULL;
}

// T when the radio button has the input focus
xBool RadioButtoGetHasFocus( const RadioButto *radioButto )
{
   return radioButto ? radioButto->hasFocus : F;
}

// The screen row of the button; 0 with no radio button
int RadioButtoGetRow( const RadioButto *radioButto )
{
   return radioButto ? radioButto->row : 0;
}

// The four characters of the button: left delimiter, selected, unselected, right delimiter
const char *RadioButtoGetStyle( const RadioButto *radioButto )
{
   return radioButto ? radioButto->style : NULL;
}

// Set the screen column of the caption
xBool RadioButtoSetCapCol( RadioButto *radioButto, int capCol )
{
   if( !radioButto )
      return F;

   radioButto->capCol = capCol;

   return T;
}

xBool RadioButtoSetCapRow( RadioButto *radioButto, int capRow )
{
   if( !radioButto )
      return F;

   radioButto->capRow = capRow;

   return T;
}

xBool RadioButtoSetCaption( RadioButto *radioButto, const char *caption )
{
   if( !radioButto )
      return F;

   classesText( &radioButto->caption, caption, "" );

   return T;
}

xBool RadioButtoSetCargo( RadioButto *radioButto, void *cargo )
{
   if( !radioButto )
      return F;

   radioButto->cargo = cargo;

   return T;
}

xBool RadioButtoSetCol( RadioButto *radioButto, int col )
{
   if( !radioButto )
      return F;

   radioButto->col = col;

   return T;
}

xBool RadioButtoSetColorSpec( RadioButto *radioButto, const char *colorSpec )
{
   if( !radioButto )
      return F;

   if( colorSpec )
      classesText( &radioButto->colorSpec, colorSpec, NULL );
   else
   {
      xfree( radioButto->colorSpec );
      radioButto->colorSpec = classesDefaultColor( RADIOBUTTO_COLOR, radiobuttoParts, 7 );
   }

   return T;
}

xBool RadioButtoSetFBlock( RadioButto *radioButto, RadioButtoBlock fBlock )
{
   if( !radioButto )
      return F;

   radioButto->fBlock = fBlock;

   return T;
}

xBool RadioButtoSetRow( RadioButto *radioButto, int row )
{
   if( !radioButto )
      return F;

   radioButto->row = row;

   return T;
}

xBool RadioButtoSetSBlock( RadioButto *radioButto, RadioButtoBlock sBlock )
{
   if( !radioButto )
      return F;

   radioButto->sBlock = sBlock;

   return T;
}

xBool RadioButtoSetStyle( RadioButto *radioButto, const char *style )
{
   if( !radioButto || ( style && classesLength( style ) != 4 ) )
      return F;

   classesText( &radioButto->style, style, RADIOBUTTO_STYLE_DEFAULT );

   return T;
}


xBool RadioButtoDisplay( RadioButto *radioButto )
{
   char text[ 16 ];
   char mark[ 5 ];
   char color[ CLRSTR_LEN ];
   char accel[ CLRSTR_LEN ];

   if( !radioButto )
      return F;

   classesCharAt( radioButto->style, 0, text );
   classesCharAt( radioButto->style, IIF( radioButto->buffer, 1, 2 ), mark );
   strcat( text, mark );
   classesCharAt( radioButto->style, 3, mark );
   strcat( text, mark );

   DispBegin();
   classesWrite( radioButto->row, radioButto->col, text,
                 classesColor( radioButto->colorSpec, 1 + IIF( radioButto->buffer, 1, 0 ) + IIF( radioButto->hasFocus, 2, 0 ), color, sizeof( color ) ) );
   if( *radioButto->caption )
      classesDrawCaption( radioButto->capRow, radioButto->capCol, radioButto->caption,
                          classesColor( radioButto->colorSpec, 5, color, sizeof( color ) ),
                          classesColor( radioButto->colorSpec, IIF( radioButto->hasFocus, 7, 6 ), accel, sizeof( accel ) ) );

   SetPos( radioButto->row, radioButto->col + 1 );
   DispEnd();

   return T;
}

int RadioButtoHitTest( RadioButto *radioButto, int row, int col )
{
   if( !radioButto )
      return HTNOWHERE;

   if( row == radioButto->row && col >= radioButto->col && col < radioButto->col + 3 )
      return HTCLIENT;

   if( classesCaptionHit( radioButto->caption, radioButto->capRow, radioButto->capCol, row, col ) )
      return HTCAPTION;

   return HTNOWHERE;
}

// T when the key is the accelerator letter of the caption, upper or lower case
xBool RadioButtoIsAccel( RadioButto *radioButto, int key )
{
   return radioButto ? classesIsAccel( radioButto->caption, key ) : F;
}

// Take the input focus away: fBlock is called and the radio button is drawn
xBool RadioButtoKillFocus( RadioButto *radioButto )
{
   if( !radioButto )
      return F;

   if( !radioButto->hasFocus )
      return T;

   radioButto->hasFocus = F;
   if( radioButto->fBlock )
      radioButto->fBlock( radioButto );

   RadioButtoDisplay( radioButto );

   return T;
}

xBool RadioButtoSelect( RadioButto *radioButto, int newState )
{
   xBool old;

   if( !radioButto )
      return F;

   old = radioButto->buffer;
   radioButto->buffer = IIF( newState == NIL, !radioButto->buffer, newState != F );
   if( old != radioButto->buffer && radioButto->sBlock )
      radioButto->sBlock( radioButto );

   return T;
}

xBool RadioButtoSetFocus( RadioButto *radioButto )
{
   if( !radioButto )
      return F;

   if( radioButto->hasFocus )
      return T;

   radioButto->hasFocus = T;
   RadioButtoDisplay( radioButto );
   if( radioButto->fBlock )
      radioButto->fBlock( radioButto );

   return T;
}

enum
{
   RADIOBUTTO_HANDLE = 1,
   RADIOBUTTO_BITMAPS,
   RADIOBUTTO_CARGO
};


static void radioButtoRelease( void *cargo )
{
   RadioButtoObject *object = ( RadioButtoObject * )cargo;

   if( !object->owned )
      RadioButtoFree( object->radioButto );

   object->radioButto = NULL;
   ItemClear( &object->fBlock );
   ItemClear( &object->sBlock );
}

static void radioButtoMark( void *cargo )
{
   RadioButtoObject *object = ( RadioButtoObject * )cargo;

   gcMarkItem( &object->fBlock );
   gcMarkItem( &object->sBlock );
}

static const GC_FUNCS radioButtoGC = { radioButtoRelease, radioButtoMark };

RadioButtoObject *radioButtoObject( const ITEM *object )
{
   RadioButtoObject *handle = NULL;

   if( object != NULL && IS_ARRAY( object ) )
      handle = ( RadioButtoObject * )ItemGetPtrGC( ArrayGetItemPtr( object, RADIOBUTTO_HANDLE ), &radioButtoGC );

   if( handle == NULL || handle->radioButto == NULL )
      return NULL;

   return handle;
}

static RadioButtoObject *radioButtoSelf( CALL_CTX *ctx )
{
   RadioButtoObject *object = radioButtoObject( ctx->self );

   if( object == NULL )
      errorRaiseNamed( ctx->result, 3000, "RADIOBUTTO" );

   return object;
}

static void radioButtoFocusBlock( RadioButto *radioButto )
{
   controlEval( &( ( RadioButtoObject * )RadioButtoGetCargo( radioButto ) )->fBlock );
}

static void radioButtoStateBlock( RadioButto *radioButto )
{
   controlEval( &( ( RadioButtoObject * )RadioButtoGetCargo( radioButto ) )->sBlock );
}


FUNC_STATIC( RADIOBUTTO_BUFFER )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, RadioButtoGetBuffer( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_CAPCOL )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOBUTTO:CAPCOL" );
      RadioButtoSetCapCol( object->radioButto, parni( ctx, 1 ) );
   }

   retni( ctx, RadioButtoGetCapCol( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_CAPROW )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOBUTTO:CAPROW" );
      RadioButtoSetCapRow( object->radioButto, parni( ctx, 1 ) );
   }

   retni( ctx, RadioButtoGetCapRow( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_CAPTION )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "RADIOBUTTO:CAPTION" );
      RadioButtoSetCaption( object->radioButto, parc( ctx, 1 ) );
   }

   retc( ctx, RadioButtoGetCaption( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_COL )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOBUTTO:COL" );
      RadioButtoSetCol( object->radioButto, parni( ctx, 1 ) );
   }

   retni( ctx, RadioButtoGetCol( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_COLORSPEC )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "RADIOBUTTO:COLORSPEC" );
      GTCHECK( ctx, "RADIOBUTTO:COLORSPEC" );
      RadioButtoSetColorSpec( object->radioButto, parc( ctx, 1 ) );
   }

   retc( ctx, RadioButtoGetColorSpec( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_FBLOCK )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "RADIOBUTTO:FBLOCK" );
      ItemCopy( &object->fBlock, paritem( ctx, 1 ) );
      RadioButtoSetFBlock( object->radioButto, IIF( ARG_ISBLOCK( ctx, 1 ), radioButtoFocusBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->fBlock );
}

FUNC_STATIC( RADIOBUTTO_HASFOCUS )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, RadioButtoGetHasFocus( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_ROW )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOBUTTO:ROW" );
      RadioButtoSetRow( object->radioButto, parni( ctx, 1 ) );
   }

   retni( ctx, RadioButtoGetRow( object->radioButto ) );
}

FUNC_STATIC( RADIOBUTTO_SBLOCK )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "RADIOBUTTO:SBLOCK" );
      ItemCopy( &object->sBlock, paritem( ctx, 1 ) );
      RadioButtoSetSBlock( object->radioButto, IIF( ARG_ISBLOCK( ctx, 1 ), radioButtoStateBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->sBlock );
}

FUNC_STATIC( RADIOBUTTO_STYLE )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && RadioButtoSetStyle( object->radioButto, parc( ctx, 1 ) ), "RADIOBUTTO:STYLE" );
   }

   retc( ctx, RadioButtoGetStyle( object->radioButto ) );
}


FUNC_STATIC( RADIOBUTTO_DISPLAY )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOBUTTO:DISPLAY" );
   RadioButtoDisplay( object->radioButto );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOBUTTO_HITTEST )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "RADIOBUTTO:HITTEST" );
   retni( ctx, RadioButtoHitTest( object->radioButto, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( RADIOBUTTO_ISACCEL )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "RADIOBUTTO:ISACCEL" );
   retl( ctx, RadioButtoIsAccel( object->radioButto, parni( ctx, 1 ) ) );
}

FUNC_STATIC( RADIOBUTTO_KILLFOCUS )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOBUTTO:KILLFOCUS" );
   RadioButtoKillFocus( object->radioButto );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOBUTTO_SELECT )
{
   RadioButtoObject *object = radioButtoSelf( ctx );
   int state = NIL;

   if( object == NULL )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "RADIOBUTTO:SELECT" );
   if( ARG_ISLOG( ctx, 1 ) )
      state = parl( ctx, 1 ) != 0;

   RadioButtoSelect( object->radioButto, state );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( RADIOBUTTO_SETFOCUS )
{
   RadioButtoObject *object = radioButtoSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "RADIOBUTTO:SETFOCUS" );
   RadioButtoSetFocus( object->radioButto );
   ItemCopy( ctx->result, ctx->self );
}


enum
{
   RADIOBUTTO_METHOD,
   RADIOBUTTO_READONLY,
   RADIOBUTTO_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} radioButtoMessages[] = {
   { "BUFFER", FUNCNAME( RADIOBUTTO_BUFFER ), RADIOBUTTO_READONLY },
   { "CAPCOL", FUNCNAME( RADIOBUTTO_CAPCOL ), RADIOBUTTO_ASSIGNABLE },
   { "CAPROW", FUNCNAME( RADIOBUTTO_CAPROW ), RADIOBUTTO_ASSIGNABLE },
   { "CAPTION", FUNCNAME( RADIOBUTTO_CAPTION ), RADIOBUTTO_ASSIGNABLE },
   { "COL", FUNCNAME( RADIOBUTTO_COL ), RADIOBUTTO_ASSIGNABLE },
   { "COLORSPEC", FUNCNAME( RADIOBUTTO_COLORSPEC ), RADIOBUTTO_ASSIGNABLE },
   { "FBLOCK", FUNCNAME( RADIOBUTTO_FBLOCK ), RADIOBUTTO_ASSIGNABLE },
   { "HASFOCUS", FUNCNAME( RADIOBUTTO_HASFOCUS ), RADIOBUTTO_READONLY },
   { "ROW", FUNCNAME( RADIOBUTTO_ROW ), RADIOBUTTO_ASSIGNABLE },
   { "SBLOCK", FUNCNAME( RADIOBUTTO_SBLOCK ), RADIOBUTTO_ASSIGNABLE },
   { "STYLE", FUNCNAME( RADIOBUTTO_STYLE ), RADIOBUTTO_ASSIGNABLE },
   { "DISPLAY", FUNCNAME( RADIOBUTTO_DISPLAY ), RADIOBUTTO_METHOD },
   { "HITTEST", FUNCNAME( RADIOBUTTO_HITTEST ), RADIOBUTTO_METHOD },
   { "ISACCEL", FUNCNAME( RADIOBUTTO_ISACCEL ), RADIOBUTTO_METHOD },
   { "KILLFOCUS", FUNCNAME( RADIOBUTTO_KILLFOCUS ), RADIOBUTTO_METHOD },
   { "SELECT", FUNCNAME( RADIOBUTTO_SELECT ), RADIOBUTTO_METHOD },
   { "SETFOCUS", FUNCNAME( RADIOBUTTO_SETFOCUS ), RADIOBUTTO_METHOD }
};

static CLASS_HANDLE radioButtoClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( radioButtoMessages ) / sizeof( radioButtoMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( RADIOBUTTO_CARGO, "RADIOBUTTO" );
      clsAddData( handle, "BITMAPS", RADIOBUTTO_BITMAPS );
      clsAddData( handle, "CARGO", RADIOBUTTO_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( radioButtoMessages[i].kind == RADIOBUTTO_METHOD )
            clsAdd( handle, radioButtoMessages[i].name, radioButtoMessages[i].function );
         else
            clsAddAccess( handle, radioButtoMessages[i].name, radioButtoMessages[i].function );

         if( radioButtoMessages[i].kind == RADIOBUTTO_ASSIGNABLE )
            clsAddAssign( handle, radioButtoMessages[i].name, radioButtoMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( RADIOBUTTO )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = radioButtoClass();
   RadioButtoObject *object;
   RadioButto *radioButto;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) )
      return;

   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "RADIOBUTTO" );
   GTCHECK( ctx, "RADIOBUTTO" );

   radioButto = RadioButtoNew( parni( ctx, 1 ), parni( ctx, 2 ), parc( ctx, 3 ), NULL );
   if( radioButto == NULL )
      return;

   object = ( RadioButtoObject * )gcAllocate( sizeof( RadioButtoObject ), &radioButtoGC );
   object->radioButto = radioButto;
   RadioButtoSetCargo( radioButto, object );
   ItemPutPtrGC( &pointer, object );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "RADIOBUTTO" );
      return;
   }

   ArraySet( ctx->result, RADIOBUTTO_HANDLE, &pointer );
}
