/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTANSI
 * File......: gtansi.c
 *
 */

/* The screen in a terminal: escape sequences on the output, keys and mouse from the input. On Windows the
   console shows the escape sequences and gives the keys and the mouse as console events */

#include "gtansi.h"

#define GT_ANSI_GET( gt ) ( ( GT_ANSI * )( gt )->driverData[gt_ansi_id] )

/* A frame: the terminal shows the changes between the two sequences at once (synchronized output) */
#define GT_ANSI_FRAME_BEGIN "\033[?2026h"
#define GT_ANSI_FRAME_END   "\033[?2026l"

/* The line wrap of the terminal is off while the driver works, so the last cell of the screen can be drawn */
#define GT_ANSI_WRAP_OFF "\033[?7l"
#define GT_ANSI_WRAP_ON  "\033[?7h"

/* The input: mouse with any motion (1003), coordinates as numbers (1006), focus (1004) and bracketed paste
   (2004); the modes of the terminal are saved before and restored after */
#define GT_ANSI_INPUT_ON  "\033[?1003s\033[?1006s\033[?1004s\033[?2004s\033[?1003h\033[?1006h\033[?1004h\033[?2004h"
#define GT_ANSI_INPUT_OFF "\033[?1003l\033[?1006l\033[?1004l\033[?2004l\033[?1003r\033[?1006r\033[?1004r\033[?2004r"

/* The end of a pasted text; without it the paste ends after 2 s without input */
#define GT_ANSI_PASTE_END  "\033[201~"
#define GT_ANSI_PASTE_WAIT 2000

/* The alternate screen of the terminal; it saves the cursor of the shell and gives it back */
#define GT_ANSI_ALT_ON  "\033[?1049h"
#define GT_ANSI_ALT_OFF "\033[?1049l"

/* The colors a terminal shows: the 16 of its own palette, 256, or any RGB */
#define GT_ANSI_COLORS_16  0
#define GT_ANSI_COLORS_256 1
#define GT_ANSI_COLORS_RGB 2

/* A color that is an index of the 16 colors of the terminal, not RGB */
#define GT_ANSI_INDEX 0x1000000

typedef struct
{
   int          terminal;
   int          changedCursor;
   int          changedScreen;
   int          colorMode;     /* GT_ANSI_COLORS_* */
   uint8_t      colors[16][3]; /* the palette of GT_PALETTE */
   int          colorKnown;    /* the terminal has the colors below */
   uint32_t     colorFore;     /* 0xRRGGBB or GT_ANSI_INDEX with an index */
   uint32_t     colorBack;
   int          colorBlink;
   int          altScreen;     /* GtSetAltScreen() */
   int          cursorBlink;   /* GT_CURSORBLINKRATE: 0 a steady cursor */
   char        *title;
   char        *clipboard;     /* POSIX systems: the text given to the clipboard of the terminal */
   size_t       clipboardLength;
   int          inputReady;
   int          suspended;
   int          initialized;
   int          resized; /* the size changed; ReadKey() calls gtResizeNotify() */
   int          events[GT_ANSI_EVENTS];
   unsigned int eventCount;
   uint64_t     lastClick[3];
   int          clickRow[3];
   int          clickCol[3];
   char        *buffer;    /* the output not yet written: escape sequences and text in UTF-8 */
   size_t       length;
   size_t       size;
   size_t       frame;     /* where the frame starts in the buffer */
   size_t       frameText; /* where its changes start */
#if OS_WINDOWS
   uint16_t           *wide; /* the output as UTF-16 for the console */
   size_t              wideSize;
   HANDLE              output;
   DWORD               outputMode;
   WORD                outputAttributes;
   int                 restoreAttributes;
   int                 restoreMode;
   CONSOLE_CURSOR_INFO cursor;
   int                 restoreCursor;
   HANDLE              input;
   DWORD               inputMode;
   int                 restoreInputMode;
   int                 repeatKey;
   unsigned int        repeatCount;
   int                 highSurrogate; /* the first half of a character above U+FFFF */
   wchar_t            *savedTitle;    /* the title of the console before the program */
#else
   int             titlePushed;      /* the title of the terminal is saved on its stack */
   struct termios  saved;
   int             rawMode;
   int             inputFlags;
   int             reporting;
   unsigned char   inputBuffer[256]; /* bytes read and not yet keys */
   size_t          inputLength;
   uint64_t        inputTime;        /* when they came */
   int             pasting;          /* between the start and the end of a pasted text */
   char           *paste;            /* the pasted text so far */
   size_t          pasteLength;
   size_t          pasteSize;
   uint64_t        pasteTime;        /* when its last bytes came */
#endif
} GT_ANSI;

static int      gt_ansi_id;
static GT_FUNCS gt_ansi_super;

/* ---------------------------------------------------------------------------------------------
   Output: everything goes to a buffer and out in one write
   --------------------------------------------------------------------------------------------- */

/* Add to the output */
static void gt_ansi_Put( GT_ANSI *ansi, const char *text, size_t length )
{
   size_t size;

   if( ansi->length + length > ansi->size )
   {
      size = IIF( ansi->size, ansi->size, 4096 );
      while( size < ansi->length + length )
         size *= 2;

      ansi->buffer = ( char * )xrealloc( ansi->buffer, size );
      ansi->size = size;
   }

   memcpy( ansi->buffer + ansi->length, text, length );
   ansi->length += length;
}

static void gt_ansi_PutText( GT_ANSI *ansi, const char *text )
{
   gt_ansi_Put( ansi, text, strlen( text ) );
}

#if OS_WINDOWS

/* The output as UTF-16 in one console write: the text and the escape sequences together, without a code page */
static void gt_ansi_SendConsole( GT_BASE *gt, GT_ANSI *ansi, size_t length )
{
   size_t count, offset = 0;
   DWORD  written;

   /* one UTF-16 unit for each character, a character has at least one byte */
   if( ansi->wideSize < length )
   {
      ansi->wide = ( uint16_t * )xrealloc( ansi->wide, length * sizeof( uint16_t ) );
      ansi->wideSize = length;
   }

   count = utf8ToU16( ansi->buffer, length, ansi->wide, ansi->wideSize );
   while( offset < count && !gt->outputError )
   {
      if( !WriteConsoleW( ansi->output, ansi->wide + offset, ( DWORD )IIF( count - offset > INT_MAX, INT_MAX, count - offset ),
                          &written, NULL ) || written == 0 )
         gt->outputError = 1;
      else
         offset += written;
   }
}

#endif

/* Write the output */
static void gt_ansi_Send( GT_BASE *gt )
{
   GT_ANSI     *ansi = GT_ANSI_GET( gt );
   const char *text = ansi->buffer;
   size_t      length = ansi->length;

   ansi->length = 0;
   if( length == 0 || gt->outputError )
      return;

   if( gt->outputHandle == 1 )
      fflush( stdout );

#if OS_WINDOWS
   if( ansi->terminal )
   {
      gt_ansi_SendConsole( gt, ansi, length );
      return;
   }
#endif

   while( length && !gt->outputError )
   {
#if OS_WINDOWS
      DWORD written = 0;

      if( !WriteFile( ( HANDLE )_get_osfhandle( gt->outputHandle ), text, ( DWORD )IIF( length > INT_MAX, INT_MAX, length ),
                      &written, NULL ) )
         written = 0;
#else
      ssize_t written = write( gt->outputHandle, text, IIF( length > INT_MAX, INT_MAX, length ) );

      if( written < 0 && errno == EINTR )
         continue;

      /* the input is nonblocking, and a terminal shares it with the output */
      if( written < 0 && ( errno == EAGAIN || errno == EWOULDBLOCK ) )
      {
         struct pollfd output = { gt->outputHandle, POLLOUT, 0 };

         if( poll( &output, 1, 100 ) >= 0 )
            continue;
      }
#endif
      if( written <= 0 )
      {
         gt->outputError = 1;
         break;
      }

      text += written;
      length -= ( size_t )written;
   }
}

/* The start of a frame */
static void gt_ansi_FrameBegin( GT_ANSI *ansi )
{
   ansi->frame = ansi->length;
   if( ansi->terminal )
      gt_ansi_PutText( ansi, GT_ANSI_FRAME_BEGIN );

   ansi->frameText = ansi->length;
}

/* The end of a frame and one write; a frame without changes is not written */
static void gt_ansi_FrameEnd( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   if( ansi->length == ansi->frameText )
      ansi->length = ansi->frame;
   else if( ansi->terminal )
      gt_ansi_PutText( ansi, GT_ANSI_FRAME_END );

   gt_ansi_Send( gt );
}

/* ---------------------------------------------------------------------------------------------
   Events
   --------------------------------------------------------------------------------------------- */

/* The keys and events of the driver wait here; all go to the core, which keeps the ones the mask of Inkey()
   lets through */
static void gt_ansi_QueueEvent( GT_ANSI *ansi, int key )
{
   if( !key )
      return;

   if( ansi->eventCount && ( key == K_MOUSEMOVE || key == K_RESIZE ) && ansi->events[ansi->eventCount - 1] == key )
      return;

   if( ansi->eventCount < GT_ANSI_EVENTS )
      ansi->events[ansi->eventCount++] = key;
   else
      ansi->events[GT_ANSI_EVENTS - 1] = key;
}

static int gt_ansi_TakeEvent( GT_ANSI *ansi )
{
   int key;

   if( !ansi->eventCount )
      return 0;

   key = ansi->events[0];
   --ansi->eventCount;
   memmove( ansi->events, ansi->events + 1, ansi->eventCount * sizeof( int ) );

   return key;
}

static uint64_t gt_ansi_Milliseconds( void )
{
#if OS_WINDOWS
   return GetTickCount64();
#else
   struct timespec now;

   if( clock_gettime( CLOCK_MONOTONIC, &now ) != 0 )
      return 0;

   return ( uint64_t )now.tv_sec * 1000 + ( uint64_t )now.tv_nsec / 1000000;
#endif
}

static void gt_ansi_Mouse( GT_BASE *gt, int row, int col, unsigned int buttons, int doubleClick )
{
   static const int down[3] = { K_LBUTTONDOWN, K_RBUTTONDOWN, K_MBUTTONDOWN };
   static const int up[3] = { K_LBUTTONUP, K_RBUTTONUP, K_MBUTTONUP };
   static const int twice[3] = { K_LDBLCLK, K_RDBLCLK, K_MDBLCLK };
   GT_ANSI          *ansi = GT_ANSI_GET( gt );
   uint64_t         now = gt_ansi_Milliseconds();
   unsigned int     changed = gt->mouseButtons ^ buttons, bit;
   int              i, doublePress;

   if( row != gt->mouseRow || col != gt->mouseCol )
      gt_ansi_QueueEvent( ansi, K_MOUSEMOVE );

   gt->mouseRow = row;
   gt->mouseCol = col;
   for( i = 0; i < 3; ++i )
   {
      bit = 1u << i;
      if( !( changed & bit ) )
         continue;

      if( buttons & bit )
      {
         /* the second press on the same cell within MSetDoubleClickSpeed(); the console of Windows also says so */
         doublePress = doubleClick || ( ansi->lastClick[i] && now - ansi->lastClick[i] <= ( uint64_t )gt->mouseDoubleClickSpeed &&
                                        ansi->clickRow[i] == row && ansi->clickCol[i] == col );
         gt_ansi_QueueEvent( ansi, IIF( doublePress, twice[i], down[i] ) );
         ansi->lastClick[i] = IIF( doublePress, 0, now );
         ansi->clickRow[i] = row;
         ansi->clickCol[i] = col;
      }
      else
         gt_ansi_QueueEvent( ansi, up[i] );
   }

   gt->mouseButtons = buttons;
}

