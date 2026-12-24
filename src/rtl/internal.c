/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: internal.c
 *
 */

#include "private.h"
#include "classes.h"

#include "terminal.h"
#include "version.h"

#include "../../include/xdev/fileio.ch"
#include "../../include/xdev/set.ch"

#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "platform.h"
#if OS_WINDOWS
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <pwd.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

/* ---------------------------------------------------------------------------------------------
   Types and runtime state
   --------------------------------------------------------------------------------------------- */

typedef struct BLOCK BLOCK;

typedef struct
{
   ERROR_INFO *caught;
   ERROR_INFO *active;
   int reported;
   int breaking;
   ITEM value;
} ERRCTX;

struct GC_NODE
{
   void *value;
   size_t *refs;
   size_t cargoRefs;
   size_t locks;
   size_t outside;
   GC_KIND kind;
   const GC_FUNCS *functions;
   int marked, finalized, dead, initialLock, deferred;
   GC_NODE *next;
   GC_NODE *prev;
   GC_NODE *hashNext;
   GC_NODE *zeroNext;
   GC_NODE *deferredNext;
   GC_NODE *pendingNext;
};

struct BLOCK
{
   size_t refs;
   BLOCKFUNC func;
   ITEM **env;
   int envLen;
   int lexical;
   METHOD_CONTEXT context;
   ITEM self;
};

static GC_NODE *gcNodes;
static BOX *nativeBoxes;
static int collectingGarbage;
static int collectClassCycles;
static int classInlineMarked;
static int gcVisitMode;
static unsigned int gcPauseDepth;
static int gcRequested;
static GC_NODE **gcTable;
static size_t gcTableSize;
static size_t gcNodeCount;
static size_t gcReleases;
static size_t gcVisited;
static GC_NODE *gcZero;
static GC_NODE *gcDeferred;
static GC_NODE *gcPending;
static int gcFreeing;

enum
{
   GC_TABLE_MINIMUM = 1024,
   GC_CYCLE_MINIMUM = 1024
};

/* NationMsg(): the messages of the national language, numbered from 1, IsAffirm() reads "Y/N" */
static const char *const nationMessages[] = {
   "Database Files    # Records    Last Update     Size", "Do you want more samples?", "Page No.",
   "** Subtotal **", "* Subsubtotal *", "*** Total ***", "Ins", "   ", "Invalid date", "Range: ", " - ", "Y/N",
   "INVALID EXPRESSION"
};

static const ERROR_DEF errorDefinitions[] = {
   { 2, 14, 1003, 0, "BASE", "Variable does not exist", "variable" },
   { 2, 13, 1004, 0, "BASE", "Message does not exist", "message" },
   { 2, 1, 3000, 0, "BASE", "Invalid object operation", "object" },
   { 2, 1, 3001, 0, "BASE", "Method access denied", "message" },
   { 2, 1, 3002, 0, "BASE", "Read-only property", "message" },
   { 2, 1, 3003, 0, "BASE", "Invalid message arguments", "message" },
   { 2, 1, 1066, 0, "BASE", "Argument error", "conditional" },
   { 2, 1, 1068, 0, "BASE", "Argument error", "array access" },
   { 2, 1, 1069, 0, "BASE", "Argument error", "array assign" },
   { 2, 2, 1131, 0, "BASE", "Bound error", "array dimension" },
   { 2, 2, 1132, 0, "BASE", "Bound error", "array access" },
   { 2, 2, 1133, 0, "BASE", "Bound error", "array assign" },
   { 2, 2, 1187, 0, "BASE", "Bound error", "hash position" },
   { 2, 1, 1070, 1, "BASE", "Argument error", "==" },
   { 2, 1, 1071, 1, "BASE", "Argument error", "=" },
   { 2, 1, 1072, 1, "BASE", "Argument error", "<>" },
   { 2, 1, 1073, 1, "BASE", "Argument error", "<" },
   { 2, 1, 1074, 1, "BASE", "Argument error", "<=" },
   { 2, 1, 1075, 1, "BASE", "Argument error", ">" },
   { 2, 1, 1076, 1, "BASE", "Argument error", ">=" },
   { 2, 1, 1077, 1, "BASE", "Argument error", ".NOT." },
   { 2, 1, 1078, 1, "BASE", "Argument error", ".AND." },
   { 2, 1, 1079, 1, "BASE", "Argument error", ".OR." },
   { 2, 1, 1080, 1, "BASE", "Argument error", "-" },
   { 2, 1, 1081, 1, "BASE", "Argument error", "+" },
   { 2, 1, 1082, 1, "BASE", "Argument error", "-" },
   { 2, 1, 1083, 1, "BASE", "Argument error", "*" },
   { 2, 1, 1084, 1, "BASE", "Argument error", "/" },
   { 2, 1, 1085, 1, "BASE", "Argument error", "%" },
   { 2, 1, 1086, 1, "BASE", "Argument error", "++" },
   { 2, 1, 1087, 1, "BASE", "Argument error", "--" },
   { 2, 1, 1088, 1, "BASE", "Argument error", "^" },
   { 2, 1, 1089, 1, "BASE", "Argument error", "$" },
   { 2, 1, 1102, 1, "BASE", "Argument error", "UPPER" },
   { 2, 1, 1111, 1, "BASE", "Argument error", "LEN" },
   { 2, 20, 2013, 0, "BASE", "Create error", "SET" },
   { 2, 25, 2014, 0, "BASE", "Print error", "printer" },
   { 2, 21, 2018, 0, "BASE", "Open error", "DISKSPACE" },
   { 2, 1, 3104, 1, "BASE", "Argument error", "SWITCH" },
   { 2, 2, 3105, 0, "BASE", "Value outside declared type range", "conversion" },
   { 2, 4, 3106, 0, "BASE", "Integer overflow", "arithmetic" },
   { 2, 1, 3107, 0, "BASE", "Declared type mismatch", "conversion" },
   { 2, 5, 3108, 0, "BASE", "Zero divisor", "arithmetic" },
   { 2, 5, 1340, 1, "BASE", "Zero divisor", "/" },
   { 2, 5, 1341, 1, "BASE", "Zero divisor", "%" },
   { 2, 34, 1901, 0, "BASE", "No GT driver selected", "screen" },
   { 2, 34, 1900, 0, "BASE", "Not implemented", "function" }
};

static ERROR_INFO *caughtError;
static ERROR_INFO *activeError;
static int errorReported;
static ERROR_HANDLER errorHandler;
static int breakActive;
static ITEM breakValue = ITEM_NIL_INIT;
static ITEM errorBlock = ITEM_NIL_INIT;
static int errorLevel;
static int defaultPropagate;
static int outputMidLine;
static _Thread_local int callbackDllDepth;
static _Thread_local ERROR_INFO *callbackError;
static _Thread_local int callbackBreak;
static _Thread_local ITEM callbackBreakValue = ITEM_NIL_INIT;

/* ---------------------------------------------------------------------------------------------
   Forward declarations
   --------------------------------------------------------------------------------------------- */

static int itemSetString( ITEM *item, const char *value, size_t length );
static void gcReleaseDeferred( void );

/* ---------------------------------------------------------------------------------------------
   Call context
   --------------------------------------------------------------------------------------------- */

/* Keep the error state of the caller and start a clean one */
static ERRCTX errorSave( void )
{
   ERRCTX saved = { caughtError, activeError, errorReported, breakActive, breakValue };

   caughtError = NULL;
   activeError = NULL;
   errorReported = 0;
   breakActive = 0;
   breakValue = ( ITEM )ITEM_NIL_INIT;

   return saved;
}

/* Give the caller its error state back, an error of the call stays pending */
static void errorRestore( ERRCTX *saved )
{
   if( saved->caught != NULL || saved->active != NULL || saved->breaking )
   {
      errorClear();
      caughtError = saved->caught;
      errorReported = saved->reported;
      breakActive = saved->breaking;
      breakValue = saved->value;
   }

   activeError = saved->active;
}

static void activeRestore( ERROR_INFO **previous )
{
   activeError = *previous;
}

static void propagateRestore( int *previous )
{
   defaultPropagate = *previous;
}

/* Call a function at the end of the program, a BREAK or an error is reported, not raised */
void callCleanup( FUNCPTR function, CALL_CTX *ctx )
{
   ERRCTX saved __attribute__( ( cleanup( errorRestore ) ) ) = errorSave();

   callCatch( function, ctx );
}

/* A DLL call starts: errors of callbacks wait until it returns */
void callbackEnterDll( void )
{
   ++callbackDllDepth;
}

/* A DLL call ended */
void callbackLeaveDll( void )
{
   if( callbackDllDepth > 0 )
      --callbackDllDepth;
}

/* Call an xDev function from C code (a CALLBACK), an error waits until the DLL call returns */
int callbackInvoke( FUNCPTR function, ITEM *result, int32_t argc, const ARG *args )
{
   if( callbackDllDepth <= 0 || callbackError != NULL || callbackBreak )
      return 0;

   CALL_CTX call = { args, argc, result, NULL, NULL };

   callCatch( function, &call );
   if( !errorCaught() )
      return 1;

   const ERROR_INFO *error = errorPeek();

   if( error != NULL )
      callbackError = errorClone( error );
   else if( breakActive )
   {
      ItemCopy( &callbackBreakValue, &breakValue );
      callbackBreak = 1;
   }

   errorClear();

   return 0;
}

/* Put a C string into an item, NULL gives "" */
void callbackPutString( ITEM *item, const char *value )
{
   if( value == NULL )
      itemSetString( item, "", 0 );
   else
      itemSetString( item, value, strlen( value ) );
}

/* Raise the error or BREAK of a callback after the DLL call returned */
void callbackRaisePending( void )
{
   if( callbackError != NULL )
   {
      ERROR_INFO *error = callbackError;

      callbackError = NULL;
      errorThrow( error );
   }

   if( callbackBreak )
   {
      ITEM value __attribute__( ( cleanup( ItemClear ) ) ) = callbackBreakValue;

      callbackBreakValue = ( ITEM )ITEM_NIL_INIT;
      callbackBreak = 0;
      breakRaise( &value );
   }
}

/* Run a cleanup function, a BREAK or an error is reported, not raised */
void gcCleanup( GARBAGE_FUNC_PTR function, void *cargo )
{
   ERRCTX saved __attribute__( ( cleanup( errorRestore ) ) ) = errorSave();

   gcCatch( function, cargo );
}

/* Self of the method that runs now */
ITEM *stackSelfItem( CALL_CTX *ctx )
{
   return ctx->self;
}

/* ---------------------------------------------------------------------------------------------
   Garbage collection
   --------------------------------------------------------------------------------------------- */

/* Stop the garbage collector */
void gcSuspend( void )
{
   ++gcPauseDepth;
}

/* Let the garbage collector run again */
void gcResume( void )
{
   --gcPauseDepth;
   if( gcPauseDepth == 0 )
      gcReleaseDeferred();

   if( gcPauseDepth == 0 && gcRequested )
      gcCollect();
}

unsigned int gcPause( void )
{
   return gcPauseDepth++;
}

/* The end of gcPause() */
void gcRestore( unsigned int *depth )
{
   gcPauseDepth = *depth;
   if( gcPauseDepth == 0 )
      gcReleaseDeferred();

   if( gcPauseDepth == 0 && gcRequested )
      gcCollect();
}

static void gcFinish( int *previous )
{
   collectingGarbage = *previous;
   gcVisitMode = 0;
   gcRequested = 0;
}

static void classCyclesRestore( int *previous )
{
   collectClassCycles = *previous;
}

/* The slot of a value in the table of the garbage collector */
static size_t gcSlot( const void *value )
{
   const uint64_t key = ( uint64_t )( uintptr_t )value >> 4;

   return ( size_t )( ( key * 0x9E3779B97F4A7C15ull ) >> 32 ) & ( gcTableSize - 1 );
}

/* Twice as many slots, the nodes are placed again */
static void gcTableGrow( void )
{
   GC_NODE *node;
   size_t slot;

   if( gcTable != NULL )
      xfree( gcTable );

   gcTableSize = IIF( gcTableSize == 0, ( size_t )GC_TABLE_MINIMUM, gcTableSize * 2 );
   gcTable = ( GC_NODE ** )xgrabzArray( gcTableSize, sizeof( GC_NODE * ) );
   for( node = gcNodes; node != NULL; node = node->next )
   {
      slot = gcSlot( node->value );
      node->hashNext = gcTable[slot];
      gcTable[slot] = node;
   }
}

/* Remove a node from the table */
static void gcTableRemove( GC_NODE *node )
{
   GC_NODE **link = &gcTable[gcSlot( node->value )];

   while( *link != node )
      link = &( *link )->hashNext;

   *link = node->hashNext;
   --gcNodeCount;
}

/* The node of a value, NULL when the collector does not know it */
static GC_NODE *gcFind( const void *value )
{
   GC_NODE *node;

   if( gcTable == NULL )
      return NULL;

   for( node = gcTable[gcSlot( value )]; node != NULL; node = node->hashNext )
   {
      if( node->value == value )
         return node;
   }

   return NULL;
}

/* Take a node out of the list and the table */
static void gcUnlink( GC_NODE *node )
{
   if( node->prev != NULL )
      node->prev->next = node->next;
   else
      gcNodes = node->next;

   if( node->next != NULL )
      node->next->prev = node->prev;

   if( node->deferred )
   {
      GC_NODE **link = &gcDeferred;

      while( *link != node )
         link = &( *link )->deferredNext;

      *link = node->deferredNext;
   }

   gcTableRemove( node );
}

/* Release the values a node holds */
static void gcClearNode( GC_NODE *node )
{
   if( node->kind == GC_ARRAY )
   {
      ARR *array = ( ARR * )node->value;
      int64_t i;

      for( i = 0; i < array->len; ++i )
         ItemClear( &array->items[i] );
   }
   else if( node->kind == GC_HASH )
   {
      HASH *hash = ( HASH * )node->value;
      size_t i;

      for( i = 0; i < hash->len; ++i )
      {
         ItemClear( &hash->keys[i] );
         ItemClear( &hash->values[i] );
      }

      ItemClear( &hash->defaultValue );
   }
   else if( node->kind == GC_STRUCT )
   {
      STRUCT *structure = ( STRUCT * )node->value;
      size_t i;

      for( i = 0; i < structure->type->stringCount; ++i )
         xrelease( ( ( ITEM_TEXT * )( structure->fields + structure->type->strings[i] ) )->data );

      for( i = 0; i < structure->type->itemCount; ++i )
         ItemClear( ( ITEM * )( structure->fields + structure->type->items[i] ) );
   }
   else if( node->kind == GC_BOX )
   {
      BOX *box = ( BOX * )node->value;

      ItemClear( &box->item );
      if( box->owner != NULL )
         boxRelease( box->owner );
   }
   else if( node->kind == GC_BLOCK )
   {
      BLOCK *block = ( BLOCK * )node->value;
      int i;

      for( i = 0; i < block->envLen; ++i )
         boxRelease( ( BOX * )block->env[i] );

      ItemClear( &block->self );
   }
}

/* Free a node and its value */
static void gcFreeNode( GC_NODE *node )
{
   if( node->kind == GC_ARRAY )
      xfree( ( ( ARR * )node->value )->items );
   else if( node->kind == GC_HASH )
   {
      xfree( ( ( HASH * )node->value )->keys );
      xfree( ( ( HASH * )node->value )->values );
      xfree( ( ( HASH * )node->value )->slots );
   }
   else if( node->kind == GC_BLOCK )
      xfree( ( ( BLOCK * )node->value )->env );

   if( node->kind == GC_BOX && ( ( BOX * )node->value )->nativeType != 0 )
   {
      BOX **link = &nativeBoxes;

      while( *link != ( BOX * )node->value )
         link = &( *link )->nativeNext;

      *link = ( *link )->nativeNext;
   }

   xfree( node->value );
   xfree( node );
}

