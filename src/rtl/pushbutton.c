/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: pushbutton.c
 *
 */

#include "controls.h"

#define PUSHBUTTON_COLOR "W/N,N/W,W+/N,W+/N"
#define PUSHBUTTON_STYLE_DEFAULT "<>"

static const int pushbuttonParts[ 4 ] = { 5, 2, 2, 4 };

/* The PushButton object: only this file sees its fields */
struct PushButton
{
   int             row;
   int             col;
   char           *caption;
   char           *colorSpec;   /* unselected, enhanced, pushed, accelerator */
   char           *message;
   char           *style;       /* "": the caption only, 2 characters: the delimiters
                                   8 characters: a box of 3 rows */
   xBool           buffer;      /* T: being pushed */
   xBool           hasFocus;
   xBool           typeOut;     /* always F */
   PushButtonBlock fBlock;      /* called when the focus changes */
   PushButtonBlock sBlock;      /* called when the button is pushed */
   void           *cargo;
   int             cursor;
};

/* ---------------------------------------------------------------------------------------------
   PushButton: creating and freeing
   --------------------------------------------------------------------------------------------- */

// T when the style has 0, 2 or 8 characters
static xBool pushbuttonStyleValid( const char *style )
{
   int length = classesLength( style );

   return IIF( length == 0 || length == 2 || length == 8, T, F );
}

// Release a PushButton object and its texts
void PushButtonFree( PushButton *pushButton )
{
   if( !pushButton )
      return;

   xfree( pushButton->caption );
   xfree( pushButton->colorSpec );
   xfree( pushButton->message );
   xfree( pushButton->style );
   xfree( pushButton );
}

// Create a new PushButton object at row, col with the caption; instance NULL, or its NULL texts
// and blocks, keep the defaults (the caption between "<" and ">"; a style not of 0, 2 or 8
// characters gives the default style); NULL when row or col is NIL
PushButton *PushButtonNew( int row, int col, const char *caption, const PushButtonInstance *instance )
{
   static const PushButtonInstance standard;
   PushButton                     *pushButton;

   if( row == NIL || col == NIL )
      return NULL;

   if( !instance )
      instance = &standard;

   pushButton = xgrabz( sizeof( PushButton ) );
   pushButton->row = row;
   pushButton->col = col;
   pushButton->caption = xstrdup( IIF( caption, caption, "" ) );
   pushButton->message = xstrdup( IIF( instance->message, instance->message, "" ) );
   pushButton->style = xstrdup( IIF( instance->style && pushbuttonStyleValid( instance->style ), instance->style, PUSHBUTTON_STYLE_DEFAULT ) );
   pushButton->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( PUSHBUTTON_COLOR, pushbuttonParts, 4 ) );
   pushButton->fBlock = instance->fBlock;
   pushButton->sBlock = instance->sBlock;
   pushButton->cargo = instance->cargo;

   return pushButton;
}

/* ---------------------------------------------------------------------------------------------
   PushButton: instance variables
   --------------------------------------------------------------------------------------------- */

xBool PushButtonGetBuffer( const PushButton *pushButton )
{
   return pushButton ? pushButton->buffer : F;
}

// The caption of the push button; '&' marks the accelerator key
const char *PushButtonGetCaption( const PushButton *pushButton )
{
   return pushButton ? pushButton->caption : NULL;
}

// The cargo of the push button, a slot of the program
void *PushButtonGetCargo( const PushButton *pushButton )
{
   return pushButton ? pushButton->cargo : NULL;
}

// The screen column of the push button; 0 with no push button
int PushButtonGetCol( const PushButton *pushButton )
{
   return pushButton ? pushButton->col : 0;
}

// The colors of the push button: unselected, enhanced, pushed, accelerator
const char *PushButtonGetColorSpec( const PushButton *pushButton )
{
   return pushButton ? pushButton->colorSpec : NULL;
}

// T when the push button has the input focus
xBool PushButtonGetHasFocus( const PushButton *pushButton )
{
   return pushButton ? pushButton->hasFocus : F;
}

// The text shown on the message row of READ while the push button has the focus
const char *PushButtonGetMessage( const PushButton *pushButton )
{
   return pushButton ? pushButton->message : NULL;
}