/* ---------------------------------------------------------------------------------------------
   The screen
   --------------------------------------------------------------------------------------------- */

static void gt_ansi_GetSize( GT_BASE *gt, int *rows, int *cols )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     oldRows = gt->rows, oldCols = gt->cols;
#if OS_WINDOWS
   CONSOLE_SCREEN_BUFFER_INFO info;

   if( ansi->terminal && GetConsoleScreenBufferInfo( ansi->output, &info ) )
      gt->funcs->Resize( gt, info.srWindow.Bottom - info.srWindow.Top + 1, info.srWindow.Right - info.srWindow.Left + 1 );
#else
   struct winsize size;

   if( ansi->terminal && ioctl( gt->outputHandle, TIOCGWINSZ, &size ) == 0 && size.ws_row && size.ws_col )
      gt->funcs->Resize( gt, size.ws_row, size.ws_col );
#endif

   gt_ansi_super.GetSize( gt, rows, cols );
   if( ansi->initialized && ( oldRows != *rows || oldCols != *cols ) )
   {
      gt_ansi_QueueEvent( ansi, K_RESIZE );
      ansi->resized = 1;
   }
}

static int gt_ansi_IsTerminal( int handle )
{
#if OS_WINDOWS
   DWORD mode;

   return GetConsoleMode( ( HANDLE )_get_osfhandle( handle ), &mode ) != 0;
#else
   return isatty( handle );
#endif
}

#if !OS_WINDOWS

/* Where the cursor of the terminal is: ESC [ 6 n, the answer is ESC [ row ; col R. The output of the program
   starts there, as on Windows. Keys typed before the answer are lost; without an answer in 200 ms it is 0, 0 */
static void gt_ansi_GetCursor( GT_BASE *gt )
{
   GT_ANSI       *ansi = GT_ANSI_GET( gt );
   char          answer[32];
   size_t        length = 0;
   uint64_t      start;
   unsigned char ch;
   int           row, col;

   gt_ansi_PutText( ansi, "\033[6n" );
   gt_ansi_Send( gt );
   start = gt_ansi_Milliseconds();
   while( !gt->outputError && gt_ansi_Milliseconds() - start < 200 )
   {
      struct pollfd input = { gt->inputHandle, POLLIN, 0 };

      if( poll( &input, 1, 20 ) <= 0 )
         continue;

      while( read( gt->inputHandle, &ch, 1 ) == 1 )
      {
         if( ch == 27 )
            length = 0;

         if( length < sizeof( answer ) - 1 )
            answer[length++] = ( char )ch;

         if( ch == 'R' )
         {
            answer[length] = 0;
            if( sscanf( answer, "\033[%d;%dR", &row, &col ) == 2 && row > 0 && col > 0 )
            {
               gt->row = IIF( row > gt->rows, gt->rows, row ) - 1;
               gt->col = IIF( col > gt->cols, gt->cols, col ) - 1;
            }

            return;
         }
      }
   }
}

/* ---------------------------------------------------------------------------------------------
   Signals: a program that ends or stops on a signal gives the terminal back
   --------------------------------------------------------------------------------------------- */

static const int gt_ansi_signals[] = { SIGHUP, SIGINT, SIGQUIT, SIGTERM, SIGILL, SIGABRT, SIGFPE, SIGSEGV,
#ifdef SIGBUS
                                       SIGBUS,
#endif
                                       SIGTSTP, SIGCONT };

#define GT_ANSI_SIGNALS ( sizeof( gt_ansi_signals ) / sizeof( gt_ansi_signals[0] ) )

/* What a handler needs to give the terminal back, prepared before: a handler may only call functions that are
   safe in a signal. One screen of the driver owns it */
static struct
{
   GT_ANSI               *owner;
   volatile sig_atomic_t active;
   int                   input;
   int                   output;
   int                   inputFlags;
   int                   rawMode;
   struct termios        saved;
   char                  text[160];
   size_t                length;
   int                   installed[GT_ANSI_SIGNALS];
} gt_ansi_terminal;

/* SIGCONT came: the driver takes the terminal back in ReadKey() or Refresh() */
static volatile sig_atomic_t gt_ansi_continued;

static void gt_ansi_SignalRestore( void )
{
   ssize_t written;

   if( !gt_ansi_terminal.active )
      return;

   gt_ansi_terminal.active = 0;
   written = write( gt_ansi_terminal.output, gt_ansi_terminal.text, gt_ansi_terminal.length );
   ( void )written;
   if( gt_ansi_terminal.rawMode )
      tcsetattr( gt_ansi_terminal.input, TCSANOW, &gt_ansi_terminal.saved );

   fcntl( gt_ansi_terminal.input, F_SETFL, gt_ansi_terminal.inputFlags );
}

static void gt_ansi_Signal( int number )
{
   struct sigaction action;
   sigset_t         set;
   int              error = errno;

   if( number == SIGCONT )
   {
      gt_ansi_continued = 1;
      errno = error;
      return;
   }

   gt_ansi_SignalRestore();
   memset( &action, 0, sizeof( action ) );
   action.sa_handler = SIG_DFL;
   sigemptyset( &action.sa_mask );
   sigaction( number, &action, NULL );

   if( number == SIGTSTP )
   {
      /* stop now; after SIGCONT the handler is set again and the driver takes the terminal back */
      sigemptyset( &set );
      sigaddset( &set, SIGTSTP );
      sigprocmask( SIG_UNBLOCK, &set, NULL );
      raise( SIGTSTP );
      action.sa_handler = gt_ansi_Signal;
      action.sa_flags = SA_RESTART;
      sigaction( SIGTSTP, &action, NULL );
      gt_ansi_continued = 1;
      errno = error;
      return;
   }

   /* the default action of the signal: it comes again when the handler returns */
   raise( number );
   errno = error;
}

/* The text a handler writes; again when the alternate screen or the title changes */
static void gt_ansi_SignalText( GT_ANSI *ansi )
{
   sigset_t set, previous;
   size_t   i;
   int      length;

   if( gt_ansi_terminal.owner != ansi )
      return;

   sigemptyset( &set );
   for( i = 0; i < GT_ANSI_SIGNALS; ++i )
      sigaddset( &set, gt_ansi_signals[i] );
   sigprocmask( SIG_BLOCK, &set, &previous );
   length = snprintf( gt_ansi_terminal.text, sizeof( gt_ansi_terminal.text ), "%s%s%s%s%s",
                      IIF( ansi->terminal, "\033[0m", "" ), IIF( ansi->altScreen, GT_ANSI_ALT_OFF, "" ),
                      IIF( ansi->terminal, GT_ANSI_WRAP_ON "\033[0 q\033[?25h", "" ),
                      IIF( ansi->terminal && !ansi->altScreen, "\r\n", "" ),
                      IIF( ansi->reporting, GT_ANSI_INPUT_OFF, "" ) );
   gt_ansi_terminal.length = ( size_t )IIF( length > 0, length, 0 );
   /* the title of the shell from the stack of the terminal */
   if( ansi->titlePushed && gt_ansi_terminal.length + 7 < sizeof( gt_ansi_terminal.text ) )
   {
      memcpy( gt_ansi_terminal.text + gt_ansi_terminal.length, "\033[23;0t", 7 );
      gt_ansi_terminal.length += 7;
   }

   sigprocmask( SIG_SETMASK, &previous, NULL );
}

/* The handlers, only for signals the program has not taken itself */
static void gt_ansi_SignalsOn( GT_BASE *gt )
{
   GT_ANSI          *ansi = GT_ANSI_GET( gt );
   struct sigaction action, previous;
   size_t           i;

   if( gt_ansi_terminal.owner )
      return;

   gt_ansi_terminal.owner = ansi;
   gt_ansi_terminal.input = gt->inputHandle;
   gt_ansi_terminal.output = gt->outputHandle;
   gt_ansi_terminal.inputFlags = ansi->inputFlags;
   gt_ansi_terminal.rawMode = ansi->rawMode;
   gt_ansi_terminal.saved = ansi->saved;
   gt_ansi_SignalText( ansi );

   memset( &action, 0, sizeof( action ) );
   action.sa_handler = gt_ansi_Signal;
   sigemptyset( &action.sa_mask );
   action.sa_flags = SA_RESTART;
   for( i = 0; i < GT_ANSI_SIGNALS; ++i )
   {
      if( sigaction( gt_ansi_signals[i], NULL, &previous ) == 0 && !( previous.sa_flags & SA_SIGINFO ) &&
          previous.sa_handler == SIG_DFL )
         gt_ansi_terminal.installed[i] = sigaction( gt_ansi_signals[i], &action, NULL ) == 0;
   }

   gt_ansi_terminal.active = 1;
}

/* The signals as they were before the driver */
static void gt_ansi_SignalsOff( GT_ANSI *ansi )
{
   struct sigaction action;
   size_t           i;

   if( gt_ansi_terminal.owner != ansi )
      return;

   gt_ansi_terminal.active = 0;
   memset( &action, 0, sizeof( action ) );
   action.sa_handler = SIG_DFL;
   sigemptyset( &action.sa_mask );
   for( i = 0; i < GT_ANSI_SIGNALS; ++i )
   {
      if( gt_ansi_terminal.installed[i] )
         sigaction( gt_ansi_signals[i], &action, NULL );

      gt_ansi_terminal.installed[i] = 0;
   }

   gt_ansi_terminal.owner = NULL;
}

#endif

/* The colors of the terminal: the console of Windows 10 and terminals with COLORTERM truecolor or 24bit show
   any RGB, TERM with 256color 256 colors, the others the 16 of their own palette */
static int gt_ansi_ColorMode( void )
{
#if OS_WINDOWS
   return GT_ANSI_COLORS_RGB;
#else
   const char *colorTerm = getenv( "COLORTERM" );
   const char *term = getenv( "TERM" );

   if( colorTerm && ( strstr( colorTerm, "truecolor" ) || strstr( colorTerm, "24bit" ) ) )
      return GT_ANSI_COLORS_RGB;

   if( term && strstr( term, "direct" ) )
      return GT_ANSI_COLORS_RGB;

   if( term && strstr( term, "256color" ) )
      return GT_ANSI_COLORS_256;

   return GT_ANSI_COLORS_16;
#endif
}

/* The title of the program in the terminal: on Windows the title of the console, elsewhere ESC ] 2; the title
   of the shell is saved before (on the stack of the terminal) and comes back at the end */
static void gt_ansi_ShowTitle( GT_BASE *gt )
{
   GT_ANSI     *ansi = GT_ANSI_GET( gt );
   const char *title = IIF( ansi->title, ansi->title, "" );
#if OS_WINDOWS
   wchar_t  previous[1024];
   DWORD    length;
   size_t   count;
   uint16_t *wide;

   if( !ansi->terminal )
      return;

   if( !ansi->savedTitle )
   {
      length = GetConsoleTitleW( previous, 1024 );
      ansi->savedTitle = ( wchar_t * )xgrabz( ( ( size_t )length + 1 ) * sizeof( wchar_t ) );
      memcpy( ansi->savedTitle, previous, ( size_t )length * sizeof( wchar_t ) );
   }

   wide = utf8ToUtf16Alloc( title, strlen( title ), &count );
   SetConsoleTitleW( ( const wchar_t * )wide );
   xfree( wide );
#else
   size_t i;

   if( !ansi->terminal )
      return;

   if( !ansi->titlePushed )
   {
      gt_ansi_PutText( ansi, "\033[22;0t" );
      ansi->titlePushed = 1;
      gt_ansi_SignalText( ansi );
   }

   gt_ansi_PutText( ansi, "\033]2;" );

   /* control characters would end the sequence */
   for( i = 0; title[i]; ++i )
   {
      if( ( unsigned char )title[i] >= 32 && title[i] != 127 )
         gt_ansi_Put( ansi, title + i, 1 );
   }

   gt_ansi_PutText( ansi, "\a" );
   gt_ansi_Send( gt );
#endif
}

