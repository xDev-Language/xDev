/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: checkbox.c
 *
 */

#include "controls.h"

#define CHECKBOX_COLOR "W/N,W+/N,W/N,W+/N"
#define CHECKBOX_STYLE_DEFAULT "[√ ]"

static const int checkboxParts[ 4 ] = { 5, 2, 1, 4 };

struct CheckBox
{
   int           row;
   int           col;
   char         *caption;
   int           capRow;
   int           capCol;
   char         *colorSpec;
   char         *message;
   char         *style;
   xBool         buffer;
   xBool         hasFocus;
   xBool         typeOut;
   CheckBoxBlock fBlock;
   CheckBoxBlock sBlock;
   void         *cargo;
   int           cursor;
};


void CheckBoxFree( CheckBox *checkBox )
{
   if( !checkBox )
      return;

   xfree( checkBox->caption );
   xfree( checkBox->colorSpec );
   xfree( checkBox->message );
   xfree( checkBox->style );
   xfree( checkBox );
}

CheckBox *CheckBoxNew( int row, int col, const char *caption, const CheckBoxInstance *instance )
{
   static const CheckBoxInstance standard;
   CheckBox                     *checkBox;

   if( row == NIL || col == NIL )
      return NULL;

   if( !instance )
      instance = &standard;

   checkBox = xgrabz( sizeof( CheckBox ) );
   checkBox->row = row;
   checkBox->col = col;
   checkBox->caption = xstrdup( IIF( caption, caption, "" ) );
   checkBox->capRow = row;
   checkBox->capCol = col + 3 + 1;
   checkBox->buffer = IIF( instance->buffer, T, F );
   checkBox->message = xstrdup( IIF( instance->message, instance->message, "" ) );
   checkBox->style = xstrdup( IIF( instance->style && classesLength( instance->style ) == 4, instance->style, CHECKBOX_STYLE_DEFAULT ) );
   checkBox->colorSpec = IIF( instance->colorSpec, xstrdup( instance->colorSpec ), classesDefaultColor( CHECKBOX_COLOR, checkboxParts, 4 ) );
   checkBox->fBlock = instance->fBlock;
   checkBox->sBlock = instance->sBlock;
   checkBox->cargo = instance->cargo;

   return checkBox;
}


xBool CheckBoxGetBuffer( const CheckBox *checkBox )
{
   return checkBox ? checkBox->buffer : F;
}

int CheckBoxGetCapCol( const CheckBox *checkBox )
{
   return checkBox ? checkBox->capCol : 0;
}

int CheckBoxGetCapRow( const CheckBox *checkBox )
{
   return checkBox ? checkBox->capRow : 0;
}

const char *CheckBoxGetCaption( const CheckBox *checkBox )
{
   return checkBox ? checkBox->caption : NULL;
}

void *CheckBoxGetCargo( const CheckBox *checkBox )
{
   return checkBox ? checkBox->cargo : NULL;
}

int CheckBoxGetCol( const CheckBox *checkBox )
{
   return checkBox ? checkBox->col : 0;
}

const char *CheckBoxGetColorSpec( const CheckBox *checkBox )
{
   return checkBox ? checkBox->colorSpec : NULL;
}

xBool CheckBoxGetHasFocus( const CheckBox *checkBox )
{
   return checkBox ? checkBox->hasFocus : F;
}

const char *CheckBoxGetMessage( const CheckBox *checkBox )
{
   return checkBox ? checkBox->message : NULL;
}

int CheckBoxGetRow( const CheckBox *checkBox )
{
   return checkBox ? checkBox->row : 0;
}

const char *CheckBoxGetStyle( const CheckBox *checkBox )
{
   return checkBox ? checkBox->style : NULL;
}

xBool CheckBoxGetTypeOut( const CheckBox *checkBox )
{
   ( void )checkBox;

   return F;
}

xBool CheckBoxSetCapCol( CheckBox *checkBox, int capCol )
{
   if( !checkBox )
      return F;

   checkBox->capCol = capCol;

   return T;
}

xBool CheckBoxSetCapRow( CheckBox *checkBox, int capRow )
{
   if( !checkBox )
      return F;

   checkBox->capRow = capRow;

   return T;
}