// The screen row of the push button; 0 with no push button
int PushButtonGetRow( const PushButton *pushButton )
{
   return pushButton ? pushButton->row : 0;
}

// The delimiters of the push button: "" none, 2 characters left and right, 8 characters a box
const char *PushButtonGetStyle( const PushButton *pushButton )
{
   return pushButton ? pushButton->style : NULL;
}

// Always F; kept for the READ, as in xBase
xBool PushButtonGetTypeOut( const PushButton *pushButton )
{
   ( void )pushButton;

   return F;
}

xBool PushButtonSetCaption( PushButton *pushButton, const char *caption )
{
   if( !pushButton )
      return F;

   classesText( &pushButton->caption, caption, "" );

   return T;
}

xBool PushButtonSetCargo( PushButton *pushButton, void *cargo )
{
   if( !pushButton )
      return F;

   pushButton->cargo = cargo;

   return T;
}

xBool PushButtonSetCol( PushButton *pushButton, int col )
{
   if( !pushButton )
      return F;

   pushButton->col = col;

   return T;
}

xBool PushButtonSetColorSpec( PushButton *pushButton, const char *colorSpec )
{
   if( !pushButton )
      return F;

   if( colorSpec )
      classesText( &pushButton->colorSpec, colorSpec, NULL );
   else
   {
      xfree( pushButton->colorSpec );
      pushButton->colorSpec = classesDefaultColor( PUSHBUTTON_COLOR, pushbuttonParts, 4 );
   }

   return T;
}

xBool PushButtonSetFBlock( PushButton *pushButton, PushButtonBlock fBlock )
{
   if( !pushButton )
      return F;

   pushButton->fBlock = fBlock;

   return T;
}

xBool PushButtonSetMessage( PushButton *pushButton, const char *message )
{
   if( !pushButton )
      return F;

   classesText( &pushButton->message, message, "" );

   return T;
}

xBool PushButtonSetRow( PushButton *pushButton, int row )
{
   if( !pushButton )
      return F;

   pushButton->row = row;

   return T;
}

xBool PushButtonSetSBlock( PushButton *pushButton, PushButtonBlock sBlock )
{
   if( !pushButton )
      return F;

   pushButton->sBlock = sBlock;

   return T;
}

xBool PushButtonSetStyle( PushButton *pushButton, const char *style )
{
   if( !pushButton || ( style && !pushbuttonStyleValid( style ) ) )
      return F;

   classesText( &pushButton->style, style, PUSHBUTTON_STYLE_DEFAULT );

   return T;
}


static int pushbuttonWidth( const PushButton *pushButton )
{
   return classesCaptionLength( pushButton->caption ) + IIF( *pushButton->style, 2, 0 );
}

// Wait until the key that pushed the button is released: a held Space key repeats, so the repeats
// are swallowed until no Space comes for a moment; the left mouse button is waited for until it
// goes up. Another key stops the wait and stays in the keyboard buffer.
static void pushbuttonWaitRelease( int key )
{
   double wait = 0.4;
   int    next;

   if( key == K_SPACE )
   {
      while( ( next = Inkey( wait, INKEY_KEYBOARD ) ) == K_SPACE )
         wait = 0.1;

      if( next != 0 )
         inkeyIns( next );
   }
   else if( key == K_LBUTTONDOWN || key == K_LDBLCLK )
   {
      while( MLeftDown() )
      {
         next = Inkey( 0.05, INKEY_ALL );
         if( next == K_LBUTTONUP )
            break;

         if( next != 0 && ( next < K_MOUSEMOVE || next > K_MWBACKWARD ) )
         {
            inkeyIns( next );
            break;
         }
      }
   }
}

xBool PushButtonDisplay( PushButton *pushButton )
{
   char color[ CLRSTR_LEN ];
   char accel[ CLRSTR_LEN ];
   char left[ 5 ];
   char right[ 5 ];
   int  styleLength;
   int  width;
   int  row;
   int  col;

   if( !pushButton )
      return F;

   classesColor( pushButton->colorSpec, IIF( pushButton->buffer, 3, IIF( pushButton->hasFocus, 2, 1 ) ), color, sizeof( color ) );
   classesColor( pushButton->colorSpec, 4, accel, sizeof( accel ) );
   styleLength = classesLength( pushButton->style );
   width = pushbuttonWidth( pushButton );
   row = pushButton->row;
   col = pushButton->col;

   DispBegin();
   if( styleLength == 2 )
   {
      classesCharAt( pushButton->style, 0, left );
      classesCharAt( pushButton->style, 1, right );
      classesWrite( row, col, left, color );
      classesWrite( row, col + width - 1, right, color );
      ++col;
   }
   else if( styleLength == 8 )
   {
      DispBox( row, col, row + 2, col + width - 1, pushButton->style, color );
      ++row;
      ++col;
   }

   if( *pushButton->caption )
      classesDrawCaption( row, col, pushButton->caption, color, accel );

   SetPos( row, col );
   DispEnd();

   return T;
}