#if OS_WINDOWS

/* Ctrl+Break and the end of the console come in a thread of their own. The handler only sets
   gt_ansi_quit; the program ends in its own thread, in ReadKey(), through quitRaise(), and the console is
   restored at exit, as after Alt+C. Restoring here would race with the drawing of the program. */
static volatile LONG gt_ansi_quit;
static GT_ANSI       *gt_ansi_console; /* the driver whose console the handler restores when the program does not end */

/* The console as before the program, from the thread of the handler: only when the program has not ended by
   itself in time */
static void gt_ansi_ConsoleRestore( void )
{
   GT_ANSI *ansi = gt_ansi_console;
   DWORD   written;
   char    text[ 40 ];
   int     length;

   if( !ansi )
      return;

   if( ansi->terminal )
   {
      length = snprintf( text, sizeof( text ), "\033[0m%s" GT_ANSI_WRAP_ON "\033[?25h",
                         IIF( ansi->altScreen, GT_ANSI_ALT_OFF, "" ) );
      if( length > 0 )
         WriteConsoleA( ansi->output, text, ( DWORD )length, &written, NULL );
   }

   if( ansi->savedTitle )
      SetConsoleTitleW( ansi->savedTitle );
   if( ansi->restoreCursor )
      SetConsoleCursorInfo( ansi->output, &ansi->cursor );
   if( ansi->restoreAttributes )
      SetConsoleTextAttribute( ansi->output, ansi->outputAttributes );
   if( ansi->restoreMode )
      SetConsoleMode( ansi->output, ansi->outputMode );
   if( ansi->restoreInputMode )
      SetConsoleMode( ansi->input, ansi->inputMode );
}

/* Ctrl+Break ends the program with SET CANCEL ON, as Alt+C, and is ignored with SET CANCEL OFF; the end of
   the console, of the session or of the system ends it always. The program gets time to end by itself;
   then the console is restored here and Windows ends the process. */
static BOOL WINAPI gt_ansi_ConsoleHandler( DWORD event )
{
   switch( event )
   {
   case CTRL_BREAK_EVENT:
      if( !setCancel )
         return TRUE;

      InterlockedExchange( &gt_ansi_quit, 1 );
      Sleep( 2000 );
      break;

   case CTRL_CLOSE_EVENT:
   case CTRL_LOGOFF_EVENT:
   case CTRL_SHUTDOWN_EVENT:
      InterlockedExchange( &gt_ansi_quit, 1 );
      Sleep( 4000 );
      break;

   default:
      return FALSE;
   }

   gt_ansi_ConsoleRestore();

   return FALSE;
}

/* In the thread of the program: a console event asked it to end */
static void gt_ansi_ConsoleQuit( void )
{
   if( InterlockedCompareExchange( &gt_ansi_quit, 0, 0 ) )
      quitRaise();
}

#endif

static void gt_ansi_Init( GT_BASE *gt, int inputHandle, int outputHandle, int errorHandle )
{
   GT_ANSI *ansi = ( GT_ANSI * )xgrabz( sizeof( GT_ANSI ) );
   int     rows, cols;
#if OS_WINDOWS
   CONSOLE_SCREEN_BUFFER_INFO info;
   DWORD                      mouseButtons = 0;
#endif

   gt->driverData[gt_ansi_id] = ansi;
   gt_ansi_super.Init( gt, inputHandle, outputHandle, errorHandle );
   memcpy( ansi->colors, gtDefaultColors, sizeof( ansi->colors ) );
   ansi->colorMode = gt_ansi_ColorMode();
   ansi->cursorBlink = GT_CURSOR_BLINK;

#if OS_WINDOWS
   ansi->output = ( HANDLE )_get_osfhandle( outputHandle );
   if( GetConsoleMode( ansi->output, &ansi->outputMode ) )
   {
      ansi->terminal = SetConsoleMode( ansi->output, ansi->outputMode | ENABLE_PROCESSED_OUTPUT |
                                                        ENABLE_VIRTUAL_TERMINAL_PROCESSING ) != 0;
      ansi->restoreMode = ansi->terminal;
      ansi->restoreCursor = GetConsoleCursorInfo( ansi->output, &ansi->cursor ) != 0;
      if( GetConsoleScreenBufferInfo( ansi->output, &info ) )
      {
         ansi->outputAttributes = info.wAttributes;
         ansi->restoreAttributes = 1;
         gt->row = info.dwCursorPosition.Y - info.srWindow.Top;
         gt->col = info.dwCursorPosition.X - info.srWindow.Left;
      }
   }

   ansi->input = ( HANDLE )_get_osfhandle( inputHandle );
   ansi->inputReady = GetConsoleMode( ansi->input, &ansi->inputMode ) != 0;
   if( ansi->inputReady )
      ansi->restoreInputMode =
         SetConsoleMode( ansi->input, ( ansi->inputMode | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT ) &
                                         ~( ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT |
                                            ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT ) ) != 0;
#else
   ansi->terminal = isatty( outputHandle );
   ansi->inputFlags = fcntl( inputHandle, F_GETFL );
   ansi->inputReady = ansi->inputFlags >= 0 && fcntl( inputHandle, F_SETFL, ansi->inputFlags | O_NONBLOCK ) == 0;
   if( ansi->inputReady && tcgetattr( inputHandle, &ansi->saved ) == 0 )
   {
      struct termios raw = ansi->saved;

      raw.c_iflag &= ~( unsigned int )( IXON | ICRNL | BRKINT | INPCK | ISTRIP );
      raw.c_lflag &= ~( unsigned int )( ICANON | ECHO | ISIG | IEXTEN );
      raw.c_cc[VMIN] = 0;
      raw.c_cc[VTIME] = 0;
      ansi->rawMode = tcsetattr( inputHandle, TCSANOW, &raw ) == 0;
   }
#endif

   gt_ansi_GetSize( gt, &rows, &cols );
#if !OS_WINDOWS
   if( ansi->terminal && ansi->rawMode )
      gt_ansi_GetCursor( gt );
#endif
   memset( gt->dirtyLines, 0, ( size_t )rows );
   gt->cursorDirty = 0;
   ansi->colorKnown = 0;
   ansi->initialized = 1;

   /* OutStd() and OutErr() to the terminal go through the screen; written past it they would be drawn over */
   GTSELF_SETFLAG( gt, GT_STDOUTCON, ansi->terminal );
   GTSELF_SETFLAG( gt, GT_STDERRCON, ansi->terminal && gt_ansi_IsTerminal( errorHandle ) );

   /* changes up to 8 equal cells apart are drawn together: shorter than moving the cursor */
   GTSELF_SETFLAG( gt, GT_REDRAWMAX, 8 );

#if OS_WINDOWS
   if( ansi->restoreInputMode && GetNumberOfConsoleMouseButtons( &mouseButtons ) )
      gt->mouseButtonCount = ( int )mouseButtons;

   gt->mousePresent = gt->mouseButtonCount > 0;
#else
   if( ansi->terminal && ansi->rawMode )
   {
      gt_ansi_PutText( ansi, GT_ANSI_INPUT_ON );
      gt_ansi_Send( gt );
      ansi->reporting = !gt->outputError;
      gt->mousePresent = ansi->reporting;
      gt->mouseButtonCount = IIF( ansi->reporting, 3, 0 );
   }
#endif

   if( ansi->terminal )
   {
      gt_ansi_PutText( ansi, GT_ANSI_WRAP_OFF );
      gt_ansi_Send( gt );
   }

#if OS_WINDOWS
   if( ( ansi->terminal || ansi->restoreInputMode ) && !gt_ansi_console &&
       SetConsoleCtrlHandler( gt_ansi_ConsoleHandler, TRUE ) )
      gt_ansi_console = ansi;
#else
   if( ansi->terminal || ansi->rawMode )
      gt_ansi_SignalsOn( gt );
#endif
}

static void gt_ansi_Move( GT_ANSI *ansi, int row, int col );

/* The terminal as it was before the driver */
static int gt_ansi_Restore( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     success = 1, outputError = gt->outputError, row, col;

#if !OS_WINDOWS
   if( gt_ansi_terminal.owner == ansi )
      gt_ansi_terminal.active = 0;
#endif

   gt->outputError = 0;
   if( ansi->changedScreen )
   {
      gt_ansi_PutText( ansi, "\033[0m" );

      /* the screen of the shell comes back from the alternate screen with its cursor; on the normal screen the
         shell, or the program of RUN, goes on below the output: at the cursor of the program, on a new line
         when the cursor is not at the start of one */
      if( ansi->terminal && ansi->altScreen )
         gt_ansi_PutText( ansi, GT_ANSI_ALT_OFF );
      else if( ansi->terminal && gt->rows > 0 && gt->cols > 0 )
      {
         row = IIF( gt->row < 0, 0, IIF( gt->row >= gt->rows, gt->rows - 1, gt->row ) );
         col = IIF( gt->col < 0, 0, IIF( gt->col >= gt->cols, gt->cols - 1, gt->col ) );
         gt_ansi_Move( ansi, row, col );
         if( col > 0 )
            gt_ansi_PutText( ansi, "\r\n" );
      }
   }

   if( ansi->terminal )
      gt_ansi_PutText( ansi, GT_ANSI_WRAP_ON );

#if OS_WINDOWS
   /* the sequences before the console mode without them */
   gt_ansi_Send( gt );
   if( ansi->savedTitle )
      SetConsoleTitleW( ansi->savedTitle );
   if( ansi->changedCursor && ansi->restoreCursor )
      success &= SetConsoleCursorInfo( ansi->output, &ansi->cursor ) != 0;
   if( ansi->changedScreen && ansi->restoreAttributes )
      success &= SetConsoleTextAttribute( ansi->output, ansi->outputAttributes ) != 0;
   if( ansi->restoreMode )
      success &= SetConsoleMode( ansi->output, ansi->outputMode ) != 0;
   if( ansi->restoreInputMode )
      success &= SetConsoleMode( ansi->input, ansi->inputMode ) != 0;
#else
   if( ansi->reporting )
      gt_ansi_PutText( ansi, GT_ANSI_INPUT_OFF );
   if( ansi->changedCursor )
      gt_ansi_PutText( ansi, "\033[0 q\033[?25h" );
   if( ansi->titlePushed )
   {
      gt_ansi_PutText( ansi, "\033[23;0t" );
      ansi->titlePushed = 0;
   }

   gt_ansi_Send( gt );
   if( ansi->rawMode )
      success &= tcsetattr( gt->inputHandle, TCSANOW, &ansi->saved ) == 0;
   if( ansi->inputReady )
      success &= fcntl( gt->inputHandle, F_SETFL, ansi->inputFlags ) == 0;
#endif

   gt->outputError |= outputError;

   return success && !gt->outputError;
}

static int gt_ansi_Suspend( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     success;

   if( ansi->suspended )
      return 1;

   gt->funcs->Refresh( gt );
   success = gt_ansi_Restore( gt );
   ansi->suspended = 1;

   return success;
}