/* Collect now, or after the release that runs */
static void gcCollectSoon( void )
{
   if( gcFreeing )
      gcRequested = 1;
   else
      gcCollect();
}

/* A reference was released: a value without references goes, cycles are collected now and then */
static void gcReleased( void *value, size_t refs )
{
   size_t cycle = IIF( gcNodeCount > GC_CYCLE_MINIMUM, gcNodeCount, ( size_t )GC_CYCLE_MINIMUM );
   GC_NODE *node = NULL;
   int destructor;

   /* A collection visits every item of every array and hash, so the next one waits for as many releases:
      with the number of nodes alone, one large array was visited again after every 1024 releases */
   if( gcVisited > cycle )
      cycle = gcVisited;

   /* A value that is still referenced: a collection runs after many releases, to find cycles */
   if( refs != 0 )
   {
      if( ++gcReleases >= cycle )
         gcCollectSoon();
      return;
   }

   if( !collectingGarbage )
      node = gcFind( value );

   if( node == NULL )
   {
      gcCollectSoon();
      return;
   }

   /* The collector is paused: the value goes when the pause ends */
   if( gcPauseDepth != 0 )
   {
      if( !node->deferred )
      {
         node->deferred = 1;
         node->deferredNext = gcDeferred;
         gcDeferred = node;
      }

      return;
   }

   if( node->locks != 0 )
      return;

   destructor = node->kind == GC_ARRAY && clsHasDestructor( ( ( ARR * )value )->classHandle );
   if( node->kind == GC_CARGO || destructor )
   {
      gcCollectSoon();
      return;
   }

   node->zeroNext = gcZero;
   gcZero = node;
   if( gcFreeing )
      return;

   gcFreeing = 1;
   while( gcZero != NULL )
   {
      node = gcZero;
      gcZero = node->zeroNext;
      gcUnlink( node );
      gcClearNode( node );
      gcFreeNode( node );
   }

   gcFreeing = 0;
   if( gcRequested )
      gcCollect();
}

/* Release the values whose references ended while the collector was paused */
static void gcReleaseDeferred( void )
{
   GC_NODE *node;

   if( collectingGarbage )
      return;

   while( gcDeferred != NULL )
   {
      node = gcDeferred;
      gcDeferred = node->deferredNext;
      node->deferred = 0;
      if( *node->refs == 0 )
         gcReleased( node->value, 0 );
   }
}

/* A new value of the garbage collector */
GC_NODE *gcRegister( void *value, size_t *refs, GC_KIND kind )
{
   GC_NODE *node = ( GC_NODE * )xgrabz( sizeof( GC_NODE ) );
   size_t slot;

   if( gcNodeCount >= gcTableSize )
      gcTableGrow();

   node->value = value;
   node->refs = IIF( refs != NULL, refs, &node->cargoRefs );
   node->kind = kind;
   node->next = gcNodes;
   if( gcNodes != NULL )
      gcNodes->prev = node;

   gcNodes = node;
   slot = gcSlot( value );
   node->hashNext = gcTable[slot];
   gcTable[slot] = node;
   ++gcNodeCount;

   return node;
}

/* Mark a node as reachable, the values it holds are visited later */
static void gcMarkNode( GC_NODE *node )
{
   if( node->marked )
      return;

   node->marked = 1;
   node->pendingNext = gcPending;
   gcPending = node;
}

/* Mark a value as reachable */
void gcMark( void *cargo )
{
   GC_NODE *node;

   if( gcVisitMode == 0 )
      return;

   node = gcFind( cargo );
   if( node == NULL )
      return;

   if( gcVisitMode == 1 )
   {
      if( node->outside > 0 )
         --node->outside;
   }
   else
      gcMarkNode( node );
}

/* Mark the value of an item as reachable */
void gcMarkItem( const ITEM *item )
{
   if( item == NULL )
      return;

   if( item->type == IT_ARRAY )
      gcMark( item->u.array );
   else if( item->type == IT_HASH )
      gcMark( item->u.pointer );
   else if( item->type == IT_STRUCT )
      gcMark( item->u.structure );
   else if( item->type == IT_BLOCK )
      gcMark( item->u.block );
   else if( item->type == IT_GCPOINTER )
      gcMark( item->u.pointer );
}

/* The mark function of a value that holds no other values */
void gcDummyMark( void *cargo )
{
   UNUSED( cargo );
}

/* Mark the values a node holds */
static void gcVisit( GC_NODE *node )
{
   if( node->kind == GC_ARRAY )
   {
      ARR *array = ( ARR * )node->value;
      int64_t i;

      gcVisited += ( size_t )array->len;
      for( i = 0; i < array->len; ++i )
         gcMarkItem( &array->items[i] );

      if( collectClassCycles && gcVisitMode == 2 && array->classHandle != 0 && !classInlineMarked )
      {
         classInlineMarked = 1;
         clsGCVisitInline();
      }
   }
   else if( node->kind == GC_HASH )
   {
      HASH *hash = ( HASH * )node->value;
      size_t i;

      gcVisited += hash->len;
      for( i = 0; i < hash->len; ++i )
      {
         gcMarkItem( &hash->keys[i] );
         gcMarkItem( &hash->values[i] );
      }

      gcMarkItem( &hash->defaultValue );
   }
   else if( node->kind == GC_STRUCT )
   {
      STRUCT *structure = ( STRUCT * )node->value;
      size_t i;

      for( i = 0; i < structure->type->itemCount; ++i )
         gcMarkItem( ( ITEM * )( structure->fields + structure->type->items[i] ) );
   }
   else if( node->kind == GC_BOX )
   {
      BOX *box = ( BOX * )node->value;

      gcMarkItem( &box->item );

      if( box->owner != NULL )
         gcMark( box->owner );
   }
   else if( node->kind == GC_BLOCK )
   {
      BLOCK *block = ( BLOCK * )node->value;
      int i;

      for( i = 0; i < block->envLen; ++i )
         gcMark( block->env[i] );

      gcMarkItem( &block->self );

      if( collectClassCycles && gcVisitMode == 2 && block->context.definingClass != 0 && !classInlineMarked )
      {
         classInlineMarked = 1;
         clsGCVisitInline();
      }
   }
   else if( !node->finalized && node->functions != NULL && node->functions->mark != NULL )
      node->functions->mark( node->value );
}

/* Is the node an object whose class has a destructor? */
static int gcHasDestructor( const GC_NODE *node )
{
   if( node->kind != GC_ARRAY )
      return 0;

   return clsHasDestructor( ( ( const ARR * )node->value )->classHandle );
}

/* Mark everything reachable from the values held from outside */
static void gcMarkReachable( void )
{
   GC_NODE *node;

   for( node = gcNodes; node != NULL; node = node->next )
   {
      node->outside = *node->refs;
      node->marked = 0;
   }

   gcPending = NULL;
   gcVisited = 0;
   gcVisitMode = 1;
   for( node = gcNodes; node != NULL; node = node->next )
      gcVisit( node );

   if( collectClassCycles )
      clsGCVisitInline();

   for( node = gcNodes; node != NULL; node = node->next )
   {
      if( node->outside != 0 || node->locks != 0 )
         gcMarkNode( node );
   }

   gcVisitMode = 2;
   classInlineMarked = 0;
   /* Every reachable node is visited once, whatever the order of the nodes */
   while( gcPending != NULL )
   {
      node = gcPending;
      gcPending = node->pendingNext;
      gcVisit( node );
   }

   gcVisitMode = 0;
}

/* Run the destructor of one object */
static void gcFinalizeBody( void *cargo )
{
   GC_NODE *node = ( GC_NODE * )cargo;

   if( node->kind == GC_ARRAY )
   {
      ITEM object = ITEM_NIL_INIT;

      object.type = IT_ARRAY;
      object.u.array = node->value;
      objDestructorCall( &object );
   }
   else
   {
      node->finalized = 1;
      if( node->functions != NULL && node->functions->release != NULL )
         node->functions->release( node->value );
   }
}

/* Run the destructors of the objects that are no longer reachable */
static void gcFinalize( GC_NODE *node )
{
   gcCleanup( gcFinalizeBody, node );
}

/* A destructor starts, 0 when it ran already */
int gcBeginDestructor( const ITEM *object )
{
   GC_NODE *node = IIF( object != NULL && object->type == IT_ARRAY, gcFind( object->u.array ), NULL );

   if( node == NULL || node->finalized )
      return 0;

   node->finalized = 1;
   ++node->locks;

   return 1;
}

/* A destructor ended */
void gcEndDestructor( const ITEM *object )
{
   GC_NODE *node = IIF( object != NULL && object->type == IT_ARRAY, gcFind( object->u.array ), NULL );

   if( node == NULL || node->locks == 0 )
      return;

   --node->locks;
   gcCollect();
}

/* Collect the values that are no longer reachable, also in cycles */
void gcCollect( void )
{
   GC_NODE *node;
   GC_NODE *next;
   int found;

   if( collectingGarbage || gcPauseDepth != 0 )
   {
      gcRequested = 1;
      return;
   }

   int previous __attribute__( ( cleanup( gcFinish ) ) ) = collectingGarbage;

   gcRequested = 0;
   gcReleases = 0;
   collectingGarbage = 1;

   for( ;; )
   {
      gcMarkReachable();
      for( node = gcNodes; node != NULL; node = node->next )
      {
         if( !node->marked && !node->finalized && gcHasDestructor( node ) )
            break;
      }

      if( node == NULL )
      {
         for( node = gcNodes; node != NULL; node = node->next )
         {
            if( !node->marked && !node->finalized && node->kind == GC_CARGO )
               break;
         }
      }

      if( node != NULL )
      {
         gcFinalize( node );
         continue;
      }

      found = 0;
      for( node = gcNodes; node != NULL; node = node->next )
      {
         node->dead = !node->marked;
         found |= node->dead;
      }

      if( !found )
         break;

      if( collectClassCycles )
         clsGCClearDeadInline();

      for( node = gcNodes; node != NULL; node = node->next )
      {
         if( node->dead )
            gcClearNode( node );
      }

      for( node = gcNodes; node != NULL; node = next )
      {
         next = node->next;
         if( node->dead )
         {
            gcUnlink( node );
            gcFreeNode( node );
         }
      }
   }
}

/* A block of the garbage collector with its release and mark functions */
void *gcAllocate( size_t size, const GC_FUNCS *functions )
{
   void *cargo = xgrabz( size );
   GC_NODE *node;

   node = gcRegister( cargo, NULL, GC_CARGO );
   node->functions = functions;
   node->locks = 1;
   node->initialLock = 1;

   return cargo;
}

/* Collect, also the objects held only by class data */
void gcCollectClasses( void )
{
   if( gcIsBusy() )
      return;

   int previous __attribute__( ( cleanup( classCyclesRestore ) ) ) = collectClassCycles;

   collectClassCycles = 1;
   gcCollect();
}

/* Is the block no longer reachable? */
int gcIsDeadBlock( const ITEM *item )
{
   GC_NODE *node = IIF( item != NULL && item->type == IT_BLOCK, gcFind( item->u.block ), NULL );

   return node != NULL && node->dead;
}

/* Is the garbage collector running? */
int gcIsBusy( void )
{
   return collectingGarbage || gcPauseDepth != 0;
}

/* Are objects or blocks of methods still alive? */
int gcHasObjects( void )
{
   const GC_NODE *node;

   for( node = gcNodes; node != NULL; node = node->next )
   {
      if( node->kind == GC_ARRAY && ( ( const ARR * )node->value )->classHandle != 0 )
         return 1;

      if( node->kind == GC_BLOCK && ( ( const BLOCK * )node->value )->context.definingClass != 0 )
         return 1;
   }

   return 0;
}

/* Hold a block from outside of the values */
void *gcLock( void *cargo )
{
   GC_NODE *node = gcFind( cargo );

   if( node == NULL || node->finalized )
      return NULL;

   ++node->locks;

   return cargo;
}

/* Stop holding a block from outside */
void *gcUnlock( void *cargo )
{
   GC_NODE *node = gcFind( cargo );

   if( node != NULL && node->locks != 0 )
   {
      --node->locks;
      if( node->locks == 0 )
         node->initialLock = 0;
   }

   return cargo;
}

/* Release a block of gcAllocate() */
void gcFree( void *cargo )
{
   GC_NODE *node = gcFind( cargo );

   if( node != NULL && node->kind == GC_CARGO && *node->refs == 0 )
   {
      if( node->initialLock )
      {
         --node->locks;
         node->initialLock = 0;
      }

      gcCollect();
   }
}

/* ---------------------------------------------------------------------------------------------
   SET values and paths
   --------------------------------------------------------------------------------------------- */

int setExact; /* SET EXACT: = compares whole texts */
int setFixed;
int setExclusive = 1;
int setDeleted;
int setSoftSeek;
int setUnique;
int setCancel = 1; /* SET CANCEL: Alt+C ends the program */
int setInsert; /* SET INSERT: READ starts in insert mode */
int setExit; /* SET EXIT: Up on the first Get and Down on the last one end READ */
int setConfirm; /* SET CONFIRM: a full Get waits for Enter */
int setEscape = 1; /* SET ESCAPE: Esc ends READ */
int setDecimals = 2;
int setEpoch = 1900;
static int setWrap; /* SET WRAP: the highlight of MENU TO goes from the last item to the first */
static int setMessage; /* SET MESSAGE: the row of the messages of MENU TO, 0 is no row */
static int setMCenter; /* SET MESSAGE ... CENTER */
static int setIntensity = 1; /* SET INTENSITY: the highlight of MENU TO has the enhanced color */
/* Kept and returned by Set(), the runtime does not use them */
static int setBell;
static int setScoreboard = 1;
static int setDelimiters;
static int setTypeahead = 50;
static char setDelimChars[16] = "::";
static int setConsole = 1; /* SET CONSOLE: ? and ?? write to the screen */
static int setAlternate; /* SET ALTERNATE: ? and ?? write to the file of SET ALTERNATE TO */
static int setExtra; /* A second file like the one of SET ALTERNATE */
static int setPrinter; /* SET PRINTER: ? and ?? write to the printer */
static int setDevice; /* SET DEVICE: 1 when @ SAY writes to the printer, 0 when to the screen */
static int setMargin; /* SET MARGIN: the blanks at the left of a printed line */
int prnRow; /* PRow(): the row of the printhead, set by SetPrc() */
int prnCol; /* PCol(): the column of the printhead, set by SetPrc() */
int dispOutAtSetPos = 1; /* DispOutAtSetPos(): DispOutAt() moves the cursor */
static char *defaultPath;

static char *searchPath;

/* SET PATH, NULL only reads it */
const char *setPath( const char *path )
{
   if( path != NULL )
   {
      char *copy = xstrdup( path );

      if( searchPath != NULL )
         xfree( searchPath );

      searchPath = copy;
   }

   return IIF( searchPath != NULL, searchPath, "" );
}

/* SET DEFAULT, NULL only reads it */
const char *setDefault( const char *path )
{
   if( path != NULL )
   {
      char *copy = xstrdup( path );

      if( defaultPath != NULL )
         xfree( defaultPath );

      defaultPath = copy;
   }

   return IIF( defaultPath != NULL, defaultPath, "" );
}

/* ---------------------------------------------------------------------------------------------
   Boxes
   --------------------------------------------------------------------------------------------- */

