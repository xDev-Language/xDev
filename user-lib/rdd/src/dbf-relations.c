/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev 7.0.0 RDD
 * File......: dbf-relations.c
 *
 */

#include "dbf-internal.h"

#include <math.h>

typedef struct
{
   DBF_SESSION *session;
   uint32_t       number;
   uint64_t       identity;
   uint32_t       selected;
   int            filter;
} DBF_EVAL_GUARD;

static DBF guardArea( const DBF_EVAL_GUARD *guard )
{
   DBF area = dbfSessionArea( guard->session, guard->number );
   return IIF( area != NULL && area->identity == guard->identity, area, NULL );
}

static void restoreSelection( DBF_EVAL_GUARD *guard )
{
   guard->session->current = guard->selected;
}

static void restoreBusy( DBF_EVAL_GUARD *guard )
{
   if( guard->filter < 0 )
      return;
   DBF area = guardArea( guard );
   if( area != NULL )
   {
      if( guard->filter )
         area->filterBusy = 0;
      else
         area->relationBusy = 0;
   }
}

static void numbersDrop( uint32_t **numbers )
{
   xfree( *numbers );
}

static DBF_RELATION *findRelation( DBF parent, uint64_t identity )
{
   DBF_RELATION *relation;
   for( relation = parent->relations; relation != NULL; relation = relation->next )
   {
      if( relation->identity == identity )
         return relation;
   }
   return NULL;
}

static void relationDrop( DBF_RELATION **relation )
{
   if( *relation != NULL )
   {
      ItemClear( &( *relation )->block );
      ItemClear( &( *relation )->text );
      xfree( *relation );
   }
}

static void removeRelation( DBF_RELATION **position )
{
   DBF_RELATION *relation __attribute__( ( cleanup( relationDrop ) ) ) = *position;
   ITEM            previous __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   if( relation->scoped )
      dbfOrderScope( relation->child, 2, NULL, 1, &previous );
   *position = relation->next;
   if( relation->child->pendingRelation == relation )
      relation->child->pendingRelation = NULL;
}

static DBF_STATUS walk( DBF root, DBF target, int mark )
{
   DBF_SESSION   *session = root->session;
   uint32_t      *queue __attribute__( ( cleanup( numbersDrop ) ) ) = NULL;
   DBF            area;
   size_t         count = 0, head = 0, tail = 1;

   if( root == target )
      return DBF_INVALID_ARGUMENT;
   if( root->relations == NULL )
      return DBF_OK;
   for( area = session->areas; area != NULL; area = area->next )
      ++count;
   queue = ( uint32_t * )xgrab( count * sizeof( *queue ) );
   queue[0] = root->number;
   while( head < tail )
   {
      DBF_RELATION *relation;
      area = dbfSessionArea( session, queue[head++] );
      if( area == NULL )
         return DBF_INVALID_STATE;
      for( relation = area->relations; relation != NULL; relation = relation->next )
      {
         size_t i;
         DBF    child = relation->child;
         if( child == target )
            return DBF_INVALID_ARGUMENT;
         if( mark )
         {
            DBF_STATUS status = IIF( child->state.dirty, dbfAreaFlush( child ), DBF_OK );
            if( status != DBF_OK )
               return status;
            child->pendingRelation = relation;
         }
         for( i = 0; i < tail && queue[i] != child->number; ++i )
         {
         }
         if( i == tail )
         {
            if( tail == count )
               return DBF_INVALID_STATE;
            queue[tail++] = child->number;
         }
      }
   }
   return DBF_OK;
}

DBF_STATUS dbfAreaMarkChildren( DBF area )
{
   return walk( area, NULL, 1 );
}

DBF_STATUS dbfAreaEvalBlock( CALL_CTX *ctx, DBF area, const ITEM *block, ITEM *result )
{
   return dbfAreaEvalBlockArgs( ctx, area, block, 0, NULL, result );
}