static int gt_ansi_Resume( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     success = 1;

   if( !ansi->suspended )
      return 1;

#if OS_WINDOWS
   if( ansi->restoreMode )
      success &= SetConsoleMode( ansi->output, ansi->outputMode | ENABLE_PROCESSED_OUTPUT |
                                                  ENABLE_VIRTUAL_TERMINAL_PROCESSING ) != 0;
   if( ansi->restoreInputMode )
      success &= SetConsoleMode( ansi->input, ( ansi->inputMode | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT |
                                                ENABLE_WINDOW_INPUT ) &
                                                 ~( ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT |
                                                    ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT ) ) != 0;
#else
   if( ansi->inputReady )
      success &= fcntl( gt->inputHandle, F_SETFL, ansi->inputFlags | O_NONBLOCK ) == 0;
   if( ansi->rawMode )
   {
      struct termios raw = ansi->saved;

      raw.c_iflag &= ~( unsigned int )( IXON | ICRNL | BRKINT | INPCK | ISTRIP );
      raw.c_lflag &= ~( unsigned int )( ICANON | ECHO | ISIG | IEXTEN );
      raw.c_cc[VMIN] = raw.c_cc[VTIME] = 0;
      success &= tcsetattr( gt->inputHandle, TCSANOW, &raw ) == 0;
   }
   if( ansi->reporting )
      gt_ansi_PutText( ansi, GT_ANSI_INPUT_ON );
#endif

   if( ansi->terminal )
      gt_ansi_PutText( ansi, GT_ANSI_WRAP_OFF );
   if( ansi->terminal && ansi->altScreen )
      gt_ansi_PutText( ansi, GT_ANSI_ALT_ON );

   gt_ansi_Send( gt );
   if( !success || gt->outputError )
   {
      gt_ansi_Restore( gt );
      return 0;
   }

   ansi->suspended = 0;
   ansi->colorKnown = 0;
   if( ansi->title )
      gt_ansi_ShowTitle( gt );
#if !OS_WINDOWS
   if( gt_ansi_terminal.owner == ansi )
      gt_ansi_terminal.active = 1;
#endif

   return gt_ansi_super.Resume( gt );
}

#if !OS_WINDOWS

/* After SIGCONT: the shell had the terminal while the program was stopped; the modes of the driver and the
   whole screen again */
static void gt_ansi_Continue( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   if( !gt_ansi_continued || gt_ansi_terminal.owner != ansi )
      return;

   gt_ansi_continued = 0;
   if( ansi->suspended )
      return;

   ansi->suspended = 1;
   gt_ansi_Resume( gt );
}

#endif

static void gt_ansi_Exit( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   if( !ansi->suspended )
      gt_ansi_Restore( gt );

#if OS_WINDOWS
   if( gt_ansi_console == ansi )
   {
      gt_ansi_console = NULL;
      SetConsoleCtrlHandler( gt_ansi_ConsoleHandler, FALSE );
   }
#else
   gt_ansi_SignalsOff( ansi );
#endif

   xfree( ansi->buffer );
   xfree( ansi->title );
   xfree( ansi->clipboard );
#if OS_WINDOWS
   xfree( ansi->wide );
   xfree( ansi->savedTitle );
#else
   xfree( ansi->paste );
#endif
   xfree( ansi );
   gt->driverData[gt_ansi_id] = NULL;
   gt_ansi_super.Exit( gt );
}

static void gt_ansi_Bell( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   if( ansi->terminal && !ansi->suspended )
   {
      gt_ansi_PutText( ansi, "\a" );
      gt_ansi_Send( gt );
   }
}

static const char *gt_ansi_Version( GT_BASE *gt, int type )
{
   UNUSED( gt );

   if( type == 0 )
      return "ANSI";

   return "xDev: ANSI";
}

static int gt_ansi_SetMode( GT_BASE *gt, int rows, int cols )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     actualRows, actualCols;
#if OS_WINDOWS
   CONSOLE_SCREEN_BUFFER_INFO info;
   COORD                      buffer, largest;
   SMALL_RECT                 window;
#else
   char            sequence[48];
   int             length, attempt;
   struct timespec delay = { 0, 5000000 };
#endif

   if( !ansi->terminal || ansi->suspended || rows <= 0 || cols <= 0 )
      return 0;

   gt_ansi_GetSize( gt, &actualRows, &actualCols );
   if( actualRows == rows && actualCols == cols )
      return 1;

#if OS_WINDOWS
   if( rows > SHRT_MAX || cols > SHRT_MAX || !GetConsoleScreenBufferInfo( ansi->output, &info ) )
      return 0;

   largest = GetLargestConsoleWindowSize( ansi->output );
   if( rows > largest.Y || cols > largest.X )
      return 0;

   buffer.X = ( SHORT )IIF( cols > info.dwSize.X, cols, info.dwSize.X );
   buffer.Y = ( SHORT )IIF( rows > info.dwSize.Y, rows, info.dwSize.Y );
   if( !SetConsoleScreenBufferSize( ansi->output, buffer ) )
      return 0;

   window.Left = window.Top = 0;
   window.Right = ( SHORT )( cols - 1 );
   window.Bottom = ( SHORT )( rows - 1 );
   if( !SetConsoleWindowInfo( ansi->output, TRUE, &window ) )
   {
      SetConsoleScreenBufferSize( ansi->output, info.dwSize );
      return 0;
   }
#else
   length = snprintf( sequence, sizeof( sequence ), "\033[8;%d;%dt", rows, cols );
   gt_ansi_Put( ansi, sequence, ( size_t )length );
   gt_ansi_Send( gt );
   for( attempt = 0; attempt < 20 && !gt->outputError; ++attempt )
   {
      gt_ansi_GetSize( gt, &actualRows, &actualCols );
      if( actualRows == rows && actualCols == cols )
         break;

      nanosleep( &delay, NULL );
   }
#endif

   gt_ansi_GetSize( gt, &actualRows, &actualCols );
   gt->funcs->Flush( gt );

   return !gt->outputError && actualRows == rows && actualCols == cols;
}

static void gt_ansi_Move( GT_ANSI *ansi, int row, int col )
{
   char sequence[48];
   int  length = snprintf( sequence, sizeof( sequence ), "\033[%d;%dH", row + 1, col + 1 );

   gt_ansi_Put( ansi, sequence, ( size_t )length );
}

/* The nearest of the 16 standard colors */
static int gt_ansi_Nearest16( uint32_t rgb )
{
   long distance, best = LONG_MAX;
   int  i, index = 0, red, green, blue;

   for( i = 0; i < 16; ++i )
   {
      red = ( int )( ( rgb >> 16 ) & 0xFF ) - gtDefaultColors[i][0];
      green = ( int )( ( rgb >> 8 ) & 0xFF ) - gtDefaultColors[i][1];
      blue = ( int )( rgb & 0xFF ) - gtDefaultColors[i][2];
      distance = ( long )red * red + ( long )green * green + ( long )blue * blue;
      if( distance < best )
      {
         best = distance;
         index = i;
      }
   }

   return index;
}

/* The level of the color cube of 256 colors: 0, 95, 135, 175, 215, 255 */
static int gt_ansi_Level( int value )
{
   return IIF( value < 48, 0, IIF( value < 115, 1, ( value - 35 ) / 40 ) );
}

/* The nearest of the 256 colors: the cube 6 x 6 x 6 or the gray ramp; 0 to 15 follow the theme of the terminal */
static int gt_ansi_Nearest256( uint32_t rgb )
{
   static const int levels[6] = { 0, 95, 135, 175, 215, 255 };
   int              red = ( int )( ( rgb >> 16 ) & 0xFF ), green = ( int )( ( rgb >> 8 ) & 0xFF ), blue = ( int )( rgb & 0xFF );
   int              r = gt_ansi_Level( red ), g = gt_ansi_Level( green ), b = gt_ansi_Level( blue );
   int              average = ( red + green + blue ) / 3;
   int              gray = IIF( average < 8, 0, IIF( average > 238, 23, ( average - 8 ) / 10 ) );
   int              value = 8 + gray * 10;
   long             cube, ramp;

   cube = ( long )( red - levels[r] ) * ( red - levels[r] ) + ( long )( green - levels[g] ) * ( green - levels[g] ) +
          ( long )( blue - levels[b] ) * ( blue - levels[b] );
   ramp = ( long )( red - value ) * ( red - value ) + ( long )( green - value ) * ( green - value ) +
          ( long )( blue - value ) * ( blue - value );

   return IIF( ramp < cube, 232 + gray, 16 + 36 * r + 6 * g + b );
}

/* A color of a cell for the terminal: its RGB, or the palette color index; with 16 colors an index */
static uint32_t gt_ansi_ColorOf( GT_ANSI *ansi, uint32_t rgb, int index )
{
   if( rgb == GT_RGB_DEFAULT )
   {
      if( ansi->colorMode == GT_ANSI_COLORS_16 )
         return GT_ANSI_INDEX | ( uint32_t )index;

      rgb = ( uint32_t )ansi->colors[index][0] << 16 | ( uint32_t )ansi->colors[index][1] << 8 | ansi->colors[index][2];
   }

   if( ansi->colorMode == GT_ANSI_COLORS_16 )
      return GT_ANSI_INDEX | ( uint32_t )gt_ansi_Nearest16( rgb );

   return rgb & 0xFFFFFF;
}

/* The parameters of one color in an SGR sequence; layer 3 the text, 4 the background */
static int gt_ansi_ColorParameters( GT_ANSI *ansi, char *text, size_t size, int layer, uint32_t color )
{
   static const int ansiColors[8] = { 0, 4, 2, 6, 1, 5, 3, 7 };
   int              index;

   if( color & GT_ANSI_INDEX )
   {
      index = ( int )( color & 15 );
      return snprintf( text, size, "%d", IIF( index & 8, layer * 10 + 60, layer * 10 ) + ansiColors[index & 7] );
   }

   if( ansi->colorMode == GT_ANSI_COLORS_256 )
      return snprintf( text, size, "%d8;5;%d", layer, gt_ansi_Nearest256( color ) );

   return snprintf( text, size, "%d8;2;%u;%u;%u", layer, ( unsigned int )( color >> 16 ) & 0xFF,
                    ( unsigned int )( color >> 8 ) & 0xFF, ( unsigned int )color & 0xFF );
}

/* The colors of a cell; with SetBlink( T ) the high bit of the background blinks, else it is bright */
static void gt_ansi_Color( GT_BASE *gt, const GT_CELL *cell )
{
   GT_ANSI  *ansi = GT_ANSI_GET( gt );
   int      blink = gt->blink && ( cell->color & 0x80 );
   uint32_t fore = gt_ansi_ColorOf( ansi, cell->foreground, cell->color & 0x0F );
   uint32_t back = gt_ansi_ColorOf( ansi, cell->background, ( cell->color >> 4 ) & IIF( blink, 0x07, 0x0F ) );
   char     foreText[24], backText[24], sequence[64];
   int      length;

   if( ansi->colorKnown && ansi->colorFore == fore && ansi->colorBack == back && ansi->colorBlink == blink )
      return;

   gt_ansi_ColorParameters( ansi, foreText, sizeof( foreText ), 3, fore );
   gt_ansi_ColorParameters( ansi, backText, sizeof( backText ), 4, back );
   length = snprintf( sequence, sizeof( sequence ), "\033[0;%s;%s%sm", foreText, backText, IIF( blink, ";5", "" ) );
   gt_ansi_Put( ansi, sequence, ( size_t )length );
   ansi->colorKnown = 1;
   ansi->colorFore = fore;
   ansi->colorBack = back;
   ansi->colorBlink = blink;
}

/* The characters of the cells in UTF-8; a control character is a space */
static void gt_ansi_Text( GT_ANSI *ansi, const GT_CELL *cells, int count )
{
   char     text[4];
   uint16_t character;
   int      i;

   for( i = 0; i < count; ++i )
   {
      character = cells[i].character;
      if( character < 32 || ( character >= 127 && character < 160 ) )
         character = ' ';

      gt_ansi_Put( ansi, text, utf8Encode( text, character ) );
   }
}

