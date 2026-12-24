/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: exceptions.cpp
 *
 */

#include "internal.h"

#include <cxxabi.h>
#include <exception>

/* ---------------------------------------------------------------------------------------------
   Exceptions of BREAK, runtime errors and QUIT
   --------------------------------------------------------------------------------------------- */

/* Release the value of a BREAK */
static void breakFree( void *cargo )
{
   ItemClear( static_cast<ITEM *>( cargo ) );
}

/* Release the error of a failure */
static void heldErrorFree( void *cargo )
{
   errorFree( static_cast<ERROR_INFO *>( cargo ) );
}

/* BREAK with its value */
struct BREAK
{
   ITEM value = ITEM_NIL_INIT;

   explicit BREAK( const ITEM *source )
   {
      if( source != nullptr )
         ItemCopy( &value, source );
   }

   BREAK( const BREAK &other )
   {
      ItemCopy( &value, &other.value );
   }

   ~BREAK()
   {
      gcCleanup( breakFree, &value );
   }

   BREAK &operator=( const BREAK & ) = delete;
};

/* A runtime error; the exception owns the error */
struct FAILURE
{
   ERROR_INFO *error;

   explicit FAILURE( ERROR_INFO *source ) : error( source )
   {
   }

   FAILURE( const FAILURE &other ) : error( errorClone( other.error ) )
   {
   }

   ~FAILURE()
   {
      gcCleanup( heldErrorFree, error );
   }

   FAILURE &operator=( const FAILURE & ) = delete;
};

/* QUIT */
struct QUIT
{
};

/* ---------------------------------------------------------------------------------------------
   Raising
   --------------------------------------------------------------------------------------------- */

/* BREAK [value] */
void breakRaise( const ITEM *value )
{
   throw BREAK( value );
}

/* Raise a runtime error; the exception takes the error */
void errorThrow( ERROR_INFO *error )
{
   throw FAILURE( error );
}

/* QUIT */
void quitRaise( void )
{
   throw QUIT();
}

/* ---------------------------------------------------------------------------------------------
   Catching from compiled code
   --------------------------------------------------------------------------------------------- */

/* RECOVER USING value: take the value of the BREAK */
void recoverBreak( void *except, ITEM *value )
{
   auto *event = static_cast<BREAK *>( __cxxabiv1::__cxa_begin_catch( except ) );

   errorClear();
   *value = event->value;
   event->value = ITEM_NIL_INIT;

   __cxxabiv1::__cxa_end_catch();
}

/* Keep a BREAK to raise it again later */
void catchBreak( void *except )
{
   auto *event = static_cast<BREAK *>( __cxxabiv1::__cxa_begin_catch( except ) );

   breakPut( &event->value );

   __cxxabiv1::__cxa_end_catch();
}

/* Keep a runtime error to raise it again later */
void catchError( void *except )
{
   auto *event = static_cast<FAILURE *>( __cxxabiv1::__cxa_begin_catch( except ) );
   ERROR_INFO *error = event->error;

   event->error = nullptr;
   errorPut( error );

   __cxxabiv1::__cxa_end_catch();
}

/* Raise the caught exception again */
void exceptionResume( void *except )
{
   __cxxabiv1::__cxa_begin_catch( except );
   std::exception_ptr pending = std::current_exception();
   __cxxabiv1::__cxa_end_catch();

   std::rethrow_exception( pending );
}

/* Drop a QUIT */
void catchQuit( void *except )
{
   __cxxabiv1::__cxa_begin_catch( except );
   __cxxabiv1::__cxa_end_catch();
}

/* ---------------------------------------------------------------------------------------------
   Catching around C callbacks
   --------------------------------------------------------------------------------------------- */

/* Call func; a BREAK or a runtime error is kept to be raised again later, a QUIT is dropped */
template <typename FUNC, typename ARG> static void catchCall( FUNC func, ARG arg )
{
   try
   {
      func( arg );
   }
   catch( BREAK &event )
   {
      breakPut( &event.value );
   }
   catch( FAILURE &event )
   {
      ERROR_INFO *error = event.error;

      event.error = nullptr;
      errorPut( error );
   }
   catch( QUIT & )
   {
   }
}

/* Call a function of compiled code */
void callCatch( FUNCPTR function, CALL_CTX *ctx )
{
   catchCall( function, ctx );
}

/* Call a garbage collector function */
void gcCatch( GARBAGE_FUNC_PTR function, void *cargo )
{
   catchCall( function, cargo );
}