DBF_STATUS dbfAreaEvalBlockArgs( CALL_CTX *ctx, DBF area, const ITEM *block, int32_t argc, const ARG *args,
                                 ITEM *result )
{
   ITEM             held __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_EVAL_GUARD   guard
      __attribute__( ( cleanup( restoreSelection ) ) ) = { area->session, area->number, area->identity,
                                                             area->session->current, 0 };
   DBF_STATUS status;

   ItemCopy( &held, block );
   status = dbfAreaPrepare( area );
   if( status != DBF_OK )
      return status;
   guard.session->current = guard.number;
   evalBlock( ctx, result, &held, argc, args );
   return IIF( guardArea( &guard ) != NULL, DBF_OK, DBF_INVALID_STATE );
}

DBF_STATUS dbfAreaPrepare( DBF area )
{
   ITEM             block __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM             value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_EVAL_GUARD   guard
      __attribute__( ( cleanup( restoreBusy ) ) ) = { area->session, area->number, area->identity, 0, -1 };
   DBF_EVAL_GUARD parentGuard;
   DBF_RELATION    *relation = area->pendingRelation;
   DBF_STATUS       status;
   uint64_t         relationIdentity, record = 0;
   DBF              parent;

   if( relation == NULL )
      return DBF_OK;
   if( area->relationBusy )
      return DBF_INVALID_STATE;
   guard.filter = 0;
   area->relationBusy = 1;
   parent = relation->parent;
   parentGuard = ( DBF_EVAL_GUARD ){ parent->session, parent->number, parent->identity, 0, 0 };
   relationIdentity = relation->identity;
   ItemCopy( &block, &relation->block );
   area->pendingRelation = NULL;
   status = dbfAreaPrepare( parent );
   if( status != DBF_OK )
      return status;
   parent = guardArea( &parentGuard );
   area = guardArea( &guard );
   if( parent == NULL || area == NULL )
      return DBF_INVALID_STATE;
   if( findRelation( parent, relationIdentity ) == NULL )
      return DBF_OK;
   if( !parent->state.eof )
   {
      CALL_CTX call = { NULL, 0, &value, NULL, NULL };
      status = dbfAreaEvalBlock( &call, parent, &block, &value );
      if( status != DBF_OK )
         return status;
      parent = guardArea( &parentGuard );
      area = guardArea( &guard );
      if( parent == NULL || area == NULL )
         return DBF_INVALID_STATE;
      relation = findRelation( parent, relationIdentity );
      if( relation == NULL )
         return DBF_OK;
      if( area->order != NULL )
      {
         if( relation->scoped )
         {
            ITEM previous __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
            status = dbfOrderScope( area, 2, &value, 1, &previous );
            if( status != DBF_OK )
               return status;
         }
         return dbfOrderSeek( area, &value, 0, 0, setDeleted );
      }
      if( value.type == IT_INTEGER && value.u.integer > 0 )
         record = ( uint64_t )value.u.integer;
      else if( value.type == IT_DOUBLE && isfinite( value.u.dbl ) && value.u.dbl > 0 && value.u.dbl < 0x1p63 )
         record = ( uint64_t )value.u.dbl;
   }
   status = dbfAreaGoTo( area, record );
   if( status == DBF_OK )
      area->state.found = !area->state.eof;
   return status;
}

DBF_STATUS dbfAreaAccept( DBF area, int skipDeleted, int *accepted )
{
   ITEM             value __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_EVAL_GUARD   guard
      __attribute__( ( cleanup( restoreBusy ) ) ) = { area->session, area->number, area->identity, 0, -1 };
   DBF_STATUS   status = dbfAreaPrepare( area );
   uint64_t     record;

   if( status != DBF_OK )
      return status;
   *accepted = !area->state.eof && ( !skipDeleted || !area->state.deleted );
   if( !*accepted || area->filter.type != IT_BLOCK )
      return DBF_OK;
   if( area->filterBusy )
      return DBF_INVALID_STATE;
   guard.filter = 1;
   area->filterBusy = 1;
   record = area->state.record;
   {
      CALL_CTX call = { NULL, 0, &value, NULL, NULL };
      status = dbfAreaEvalBlock( &call, area, &area->filter, &value );
   }
   if( status != DBF_OK )
      return status;
   area = guardArea( &guard );
   if( area == NULL || area->state.record != record )
      return DBF_INVALID_STATE;
   *accepted = value.type != IT_LOGICAL || value.u.logical;
   return DBF_OK;
}