/* A new box for a variable passed by reference or captured by a block */
BOX *boxNew( void )
{
   BOX *box = ( BOX * )xgrab( sizeof( BOX ) );

   box->item = ( ITEM )ITEM_NIL_INIT;
   box->refs = 1;
   box->reference = NULL;
   box->owner = NULL;
   box->nativeType = 0;
   box->nativeValue = 0;
   box->nativeStorage = &box->nativeValue;
   box->nativeNext = NULL;
   gcRegister( box, &box->refs, GC_BOX );

   return box;
}

/* Add a reference to a box */
void boxRetain( BOX *box )
{
   ++box->refs;
}

/* The value of a box, or of the variable it refers to */
ITEM *boxItem( BOX *box )
{
   while( box->owner != NULL && box->nativeType == 0 )
      box = box->owner;

   if( box->nativeType != 0 )
   {
      boxNativeData( box );
      return &box->item;
   }

   return IIF( box->reference != NULL, box->reference, &box->item );
}

/* Bind a box to a value or, byReference, to a variable */
void boxBind( BOX *box, const ITEM *value, int byReference )
{
   if( byReference )
   {
      GC_NODE *node = gcFind( value );

      if( node != NULL && node->kind == GC_BOX )
      {
         box->owner = ( BOX * )node->value;
         boxRetain( box->owner );
      }
      else
         box->reference = ( ITEM * )value;
   }
   else
      ItemCopy( &box->item, value );
}

/* The function of the variable returns: the box keeps its own copy */
void boxLeave( BOX *box )
{
   if( box->nativeType != 0 )
   {
      if( box->owner == NULL )
         box->reference = NULL;

      boxRelease( box );
      return;
   }

   if( box->reference != NULL )
   {
      ITEM *reference = box->reference;

      box->reference = NULL;
      ItemCopy( &box->item, reference );
   }

   boxRelease( box );
}

/* The box of a value: the box of a reference, else a new box with a copy */
BOX *boxCapture( const ITEM *item )
{
   GC_NODE *node = gcFind( item );
   BOX *box;

   if( node != NULL && node->kind == GC_BOX )
   {
      box = ( BOX * )node->value;
      boxRetain( box );
      return box;
   }

   box = boxNew();
   ItemCopy( &box->item, item );

   return box;
}

/* Drop a reference to a box */
void boxRelease( BOX *box )
{
   gcReleased( box, --box->refs );
}

/* Does an integer fit a C integer of width bits, signed or unsigned? */
static int nativeFits( int64_t number, int width, int unsign )
{
   if( unsign )
   {
      if( number < 0 )
         return 0;

      return width >= 64 || ( uint64_t )number <= ( UINT64_C( 1 ) << width ) - 1;
   }

   if( width >= 64 )
      return 1;

   return number >= -( INT64_C( 1 ) << ( width - 1 ) ) && number < ( INT64_C( 1 ) << ( width - 1 ) );
}

/* An xDev value as the bits of a C type (type: width and signedness), error 3105 when it does not fit */
static uint64_t nativeBits( int type, const ITEM *value )
{
   const int width = type & 0xff;
   const int real = type & 0x200;
   const int unsign = type & 0x100;
   uint64_t bits = 0;

   ITEM error __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( type == ( 0x800 | 64 ) )
   {
      if( value->type == IT_NIL )
         return 0;

      if( value->type != IT_POINTER )
         errorRaiseNamed( &error, 3107, "typed reference" );
      return ( uintptr_t )value->u.pointer;
   }

   if( type == 0x400 )
   {
      if( value->type != IT_STRING )
         errorRaiseNamed( &error, 3107, "typed reference" );
      return 0;
   }

   if( type == 1 )
   {
      if( value->type != IT_LOGICAL )
         errorRaiseNamed( &error, 3107, "typed reference" );
      return value->u.logical != 0;
   }

   if( !IS_NUMERIC( value ) )
      errorRaiseNamed( &error, 3107, "typed reference" );

   if( real )
   {
      double number = ItemAsDouble( value );

      if( width == 32 )
      {
         float small = ( float )number;
         uint32_t word;

         if( isinf( small ) && !isinf( number ) )
            errorRaiseNamed( &error, 3105, "typed reference" );

         memcpy( &word, &small, sizeof( word ) );
         bits = word;
      }
      else
         memcpy( &bits, &number, sizeof( bits ) );
   }
   else if( value->type == IT_DOUBLE )
   {
      double whole = trunc( value->u.dbl );
      double upper = ldexp( 1.0, width - IIF( unsign, 0, 1 ) );

      if( !( whole >= IIF( unsign, 0.0, -upper ) && whole < upper ) )
         errorRaiseNamed( &error, 3105, "typed reference" );

      bits = IIF( unsign, ( uint64_t )whole, ( uint64_t )( int64_t )whole );
   }
   else if( value->type == IT_UINT64 )
   {
      uint64_t maximum;

      bits = value->u.unsignedInteger;
      if( !unsign )
         maximum = ( UINT64_C( 1 ) << ( width - 1 ) ) - 1;
      else if( width == 64 )
         maximum = UINT64_MAX;
      else
         maximum = ( UINT64_C( 1 ) << width ) - 1;

      if( bits > maximum )
         errorRaiseNamed( &error, 3105, "typed reference" );
   }
   else
   {
      int64_t number = value->u.integer;

      if( !nativeFits( number, width, unsign ) )
         errorRaiseNamed( &error, 3105, "typed reference" );

      bits = ( uint64_t )number;
   }

   return bits;
}

/* The bits of a C type as an xDev value */
static ITEM nativeItem( int type, uint64_t bits )
{
   ITEM value = ITEM_NIL_INIT;
   int width = type & 0xff;

   if( type == ( 0x800 | 64 ) )
   {
      value.type = IT_POINTER;
      value.u.pointer = ( void * )( uintptr_t )bits;
   }
   else if( type == 1 )
   {
      value.type = IT_LOGICAL;
      value.u.logical = bits != 0;
   }
   else if( type & 0x200 )
   {
      value.type = IT_DOUBLE;
      if( width == 32 )
      {
         uint32_t word = ( uint32_t )bits;
         float real;

         memcpy( &real, &word, sizeof( real ) );
         value.u.dbl = real;
      }
      else
         memcpy( &value.u.dbl, &bits, sizeof( bits ) );
   }
   else
   {
      value.type = IT_INTEGER;
      if( width < 64 )
      {
         uint64_t mask = ( UINT64_C( 1 ) << width ) - 1;

         bits &= mask;
         if( !( type & 0x100 ) && ( bits & ( UINT64_C( 1 ) << ( width - 1 ) ) ) )
            bits |= ~mask;
      }

      if( type == ( 0x100 | 64 ) )
      {
         value.type = IT_UINT64;
         value.u.unsignedInteger = bits;
      }
      else
         value.u.integer = ( int64_t )bits;
   }

   return value;
}

/* A box for an @ argument of a DLL call of a C type */
BOX *boxNativeNew( int type )
{
   BOX *box = boxNew();

   box->nativeType = type;
   box->nativeNext = nativeBoxes;
   nativeBoxes = box;
   if( type == 0x400 )
   {
      box->item.type = IT_STRING;
      box->nativeStorage = &box->item.u.string;
      stringStore( &box->item.u.string, NULL, 0 );
   }
   else
      box->item = nativeItem( type, 0 );

   return box;
}

/* Replace the text of a string buffer */
void stringStore( ITEM_TEXT *storage, const char *data, size_t length )
{
   char *copy = ( char * )xgrab( length + 1 );

   if( length != 0 )
      memcpy( copy, data, length );

   copy[length] = '\0';
   xrelease( storage->data );
   storage->data = copy;
   storage->len = length;
}

/* Put a text into a field[ size ] AS CHAR of a STRUCT, the rest becomes zero, 0 when the text with its zero
   does not fit or holds a zero byte */
int structTextStore( char *field, size_t size, const char *data, size_t length )
{
   if( length >= size || ( length != 0 && memchr( data, '\0', length ) != NULL ) )
      return 0;

   if( length != 0 )
      memcpy( field, data, length );

   memset( field + length, 0, size - length );

   return 1;
}

/* The length of the text in a field[ size ] AS CHAR of a STRUCT: the bytes before the first zero */
size_t structTextLength( const char *field, size_t size )
{
   const char *end = ( const char * )memchr( field, '\0', size );

   if( end == NULL )
      return size;

   return ( size_t )( end - field );
}

/* Append to a string in place when it is the only owner of its buffer, the buffer grows with a
   reserve, so repeated appends stay linear. Returns 0 and changes nothing when the buffer is shared. */
int stringAppend( ITEM_TEXT *storage, const char *data, size_t length )
{
   size_t need;
   size_t size;

   if( storage->data == NULL || xrefs( storage->data ) != 1 || length > SIZE_MAX / 2 - storage->len )
      return 0;

   need = storage->len + length + 1;
   size = xsize( storage->data );
   if( need > size )
      storage->data = ( char * )xrealloc( storage->data, IIF( size + size / 2 > need, size + size / 2, need ) );

   memcpy( storage->data + storage->len, data, length );
   storage->len += length;
   storage->data[storage->len] = '\0';

   return 1;
}

/* Put the text a DLL call wrote into the box */
void boxNativeStringStore( BOX *box, const char *data, size_t length )
{
   ITEM owned __attribute__( ( cleanup( ItemClear ) ) ) = { IT_STRING, { 0 } };

   stringStore( &owned.u.string, data, length );
   if( box->reference != NULL )
      ItemCopy( box->reference, &owned );

   if( box->nativeStorage != &box->item.u.string )
      stringStore( box->nativeStorage, owned.u.string.data, owned.u.string.len );

   ItemClear( &box->item );
   box->item = owned;
   owned = ( ITEM )ITEM_NIL_INIT;
}

/* Put the value a DLL call wrote into the box */
void boxNativeStore( BOX *box, uint64_t bits )
{
   ITEM value = nativeItem( box->nativeType, bits );

   if( box->reference != NULL )
   {
      ItemCopy( box->reference, &value );
   }

   size_t size = IIF( box->nativeType == 1, 1, ( box->nativeType & 0xff ) / 8 );

   memcpy( box->nativeStorage, &bits, size );
   box->nativeValue = bits;
   box->item = value;
}

/* The C storage of a native box for the DLL call */
void *boxNativeData( BOX *box )
{
   if( box->nativeType == 0x400 )
   {
      const ITEM *source = IIF( box->owner != NULL, boxItem( box->owner ), box->reference );
      ITEM value = { IT_STRING, { 0 } };

      if( source == NULL && box->nativeStorage != &box->item.u.string )
      {
         value.u.string = *( ITEM_TEXT * )box->nativeStorage;
         source = &value;
      }

      if( source != NULL )
      {
         nativeBits( box->nativeType, source );
         ITEM copy = ITEM_NIL_INIT;

         ItemCopy( &copy, source );
         ItemClear( &box->item );
         box->item = copy;
      }
      return &box->item.u.string;
   }

   if( box->reference != NULL )
   {
      const ITEM *source = IIF( box->owner != NULL, boxItem( box->owner ), box->reference );

      box->nativeValue = nativeBits( box->nativeType, source );
   }
   else
   {
      uint64_t bits = 0;
      size_t size = IIF( box->nativeType == 1, 1, ( box->nativeType & 0xff ) / 8 );

      memcpy( &bits, box->nativeStorage, size );
      box->nativeValue = bits;
   }

   box->item = nativeItem( box->nativeType, box->nativeValue );

   return box->nativeStorage;
}

/* Bind a native box to a value or a variable */
void boxNativeBind( BOX *box, const ITEM *value, int byReference )
{
   uint64_t bits = nativeBits( box->nativeType, value );

   if( byReference )
   {
      GC_NODE *node = gcFind( value );

      if( node != NULL && node->kind == GC_BOX )
      {
         BOX *owner = ( BOX * )node->value;

         if( owner->nativeType != 0 && owner->nativeType != box->nativeType )
         {
            ITEM error __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

            errorRaiseNamed( &error, 3107, "typed reference type mismatch" );
         }

         box->owner = owner;
         boxRetain( owner );
      }

      box->reference = ( ITEM * )value;
   }

   if( box->nativeType == 0x400 )
      boxNativeStringStore( box, value->u.string.data, value->u.string.len );
   else
   {
      box->nativeValue = bits;
      box->item = nativeItem( box->nativeType, bits );
   }
}

/* The storage of a STRUCT for a native box */
void boxNativeStorage( BOX *box, void *storage )
{
   box->nativeStorage = storage;
}

/* ---------------------------------------------------------------------------------------------
   Code blocks
   --------------------------------------------------------------------------------------------- */

/* Add a reference to a block */
static void blockRetain( BLOCK *block )
{
   ++block->refs;
}

/* Drop a reference to a block */
static void blockRelease( BLOCK *block )
{
   gcReleased( block, --block->refs );
}

/* Release a block: its captured boxes and self */
static void blockDrop( BLOCK **block )
{
   blockRelease( *block );
}

/* A new block of function with the boxes it captures */
static void itemBlockInto( CALL_CTX *ctx, ITEM *destination, BLOCKFUNC function, ITEM *const *env, int envLen,
                           int lexical )
{
   BLOCK *block;
   int i;

   if( envLen < 0 )
      return;

   block = ( BLOCK * )xgrab( sizeof( BLOCK ) );
   block->refs = 1;
   block->func = function;
   block->envLen = envLen;
   block->env = NULL;
   block->lexical = lexical;
   block->context = ( METHOD_CONTEXT ){ 0 };
   block->self = ( ITEM )ITEM_NIL_INIT;
   if( lexical )
   {
      const METHOD_CONTEXT *method = objMethodContext( ctx );

      if( method != NULL )
      {
         block->context = *method;
         block->context.previous = NULL;
         block->context.self = NULL;
         block->context.attemptedMessage = NULL;
         if( method->self != NULL )
            ItemCopy( &block->self, method->self );
      }
   }

   if( envLen > 0 )
   {
      block->env = ( ITEM ** )xgrabArray( ( size_t )envLen, sizeof( ITEM * ) );

      for( i = 0; i < envLen; ++i )
      {
         block->env[i] = env[i];
         boxRetain( ( BOX * )env[i] );
      }
   }

   gcRegister( block, &block->refs, GC_BLOCK );
   ItemReplace( destination, ( ITEM ){ IT_BLOCK, { .block = block } } );
}

/* A new block */
void ItemBlockInto( CALL_CTX *ctx, ITEM *destination, BLOCKFUNC function, ITEM *const *env, int envLen )
{
   itemBlockInto( ctx, destination, function, env, envLen, 0 );
}

/* A new block made in a method: it keeps the method context */
void ItemClosureInto( CALL_CTX *ctx, ITEM *destination, BLOCKFUNC function, ITEM *const *env, int envLen )
{
   itemBlockInto( ctx, destination, function, env, envLen, 1 );
}

/* Eval() of a block */
void evalBlock( CALL_CTX *ctx, ITEM *result, const ITEM *blockItem, int32_t argc, const ARG *args )
{
   BLOCK *block;
   int32_t i;

   if( result == NULL )
      return;

   if( blockItem == NULL || blockItem->type != IT_BLOCK || blockItem->u.block == NULL )
   {
      errorRaiseNamed( result, 3000, "block evaluation" );
      return;
   }

   if( argc < 0 || ( argc > 0 && args == NULL ) )
   {
      errorRaiseNamed( result, 3003, "block evaluation" );
      return;
   }

   for( i = 0; i < argc; ++i )
   {
      if( args[i].value == NULL )
      {
         errorRaiseNamed( result, 3003, "block evaluation" );
         return;
      }
   }

   block = ( BLOCK * )blockItem->u.block;
   blockRetain( block );
   BLOCK *held __attribute__( ( cleanup( blockDrop ) ) ) = block;

   ItemClear( result );
   if( block->lexical )
      objEvalClosure( block->func, result, argc, args, block->env, &block->context, &block->self );
   else
   {
      CALL_CTX call = { args, argc, result, ctx->self, ctx->methodContext };

      block->func( &call, block->env );
   }
}

