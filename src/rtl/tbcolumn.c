/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: tbcolumn.c
 *
 */

#include "controls.h"

// Release a TBColumn object and its texts; a column added to a TBrowse is released by TBrowseFree()
void TBColumnFree( TBColumn *column )
{
   if( !column )
      return;

   xfree( column->heading );
   xfree( column->footing );
   xfree( column->colSep );
   xfree( column->headSep );
   xfree( column->footSep );
   xfree( column->styles );
   xfree( column );
}

// Create a new TBColumn object, the block gives the formatted value
TBColumn *TBColumnNew( const char *heading, TBColumnBlock block )
{
   static const int colors[ 4 ] = { 1, 2, 1, 1 };
   TBColumn        *column = xgrabz( sizeof( TBColumn ) );

   column->block = block;
   column->type = 'C';
   column->heading = xstrdup( heading );
   column->footing = xstrdup( "" );
   column->width = NIL;
   memcpy( column->defColor, colors, sizeof( colors ) );

   return column;
}

/* ---------------------------------------------------------------------------------------------
   TBColumn: instance variables
   --------------------------------------------------------------------------------------------- */

static void tbcolumnText( char **field, const char *text, const char *standard )
{
   const char *source = IIF( text, text, standard );
   char       *copy = source ? xstrdup( source ) : NULL;

   xfree( *field );
   *field = copy;
}

// The cargo of the column, the data of its block; NULL with no column
void *TBColumnGetCargo( const TBColumn *column )
{
   return IIF( column, column->cargo, NULL );
}

// The separator of the column; NULL: the one of the TBrowse
const char *TBColumnGetColSep( const TBColumn *column )
{
   return IIF( column, column->colSep, NULL );
}

// The four default colors of the column, the numbers of the pairs in the colorSpec of the
// TBrowse, into colors; F with no column
xBool TBColumnGetDefColor( const TBColumn *column, int colors[ 4 ] )
{
   if( !column || !colors )
      return F;

   memcpy( colors, column->defColor, sizeof( column->defColor ) );

   return T;
}

const char *TBColumnGetFooting( const TBColumn *column )
{
   return IIF( column, column->footing, NULL );
}

// The footing separator of the column; NULL: the one of the TBrowse
const char *TBColumnGetFootSep( const TBColumn *column )
{
   return IIF( column, column->footSep, NULL );
}

// The heading of the column; NULL with no column
const char *TBColumnGetHeading( const TBColumn *column )
{
   return IIF( column, column->heading, NULL );
}

// The heading separator of the column; NULL: the one of the TBrowse
const char *TBColumnGetHeadSep( const TBColumn *column )
{
   return IIF( column, column->headSep, NULL );
}

// The width of the column; NIL: from the heading, footing and values; NIL with no column
int TBColumnGetWidth( const TBColumn *column )
{
   return IIF( column, column->width, NIL );
}

xBool TBColumnSetCargo( TBColumn *column, void *cargo )
{
   if( !column )
      return F;

   column->cargo = cargo;

   return T;
}

xBool TBColumnSetColorBlock( TBColumn *column, TBColumnColorBlock block )
{
   if( !column )
      return F;

   column->colorBlock = block;

   return T;
}

xBool TBColumnSetColSep( TBColumn *column, const char *colSep )
{
   if( !column )
      return F;

   tbcolumnText( &column->colSep, colSep, NULL );

   return T;
}

xBool TBColumnSetDefColor( TBColumn *column, const int colors[ 4 ] )
{
   if( !column || !colors )
      return F;

   memcpy( column->defColor, colors, sizeof( column->defColor ) );

   return T;
}

xBool TBColumnSetFooting( TBColumn *column, const char *footing )
{
   if( !column )
      return F;

   tbcolumnText( &column->footing, footing, "" );

   return T;
}

xBool TBColumnSetFootSep( TBColumn *column, const char *footSep )
{
   if( !column )
      return F;

   tbcolumnText( &column->footSep, footSep, NULL );

   return T;
}

xBool TBColumnSetHeading( TBColumn *column, const char *heading )
{
   if( !column )
      return F;

   tbcolumnText( &column->heading, heading, "" );

   return T;
}

xBool TBColumnSetHeadSep( TBColumn *column, const char *headSep )
{
   if( !column )
      return F;

   tbcolumnText( &column->headSep, headSep, NULL );

   return T;
}

xBool TBColumnSetWidth( TBColumn *column, int width )
{
   if( !column )
      return F;

   column->width = width;

   return T;
}