static void gt_ansi_Scroll( GT_BASE *gt, int top, int left, int bottom, int right, int color, uint16_t character,
                            int rows, int cols )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   size_t  line = ( size_t )gt->cols * sizeof( GT_CELL );

   /* The whole screen one line up, as QOut() on the last line: the terminal scrolls itself and keeps the top
      line in its history */
   if( ansi->terminal && !ansi->suspended && gt->dispCount == 0 && rows == 1 && cols == 0 && top <= 0 && left <= 0 &&
       bottom >= gt->rows - 1 && right >= gt->cols - 1 )
   {
      gt_ansi_FrameBegin( ansi );
      gt->funcs->RedrawDiff( gt );
      gt_ansi_Move( ansi, gt->rows - 1, 0 );
      gt_ansi_PutText( ansi, "\n" );
      gt_ansi_FrameEnd( gt );
      memmove( gt->prevBuffer, ( char * )gt->prevBuffer + line, line * ( size_t )( gt->rows - 1 ) );
      memset( ( char * )gt->prevBuffer + line * ( size_t )( gt->rows - 1 ), 0xFF, line );
      ansi->changedScreen = 1;
   }

   gt_ansi_super.Scroll( gt, top, left, bottom, right, color, character, rows, cols );
}

/* Cells of one line to the output; Refresh() writes them */
static void gt_ansi_Redraw( GT_BASE *gt, int row, int col, int count )
{
   GT_ANSI        *ansi = GT_ANSI_GET( gt );
   const GT_CELL *cell = gt->screenBuffer + ( size_t )row * gt->cols + col;
   int            i;

   if( !ansi->terminal || ansi->suspended )
      return;

   gt_ansi_Move( ansi, row, col );
   for( i = 0; i < count; ++i )
   {
      gt_ansi_Color( gt, cell + i );
      gt_ansi_Text( ansi, cell + i, 1 );
   }

   ansi->changedScreen = 1;
   gt->cursorDirty = 1;
}

/* The changes and the cursor in one frame */
static void gt_ansi_Refresh( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     rows, cols, style = -1;
#if OS_WINDOWS
   CONSOLE_CURSOR_INFO cursor;
   static const DWORD  sizes[5] = { 13, 13, 50, 99, 66 };
#endif

#if !OS_WINDOWS
   gt_ansi_Continue( gt );
#endif
   if( ansi->suspended || ( !gt->screenActive && !gt->cursorDirty ) )
      return;

   gt_ansi_GetSize( gt, &rows, &cols );
   ansi->colorKnown = 0;
   gt_ansi_FrameBegin( ansi );
   gt_ansi_super.Refresh( gt );
   if( ansi->terminal && gt->cursorDirty && !gt->outputError )
   {
      style = IIF( gt->cursorStyle >= 0 && gt->cursorStyle <= 4, gt->cursorStyle, SC_NORMAL );
      if( gt->row < 0 || gt->row >= rows || gt->col < 0 || gt->col >= cols )
         style = SC_NONE;
      else
         gt_ansi_Move( ansi, gt->row, gt->col );
#if !OS_WINDOWS
      /* SC_NORMAL an underline, the other shapes a block; blinking with GT_CURSORBLINKRATE above 0 */
      if( style == SC_NONE )
         gt_ansi_PutText( ansi, "\033[?25l" );
      else
      {
         char sequence[24];
         int  length = snprintf( sequence, sizeof( sequence ), "\033[?25h\033[%d q",
                                 IIF( style == SC_NORMAL, 4, 2 ) - IIF( ansi->cursorBlink > 0, 1, 0 ) );

         gt_ansi_Put( ansi, sequence, ( size_t )length );
      }
#endif
   }

   gt_ansi_FrameEnd( gt );
   if( style < 0 || gt->outputError )
      return;

#if OS_WINDOWS
   /* the shape of the console cursor: SC_INSERT half, SC_SPECIAL1 full */
   cursor.bVisible = style != SC_NONE;
   cursor.dwSize = sizes[style];
   if( !SetConsoleCursorInfo( ansi->output, &cursor ) )
      gt->outputError = 1;
#endif

   ansi->changedCursor = 1;
   if( !gt->outputError )
      gt->cursorDirty = 0;
}

static void gt_ansi_WriteCon( GT_BASE *gt, const char *text, size_t length )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   /* the output is a file: the text goes there as it is */
   if( !ansi->terminal && !ansi->suspended )
   {
      gt_ansi_Put( ansi, text, length );
      gt_ansi_Send( gt );
   }

   gt_ansi_super.WriteCon( gt, text, length );
}

/* ---------------------------------------------------------------------------------------------
   Info: colors, title, clipboard, cursor, the alternate screen
   --------------------------------------------------------------------------------------------- */

/* The alternate screen on or off; the other screen shows nothing of the program, so all of it is drawn again */
static void gt_ansi_SetAltScreen( GT_BASE *gt, int on )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   on = on != 0;
   if( !ansi->terminal || on == ansi->altScreen )
      return;

   ansi->altScreen = on;
#if !OS_WINDOWS
   gt_ansi_SignalText( ansi );
#endif
   if( ansi->suspended )
      return;

   gt_ansi_PutText( ansi, IIF( on, GT_ANSI_ALT_ON, GT_ANSI_ALT_OFF ) );
   gt_ansi_Send( gt );
   ansi->changedScreen = 1;
   ansi->colorKnown = 0;
   GTSELF_EXPOSEAREA( gt, 0, 0, gt->rows - 1, gt->cols - 1 );
   gt->cursorDirty = 1;
   gt->funcs->Flush( gt );
}

#if OS_WINDOWS

/* The clipboard of Windows */
static int gt_ansi_SetClipboard( GT_BASE *gt, const char *text, size_t length )
{
   uint16_t *wide;
   size_t    count;
   HGLOBAL   memory;
   void     *target;
   int       done = 0;

   UNUSED( gt );
   wide = utf8ToUtf16Alloc( text, length, &count );
   if( OpenClipboard( NULL ) )
   {
      EmptyClipboard();
      memory = GlobalAlloc( GMEM_MOVEABLE, ( count + 1 ) * sizeof( uint16_t ) );
      target = memory ? GlobalLock( memory ) : NULL;
      if( target )
      {
         memcpy( target, wide, ( count + 1 ) * sizeof( uint16_t ) );
         GlobalUnlock( memory );
         if( SetClipboardData( CF_UNICODETEXT, memory ) )
            done = 1;
         else
            GlobalFree( memory );
      }

      CloseClipboard();
   }

   xfree( wide );

   return done;
}

static int gt_ansi_GetClipboard( GT_BASE *gt, ITEM *item )
{
   HGLOBAL         memory;
   const uint16_t *text;
   char           *utf8;
   size_t          count;
   int             read = 0;

   UNUSED( gt );
   ItemPutC( item, "" );
   if( IsClipboardFormatAvailable( CF_UNICODETEXT ) && OpenClipboard( NULL ) )
   {
      memory = GetClipboardData( CF_UNICODETEXT );
      text = memory ? ( const uint16_t * )GlobalLock( memory ) : NULL;
      if( text )
      {
         utf8 = utf16ToUtf8Alloc( text, wcslen( ( const wchar_t * )text ), &count );
         ItemPutCLPtr( item, utf8, count );
         GlobalUnlock( memory );
         read = 1;
      }

      CloseClipboard();
   }

   return read;
}

#else

/* The clipboard of the terminal: ESC ] 52 ; c ; text in base64. Terminals do not give their clipboard to a
   program, so the driver reads back the text it has given; pasting from the terminal is the bracketed paste */
static int gt_ansi_SetClipboard( GT_BASE *gt, const char *text, size_t length )
{
   static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
   GT_ANSI           *ansi = GT_ANSI_GET( gt );
   const unsigned char *bytes = ( const unsigned char * )text;
   char                 quad[4];
   uint32_t             value;
   size_t               i;

   xfree( ansi->clipboard );
   ansi->clipboard = ( char * )xgrab( length + 1 );
   memcpy( ansi->clipboard, text, length );
   ansi->clipboard[length] = 0;
   ansi->clipboardLength = length;
   if( !ansi->terminal || ansi->suspended )
      return 1;

   gt_ansi_PutText( ansi, "\033]52;c;" );
   for( i = 0; i < length; i += 3 )
   {
      value = ( uint32_t )bytes[i] << 16 | ( uint32_t )IIF( i + 1 < length, bytes[i + 1], 0 ) << 8 | IIF( i + 2 < length, bytes[i + 2], 0 );
      quad[0] = digits[( value >> 18 ) & 63];
      quad[1] = digits[( value >> 12 ) & 63];
      quad[2] = IIF( i + 1 < length, digits[( value >> 6 ) & 63], '=' );
      quad[3] = IIF( i + 2 < length, digits[value & 63], '=' );
      gt_ansi_Put( ansi, quad, 4 );
   }

   gt_ansi_PutText( ansi, "\a" );
   gt_ansi_Send( gt );

   return !gt->outputError;
}

static int gt_ansi_GetClipboard( GT_BASE *gt, ITEM *item )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   ItemPutCL( item, IIF( ansi->clipboard, ansi->clipboard, "" ), ansi->clipboardLength );

   return ansi->clipboard != NULL;
}

#endif

static int gt_ansi_Info( GT_BASE *gt, int type, GT_INFO *info )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     changed;

   switch( type )
   {
   case GT_ISGRAPHIC:
   case GT_ISCT:
   case GT_ISMULTIWIN:
      info->result = ItemPutL( info->result, 0 );
      return 1;

   case GT_ISUNICODE:
   case GT_ISSCREENPOS:
   case GT_KBDSUPPORT:
      info->result = ItemPutL( info->result, 1 );
      return 1;

   case GT_VERSION:
      info->result = ItemPutC( info->result, gt_ansi_Version( gt, ItemGetNI( info->newValue ) ) );
      return 1;

   case GT_SCREENDEPTH:
   case GT_DESKTOPDEPTH:
      info->result = ItemPutNI( info->result, IIF( ansi->colorMode == GT_ANSI_COLORS_RGB, 24,
                                                   IIF( ansi->colorMode == GT_ANSI_COLORS_256, 8, 4 ) ) );
      return 1;

   case GT_VIEWMAXHEIGHT:
   case GT_VIEWPORTHEIGHT:
   case GT_DESKTOPROWS:
      info->result = ItemPutNI( info->result, gt->rows );
      return 1;

   case GT_VIEWMAXWIDTH:
   case GT_VIEWPORTWIDTH:
   case GT_DESKTOPCOLS:
      info->result = ItemPutNI( info->result, gt->cols );
      return 1;

   case GT_PALETTE:
      changed = gtInfoPalette( info, ansi->colors );
      if( changed < 0 )
         return 0;

      if( changed )
      {
         ansi->colorKnown = 0;
         GTSELF_EXPOSEAREA( gt, 0, 0, gt->rows - 1, gt->cols - 1 );
      }

      return 1;

   case GT_WINTITLE:
      info->result = ItemPutStrUTF8( info->result, IIF( ansi->title, ansi->title, "" ) );
      if( info->newValue && IS_STRING( info->newValue ) )
      {
         xfree( ansi->title );
         ansi->title = xstrdup( ItemGetCPtr( info->newValue ) );
         if( !ansi->suspended )
            gt_ansi_ShowTitle( gt );
      }

      return 1;

   case GT_CLIPBOARDDATA:
      if( info->newValue && IS_STRING( info->newValue ) )
         gt_ansi_SetClipboard( gt, ItemGetCPtr( info->newValue ), ItemGetCLen( info->newValue ) );
      else
      {
         if( !info->result )
            info->result = ItemNew( NULL );

         gt_ansi_GetClipboard( gt, info->result );
      }

      return 1;

   case GT_CLIPBOARDPASTE:
   {
      ITEM *text = ItemNew( NULL );
      int   read = gt_ansi_GetClipboard( gt, text );

      if( read )
         gt->funcs->InkeyAddText( gt, ItemGetCPtr( text ), ItemGetCLen( text ), 1 );

      ItemRelease( text );
      info->result = ItemPutL( info->result, read );
      return 1;
   }

   case GT_CURSORBLINKRATE:
      info->result = ItemPutNI( info->result, ansi->cursorBlink );
      if( info->newValue && IS_NUMERIC( info->newValue ) )
      {
         ansi->cursorBlink = IIF( ItemGetNI( info->newValue ) > 0, ItemGetNI( info->newValue ), 0 );
         gt->cursorDirty = 1;
      }

      return 1;

   case GT_ALTSCREEN:
      info->result = ItemPutL( info->result, ansi->altScreen );
      if( info->newValue && IS_LOGICAL( info->newValue ) )
         gt_ansi_SetAltScreen( gt, ItemGetL( info->newValue ) );

      return 1;

   default:
      return gt_ansi_super.Info( gt, type, info );
   }
}