/* ---------------------------------------------------------------------------------------------
   Items
   --------------------------------------------------------------------------------------------- */

/* Clear an item and put a value into it */
void ItemReplace( ITEM *destination, ITEM value )
{
   unsigned int depth __attribute__( ( cleanup( gcRestore ) ) ) = gcPauseDepth++;

   for( BOX *box = nativeBoxes; box != NULL; box = box->nativeNext )
   {
      if( &box->item == destination )
      {
         ITEM owned __attribute__( ( cleanup( ItemClear ) ) ) = value;
         uint64_t bits = nativeBits( box->nativeType, &owned );

         if( box->nativeType == 0x400 )
            boxNativeStringStore( box, owned.u.string.data, owned.u.string.len );
         else
            boxNativeStore( box, bits );
         return;
      }
   }

   ItemClear( destination );
   *destination = value;
}

/* A number as a double, 0 for other values */
double ItemAsDouble( const ITEM *item )
{
   if( item == NULL )
      return 0.0;

   if( item->type == IT_DOUBLE )
      return item->u.dbl;

   if( item->type == IT_INTEGER )
      return ( double )item->u.integer;

   if( item->type == IT_UINT64 )
      return ( double )item->u.unsignedInteger;

   return 0.0;
}

/* A number as an integer, 0 for other values */
int64_t ItemAsInt64( const ITEM *item )
{
   if( item == NULL )
      return 0;

   if( item->type == IT_INTEGER )
      return item->u.integer;

   if( item->type == IT_UINT64 )
   {
      if( item->u.unsignedInteger > INT64_MAX )
      {
         ITEM error __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

         errorRaiseNamed( &error, 3105, "UINT64 to INT64" );
      }
      return ( int64_t )item->u.unsignedInteger;
   }

   if( item->type == IT_DOUBLE )
      return ( int64_t )item->u.dbl;

   return 0;
}

static int itemSetInteger( ITEM *item, int64_t value )
{
   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_INTEGER, { .integer = value } } );

   return 1;
}

static int itemSetDate( ITEM *item, long julian )
{
   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_DATE, { .integer = julian } } );

   return 1;
}

static int itemSetDouble( ITEM *item, double value )
{
   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_DOUBLE, { .dbl = value } } );

   return 1;
}

static int itemSetLogical( ITEM *item, int value )
{
   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_LOGICAL, { .logical = IIF( value, 1, 0 ) } } );

   return 1;
}

static int itemSetString( ITEM *item, const char *value, size_t length )
{
   char *copy;

   if( item == NULL )
      return 0;

   if( value == NULL )
   {
      value = "";
      length = 0;
   }

   copy = ( char * )xgrab( length + 1 );
   memcpy( copy, value, length );
   copy[length] = '\0';
   ItemReplace( item, ( ITEM ){ IT_STRING, { .string = { copy, length } } } );

   return 1;
}

static int itemSetStringBuffer( ITEM *item, char *value, size_t length )
{
   if( item == NULL )
      return 0;

   ItemPutStringBuffer( item, value, length );

   return 1;
}

/* Assign a value to a typed or untyped item, 0 after an error */
int ItemAssign( CALL_CTX *ctx, ITEM *destination, const ITEM *source )
{
   ITEM result __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( destination == NULL || source == NULL )
      return 0;

   if( objHasOperator( destination, OO_OP_ASSIGN ) )
   {
      int success = objOperatorCall( ctx, OO_OP_ASSIGN, &result, destination, source, NULL );

      if( success )
         ItemCopy( destination, &result );

      ItemClear( &result );
      return success;
   }

   ItemCopy( destination, source );

   return 1;
}

/* Release the value of an item, the item becomes NIL */
void ItemClear( ITEM *item )
{
   ITEM old;

   old = *item;
   *item = ( ITEM )ITEM_NIL_INIT;

   switch( old.type )
   {
   case IT_STRING:
      xrelease( old.u.string.data );
      break;

   case IT_ARRAY:
      gcReleased( old.u.array, --( ( ARR * )old.u.array )->refs );
      break;

   case IT_HASH:
      gcReleased( old.u.pointer, --( ( HASH * )old.u.pointer )->refs );
      break;

   case IT_STRUCT:
      structRelease( old.u.structure );
      break;

   case IT_BLOCK:
      blockRelease( ( BLOCK * )old.u.block );
      break;

   case IT_GCPOINTER:
      gcReleased( old.u.pointer, --*gcFind( old.u.pointer )->refs );
      break;

   default:
      break;
   }
}

/* Copy a value into an item, references are counted */
void ItemCopy( ITEM *destination, const ITEM *source )
{
   ITEM copy = ITEM_NIL_INIT;

   if( destination == source )
      return;

   switch( source->type )
   {
   case IT_LOGICAL:
      copy.type = IT_LOGICAL;
      copy.u.logical = source->u.logical;
      break;

   case IT_INTEGER:
   case IT_UINT64:
      copy.type = source->type;
      copy.u.unsignedInteger = source->u.unsignedInteger;
      break;

   case IT_DOUBLE:
      copy.type = IT_DOUBLE;
      copy.u.dbl = source->u.dbl;
      break;

   case IT_DATE:
      copy.type = IT_DATE;
      copy.u.integer = source->u.integer;
      break;

   case IT_STRING:
      copy.type = IT_STRING;
      copy.u.string.len = source->u.string.len;
      if( source->u.string.data != NULL )
         copy.u.string.data = ( char * )xretain( source->u.string.data );
      else
         copy.u.string.data = ( char * )xmemdup( "", 1 );
      break;

   case IT_ARRAY:
      copy.type = IT_ARRAY;
      copy.u.array = source->u.array;
      ++( ( ARR * )copy.u.array )->refs;
      break;

   case IT_HASH:
      copy.type = IT_HASH;
      copy.u.pointer = source->u.pointer;
      ++( ( HASH * )copy.u.pointer )->refs;
      break;

   case IT_STRUCT:
      copy.type = IT_STRUCT;
      copy.u.structure = source->u.structure;
      structRetain( copy.u.structure );
      break;

   case IT_BLOCK:
      copy.type = IT_BLOCK;
      copy.u.block = source->u.block;
      blockRetain( ( BLOCK * )copy.u.block );
      break;

   case IT_POINTER:
      copy.type = IT_POINTER;
      copy.u.pointer = source->u.pointer;
      break;

   case IT_GCPOINTER:
      copy = *source;
      ++*gcFind( copy.u.pointer )->refs;
      break;

   default:
      break;
   }

   ItemReplace( destination, copy );
}

/* Add a reference to a STRUCT */
void structRetain( void *structure )
{
   ++( ( STRUCT * )structure )->refs;
}

/* Drop a reference to a STRUCT, the last one releases its fields and frees it */
void structRelease( void *structure )
{
   gcReleased( structure, --( ( STRUCT * )structure )->refs );
}

/* A new item allocated by xgrab(), with a copy of source or NIL */
ITEM *ItemNew( const ITEM *source )
{
   ITEM *item = ( ITEM * )xgrab( sizeof( ITEM ) );

   *item = ( ITEM )ITEM_NIL_INIT;
   if( source != NULL )
      ItemCopy( item, source );

   return item;
}

/* The item to fill, a new one for NULL */
static ITEM *itemTarget( ITEM *item )
{
   return IIF( item != NULL, item, ItemNew( NULL ) );
}

/* Put a logical value */
ITEM *ItemPutL( ITEM *item, int value )
{
   item = itemTarget( item );
   itemSetLogical( item, value );

   return item;
}

/* Put an integer */
ITEM *ItemPutNI( ITEM *item, int value )
{
   return ItemPutNInt( item, value );
}

/* Put an integer */
ITEM *ItemPutNInt( ITEM *item, int64_t value )
{
   item = itemTarget( item );
   itemSetInteger( item, value );

   return item;
}

/* Put a double */
ITEM *ItemPutND( ITEM *item, double value )
{
   item = itemTarget( item );
   itemSetDouble( item, value );

   return item;
}

/* A logical value, 0 for other values */
int ItemGetL( const ITEM *item )
{
   return item != NULL && item->type == IT_LOGICAL && item->u.logical;
}

/* A number as int */
int ItemGetNI( const ITEM *item )
{
   return ( int )ItemGetNInt( item );
}

/* A number as int64_t */
int64_t ItemGetNInt( const ITEM *item )
{
   if( item == NULL )
      return 0;

   if( item->type == IT_INTEGER )
      return item->u.integer;

   if( item->type == IT_UINT64 )
      return ( int64_t )item->u.unsignedInteger;

   if( item->type == IT_DOUBLE )
      return ( int64_t )item->u.dbl;

   return 0;
}

/* A number as double */
double ItemGetND( const ITEM *item )
{
   if( item == NULL )
      return 0.0;

   if( item->type == IT_DOUBLE )
      return item->u.dbl;

   if( item->type == IT_UINT64 )
      return ( double )item->u.unsignedInteger;

   return IIF( item->type == IT_INTEGER, ( double )item->u.integer, 0.0 );
}

/* Put a copy of a C string */
ITEM *ItemPutC( ITEM *item, const char *value )
{
   return ItemPutCL( item, value, IIF( value != NULL, strlen( value ), 0 ) );
}

/* Put a copy of length bytes */
ITEM *ItemPutCL( ITEM *item, const char *value, size_t length )
{
   item = itemTarget( item );
   itemSetString( item, value, length );

   return item;
}

/* Put a C string allocated by xgrab(), the item takes it */
ITEM *ItemPutCPtr( ITEM *item, char *value )
{
   return ItemPutCLPtr( item, value, IIF( value != NULL, strlen( value ), 0 ) );
}

/* Put length bytes allocated by xgrab(), the item takes them */
ITEM *ItemPutCLPtr( ITEM *item, char *value, size_t length )
{
   item = itemTarget( item );
   ItemPutStringBuffer( item, value, length );

   return item;
}

/* Put a copy of a UTF-8 string */
ITEM *ItemPutStrUTF8( ITEM *item, const char *value )
{
   return ItemPutC( item, value );
}

/* The text of a string, "" for other values */
const char *ItemGetCPtr( const ITEM *item )
{
   return IIF( item != NULL && item->type == IT_STRING, item->u.string.data, "" );
}

/* The length of a string, 0 for other values */
size_t ItemGetCLen( const ITEM *item )
{
   return IIF( item != NULL && item->type == IT_STRING, item->u.string.len, 0 );
}

/* The UTF-8 text of a string, the handle is released by xstrfree() */
const char *itemGetStrUTF8( const ITEM *item, void **handle, size_t *length )
{
   const char *text = ItemGetCPtr( item );
   size_t size = ItemGetCLen( item );

   if( length != NULL )
      *length = size;

   if( handle != NULL )
   {
      char *copy = ( char * )xgrab( size + 1 );

      memcpy( copy, text, size );
      copy[size] = '\0';
      *handle = copy;
      return copy;
   }

   return text;
}

/* Release the handle of itemGetStrUTF8() */
void xstrfree( void *handle )
{
   if( handle != NULL )
      xfree( handle );
}

/* Put a pointer that the item does not own */
ITEM *ItemPutPtr( ITEM *item, void *value )
{
   item = itemTarget( item );
   ItemReplace( item, ( ITEM ){ IT_POINTER, { .pointer = value } } );

   return item;
}

/* A pointer, NULL for other values */
void *ItemGetPtr( const ITEM *item )
{
   return IIF( item != NULL && IS_POINTER( item ), item->u.pointer, NULL );
}

/* Put a block of the garbage collector */
ITEM *ItemPutPtrGC( ITEM *item, void *cargo )
{
   GC_NODE *node = gcFind( cargo );
   ITEM value = ITEM_NIL_INIT;

   if( node == NULL || node->kind != GC_CARGO || node->finalized )
   {
      if( item != NULL )
         errorRaiseNamed( item, 3000, "managed pointer" );
      return NULL;
   }

   if( item == NULL )
      item = ItemNew( NULL );

   ++*node->refs;
   if( node->initialLock )
   {
      --node->locks;
      node->initialLock = 0;
   }

   value.type = IT_GCPOINTER;
   value.u.pointer = cargo;
   ItemReplace( item, value );

   return item;
}

/* The block of the garbage collector with these functions, NULL for other values */
void *ItemGetPtrGC( const ITEM *item, const GC_FUNCS *functions )
{
   GC_NODE *node;

   if( item == NULL || item->type != IT_GCPOINTER )
      return NULL;

   node = gcFind( item->u.pointer );

   return IIF( node != NULL && !node->finalized && ( functions == NULL || node->functions == functions ), node->value,
               NULL );
}

/* Release an item of ItemNew() */
void ItemRelease( ITEM *item )
{
   if( item != NULL )
   {
      ItemClear( item );
      xfree( item );
   }
}

/* Return a copy of a value */
void ItemReturn( CALL_CTX *ctx, const ITEM *item )
{
   if( item != NULL )
      ItemCopy( ctx->result, item );
   else
      ret( ctx );
}

/* The length of a string, 0 for other values */
size_t ItemStringLength( const ITEM *item )
{
   return IIF( item->type == IT_STRING, item->u.string.len, 0 );
}

/* Put a buffer of xgrab() with a zero after length bytes, the item takes it */
void ItemPutStringBuffer( ITEM *item, char *value, size_t length )
{
   if( value == NULL )
   {
      value = ( char * )xgrab( 1 );
      value[0] = '\0';
      length = 0;
   }
   else
   {
      value = ( char * )xrealloc( value, length + 1 );
      value[length] = '\0';
   }

   ItemReplace( item, ( ITEM ){ IT_STRING, { .string = { value, length } } } );
}

/* A logical value into *result, 0 for other values */
int ItemLogical( const ITEM *value, int *result )
{
   if( value->type != IT_LOGICAL )
      return 0;

   *result = value->u.logical != 0;

   return 1;
}

/* ---------------------------------------------------------------------------------------------
   Errors
   --------------------------------------------------------------------------------------------- */

/* Set the error handler of C code, returns the previous one */
ERROR_HANDLER errorSetHandler( ERROR_HANDLER handler )
{
   ERROR_HANDLER previous = errorHandler;

   errorHandler = handler;

   return previous;
}

/* Is an error waiting? */
int errorCaught( void )
{
   return breakActive || caughtError != NULL;
}

/* The error that is waiting, NULL without one */
const ERROR_INFO *errorPeek( void )
{
   return IIF( caughtError != NULL, caughtError, activeError );
}

/* Release an error of errorClone() */
void errorFree( ERROR_INFO *error )
{
   if( error != NULL )
   {
      ItemClear( &error->arguments[0] );
      ItemClear( &error->arguments[1] );
      ItemClear( &error->object );
      xfree( error );
   }
}

/* The cleanup of an error */
static void errorDrop( ERROR_INFO **error )
{
   errorFree( *error );
}

/* The bytes of the three texts of a definition with their zeros, 0 for NULL */
static size_t errorTextsSize( const ERROR_DEF *def )
{
   if( def == NULL )
      return 0;

   return strlen( def->subSystem ) + strlen( def->description ) + strlen( def->operation ) + 3;
}