xBool TBColumnSetStyle( TBColumn *column, int style, int setting )
{
   if( !column || style < 1 || style > 4096 )
      return F;

   if( style > column->styleCount && setting == NIL )
      return F;

   if( style > column->styleCount )
   {
      column->styles = xrealloc( column->styles, ( size_t )style * sizeof( xBool ) );

      for( int i = column->styleCount; i < style; ++i )
         column->styles[ i ] = F;

      column->styleCount = style;
   }

   if( setting != NIL )
      column->styles[ style - 1 ] = IIF( setting, T, F );

   return column->styles[ style - 1 ];
}

enum
{
   TBCOLUMN_HANDLE = 1,
   TBCOLUMN_CARGO
};


void tbColumnGiveBack( TBColumn *column )
{
   TBColumnObject *object;

   if( column == NULL )
      return;

   object = ( TBColumnObject * )TBColumnGetCargo( column );
   if( object != NULL )
      object->owned = 0;
   else
      TBColumnFree( column );
}

static void tbColumnRelease( void *cargo )
{
   TBColumnObject *object = ( TBColumnObject * )cargo;

   if( object->owned )
      TBColumnSetCargo( object->column, NULL );
   else
      TBColumnFree( object->column );

   object->column = NULL;
   ItemClear( &object->block );
   ItemClear( &object->colorBlock );
   ItemClear( &object->preBlock );
   ItemClear( &object->postBlock );
   ItemClear( &object->picture );
   ItemClear( &object->value );
   ItemClear( &object->text );
}

static void tbColumnMark( void *cargo )
{
   TBColumnObject *object = ( TBColumnObject * )cargo;

   gcMarkItem( &object->block );
   gcMarkItem( &object->colorBlock );
   gcMarkItem( &object->preBlock );
   gcMarkItem( &object->postBlock );
   gcMarkItem( &object->picture );
   gcMarkItem( &object->value );
   gcMarkItem( &object->text );
}

static const GC_FUNCS tbColumnGC = { tbColumnRelease, tbColumnMark };

TBColumnObject *tbColumnObject( const ITEM *object )
{
   TBColumnObject *handle = NULL;

   if( object != NULL && IS_ARRAY( object ) )
      handle = ( TBColumnObject * )ItemGetPtrGC( ArrayGetItemPtr( object, TBCOLUMN_HANDLE ), &tbColumnGC );

   if( handle == NULL || handle->column == NULL )
      return NULL;

   return handle;
}

static TBColumnObject *tbColumnSelf( CALL_CTX *ctx )
{
   TBColumnObject *object = tbColumnObject( ctx->self );

   if( object == NULL )
      errorRaiseNamed( ctx->result, 3000, "TBCOLUMN" );

   return object;
}

static const char *tbColumnBlock( TBColumn *column )
{
   TBColumnObject *object = ( TBColumnObject * )TBColumnGetCargo( column );
   const char *picture = "";

   if( object == NULL )
      return "";

   controlEvalInto( &object->block, &object->value, 0, NULL );
   if( IS_NUMERIC( &object->value ) )
      column->type = 'N';
   else if( IS_LOGICAL( &object->value ) )
      column->type = 'L';
   else if( IS_DATE( &object->value ) )
      column->type = 'D';
   else
      column->type = 'C';

   if( column->type == 'C' && !IS_STRING( &object->value ) )
      return "";

   if( IS_STRING( &object->picture ) )
      picture = ItemGetCPtr( &object->picture );

   transform( &object->text, &object->value, picture, strlen( picture ) );

   return ItemGetCPtr( &object->text );
}

static void tbColumnColorBlock( TBColumn *column, int colors[ 4 ] )
{
   TBColumnObject *object = ( TBColumnObject * )TBColumnGetCargo( column );
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG args[1];
   int64_t i;

   if( object == NULL )
      return;

   args[0] = ( ARG ){ &object->value, 0 };
   controlEvalInto( &object->colorBlock, &result, 1, args );
   if( !IS_ARRAY( &result ) )
      return;

   for( i = 1; i <= 4 && i <= ArrayLen( &result ); ++i )
   {
      if( IS_NUMERIC( ArrayGetItemPtr( &result, ( size_t )i ) ) )
         colors[i - 1] = ItemGetNI( ArrayGetItemPtr( &result, ( size_t )i ) );
   }
}

static void tbColumnBlockVariable( CALL_CTX *ctx, ITEM *block, const char *name )
{
   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISBLOCK( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), name );
      ItemCopy( block, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, block );
}