/* Colors as RGB: exact, or the nearest the terminal has */
static int gt_ansi_TrueColor( GT_BASE *gt )
{
   return GT_ANSI_GET( gt )->terminal;
}

/* ---------------------------------------------------------------------------------------------
   Keys
   --------------------------------------------------------------------------------------------- */

static int gt_ansi_AltKey( unsigned char ch )
{
   if( ch >= 'A' && ch <= 'Z' )
      ch += 'a' - 'A';

   if( ch >= 'a' && ch <= 'z' )
   {
      static const int alt[26] = { K_ALT_A, K_ALT_B, K_ALT_C, K_ALT_D, K_ALT_E, K_ALT_F, K_ALT_G, K_ALT_H, K_ALT_I,
                                   K_ALT_J, K_ALT_K, K_ALT_L, K_ALT_M, K_ALT_N, K_ALT_O, K_ALT_P, K_ALT_Q, K_ALT_R,
                                   K_ALT_S, K_ALT_T, K_ALT_U, K_ALT_V, K_ALT_W, K_ALT_X, K_ALT_Y, K_ALT_Z };

      return alt[ch - 'a'];
   }

   if( ch >= '0' && ch <= '9' )
   {
      static const int alt[10] = { K_ALT_0, K_ALT_1, K_ALT_2, K_ALT_3, K_ALT_4,
                                   K_ALT_5, K_ALT_6, K_ALT_7, K_ALT_8, K_ALT_9 };

      return alt[ch - '0'];
   }

   switch( ch )
   {
   case 27:
      return K_ALT_ESC;
   case 8:
   case 127:
      return K_ALT_BS;
   case 9:
      return K_ALT_TAB;
   case 10:
   case 13:
      return K_ALT_ENTER;
   case '=':
      return K_ALT_EQUALS;
   case '-':
      return K_ALT_MINUS;
   case '[':
      return K_ALT_OSB;
   case ']':
      return K_ALT_CSB;
   case ';':
      return K_ALT_SC;
   case ',':
      return K_ALT_COMMA;
   case '.':
      return K_ALT_PERIOD;
   case '/':
      return K_ALT_SLASH;
   case 39:
      return K_ALT_QUOTE;
   case 92:
      return K_ALT_BACKSLASH;
   case 96:
      return K_ALT_BACKQUOTE;
   default:
      return 0;
   }
}

/* Ctrl and a letter is an extended key, as in the drivers with a window: Ctrl+C is then not PgDn and Ctrl+V
   not Ins, and its key code is the character as before. The characters of Backspace, Tab and Enter stay key
   codes, a terminal sends them for the keys too */
static int gt_ansi_CtrlKey( int character, int flags )
{
   if( character < 1 || character > 26 || character == 8 || character == 9 || character == 10 || character == 13 )
      return character;

   return INKEY_NEW_KEY( 'A' + character - 1, KF_CTRL | flags );
}

#if OS_WINDOWS

static int gt_ansi_WinKey( const KEY_EVENT_RECORD *event )
{
   WORD  vk = event->wVirtualKeyCode;
   DWORD state = event->dwControlKeyState;
   int   alt = ( state & ( LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED ) ) != 0;
   int   ctrl = ( state & ( LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED ) ) != 0;
   int   shift = ( state & SHIFT_PRESSED ) != 0;
   int   character = event->uChar.UnicodeChar;

   /* AltGr is Ctrl and the right Alt: a character */
   if( character >= 32 && ctrl && ( state & RIGHT_ALT_PRESSED ) )
      return IIF( character < 128, character, INKEY_NEW_UNICODE( character ) );

   if( alt )
   {
      switch( vk )
      {
      case VK_OEM_1:
         return K_ALT_SC;
      case VK_OEM_PLUS:
         return K_ALT_EQUALS;
      case VK_OEM_COMMA:
         return K_ALT_COMMA;
      case VK_OEM_MINUS:
         return K_ALT_MINUS;
      case VK_OEM_PERIOD:
         return K_ALT_PERIOD;
      case VK_OEM_2:
         return K_ALT_SLASH;
      case VK_OEM_3:
         return K_ALT_BACKQUOTE;
      case VK_OEM_4:
         return K_ALT_OSB;
      case VK_OEM_5:
         return K_ALT_BACKSLASH;
      case VK_OEM_6:
         return K_ALT_CSB;
      case VK_OEM_7:
         return K_ALT_QUOTE;
      default:
         break;
      }
   }

   switch( vk )
   {
   case VK_UP:
      return IIF( ctrl, K_CTRL_UP, IIF( alt, K_ALT_UP, K_UP ) );
   case VK_DOWN:
      return IIF( ctrl, K_CTRL_DOWN, IIF( alt, K_ALT_DOWN, K_DOWN ) );
   case VK_LEFT:
      return IIF( ctrl, K_CTRL_LEFT, IIF( alt, K_ALT_LEFT, K_LEFT ) );
   case VK_RIGHT:
      return IIF( ctrl, K_CTRL_RIGHT, IIF( alt, K_ALT_RIGHT, K_RIGHT ) );
   case VK_HOME:
      return IIF( ctrl, K_CTRL_HOME, IIF( alt, K_ALT_HOME, K_HOME ) );
   case VK_END:
      return IIF( ctrl, K_CTRL_END, IIF( alt, K_ALT_END, K_END ) );
   case VK_PRIOR:
      return IIF( ctrl, K_CTRL_PGUP, IIF( alt, K_ALT_PGUP, K_PGUP ) );
   case VK_NEXT:
      return IIF( ctrl, K_CTRL_PGDN, IIF( alt, K_ALT_PGDN, K_PGDN ) );
   case VK_INSERT:
      return IIF( ctrl, K_CTRL_INS, IIF( alt, K_ALT_INS, K_INS ) );
   case VK_DELETE:
      return IIF( ctrl, K_CTRL_DEL, IIF( alt, K_ALT_DEL, K_DEL ) );
   case VK_BACK:
      return IIF( ctrl, K_CTRL_BS, IIF( alt, K_ALT_BS, K_BS ) );
   case VK_TAB:
      return IIF( ctrl && shift, K_CTRL_SH_TAB,
                  IIF( alt, K_ALT_TAB, IIF( ctrl, K_CTRL_TAB, IIF( shift, K_SH_TAB, K_TAB ) ) ) );
   case VK_RETURN:
      return IIF( ctrl, K_CTRL_ENTER, IIF( alt, K_ALT_ENTER, K_ENTER ) );
   case VK_ESCAPE:
      return IIF( alt, K_ALT_ESC, K_ESC );
   case VK_F1:
      return IIF( shift, K_SH_F1, IIF( ctrl, K_CTRL_F1, IIF( alt, K_ALT_F1, K_F1 ) ) );
   case VK_F2:
      return IIF( shift, K_SH_F2, IIF( ctrl, K_CTRL_F2, IIF( alt, K_ALT_F2, K_F2 ) ) );
   case VK_F3:
      return IIF( shift, K_SH_F3, IIF( ctrl, K_CTRL_F3, IIF( alt, K_ALT_F3, K_F3 ) ) );
   case VK_F4:
      return IIF( shift, K_SH_F4, IIF( ctrl, K_CTRL_F4, IIF( alt, K_ALT_F4, K_F4 ) ) );
   case VK_F5:
      return IIF( shift, K_SH_F5, IIF( ctrl, K_CTRL_F5, IIF( alt, K_ALT_F5, K_F5 ) ) );
   case VK_F6:
      return IIF( shift, K_SH_F6, IIF( ctrl, K_CTRL_F6, IIF( alt, K_ALT_F6, K_F6 ) ) );
   case VK_F7:
      return IIF( shift, K_SH_F7, IIF( ctrl, K_CTRL_F7, IIF( alt, K_ALT_F7, K_F7 ) ) );
   case VK_F8:
      return IIF( shift, K_SH_F8, IIF( ctrl, K_CTRL_F8, IIF( alt, K_ALT_F8, K_F8 ) ) );
   case VK_F9:
      return IIF( shift, K_SH_F9, IIF( ctrl, K_CTRL_F9, IIF( alt, K_ALT_F9, K_F9 ) ) );
   case VK_F10:
      return IIF( shift, K_SH_F10, IIF( ctrl, K_CTRL_F10, IIF( alt, K_ALT_F10, K_F10 ) ) );
   case VK_F11:
      return IIF( shift, K_SH_F11, IIF( ctrl, K_CTRL_F11, IIF( alt, K_ALT_F11, K_F11 ) ) );
   case VK_F12:
      return IIF( shift, K_SH_F12, IIF( ctrl, K_CTRL_F12, IIF( alt, K_ALT_F12, K_F12 ) ) );
   default:
      if( alt )
      {
         int key = gt_ansi_AltKey( ( unsigned char )vk );

         if( key )
            return key;
      }

      if( ctrl && !alt && character < 32 )
         return gt_ansi_CtrlKey( character, IIF( shift, KF_SHIFT, 0 ) );

      return IIF( character < 128, character, INKEY_NEW_UNICODE( character ) );
   }
}