xBool CheckBoxSetCaption( CheckBox *checkBox, const char *caption )
{
   if( !checkBox )
      return F;

   classesText( &checkBox->caption, caption, "" );

   return T;
}

xBool CheckBoxSetCargo( CheckBox *checkBox, void *cargo )
{
   if( !checkBox )
      return F;

   checkBox->cargo = cargo;

   return T;
}

xBool CheckBoxSetCol( CheckBox *checkBox, int col )
{
   if( !checkBox )
      return F;

   checkBox->col = col;

   return T;
}

xBool CheckBoxSetColorSpec( CheckBox *checkBox, const char *colorSpec )
{
   if( !checkBox )
      return F;

   if( colorSpec )
      classesText( &checkBox->colorSpec, colorSpec, NULL );
   else
   {
      xfree( checkBox->colorSpec );
      checkBox->colorSpec = classesDefaultColor( CHECKBOX_COLOR, checkboxParts, 4 );
   }

   return T;
}

xBool CheckBoxSetFBlock( CheckBox *checkBox, CheckBoxBlock fBlock )
{
   if( !checkBox )
      return F;

   checkBox->fBlock = fBlock;

   return T;
}

xBool CheckBoxSetMessage( CheckBox *checkBox, const char *message )
{
   if( !checkBox )
      return F;

   classesText( &checkBox->message, message, "" );

   return T;
}

xBool CheckBoxSetRow( CheckBox *checkBox, int row )
{
   if( !checkBox )
      return F;

   checkBox->row = row;

   return T;
}

xBool CheckBoxSetSBlock( CheckBox *checkBox, CheckBoxBlock sBlock )
{
   if( !checkBox )
      return F;

   checkBox->sBlock = sBlock;

   return T;
}

xBool CheckBoxSetStyle( CheckBox *checkBox, const char *style )
{
   if( !checkBox || ( style && classesLength( style ) != 4 ) )
      return F;

   classesText( &checkBox->style, style, CHECKBOX_STYLE_DEFAULT );

   return T;
}


xBool CheckBoxDisplay( CheckBox *checkBox )
{
   char mark[ 5 ];
   char left[ 5 ];
   char right[ 5 ];
   char color[ CLRSTR_LEN ];
   char other[ CLRSTR_LEN ];

   if( !checkBox )
      return F;

   classesCharAt( checkBox->style, 0, left );
   classesCharAt( checkBox->style, IIF( checkBox->buffer, 1, 2 ), mark );
   classesCharAt( checkBox->style, 3, right );
   DispBegin();
   classesWrite( checkBox->row, checkBox->col, left, classesColor( checkBox->colorSpec, 3, color, sizeof( color ) ) );
   classesWrite( checkBox->row, checkBox->col + 2, right, color );
   classesWrite( checkBox->row, checkBox->col + 1, mark, classesColor( checkBox->colorSpec, IIF( checkBox->hasFocus, 2, 1 ), other, sizeof( other ) ) );
   if( *checkBox->caption )
   {
      if( checkBox->hasFocus )
         classesDrawCaption( checkBox->capRow, checkBox->capCol, checkBox->caption, classesColor( checkBox->colorSpec, 4, other, sizeof( other ) ), NULL );
      else
         classesDrawCaption( checkBox->capRow, checkBox->capCol, checkBox->caption, color, classesColor( checkBox->colorSpec, 4, other, sizeof( other ) ) );
   }

   SetPos( checkBox->row, checkBox->col + 1 );
   DispEnd();

   return T;
}

int CheckBoxHitTest( CheckBox *checkBox, int row, int col )
{
   if( !checkBox )
      return HTNOWHERE;

   if( row == checkBox->row && col >= checkBox->col && col < checkBox->col + 3 )
      return HTCLIENT;

   if( classesCaptionHit( checkBox->caption, checkBox->capRow, checkBox->capCol, row, col ) )
      return HTCAPTION;

   return HTNOWHERE;
}

xBool CheckBoxKillFocus( CheckBox *checkBox )
{
   if( !checkBox )
      return F;

   if( !checkBox->hasFocus )
      return T;

   checkBox->hasFocus = F;
   if( checkBox->fBlock )
      checkBox->fBlock( checkBox );

   CheckBoxDisplay( checkBox );
   SetCursorShape( checkBox->cursor );

   return T;
}