FUNC_STATIC( TBCOLUMN_BLOCK )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object != NULL )
      tbColumnBlockVariable( ctx, &object->block, "TBCOLUMN:BLOCK" );
}

FUNC_STATIC( TBCOLUMN_COLORBLOCK )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   tbColumnBlockVariable( ctx, &object->colorBlock, "TBCOLUMN:COLORBLOCK" );
   TBColumnSetColorBlock( object->column, IIF( IS_BLOCK( &object->colorBlock ), tbColumnColorBlock, NULL ) );
}

FUNC_STATIC( TBCOLUMN_COLSEP )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "TBCOLUMN:COLSEP" );
      TBColumnSetColSep( object->column, parc( ctx, 1 ) );
   }

   controlRetText( ctx, TBColumnGetColSep( object->column ) );
}

FUNC_STATIC( TBCOLUMN_DEFCOLOR )
{
   TBColumnObject *object = tbColumnSelf( ctx );
   const ITEM *array = paritem( ctx, 1 );
   int colors[4];
   int64_t i;

   if( object == NULL )
      return;

   TBColumnGetDefColor( object->column, colors );
   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, array != NULL && IS_ARRAY( array ), "TBCOLUMN:DEFCOLOR" );
      for( i = 1; i <= 4 && i <= ArrayLen( array ); ++i )
      {
         if( IS_NUMERIC( ArrayGetItemPtr( array, ( size_t )i ) ) )
            colors[i - 1] = ItemGetNI( ArrayGetItemPtr( array, ( size_t )i ) );
      }

      TBColumnSetDefColor( object->column, colors );
      TBColumnGetDefColor( object->column, colors );
   }

   ArrayNew( ctx->result, 4 );
   for( i = 1; i <= 4; ++i )
      ArraySetNI( ctx->result, ( size_t )i, colors[i - 1] );
}

FUNC_STATIC( TBCOLUMN_FOOTING )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TBCOLUMN:FOOTING" );
      TBColumnSetFooting( object->column, parc( ctx, 1 ) );
   }

   retc( ctx, TBColumnGetFooting( object->column ) );
}

FUNC_STATIC( TBCOLUMN_FOOTSEP )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "TBCOLUMN:FOOTSEP" );
      TBColumnSetFootSep( object->column, parc( ctx, 1 ) );
   }

   controlRetText( ctx, TBColumnGetFootSep( object->column ) );
}

FUNC_STATIC( TBCOLUMN_HEADING )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ), "TBCOLUMN:HEADING" );
      TBColumnSetHeading( object->column, parc( ctx, 1 ) );
   }

   retc( ctx, TBColumnGetHeading( object->column ) );
}

FUNC_STATIC( TBCOLUMN_HEADSEP )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "TBCOLUMN:HEADSEP" );
      TBColumnSetHeadSep( object->column, parc( ctx, 1 ) );
   }

   controlRetText( ctx, TBColumnGetHeadSep( object->column ) );
}

FUNC_STATIC( TBCOLUMN_PICTURE )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISCHAR( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "TBCOLUMN:PICTURE" );
      ItemCopy( &object->picture, paritem( ctx, 1 ) );
   }

   ItemCopy( ctx->result, &object->picture );
}

FUNC_STATIC( TBCOLUMN_POSTBLOCK )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object != NULL )
      tbColumnBlockVariable( ctx, &object->postBlock, "TBCOLUMN:POSTBLOCK" );
}

FUNC_STATIC( TBCOLUMN_PREBLOCK )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object != NULL )
      tbColumnBlockVariable( ctx, &object->preBlock, "TBCOLUMN:PREBLOCK" );
}

FUNC_STATIC( TBCOLUMN_WIDTH )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   if( pcount( ctx ) > 0 )
   {
      ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ) || ARG_ISNIL( ctx, 1 ), "TBCOLUMN:WIDTH" );
      TBColumnSetWidth( object->column, IIF( ARG_ISNUM( ctx, 1 ), parni( ctx, 1 ), NIL ) );
   }

   ret( ctx );
   if( TBColumnGetWidth( object->column ) != NIL )
      retni( ctx, TBColumnGetWidth( object->column ) );
}


FUNC_STATIC( TBCOLUMN_SETSTYLE )
{
   TBColumnObject *object = tbColumnSelf( ctx );

   if( object == NULL )
      return;

   ARGCHECK( ctx, ARG_ISNUM( ctx, 1 ), "TBCOLUMN:SETSTYLE" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ), "TBCOLUMN:SETSTYLE" );
   TBColumnSetStyle( object->column, parni( ctx, 1 ), IIF( ARG_ISLOG( ctx, 2 ), parl( ctx, 2 ), NIL ) );
   ItemCopy( ctx->result, ctx->self );
}