/* A copy of an error with its definition and texts in one block */
ERROR_INFO *errorClone( const ERROR_INFO *error )
{
   const ERROR_DEF *def = error->definition;
   size_t len = errorTextsSize( def );
   ERROR_INFO *copy = ( ERROR_INFO * )xgrab( sizeof( ERROR_INFO ) + sizeof( ERROR_DEF ) + len );

   *copy = *error;
   copy->arguments[0] = ( ITEM )ITEM_NIL_INIT;
   copy->arguments[1] = ( ITEM )ITEM_NIL_INIT;
   copy->object = ( ITEM )ITEM_NIL_INIT;
   if( def != NULL )
   {
      ERROR_DEF *owned = ( ERROR_DEF * )( copy + 1 );
      char *text = ( char * )( owned + 1 );

      *owned = *def;
      size_t length = strlen( def->subSystem ) + 1;

      memcpy( text, def->subSystem, length );
      owned->subSystem = text;
      text += length;
      length = strlen( def->description ) + 1;
      memcpy( text, def->description, length );
      owned->description = text;
      text += length;
      length = strlen( def->operation ) + 1;
      memcpy( text, def->operation, length );
      owned->operation = text;
      copy->definition = owned;
   }

   ItemCopy( &copy->arguments[0], &error->arguments[0] );
   ItemCopy( &copy->arguments[1], &error->arguments[1] );
   ItemCopy( &copy->object, &error->object );

   return copy;
}

/* Forget the error and the BREAK that wait */
void errorClear( void )
{
   do
   {
      ERRCTX saved = errorSave();

      activeError = saved.active;
      errorFree( saved.caught );
      ItemClear( &saved.value );
   } while( errorCaught() );
}

/* Keep a BREAK to raise it again later */
void breakPut( ITEM *value )
{
   ERRCTX saved = errorSave();

   activeError = saved.active;
   breakValue = *value;
   *value = ( ITEM )ITEM_NIL_INIT;
   breakActive = 1;
   errorFree( saved.caught );
   ItemClear( &saved.value );
}

/* Keep an error to raise it again later */
void errorPut( ERROR_INFO *error )
{
   ERRCTX saved = errorSave();

   activeError = saved.active;
   caughtError = error;
   errorFree( saved.caught );
   ItemClear( &saved.value );
}

static _Thread_local TRACE *trace;

/* A function starts: its frame for ProcName() and the error report */
void traceEnter( TRACE *frame, const char *function )
{
   frame->prev = trace;
   frame->location = NULL;
   frame->function = function;
   frame->line = 0;
   trace = frame;
}

/* A function ends */
void traceLeave( TRACE *frame )
{
   trace = frame->prev;
}

/* The frame level steps above the function that calls, NULL above the first */
static const TRACE *traceFrame( int64_t level )
{
   const TRACE *frame = trace;

   while( frame != NULL && level-- > 0 )
      frame = frame->prev;

   return frame;
}

/* ProcName( [nLevel] ): the name of the function nLevel steps above, "" above the first */
void procName( CALL_CTX *ctx )
{
   const TRACE *frame = traceFrame( parnintdef( ctx, 1, 0 ) );

   retc( ctx, IIF( frame != NULL, frame->function, "" ) );
}

/* ProcLine( [nLevel] ): the line of the call the function nLevel steps above makes, 0 above the first */
void procLine( CALL_CTX *ctx )
{
   const TRACE *frame = traceFrame( parnintdef( ctx, 1, 0 ) );

   retni( ctx, IIF( frame != NULL, frame->line, 0 ) );
}

/* The trace of an error: the frames from the function that raised it to Main() */
static void errorTrace( ERROR_INFO *error )
{
   const TRACE *frame;

   error->traceCount = 0;
   for( frame = trace; frame != NULL && error->traceCount < ERROR_TRACE_MAX; frame = frame->prev )
   {
      error->traceFunctions[error->traceCount] = frame->function;
      error->traceLocations[error->traceCount] = frame->location;
      ++error->traceCount;
   }
}

/* Report the error that waits on stderr, with the place it was raised at */
void errorReport( void )
{
   if( errorReported || ( !breakActive && caughtError == NULL ) )
      return;

   /* The report starts on its own line, also after QQOut() or QOut() text without a trailing newline. */
   if( outputMidLine )
   {
      fflush( stdout );
      fputs( eol(), stderr );
      outputMidLine = 0;
   }

   if( caughtError == NULL )
      fprintf( stderr, "BREAK without a matching BEGIN SEQUENCE%s", eol() );
   else
   {
      const ERROR_DEF *def = caughtError->definition;

      if( caughtError->recoveryFailure )
         fprintf( stderr, "Error recovery failure: %s%s", IIF( def, def->operation, "unknown error code" ), eol() );
      else
      {
         const char *handler = IIF( caughtError->handlerFailed, " (error in handler)", "" );

         fprintf( stderr, "Error %s/%d  %s: %s%s%s", def->subSystem, def->subCode, def->description, def->operation,
                  handler, eol() );
      }

      for( int i = 0; i < caughtError->traceCount; ++i )
      {
         if( caughtError->traceLocations[i] != NULL )
            fprintf( stderr, "Called from %s (%s)%s", caughtError->traceFunctions[i], caughtError->traceLocations[i], eol() );
         else
            fprintf( stderr, "Called from %s%s", caughtError->traceFunctions[i], eol() );
      }
   }

   errorReported = 1;
}

/* The answer of the runtime when there is no ErrorBlock(): zero for a division by zero, else propagate */
static ERROR_ACTION errorInitial( const ERROR_INFO *error, ITEM *value )
{
   int code = error->definition->subCode;
   int integers;

   if( code != 1340 && code != 1341 )
      return ERROR_PROPAGATE;

   integers = error->argumentCount == 2 && error->arguments[0].type == IT_INTEGER;
   integers = integers && error->arguments[1].type == IT_INTEGER;
   if( code == 1341 && integers )
   {
      value->type = IT_INTEGER;
      value->u.integer = 0;
   }
   else
   {
      value->type = IT_DOUBLE;
      value->u.dbl = 0.0;
   }

   return ERROR_SUBSTITUTE;
}

/* The ErrorBlock() of a program that sets none */
static void defaultErrorBlock( CALL_CTX *ctx, ITEM *const *env )
{
   UNUSED( env );
   defaultPropagate = activeError == NULL || errorInitial( activeError, ctx->result ) == ERROR_PROPAGATE;
}

/* ErrorBlock() without an argument */
void errorBlockGet( CALL_CTX *ctx, ITEM *result )
{
   if( errorBlock.type == IT_BLOCK )
      ItemCopy( result, &errorBlock );
   else
      ItemBlockInto( ctx, result, defaultErrorBlock, NULL, 0 );
}

/* ErrorBlock( bNew ): returns the previous block */
void errorBlockSet( CALL_CTX *ctx, ITEM *result, const ITEM *block )
{
   ITEM replacement __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( block == NULL || block->type != IT_BLOCK )
   {
      errorRaiseNamed( result, 3000, "ERRORBLOCK expects a code block" );
      return;
   }

   ItemCopy( &replacement, block );
   errorBlockGet( ctx, result );
   ItemCopy( &errorBlock, &replacement );
}

/* Forget the ErrorBlock() */
void errorBlockClear( void )
{
   ItemClear( &errorBlock );
}

/* Program exit code set by ErrorLevel(), used when Main does not return a number and on QUIT */
int errorLevelGet( void )
{
   return errorLevel;
}

/* ErrorLevel( nNew ) */
void errorLevelSet( int level )
{
   errorLevel = level;
}

/* Evaluate the ErrorBlock() with the Error object */
static ERROR_ACTION callErrorBlock( const ERROR_INFO *error, ITEM *substitute )
{
   CALL_CTX ctx = { 0 };

   int previous __attribute__( ( cleanup( propagateRestore ) ) ) = defaultPropagate;
   ITEM object __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ARG argument = { &object, 0 };
   ERROR_ACTION action;

   defaultPropagate = 0;
   ItemCopy( &block, &errorBlock );
   if( errorObject( &ctx, &object, error ) )
      evalBlock( &ctx, substitute, &block, 1, &argument );
   else
      defaultPropagate = 1;

   if( !defaultPropagate && error->canDefault && substitute->type == IT_LOGICAL && !substitute->u.logical )
      action = ERROR_DEFAULT;
   else
      action = IIF( defaultPropagate || !error->definition->canSubstitute, ERROR_PROPAGATE, ERROR_SUBSTITUTE );

   ItemClear( &block );
   ItemClear( &object );

   return action;
}

/* Object is the Error object of Throw(), the error block receives it unchanged */
static int errorRaiseEvent( ITEM *result, int subCode, const ITEM *a, const ITEM *b, const char *operation,
                            const ERROR_DEF *definition, int canDefault, const ITEM *object )
{
   ERROR_INFO *error __attribute__( ( cleanup( errorDrop ) ) ) = NULL;
   ITEM substitute __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ERROR_ACTION action = ERROR_PROPAGATE;
   size_t i;

   if( activeError != NULL )
   {
      activeError->handlerFailed = 1;
      ItemClear( result );
      errorThrow( errorClone( activeError ) );
   }

   size_t definitionSize = 0;

   if( definition != NULL )
      definitionSize = sizeof( ERROR_DEF ) + errorTextsSize( definition );
   else if( operation )
      definitionSize = sizeof( ERROR_DEF ) + strlen( operation ) + 1;

   error = ( ERROR_INFO * )xgrab( sizeof( ERROR_INFO ) + definitionSize );
   memset( error, 0, sizeof( *error ) );
   error->canDefault = canDefault;
   if( trace != NULL )
   {
      error->location = trace->location;
      error->function = trace->function;
   }

   errorTrace( error );

   if( definition != NULL )
   {
      ERROR_DEF *owned = ( ERROR_DEF * )( error + 1 );
      char *text = ( char * )( owned + 1 );

      *owned = *definition;
      size_t length = strlen( definition->subSystem ) + 1;

      memcpy( text, definition->subSystem, length );
      owned->subSystem = text;
      text += length;
      length = strlen( definition->description ) + 1;
      memcpy( text, definition->description, length );
      owned->description = text;
      text += length;
      length = strlen( definition->operation ) + 1;
      memcpy( text, definition->operation, length );
      owned->operation = text;
      error->definition = owned;
   }
   else
   {
      for( i = 0; i < sizeof( errorDefinitions ) / sizeof( errorDefinitions[0] ); ++i )
      {
         if( errorDefinitions[i].subCode == subCode )
         {
            error->definition = &errorDefinitions[i];
            break;
         }
      }

      if( operation && error->definition )
      {
         ERROR_DEF *owned = ( ERROR_DEF * )( error + 1 );
         char *name = ( char * )( owned + 1 );

         *owned = *error->definition;
         strcpy( name, operation );
         owned->operation = name;
         error->definition = owned;
      }
   }

   if( a != NULL )
      ItemCopy( &error->arguments[error->argumentCount++], a );

   if( b != NULL )
      ItemCopy( &error->arguments[error->argumentCount++], b );

   if( object != NULL )
      ItemCopy( &error->object, object );

   if( error->definition == NULL )
      error->recoveryFailure = 1;
   else
   {
      ERROR_INFO *previous __attribute__( ( cleanup( activeRestore ) ) ) = activeError;
      ERROR_HANDLER handler;
      int allowed;

      activeError = error;

      /* ErrorBlock() first, then a handler of C code, then the default */
      if( errorBlock.type == IT_BLOCK )
         handler = callErrorBlock;
      else if( errorHandler )
         handler = errorHandler;
      else
         handler = errorInitial;

      action = handler( error, &substitute );

      /* The block answered what the error does not allow */
      allowed = action == ERROR_PROPAGATE;
      allowed = allowed || ( action == ERROR_SUBSTITUTE && error->definition->canSubstitute );
      allowed = allowed || ( action == ERROR_DEFAULT && error->canDefault );
      if( !allowed )
         error->recoveryFailure = 1;
   }

   if( action == ERROR_DEFAULT && !error->recoveryFailure )
   {
      ItemClear( result );
      return 1;
   }

   if( action == ERROR_SUBSTITUTE && !error->recoveryFailure )
   {
      ItemCopy( result, &substitute );
      ItemClear( &substitute );
      return 1;
   }

   ItemClear( &substitute );
   ItemClear( result );
   ERROR_INFO *raised = error;

   error = NULL;
   errorThrow( raised );
}

/* Raise a runtime error of the table by its subcode, with up to two arguments */
int errorRaise( ITEM *result, int subCode, const ITEM *a, const ITEM *b )
{
   return errorRaiseEvent( result, subCode, a, b, NULL, NULL, 0, NULL );
}

/* Raise a runtime error of the table by its subcode, with the name of the operation */
int errorRaiseNamed( ITEM *result, int subCode, const char *operation )
{
   return errorRaiseEvent( result, subCode, NULL, NULL, operation, NULL, 0, NULL );
}

/* Raise a runtime error of a definition */
int errorRaiseDefinition( ITEM *result, const ERROR_DEF *definition, const ITEM *a, const ITEM *b )
{
   int subCode = IIF( definition != NULL, definition->subCode, 0 );

   return errorRaiseEvent( result, subCode, a, b, NULL, definition, 0, NULL );
}

/* Raise a runtime error of a definition that can default */
int errorRaiseDefaultDefinition( ITEM *result, const ERROR_DEF *definition, const ITEM *a, const ITEM *b )
{
   int subCode = IIF( definition != NULL, definition->subCode, 0 );

   return errorRaiseEvent( result, subCode, a, b, NULL, definition, 1, NULL );
}

/* Throw( oError ): the texts of the definition point into the object, which lives through the call */
int errorRaiseObject( ITEM *result, const ITEM *object )
{
   ERROR_DEF definition;
   int canDefault = ArrayGetL( object, ERR_CANDEFAULT );

   definition.severity = ArrayGetNI( object, ERR_SEVERITY );
   definition.genCode = ArrayGetNI( object, ERR_GENCODE );
   definition.subCode = ArrayGetNI( object, ERR_SUBCODE );
   definition.canSubstitute = ArrayGetL( object, ERR_CANSUBSTITUTE );
   definition.subSystem = ArrayGetCPtr( object, ERR_SUBSYSTEM );
   definition.description = ArrayGetCPtr( object, ERR_DESCRIPTION );
   definition.operation = ArrayGetCPtr( object, ERR_OPERATION );

   return errorRaiseEvent( result, definition.subCode, NULL, NULL, NULL, &definition, canDefault, object );
}

/* The logical result of a condition, error 1066 when it is not logical */
int errorCondition( const ITEM *value )
{
   ITEM unused __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   int logical;

   if( ItemLogical( value, &logical ) )
      return logical;

   errorRaise( &unused, 1066, value, NULL );
   ItemClear( &unused );

   return 0;
}

/* ---------------------------------------------------------------------------------------------
   Parameter API
   --------------------------------------------------------------------------------------------- */

/* PCount(): the number of arguments */
int pcount( CALL_CTX *ctx )
{
   return ctx->argc;
}

/* Argument n when it has one of the types, NULL otherwise */
const ITEM *param( CALL_CTX *ctx, int n, ITEMTYPE type )
{
   const ITEM *item = paritem( ctx, n );

   if( item == NULL )
      return NULL;

   if( type == IT_ANY || IIF( type == IT_NIL, IS_NIL( item ), ( ITEM_TYPE( item ) & type ) != 0 ) )
      return item;

   return NULL;
}

/* Argument n for an error message, NIL without it */
const ITEM *paramError( CALL_CTX *ctx, int n )
{
   static const ITEM nilItem = ITEM_NIL_INIT;
   const ITEM *item = paritem( ctx, n );

   return IIF( item != NULL, item, &nilItem );
}