int PushButtonHitTest( PushButton *pushButton, int row, int col )
{
   int width;
   int bottom;
   int right;

   if( !pushButton )
      return HTNOWHERE;

   width = pushbuttonWidth( pushButton );
   right = pushButton->col + width - 1;
   bottom = pushButton->row + IIF( classesLength( pushButton->style ) == 8, 2, 0 );
   if( width == 0 || row < pushButton->row || row > bottom || col < pushButton->col || col > right )
      return HTNOWHERE;

   if( bottom > pushButton->row )
   {
      int hit = classesFrameHit( pushButton->row, pushButton->col, bottom, right, row, col );

      if( hit != HTNOWHERE )
         return hit;
   }

   return HTCLIENT;
}

xBool PushButtonKillFocus( PushButton *pushButton )
{
   if( !pushButton )
      return F;

   if( !pushButton->hasFocus )
      return T;

   pushButton->hasFocus = F;
   if( pushButton->fBlock )
      pushButton->fBlock( pushButton );

   PushButtonDisplay( pushButton );
   SetCursorShape( pushButton->cursor );

   return T;
}

xBool PushButtonSelect( PushButton *pushButton, int key )
{
   if( !pushButton )
      return F;

   if( !pushButton->hasFocus )
      return T;

   pushButton->buffer = T;
   PushButtonDisplay( pushButton );
   if( key != NIL )
      pushbuttonWaitRelease( key );

   if( pushButton->sBlock )
      pushButton->sBlock( pushButton );

   pushButton->buffer = F;
   PushButtonDisplay( pushButton );

   return T;
}

xBool PushButtonSetFocus( PushButton *pushButton )
{
   if( !pushButton )
      return F;

   if( pushButton->hasFocus )
      return T;

   pushButton->cursor = SetCursorShape( SC_NONE );
   pushButton->hasFocus = T;
   PushButtonDisplay( pushButton );
   if( pushButton->fBlock )
      pushButton->fBlock( pushButton );

   return T;
}

enum
{
   PUSHBUTTON_HANDLE = 1,
   PUSHBUTTON_BITMAP,
   PUSHBUTTON_BMPXOFF,
   PUSHBUTTON_BMPYOFF,
   PUSHBUTTON_CAPXOFF,
   PUSHBUTTON_CAPYOFF,
   PUSHBUTTON_CARGO,
   PUSHBUTTON_SIZEX,
   PUSHBUTTON_SIZEY
};

typedef struct
{
   PushButton *pushButton;
   ITEM fBlock;
   ITEM sBlock;
} PushButtonObject;


static void pushButtonRelease( void *cargo )
{
   PushButtonObject *object = ( PushButtonObject * )cargo;

   PushButtonFree( object->pushButton );
   object->pushButton = NULL;
   ItemClear( &object->fBlock );
   ItemClear( &object->sBlock );
}

static void pushButtonMark( void *cargo )
{
   PushButtonObject *object = ( PushButtonObject * )cargo;

   gcMarkItem( &object->fBlock );
   gcMarkItem( &object->sBlock );
}

static const GC_FUNCS pushButtonGC = { pushButtonRelease, pushButtonMark };

static PushButtonObject *pushButtonSelf( CALL_CTX *ctx )
{
   PushButtonObject *object = ( PushButtonObject * )ItemGetPtrGC( ArrayGetItemPtr( ctx->self, PUSHBUTTON_HANDLE ), &pushButtonGC );

   if( object == NULL || object->pushButton == NULL )
   {
      errorRaiseNamed( ctx->result, 3000, "PUSHBUTTON" );
      return NULL;
   }

   return object;
}

