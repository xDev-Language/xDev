/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GUI
 * File......: internal-gui-timer.c
 *
 */

#include "internal-gui.h"

static GUI_TIMER *timers;
static size_t timerCount;
static size_t timerCapacity;
static UINT_PTR timerId;

/* ---------------------------------------------------------------------------------------------
   Timers
   --------------------------------------------------------------------------------------------- */

/* The running timer with the identifier, or NULL */
GUI_TIMER *guiTimerFind( UINT_PTR id )
{
   size_t i;

   for( i = 0; i < timerCount; ++i )
   {
      if( timers[i].id == id )
         return &timers[i];
   }

   return NULL;
}

/* Stop a running timer and release its xDev object */
static void timerRemove( size_t index )
{
   ITEM *timer = timers[index].timer;

   KillTimer( timers[index].window, timers[index].id );
   timers[index] = timers[--timerCount];
   ItemRelease( timer );
}

/* Stop the timers of a window, all timers for NULL */
void guiTimersRelease( HWND window )
{
   size_t i = 0;

   while( i < timerCount )
   {
      if( window == NULL || timers[i].window == window )
         timerRemove( i );
      else
         ++i;
   }
}

/* Start a timer or change its interval; returns its identifier, 0 with an error raised */
UINT_PTR guiTimerStart( CALL_CTX *ctx, HWND window, UINT_PTR id, int interval )
{
   const GUI_TIMER *timer = IIF( id != 0, guiTimerFind( id ), NULL );

   if( interval <= 0 )
   {
      guiRaise( ctx, "GUITIMER:START" );
      return 0;
   }

   if( id == 0 )
      id = ++timerId;

   if( SetTimer( window, id, ( UINT )interval, NULL ) == 0 )
   {
      guiRaiseWin32( ctx, "SetTimer", GetLastError() );
      return 0;
   }

   if( timer == NULL )
   {
      if( timerCount == timerCapacity )
      {
         timerCapacity = IIF( timerCapacity == 0, ( size_t )8, timerCapacity * 2 );
         timers = ( GUI_TIMER * )xrealloc( timers, timerCapacity * sizeof( GUI_TIMER ) );
      }

      timers[timerCount++] = ( GUI_TIMER ){ window, id, ItemNew( ctx->self ) };
   }

   return id;
}

/* Stop a timer */
void guiTimerStop( UINT_PTR id )
{
   size_t i;

   for( i = 0; i < timerCount; ++i )
   {
      if( timers[i].id == id )
      {
         timerRemove( i );
         return;
      }
   }
}

/* Whether a timer is running */
int guiTimerActive( UINT_PTR id )
{
   return id != 0 && guiTimerFind( id ) != NULL;
}

/* Stop all timers and free their table, when the module ends */
void guiTimersShutdown( void )
{
   guiTimersRelease( NULL );
   if( timers != NULL )
   {
      xfree( timers );
      timers = NULL;
      timerCapacity = 0;
   }
}