xBool CheckBoxSelect( CheckBox *checkBox, int newState )
{
   xBool old;

   if( !checkBox )
      return F;

   old = checkBox->buffer;
   checkBox->buffer = IIF( newState == NIL, !checkBox->buffer, newState != F );
   if( old != checkBox->buffer )
   {
      CheckBoxDisplay( checkBox );
      if( checkBox->sBlock )
         checkBox->sBlock( checkBox );
   }

   return T;
}

xBool CheckBoxSetFocus( CheckBox *checkBox )
{
   if( !checkBox )
      return F;

   if( checkBox->hasFocus )
      return T;

   checkBox->cursor = SetCursorShape( SC_NONE );
   checkBox->hasFocus = T;
   CheckBoxDisplay( checkBox );
   if( checkBox->fBlock )
      checkBox->fBlock( checkBox );

   return T;
}

enum
{
   CHECKBOX_HANDLE = 1,
   CHECKBOX_BITMAPS,
   CHECKBOX_CARGO
};

typedef struct
{
   CheckBox *checkBox;
   ITEM fBlock;
   ITEM sBlock;
} CheckBoxObject;

/* ---------------------------------------------------------------------------------------------
   The handle
   --------------------------------------------------------------------------------------------- */

/* The garbage collector releases the C object and the blocks of an object that is no longer reachable */
static void checkBoxRelease( void *cargo )
{
   CheckBoxObject *object = ( CheckBoxObject * )cargo;

   CheckBoxFree( object->checkBox );
   object->checkBox = NULL;
   ItemClear( &object->fBlock );
   ItemClear( &object->sBlock );
}

/* The garbage collector marks the blocks of a reachable object */
static void checkBoxMark( void *cargo )
{
   CheckBoxObject *object = ( CheckBoxObject * )cargo;

   gcMarkItem( &object->fBlock );
   gcMarkItem( &object->sBlock );
}

static const GC_FUNCS checkBoxGC = { checkBoxRelease, checkBoxMark };

/* The handle of self, NULL with error 3000 for an object without one, as an object of a subclass */
static CheckBoxObject *checkBoxSelf( CALL_CTX *ctx )
{
   CheckBoxObject *object = ( CheckBoxObject * )ItemGetPtrGC( ArrayGetItemPtr( ctx->self, CHECKBOX_HANDLE ), &checkBoxGC );

   if( object == NULL || object->checkBox == NULL )
   {
      errorRaiseNamed( ctx->result, 3000, "CHECKBOX" );
      return NULL;
   }

   return object;
}

static void checkBoxFocusBlock( CheckBox *checkBox )
{
   controlEval( &( ( CheckBoxObject * )CheckBoxGetCargo( checkBox ) )->fBlock );
}

/* The C block of sBlock: the state of the check box changed */
static void checkBoxStateBlock( CheckBox *checkBox )
{
   controlEval( &( ( CheckBoxObject * )CheckBoxGetCargo( checkBox ) )->sBlock );
}

/* ---------------------------------------------------------------------------------------------
   Instance variables
   --------------------------------------------------------------------------------------------- */

FUNC_STATIC( CHECKBOX_BUFFER )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, CheckBoxGetBuffer( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_CAPCOL )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CHECKBOX:CAPCOL" );
      CheckBoxSetCapCol( object->checkBox, parni( ctx, 1 ) );
   }

   retni( ctx, CheckBoxGetCapCol( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_CAPROW )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CHECKBOX:CAPROW" );
      CheckBoxSetCapRow( object->checkBox, parni( ctx, 1 ) );
   }

   retni( ctx, CheckBoxGetCapRow( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_CAPTION )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHECKBOX:CAPTION" );
      CheckBoxSetCaption( object->checkBox, parc( ctx, 1 ) );
   }

   retc( ctx, CheckBoxGetCaption( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_COL )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CHECKBOX:COL" );
      CheckBoxSetCol( object->checkBox, parni( ctx, 1 ) );
   }

   retni( ctx, CheckBoxGetCol( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_COLORSPEC )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "CHECKBOX:COLORSPEC" );
      GTCHECK( ctx, "CHECKBOX:COLORSPEC" );
      CheckBoxSetColorSpec( object->checkBox, parc( ctx, 1 ) );
   }

   retc( ctx, CheckBoxGetColorSpec( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_FBLOCK )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "CHECKBOX:FBLOCK" );
      ItemCopy( &object->fBlock, paritem( ctx, 1 ) );
      CheckBoxSetFBlock( object->checkBox, IIF( ARG_ISBLOCK( ctx, 1 ), checkBoxFocusBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->fBlock );
}