DBF_STATUS dbfAreaSetFilter( DBF area, const ITEM *block, const ITEM *text )
{
   ITEM         heldBlock __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   ITEM         heldText __attribute__( ( cleanup( ItemClear ) ) ) = ITEM_NIL_INIT;
   DBF_STATUS   status;

   if( text != NULL )
   {
      status = dbfTextValidateUTF8( text->u.string.data, text->u.string.len );
      if( status != DBF_OK )
         return status;
      ItemCopy( &heldText, text );
   }
   if( block != NULL )
      ItemCopy( &heldBlock, block );
   ItemCopy( &area->filter, &heldBlock );
   ItemCopy( &area->filterText, &heldText );
   return DBF_OK;
}

void dbfAreaClearFilter( DBF area )
{
   ItemClear( &area->filter );
   ItemClear( &area->filterText );
}

DBF_STATUS dbfAreaFilterText( DBF area, ITEM *result )
{
   if( area->filterText.type == IT_STRING )
      ItemCopy( result, &area->filterText );
   else
      ItemPutStringBuffer( result, xstrdup( "" ), 0 );
   return DBF_OK;
}

DBF_STATUS dbfAreaSetRelation( DBF parent, DBF child, const ITEM *block, const ITEM *text )
{
   DBF_RELATION    *relation __attribute__( ( cleanup( relationDrop ) ) ) = NULL;
   DBF_RELATION **position;
   DBF_STATUS       status;

   status = walk( child, parent, 0 );
   if( status != DBF_OK )
      return status;
   if( text != NULL && text->type != IT_NIL )
   {
      status = dbfTextValidateUTF8( text->u.string.data, text->u.string.len );
      if( status != DBF_OK )
         return status;
   }
   relation = ( DBF_RELATION * )xgrab( sizeof( *relation ) );
   *relation =
      ( DBF_RELATION ){ NULL, parent, child, ITEM_NIL_INIT, ITEM_NIL_INIT, ++parent->session->nextIdentity, 0 };
   ItemCopy( &relation->block, block );
   if( text != NULL && text->type == IT_STRING )
      ItemCopy( &relation->text, text );
   status = IIF( child->state.dirty, dbfAreaFlush( child ), DBF_OK );
   if( status != DBF_OK )
      return status;
   for( position = &parent->relations; *position != NULL; position = &( *position )->next )
   {
   }
   *position = relation;
   child->pendingRelation = relation;
   relation = NULL;
   return dbfAreaMarkChildren( child );
}

DBF_STATUS dbfAreaClearRelations( DBF area )
{
   DBF_EVAL_GUARD guard = { area->session, area->number, area->identity, 0, 0 };

   while( area->relations != NULL )
   {
      DBF_RELATION    *relation = area->relations;
      uint64_t         identity = relation->identity;
      DBF_RELATION **position;
      if( relation->child->pendingRelation == relation )
      {
         DBF_STATUS status = dbfAreaPrepare( relation->child );
         if( status != DBF_OK )
            return status;
      }
      area = guardArea( &guard );
      if( area == NULL )
         return DBF_INVALID_STATE;
      for( position = &area->relations; *position != NULL; position = &( *position )->next )
      {
         if( ( *position )->identity == identity )
         {
            removeRelation( position );
            break;
         }
      }
   }
   return DBF_OK;
}

void dbfAreaDetachRelations( DBF area )
{
   DBF parent;
   for( parent = area->session->areas; parent != NULL; parent = parent->next )
   {
      DBF_RELATION **position = &parent->relations;
      while( *position != NULL )
      {
         if( ( *position )->child == area )
            removeRelation( position );
         else
            position = &( *position )->next;
      }
   }
   while( area->relations != NULL )
      removeRelation( &area->relations );
   area->pendingRelation = NULL;
}

DBF_STATUS dbfAreaRelationInfo( DBF area, size_t ordinal, uint32_t *child, ITEM *text )
{
   DBF_RELATION *relation = area->relations;
   while( relation != NULL && --ordinal != 0 )
      relation = relation->next;
   if( child != NULL )
      *child = IIF( relation != NULL, relation->child->number, 0 );
   if( text != NULL )
   {
      if( relation != NULL && relation->text.type == IT_STRING )
         ItemCopy( text, &relation->text );
      else
         ItemPutStringBuffer( text, xstrdup( "" ), 0 );
   }
   return DBF_OK;
}