static int gt_ansi_ReadInput( GT_BASE *gt )
{
   GT_ANSI      *ansi = GT_ANSI_GET( gt );
   INPUT_RECORD record;
   DWORD        count, readCount;
   int          key, character;

   if( !ansi->inputReady || ansi->suspended )
      return 0;

   if( ansi->repeatCount )
   {
      --ansi->repeatCount;
      return ansi->repeatKey;
   }

   if( !GetNumberOfConsoleInputEvents( ansi->input, &count ) )
      return 0;

   count = IIF( count > 8, 8, count );
   while( count-- )
   {
      if( !ReadConsoleInputW( ansi->input, &record, 1, &readCount ) || readCount == 0 )
         return 0;

      if( record.EventType == WINDOW_BUFFER_SIZE_EVENT )
      {
         int rows, cols;

         gt_ansi_GetSize( gt, &rows, &cols );
         return 0;
      }

      if( record.EventType == FOCUS_EVENT )
      {
         gt_ansi_QueueEvent( ansi, IIF( record.Event.FocusEvent.bSetFocus, K_GOTFOCUS, K_LOSTFOCUS ) );
         return 0;
      }

      if( record.EventType == MOUSE_EVENT )
      {
         const MOUSE_EVENT_RECORD  *mouse = &record.Event.MouseEvent;
         CONSOLE_SCREEN_BUFFER_INFO screen;
         unsigned int               buttons = 0;
         int                        row = mouse->dwMousePosition.Y, col = mouse->dwMousePosition.X;
         int                        wheel, wheelKey;

         if( mouse->dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED )
            buttons |= 1;
         if( mouse->dwButtonState & RIGHTMOST_BUTTON_PRESSED )
            buttons |= 2;
         if( mouse->dwButtonState & FROM_LEFT_2ND_BUTTON_PRESSED )
            buttons |= 4;

         if( ansi->terminal && GetConsoleScreenBufferInfo( ansi->output, &screen ) )
         {
            row -= screen.srWindow.Top;
            col -= screen.srWindow.Left;
         }

         gt_ansi_Mouse( gt, row, col, buttons, mouse->dwEventFlags == DOUBLE_CLICK );
         if( mouse->dwEventFlags & ( MOUSE_WHEELED | MOUSE_HWHEELED ) )
         {
            wheel = ( SHORT )HIWORD( mouse->dwButtonState );
            wheelKey = IIF( mouse->dwEventFlags & MOUSE_HWHEELED, IIF( wheel > 0, K_MWRIGHT, K_MWLEFT ),
                            IIF( wheel > 0, K_MWFORWARD, K_MWBACKWARD ) );
            if( wheel < 0 )
               wheel = -wheel;

            while( wheel > 0 )
            {
               gt_ansi_QueueEvent( ansi, wheelKey );
               wheel -= WHEEL_DELTA;
            }
         }

         return 0;
      }

      if( record.EventType != KEY_EVENT )
         continue;

      /* a character typed as Alt and digits of the numeric keypad comes when Alt is released; the console
         gives so also characters that are not on the keyboard */
      character = record.Event.KeyEvent.uChar.UnicodeChar;
      if( !record.Event.KeyEvent.bKeyDown )
      {
         if( record.Event.KeyEvent.wVirtualKeyCode != VK_MENU || character == 0 )
            continue;
      }
      else if( ( record.Event.KeyEvent.dwControlKeyState & ( LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED ) ) &&
               record.Event.KeyEvent.wVirtualKeyCode >= VK_NUMPAD0 && record.Event.KeyEvent.wVirtualKeyCode <= VK_NUMPAD9 )
         continue;

      /* a character above U+FFFF comes as two halves of UTF-16: one key */
      if( character >= 0xD800 && character <= 0xDBFF )
      {
         ansi->highSurrogate = character;
         continue;
      }

      if( character >= 0xDC00 && character <= 0xDFFF )
      {
         key = IIF( ansi->highSurrogate,
                    INKEY_NEW_UNICODE( 0x10000 + ( ( ansi->highSurrogate - 0xD800 ) << 10 ) + ( character - 0xDC00 ) ), 0 );
         ansi->highSurrogate = 0;
      }
      else
         key = gt_ansi_WinKey( &record.Event.KeyEvent );
      if( key )
      {
         ansi->repeatKey = key;
         ansi->repeatCount = IIF( record.Event.KeyEvent.wRepeatCount > 0, record.Event.KeyEvent.wRepeatCount - 1, 0 );
         return key;
      }
   }

   return 0;
}

#else

static int gt_ansi_CsiKey( unsigned char final, int number )
{
   if( ( number < 0 || number == 1 ) && final != '~' )
      switch( final )
      {
      case 'Z':
         return K_SH_TAB;
      case 'P':
         return K_F1;
      case 'Q':
         return K_F2;
      case 'R':
         return K_F3;
      case 'S':
         return K_F4;
      case 'A':
         return K_UP;
      case 'B':
         return K_DOWN;
      case 'C':
         return K_RIGHT;
      case 'D':
         return K_LEFT;
      case 'H':
         return K_HOME;
      case 'F':
         return K_END;
      case 'E':
      case 'G':
         return KP_CENTER;
      default:
         return 0;
      }

   if( final != '~' )
      return 0;

   switch( number )
   {
   case 1:
   case 7:
      return K_HOME;
   case 2:
      return K_INS;
   case 3:
      return K_DEL;
   case 4:
   case 8:
      return K_END;
   case 5:
      return K_PGUP;
   case 6:
      return K_PGDN;
   case 11:
      return K_F1;
   case 12:
      return K_F2;
   case 13:
      return K_F3;
   case 14:
      return K_F4;
   case 15:
      return K_F5;
   case 17:
      return K_F6;
   case 18:
      return K_F7;
   case 19:
      return K_F8;
   case 20:
      return K_F9;
   case 21:
      return K_F10;
   case 23:
      return K_F11;
   case 24:
      return K_F12;
   default:
      return 0;
   }
}

/* ESC O: arrows, F1 to F4 and the keys of the numeric keypad in its application mode */
static int gt_ansi_Ss3Key( unsigned char final )
{
   if( final >= 'p' && final <= 'y' )
      return '0' + final - 'p';

   switch( final )
   {
   case 'E':
      return KP_CENTER;
   case 'M':
      return K_ENTER;
   case 'X':
      return '=';
   case 'j':
      return '*';
   case 'k':
      return '+';
   case 'l':
      return ',';
   case 'm':
      return '-';
   case 'n':
      return '.';
   case 'o':
      return '/';
   case 'A':
      return K_UP;
   case 'B':
      return K_DOWN;
   case 'C':
      return K_RIGHT;
   case 'D':
      return K_LEFT;
   case 'P':
      return K_F1;
   case 'Q':
      return K_F2;
   case 'R':
      return K_F3;
   case 'S':
      return K_F4;
   case 'H':
      return K_HOME;
   case 'F':
      return K_END;
   default:
      return 0;
   }
}

/* The modifier of a sequence is 1 + Shift 1, Alt 2, Ctrl 4 */
static int gt_ansi_ModifiedKey( int key, int modifier )
{
   static const int functionKeys[4][12] = {
      { K_F1, K_F2, K_F3, K_F4, K_F5, K_F6, K_F7, K_F8, K_F9, K_F10, K_F11, K_F12 },
      { K_SH_F1, K_SH_F2, K_SH_F3, K_SH_F4, K_SH_F5, K_SH_F6, K_SH_F7, K_SH_F8, K_SH_F9, K_SH_F10, K_SH_F11, K_SH_F12 },
      { K_ALT_F1, K_ALT_F2, K_ALT_F3, K_ALT_F4, K_ALT_F5, K_ALT_F6, K_ALT_F7, K_ALT_F8, K_ALT_F9, K_ALT_F10, K_ALT_F11,
        K_ALT_F12 },
      { K_CTRL_F1, K_CTRL_F2, K_CTRL_F3, K_CTRL_F4, K_CTRL_F5, K_CTRL_F6, K_CTRL_F7, K_CTRL_F8, K_CTRL_F9, K_CTRL_F10,
        K_CTRL_F11, K_CTRL_F12 } };
   int flags = modifier - 1, i;
   int shift = flags & 1, alt = flags & 2, ctrl = flags & 4;

   for( i = 0; i < 12; ++i )
      if( key == functionKeys[0][i] )
         return functionKeys[IIF( shift, 1, IIF( ctrl, 3, IIF( alt, 2, 0 ) ) )][i];

   switch( key )
   {
   case K_UP:
      return IIF( ctrl, K_CTRL_UP, IIF( alt, K_ALT_UP, key ) );
   case K_DOWN:
      return IIF( ctrl, K_CTRL_DOWN, IIF( alt, K_ALT_DOWN, key ) );
   case K_LEFT:
      return IIF( ctrl, K_CTRL_LEFT, IIF( alt, K_ALT_LEFT, key ) );
   case K_RIGHT:
      return IIF( ctrl, K_CTRL_RIGHT, IIF( alt, K_ALT_RIGHT, key ) );
   case K_HOME:
      return IIF( ctrl, K_CTRL_HOME, IIF( alt, K_ALT_HOME, key ) );
   case K_END:
      return IIF( ctrl, K_CTRL_END, IIF( alt, K_ALT_END, key ) );
   case K_PGUP:
      return IIF( ctrl, K_CTRL_PGUP, IIF( alt, K_ALT_PGUP, key ) );
   case K_PGDN:
      return IIF( ctrl, K_CTRL_PGDN, IIF( alt, K_ALT_PGDN, key ) );
   case K_INS:
      return IIF( ctrl, K_CTRL_INS, IIF( alt, K_ALT_INS, key ) );
   case K_DEL:
      return IIF( ctrl, K_CTRL_DEL, IIF( alt, K_ALT_DEL, key ) );
   case K_SH_TAB:
      return IIF( ctrl, K_CTRL_SH_TAB, key );
   default:
      return key;
   }
}

/* The decoders below take the bytes at the start of inputBuffer and return 1 for a key (0 when there is
   none, as for the mouse), 0 when the sequence is not complete, -1 when it is not valid; used is the number
   of bytes the result takes. A byte ESC that ends a wrong sequence is not used: it starts the next one */

/* ESC [ < button ; column ; row M (pressed) or m (released) */
static int gt_ansi_DecodeMouse( GT_BASE *gt, size_t *used )
{
   GT_ANSI       *ansi = GT_ANSI_GET( gt );
   int           values[3] = { 0, 0, 0 }, part = 0, digits = 0, button, key;
   unsigned int  buttons = gt->mouseButtons, bit;
   size_t        i;
   unsigned char ch;

   for( i = 3; i < ansi->inputLength; ++i )
   {
      ch = ansi->inputBuffer[i];
      *used = IIF( ch == 27, i, i + 1 );
      if( ch >= '0' && ch <= '9' )
      {
         if( values[part] > ( INT_MAX - ch + '0' ) / 10 )
            return -1;

         values[part] = values[part] * 10 + ch - '0';
         digits = 1;
      }
      else if( ch == ';' && digits && part < 2 )
      {
         ++part;
         digits = 0;
      }
      else if( ( ch == 'M' || ch == 'm' ) && part == 2 && digits && values[1] > 0 && values[2] > 0 )
      {
         if( values[0] > 127 )
            return -1;

         button = values[0] & 3;
         if( values[0] & 64 )
         {
            gt_ansi_Mouse( gt, values[2] - 1, values[1] - 1, buttons, 0 );
            key = IIF( button == 0, K_MWFORWARD, IIF( button == 1, K_MWBACKWARD, IIF( button == 2, K_MWLEFT, K_MWRIGHT ) ) );
            gt_ansi_QueueEvent( ansi, key );
         }
         else
         {
            bit = IIF( button == 0, 1u, IIF( button == 1, 4u, IIF( button == 2, 2u, 0u ) ) );
            if( ch == 'm' )
               buttons &= ~bit;
            else if( !( values[0] & 32 ) )
               buttons = IIF( bit, buttons | bit, 0u );

            gt_ansi_Mouse( gt, values[2] - 1, values[1] - 1, buttons, 0 );
         }

         return 1;
      }
      else
         return -1;
   }

   return 0;
}