enum
{
   TBCOLUMN_METHOD,
   TBCOLUMN_ASSIGNABLE
};

static const struct
{
   const char *name;
   METHODPTR function;
   int kind;
} tbColumnMessages[] = {
   { "BLOCK", FUNCNAME( TBCOLUMN_BLOCK ), TBCOLUMN_ASSIGNABLE },
   { "COLORBLOCK", FUNCNAME( TBCOLUMN_COLORBLOCK ), TBCOLUMN_ASSIGNABLE },
   { "COLSEP", FUNCNAME( TBCOLUMN_COLSEP ), TBCOLUMN_ASSIGNABLE },
   { "DEFCOLOR", FUNCNAME( TBCOLUMN_DEFCOLOR ), TBCOLUMN_ASSIGNABLE },
   { "FOOTING", FUNCNAME( TBCOLUMN_FOOTING ), TBCOLUMN_ASSIGNABLE },
   { "FOOTSEP", FUNCNAME( TBCOLUMN_FOOTSEP ), TBCOLUMN_ASSIGNABLE },
   { "HEADING", FUNCNAME( TBCOLUMN_HEADING ), TBCOLUMN_ASSIGNABLE },
   { "HEADSEP", FUNCNAME( TBCOLUMN_HEADSEP ), TBCOLUMN_ASSIGNABLE },
   { "PICTURE", FUNCNAME( TBCOLUMN_PICTURE ), TBCOLUMN_ASSIGNABLE },
   { "POSTBLOCK", FUNCNAME( TBCOLUMN_POSTBLOCK ), TBCOLUMN_ASSIGNABLE },
   { "PREBLOCK", FUNCNAME( TBCOLUMN_PREBLOCK ), TBCOLUMN_ASSIGNABLE },
   { "WIDTH", FUNCNAME( TBCOLUMN_WIDTH ), TBCOLUMN_ASSIGNABLE },
   { "SETSTYLE", FUNCNAME( TBCOLUMN_SETSTYLE ), TBCOLUMN_METHOD }
};

static CLASS_HANDLE tbColumnClass( void )
{
   static CLASS_HANDLE handle = 0;
   size_t count = sizeof( tbColumnMessages ) / sizeof( tbColumnMessages[0] );
   size_t i;

   if( handle == 0 )
   {
      handle = clsCreate( TBCOLUMN_CARGO, "TBCOLUMN" );
      clsAddData( handle, "CARGO", TBCOLUMN_CARGO );
      for( i = 0; i < count; ++i )
      {
         if( tbColumnMessages[i].kind == TBCOLUMN_METHOD )
            clsAdd( handle, tbColumnMessages[i].name, tbColumnMessages[i].function );
         else
         {
            clsAddAccess( handle, tbColumnMessages[i].name, tbColumnMessages[i].function );
            clsAddAssign( handle, tbColumnMessages[i].name, tbColumnMessages[i].function );
         }
      }

      clsAssociate( handle );
   }

   return handle;
}

FUNC( TBCOLUMNNEW )
{
   ITEM pointer __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   CLASS_HANDLE handle = tbColumnClass();
   TBColumnObject *object;
   TBColumn *column;

   ret( ctx );
   if( handle == 0 )
      return;

   ARGCHECK_OPT( ctx, 1, ARG_ISNIL( ctx, 1 ) || ARG_ISCHAR( ctx, 1 ), "TBCOLUMNNEW" );
   ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISBLOCK( ctx, 2 ), "TBCOLUMNNEW" );

   column = TBColumnNew( IIF( ARG_ISCHAR( ctx, 1 ), parc( ctx, 1 ), "" ), tbColumnBlock );
   if( column == NULL )
      return;

   object = ( TBColumnObject * )gcAllocate( sizeof( TBColumnObject ), &tbColumnGC );
   object->column = column;
   TBColumnSetCargo( column, object );
   ItemPutPtrGC( &pointer, object );
   if( ARG_ISBLOCK( ctx, 2 ) )
      ItemCopy( &object->block, paritem( ctx, 2 ) );

   if( !objCreate( ctx, ctx->result, handle ) )
   {
      errorRaiseNamed( ctx->result, 3000, "TBCOLUMNNEW" );
      return;
   }

   ArraySet( ctx->result, TBCOLUMN_HANDLE, &pointer );
}