FUNC_STATIC( CHECKBOX_HASFOCUS )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, CheckBoxGetHasFocus( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_MESSAGE )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "CHECKBOX:MESSAGE" );
      CheckBoxSetMessage( object->checkBox, parc( ctx, 1 ) );
   }

   retc( ctx, CheckBoxGetMessage( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_ROW )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "CHECKBOX:ROW" );
      CheckBoxSetRow( object->checkBox, parni( ctx, 1 ) );
   }

   retni( ctx, CheckBoxGetRow( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_SBLOCK )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "CHECKBOX:SBLOCK" );
      ItemCopy( &object->sBlock, paritem( ctx, 1 ) );
      CheckBoxSetSBlock( object->checkBox, IIF( ARG_ISBLOCK( ctx, 1 ), checkBoxStateBlock, NULL ) );
   }

   ItemCopy( ctx->result, &object->sBlock );
}

FUNC_STATIC( CHECKBOX_STYLE )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) && CheckBoxSetStyle( object->checkBox, parc( ctx, 1 ) ), "CHECKBOX:STYLE" );
   }

   retc( ctx, CheckBoxGetStyle( object->checkBox ) );
}

FUNC_STATIC( CHECKBOX_TYPEOUT )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   retl( ctx, CheckBoxGetTypeOut( object->checkBox ) );
}


FUNC_STATIC( CHECKBOX_DISPLAY )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "CHECKBOX:DISPLAY" );
   CheckBoxDisplay( object->checkBox );
   ItemCopy( ctx->result, ctx->self );
}

// Indicates position of mouse cursor relative to check box: HTNOWHERE, HTCAPTION or HTCLIENT
// oCheckBox:hitTest( nMouseRow, nMouseCol ) --> nHitStatus
FUNC_STATIC( CHECKBOX_HITTEST )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) && ARG_ISNUM( ctx, 2 ), "CHECKBOX:HITTEST" );
   retni( ctx, CheckBoxHitTest( object->checkBox, parni( ctx, 1 ), parni( ctx, 2 ) ) );
}

// Takes input focus away from the CheckBox object
// oCheckBox:killFocus() --> self
FUNC_STATIC( CHECKBOX_KILLFOCUS )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "CHECKBOX:KILLFOCUS" );
   CheckBoxKillFocus( object->checkBox );
   ItemCopy( ctx->result, ctx->self );
}

// Determines whether check box should be checked; without lNewState the state toggles
// oCheckBox:select( [lNewState] ) --> self
FUNC_STATIC( CHECKBOX_SELECT )
{
   CheckBoxObject *object = checkBoxSelf( ctx );
   int state = NIL;

   if( object == NULL )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISLOG( ctx, 1 ), "CHECKBOX:SELECT" );
   GTCHECK( ctx, "CHECKBOX:SELECT" );
   if( ARG_ISLOG( ctx, 1 ) )
      state = parl( ctx, 1 ) != 0;

   CheckBoxSelect( object->checkBox, state );
   ItemCopy( ctx->result, ctx->self );
}

// Gives input focus to the CheckBox object
// oCheckBox:setFocus() --> self
FUNC_STATIC( CHECKBOX_SETFOCUS )
{
   CheckBoxObject *object = checkBoxSelf( ctx );

   if( object == NULL )
      return;

   GTCHECK( ctx, "CHECKBOX:SETFOCUS" );
   CheckBoxSetFocus( object->checkBox );
   ItemCopy( ctx->result, ctx->self );
}

/* ---------------------------------------------------------------------------------------------
   CheckBox class
   --------------------------------------------------------------------------------------------- */