/* The type of argument n */
ITEMTYPE parinfo( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   if( n == 0 )
      return ( ITEMTYPE )ctx->argc;

   if( item == NULL )
      return IT_NIL;

   return ITEM_TYPE( item ) | IIF( ctx->args[n - 1].byReference, IT_BYREF, IT_NIL );
}

/* The type of element index of array argument n, its length for index 0 */
size_t parinfa( CALL_CTX *ctx, int n, size_t index )
{
   const ITEM *array = param( ctx, n, IT_ARRAY );
   const ITEM *item;

   if( array == NULL )
      return 0;

   if( index == 0 )
      return ( size_t )ArrayLen( array );

   item = ArrayGetItemPtr( array, index );

   return IIF( item != NULL, ( size_t )ITEM_TYPE( item ), 0 );
}

/* Is argument n NIL or missing? */
int extIsNil( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   return item == NULL || IS_NIL( item );
}

/* Is argument n an object? */
int extIsObject( CALL_CTX *ctx, int n )
{
   const ITEM *item = param( ctx, n, IT_ARRAY );

   return item != NULL && ArrayIsObject( item );
}

/* Is argument n a number that parnint() can return? Decimals are allowed, parnint() cuts them off. A UINT64
   too large for it raises its own error there */
int extIsInt64( CALL_CTX *ctx, int n )
{
   const ITEM *item = param( ctx, n, IT_NUMERIC );

   return item != NULL && ( !IS_DOUBLE( item ) || ( item->u.dbl >= -0x1p63 && item->u.dbl < 0x1p63 ) );
}

/* Argument n, through a reference, NULL without it */
const ITEM *paritem( CALL_CTX *ctx, int n )
{
   if( n < 1 || n > ctx->argc )
      return NULL;

   return ctx->args[n - 1].value;
}

/* The text of argument n, NULL when it is not a string */
const char *parc( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   if( item == NULL || item->type != IT_STRING )
      return NULL;

   return item->u.string.data;
}

/* The text of argument n, "" when it is not a string */
const char *parcx( CALL_CTX *ctx, int n )
{
   const char *value = parc( ctx, n );

   return IIF( value != NULL, value, "" );
}

/* The length of string argument n */
size_t parclen( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   return IIF( item != NULL && item->type == IT_STRING, item->u.string.len, 0 );
}

/* The length of string argument n with its zero */
size_t parcsiz( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   return IIF( item != NULL && item->type == IT_STRING && ctx->args[n - 1].byReference, item->u.string.len + 1, 0 );
}

/* Date argument n as YYYYMMDD in a static buffer */
const char *pards( CALL_CTX *ctx, int n )
{
   static char date[9];

   return dateToString( pardl( ctx, n ), date );
}

/* Date argument n as YYYYMMDD in date */
char *pardsbuff( CALL_CTX *ctx, char *date, int n )
{
   return dateToString( pardl( ctx, n ), date );
}

/* Date argument n as a Julian day */
long pardl( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   return IIF( item != NULL && item->type == IT_DATE, ( long )item->u.integer, 0 );
}

/* Logical argument n, 0 otherwise */
int parl( CALL_CTX *ctx, int n )
{
   const ITEM *item = paritem( ctx, n );

   if( item == NULL || item->type != IT_LOGICAL )
      return 0;

   return item->u.logical;
}

/* Logical argument n, def without it */
int parldef( CALL_CTX *ctx, int n, int defValue )
{
   const ITEM *item = param( ctx, n, IT_LOGICAL );

   return IIF( item != NULL, item->u.logical, defValue );
}

/* Numeric argument n as double */
double parnd( CALL_CTX *ctx, int n )
{
   return ItemAsDouble( paritem( ctx, n ) );
}

/* Numeric argument n as int64_t */
int64_t parnint( CALL_CTX *ctx, int n )
{
   return ItemAsInt64( paritem( ctx, n ) );
}

/* Numeric argument n as uint64_t */
uint64_t paruint64( CALL_CTX *ctx, int n )
{
   const ITEM *value = paritem( ctx, n );

   return IIF( value != NULL && IS_NUMERIC( value ), nativeBits( 0x100 | 64, value ), 0 );
}

int parni( CALL_CTX *ctx, int n )
{
   return ( int )parnint( ctx, n );
}

int parnidef( CALL_CTX *ctx, int n, int defValue )
{
   return IIF( param( ctx, n, IT_NUMERIC ) != NULL, parni( ctx, n ), defValue );
}

long parnl( CALL_CTX *ctx, int n )
{
   return ( long )parnint( ctx, n );
}

long parnldef( CALL_CTX *ctx, int n, long defValue )
{
   return IIF( param( ctx, n, IT_NUMERIC ) != NULL, parnl( ctx, n ), defValue );
}

long long parnll( CALL_CTX *ctx, int n )
{
   return ( long long )parnint( ctx, n );
}

ptrdiff_t parns( CALL_CTX *ctx, int n )
{
   return ( ptrdiff_t )parnint( ctx, n );
}

ptrdiff_t parnsdef( CALL_CTX *ctx, int n, ptrdiff_t defValue )
{
   return IIF( param( ctx, n, IT_NUMERIC ) != NULL, parns( ctx, n ), defValue );
}

/* Numeric argument n as int64_t, def without it */
int64_t parnintdef( CALL_CTX *ctx, int n, int64_t defValue )
{
   return IIF( param( ctx, n, IT_NUMERIC ) != NULL, parnint( ctx, n ), defValue );
}

/* Pointer argument n */
void *parptr( CALL_CTX *ctx, int n )
{
   const ITEM *item = param( ctx, n, IT_POINTER );

   return IIF( item != NULL, item->u.pointer, NULL );
}

/* ---------------------------------------------------------------------------------------------
   Return API
   --------------------------------------------------------------------------------------------- */

/* Return NIL */
void ret( CALL_CTX *ctx )
{
   ItemClear( ctx->result );
}

void retl( CALL_CTX *ctx, int value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_LOGICAL, { .logical = IIF( value, 1, 0 ) } } );
}

void retni( CALL_CTX *ctx, int value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_INTEGER, { .integer = value } } );
}

void retnl( CALL_CTX *ctx, long value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_INTEGER, { .integer = value } } );
}

void retnll( CALL_CTX *ctx, long long value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_INTEGER, { .integer = value } } );
}

void retns( CALL_CTX *ctx, ptrdiff_t value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_INTEGER, { .integer = value } } );
}

void retnint( CALL_CTX *ctx, int64_t value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_INTEGER, { .integer = value } } );
}

void retuint64( CALL_CTX *ctx, uint64_t value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_UINT64, { .unsignedInteger = value } } );
}

void retnd( CALL_CTX *ctx, double value )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_DOUBLE, { .dbl = value } } );
}

/* Return a copy of a C string */
void retc( CALL_CTX *ctx, const char *value )
{
   retclen( ctx, value, IIF( value != NULL, strlen( value ), 0 ) );
}

/* Return "" */
void retc_null( CALL_CTX *ctx )
{
   retclen( ctx, "", 0 );
}

/* Return a C string of xgrab(), the result takes it */
void retc_buffer( CALL_CTX *ctx, char *value )
{
   retclen_buffer( ctx, value, IIF( value != NULL, strlen( value ), 0 ) );
}

/* Return a copy of length bytes */
void retclen( CALL_CTX *ctx, const char *value, size_t length )
{
   char *copy;

   if( value == NULL )
   {
      value = "";
      length = 0;
   }

   copy = ( char * )xgrab( length + 1 );
   memcpy( copy, value, length );
   copy[length] = '\0';
   ItemReplace( ctx->result, ( ITEM ){ IT_STRING, { .string = { copy, length } } } );
}

/* Return length bytes of xgrab(), the result takes them */
void retclen_buffer( CALL_CTX *ctx, char *value, size_t length )
{
   ItemPutStringBuffer( ctx->result, value, length );
}

/* Return a date of a YYYYMMDD text */
void retds( CALL_CTX *ctx, const char *date )
{
   retdl( ctx, dateUnformat( date, "YYYYMMDD" ) );
}

/* Return a date */
void retd( CALL_CTX *ctx, int year, int month, int day )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_DATE, { .integer = dateEncode( year, month, day ) } } );
}

/* Return a Julian day */
void retdl( CALL_CTX *ctx, long julian )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_DATE, { .integer = julian } } );
}

/* Return a new array of length NIL elements */
void reta( CALL_CTX *ctx, size_t length )
{
   if( length > ( size_t )INT64_MAX || !ArrayNew( ctx->result, ( int64_t )length ) )
      ret( ctx );
}

/* Return a pointer */
void retptr( CALL_CTX *ctx, void *ptr )
{
   ItemReplace( ctx->result, ( ITEM ){ IT_POINTER, { .pointer = ptr } } );
}

/* Return a block of the garbage collector */
void retptrGC( CALL_CTX *ctx, void *ptr )
{
   ItemPutPtrGC( ctx->result, ptr );
}

/* ---------------------------------------------------------------------------------------------
   Store API
   --------------------------------------------------------------------------------------------- */

/* The variable that argument n refers to, NULL when it is not passed by reference */
static ITEM *storeSlot( CALL_CTX *ctx, int n )
{
   if( n < 1 || n > ctx->argc || !ctx->args[n - 1].byReference )
      return NULL;

   return ( ITEM * )ctx->args[n - 1].value;
}

/* Store NIL into argument n passed by reference */
int stor( CALL_CTX *ctx, int n )
{
   ITEM *item = storeSlot( ctx, n );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM )ITEM_NIL_INIT );

   return 1;
}

/* Store a copy of any value into argument n passed by reference */
int storitem( CALL_CTX *ctx, const ITEM *value, int n )
{
   ITEM *item = storeSlot( ctx, n );
   ITEM copy = ITEM_NIL_INIT;

   if( item == NULL )
      return 0;

   ItemCopy( &copy, value );
   ItemReplace( item, copy );

   return 1;
}

int storni( CALL_CTX *ctx, int value, int n )
{
   return itemSetInteger( storeSlot( ctx, n ), value );
}

int stornl( CALL_CTX *ctx, long value, int n )
{
   return itemSetInteger( storeSlot( ctx, n ), value );
}

int stornll( CALL_CTX *ctx, long long value, int n )
{
   return itemSetInteger( storeSlot( ctx, n ), value );
}

int storns( CALL_CTX *ctx, ptrdiff_t value, int n )
{
   return itemSetInteger( storeSlot( ctx, n ), value );
}

int stornint( CALL_CTX *ctx, int64_t value, int n )
{
   return itemSetInteger( storeSlot( ctx, n ), value );
}

int storuint64( CALL_CTX *ctx, uint64_t value, int n )
{
   ITEM *item = storeSlot( ctx, n );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_UINT64, { .unsignedInteger = value } } );

   return 1;
}

int stornd( CALL_CTX *ctx, double value, int n )
{
   return itemSetDouble( storeSlot( ctx, n ), value );
}

/* Store a logical value */
int storl( CALL_CTX *ctx, int value, int n )
{
   return itemSetLogical( storeSlot( ctx, n ), value );
}

/* Store a copy of a C string */
int storc( CALL_CTX *ctx, const char *value, int n )
{
   return storclen( ctx, value, IIF( value != NULL, strlen( value ), 0 ), n );
}

/* Store a copy of length bytes */
int storclen( CALL_CTX *ctx, const char *value, size_t length, int n )
{
   return itemSetString( storeSlot( ctx, n ), value, length );
}

/* Store length bytes of xgrab(), the variable takes them */
int storclen_buffer( CALL_CTX *ctx, char *value, size_t length, int n )
{
   return itemSetStringBuffer( storeSlot( ctx, n ), value, length );
}

/* Store a date of a YYYYMMDD text */
int stords( CALL_CTX *ctx, const char *date, int n )
{
   return itemSetDate( storeSlot( ctx, n ), dateUnformat( date, "YYYYMMDD" ) );
}

/* Store a Julian day */
int stordl( CALL_CTX *ctx, long julian, int n )
{
   return itemSetDate( storeSlot( ctx, n ), julian );
}

/* Store a pointer */
int storptr( CALL_CTX *ctx, void *ptr, int n )
{
   ITEM *item = storeSlot( ctx, n );

   if( item == NULL )
      return 0;

   ItemReplace( item, ( ITEM ){ IT_POINTER, { .pointer = ptr } } );

   return 1;
}

/* Store a block of the garbage collector */
int storptrGC( CALL_CTX *ctx, void *ptr, int n )
{
   ITEM *item = storeSlot( ctx, n );

   return item != NULL && ItemPutPtrGC( item, ptr ) != NULL;
}

/* ---------------------------------------------------------------------------------------------
   Runtime lifecycle
   --------------------------------------------------------------------------------------------- */

/* The generated main() starts and stops only the runtime, the runtime decides which services,
   such as the GT, to bring up. Returns 0 on success. */
#if OS_WINDOWS
static UINT consoleInputCP = 0;
static UINT consoleOutputCP = 0;
#endif

/* The start of the runtime: a UTF-8 console on Windows and the screen */
int runtimeInit( void )
{
#if OS_WINDOWS
   /* xDev uses UTF-8 at both Windows console boundaries. Redirected streams remain binary. */
   _setmode( _fileno( stdout ), _O_BINARY );
   _setmode( _fileno( stderr ), _O_BINARY );
   consoleInputCP = GetConsoleCP();
   consoleOutputCP = GetConsoleOutputCP();
   if( consoleInputCP != 0 )
      SetConsoleCP( CP_UTF8 );

   if( consoleOutputCP != 0 )
      SetConsoleOutputCP( CP_UTF8 );
#endif

   return gtInit( 0, 1, 2 );
}

/* The end of the runtime */
void runtimeExit( void )
{
   fileAreasExit();
   gtExit();
#if OS_WINDOWS
   if( consoleInputCP != 0 )
      SetConsoleCP( consoleInputCP );

   if( consoleOutputCP != 0 )
      SetConsoleOutputCP( consoleOutputCP );
#endif
}

/* ---------------------------------------------------------------------------------------------
   System
   --------------------------------------------------------------------------------------------- */

/* Durations are ticks of 1/18.2 second. Without a sound for the frequency (Windows
   sounds 37 to 32767 Hz, other systems have no speaker access) the time still passes. */
void sysTone( double frequency, double ticks )
{
   unsigned int ms = IIF( ticks > 0, ( unsigned int )( ticks * 1000.0 / 18.2 ), 0 );

#if OS_WINDOWS
   if( frequency >= 37 && frequency <= 32767 )
      Beep( ( DWORD )frequency, ms );
   else
      Sleep( ms );
#else
   UNUSED( frequency );
   usleep( ( useconds_t )ms * 1000 );
#endif
}

/* Seconds may have a fraction, zero or less returns at once */
void sysSleep( double seconds )
{
#if OS_WINDOWS
   if( seconds > 0 )
      Sleep( ( DWORD )( seconds * 1000.0 ) );
#else
   struct timespec pause;

   if( seconds > 0 )
   {
      pause.tv_sec = ( time_t )seconds;
      pause.tv_nsec = ( long )( ( seconds - ( double )pause.tv_sec ) * 1000000000.0 );
      nanosleep( &pause, NULL );
   }
#endif
}

/* Processor seconds used by the program: 1 user, 2 system, any other value both, 11, 12 and 13 add the
   finished child processes, which only the Unix systems report */