static void pushButtonFocusBlock( PushButton *pushButton )
{
   controlEval( &( ( PushButtonObject * )PushButtonGetCargo( pushButton ) )->fBlock );
}

static void pushButtonStateBlock( PushButton *pushButton )
{
   controlEval( &( ( PushButtonObject * )PushButtonGetCargo( pushButton ) )->sBlock );
}


FUNC_STATIC( PUSHBUTTON_BUFFER )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, PushButtonGetBuffer( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_CAPTION )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "PUSHBUTTON:CAPTION" );
      PushButtonSetCaption( object->pushButton, parc( ctx, 1 ) );
   }

   retc( ctx, PushButtonGetCaption( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_COL )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "PUSHBUTTON:COL" );
      PushButtonSetCol( object->pushButton, parni( ctx, 1 ) );
   }

   retni( ctx, PushButtonGetCol( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_COLORSPEC )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "PUSHBUTTON:COLORSPEC" );
      GTCHECK( ctx, "PUSHBUTTON:COLORSPEC" );
      PushButtonSetColorSpec( object->pushButton, parc( ctx, 1 ) );
   }

   retc( ctx, PushButtonGetColorSpec( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_FBLOCK )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "PUSHBUTTON:FBLOCK" );
      ItemCopy( &object->fBlock, paritem( ctx, 1 ) );
      PushButtonSetFBlock( object->pushButton, IIF( ARG_ISBLOCK( ctx, 1 ), pushButtonFocusBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->fBlock );
}

FUNC_STATIC( PUSHBUTTON_HASFOCUS )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, PushButtonGetHasFocus( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_MESSAGE )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "PUSHBUTTON:MESSAGE" );
      PushButtonSetMessage( object->pushButton, parc( ctx, 1 ) );
   }

   retc( ctx, PushButtonGetMessage( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_ROW )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "PUSHBUTTON:ROW" );
      PushButtonSetRow( object->pushButton, parni( ctx, 1 ) );
   }

   retni( ctx, PushButtonGetRow( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_SBLOCK )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "PUSHBUTTON:SBLOCK" );
      ItemCopy( &object->sBlock, paritem( ctx, 1 ) );
      PushButtonSetSBlock( object->pushButton, IIF( ARG_ISBLOCK( ctx, 1 ), pushButtonStateBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->sBlock );
}

FUNC_STATIC( PUSHBUTTON_STYLE )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && PushButtonSetStyle( object->pushButton, parc( ctx, 1 ) ), "PUSHBUTTON:STYLE" );
   }

   retc( ctx, PushButtonGetStyle( object->pushButton ) );
}

FUNC_STATIC( PUSHBUTTON_TYPEOUT )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, PushButtonGetTypeOut( object->pushButton ) );
}


FUNC_STATIC( PUSHBUTTON_DISPLAY )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "PUSHBUTTON:DISPLAY" );
   PushButtonDisplay( object->pushButton );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( PUSHBUTTON_HITTEST )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "PUSHBUTTON:HITTEST" );
   retni( ctx, PushButtonHitTest( object->pushButton, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

FUNC_STATIC( PUSHBUTTON_KILLFOCUS )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "PUSHBUTTON:KILLFOCUS" );
   PushButtonKillFocus( object->pushButton );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( PUSHBUTTON_SELECT )
{
   PushButtonObject *object = pushButtonSelf( ctx );
   int key = NIL;

   if( object == NULL )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISNUM( ctx, 1 ), "PUSHBUTTON:SELECT" );
   GTCHECK( ctx, "PUSHBUTTON:SELECT" );
   if( ARG_ISNUM( ctx, 1 ) )
      key = parni( ctx, 1 );

   PushButtonSelect( object->pushButton, key );
   ItemCopy( ctx->result, ctx->self );
}

FUNC_STATIC( PUSHBUTTON_SETFOCUS )
{
   PushButtonObject *object = pushButtonSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "PUSHBUTTON:SETFOCUS" );
   PushButtonSetFocus( object->pushButton );
   ItemCopy( ctx->result, ctx->self );
}