enum
{
   CHECKBOX_METHOD,
   CHECKBOX_READONLY,
   CHECKBOX_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} checkBoxMessages[] = {
   { "BUFFER",    FUNCNAME( CHECKBOX_BUFFER ),      CHECKBOX_READONLY },
   { "CAPCOL",    FUNCNAME( CHECKBOX_CAPCOL ),      CHECKBOX_ASSIGNABLE },
   { "CAPROW",    FUNCNAME( CHECKBOX_CAPROW ),      CHECKBOX_ASSIGNABLE },
   { "CAPTION",   FUNCNAME( CHECKBOX_CAPTION ),     CHECKBOX_ASSIGNABLE },
   { "COL",       FUNCNAME( CHECKBOX_COL ),         CHECKBOX_ASSIGNABLE },
   { "COLORSPEC", FUNCNAME( CHECKBOX_COLORSPEC ),   CHECKBOX_ASSIGNABLE },
   { "FBLOCK",    FUNCNAME( CHECKBOX_FBLOCK ),      CHECKBOX_ASSIGNABLE },
   { "HASFOCUS",  FUNCNAME( CHECKBOX_HASFOCUS ),    CHECKBOX_READONLY },
   { "MESSAGE",   FUNCNAME( CHECKBOX_MESSAGE ),     CHECKBOX_ASSIGNABLE },
   { "ROW",       FUNCNAME( CHECKBOX_ROW ),         CHECKBOX_ASSIGNABLE },
   { "SBLOCK",    FUNCNAME( CHECKBOX_SBLOCK ),      CHECKBOX_ASSIGNABLE },
   { "STYLE",     FUNCNAME( CHECKBOX_STYLE ),       CHECKBOX_ASSIGNABLE },
   { "TYPEOUT",   FUNCNAME( CHECKBOX_TYPEOUT ),     CHECKBOX_READONLY },
   { "DISPLAY",   FUNCNAME( CHECKBOX_DISPLAY ),     CHECKBOX_METHOD },
   { "HITTEST",   FUNCNAME( CHECKBOX_HITTEST ),     CHECKBOX_METHOD },
   { "KILLFOCUS", FUNCNAME( CHECKBOX_KILLFOCUS ),   CHECKBOX_METHOD },
   { "SELECT",    FUNCNAME( CHECKBOX_SELECT ),      CHECKBOX_METHOD },
   { "SETFOCUS",  FUNCNAME( CHECKBOX_SETFOCUS ),    CHECKBOX_METHOD }
};

/* The class handle of CheckBox, created on the first call, 0 when the class cannot be created */
static CLASS_HANDLE checkBoxClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( checkBoxMessages ) / sizeof( checkBoxMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( CHECKBOX_CARGO, "CHECKBOX" );
      clsAddData( handle, "BITMAPS", CHECKBOX_BITMAPS );
      clsAddData( handle, "CARGO", CHECKBOX_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( checkBoxMessages[i].kind == CHECKBOX_METHOD )
            clsAdd( handle, checkBoxMessages[i].name, checkBoxMessages[i].function );
         else
            clsAddAccess( handle, checkBoxMessages[i].name, checkBoxMessages[i].function );

         if( checkBoxMessages[i].kind == CHECKBOX_ASSIGNABLE )
            clsAddAssign( handle, checkBoxMessages[i].name, checkBoxMessages[i].function );
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( CHECKBOX )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = checkBoxClass();
   CheckBoxObject *object;
   CheckBox *checkBox;

   ret( ctx );
   if( handle == 0 || !ARG_ISNUM( ctx, 1 ) || !ARG_ISNUM( ctx, 2 ) )
      return;

   ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISCHAR( ctx, 3 ), "CHECKBOX" );
   GTCHECK( ctx, "CHECKBOX" );

   checkBox = CheckBoxNew( parni( ctx, 1 ), parni( ctx, 2 ), parc( ctx, 3 ), NULL );
   if( checkBox == NULL )
      return;

   object = ( CheckBoxObject * )gcAllocate( sizeof( CheckBoxObject ), &checkBoxGC );
   object->checkBox = checkBox;
   CheckBoxSetCargo( checkBox, object );
   ItemPutPtrGC( &pointer, object );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "CHECKBOX" );
      return;
   }

   ArraySet( ctx->result, CHECKBOX_HANDLE, &pointer );
}