double sysCpuTime( int which )
{
   int children = which > 10;
   double user, system;

#if OS_WINDOWS
   FILETIME creation, exit, kernel, userTime;
   ULARGE_INTEGER value;

   if( !GetProcessTimes( GetCurrentProcess(), &creation, &exit, &kernel, &userTime ) )
      return 0;

   value.LowPart = userTime.dwLowDateTime;
   value.HighPart = userTime.dwHighDateTime;
   user = ( double )value.QuadPart / 10000000.0;
   value.LowPart = kernel.dwLowDateTime;
   value.HighPart = kernel.dwHighDateTime;
   system = ( double )value.QuadPart / 10000000.0;
   UNUSED( children );
#else
   struct rusage usage;

   if( getrusage( RUSAGE_SELF, &usage ) != 0 )
      return 0;

   user = ( double )usage.ru_utime.tv_sec + ( double )usage.ru_utime.tv_usec / 1000000.0;
   system = ( double )usage.ru_stime.tv_sec + ( double )usage.ru_stime.tv_usec / 1000000.0;
   if( children && getrusage( RUSAGE_CHILDREN, &usage ) == 0 )
   {
      user += ( double )usage.ru_utime.tv_sec + ( double )usage.ru_utime.tv_usec / 1000000.0;
      system += ( double )usage.ru_stime.tv_sec + ( double )usage.ru_stime.tv_usec / 1000000.0;
   }
#endif

   which %= 10;

   if( which == 1 )
      return user;

   if( which == 2 )
      return system;

   return user + system;
}

/* Bytes of free physical memory */
uint64_t sysMemoryAvail( void )
{
#if OS_WINDOWS
   MEMORYSTATUSEX status;

   status.dwLength = sizeof( status );

   return IIF( GlobalMemoryStatusEx( &status ), status.ullAvailPhys, 0 );
#else
   long pages = sysconf( _SC_AVPHYS_PAGES ), size = sysconf( _SC_PAGESIZE );

   return IIF( pages > 0 && size > 0, ( uint64_t )pages * ( uint64_t )size, 0 );
#endif
}

/* The name of the computer in UTF-8, in an xgrab() buffer */
char *sysNetName( void )
{
#if OS_WINDOWS
   wchar_t name[MAX_COMPUTERNAME_LENGTH + 1];
   DWORD length = MAX_COMPUTERNAME_LENGTH + 1;
   int size;
   char *result;

   if( !GetComputerNameW( name, &length ) )
      length = 0;

   size = IIF( length, WideCharToMultiByte( CP_UTF8, 0, name, ( int )length, NULL, 0, NULL, NULL ), 0 );
   result = ( char * )xgrab( ( size_t )size + 1 );
   if( size )
      WideCharToMultiByte( CP_UTF8, 0, name, ( int )length, result, size, NULL, NULL );

   result[size] = '\0';

   return result;
#else
   char *result = ( char * )xgrab( 256 );

   if( gethostname( result, 255 ) != 0 )
      result[0] = '\0';

   result[255] = '\0';

   return result;
#endif
}

/* Name of the user who runs the program, UTF-8, empty when the system does not give it */
char *sysUserName( void )
{
#if OS_WINDOWS
   wchar_t name[257]; /* UNLEN + 1 */
   DWORD length = 257;
   int size;
   char *result;

   if( !GetUserNameW( name, &length ) )
      length = 1;

   name[length - 1] = L'\0';
   size = WideCharToMultiByte( CP_UTF8, 0, name, -1, NULL, 0, NULL, NULL );
   result = ( char * )xgrab( ( size_t )size );
   WideCharToMultiByte( CP_UTF8, 0, name, -1, result, size, NULL, NULL );

   return result;
#else
   struct passwd *entry = getpwuid( geteuid() );

   return xstrdup( IIF( entry, entry->pw_name, "" ) );
#endif
}

/* The printer port can be opened for writing,, NULL is the first
   parallel port of the system. */
int sysPrinterReady( const char *port )
{
#if OS_WINDOWS
   HANDLE handle = CreateFileA( IIF( port, port, "LPT1" ), GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL );

   if( handle == INVALID_HANDLE_VALUE )
      return 0;

   CloseHandle( handle );

   return 1;
#else
   int handle = open( IIF( port, port, "/dev/lp0" ), O_WRONLY | O_NONBLOCK );

   if( handle < 0 )
      return 0;

   close( handle );

   return 1;
#endif
}

/* ---------------------------------------------------------------------------------------------
   Console output
   --------------------------------------------------------------------------------------------- */

/* The printer port of the system, used when SET PRINTER TO names no file */
#if OS_WINDOWS
#define PRINTER_PORT "LPT1"
#else
#define PRINTER_PORT "/dev/lp0"
#endif

/* A file that receives output: the file of SET ALTERNATE TO, of SET EXTRA TO or of SET PRINTER TO */
typedef struct
{
   int64_t handle; /* F_ERROR when the file is not open */
   char *name; /* The name as Set() got it, NULL when there is none */
} OUT_FILE;

static OUT_FILE outAlternate = { F_ERROR, NULL };
static OUT_FILE outExtra = { F_ERROR, NULL };
static OUT_FILE outPrinter = { F_ERROR, NULL };

/* Is the name a device and not a file? A device gets no extension and no directory */
static int outIsDevice( const char *name )
{
#if OS_WINDOWS
   char upper[5] = { 0 };
   size_t length = strlen( name ), i;

   if( length < 3 || length > 4 )
      return 0;

   for( i = 0; i < length; ++i )
      upper[i] = ( char )toupper( ( unsigned char )name[i] );

   if( length == 3 )
      return strcmp( upper, "PRN" ) == 0;

   if( strncmp( upper, "LPT", 3 ) != 0 && strncmp( upper, "COM", 3 ) != 0 )
      return 0;

   return isdigit( ( unsigned char )upper[3] ) != 0;
#else
   return strncmp( name, "/dev/", 5 ) == 0;
#endif
}

/* The path of an output file, allocated by xgrab(). A name without an extension gets the given one,
   a name without a directory goes to the SET DEFAULT directory */
static char *outPath( const char *name, const char *extension )
{
   const char *base = name + strlen( name );
   char *full;
   char *path;

   if( outIsDevice( name ) )
      return xstrdup( name );

   while( base > name && strchr( "/\\:", base[-1] ) == NULL )
      --base;

   if( strchr( base, '.' ) != NULL )
      return fileDefName( name );

   full = ( char * )xgrab( strlen( name ) + strlen( extension ) + 1 );
   strcpy( full, name );
   strcat( full, extension );
   path = fileDefName( full );
   xfree( full );

   return path;
}

/* Close an output file and forget its name */
static void outClose( OUT_FILE *out )
{
   if( out->handle != F_ERROR )
      fsClose( out->handle );

   if( out->name != NULL )
      xfree( out->name );

   out->handle = F_ERROR;
   out->name = NULL;
}

/* Open an output file, 0 when it cannot be opened. An additive file keeps its text and the output goes
   to its end, else the file is made empty. A device is only opened */
static int outOpen( OUT_FILE *out, const char *name, const char *extension, int additive )
{
   char *path = outPath( name, extension );
   int device = outIsDevice( name );
   int64_t handle = F_ERROR;

   if( device || additive )
      handle = fsOpen( path, FO_WRITE );

   if( handle != F_ERROR && !device )
      fsSeek( handle, 0, FS_END );

   if( handle == F_ERROR && !device )
      handle = fsCreate( path, FC_NORMAL );

   xfree( path );
   if( handle == F_ERROR )
      return 0;

   out->handle = handle;
   out->name = xstrdup( name );

   return 1;
}

/* Write to an output file when it is open, FError() stays as it was */
static void outWrite( const OUT_FILE *out, const char *text, size_t length )
{
   int error = fsError();

   if( out->handle != F_ERROR && length > 0 )
      fsWrite( out->handle, text, length );

   fsSetError( error );
}

/* Is the printer open? Without a file of SET PRINTER TO the printer port of the system is opened */
static int printerOpen( void )
{
   int error = fsError();

   if( outPrinter.handle == F_ERROR )
   {
      outPrinter.handle = fsOpen( PRINTER_PORT, FO_WRITE );
      fsSetError( error );
   }

   return outPrinter.handle != F_ERROR;
}

/* Write to the printer, PRow() and PCol() follow the text */
static void printerWrite( const char *text, size_t length )
{
   size_t i;

   if( !printerOpen() )
      return;

   outWrite( &outPrinter, text, length );

   for( i = 0; i < length; ++i )
   {
      unsigned char byte = ( unsigned char )text[i];

      if( byte == '\f' )
         prnRow = prnCol = 0;
      else if( byte == '\n' )
      {
         ++prnRow;
         prnCol = 0;
      }
      else if( byte == '\r' )
         prnCol = 0;
      /* A character of many bytes is counted once, at its first byte */
      else if( ( byte & 0xC0 ) != 0x80 )
         ++prnCol;
   }
}

/* Blanks on the printer */
static void printerBlanks( int count )
{
   static const char blanks[] = "                                ";
   const int size = ( int )sizeof( blanks ) - 1;

   while( count > 0 )
   {
      int part = IIF( count > size, size, count );

      printerWrite( blanks, ( size_t )part );
      count -= part;
   }
}

/* A new page: the printhead goes to row 0 and column 0 */
static void printerEject( void )
{
   printerWrite( "\f\r", 2 );
}

/* 1 when the printer can be written to. Else error 2014 is raised. SET PRINTER goes off and SET DEVICE
   goes back to the screen before that, so that the program can show the error */
static int printerCheck( CALL_CTX *ctx, const char *name )
{
   if( printerOpen() )
      return 1;

   setPrinter = 0;
   setDevice = 0;
   errorRaiseNamed( ctx->result, 2014, name );

   return 0;
}

/* SET DEVICE TO PRINTER: @ SAY writes to the printer */
int printerDevice( void )
{
   return setDevice;
}

/* DevPos() on the printer. The margin of SET MARGIN is added to the column. A row above the printhead
   starts a new page, a column left of the printhead starts the line again */
void printerPosCall( CALL_CTX *ctx )
{
   int row = parni( ctx, 1 );
   int col = parni( ctx, 2 ) + setMargin;

   if( !printerCheck( ctx, "DEVPOS" ) )
      return;

   if( row < prnRow )
      printerEject();

   while( prnRow < row )
      printerWrite( eol(), strlen( eol() ) );

   if( col < prnCol )
      printerWrite( "\r", 1 );

   printerBlanks( col - prnCol );
   ret( ctx );
}

/* DevOut() and DevOutPict() on the printer: the first argument formatted with the picture */
void printerOutCall( CALL_CTX *ctx, const char *pic, size_t picLen, const char *name )
{
   ITEM text __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

   if( !printerCheck( ctx, name ) )
      return;

   transform( &text, paritem( ctx, 1 ), pic, picLen );
   printerWrite( text.u.string.data, text.u.string.len );
   ret( ctx );
}

/* __Eject(): a new page on the printer */
void printerEjectCall( CALL_CTX *ctx )
{
   if( !printerCheck( ctx, "__EJECT" ) )
      return;

   printerEject();
   ret( ctx );
}

/* Write to the screen when the stream goes there, else to stdout or stderr */
static void outputStream( const char *text, size_t length, int stream )
{
   if( gtIsConsole( stream ) )
      gtWriteCon( text, length );
   else
      fwrite( text, 1, length, IIF( stream == 2, stderr, stdout ) );

   if( length > 0 )
      outputMidLine = text[length - 1] != '\n';
}

/* The text of ? and ?? for the files of SET ALTERNATE and SET EXTRA and for the printer of SET PRINTER */
static void outputFiles( const char *text, size_t length )
{
   if( setAlternate )
      outWrite( &outAlternate, text, length );

   if( setExtra )
      outWrite( &outExtra, text, length );

   if( setPrinter )
      printerWrite( text, length );
}

/* The text of ? and ??, stream 0, goes to the screen with SET CONSOLE and to the files and the printer.
   The text of OutStd() and OutErr() goes to its stream only */
static void outputText( const char *text, size_t length, int stream )
{
   if( stream != 0 || setConsole )
      outputStream( text, length, stream );

   if( stream == 0 )
      outputFiles( text, length );
}

/* A new line in every place that outputText() writes to. A printed line starts with the margin */
static void outputNewLine( int stream )
{
   const char *line = eol();

   if( stream != 0 || setConsole )
   {
      if( gtIsConsole( stream ) )
         gtWriteCon( "\r\n", 2 );
      else
         outputStream( line, strlen( line ), stream );
   }

   if( stream == 0 )
   {
      outputFiles( line, strlen( line ) );
      if( setPrinter )
         printerBlanks( setMargin );
   }
}

/* QOut() and QQOut(): the arguments separated by spaces, to stdout or stderr */
void consoleOut( CALL_CTX *ctx, int newLine, int stream )
{
   int count = pcount( ctx ), i;
   const ITEM *item;
   const char *text;
   char buffer[64];
   size_t length;

   if( !newLine && count == 0 )
      return;

   if( stream == 0 && setPrinter && !printerCheck( ctx, "QOUT" ) )
      return;

   if( newLine )
      outputNewLine( stream );

   for( i = 1; i <= count; ++i )
   {
      if( i > 1 )
         outputText( " ", 1, stream );

      item = paritem( ctx, i );

      if( item == NULL || item->type == IT_NIL )
         text = "NIL";

      else if( setFixed && IS_NUMERIC( item ) )
      {
         ITEM number __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;

         transform( &number, item, "", 0 );
         outputText( number.u.string.data, number.u.string.len, stream );
         continue;
      }
      else if( item->type == IT_INTEGER )
      {
         snprintf( buffer, sizeof( buffer ), "%lld", ( long long )item->u.integer );
         text = buffer;
      }
      else if( item->type == IT_UINT64 )
      {
         snprintf( buffer, sizeof( buffer ), "%llu", ( unsigned long long )item->u.unsignedInteger );
         text = buffer;
      }
      else if( item->type == IT_DOUBLE )
      {
         snprintf( buffer, sizeof( buffer ), "%.15g", item->u.dbl );
         text = buffer;
      }
      else if( item->type == IT_STRING )
      {
         length = item->u.string.len;
         if( length )
            outputText( item->u.string.data, length, stream );
         continue;
      }
      else if( item->type == IT_DATE )
      {
         char date[9];

         dateFormat( dateToString( ( long )item->u.integer, date ), buffer, setDateFormat( NULL ) );
         text = buffer;
      }
      else if( item->type == IT_LOGICAL )
         text = IIF( item->u.logical, ".T.", ".F." );
      else if( IS_OBJECT( item ) )
      {
         text = objGetClsName( item );
         outputText( "<", 1, stream );
         outputText( text, strlen( text ), stream );
         outputText( ">", 1, stream );
         continue;
      }
      else if( item->type == IT_ARRAY )
      {
         snprintf( buffer, sizeof( buffer ), "<ARRAY %lld>", ( long long )ArrayLen( item ) );
         text = buffer;
      }
      else if( item->type == IT_BLOCK )
         text = "<BLOCK>";
      else if( IS_POINTER( item ) )
         text = "<POINTER>";
      else
         text = "<unsupported ITEM>";

      outputText( text, strlen( text ), stream );
   }

   if( !gtIsConsole( stream ) )
      fflush( IIF( stream == 2, stderr, stdout ) );
}

/* QOut() that writes to the printer too, also with SET PRINTER OFF. The setting is the same after it, but
   a printer that cannot be written to turns it off */
void consolePrint( CALL_CTX *ctx )
{
   int previous = setPrinter;

   setPrinter = 1;
   consoleOut( ctx, 1, 0 );
   if( !previous )
      setPrinter = 0;
}

/* ---------------------------------------------------------------------------------------------
   Other functions of the API: Empty(), ErrorBlock(), Run(), Set(), ValType() and Version()
   --------------------------------------------------------------------------------------------- */