enum
{
   PUSHBUTTON_METHOD,
   PUSHBUTTON_READONLY,
   PUSHBUTTON_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} pushButtonMessages[] = {
   { "BUFFER", FUNCNAME( PUSHBUTTON_BUFFER ), PUSHBUTTON_READONLY },
   { "CAPTION", FUNCNAME( PUSHBUTTON_CAPTION ), PUSHBUTTON_ASSIGNABLE },
   { "COL", FUNCNAME( PUSHBUTTON_COL ), PUSHBUTTON_ASSIGNABLE },
   { "COLORSPEC", FUNCNAME( PUSHBUTTON_COLORSPEC ), PUSHBUTTON_ASSIGNABLE },
   { "FBLOCK", FUNCNAME( PUSHBUTTON_FBLOCK ), PUSHBUTTON_ASSIGNABLE },
   { "HASFOCUS", FUNCNAME( PUSHBUTTON_HASFOCUS ), PUSHBUTTON_READONLY },
   { "MESSAGE", FUNCNAME( PUSHBUTTON_MESSAGE ), PUSHBUTTON_ASSIGNABLE },
   { "ROW", FUNCNAME( PUSHBUTTON_ROW ), PUSHBUTTON_ASSIGNABLE },
   { "SBLOCK", FUNCNAME( PUSHBUTTON_SBLOCK ), PUSHBUTTON_ASSIGNABLE },
   { "STYLE", FUNCNAME( PUSHBUTTON_STYLE ), PUSHBUTTON_ASSIGNABLE },
   { "TYPEOUT", FUNCNAME( PUSHBUTTON_TYPEOUT ), PUSHBUTTON_READONLY },
   { "DISPLAY", FUNCNAME( PUSHBUTTON_DISPLAY ), PUSHBUTTON_METHOD },
   { "HITTEST", FUNCNAME( PUSHBUTTON_HITTEST ), PUSHBUTTON_METHOD },
   { "KILLFOCUS", FUNCNAME( PUSHBUTTON_KILLFOCUS ), PUSHBUTTON_METHOD },
   { "SELECT", FUNCNAME( PUSHBUTTON_SELECT ), PUSHBUTTON_METHOD },
   { "SETFOCUS", FUNCNAME( PUSHBUTTON_SETFOCUS ), PUSHBUTTON_METHOD }
};

static CLASS_HANDLE pushButtonClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( pushButtonMessages ) / sizeof( pushButtonMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( PUSHBUTTON_SIZEY, "PUSHBUTTON" );
      clsAddData( handle, "BITMAP", PUSHBUTTON_BITMAP );
      clsAddData( handle, "BMPXOFF", PUSHBUTTON_BMPXOFF );
      clsAddData( handle, "BMPYOFF", PUSHBUTTON_BMPYOFF );
      clsAddData( handle, "CAPXOFF", PUSHBUTTON_CAPXOFF );
      clsAddData( handle, "CAPYOFF", PUSHBUTTON_CAPYOFF );
      clsAddData( handle, "CARGO", PUSHBUTTON_CARGO );
      clsAddData( handle, "SIZEX", PUSHBUTTON_SIZEX );
      clsAddData( handle, "SIZEY", PUSHBUTTON_SIZEY );
      for( i = 0; i < count; ++i )
      {
         if( pushButtonMessages[i].kind == PUSHBUTTON_METHOD )
            clsAdd( handle, pushButtonMessages[i].name, pushButtonMessages[i].function );
         else
            clsAddAccess( handle, pushButtonMessages[i].name, pushButtonMessages[i].function );

         if( pushButtonMessages[i].kind == PUSHBUTTON_ASSIGNABLE )
            clsAddAssign( handle, pushButtonMessages[i].name, pushButtonMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( PUSHBUTTON )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = pushButtonClass();
   PushButtonObject *object;
   PushButton *pushButton;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) )
      return;

   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "PUSHBUTTON" );
   GTCHECK( ctx, "PUSHBUTTON" );

   pushButton = PushButtonNew( parni( ctx, 1 ), parni( ctx, 2 ), parc( ctx, 3 ), NULL );
   if( pushButton == NULL )
      return;

   object = ( PushButtonObject * )gcAllocate( sizeof( PushButtonObject ), &pushButtonGC );
   object->pushButton = pushButton;
   PushButtonSetCargo( pushButton, object );
   ItemPutPtrGC( &pointer, object );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "PUSHBUTTON" );
      return;
   }

   ArraySet( ctx->result, PUSHBUTTON_HANDLE, &pointer );
}