/* ESC [ parameters intermediates final; the first parameter is the key, the second its modifier */
static int gt_ansi_DecodeCsi( GT_BASE *gt, int *key, size_t *used )
{
   static const int linuxKeys[5] = { K_F1, K_F2, K_F3, K_F4, K_F5 };
   GT_ANSI          *ansi = GT_ANSI_GET( gt );
   int              params[2] = { -1, -1 }, count = 0, value = -1, sub = 0, modifier;
   size_t           i;
   unsigned char    ch, final = 0;

   if( ansi->inputLength < 3 )
      return 0;

   ch = ansi->inputBuffer[2];
   if( ch == '<' )
      return gt_ansi_DecodeMouse( gt, used );

   /* the console of Linux: ESC [ [ A to E are F1 to F5 */
   if( ch == '[' )
   {
      if( ansi->inputLength < 4 )
         return 0;

      ch = ansi->inputBuffer[3];
      *used = 4;
      if( ch < 'A' || ch > 'E' )
         return -1;

      *key = linuxKeys[ch - 'A'];
      return 1;
   }

   for( i = 2; i < ansi->inputLength && !final; ++i )
   {
      ch = ansi->inputBuffer[i];
      *used = IIF( ch == 27, i, i + 1 );
      if( i >= 64 )
         return -1;

      if( ch >= '0' && ch <= '9' )
      {
         if( !sub )
            value = IIF( value < 0, 0, value ) * 10 + ch - '0';

         if( value > 9999 )
            return -1;
      }
      else if( ch == ';' )
      {
         if( count < 2 )
            params[count] = value;

         ++count;
         value = -1;
         sub = 0;
      }
      else if( ch == ':' )
         sub = 1;
      else if( ch >= 0x20 && ch <= 0x3F )
         continue;
      else if( ch >= 0x40 && ch <= 0x7E )
      {
         if( count < 2 )
            params[count] = value;

         final = ch;
      }
      else
         return -1;
   }

   if( !final )
      return 0;

   /* answers of the terminal (ESC [ ? ...) are no keys */
   if( ansi->inputBuffer[2] >= 0x3C && ansi->inputBuffer[2] <= 0x3F )
      return -1;

   if( ( final == 'I' || final == 'O' ) && params[0] < 0 )
   {
      *key = IIF( final == 'I', K_GOTFOCUS, K_LOSTFOCUS );
      return 1;
   }

   /* the start of a pasted text */
   if( final == '~' && params[0] == 200 )
   {
      ansi->pasting = 1;
      ansi->pasteLength = 0;
      ansi->pasteTime = gt_ansi_Milliseconds();
      return 1;
   }

   /* the modifier is 1 + Shift 1, Alt 2, Ctrl 4; higher bits (Meta, the locks) do not count */
   modifier = IIF( params[1] > 0, ( ( params[1] - 1 ) & 7 ) + 1, 1 );
   *key = gt_ansi_CsiKey( final, params[0] );
   if( !*key )
      return -1;

   *key = gt_ansi_ModifiedKey( *key, modifier );
   return 1;
}

/* ESC O final, with some terminals ESC O modifier final */
static int gt_ansi_DecodeSs3( GT_ANSI *ansi, int *key, size_t *used )
{
   int           modifier = 1;
   size_t        i;
   unsigned char ch;

   for( i = 2; i < ansi->inputLength && i < 8; ++i )
   {
      ch = ansi->inputBuffer[i];
      *used = IIF( ch == 27, i, i + 1 );
      if( ch >= '1' && ch <= '8' )
         modifier = ch - '0';
      else if( ch == ';' )
         continue;
      else
      {
         *key = gt_ansi_Ss3Key( ch );
         if( !*key )
            return -1;

         *key = gt_ansi_ModifiedKey( *key, modifier );
         return 1;
      }
   }

   return IIF( i < 8, 0, -1 );
}

/* ESC alone is Esc; ESC and a character is Alt with it; late: no more bytes will complete the sequence */
static int gt_ansi_DecodeEscape( GT_BASE *gt, int *key, size_t *used, int late )
{
   GT_ANSI       *ansi = GT_ANSI_GET( gt );
   unsigned char ch;
   int           result;

   *used = 1;
   if( ansi->inputLength < 2 )
   {
      *key = K_ESC;
      return IIF( late, 1, 0 );
   }

   ch = ansi->inputBuffer[1];
   if( ch == '[' )
      result = gt_ansi_DecodeCsi( gt, key, used );
   else if( ch == 'O' )
      result = gt_ansi_DecodeSs3( ansi, key, used );
   else
   {
      result = 0;
      late = 1;
   }

   if( result != 0 || !late )
      return result;

   /* Esc Esc is Esc twice; Alt with a character that has no Alt code is Esc and the character */
   *key = IIF( ch == 27, 0, gt_ansi_AltKey( ch ) );
   *used = IIF( *key, 2, 1 );
   if( !*key )
      *key = K_ESC;

   return 1;
}

/* A character in UTF-8, the whole range of Unicode */
static int gt_ansi_DecodeText( GT_ANSI *ansi, int *key, size_t *used, int late )
{
   unsigned char first = ansi->inputBuffer[0];
   unsigned int  value, minimum;
   size_t        count, i;

   *used = 1;
   if( first < 128 )
   {
      *key = IIF( first == 127, K_BS, gt_ansi_CtrlKey( first, 0 ) );
      return 1;
   }

   count = IIF( first >= 0xC2 && first <= 0xDF, 2, IIF( first >= 0xE0 && first <= 0xEF, 3, IIF( first >= 0xF0 && first <= 0xF4, 4, 0 ) ) );
   if( !count )
      return -1;

   value = first & IIF( count == 2, 31u, IIF( count == 3, 15u, 7u ) );
   minimum = IIF( count == 2, 128u, IIF( count == 3, 2048u, 65536u ) );
   for( i = 1; i < count; ++i )
   {
      if( i >= ansi->inputLength )
         return IIF( late, -1, 0 );

      if( ( ansi->inputBuffer[i] & 0xC0 ) != 0x80 )
         return -1;

      value = ( value << 6 ) | ( ansi->inputBuffer[i] & 63 );
   }

   if( value < minimum || value > 0x10FFFF || ( value >= 0xD800 && value <= 0xDFFF ) )
      return -1;

   *used = count;
   *key = INKEY_NEW_UNICODE( ( int )value );
   return 1;
}

/* All bytes the terminal has; the input is nonblocking */
static void gt_ansi_Fill( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   ssize_t received;

   while( ansi->inputLength < sizeof( ansi->inputBuffer ) )
   {
      received = read( gt->inputHandle, ansi->inputBuffer + ansi->inputLength, sizeof( ansi->inputBuffer ) - ansi->inputLength );
      if( received < 0 && errno == EINTR )
         continue;

      if( received <= 0 )
         break;

      if( ansi->inputLength == 0 )
         ansi->inputTime = gt_ansi_Milliseconds();

      ansi->inputLength += ( size_t )received;
   }
}

/* The end of a paste: the text goes to the keyboard after the text still waiting, a line end is Enter */
static void gt_ansi_PasteEnd( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );

   ansi->pasting = 0;
   if( ansi->pasteLength )
      gt->funcs->InkeyAddText( gt, ansi->paste, ansi->pasteLength, 1 );

   ansi->pasteLength = 0;
}

/* Bracketed paste: the bytes up to ESC [ 201 ~ are text, not keys. Control characters other than Tab and
   line ends are dropped, so a pasted Esc does nothing */
static void gt_ansi_Paste( GT_BASE *gt )
{
   GT_ANSI       *ansi = GT_ANSI_GET( gt );
   size_t        endLength = strlen( GT_ANSI_PASTE_END ), text, i, rest;
   int           found = 0;
   unsigned char ch;

   /* the text ends at the end mark or at the bytes that may start it */
   for( text = 0; text < ansi->inputLength; ++text )
   {
      rest = ansi->inputLength - text;
      if( ansi->inputBuffer[text] == 27 &&
          memcmp( ansi->inputBuffer + text, GT_ANSI_PASTE_END, IIF( rest < endLength, rest, endLength ) ) == 0 )
      {
         found = rest >= endLength;
         break;
      }
   }

   for( i = 0; i < text; ++i )
   {
      ch = ansi->inputBuffer[i];
      if( ch < 32 && ch != '\t' && ch != '\r' && ch != '\n' )
         continue;

      if( ch == 127 )
         continue;

      if( ansi->pasteLength == ansi->pasteSize )
      {
         ansi->pasteSize = IIF( ansi->pasteSize, ansi->pasteSize * 2, 256 );
         ansi->paste = ( char * )xrealloc( ansi->paste, ansi->pasteSize );
      }

      ansi->paste[ansi->pasteLength++] = ( char )ch;
   }

   if( found )
      text += endLength;

   if( text )
   {
      ansi->inputLength -= text;
      memmove( ansi->inputBuffer, ansi->inputBuffer + text, ansi->inputLength );
      ansi->pasteTime = gt_ansi_Milliseconds();
   }

   if( found || gt_ansi_Milliseconds() - ansi->pasteTime >= GT_ANSI_PASTE_WAIT )
      gt_ansi_PasteEnd( gt );
}

static int gt_ansi_ReadInput( GT_BASE *gt )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   size_t  used;
   int     key, result, late;

   if( !ansi->inputReady || ansi->suspended )
      return 0;

   gt_ansi_Fill( gt );
   for( ;; )
   {
      if( ansi->pasting )
      {
         gt_ansi_Paste( gt );
         if( ansi->pasting )
            return 0;

         continue;
      }

      if( !ansi->inputLength )
         return 0;

      /* a terminal sends a sequence at once: what is not complete after 30 ms will not be */
      late = gt_ansi_Milliseconds() - ansi->inputTime >= 30 || ansi->inputLength == sizeof( ansi->inputBuffer );
      key = 0;
      used = 1;
      result = IIF( ansi->inputBuffer[0] == 27, gt_ansi_DecodeEscape( gt, &key, &used, late ), gt_ansi_DecodeText( ansi, &key, &used, late ) );
      if( result == 0 )
         return 0;

      used = IIF( used < 1, 1, IIF( used > ansi->inputLength, ansi->inputLength, used ) );
      ansi->inputLength -= used;
      memmove( ansi->inputBuffer, ansi->inputBuffer + used, ansi->inputLength );
      ansi->inputTime = gt_ansi_Milliseconds();
      if( result > 0 && key )
         return key;
   }
}

#endif

/* The next key or event; the core keeps the ones the mask of Inkey() lets through */
static int gt_ansi_ReadKey( GT_BASE *gt, int mask )
{
   GT_ANSI *ansi = GT_ANSI_GET( gt );
   int     rows, cols;

   UNUSED( mask );
#if OS_WINDOWS
   gt_ansi_ConsoleQuit();
#else
   gt_ansi_Continue( gt );
#endif
   if( ansi->suspended )
      return 0;

   gt_ansi_GetSize( gt, &rows, &cols );
   if( !ansi->eventCount )
      gt_ansi_QueueEvent( ansi, gt_ansi_ReadInput( gt ) );

   /* the block of the new size, outside the drawing, as in the other drivers */
   if( ansi->resized )
   {
      ansi->resized = 0;
      gtResizeNotify( gt );
   }

   return gt_ansi_TakeEvent( ansi );
}

/* ---------------------------------------------------------------------------------------------
   The driver
   --------------------------------------------------------------------------------------------- */

static int gt_ansi_FuncInit( GT_FUNCS *funcs )
{
   funcs->Init      = gt_ansi_Init;
   funcs->Exit      = gt_ansi_Exit;
   funcs->GetSize   = gt_ansi_GetSize;
   funcs->WriteCon  = gt_ansi_WriteCon;
   funcs->Refresh   = gt_ansi_Refresh;
   funcs->Redraw    = gt_ansi_Redraw;
   funcs->Scroll    = gt_ansi_Scroll;
   funcs->ReadKey   = gt_ansi_ReadKey;
   funcs->Bell      = gt_ansi_Bell;
   funcs->Suspend   = gt_ansi_Suspend;
   funcs->Resume    = gt_ansi_Resume;
   funcs->SetMode   = gt_ansi_SetMode;
   funcs->Version   = gt_ansi_Version;
   funcs->Info      = gt_ansi_Info;
   funcs->TrueColor = gt_ansi_TrueColor;

   return 1;
}

static const GT_INIT gt_ansi_driverInit = { "ANSI", gt_ansi_FuncInit, &gt_ansi_super, &gt_ansi_id };

static void __attribute__( ( constructor ) ) gt_ansi_Register( void )
{
   gtRegister( &gt_ansi_driverInit );
}

/* REQUEST GTANSI links the driver into the program */
FUNC( GTANSI )
{
   UNUSED( ctx );
}