/* Empty(): determine if the result of an expression is empty */
void ItemEmpty( CALL_CTX *ctx )
{
   const ITEM *item = paritem( ctx, 1 );
   int result;

   if( item == NULL || IS_NIL( item ) )
      result = 1;
   else if( IS_STRING( item ) )
      result = strEmpty( parc( ctx, 1 ), parclen( ctx, 1 ) );
   else if( IS_DOUBLE( item ) )
      result = parnd( ctx, 1 ) == 0.0;
   else if( IS_UINT64( item ) )
      result = item->u.unsignedInteger == 0;
   else if( IS_NUMERIC( item ) )
      result = parnint( ctx, 1 ) == 0;
   else if( IS_DATE( item ) )
      result = pardl( ctx, 1 ) == 0;
   else if( IS_LOGICAL( item ) )
      result = !parl( ctx, 1 );
   else if( IS_ARRAY( item ) )
      result = ArrayLen( item ) == 0;
   else if( IS_HASH( item ) )
      result = hashLen( item ) == 0;
   else
      result = 0;

   retl( ctx, result );
}

/* ErrorBlock(): post a code block to execute when a runtime error occurs */
void errorErrorBlock( CALL_CTX *ctx )
{
   if( pcount( ctx ) == 0 )
      errorBlockGet( ctx, ctx->result );
   else if( pcount( ctx ) == 1 )
      errorBlockSet( ctx, ctx->result, paritem( ctx, 1 ) );
   else
      errorRaiseNamed( ctx->result, 3003, "ERRORBLOCK" );
}

/* Run(): execute an operating system command, target of the RUN command */
void sysRun( CALL_CTX *ctx )
{
   int suspended = gtSuspend() == 0;

   fflush( stdout );
   system( parc( ctx, 1 ) );
   if( suspended )
      gtResume();
}

/* RunCapture(): execute an operating system command and capture its standard output and error output */
void sysRunCapture( CALL_CTX *ctx )
{
   const char *command = parc( ctx, 1 );
   size_t commandLength = parclen( ctx, 1 );
   const char redirect[] = " 2>&1";
   char *shellCommand = ( char * )xgrab( commandLength + sizeof( redirect ) );
   char *output = ( char * )xgrab( 4096 );
   size_t length = 0;
   size_t capacity = 4096;
   int exitCode = -1;
   FILE *pipe;

   memcpy( shellCommand, command, commandLength );
   memcpy( shellCommand + commandLength, redirect, sizeof( redirect ) );

#if OS_WINDOWS
   pipe = _popen( shellCommand, "rb" );
#else
   pipe = popen( shellCommand, "r" );
#endif
   xfree( shellCommand );

   if( pipe != NULL )
   {
      for( ;; )
      {
         size_t available = capacity - length - 1;
         size_t count;

         if( available == 0 )
         {
            capacity += capacity / 2;
            output = ( char * )xrealloc( output, capacity );
            available = capacity - length - 1;
         }

         count = fread( output + length, 1, available, pipe );
         length += count;
         if( count < available )
            break;
      }

#if OS_WINDOWS
      exitCode = _pclose( pipe );
#else
      {
         int status = pclose( pipe );

         if( status != -1 )
         {
            if( WIFEXITED( status ) )
               exitCode = WEXITSTATUS( status );
            else if( WIFSIGNALED( status ) )
               exitCode = 128 + WTERMSIG( status );
         }
      }
#endif
   }

   output[length] = '\0';
   stornint( ctx, exitCode, 2 );
   retclen_buffer( ctx, output, length );
}

/* Set(): inspect or change a system setting */
void setSet( CALL_CTX *ctx )
{
   switch( parni( ctx, 1 ) )
   {
   case _SET_EXACT:
   case _SET_FIXED:
   case _SET_EXCLUSIVE:
   case _SET_DELETED:
   case _SET_SOFTSEEK:
   case _SET_UNIQUE:
   case _SET_CANCEL:
   case _SET_INSERT:
   case _SET_EXIT:
   case _SET_CONFIRM:
   case _SET_ESCAPE:
   case _SET_BELL:
   case _SET_INTENSITY:
   case _SET_SCOREBOARD:
   case _SET_DELIMITERS:
   case _SET_WRAP:
   case _SET_MCENTER:
   case _SET_CONSOLE:
   case _SET_ALTERNATE:
   case _SET_EXTRA:
   case _SET_PRINTER:
   {
      int *setting;
      int on, off;

      switch( parni( ctx, 1 ) )
      {
      case _SET_EXACT: setting = &setExact; break;
      case _SET_FIXED: setting = &setFixed; break;
      case _SET_EXCLUSIVE: setting = &setExclusive; break;
      case _SET_DELETED: setting = &setDeleted; break;
      case _SET_SOFTSEEK: setting = &setSoftSeek; break;
      case _SET_UNIQUE: setting = &setUnique; break;
      case _SET_INSERT: setting = &setInsert; break;
      case _SET_EXIT: setting = &setExit; break;
      case _SET_CONFIRM: setting = &setConfirm; break;
      case _SET_ESCAPE: setting = &setEscape; break;
      case _SET_BELL: setting = &setBell; break;
      case _SET_INTENSITY: setting = &setIntensity; break;
      case _SET_SCOREBOARD: setting = &setScoreboard; break;
      case _SET_DELIMITERS: setting = &setDelimiters; break;
      case _SET_WRAP: setting = &setWrap; break;
      case _SET_MCENTER: setting = &setMCenter; break;
      case _SET_CONSOLE: setting = &setConsole; break;
      case _SET_ALTERNATE: setting = &setAlternate; break;
      case _SET_EXTRA: setting = &setExtra; break;
      case _SET_PRINTER: setting = &setPrinter; break;
      default: setting = &setCancel; break;
      }

      on = ARG_ISCHAR( ctx, 2 ) && xstricmp( parc( ctx, 2 ), "ON" ) == 0;
      off = ARG_ISCHAR( ctx, 2 ) && xstricmp( parc( ctx, 2 ), "OFF" ) == 0;
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISLOG( ctx, 2 ) || on || off, "SET" );
      retl( ctx, *setting );
      if( ARG_ISLOG( ctx, 2 ) )
         *setting = parl( ctx, 2 );
      else if( ARG_ISCHAR( ctx, 2 ) )
         *setting = xstricmp( parc( ctx, 2 ), "ON" ) == 0;
      break;
   }
   case _SET_DECIMALS:
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) >= 0 ), "SET" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parnint( ctx, 2 ) <= INT_MAX - 32, "SET" );
      retni( ctx, setDecimals );
      if( ARG_ISNUM( ctx, 2 ) )
         setDecimals = IIF( parni( ctx, 2 ) > 255, 255, parni( ctx, 2 ) );
      break;
   case _SET_PATH:
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "SET" );
      retc( ctx, setPath( NULL ) );
      if( ARG_ISCHAR( ctx, 2 ) )
         setPath( parc( ctx, 2 ) );
      break;
   case _SET_DEFAULT:
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "SET" );
      retc( ctx, setDefault( NULL ) );
      if( ARG_ISCHAR( ctx, 2 ) )
         setDefault( parc( ctx, 2 ) );
      break;
   case _SET_EPOCH:
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) >= 0 ), "SET" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parnint( ctx, 2 ) <= 9900, "SET" );
      retni( ctx, setEpoch );
      if( ARG_ISNUM( ctx, 2 ) )
         setEpoch = parni( ctx, 2 );
      break;
   case _SET_MESSAGE:
   case _SET_TYPEAHEAD:
   {
      int *setting = IIF( parni( ctx, 1 ) == _SET_MESSAGE, &setMessage, &setTypeahead );

      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) >= 0 ), "SET" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || parnint( ctx, 2 ) <= 4096, "SET" );
      retni( ctx, *setting );
      if( ARG_ISNUM( ctx, 2 ) )
         *setting = parni( ctx, 2 );
      break;
   }
   case _SET_MARGIN:
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISNUM( ctx, 2 ) && parnint( ctx, 2 ) <= 4096 ), "SET" );
      retni( ctx, setMargin );
      /* A negative margin is no margin */
      if( ARG_ISNUM( ctx, 2 ) )
         setMargin = IIF( parnint( ctx, 2 ) < 0, 0, parni( ctx, 2 ) );
      break;
   case _SET_DEVICE:
   {
      int screen = ARG_ISCHAR( ctx, 2 ) && xstricmp( parc( ctx, 2 ), "SCREEN" ) == 0;
      int printer = ARG_ISCHAR( ctx, 2 ) && xstricmp( parc( ctx, 2 ), "PRINTER" ) == 0;

      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || screen || printer, "SET" );
      retc( ctx, IIF( setDevice, "PRINTER", "SCREEN" ) );
      if( screen || printer )
         setDevice = printer;
      break;
   }
   case _SET_ALTFILE:
   case _SET_EXTRAFILE:
   case _SET_PRINTFILE:
   {
      /* The file is closed and the file of the new name is opened, "" only closes. With .T. as the
         third argument the file keeps the text it has */
      const int printer = parni( ctx, 1 ) == _SET_PRINTFILE;
      OUT_FILE *out = IIF( printer, &outPrinter, IIF( parni( ctx, 1 ) == _SET_ALTFILE, &outAlternate, &outExtra ) );
      char *previous;
      int opened = 1;

      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "SET" );
      ARGCHECK_OPT( ctx, 3, ARG_ISNIL( ctx, 3 ) || ARG_ISLOG( ctx, 3 ), "SET" );
      previous = xstrdup( IIF( out->name != NULL, out->name, "" ) );
      if( ARG_ISCHAR( ctx, 2 ) )
      {
         outClose( out );
         if( parclen( ctx, 2 ) > 0 )
            opened = outOpen( out, parc( ctx, 2 ), IIF( printer, ".prn", ".txt" ), ARG_ISLOG( ctx, 3 ) && parl( ctx, 3 ) );
      }

      if( opened )
         retc( ctx, previous );
      else
         errorRaiseNamed( ctx->result, 2013, "SET" );

      xfree( previous );
      break;
   }
   case _SET_DELIMCHARS:
      ARGCHECK_OPT( ctx, 2,
                    ARG_ISNIL( ctx, 2 ) || ( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) < sizeof( setDelimChars ) ),
                    "SET" );
      retc( ctx, setDelimChars );
      if( ARG_ISCHAR( ctx, 2 ) )
         strcpy( setDelimChars, parc( ctx, 2 ) );
      break;
   case _SET_COLOR:
   {
      GTCHECK( ctx, "SET" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISCHAR( ctx, 2 ), "SET" );
      unsigned char colors[CLRSTR_LEN];

      gtGetColorStr( colors );
      retc( ctx, ( const char * )colors );
      if( ARG_ISCHAR( ctx, 2 ) )
         gtSetColorStr( ( unsigned char * )parc( ctx, 2 ) );
      break;
   }
   case _SET_CURSOR:
   {
      GTCHECK( ctx, "SET" );
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ARG_ISNUM( ctx, 2 ), "SET" );
      unsigned short shape = 0;

      gtGetCursor( &shape );
      retni( ctx, shape );
      if( ARG_ISNUM( ctx, 2 ) )
         gtSetCursor( ( unsigned short )parni( ctx, 2 ) );
      break;
   }
   case _SET_DATEFORMAT:
      ARGCHECK_OPT( ctx, 2, ARG_ISNIL( ctx, 2 ) || ( ARG_ISCHAR( ctx, 2 ) && parclen( ctx, 2 ) <= 12 ), "SET" );
      retc( ctx, setDateFormat( NULL ) );
      if( ARG_ISCHAR( ctx, 2 ) )
         setDateFormat( parc( ctx, 2 ) );
      break;
   default:
      errorRaiseNamed( ctx->result, 1102, "SET" );
      break;
   }
}

/* ValType(): determine the data type returned by an expression */
void ItemValType( CALL_CTX *ctx )
{
   const ITEM *item = paritem( ctx, 1 );
   const char *type;

   if( item == NULL || IS_NIL( item ) )
      type = "U";
   else if( IS_STRING( item ) )
      type = "C";
   else if( IS_NUMERIC( item ) )
      type = "N";
   else if( IS_DATE( item ) )
      type = "D";
   else if( IS_LOGICAL( item ) )
      type = "L";
   else if( IS_OBJECT( item ) )
      type = "O";
   else if( IS_ARRAY( item ) )
      type = "A";
   else if( IS_HASH( item ) )
      type = "H";
   else if( IS_STRUCT( item ) )
      type = "S";
   else if( IS_BLOCK( item ) )
      type = "B";
   else if( IS_POINTER( item ) )
      type = "P";
   else
      type = "U";

   retc( ctx, type );
}

/* BuildDate(): the date and the time of the build, the same as of Version() */
void sysBuildDate( CALL_CTX *ctx )
{
   retc( ctx, __DATE__ " " __TIME__ );
}

/* Default(): a variable passed by reference that holds NIL gets the default value */
void sysDefault( CALL_CTX *ctx )
{
   if( ARG_ISNIL( ctx, 1 ) )
      storitem( ctx, paritem( ctx, 2 ), 1 );

   ret( ctx );
}

/* IsAffirm() and IsNegative(): does a text start with the Y or the N of "Y/N", in any case? */
void sysNationAnswer( CALL_CTX *ctx, int negative )
{
   const char *text = parc( ctx, 1 );
   char answer = nationMessages[11][IIF( negative, 2, 0 )];

   retl( ctx, parclen( ctx, 1 ) > 0 && toupper( ( unsigned char )text[0] ) == answer );
}

/* NationMsg(): a message of the national language by its number, "" for another number */
void sysNationMsg( CALL_CTX *ctx )
{
   int64_t number = parnint( ctx, 1 );

   if( pcount( ctx ) == 0 )
      retc( ctx, "Invalid argument" );
   else if( ARG_ISNUM( ctx, 1 ) && number >= 1 && number <= 13 )
      retc( ctx, nationMessages[number - 1] );
   else
      retc( ctx, "" );
}

/* Version(): return xDev version information */
void sysVersion( CALL_CTX *ctx )
{
   sysVersionOf( ctx, parnintdef( ctx, 1, VERSION_XDEV ) );
}

/* The version information of one selector of Version() */
void sysVersionOf( CALL_CTX *ctx, int64_t selector )
{
   switch( selector )
   {
   case VERSION_XDEV:
      retc( ctx, VER_STRING );
      break;
   case VERSION_COMPILER:
#if defined( __clang__ )
      retc( ctx, "Clang " __clang_version__ );
#elif defined( __GNUC__ )
      retc( ctx, "GCC " __VERSION__ );
#elif defined( _MSC_VER )
      retc( ctx, "MSVC " VER_TEXT( _MSC_VER ) );
#endif
      break;
   case VERSION_MAJOR:
      retni( ctx, VER_MAJOR );
      break;
   case VERSION_MINOR:
      retni( ctx, VER_MINOR );
      break;
   case VERSION_RELEASE:
      retni( ctx, VER_RELEASE );
      break;
   case VERSION_PLATFORM:
      retc( ctx, VER_PLATFORM );
      break;
   case VERSION_BITWIDTH:
      retni( ctx, ( int )sizeof( void * ) * CHAR_BIT );
      break;
   case VERSION_ENDIANNESS:
   {
      const uint16_t value = 1;

      retni( ctx, IIF( *( const unsigned char * )&value, VERSION_ENDIAN_LITTLE, VERSION_ENDIAN_BIG ) );
      break;
   }
   case VERSION_BUILD_DATE_STR:
      retc( ctx, __DATE__ );
      break;
   case VERSION_BUILD_TIME:
      retc( ctx, __TIME__ );
      break;
   case VERSION_URL_BASE:
      retc( ctx, VER_URL );
      break;
   default:
      ret( ctx );
      break;
   }
}
