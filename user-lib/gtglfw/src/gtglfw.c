/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTGLFW
 * File......: gtglfw.c
 *
 */

#include "gtglfw.h"
#include "xfont-9x18.h"

#if OS_WINDOWS
#define GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_NATIVE_INCLUDE_NONE
#include <GLFW/glfw3native.h>
#elif OS_LINUX
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <strings.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
typedef struct _XDisplay Display;
typedef unsigned long    Window;
typedef unsigned long    RRCrtc;
typedef unsigned long    RROutput;
#define GLFW_EXPOSE_NATIVE_X11
#define GLFW_NATIVE_INCLUDE_NONE
#include <GLFW/glfw3native.h>
#endif

/* The system libraries of the driver */
#if OS_WINDOWS
#pragma comment( lib, "opengl32" )
#pragma comment( lib, "advapi32" )
#pragma comment( lib, "comctl32" )
#pragma comment( lib, "ole32" )
#pragma comment( lib, "shell32" )
#pragma comment( lib, "uuid" )
#pragma comment( lib, "winmm" )
#pragma comment( lib, "windowscodecs" )
#pragma comment( linker, "\"/manifestdependency:type='win32' "                                                         \
                         "name='Microsoft.Windows.Common-Controls' "                                                   \
                         "version='6.0.0.0' processorArchitecture='*' "                                                \
                         "publicKeyToken='6595b64144ccf1df' language='*'\"" )
#elif OS_LINUX
#pragma comment( lib, "GL" )
#endif

/* macOS keeps OpenGL in its own framework and marks it deprecated */
#if OS_MACOS
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GT_GLFW_GET( gt ) ( ( GT_GLFW * )( gt )->driverData[gt_glfw_id] )

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

typedef struct _GTGLFW
{
   GT_BASE        *gt;
   struct _GTGLFW *next;
   GLFWwindow     *window;
   char           *title;

   uint32_t    *canvas;
   uint8_t     *frame;
   unsigned int texture;
   int          canvasWidth;
   int          canvasHeight;
   int          frameWidth;
   int          frameHeight;
   int          rows;
   int          cols;
   int          windowWidth;
   int          windowHeight;
   int          windowX;
   int          windowY;
   int          framebufferWidth;
   int          framebufferHeight;
   float        contentScaleX;
   float        contentScaleY;
   uint8_t      colors[16][3];

   int    cursorRow;
   int    cursorCol;
   int    cursorStyle;
   int    cursorBlinkRate;
   double cursorTime;
   int    cursorVisible;

   int          mouseX;
   int          mouseY;
   int          mouseRow;
   int          mouseCol;
   unsigned int mouseButtons;
   double       clickTime[3];
   double       wheelX;
   double       wheelY;

   int     keyQueue[GT_GLFW_KEY_QUEUE_SIZE];
   int     keyScancode[GT_GLFW_KEY_QUEUE_SIZE];
   uint8_t keyRepeat[GT_GLFW_KEY_QUEUE_SIZE];
   int     keyIn;
   int     keyOut;
   int     keyFlags;
   int     keyMods;
   int     textScancode;
   int     textFlags;
   int     textRepeat;

   int selectionAnchor;
   int selectionEnd;
   int selectCopy;
   int selecting;
   int selectionActive;
   int selectionSkipUp;

   int clipTop;
   int clipLeft;
   int clipBottom;
   int clipRight;
   int gfxDepth;
   int gfxMode;

   int closeMode;
   int resizeMode;
   int savedX;
   int savedY;
   int savedWidth;
   int savedHeight;
   int clipOn;
   int resizable;
   int resizeStep;
   int windowResizePending;
   int resizePending;
   int resizeActive;
   int closePending;
   int cursorInside;
   int altEnter;
   int msgAlert;
   int mouseOn;
   int focused;
   int minimized;
   int maximized;
   int fullscreen;
   int canvasDirty;
   int presentPending;
   int presentBothBuffers;
#if OS_WINDOWS
   void *iconHandle;
   int   iconOwned;
#endif
} GT_GLFW;

typedef struct
{
   int top;
   int left;
   int bottom;
   int right;
} GTGLFW_RECT;

typedef struct
{
   uint32_t *pixels; /* straight alpha, 0xAARRGGBB */
   int       width;
   int       height;
} GTGLFW_IMAGE;

#if OS_WINDOWS
#define GT_GLFW_MSGBOX_FIRST_ID 100

typedef struct
{
   const wchar_t *title;
   const wchar_t *text;
   wchar_t      **buttons;
   int            count;
   HFONT          font;
} GTGLFW_MSGBOX;
#endif

static int      gt_glfw_id;
static GT_FUNCS gt_glfw_super;
static GT_GLFW  *gt_glfw_windows;
static int      gt_glfw_users;
static int      gt_glfw_pumpingEvents;
static int      gt_glfw_errorCode;
static char     gt_glfw_errorText[1024];

static void        gt_glfw_ClearSelection( GT_GLFW *glfw, int skipUp );
static const char *gt_glfw_Version( GT_BASE *gt, int type );
static void        gt_glfw_UpdateMetrics( GT_GLFW *glfw );
static void        gt_glfw_UpdateSizeLimits( GT_GLFW *glfw );
static int         gt_glfw_ResizeFromWindow( GT_GLFW *glfw );

static void gt_glfw_AddKeyEvent( GT_GLFW *glfw, int key, int scancode, int repeat )
{
   int next = ( glfw->keyIn + 1 ) % GT_GLFW_KEY_QUEUE_SIZE;

   if( glfw->keyIn != glfw->keyOut )
   {
      int last = IIF( glfw->keyIn == 0, GT_GLFW_KEY_QUEUE_SIZE - 1, glfw->keyIn - 1 );

      if( key == K_RESIZE && glfw->keyQueue[last] == K_RESIZE )
         return;

      if( INKEY_ISMOUSEPOS( key ) && INKEY_ISMOUSEPOS( glfw->keyQueue[last] ) )
      {
         glfw->keyQueue[last] = key;
         glfw->keyScancode[last] = scancode;
         glfw->keyRepeat[last] = IIF( repeat, 1, 0 );
         return;
      }
   }
   if( next != glfw->keyOut )
   {
      glfw->keyQueue[glfw->keyIn] = key;
      glfw->keyScancode[glfw->keyIn] = scancode;
      glfw->keyRepeat[glfw->keyIn] = IIF( repeat, 1, 0 );
      glfw->keyIn = next;
   }
}

static void gt_glfw_AddKey( GT_GLFW *glfw, int key )
{
   gt_glfw_AddKeyEvent( glfw, key, 0, 0 );
}

static void gt_glfw_DiscardKeyRepeats( GT_GLFW *glfw, int scancode )
{
   int read = glfw->keyOut;
   int write = glfw->keyOut;

   while( read != glfw->keyIn )
   {
      int next = ( read + 1 ) % GT_GLFW_KEY_QUEUE_SIZE;

      if( !glfw->keyRepeat[read] || ( scancode != 0 && glfw->keyScancode[read] != scancode ) )
      {
         if( write != read )
         {
            glfw->keyQueue[write] = glfw->keyQueue[read];
            glfw->keyScancode[write] = glfw->keyScancode[read];
            glfw->keyRepeat[write] = glfw->keyRepeat[read];
         }
         write = ( write + 1 ) % GT_GLFW_KEY_QUEUE_SIZE;
      }
      read = next;
   }
   glfw->keyIn = write;
}

static void gt_glfw_ProcessWindowRequests( void )
{
   GT_GLFW *glfw = gt_glfw_windows;

   while( glfw )
   {
      if( glfw->closePending )
      {
         glfw->closePending = 0;
         if( glfw->closeMode == 0 )
         {
            quitRaise();
            return;
         }
         if( glfw->closeMode == 1 )
            gt_glfw_AddKey( glfw, K_CLOSE );
      }
      glfw = glfw->next;
   }
}

static void gt_glfw_PumpEvents( void )
{
   if( !gt_glfw_pumpingEvents )
   {
      gt_glfw_pumpingEvents = 1;
      glfwPollEvents();
      {
         GT_GLFW *glfw = gt_glfw_windows;

         while( glfw )
         {
            if( glfw->windowResizePending )
            {
               glfw->windowResizePending = 0;
               gt_glfw_UpdateMetrics( glfw );
               gt_glfw_UpdateSizeLimits( glfw );

               /* On the full screen too, so the character grid fills the monitor */
               if( gt_glfw_ResizeFromWindow( glfw ) )
                  gtResizeNotify( glfw->gt );
            }
            glfw = glfw->next;
         }
      }
      gt_glfw_pumpingEvents = 0;
      gt_glfw_ProcessWindowRequests();
   }
}

static uint32_t gt_glfw_Color( GT_GLFW *glfw, int color )
{
   const uint8_t *rgb = glfw->colors[color & 0x0F];

   return ( ( uint32_t )rgb[0] << 16 ) | ( ( uint32_t )rgb[1] << 8 ) | rgb[2];
}

/* clears the framebuffer with the SetColorExt() background, otherwise the background of the
   SetColor() standard colour, so the area outside the grid is the margin of a terminal */
static void gt_glfw_FillEdges( GT_GLFW *glfw )
{
   uint32_t back = glfw->gt->background;
   float    red, green, blue;

   if( back == GT_RGB_DEFAULT )
      back = gt_glfw_Color( glfw, glfw->gt->colors[0] >> 4 );
   red = ( float )( ( back >> 16 ) & 0xFF ) / 255.0f;
   green = ( float )( ( back >> 8 ) & 0xFF ) / 255.0f;
   blue = ( float )( back & 0xFF ) / 255.0f;
   glClearColor( red, green, blue, 1.0f );
   glClear( GL_COLOR_BUFFER_BIT );
}

/* Fills the canvas pixels of the logical rectangle left..right, top..bottom (inclusive); the canvas
   has logical pixels. */
static void gt_glfw_FillLogical( GT_GLFW *glfw, int64_t left, int64_t top, int64_t right, int64_t bottom,
                                 uint32_t color )
{
   int x0 = ( int )MAX( left, 0 );
   int y0 = ( int )MAX( top, 0 );
   int x1 = ( int )MIN( right + 1, glfw->canvasWidth );
   int y1 = ( int )MIN( bottom + 1, glfw->canvasHeight );
   int x, y;

   for( y = y0; y < y1; ++y )
   {
      uint32_t *row = glfw->canvas + ( size_t )y * glfw->canvasWidth;

      for( x = x0; x < x1; ++x )
         row[x] = color;
   }
}

static void gt_glfw_DrawGlyph( GT_GLFW *glfw, uint16_t code, int top, int left, uint32_t color )
{
   int glyph = gtFindGlyph( code );
   int y;

   if( glyph < 0 )
      return;

   for( y = 0; y < XFONT9X18_HEIGHT; ++y )
   {
      int      targetY = top + y;
      uint16_t bits = gtFont9x18Bitmaps[glyph][y];
      int      x;

      if( targetY < 0 || targetY >= glfw->canvasHeight )
         continue;
      for( x = 0; x < XFONT9X18_WIDTH; ++x )
      {
         int targetX = left + x;

         if( targetX >= 0 && targetX < glfw->canvasWidth && ( bits & ( 0x8000U >> x ) ) != 0 )
            glfw->canvas[( size_t )targetY * glfw->canvasWidth + targetX] = color;
      }
   }
}

/* GtSetGlyph(): the picture of a character over its cell; a pixel that the picture covers in part
   takes a mix of the two colors */
static void gt_glfw_DrawPicture( GT_GLFW *glfw, const GT_GLYPH *picture, int top, int left, uint32_t fore, uint32_t back )
{
   int x, y;

   for( y = 0; y < GT_GLFW_CELL_HEIGHT; ++y )
   {
      int targetY = top + y;

      if( targetY < 0 || targetY >= glfw->canvasHeight )
         continue;
      for( x = 0; x < GT_GLFW_CELL_WIDTH; ++x )
      {
         int      targetX = left + x;
         uint32_t alpha = ( uint32_t )gtGlyphAlpha( picture, x, y, GT_GLFW_CELL_WIDTH, GT_GLFW_CELL_HEIGHT ), rest = 255 - alpha;

         if( targetX >= 0 && targetX < glfw->canvasWidth && alpha )
            glfw->canvas[( size_t )targetY * glfw->canvasWidth + targetX] =
               ( ( ( fore >> 16 & 0xFF ) * alpha + ( back >> 16 & 0xFF ) * rest ) / 255 ) << 16 |
               ( ( ( fore >> 8 & 0xFF ) * alpha + ( back >> 8 & 0xFF ) * rest ) / 255 ) << 8 |
               ( ( fore & 0xFF ) * alpha + ( back & 0xFF ) * rest ) / 255;
      }
   }
}

static void gt_glfw_DestroyCanvas( GT_GLFW *glfw )
{
   if( glfw->window && glfw->texture != 0 )
   {
      glfwMakeContextCurrent( glfw->window );
      glDeleteTextures( 1, &glfw->texture );
      glfw->texture = 0;
   }
   xfree( glfw->frame );
   xfree( glfw->canvas );
   glfw->frame = NULL;
   glfw->canvas = NULL;
}

static int gt_glfw_CreateCanvas( GT_GLFW *glfw, int rows, int cols )
{
   size_t pixelCount;

   if( rows < GT_MIN_ROWS || rows > GT_MAX_ROWS || cols < GT_MIN_COLS || cols > GT_MAX_COLS )
      return 0;

   gt_glfw_DestroyCanvas( glfw );
   glfw->rows = rows;
   glfw->cols = cols;
   glfw->canvasWidth = cols * GT_GLFW_CELL_WIDTH;
   glfw->canvasHeight = rows * GT_GLFW_CELL_HEIGHT;
   glfw->frameWidth = glfw->canvasWidth;
   glfw->frameHeight = glfw->canvasHeight;
   pixelCount = ( size_t )glfw->canvasWidth * glfw->canvasHeight;
   glfw->canvas = ( uint32_t * )xgrabzArray( pixelCount, sizeof( uint32_t ) );
   glfw->frame = ( uint8_t * )xgrabArray( pixelCount, 4 );

   glfwMakeContextCurrent( glfw->window );
   glGenTextures( 1, &glfw->texture );
   if( glfw->texture == 0 )
   {
      gt_glfw_DestroyCanvas( glfw );
      return 0;
   }
   glBindTexture( GL_TEXTURE_2D, glfw->texture );
   glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
   glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
   glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP );
   glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP );
   glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, glfw->canvasWidth, glfw->canvasHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );

   glfw->clipTop = 0;
   glfw->clipLeft = 0;
   glfw->clipBottom = glfw->canvasHeight - 1;
   glfw->clipRight = glfw->canvasWidth - 1;
   glfw->canvasDirty = 1;
   glfw->presentPending = 1;

   return 1;
}

static void gt_glfw_UpdateMetrics( GT_GLFW *glfw )
{
   glfwGetWindowSize( glfw->window, &glfw->windowWidth, &glfw->windowHeight );
   glfwGetFramebufferSize( glfw->window, &glfw->framebufferWidth, &glfw->framebufferHeight );
   glfwGetWindowContentScale( glfw->window, &glfw->contentScaleX, &glfw->contentScaleY );

   if( glfw->contentScaleX <= 0.0f )
      glfw->contentScaleX = 1.0f;

   if( glfw->contentScaleY <= 0.0f )
      glfw->contentScaleY = 1.0f;

   glfw->focused = glfwGetWindowAttrib( glfw->window, GLFW_FOCUSED ) == GLFW_TRUE;
   glfw->minimized = glfwGetWindowAttrib( glfw->window, GLFW_ICONIFIED ) == GLFW_TRUE;
   glfw->maximized = glfwGetWindowAttrib( glfw->window, GLFW_MAXIMIZED ) == GLFW_TRUE;
}

static void gt_glfw_ToPixel( GT_GLFW *glfw, int logicalWidth, int logicalHeight, int *width, int *height )
{
   double densityX = 1.0;
   double densityY = 1.0;
   double scaledWidth, scaledHeight;

   if( glfw->windowWidth > 0 && glfw->framebufferWidth > 0 )
      densityX = glfw->framebufferWidth / ( double )glfw->windowWidth;

   if( glfw->windowHeight > 0 && glfw->framebufferHeight > 0 )
      densityY = glfw->framebufferHeight / ( double )glfw->windowHeight;

   scaledWidth = logicalWidth * glfw->contentScaleX / densityX;
   scaledHeight = logicalHeight * glfw->contentScaleY / densityY;

   *width = MAX( ( int )( scaledWidth + 0.999999 ), 1 );
   *height = MAX( ( int )( scaledHeight + 0.999999 ), 1 );
}

static void gt_glfw_UpdateSizeLimits( GT_GLFW *glfw )
{
   int minWidth, minHeight, maxWidth, maxHeight;
   int gridWidth = GT_MAX_COLS * GT_GLFW_CELL_WIDTH;
   int gridHeight = GT_MAX_ROWS * GT_GLFW_CELL_HEIGHT;

   gt_glfw_ToPixel( glfw, GT_GLFW_CELL_WIDTH, GT_GLFW_CELL_HEIGHT, &minWidth, &minHeight );
   gt_glfw_ToPixel( glfw, gridWidth, gridHeight, &maxWidth, &maxHeight );
   glfwSetWindowSizeLimits( glfw->window, minWidth, minHeight, maxWidth, maxHeight );
}

static void gt_glfw_ResetWindowSize( GT_GLFW *glfw )
{
   int width, height;

   if( glfw->fullscreen )
      return;

   gt_glfw_ToPixel( glfw, glfw->canvasWidth, glfw->canvasHeight, &width, &height );
   if( width != glfw->windowWidth || height != glfw->windowHeight )
   {
      glfw->resizeActive = 1;
      glfwSetWindowSize( glfw->window, width, height );
      glfw->resizeActive = 0;
   }
   gt_glfw_UpdateMetrics( glfw );
}

static void gt_glfw_SetMousePos( GT_GLFW *glfw, int row, int col )
{
   glfw->mouseRow = row;
   glfw->mouseCol = col;
}

static int gt_glfw_SetWindowSize( GT_GLFW *glfw, int rows, int cols, int sizeWindow, int notify )
{
   int changed = rows != glfw->rows || cols != glfw->cols;

   if( rows < GT_MIN_ROWS || rows > GT_MAX_ROWS || cols < GT_MIN_COLS || cols > GT_MAX_COLS )
      return 0;

   if( changed )
   {
      gt_glfw_ClearSelection( glfw, 1 );
      if( !gt_glfw_CreateCanvas( glfw, rows, cols ) )
         return 0;

      GTSELF_RESIZE( glfw->gt, rows, cols );
      gt_glfw_SetMousePos( glfw, MIN( glfw->mouseRow, rows - 1 ), MIN( glfw->mouseCol, cols - 1 ) );
      glfw->selectionAnchor = MIN( glfw->selectionAnchor, rows * cols - 1 );
      glfw->selectionEnd = MIN( glfw->selectionEnd, rows * cols - 1 );
      glfw->resizePending = 1;
      GTSELF_EXPOSEAREA( glfw->gt, 0, 0, rows - 1, cols - 1 );
      if( notify )
         gt_glfw_AddKey( glfw, K_RESIZE );
   }

   if( sizeWindow )
      gt_glfw_ResetWindowSize( glfw );

   return 1;
}

static int gt_glfw_ResizeFromWindow( GT_GLFW *glfw )
{
   int logicalWidth, logicalHeight;
   int rows, cols;
   int changed;

   if( glfw->resizeActive || glfw->windowWidth <= 0 || glfw->windowHeight <= 0 )
      return 0;

   if( glfw->framebufferWidth <= 0 || glfw->framebufferHeight <= 0 )
      return 0;

   logicalWidth = MAX( ( int )( glfw->framebufferWidth / ( double )glfw->contentScaleX + 0.5 ), 1 );
   logicalHeight = MAX( ( int )( glfw->framebufferHeight / ( double )glfw->contentScaleY + 0.5 ), 1 );
   cols = MIN( MAX( logicalWidth / GT_GLFW_CELL_WIDTH, GT_MIN_COLS ), GT_MAX_COLS );
   rows = MIN( MAX( logicalHeight / GT_GLFW_CELL_HEIGHT, GT_MIN_ROWS ), GT_MAX_ROWS );

   changed = rows != glfw->rows || cols != glfw->cols;
   if( changed && !gt_glfw_SetWindowSize( glfw, rows, cols, 0, 1 ) )
      return 0;

   if( glfw->resizeStep && !glfw->maximized && !glfw->fullscreen )
      gt_glfw_ResetWindowSize( glfw );

   return changed;
}

static GLFWmonitor *gt_glfw_CurrentMonitor( GT_GLFW *glfw )
{
   GLFWmonitor **monitors;
   GLFWmonitor  *best = NULL;
   int           count = 0;
   int           index;
   int64_t       bestArea = -1;

   monitors = glfwGetMonitors( &count );
   for( index = 0; index < count; ++index )
   {
      const GLFWvidmode *mode = glfwGetVideoMode( monitors[index] );
      int                monitorX, monitorY;
      int64_t            left, top, right, bottom, area;

      if( !mode )
         continue;
      glfwGetMonitorPos( monitors[index], &monitorX, &monitorY );
      left = MAX( glfw->windowX, monitorX );
      top = MAX( glfw->windowY, monitorY );
      right = MIN( ( int64_t )glfw->windowX + glfw->windowWidth, ( int64_t )monitorX + mode->width );
      bottom = MIN( ( int64_t )glfw->windowY + glfw->windowHeight, ( int64_t )monitorY + mode->height );
      area = MAX( right - left, 0 ) * MAX( bottom - top, 0 );
      if( area > bestArea )
      {
         bestArea = area;
         best = monitors[index];
      }
   }

   return IIF( best, best, glfwGetPrimaryMonitor() );
}

/* Put the window with its frame in the centre of the work area of its monitor */
static void gt_glfw_CenterWindow( GT_GLFW *glfw )
{
   GLFWmonitor *monitor = gt_glfw_CurrentMonitor( glfw );
   int          areaX, areaY, areaWidth, areaHeight;
   int          frameLeft, frameTop, frameRight, frameBottom;
   int          width, height, x, y;

   if( !monitor || glfw->fullscreen )
      return;

   glfwGetMonitorWorkarea( monitor, &areaX, &areaY, &areaWidth, &areaHeight );
   glfwGetWindowFrameSize( glfw->window, &frameLeft, &frameTop, &frameRight, &frameBottom );
   width = glfw->windowWidth + frameLeft + frameRight;
   height = glfw->windowHeight + frameTop + frameBottom;
   x = areaX + MAX( ( areaWidth - width ) / 2, 0 ) + frameLeft;
   y = areaY + MAX( ( areaHeight - height ) / 2, 0 ) + frameTop;
   glfwSetWindowPos( glfw->window, x, y );
   glfwGetWindowPos( glfw->window, &glfw->windowX, &glfw->windowY );
}

static void gt_glfw_SetFullscreen( GT_GLFW *glfw, int fullscreen )
{
   if( fullscreen == glfw->fullscreen )
      return;

   if( fullscreen )
   {
      GLFWmonitor       *monitor = gt_glfw_CurrentMonitor( glfw );
      const GLFWvidmode *mode = IIF( monitor, glfwGetVideoMode( monitor ), NULL );

      if( !monitor || !mode )
         return;

      glfwGetWindowPos( glfw->window, &glfw->savedX, &glfw->savedY );
      glfwGetWindowSize( glfw->window, &glfw->savedWidth, &glfw->savedHeight );
      glfw->fullscreen = 1;
      glfwSetWindowMonitor( glfw->window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate );
   }
   else
   {
      int width = IIF( glfw->savedWidth > 0, glfw->savedWidth, glfw->canvasWidth );
      int height = IIF( glfw->savedHeight > 0, glfw->savedHeight, glfw->canvasHeight );

      glfw->fullscreen = 0;
      glfwSetWindowMonitor( glfw->window, NULL, glfw->savedX, glfw->savedY, width, height, GLFW_DONT_CARE );
   }
   gt_glfw_UpdateMetrics( glfw );
   glfwGetWindowPos( glfw->window, &glfw->windowX, &glfw->windowY );
   glfw->presentPending = 1;
}

static int gt_glfw_KeyFlags( int mods, int key )
{
   int flags = 0;

   if( ( mods & GLFW_MOD_SHIFT ) != 0 )
      flags |= KF_SHIFT;
   if( ( mods & GLFW_MOD_CONTROL ) != 0 )
      flags |= KF_CTRL;
   if( ( mods & GLFW_MOD_ALT ) != 0 )
      flags |= KF_ALT;
   if( key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_EQUAL )
      flags |= KF_KEYPAD;

   return flags;
}

static int gt_glfw_KeypadKey( int key, int mods, int *isText )
{
   int character, special;

   switch( key )
   {
      case GLFW_KEY_KP_DIVIDE: *isText = 1; return '/';
      case GLFW_KEY_KP_MULTIPLY: *isText = 1; return '*';
      case GLFW_KEY_KP_SUBTRACT: *isText = 1; return '-';
      case GLFW_KEY_KP_ADD: *isText = 1; return '+';
      case GLFW_KEY_KP_EQUAL: *isText = 1; return '=';
      case GLFW_KEY_KP_1:
         character = '1';
         special = KX_END;
         break;
      case GLFW_KEY_KP_2:
         character = '2';
         special = KX_DOWN;
         break;
      case GLFW_KEY_KP_3:
         character = '3';
         special = KX_PGDN;
         break;
      case GLFW_KEY_KP_4:
         character = '4';
         special = KX_LEFT;
         break;
      case GLFW_KEY_KP_5:
         character = '5';
         special = KX_CENTER;
         break;
      case GLFW_KEY_KP_6:
         character = '6';
         special = KX_RIGHT;
         break;
      case GLFW_KEY_KP_7:
         character = '7';
         special = KX_HOME;
         break;
      case GLFW_KEY_KP_8:
         character = '8';
         special = KX_UP;
         break;
      case GLFW_KEY_KP_9:
         character = '9';
         special = KX_PGUP;
         break;
      case GLFW_KEY_KP_0:
         character = '0';
         special = KX_INS;
         break;
      case GLFW_KEY_KP_DECIMAL:
         character = '.';
         special = KX_DEL;
         break;
      default: return 0;
   }

   if( ( mods & GLFW_MOD_NUM_LOCK ) != 0 )
   {
      *isText = 1;
      return character;
   }

   return special;
}

static int gt_glfw_SpecialKey( int key )
{
   switch( key )
   {
      case GLFW_KEY_ESCAPE: return KX_ESC;
      case GLFW_KEY_ENTER:
      case GLFW_KEY_KP_ENTER: return KX_ENTER;
      case GLFW_KEY_BACKSPACE: return KX_BS;
      case GLFW_KEY_TAB: return KX_TAB;
      case GLFW_KEY_UP: return KX_UP;
      case GLFW_KEY_DOWN: return KX_DOWN;
      case GLFW_KEY_LEFT: return KX_LEFT;
      case GLFW_KEY_RIGHT: return KX_RIGHT;
      case GLFW_KEY_HOME: return KX_HOME;
      case GLFW_KEY_END: return KX_END;
      case GLFW_KEY_PAGE_UP: return KX_PGUP;
      case GLFW_KEY_PAGE_DOWN: return KX_PGDN;
      case GLFW_KEY_INSERT: return KX_INS;
      case GLFW_KEY_DELETE: return KX_DEL;
      case GLFW_KEY_PRINT_SCREEN: return KX_PRTSCR;
      case GLFW_KEY_PAUSE: return KX_PAUSE;
      default:
         if( key >= GLFW_KEY_F1 && key <= GLFW_KEY_F12 )
            return KX_F1 + key - GLFW_KEY_F1;

         /* The standard table currently names F1 through F12.  Keep
            F13 through F25 distinct in extended input until public names
            are added to the shared inkey API. */
         if( key >= GLFW_KEY_F13 && key <= GLFW_KEY_F25 )
            return 0x1200 + key - GLFW_KEY_F13;

         return 0;
   }
}

static int gt_glfw_PrintableKey( int key )
{
   if( key >= GLFW_KEY_SPACE && key <= GLFW_KEY_GRAVE_ACCENT )
      return key;

   return 0;
}

static void gt_glfw_KeyCallback( GLFWwindow *window, int key, int scancode, int action, int mods )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );
   int     flags;
   int     value;
   int     isText = 0;

   if( !glfw )
      return;

   flags = gt_glfw_KeyFlags( mods, key );
   glfw->keyFlags = flags & ( KF_SHIFT | KF_CTRL | KF_ALT );
   glfw->keyMods = mods;

   if( action == GLFW_RELEASE )
   {
      gt_glfw_DiscardKeyRepeats( glfw, scancode );
      if( glfw->textScancode == scancode )
      {
         glfw->textScancode = 0;
         glfw->textFlags = 0;
         glfw->textRepeat = 0;
      }
      return;
   }
   if( action != GLFW_PRESS && action != GLFW_REPEAT )
      return;

   if( action == GLFW_PRESS && key == GLFW_KEY_ENTER && ( mods & GLFW_MOD_ALT ) != 0 && glfw->altEnter )
   {
      glfw->textScancode = 0;
      glfw->textFlags = 0;
      glfw->textRepeat = 0;
      gt_glfw_SetFullscreen( glfw, !glfw->fullscreen );
      return;
   }

   value = gt_glfw_SpecialKey( key );
   if( value == 0 && ( flags & KF_KEYPAD ) != 0 )
      value = gt_glfw_KeypadKey( key, mods, &isText );

   if( ( isText || value == 0 ) && ( flags & ( KF_CTRL | KF_ALT ) ) == 0 )
   {
      glfw->textScancode = scancode;
      glfw->textFlags = IIF( isText, flags, flags & KF_SHIFT );
      glfw->textRepeat = action == GLFW_REPEAT;
      return;
   }
   if( value != 0 )
   {
      gt_glfw_AddKeyEvent( glfw, INKEY_NEW_KEY( value, flags ), scancode, action == GLFW_REPEAT );
      return;
   }

   value = gt_glfw_PrintableKey( key );
   if( value != 0 && ( flags & ( KF_CTRL | KF_ALT ) ) != ( KF_CTRL | KF_ALT ) )
      gt_glfw_AddKeyEvent( glfw, INKEY_NEW_KEY( value, flags ), scancode, action == GLFW_REPEAT );
   else
   {
      glfw->textScancode = scancode;
      glfw->textFlags = 0;
      glfw->textRepeat = action == GLFW_REPEAT;
   }
}

static void gt_glfw_CharCallback( GLFWwindow *window, unsigned int codepoint )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );
   int     key;

   if( !glfw || codepoint == 0 )
      return;

   if( codepoint > 0x10FFFF || ( codepoint >= 0xD800 && codepoint <= 0xDFFF ) )
      codepoint = 0xFFFD;

   key = INKEY_NEW_UNICODEF( ( int )codepoint, glfw->textFlags );
   gt_glfw_AddKeyEvent( glfw, key, glfw->textScancode, glfw->textRepeat );
}

static unsigned int gt_glfw_MouseButtonMask( int button )
{
   return IIF( button >= MBUTTON_LEFT && button <= MBUTTON_MIDDLE, 1U << button, 0 );
}

static int gt_glfw_MouseButtonIndex( int button )
{
   switch( button )
   {
      case GLFW_MOUSE_BUTTON_LEFT: return MBUTTON_LEFT;
      case GLFW_MOUSE_BUTTON_RIGHT: return MBUTTON_RIGHT;
      case GLFW_MOUSE_BUTTON_MIDDLE: return MBUTTON_MIDDLE;
      default: return -1;
   }
}

static int gt_glfw_MouseButtonKey( int button, int down, int doubleClick )
{
   if( button == MBUTTON_LEFT )
      return IIF( down, IIF( doubleClick, K_LDBLCLK, K_LBUTTONDOWN ), K_LBUTTONUP );

   if( button == MBUTTON_RIGHT )
      return IIF( down, IIF( doubleClick, K_RDBLCLK, K_RBUTTONDOWN ), K_RBUTTONUP );

   if( button == MBUTTON_MIDDLE )
      return IIF( down, IIF( doubleClick, K_MDBLCLK, K_MBUTTONDOWN ), K_MBUTTONUP );

   return 0;
}

static void gt_glfw_ClearSelection( GT_GLFW *glfw, int skipUp )
{
   int wasSelecting = glfw->selecting;

   if( glfw->selectionActive )
      glfw->presentPending = 1;

   glfw->selecting = 0;
   glfw->selectionActive = 0;

   if( wasSelecting )
      glfw->selectionSkipUp = skipUp;
}

static void gt_glfw_UpdateSelection( GT_GLFW *glfw )
{
   int end = glfw->mouseRow * glfw->cols + glfw->mouseCol;

   if( glfw->selecting && end != glfw->selectionEnd )
   {
      glfw->selectionEnd = end;
      glfw->presentPending = 1;
   }
}

/* Puts the UTF-8 text on the clipboard; returns whether it was put. */
static int gt_glfw_SetClipboard( const char *text, size_t length )
{
   const char *end;
   char       *copy;
   int         error;

   if( !text )
      return 0;

   end = ( const char * )memchr( text, '\0', length );
   if( end )
      length = ( size_t )( end - text );

   copy = ( char * )xgrab( length + 1 );
   memcpy( copy, text, length );
   copy[length] = '\0';

   glfwGetError( NULL );
   glfwSetClipboardString( NULL, copy );
   error = glfwGetError( NULL );
   xfree( copy );

   return error == GLFW_NO_ERROR;
}

/* Puts the clipboard text into item, an empty string without text; returns whether text was read. */
static int gt_glfw_GetClipboard( ITEM *item )
{
   const char *text = glfwGetClipboardString( NULL );

   ItemPutC( item, IIF( text, text, "" ) );

   return text != NULL;
}

static void gt_glfw_CopySelection( GT_GLFW *glfw )
{
   int         anchorRow = glfw->selectionAnchor / glfw->cols;
   int         anchorCol = glfw->selectionAnchor % glfw->cols;
   int         endRow = glfw->selectionEnd / glfw->cols;
   int         endCol = glfw->selectionEnd % glfw->cols;
   int         left = MIN( anchorCol, endCol );
   int         top = MIN( anchorRow, endRow );
   int         right = MAX( anchorCol, endCol );
   int         bottom = MAX( anchorRow, endRow );
   size_t      rowCount = ( size_t )( bottom - top + 1 );
   size_t      colCount = ( size_t )( right - left + 1 );
   const char *eol = IIF( OS_WINDOWS, "\r\n", "\n" );
   size_t      eolLength = IIF( rowCount > 1, strlen( eol ), 0 );
   size_t      capacity = rowCount * ( colCount * 3 + eolLength ) + 1;
   size_t      length = 0;
   char       *text = ( char * )xgrab( capacity );
   int         row;

   for( row = top; row <= bottom; ++row )
   {
      int col;

      for( col = left; col <= right; ++col )
      {
         int      color;
         uint8_t  attr;
         uint16_t character;

         if( GTSELF_GETSCRCHAR( glfw->gt, row, col, &color, &attr, &character ) )
            length += utf8Encode( text + length, character );
      }
      if( eolLength > 0 )
      {
         memcpy( text + length, eol, eolLength );
         length += eolLength;
      }
   }
   text[length] = '\0';
   gt_glfw_SetClipboard( text, length );
   xfree( text );
}

static void gt_glfw_UpdateMousePosition( GT_GLFW *glfw, double x, double y, int addEvent )
{
   /* window coordinates to grid pixels: the grid is not stretched, it starts in the top left corner */
   int mouseX = 0;
   int mouseY = 0;
   int oldX = glfw->mouseX;
   int oldY = glfw->mouseY;

   if( glfw->windowWidth > 0 )
      mouseX = ( int )( x * glfw->framebufferWidth / ( glfw->windowWidth * ( double )glfw->contentScaleX ) );

   if( glfw->windowHeight > 0 )
      mouseY = ( int )( y * glfw->framebufferHeight / ( glfw->windowHeight * ( double )glfw->contentScaleY ) );

   mouseX = MIN( MAX( mouseX, 0 ), glfw->canvasWidth - 1 );
   mouseY = MIN( MAX( mouseY, 0 ), glfw->canvasHeight - 1 );
   glfw->mouseX = mouseX;
   glfw->mouseY = mouseY;
   gt_glfw_SetMousePos( glfw, MIN( MAX( mouseY / GT_GLFW_CELL_HEIGHT, 0 ), glfw->rows - 1 ),
                        MIN( MAX( mouseX / GT_GLFW_CELL_WIDTH, 0 ), glfw->cols - 1 ) );

   if( addEvent && ( mouseX != oldX || mouseY != oldY ) )
      gt_glfw_AddKey( glfw, INKEY_NEW_MPOS( glfw->mouseCol, glfw->mouseRow ) );
}

static void gt_glfw_CursorPositionCallback( GLFWwindow *window, double x, double y )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw && ( glfw->mouseOn || glfw->selecting ) )
   {
      gt_glfw_UpdateMousePosition( glfw, x, y, glfw->mouseOn && !glfw->selecting );
      gt_glfw_UpdateSelection( glfw );
   }
}

static void gt_glfw_CursorEnterCallback( GLFWwindow *window, int entered )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->cursorInside = entered == GLFW_TRUE;
      if( !glfw->cursorInside && glfw->mouseOn )
         gt_glfw_AddKey( glfw, K_NCMOUSEMOVE );
   }
}

static void gt_glfw_MouseButtonCallback( GLFWwindow *window, int glfwButton, int action, int mods )
{
   GT_GLFW      *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );
   int          button = gt_glfw_MouseButtonIndex( glfwButton );
   int          down = action == GLFW_PRESS;
   int          selectionStart;
   int          doubleClick = 0;
   unsigned int mask;
   double       x, y;
   int          key;

   if( !glfw || button < 0 || ( action != GLFW_PRESS && action != GLFW_RELEASE ) )
      return;

   if( !glfw->mouseOn && !glfw->selectCopy && !glfw->selecting )
      return;

   glfw->keyMods = mods;
   glfwGetCursorPos( window, &x, &y );
   selectionStart = 0;
   if( down && button == MBUTTON_LEFT && glfw->selectCopy && !glfw->selecting )
      selectionStart = ( mods & GLFW_MOD_SHIFT ) != 0;
   gt_glfw_UpdateMousePosition( glfw, x, y, glfw->mouseOn && !glfw->selecting && !selectionStart );
   mask = gt_glfw_MouseButtonMask( button );

   if( selectionStart )
   {
      glfw->selectionAnchor = glfw->selectionEnd = glfw->mouseRow * glfw->cols + glfw->mouseCol;
      glfw->selecting = 1;
      glfw->selectionActive = 1;
      glfw->selectionSkipUp = 0;
      glfw->mouseButtons &= ~mask;
      glfw->clickTime[button] = 0.0;
      glfw->presentPending = 1;
      return;
   }
   if( !down && button == MBUTTON_LEFT && glfw->selecting )
   {
      gt_glfw_UpdateSelection( glfw );
      gt_glfw_CopySelection( glfw );
      gt_glfw_ClearSelection( glfw, 0 );
      glfw->mouseButtons &= ~mask;
      glfw->clickTime[button] = 0.0;
      return;
   }
   if( !down && button == MBUTTON_LEFT && glfw->selectionSkipUp )
   {
      glfw->selectionSkipUp = 0;
      return;
   }
   if( !glfw->mouseOn )
      return;

   if( down )
   {
      double now = glfwGetTime();
      int    speed = GTSELF_MOUSEGETDOUBLECLICKSPEED( glfw->gt );

      doubleClick = glfw->clickTime[button] > 0.0 && ( now - glfw->clickTime[button] ) * 1000.0 <= speed;
      glfw->clickTime[button] = now;
      glfw->mouseButtons |= mask;
   }
   else
      glfw->mouseButtons &= ~mask;

   key = gt_glfw_MouseButtonKey( button, down, doubleClick );
   gt_glfw_AddKey( glfw, INKEY_NEW_MKEY( key, gt_glfw_KeyFlags( mods, GLFW_KEY_UNKNOWN ) ) );
}

static void gt_glfw_ScrollCallback( GLFWwindow *window, double xOffset, double yOffset )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );
   double  x, y;
   int     flags;

   if( !glfw || !glfw->mouseOn )
      return;

   glfwGetCursorPos( window, &x, &y );
   gt_glfw_UpdateMousePosition( glfw, x, y, 1 );
   flags = glfw->keyFlags;
   glfw->wheelX += xOffset;
   glfw->wheelY += yOffset;

   while( glfw->wheelY >= 1.0 )
   {
      gt_glfw_AddKey( glfw, INKEY_NEW_MKEY( K_MWFORWARD, flags ) );
      glfw->wheelY -= 1.0;
   }
   while( glfw->wheelY <= -1.0 )
   {
      gt_glfw_AddKey( glfw, INKEY_NEW_MKEY( K_MWBACKWARD, flags ) );
      glfw->wheelY += 1.0;
   }
   while( glfw->wheelX >= 1.0 )
   {
      gt_glfw_AddKey( glfw, INKEY_NEW_MKEY( K_MWRIGHT, flags ) );
      glfw->wheelX -= 1.0;
   }
   while( glfw->wheelX <= -1.0 )
   {
      gt_glfw_AddKey( glfw, INKEY_NEW_MKEY( K_MWLEFT, flags ) );
      glfw->wheelX += 1.0;
   }
}

static void gt_glfw_WindowPositionCallback( GLFWwindow *window, int x, int y )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->windowX = x;
      glfw->windowY = y;
   }
}

static void gt_glfw_CloseCallback( GLFWwindow *window )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   glfwSetWindowShouldClose( window, GLFW_FALSE );
   if( glfw )
      glfw->closePending = 1;
}

static void gt_glfw_WindowSizeCallback( GLFWwindow *window, int width, int height )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->windowWidth = width;
      glfw->windowHeight = height;
      glfw->windowResizePending = 1;
      glfw->presentPending = 1;
   }
}

static void gt_glfw_FramebufferSizeCallback( GLFWwindow *window, int width, int height )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->framebufferWidth = width;
      glfw->framebufferHeight = height;
      glfw->windowResizePending = 1;
      glfw->presentBothBuffers = 1;
      glfw->presentPending = 1;
   }
}

static void gt_glfw_ContentScaleCallback( GLFWwindow *window, float scaleX, float scaleY )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->contentScaleX = IIF( scaleX > 0.0f, scaleX, 1.0f );
      glfw->contentScaleY = IIF( scaleY > 0.0f, scaleY, 1.0f );
      glfw->windowResizePending = 1;
      glfw->presentPending = 1;
   }
}

static void gt_glfw_WindowRefreshCallback( GLFWwindow *window )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
      glfw->presentPending = 1;
}

static void gt_glfw_FocusCallback( GLFWwindow *window, int focused )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      int newFocused = focused == GLFW_TRUE;

      if( glfw->focused != newFocused )
      {
         glfw->focused = newFocused;
         if( newFocused )
            gt_glfw_AddKey( glfw, K_GOTFOCUS );
         else
         {
            glfw->keyFlags = 0;
            glfw->keyMods = 0;
            glfw->textScancode = 0;
            glfw->textFlags = 0;
            glfw->textRepeat = 0;
            glfw->mouseButtons = 0;
            gt_glfw_ClearSelection( glfw, 1 );
            glfw->clickTime[0] = glfw->clickTime[1] = glfw->clickTime[2] = 0.0;
            glfw->wheelX = glfw->wheelY = 0.0;
            gt_glfw_DiscardKeyRepeats( glfw, 0 );
            gt_glfw_AddKey( glfw, K_LOSTFOCUS );
         }
      }
      glfw->cursorVisible = 1;
      glfw->cursorTime = glfwGetTime();
      glfw->presentPending = 1;
   }
}

static void gt_glfw_IconifyCallback( GLFWwindow *window, int iconified )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->minimized = iconified == GLFW_TRUE;
      glfw->presentPending = 1;
   }
}

static void gt_glfw_MaximizeCallback( GLFWwindow *window, int maximized )
{
   GT_GLFW *glfw = ( GT_GLFW * )glfwGetWindowUserPointer( window );

   if( glfw )
   {
      glfw->maximized = maximized == GLFW_TRUE;
      glfw->windowResizePending = 1;
      glfw->presentPending = 1;
   }
}

static void gt_glfw_RegisterWindowCallbacks( GT_GLFW *glfw )
{
   glfwSetKeyCallback( glfw->window, gt_glfw_KeyCallback );
   glfwSetCharCallback( glfw->window, gt_glfw_CharCallback );
   glfwSetCursorPosCallback( glfw->window, gt_glfw_CursorPositionCallback );
   glfwSetCursorEnterCallback( glfw->window, gt_glfw_CursorEnterCallback );
   glfwSetMouseButtonCallback( glfw->window, gt_glfw_MouseButtonCallback );
   glfwSetScrollCallback( glfw->window, gt_glfw_ScrollCallback );
   glfwSetWindowPosCallback( glfw->window, gt_glfw_WindowPositionCallback );
   glfwSetWindowSizeCallback( glfw->window, gt_glfw_WindowSizeCallback );
   glfwSetFramebufferSizeCallback( glfw->window, gt_glfw_FramebufferSizeCallback );
   glfwSetWindowContentScaleCallback( glfw->window, gt_glfw_ContentScaleCallback );
   glfwSetWindowRefreshCallback( glfw->window, gt_glfw_WindowRefreshCallback );
   glfwSetWindowFocusCallback( glfw->window, gt_glfw_FocusCallback );
   glfwSetWindowIconifyCallback( glfw->window, gt_glfw_IconifyCallback );
   glfwSetWindowMaximizeCallback( glfw->window, gt_glfw_MaximizeCallback );
   glfwSetWindowCloseCallback( glfw->window, gt_glfw_CloseCallback );
}

static void gt_glfw_UnregisterWindowCallbacks( GT_GLFW *glfw )
{
   glfwSetKeyCallback( glfw->window, NULL );
   glfwSetCharCallback( glfw->window, NULL );
   glfwSetCursorPosCallback( glfw->window, NULL );
   glfwSetCursorEnterCallback( glfw->window, NULL );
   glfwSetMouseButtonCallback( glfw->window, NULL );
   glfwSetScrollCallback( glfw->window, NULL );
   glfwSetWindowPosCallback( glfw->window, NULL );
   glfwSetWindowSizeCallback( glfw->window, NULL );
   glfwSetFramebufferSizeCallback( glfw->window, NULL );
   glfwSetWindowContentScaleCallback( glfw->window, NULL );
   glfwSetWindowRefreshCallback( glfw->window, NULL );
   glfwSetWindowFocusCallback( glfw->window, NULL );
   glfwSetWindowIconifyCallback( glfw->window, NULL );
   glfwSetWindowMaximizeCallback( glfw->window, NULL );
   glfwSetWindowCloseCallback( glfw->window, NULL );
}

/* The cursor of the screen. A visible cursor moves only with syncPos, in ReadKey() after the program has finished
   its screen updates; a Refresh() in between does not show it at a passing position */
static void gt_glfw_UpdateCursor( GT_GLFW *glfw, int syncPos )
{
   int    oldVisible = glfw->cursorVisible;
   double now = glfwGetTime();
   int    moved = 0;
   int    row, col, style, changed;

   GTSELF_GETSCRCURSOR( glfw->gt, &row, &col, &style );
   if( row < 0 || col < 0 || row >= glfw->rows || col >= glfw->cols )
      style = SC_NONE;
   if( style < SC_NONE || style > SC_SPECIAL2 )
      style = SC_NONE;

   changed = row != glfw->cursorRow || col != glfw->cursorCol || style != glfw->cursorStyle;
   if( ( syncPos || style == SC_NONE ) && changed )
   {
      glfw->cursorRow = row;
      glfw->cursorCol = col;
      glfw->cursorStyle = style;
      glfw->cursorTime = now;
      glfw->cursorVisible = 1;
      moved = 1;
   }
   if( glfw->cursorBlinkRate == 0 || !glfw->focused || glfw->cursorStyle == SC_NONE )
   {
      glfw->cursorVisible = 1;
      glfw->cursorTime = now;
   }
   else if( now - glfw->cursorTime >= glfw->cursorBlinkRate / 1000.0 )
   {
      int steps = ( int )( ( now - glfw->cursorTime ) * 1000.0 / glfw->cursorBlinkRate );

      glfw->cursorTime += steps * glfw->cursorBlinkRate / 1000.0;
      if( ( steps & 1 ) != 0 )
         glfw->cursorVisible = !glfw->cursorVisible;
   }
   if( moved || oldVisible != glfw->cursorVisible )
      glfw->presentPending = 1;
}

static void gt_glfw_DrawCursor( GT_GLFW *glfw )
{
   int      y, height;
   int      color;
   uint8_t  attr;
   uint16_t character;
   uint32_t rgb, back;
   int      top, left, row, col;

   if( !glfw->cursorVisible || glfw->cursorStyle == SC_NONE )
      return;

   switch( glfw->cursorStyle )
   {
      case SC_NORMAL:
         height = 2;
         y = GT_GLFW_CELL_HEIGHT - 3;
         break;
      case SC_INSERT:
         height = ( GT_GLFW_CELL_HEIGHT - 2 ) >> 1;
         y = GT_GLFW_CELL_HEIGHT - height - 1;
         break;
      case SC_SPECIAL1:
         height = GT_GLFW_CELL_HEIGHT - 2;
         y = 1;
         break;
      case SC_SPECIAL2:
         height = ( GT_GLFW_CELL_HEIGHT - 2 ) >> 1;
         y = 1;
         break;
      default: return;
   }

   if( !GTSELF_GETSCRCHAR( glfw->gt, glfw->cursorRow, glfw->cursorCol, &color, &attr, &character ) )
      return;

   UNUSED( attr );
   UNUSED( character );
   gtCellColors( glfw->gt, glfw->colors, glfw->cursorRow, glfw->cursorCol, color, &rgb, &back );
   top = glfw->cursorRow * GT_GLFW_CELL_HEIGHT + y;
   left = glfw->cursorCol * GT_GLFW_CELL_WIDTH;

   for( row = top; row < top + height; ++row )
      for( col = left; col < left + GT_GLFW_CELL_WIDTH; ++col )
      {
         uint8_t *pixel = glfw->frame + ( ( size_t )row * glfw->canvasWidth + col ) * 4;

         pixel[0] = ( uint8_t )( rgb >> 16 );
         pixel[1] = ( uint8_t )( rgb >> 8 );
         pixel[2] = ( uint8_t )rgb;
         pixel[3] = 255;
      }
}

static void gt_glfw_DrawSelection( GT_GLFW *glfw )
{
   int anchorRow = glfw->selectionAnchor / glfw->cols;
   int anchorCol = glfw->selectionAnchor % glfw->cols;
   int endRow = glfw->selectionEnd / glfw->cols;
   int endCol = glfw->selectionEnd % glfw->cols;
   int left = MIN( anchorCol, endCol ) * GT_GLFW_CELL_WIDTH;
   int top = MIN( anchorRow, endRow ) * GT_GLFW_CELL_HEIGHT;
   int right = ( MAX( anchorCol, endCol ) + 1 ) * GT_GLFW_CELL_WIDTH;
   int bottom = ( MAX( anchorRow, endRow ) + 1 ) * GT_GLFW_CELL_HEIGHT;
   int row, col;

   for( row = top; row < bottom; ++row )
      for( col = left; col < right; ++col )
      {
         uint8_t *pixel = glfw->frame + ( ( size_t )row * glfw->canvasWidth + col ) * 4;

         pixel[0] = ( uint8_t )( ( 64 * 112 + pixel[0] * 143 + 127 ) / 255 );
         pixel[1] = ( uint8_t )( ( 128 * 112 + pixel[1] * 143 + 127 ) / 255 );
         pixel[2] = ( uint8_t )( ( 255 * 112 + pixel[2] * 143 + 127 ) / 255 );
      }
}

static void gt_glfw_InvalidateCanvas( GT_GLFW *glfw )
{
   size_t pixelCount;
   size_t index;
   int    width, height;
   int    pass, passes;
   int    canvasWidth = glfw->canvasWidth;
   int    canvasHeight = glfw->canvasHeight;

   if( !glfw->window || !glfw->canvas || !glfw->frame || glfw->texture == 0 || GTSELF_DISPCOUNT( glfw->gt ) != 0 )
      return;

   glfwGetFramebufferSize( glfw->window, &glfw->framebufferWidth, &glfw->framebufferHeight );
   if( glfw->framebufferWidth <= 0 || glfw->framebufferHeight <= 0 )
      return;

   pixelCount = ( size_t )glfw->canvasWidth * glfw->canvasHeight;
   for( index = 0; index < pixelCount; ++index )
   {
      uint32_t color = glfw->canvas[index];
      uint8_t *pixel = glfw->frame + index * 4;

      pixel[0] = ( uint8_t )( color >> 16 );
      pixel[1] = ( uint8_t )( color >> 8 );
      pixel[2] = ( uint8_t )color;
      pixel[3] = 255;
   }
   if( glfw->selectionActive )
      gt_glfw_DrawSelection( glfw );
   else
      gt_glfw_DrawCursor( glfw );

   glfwMakeContextCurrent( glfw->window );
   glMatrixMode( GL_PROJECTION );
   glLoadIdentity();
   glMatrixMode( GL_MODELVIEW );
   glLoadIdentity();
   glDisable( GL_DEPTH_TEST );
   glDisable( GL_BLEND );
   glEnable( GL_TEXTURE_2D );
   glBindTexture( GL_TEXTURE_2D, glfw->texture );
   glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, canvasWidth, canvasHeight, GL_RGBA, GL_UNSIGNED_BYTE, glfw->frame );
   /* the grid is drawn 1:1 in the top left corner, the strip outside it is the margin */
   width = MIN( ( int )( glfw->canvasWidth * glfw->contentScaleX + 0.5f ), glfw->framebufferWidth );
   height = MIN( ( int )( glfw->canvasHeight * glfw->contentScaleY + 0.5f ), glfw->framebufferHeight );
   passes = IIF( glfw->presentBothBuffers, 2, 1 );
   glfw->presentBothBuffers = 0;
   for( pass = 0; pass < passes; ++pass )
   {
      glViewport( 0, 0, glfw->framebufferWidth, glfw->framebufferHeight );
      gt_glfw_FillEdges( glfw );
      glViewport( 0, glfw->framebufferHeight - height, width, height );
      glColor4ub( 255, 255, 255, 255 );
      glBegin( GL_QUADS );
      glTexCoord2f( 0.0f, 0.0f );
      glVertex2f( -1.0f, 1.0f );
      glTexCoord2f( 1.0f, 0.0f );
      glVertex2f( 1.0f, 1.0f );
      glTexCoord2f( 1.0f, 1.0f );
      glVertex2f( 1.0f, -1.0f );
      glTexCoord2f( 0.0f, 1.0f );
      glVertex2f( -1.0f, -1.0f );
      glEnd();
      glfwSwapBuffers( glfw->window );
   }
   glfw->canvasDirty = 0;
   glfw->presentPending = 0;
}

static void gt_glfw_Error( int code, const char *description )
{
   gt_glfw_errorCode = code;
   snprintf( gt_glfw_errorText, sizeof( gt_glfw_errorText ), "%s",
             IIF( description, description, "unknown GLFW error" ) );
}

static int gt_glfw_Start( void )
{
   if( gt_glfw_users == 0 )
   {
      const char *description = NULL;

      gt_glfw_errorCode = GLFW_NO_ERROR;
      gt_glfw_errorText[0] = '\0';
      glfwSetErrorCallback( gt_glfw_Error );

      if( !glfwInit() )
      {
         int code = glfwGetError( &description );

         if( gt_glfw_errorText[0] == '\0' && description )
            gt_glfw_Error( code, description );
         glfwSetErrorCallback( NULL );
         return 0;
      }
   }

   ++gt_glfw_users;

   return 1;
}

static void gt_glfw_Stop( void )
{
   if( gt_glfw_users > 0 && --gt_glfw_users == 0 )
   {
      glfwTerminate();
      glfwSetErrorCallback( NULL );
      gt_glfw_errorCode = GLFW_NO_ERROR;
      gt_glfw_errorText[0] = '\0';
   }
}

static void gt_glfw_InitFailed( GT_GLFW *glfw, const char *message )
{
   fprintf( stderr, "xDev: %s", message );
   if( gt_glfw_errorText[0] )
      fprintf( stderr, " (%d): %s", gt_glfw_errorCode, gt_glfw_errorText );
   fputc( '\n', stderr );

   if( glfw )
   {
      gt_glfw_DestroyCanvas( glfw );
      if( glfw->window )
         glfwDestroyWindow( glfw->window );
      xfree( glfw->title );
      xfree( glfw );
   }
   gt_glfw_Stop();
   quitRaise();
}

static void gt_glfw_Redraw( GT_BASE *gt, int row, int col, int size )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   if( !glfw || row < 0 || row >= glfw->rows )
      return;

   while( size-- > 0 && col < glfw->cols )
   {
      int      color;
      uint8_t  attr;
      uint16_t character;
      uint32_t fore, back;
      int      top = row * GT_GLFW_CELL_HEIGHT;
      int      left = col * GT_GLFW_CELL_WIDTH;
      const GT_GLYPH *picture;

      if( col >= 0 && GTSELF_GETSCRCHAR( gt, row, col, &color, &attr, &character ) )
      {
         UNUSED( attr );
         gtCellColors( glfw->gt, glfw->colors, row, col, color, &fore, &back );
         gt_glfw_FillLogical( glfw, left, top, left + GT_GLFW_CELL_WIDTH - 1, top + GT_GLFW_CELL_HEIGHT - 1, back );
         picture = gtGlyphFind( character );
         if( picture )
            gt_glfw_DrawPicture( glfw, picture, top, left, fore, back );
         else if( character != ' ' && character != 0x00A0 )
            gt_glfw_DrawGlyph( glfw, character, top, left, fore );
      }
      ++col;
   }

   glfw->canvasDirty = 1;
   glfw->presentPending = 1;
}

static void gt_glfw_Refresh( GT_BASE *gt )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   if( !glfw )
      return;

   gt_glfw_PumpEvents();
   gt_glfw_super.Refresh( gt );
   glfw->resizePending = 0;
   gt_glfw_UpdateCursor( glfw, 0 );
   if( glfw->presentPending )
      gt_glfw_InvalidateCanvas( glfw );
}

static int gt_glfw_ReadKey( GT_BASE *gt, int mask )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   UNUSED( mask );
   gt_glfw_PumpEvents();
   if( glfw->resizePending )
   {
      gt_glfw_super.Refresh( gt );
      glfw->resizePending = 0;
   }
   gt_glfw_UpdateCursor( glfw, 1 );
   if( glfw->presentPending )
      gt_glfw_InvalidateCanvas( glfw );

   if( glfw->keyOut != glfw->keyIn )
   {
      int key = glfw->keyQueue[glfw->keyOut];

      glfw->keyOut = ( glfw->keyOut + 1 ) % GT_GLFW_KEY_QUEUE_SIZE;
      return key;
   }

   return 0;
}

static int gt_glfw_mouse_IsPresent( GT_BASE *gt )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   return glfw->mouseOn;
}

static void gt_glfw_mouse_GetPos( GT_BASE *gt, int *row, int *col )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   *row = glfw->mouseRow;
   *col = glfw->mouseCol;
}

static void gt_glfw_CanvasToWindow( GT_GLFW *glfw, double x, double y, double *windowX, double *windowY )
{
   *windowX = x * glfw->contentScaleX;
   *windowY = y * glfw->contentScaleY;
   if( glfw->framebufferWidth > 0 )
      *windowX = *windowX * glfw->windowWidth / glfw->framebufferWidth;
   if( glfw->framebufferHeight > 0 )
      *windowY = *windowY * glfw->windowHeight / glfw->framebufferHeight;
}

static void gt_glfw_mouse_SetPos( GT_BASE *gt, int row, int col )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );
   double  x, y;

   row = MIN( MAX( row, 0 ), glfw->rows - 1 );
   col = MIN( MAX( col, 0 ), glfw->cols - 1 );
   gt_glfw_SetMousePos( glfw, row, col );
   glfw->mouseX = col * GT_GLFW_CELL_WIDTH + GT_GLFW_CELL_WIDTH / 2;
   glfw->mouseY = row * GT_GLFW_CELL_HEIGHT + GT_GLFW_CELL_HEIGHT / 2;
   gt_glfw_CanvasToWindow( glfw, glfw->mouseX + 0.5, glfw->mouseY + 0.5, &x, &y );
   glfwSetCursorPos( glfw->window, x, y );
}

static void gt_glfw_mouse_SetCursor( GT_BASE *gt, int visible )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   if( glfw->window )
      glfwSetInputMode( glfw->window, GLFW_CURSOR, IIF( visible, GLFW_CURSOR_NORMAL, GLFW_CURSOR_HIDDEN ) );
}

static int gt_glfw_mouse_ButtonState( GT_BASE *gt, int button )
{
   GT_GLFW      *glfw = GT_GLFW_GET( gt );
   unsigned int mask = gt_glfw_MouseButtonMask( button );

   return glfw->mouseOn && ( glfw->mouseButtons & mask ) != 0;
}

static int gt_glfw_mouse_CountButton( GT_BASE *gt )
{
   UNUSED( gt );

   return 3;
}

static int gt_glfw_InfoPairInput( GT_INFO *info, int *first, int *second )
{
   int64_t firstValue, secondValue;
   ITEM   *firstItem = info->newValue;
   ITEM   *secondItem = info->newValue2;

   if( firstItem && IS_ARRAY( firstItem ) && ArrayLen( firstItem ) == 2 )
   {
      secondItem = ArrayGetItemPtr( firstItem, 2 );
      firstItem = ArrayGetItemPtr( firstItem, 1 );
   }
   if( !gtInfoInteger( firstItem, INT_MIN, INT_MAX, &firstValue ) )
      return 0;

   if( !gtInfoInteger( secondItem, INT_MIN, INT_MAX, &secondValue ) )
      return 0;

   *first = ( int )firstValue;
   *second = ( int )secondValue;

   return 1;
}

static int gt_glfw_SetScreenSize( GT_GLFW *glfw, int width, int height )
{
   int rows, cols;

   if( width <= 0 || height <= 0 )
      return 0;

   cols = MAX( width / GT_GLFW_CELL_WIDTH, GT_MIN_COLS );
   rows = MAX( height / GT_GLFW_CELL_HEIGHT, GT_MIN_ROWS );
   if( cols > GT_MAX_COLS || rows > GT_MAX_ROWS )
      return 0;

   return gt_glfw_SetWindowSize( glfw, rows, cols, 1, 1 );
}

static int gt_glfw_KbdShifts( GT_GLFW *glfw )
{
   int shifts = 0;
   int leftShift = glfwGetKey( glfw->window, GLFW_KEY_LEFT_SHIFT ) == GLFW_PRESS;
   int rightShift = glfwGetKey( glfw->window, GLFW_KEY_RIGHT_SHIFT ) == GLFW_PRESS;
   int leftCtrl = glfwGetKey( glfw->window, GLFW_KEY_LEFT_CONTROL ) == GLFW_PRESS;
   int rightCtrl = glfwGetKey( glfw->window, GLFW_KEY_RIGHT_CONTROL ) == GLFW_PRESS;
   int leftAlt = glfwGetKey( glfw->window, GLFW_KEY_LEFT_ALT ) == GLFW_PRESS;
   int rightAlt = glfwGetKey( glfw->window, GLFW_KEY_RIGHT_ALT ) == GLFW_PRESS;
   int leftSuper = glfwGetKey( glfw->window, GLFW_KEY_LEFT_SUPER ) == GLFW_PRESS;
   int rightSuper = glfwGetKey( glfw->window, GLFW_KEY_RIGHT_SUPER ) == GLFW_PRESS;

   if( leftShift || rightShift )
      shifts |= GT_KBD_SHIFT;
   if( leftCtrl || rightCtrl )
      shifts |= GT_KBD_CTRL;
   if( leftAlt || rightAlt )
      shifts |= GT_KBD_ALT;
   if( leftShift )
      shifts |= GT_KBD_LSHIFT;
   if( rightShift )
      shifts |= GT_KBD_RSHIFT;
   if( leftCtrl )
      shifts |= GT_KBD_LCTRL;
   if( rightCtrl )
      shifts |= GT_KBD_RCTRL;
   if( leftAlt )
      shifts |= GT_KBD_LALT;
   if( rightAlt )
      shifts |= GT_KBD_RALT;
   if( leftSuper )
      shifts |= GT_KBD_LWIN;
   if( rightSuper )
      shifts |= GT_KBD_RWIN;
   if( ( glfw->keyMods & GLFW_MOD_NUM_LOCK ) != 0 )
      shifts |= GT_KBD_NUMLOCK;
   if( ( glfw->keyMods & GLFW_MOD_CAPS_LOCK ) != 0 )
      shifts |= GT_KBD_CAPSLOCK;

   return shifts;
}

static ITEM *gt_glfw_RendererName( ITEM *result, GT_GLFW *glfw )
{
   GLFWwindow    *previous = glfwGetCurrentContext();
   const GLubyte *renderer;
   const GLubyte *version;
   const char    *rendererText = "unknown renderer";
   const char    *versionText = "unknown version";
   char           value[1024];

   if( previous != glfw->window )
      glfwMakeContextCurrent( glfw->window );
   renderer = glGetString( GL_RENDERER );
   version = glGetString( GL_VERSION );
   if( renderer )
      rendererText = ( const char * )renderer;
   if( version )
      versionText = ( const char * )version;
   snprintf( value, sizeof( value ), "GLFW/OpenGL %s %s", rendererText, versionText );
   if( previous != glfw->window )
      glfwMakeContextCurrent( previous );

   return ItemPutC( result, value );
}

static ITEM *gt_glfw_WindowHandle( ITEM *result, GT_GLFW *glfw )
{
#if OS_WINDOWS
   return ItemPutPtr( result, glfwGetWin32Window( glfw->window ) );
#elif OS_LINUX
#if GLFW_VERSION_MAJOR > 3 || ( GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4 )
   if( glfwGetPlatform() == GLFW_PLATFORM_X11 )
      return ItemPutNInt( result, ( int64_t )glfwGetX11Window( glfw->window ) );
#else
   UNUSED( glfw );
#endif
   return ItemPutPtr( result, NULL );
#else
   UNUSED( glfw );

   return ItemPutPtr( result, NULL );
#endif
}

/* ---------------------------------------------------------------------------------------------
   Images shared by ICONFILE and DISPIMAGE
   --------------------------------------------------------------------------------------------- */

static uint16_t gt_glfw_ImageU16( const unsigned char *data )
{
   return ( uint16_t )( data[0] | ( ( uint16_t )data[1] << 8 ) );
}

static uint32_t gt_glfw_ImageU32( const unsigned char *data )
{
   return ( uint32_t )gt_glfw_ImageU16( data ) | ( ( uint32_t )gt_glfw_ImageU16( data + 2 ) << 16 );
}

static void gt_glfw_ImageFree( GTGLFW_IMAGE *image )
{
   xfree( image->pixels );
   image->pixels = NULL;
   image->width = image->height = 0;
}

/* Portable Linux BMP reader. It accepts the common uncompressed 24 and 32 bit variants;
   raw images cover the remaining terminal formats. Windows uses WIC below. */
#if !OS_WINDOWS
static int gt_glfw_ImageLoadBMP( const char *filename, GTGLFW_IMAGE *image )
{
   unsigned char  header[54];
   unsigned char *row = NULL;
   FILE          *file = NULL;
   uint32_t       offset, dibSize, compression;
   int32_t        width, signedHeight;
   int            height, sourceY, y, x;
   unsigned int   depth;
   size_t         stride, count;
   int            result = 0;

   memset( image, 0, sizeof( *image ) );
   file = fopen( filename, "rb" );
   if( !file || fread( header, 1, sizeof( header ), file ) != sizeof( header ) || header[0] != 'B' || header[1] != 'M' )
      goto done;
   offset = gt_glfw_ImageU32( header + 10 );
   dibSize = gt_glfw_ImageU32( header + 14 );
   width = ( int32_t )gt_glfw_ImageU32( header + 18 );
   signedHeight = ( int32_t )gt_glfw_ImageU32( header + 22 );
   depth = gt_glfw_ImageU16( header + 28 );
   compression = gt_glfw_ImageU32( header + 30 );
   if( dibSize < 40 || width <= 0 || signedHeight == 0 || signedHeight == INT_MIN )
      goto done;
   if( ( depth != 24 && depth != 32 ) || compression != 0 )
      goto done;
   height = IIF( signedHeight < 0, -signedHeight, signedHeight );
   if( width > 16384 || height > 16384 || ( size_t )width > 16777216U / ( size_t )height )
      goto done;
   stride = ( ( ( size_t )width * depth + 31 ) / 32 ) * 4;
   count = ( size_t )width * height;
#if LONG_MAX < UINT32_MAX
   /* fseek() takes a long; with a 64-bit long every offset fits */
   if( offset > LONG_MAX )
      goto done;
#endif
   if( stride > SIZE_MAX / ( size_t )height || fseek( file, ( long )offset, SEEK_SET ) != 0 )
      goto done;
   row = ( unsigned char * )xgrab( stride );
   image->pixels = ( uint32_t * )xgrabArray( count, sizeof( uint32_t ) );
   image->width = width;
   image->height = height;
   for( sourceY = 0; sourceY < height; ++sourceY )
   {
      if( fread( row, 1, stride, file ) != stride )
         goto done;
      y = IIF( signedHeight < 0, sourceY, height - sourceY - 1 );
      for( x = 0; x < width; ++x )
      {
         const unsigned char *pixel = row + ( size_t )x * ( depth / 8 );
         uint32_t             color = ( ( uint32_t )pixel[2] << 16 ) | ( ( uint32_t )pixel[1] << 8 ) | pixel[0];

         image->pixels[( size_t )y * width + x] = 0xFF000000u | color;
      }
   }
   result = 1;

done:
   if( file )
      fclose( file );
   xfree( row );
   if( !result )
      gt_glfw_ImageFree( image );

   return result;
}
#endif

static int gt_glfw_ImageLoadFile( const char *filename, GTGLFW_IMAGE *image )
{
#if OS_WINDOWS
   HRESULT                init = CoInitializeEx( NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );
   IWICImagingFactory    *factory = NULL;
   IWICBitmapDecoder     *decoder = NULL;
   IWICBitmapFrameDecode *frame = NULL;
   IWICFormatConverter   *converter = NULL;
   IWICBitmapSource      *source = NULL;
   const GUID            *format = &GUID_WICPixelFormat32bppBGRA;
   WICDecodeOptions       options = WICDecodeMetadataCacheOnDemand;
   WICBitmapPaletteType   palette = WICBitmapPaletteTypeCustom;
   void                  *object = NULL;
   wchar_t               *wide;
   size_t                 wideLength;
   GUID                   container;
   UINT                   width = 0, height = 0;
   int                    supported = 0;
   HRESULT                hr;
   int                    result = 0;

   memset( image, 0, sizeof( *image ) );
   wide = ( wchar_t * )utf8ToUtf16Alloc( filename, strlen( filename ), &wideLength );
   hr = CoCreateInstance( &CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, &object );
   factory = ( IWICImagingFactory * )object;
   if( SUCCEEDED( hr ) )
      hr = factory->lpVtbl->CreateDecoderFromFilename( factory, wide, NULL, GENERIC_READ, options, &decoder );
   if( SUCCEEDED( hr ) )
      hr = decoder->lpVtbl->GetContainerFormat( decoder, &container );
   if( SUCCEEDED( hr ) )
   {
      if( IsEqualGUID( &container, &GUID_ContainerFormatBmp ) )
         supported = 1;
      if( IsEqualGUID( &container, &GUID_ContainerFormatPng ) )
         supported = 1;
      if( !supported )
         hr = E_FAIL;
   }
   if( SUCCEEDED( hr ) )
      hr = decoder->lpVtbl->GetFrame( decoder, 0, &frame );
   if( SUCCEEDED( hr ) )
      hr = factory->lpVtbl->CreateFormatConverter( factory, &converter );
   if( SUCCEEDED( hr ) )
   {
      source = ( IWICBitmapSource * )frame;
      hr = converter->lpVtbl->Initialize( converter, source, format, WICBitmapDitherTypeNone, NULL, 0.0, palette );
   }
   if( SUCCEEDED( hr ) )
      hr = converter->lpVtbl->GetSize( converter, &width, &height );
   if( SUCCEEDED( hr ) && ( width == 0 || height == 0 || width > 16384 || height > 16384 ) )
      hr = E_FAIL;
   if( SUCCEEDED( hr ) && ( uint64_t )width * height > 16777216U )
      hr = E_FAIL;
   if( SUCCEEDED( hr ) )
   {
      image->pixels = ( uint32_t * )xgrabArray( ( size_t )width * height, sizeof( uint32_t ) );
      hr = converter->lpVtbl->CopyPixels( converter, NULL, width * 4, width * height * 4, ( BYTE * )image->pixels );
   }
   if( SUCCEEDED( hr ) )
   {
      image->width = ( int )width;
      image->height = ( int )height;
      result = 1;
   }
   if( converter )
      converter->lpVtbl->Release( converter );
   if( frame )
      frame->lpVtbl->Release( frame );
   if( decoder )
      decoder->lpVtbl->Release( decoder );
   if( factory )
      factory->lpVtbl->Release( factory );
   if( SUCCEEDED( init ) )
      CoUninitialize();
   xfree( wide );
   if( !result )
      gt_glfw_ImageFree( image );
   return result;
#else
   return gt_glfw_ImageLoadBMP( filename, image );
#endif
}

static int gt_glfw_ImageLoadRaw( ITEM *value, GTGLFW_IMAGE *image )
{
   ITEM                *data;
   const unsigned char *source;
   size_t               length = 0, tight, pitch, required;
   int                  width, height, depth, x, y;

   memset( image, 0, sizeof( *image ) );
   if( !value || !IS_ARRAY( value ) || ( ArrayLen( value ) != 3 && ArrayLen( value ) != 4 ) )
      return 0;

   data = ArrayGetItemPtr( value, 1 );
   width = ArrayGetNI( value, 2 );
   height = ArrayGetNI( value, 3 );
   depth = IIF( ArrayLen( value ) == 4, ArrayGetNI( value, 4 ), 32 );
   if( depth == 0 )
      depth = 32;
   if( width <= 0 || height <= 0 || width > 16384 || height > 16384 )
      return 0;

   if( ( size_t )width > 16777216U / ( size_t )height )
      return 0;

   if( depth != 1 && depth != 16 && depth != 24 && depth != 32 )
      return 0;

   tight = ( ( size_t )width * depth + 7 ) / 8;
   pitch = ( tight + 3 ) & ~( size_t )3;
   if( IS_STRING( data ) )
   {
      source = ( const unsigned char * )ItemGetCPtr( data );
      length = ItemGetCLen( data );
      if( length == ( size_t )height * tight )
         pitch = tight;
      required = ( size_t )height * pitch;
      if( length < required )
         return 0;
   }
   else
      source = ( const unsigned char * )ItemGetPtr( data );
   if( !source )
      return 0;

   image->pixels = ( uint32_t * )xgrabArray( ( size_t )width * height, sizeof( uint32_t ) );
   image->width = width;
   image->height = height;
   for( y = 0; y < height; ++y )
   {
      const unsigned char *line = source + ( size_t )y * pitch;

      for( x = 0; x < width; ++x )
      {
         uint32_t color;

         if( depth == 1 )
            color = IIF( line[x >> 3] & ( 0x80U >> ( x & 7 ) ), 0xFF000000u, 0xFFFFFFFFu );
         else if( depth == 16 )
         {
            uint16_t pixel = gt_glfw_ImageU16( line + ( size_t )x * 2 );
            uint32_t red = ( pixel >> 11 ) & 31;
            uint32_t green = ( pixel >> 5 ) & 63;
            uint32_t blue = pixel & 31;

            /* Replicate the high bits of RGB565. */
            red = ( red << 3 ) | ( red >> 2 );
            green = ( green << 2 ) | ( green >> 4 );
            blue = ( blue << 3 ) | ( blue >> 2 );
            color = 0xFF000000u | ( red << 16 ) | ( green << 8 ) | blue;
         }
         else if( depth == 24 )
         {
            const unsigned char *pixel = line + ( size_t )x * 3;

            color = 0xFF000000u | ( ( uint32_t )pixel[0] << 16 ) | ( ( uint32_t )pixel[1] << 8 ) | pixel[2];
         }
         else
            color = 0xFF000000u | ( gt_glfw_ImageU32( line + ( size_t )x * 4 ) & 0xFFFFFFu );
         image->pixels[( size_t )y * width + x] = color;
      }
   }

   return 1;
}

static int gt_glfw_ImageDestination( GT_GLFW *glfw, const GTGLFW_IMAGE *image, ITEM *area, GTGLFW_RECT *destination )
{
   destination->left = destination->top = 0;
   destination->right = glfw->canvasWidth - 1;
   destination->bottom = glfw->canvasHeight - 1;
   if( area && IS_ARRAY( area ) )
   {
      size_t  length = ArrayLen( area );
      int64_t width, height, right, bottom;

      if( length != 2 && length != 4 )
         return 0;

      destination->left = ArrayGetNI( area, 1 );
      destination->top = ArrayGetNI( area, 2 );
      if( length == 2 )
      {
         width = IIF( image, ( int64_t )image->width, ( int64_t )glfw->canvasWidth - destination->left );
         height = IIF( image, ( int64_t )image->height, ( int64_t )glfw->canvasHeight - destination->top );
      }
      else
      {
         width = ( int64_t )ArrayGetNI( area, 3 ) - destination->left + 1;
         height = ( int64_t )ArrayGetNI( area, 4 ) - destination->top + 1;
      }
      right = destination->left + width - 1;
      bottom = destination->top + height - 1;
      if( width <= 0 || height <= 0 || width > INT_MAX || height > INT_MAX || right > INT_MAX || bottom > INT_MAX )
         return 0;

      destination->right = ( int )right;
      destination->bottom = ( int )bottom;
   }
   else if( image && area && IS_LOGICAL( area ) && ItemGetL( area ) )
   {
      double scaleX = ( double )glfw->canvasWidth / image->width;
      double scaleY = ( double )glfw->canvasHeight / image->height;
      double scale = MIN( scaleX, scaleY );
      int    width = MAX( ( int )floor( image->width * scale + 0.5 ), 1 );
      int    height = MAX( ( int )floor( image->height * scale + 0.5 ), 1 );

      destination->left = ( glfw->canvasWidth - width ) / 2;
      destination->top = ( glfw->canvasHeight - height ) / 2;
      destination->right = destination->left + width - 1;
      destination->bottom = destination->top + height - 1;
   }

   if( destination->right < destination->left || destination->bottom < destination->top )
      return 0;

   if( destination->left >= glfw->canvasWidth || destination->top >= glfw->canvasHeight )
      return 0;

   return destination->right >= 0 && destination->bottom >= 0;
}

static int gt_glfw_DispImage( GT_BASE *gt, GT_GLFW *glfw, ITEM *value, ITEM *area )
{
   GTGLFW_IMAGE image;
   GTGLFW_RECT  destination;
   int          loaded = 0;
   int          left, top, right, bottom, x, y;
   int          width, height;

   if( value && IS_STRING( value ) && ItemGetCLen( value ) == 0 )
   {
      if( !gt_glfw_ImageDestination( glfw, NULL, area, &destination ) )
         return 0;

      top = MAX( destination.top, 0 ) / GT_GLFW_CELL_HEIGHT;
      left = MAX( destination.left, 0 ) / GT_GLFW_CELL_WIDTH;
      bottom = MIN( destination.bottom, glfw->canvasHeight - 1 ) / GT_GLFW_CELL_HEIGHT;
      right = MIN( destination.right, glfw->canvasWidth - 1 ) / GT_GLFW_CELL_WIDTH;
      GTSELF_EXPOSEAREA( gt, top, left, bottom, right );
      gt_glfw_super.Refresh( gt );
      glfw->canvasDirty = glfw->presentPending = 1;
      gt_glfw_InvalidateCanvas( glfw );
      return 1;
   }
   memset( &image, 0, sizeof( image ) );
   if( value && IS_STRING( value ) && ItemGetCLen( value ) == strlen( ItemGetCPtr( value ) ) )
      loaded = gt_glfw_ImageLoadFile( ItemGetCPtr( value ), &image );
   else
      loaded = gt_glfw_ImageLoadRaw( value, &image );
   if( !loaded || !gt_glfw_ImageDestination( glfw, &image, area, &destination ) )
   {
      gt_glfw_ImageFree( &image );
      return 0;
   }

   gt_glfw_super.Refresh( gt );
   left = MAX( destination.left, 0 );
   top = MAX( destination.top, 0 );
   right = MIN( destination.right, glfw->canvasWidth - 1 );
   bottom = MIN( destination.bottom, glfw->canvasHeight - 1 );
   width = destination.right - destination.left + 1;
   height = destination.bottom - destination.top + 1;
   for( y = top; y <= bottom; ++y )
      for( x = left; x <= right; ++x )
      {
         int          sourceX = ( int )( ( int64_t )( x - destination.left ) * image.width / width );
         int          sourceY = ( int )( ( int64_t )( y - destination.top ) * image.height / height );
         uint32_t     source = image.pixels[( size_t )sourceY * image.width + sourceX];
         unsigned int alpha = source >> 24;

         if( alpha == 255 )
            glfw->canvas[( size_t )y * glfw->canvasWidth + x] = source & 0xFFFFFFu;
         else if( alpha != 0 )
         {
            uint32_t     target = glfw->canvas[( size_t )y * glfw->canvasWidth + x];
            unsigned int inverse = 255 - alpha;
            unsigned int red = ( ( source >> 16 ) & 255 ) * alpha + ( ( target >> 16 ) & 255 ) * inverse;
            unsigned int green = ( ( source >> 8 ) & 255 ) * alpha + ( ( target >> 8 ) & 255 ) * inverse;
            unsigned int blue = ( source & 255 ) * alpha + ( target & 255 ) * inverse;

            red = ( red + 127 ) / 255;
            green = ( green + 127 ) / 255;
            blue = ( blue + 127 ) / 255;
            glfw->canvas[( size_t )y * glfw->canvasWidth + x] = ( red << 16 ) | ( green << 8 ) | blue;
         }
      }
   gt_glfw_ImageFree( &image );
   glfw->canvasDirty = glfw->presentPending = 1;
   if( GTSELF_DISPCOUNT( gt ) == 0 )
      gt_glfw_InvalidateCanvas( glfw );

   return 1;
}

static int gt_glfw_SetIconFile( GT_GLFW *glfw, ITEM *value )
{
   if( !value || !IS_STRING( value ) || ItemGetCLen( value ) != strlen( ItemGetCPtr( value ) ) )
      return 0;
#if OS_WINDOWS
   {
      size_t   count;
      wchar_t *filename = ( wchar_t * )utf8ToUtf16Alloc( ItemGetCPtr( value ), ItemGetCLen( value ), &count );
      HICON    icon = NULL;
      HWND     window = glfwGetWin32Window( glfw->window );

      if( *filename )
         icon = ( HICON )LoadImageW( NULL, filename, IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE );
      xfree( filename );
      if( *ItemGetCPtr( value ) && !icon )
         return 0;

      SendMessageW( window, WM_SETICON, ICON_SMALL, ( LPARAM )icon );
      SendMessageW( window, WM_SETICON, ICON_BIG, ( LPARAM )icon );
      if( glfw->iconOwned && glfw->iconHandle )
         DestroyIcon( ( HICON )glfw->iconHandle );
      glfw->iconHandle = icon;
      glfw->iconOwned = icon != NULL;
      return 1;
   }
#elif OS_MACOS
   /* A window of macOS has no icon, GLFW sets none */
   UNUSED( glfw );

   return 0;
#else
   {
      GTGLFW_IMAGE   image;
      GLFWimage      icon;
      unsigned char *rgba;
      size_t         index, count;

      if( ItemGetCLen( value ) == 0 )
      {
         glfwSetWindowIcon( glfw->window, 0, NULL );
         return 1;
      }
      if( !gt_glfw_ImageLoadFile( ItemGetCPtr( value ), &image ) )
         return 0;

      count = ( size_t )image.width * image.height;
      rgba = ( unsigned char * )xgrabArray( count, 4 );
      for( index = 0; index < count; ++index )
      {
         rgba[index * 4] = ( unsigned char )( image.pixels[index] >> 16 );
         rgba[index * 4 + 1] = ( unsigned char )( image.pixels[index] >> 8 );
         rgba[index * 4 + 2] = ( unsigned char )image.pixels[index];
         rgba[index * 4 + 3] = ( unsigned char )( image.pixels[index] >> 24 );
      }
      icon.width = image.width;
      icon.height = image.height;
      icon.pixels = rgba;
      glfwSetWindowIcon( glfw->window, 1, &icon );
      xfree( rgba );
      gt_glfw_ImageFree( &image );
      return 1;
   }
#endif
}

/* ---------------------------------------------------------------------------------------------
   Native services used by the second gtInfo() group
   --------------------------------------------------------------------------------------------- */

static ITEM *gt_glfw_FileDialogResult( ITEM *result, int accepted, ITEM *files, int filter, const char *error )
{
   ITEM value = ITEM_NIL_INIT;

   if( result )
      ArrayNew( result, 4 );
   else
      result = ItemArrayNew( 4 );
   ItemPutL( &value, accepted );
   ArraySet( result, 1, &value );
   ArraySet( result, 2, files );
   ItemPutNI( &value, filter );
   ArraySet( result, 3, &value );
   ItemPutC( &value, IIF( error, error, "" ) );
   ArraySet( result, 4, &value );
   ItemClear( &value );

   return result;
}

#if OS_WINDOWS

static wchar_t *gt_glfw_ItemToWide( ITEM *item )
{
   size_t count;

   return ( wchar_t * )utf8ToUtf16Alloc( ItemGetCPtr( item ), ItemGetCLen( item ), &count );
}

static ITEM *gt_glfw_PutWide( ITEM *item, const wchar_t *text, size_t length )
{
   size_t count;
   char  *utf8 = utf16ToUtf8Alloc( ( const uint16_t * )text, length, &count );

   return ItemPutCLPtr( item, utf8, count );
}

static const char *gt_glfw_SystemTheme( void )
{
   const wchar_t *key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
   DWORD          value, size = sizeof( value );
   LONG           status;

   status = RegGetValueW( HKEY_CURRENT_USER, key, L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &value, &size );
   if( status != ERROR_SUCCESS )
      return "UNKNOWN";

   return IIF( value, "LIGHT", "DARK" );
}

static int gt_glfw_OpenUrl( ITEM *item )
{
   wchar_t *url;
   int      opened;

   if( !item || !IS_STRING( item ) || ItemGetCLen( item ) != strlen( ItemGetCPtr( item ) ) )
      return 0;

   url = gt_glfw_ItemToWide( item );
   opened = ( INT_PTR )ShellExecuteW( NULL, L"open", url, NULL, NULL, SW_SHOWNORMAL ) > 32;
   xfree( url );

   return opened;
}

static int gt_glfw_Sound( ITEM *item )
{
   wchar_t *filename;
   int      played;

   if( !item || !IS_STRING( item ) || ItemGetCLen( item ) != strlen( ItemGetCPtr( item ) ) )
      return 0;

   filename = gt_glfw_ItemToWide( item );
   played = PlaySoundW( filename, NULL, SND_ASYNC | SND_FILENAME | SND_NODEFAULT ) != FALSE;
   xfree( filename );

   return played;
}

static INT_PTR CALLBACK gt_glfw_MsgBoxProc( HWND dlg, UINT message, WPARAM wParam, LPARAM lParam )
{
   switch( message )
   {
      case WM_INITDIALOG:
      {
         GTGLFW_MSGBOX *box = ( GTGLFW_MSGBOX * )lParam;
         HWND           ownerWindow = GetWindow( dlg, GW_OWNER );
         HDC            hdc = GetDC( dlg );
         HGDIOBJ        oldFont = SelectObject( hdc, box->font );
         int            iconSize = GetSystemMetrics( SM_CXICON );
         int           *widths = ( int * )xgrabArray( ( size_t )box->count, sizeof( int ) );
         int            unit, gap, buttonH, buttonsW = 0, clientW, clientH, frameW, frameH, x, y, i;
         DWORD          style, exStyle;
         TEXTMETRICW    tm;
         RECT           text = { 0, 0, 0, 0 }, frame, owner;
         HWND           child;

         GetTextMetricsW( hdc, &tm );
         unit = tm.tmHeight;
         gap = unit / 2;
         buttonH = unit * 7 / 4;
         text.right = unit * 30;
         DrawTextW( hdc, box->text, -1, &text, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EXPANDTABS );
         for( i = 0; i < box->count; ++i )
         {
            SIZE size;

            GetTextExtentPoint32W( hdc, box->buttons[i], ( int )wcslen( box->buttons[i] ), &size );
            widths[i] = MAX( size.cx + unit * 2, unit * 5 );
            buttonsW += widths[i] + IIF( i > 0, gap, 0 );
         }
         SelectObject( hdc, oldFont );
         ReleaseDC( dlg, hdc );

         clientW = MAX( unit + iconSize + unit + text.right + unit, unit + buttonsW + unit );
         y = unit + MAX( iconSize, text.bottom ) + unit;
         clientH = y + buttonH + unit;

         SetWindowTextW( dlg, box->title );
         SendMessageW( dlg, WM_SETFONT, ( WPARAM )box->font, FALSE );

         style = WS_CHILD | WS_VISIBLE | SS_ICON;
         child = CreateWindowW( L"STATIC", NULL, style, unit, unit, iconSize, iconSize, dlg, NULL, NULL, NULL );
         SendMessageW( child, STM_SETICON, ( WPARAM )LoadIcon( NULL, IDI_INFORMATION ), 0 );

         style = WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX;
         x = unit + iconSize + unit;
         child = CreateWindowW( L"STATIC", box->text, style, x, unit, text.right, text.bottom, dlg, NULL, NULL, NULL );
         SendMessageW( child, WM_SETFONT, ( WPARAM )box->font, FALSE );

         x = clientW - unit - buttonsW;
         for( i = 0; i < box->count; ++i )
         {
            HMENU id = ( HMENU )( INT_PTR )( GT_GLFW_MSGBOX_FIRST_ID + i );

            style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | IIF( i == 0, BS_DEFPUSHBUTTON, BS_PUSHBUTTON );
            child = CreateWindowW( L"BUTTON", box->buttons[i], style, x, y, widths[i], buttonH, dlg, id, NULL, NULL );
            SendMessageW( child, WM_SETFONT, ( WPARAM )box->font, FALSE );
            if( i == 0 )
               SetFocus( child );
            x += widths[i] + gap;
         }
         xfree( widths );
         SendMessageW( dlg, DM_SETDEFID, GT_GLFW_MSGBOX_FIRST_ID, 0 );

         SetRect( &frame, 0, 0, clientW, clientH );
         style = ( DWORD )GetWindowLongW( dlg, GWL_STYLE );
         exStyle = ( DWORD )GetWindowLongW( dlg, GWL_EXSTYLE );
         AdjustWindowRectEx( &frame, style, FALSE, exStyle );
         if( !ownerWindow || IsIconic( ownerWindow ) || !GetWindowRect( ownerWindow, &owner ) )
            SystemParametersInfoW( SPI_GETWORKAREA, 0, &owner, 0 );
         frameW = frame.right - frame.left;
         frameH = frame.bottom - frame.top;
         x = owner.left + ( owner.right - owner.left - frameW ) / 2;
         y = owner.top + ( owner.bottom - owner.top - frameH ) / 2;
         SetWindowPos( dlg, NULL, x, y, frameW, frameH, SWP_NOZORDER );
         return FALSE;
      }

      case WM_COMMAND:
         if( LOWORD( wParam ) == IDCANCEL )
            EndDialog( dlg, 0 );
         else if( LOWORD( wParam ) >= GT_GLFW_MSGBOX_FIRST_ID )
            EndDialog( dlg, LOWORD( wParam ) - GT_GLFW_MSGBOX_FIRST_ID + 1 );
         return TRUE;
   }

   return FALSE;
}

static int gt_glfw_MsgBoxDialog( HWND owner, const wchar_t *title, const wchar_t *text, wchar_t **buttons, int count )
{
   wchar_t          *defButton = L"OK";
   NONCLIENTMETRICSW ncm;
   GTGLFW_MSGBOX     box;
   INT_PTR           result;

   union
   {
      DLGTEMPLATE tpl;
      WORD        words[12];
   } dlg;

   box.title = title;
   box.text = text;
   box.buttons = IIF( count, buttons, &defButton );
   box.count = MAX( count, 1 );
   ncm.cbSize = sizeof( ncm );
   SystemParametersInfoW( SPI_GETNONCLIENTMETRICS, sizeof( ncm ), &ncm, 0 );
   box.font = CreateFontIndirectW( &ncm.lfMessageFont );

   memset( &dlg, 0, sizeof( dlg ) );
   dlg.tpl.style = DS_MODALFRAME | WS_POPUP | WS_CAPTION | WS_SYSMENU;
   result = DialogBoxIndirectParamW( GetModuleHandleW( NULL ), &dlg.tpl, owner, gt_glfw_MsgBoxProc, ( LPARAM )&box );
   DeleteObject( box.font );

   return ( int )MAX( result, 0 );
}

static int gt_glfw_MessageBox( GT_GLFW *glfw, ITEM *text, ITEM *buttons )
{
   typedef HRESULT( WINAPI * TASKDIALOGINDIRECT )( const TASKDIALOGCONFIG *, int *, int *, BOOL * );
   ITEM              *parts[3] = { text, NULL, NULL };
   ITEM              *titleItem = NULL;
   wchar_t           *wideParts[3] = { NULL, NULL, NULL };
   size_t             lengths[3] = { 0, 0, 0 }, total = 0;
   wchar_t           *message, *target, *title = NULL;
   TASKDIALOG_BUTTON *nativeButtons = NULL;
   wchar_t          **buttonText = NULL;
   TASKDIALOGCONFIG   config;
   HMODULE            commonControls;
   TASKDIALOGINDIRECT taskDialog = NULL;
   int                count = 0, selected = 0, index;
   HRESULT            result;

   if( text && IS_ARRAY( text ) )
   {
      titleItem = ArrayGetItemPtr( text, 1 );
      parts[0] = ArrayGetItemPtr( text, 2 );
      parts[1] = ArrayGetItemPtr( text, 3 );
      parts[2] = ArrayGetItemPtr( text, 4 );
      if( !buttons )
         buttons = ArrayGetItemPtr( text, 5 );
   }
   for( index = 0; index < 3; ++index )
   {
      wideParts[index] = gt_glfw_ItemToWide( parts[index] );
      lengths[index] = wcslen( wideParts[index] );
      total += lengths[index];
   }
   message = target = ( wchar_t * )xgrabArray( total + 5, sizeof( wchar_t ) );
   for( index = 0; index < 3; ++index )
   {
      if( lengths[index] )
      {
         if( target != message )
         {
            *target++ = L'\n';
            *target++ = L'\n';
         }
         memcpy( target, wideParts[index], lengths[index] * sizeof( wchar_t ) );
         target += lengths[index];
      }
      xfree( wideParts[index] );
   }
   *target = L'\0';
   title = IIF( titleItem, gt_glfw_ItemToWide( titleItem ), gt_glfw_ItemToWide( NULL ) );
   if( !*title )
   {
      xfree( title );
      title = ( wchar_t * )utf8ToUtf16Alloc( glfw->title, strlen( glfw->title ), &total );
   }
   count = IIF( buttons && IS_ARRAY( buttons ), ( int )ArrayLen( buttons ), 0 );
   if( count > 0 )
   {
      nativeButtons = ( TASKDIALOG_BUTTON * )xgrabArray( count, sizeof( TASKDIALOG_BUTTON ) );
      buttonText = ( wchar_t ** )xgrabArray( count, sizeof( wchar_t * ) );
      for( index = 0; index < count; ++index )
      {
         buttonText[index] = gt_glfw_ItemToWide( ArrayGetItemPtr( buttons, index + 1 ) );
         nativeButtons[index].nButtonID = GT_GLFW_MSGBOX_FIRST_ID + index;
         nativeButtons[index].pszButtonText = buttonText[index];
      }
   }
   memset( &config, 0, sizeof( config ) );
   config.cbSize = sizeof( config );
   config.hwndParent = glfwGetWin32Window( glfw->window );
   config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_SIZE_TO_CONTENT;
   config.pszWindowTitle = title;
   config.pszContent = message;
   config.pszMainIcon = TD_INFORMATION_ICON;
   if( count )
   {
      config.cButtons = ( UINT )count;
      config.pButtons = nativeButtons;
      config.nDefaultButton = GT_GLFW_MSGBOX_FIRST_ID;
   }
   else
      config.dwCommonButtons = TDCBF_OK_BUTTON;
   /* TaskDialogIndirect exists only in Common Controls 6. A direct import makes
      the whole program fail at startup when that assembly is not activated by
      its manifest, even when the application never opens a dialog. */
   commonControls = LoadLibraryW( L"comctl32.dll" );
   if( commonControls )
      taskDialog = ( TASKDIALOGINDIRECT )( void * )GetProcAddress( commonControls, "TaskDialogIndirect" );
   result = IIF( taskDialog, taskDialog( &config, &selected, NULL, NULL ), E_NOTIMPL );
   if( commonControls )
      FreeLibrary( commonControls );
   if( FAILED( result ) )
      selected = gt_glfw_MsgBoxDialog( config.hwndParent, title, message, buttonText, count );
   else if( count )
      selected = IIF( selected >= GT_GLFW_MSGBOX_FIRST_ID && selected < GT_GLFW_MSGBOX_FIRST_ID + count,
                      selected - GT_GLFW_MSGBOX_FIRST_ID + 1, 0 );
   else
      selected = IIF( selected == IDOK, 1, 0 );
   if( buttonText )
   {
      for( index = 0; index < count; ++index )
         xfree( buttonText[index] );
   }
   xfree( buttonText );
   xfree( nativeButtons );
   xfree( title );
   xfree( message );

   return selected;
}

static ITEM *gt_glfw_FileDialog( GT_GLFW *glfw, ITEM *options, ITEM *result )
{
   int                isArray = options && IS_ARRAY( options );
   ITEM              *typeItem = IIF( isArray, ArrayGetItemPtr( options, 1 ), NULL );
   ITEM              *titleItem = IIF( isArray, ArrayGetItemPtr( options, 2 ), NULL );
   ITEM              *locationItem = IIF( isArray, ArrayGetItemPtr( options, 3 ), NULL );
   ITEM              *filtersItem = IIF( isArray, ArrayGetItemPtr( options, 4 ), NULL );
   ITEM              *manyItem = IIF( isArray, ArrayGetItemPtr( options, 5 ), NULL );
   const char        *type = ItemGetCPtr( typeItem );
   int                save = _stricmp( type, "SAVE" ) == 0;
   int                folder = _stricmp( type, "FOLDER" ) == 0;
   const CLSID       *dialogClass = IIF( save, &CLSID_FileSaveDialog, &CLSID_FileOpenDialog );
   const IID         *dialogInterface = IIF( save, &IID_IFileSaveDialog, &IID_IFileOpenDialog );
   HRESULT            init = CoInitializeEx( NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE );
   IFileDialog       *dialog = NULL;
   COMDLG_FILTERSPEC *specs = NULL;
   ITEM              *files = ItemArrayNew( 0 );
   ITEM               value = ITEM_NIL_INIT;
   int                count = 0, filter = 0, index;
   HRESULT            hr;
   int                failed;
   int                invalid = 0;
   char               errorText[128] = "";

   if( options && !IS_NIL( options ) && !isArray )
      invalid = 1;
   if( isArray && ArrayLen( options ) > 5 )
      invalid = 1;
   if( *type && !save && !folder && _stricmp( type, "OPEN" ) != 0 )
      invalid = 1;
   if( invalid )
   {
      const char *usage = "File dialog options must be { OPEN|SAVE|FOLDER, title, location, filters, multiple }.";

      result = gt_glfw_FileDialogResult( result, 0, files, 0, usage );
      ItemRelease( files );
      if( SUCCEEDED( init ) )
         CoUninitialize();
      return result;
   }
   hr = CoCreateInstance( dialogClass, NULL, CLSCTX_INPROC_SERVER, dialogInterface, ( void ** )&dialog );
   if( SUCCEEDED( hr ) )
   {
      FILEOPENDIALOGOPTIONS flags;

      dialog->lpVtbl->GetOptions( dialog, &flags );
      flags |= FOS_FORCEFILESYSTEM;
      if( folder )
         flags |= FOS_PICKFOLDERS;
      else if( !save && ItemGetL( manyItem ) )
         flags |= FOS_ALLOWMULTISELECT;
      dialog->lpVtbl->SetOptions( dialog, flags );
      if( titleItem && IS_STRING( titleItem ) )
      {
         wchar_t *title = gt_glfw_ItemToWide( titleItem );

         dialog->lpVtbl->SetTitle( dialog, title );
         xfree( title );
      }
      if( locationItem && IS_STRING( locationItem ) )
      {
         wchar_t    *path = gt_glfw_ItemToWide( locationItem );
         DWORD       attributes = GetFileAttributesW( path );
         IShellItem *shellItem = NULL;

         if( attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY ) != 0 )
            SHCreateItemFromParsingName( path, NULL, &IID_IShellItem, ( void ** )&shellItem );
         if( shellItem )
         {
            dialog->lpVtbl->SetFolder( dialog, shellItem );
            shellItem->lpVtbl->Release( shellItem );
         }
         else if( *path )
            dialog->lpVtbl->SetFileName( dialog, path );
         xfree( path );
      }
      if( !folder && filtersItem && IS_ARRAY( filtersItem ) )
         count = ( int )ArrayLen( filtersItem );
      if( count > 0 )
      {
         specs = ( COMDLG_FILTERSPEC * )xgrabzArray( count, sizeof( COMDLG_FILTERSPEC ) );
         for( index = 0; index < count; ++index )
         {
            ITEM          *entry = ArrayGetItemPtr( filtersItem, index + 1 );
            wchar_t       *pattern = gt_glfw_ItemToWide( ArrayGetItemPtr( entry, 2 ) );
            wchar_t       *spec = ( wchar_t * )xgrabArray( wcslen( pattern ) * 3 + 4, sizeof( wchar_t ) );
            const wchar_t *part = pattern;
            size_t         length = 0;

            while( *part )
            {
               const wchar_t *end = wcschr( part, L';' );
               size_t         size = IIF( end, ( size_t )( end - part ), wcslen( part ) );

               if( length )
                  spec[length++] = L';';
               spec[length++] = L'*';
               spec[length++] = L'.';
               if( size == 1 && *part == L'*' )
                  spec[length++] = L'*';
               else
               {
                  memcpy( spec + length, part, size * sizeof( wchar_t ) );
                  length += size;
               }
               part += size + IIF( *( part + size ), 1, 0 );
            }
            spec[length] = L'\0';
            xfree( pattern );
            specs[index].pszName = gt_glfw_ItemToWide( ArrayGetItemPtr( entry, 1 ) );
            specs[index].pszSpec = spec;
         }
         dialog->lpVtbl->SetFileTypes( dialog, ( UINT )count, specs );
         dialog->lpVtbl->SetFileTypeIndex( dialog, 1 );
      }
      hr = dialog->lpVtbl->Show( dialog, glfwGetWin32Window( glfw->window ) );
      if( SUCCEEDED( hr ) )
      {
         IShellItemArray *items = NULL;
         IShellItem      *item = NULL;
         DWORD            total = 1, position;

         if( save )
            hr = dialog->lpVtbl->GetResult( dialog, &item );
         else
         {
            hr = ( ( IFileOpenDialog * )dialog )->lpVtbl->GetResults( ( IFileOpenDialog * )dialog, &items );
            if( SUCCEEDED( hr ) )
               items->lpVtbl->GetCount( items, &total );
         }
         for( position = 0; SUCCEEDED( hr ) && position < total; ++position )
         {
            wchar_t *path = NULL;

            if( items )
               hr = items->lpVtbl->GetItemAt( items, position, &item );
            if( SUCCEEDED( hr ) )
               hr = item->lpVtbl->GetDisplayName( item, SIGDN_FILESYSPATH, &path );
            if( SUCCEEDED( hr ) )
            {
               ArrayAdd( files, gt_glfw_PutWide( &value, path, wcslen( path ) ) );
               CoTaskMemFree( path );
            }
            if( item )
            {
               item->lpVtbl->Release( item );
               item = NULL;
            }
         }
         if( items )
            items->lpVtbl->Release( items );
      }
      if( count )
      {
         UINT selected = 1;

         dialog->lpVtbl->GetFileTypeIndex( dialog, &selected );
         filter = ( int )selected;
      }
      dialog->lpVtbl->Release( dialog );
   }
   for( index = 0; index < count; ++index )
   {
      xfree( ( void * )specs[index].pszName );
      xfree( ( void * )specs[index].pszSpec );
   }
   xfree( specs );
   if( SUCCEEDED( init ) )
      CoUninitialize();
   failed = FAILED( hr ) && hr != HRESULT_FROM_WIN32( ERROR_CANCELLED );
   if( failed )
      snprintf( errorText, sizeof( errorText ), "Windows file dialog failed (0x%08lX).", ( unsigned long )hr );
   result = gt_glfw_FileDialogResult( result, !failed && ArrayLen( files ) > 0, files, filter, errorText );
   ItemClear( &value );
   ItemRelease( files );

   return result;
}

static int gt_glfw_SetIconResource( GT_GLFW *glfw, ITEM *value )
{
   HINSTANCE instance = GetModuleHandleW( NULL );
   HICON     icon = NULL;

   if( value && IS_NUMERIC( value ) )
      icon = LoadIconW( instance, MAKEINTRESOURCEW( ItemGetNI( value ) ) );
   else if( value && IS_STRING( value ) )
   {
      wchar_t *name = gt_glfw_ItemToWide( value );

      icon = LoadIconW( instance, name );
      xfree( name );
   }
   if( !icon )
      return 0;

   SendMessageW( glfwGetWin32Window( glfw->window ), WM_SETICON, ICON_SMALL, ( LPARAM )icon );
   SendMessageW( glfwGetWin32Window( glfw->window ), WM_SETICON, ICON_BIG, ( LPARAM )icon );
   if( glfw->iconOwned && glfw->iconHandle )
      DestroyIcon( ( HICON )glfw->iconHandle );
   glfw->iconHandle = icon;
   glfw->iconOwned = 0;

   return 1;
}

#elif OS_LINUX

extern char **environ;

static char *gt_glfw_FindProgram( const char *name )
{
   const char *path = getenv( "PATH" );
   const char *position;

   if( strchr( name, '/' ) )
      return IIF( access( name, X_OK ) == 0, xstrdup( name ), NULL );

   if( !path )
      return NULL;

   position = path;
   while( *position )
   {
      const char *end = strchr( position, ':' );
      size_t      length = IIF( end, ( size_t )( end - position ), strlen( position ) );
      char       *candidate = ( char * )xgrab( length + strlen( name ) + 2 );

      memcpy( candidate, position, length );
      candidate[length] = '/';
      strcpy( candidate + length + 1, name );
      if( access( candidate, X_OK ) == 0 )
         return candidate;

      xfree( candidate );
      if( !end )
         break;
      position = end + 1;
   }

   return NULL;
}

static char *gt_glfw_Option( const char *name, const char *value )
{
   size_t first = strlen( name );
   size_t second = strlen( value );
   char  *result = ( char * )xgrab( first + second + 1 );

   memcpy( result, name, first );
   memcpy( result + first, value, second + 1 );

   return result;
}

static int gt_glfw_RunCapture( char *const arguments[], char **output )
{
   int    descriptors[2];
   pid_t  child;
   char  *buffer = NULL;
   size_t length = 0, capacity = 0;
   int    status = -1;

   *output = NULL;
   if( pipe( descriptors ) != 0 )
      return -1;

   child = fork();
   if( child == 0 )
   {
      int nullHandle = open( "/dev/null", O_RDWR );

      close( descriptors[0] );
      dup2( descriptors[1], STDOUT_FILENO );
      close( descriptors[1] );
      if( nullHandle >= 0 )
      {
         dup2( nullHandle, STDIN_FILENO );
         dup2( nullHandle, STDERR_FILENO );
         if( nullHandle > STDERR_FILENO )
            close( nullHandle );
      }
      execvp( arguments[0], arguments );
      _exit( 127 );
   }
   close( descriptors[1] );
   if( child < 0 )
   {
      close( descriptors[0] );
      return -1;
   }
   for( ;; )
   {
      ssize_t count;

      if( capacity - length < 1024 )
      {
         capacity = IIF( capacity, capacity * 2, 4096 );
         buffer = ( char * )xrealloc( buffer, capacity );
      }
      count = read( descriptors[0], buffer + length, capacity - length - 1 );
      if( count > 0 )
         length += ( size_t )count;
      else if( count == 0 )
         break;
      else if( errno != EINTR )
         break;
   }
   close( descriptors[0] );
   while( waitpid( child, &status, 0 ) < 0 && errno == EINTR )
      ;
   if( !buffer )
      buffer = ( char * )xgrab( 1 );
   buffer[length] = '\0';
   *output = buffer;

   return IIF( WIFEXITED( status ), WEXITSTATUS( status ), -1 );
}

static int gt_glfw_Launch( const char *program, const char *argument )
{
   pid_t child = fork();

   if( child < 0 )
      return 0;

   if( child == 0 )
   {
      pid_t grandchild = fork();

      if( grandchild == 0 )
      {
         int nullHandle = open( "/dev/null", O_RDWR );

         if( nullHandle >= 0 )
         {
            dup2( nullHandle, STDIN_FILENO );
            dup2( nullHandle, STDOUT_FILENO );
            dup2( nullHandle, STDERR_FILENO );
            if( nullHandle > STDERR_FILENO )
               close( nullHandle );
         }
         execlp( program, program, argument, ( char * )NULL );
         _exit( 127 );
      }
      _exit( IIF( grandchild < 0, 127, 0 ) );
   }
   while( waitpid( child, NULL, 0 ) < 0 && errno == EINTR )
      ;

   return 1;
}

static const char *gt_glfw_SystemTheme( void )
{
   const char *query = "gdbus call --session --dest org.freedesktop.portal.Desktop "
                       "--object-path /org/freedesktop/portal/desktop --method "
                       "org.freedesktop.portal.Settings.ReadOne --timeout 1 "
                       "org.freedesktop.appearance color-scheme 2>/dev/null";
   char        output[256];
   FILE       *command = popen( query, "r" );

   if( command )
   {
      size_t length = fread( output, 1, sizeof( output ) - 1, command );

      output[length] = '\0';
      pclose( command );
      if( strstr( output, "uint32 1" ) )
         return "DARK";

      if( strstr( output, "uint32 2" ) )
         return "LIGHT";
   }

   return "UNKNOWN";
}

static int gt_glfw_OpenUrl( ITEM *item )
{
   char *program;
   int   opened;

   if( !item || !IS_STRING( item ) || ItemGetCLen( item ) != strlen( ItemGetCPtr( item ) ) )
      return 0;

   program = gt_glfw_FindProgram( "xdg-open" );
   if( !program )
      return 0;

   opened = gt_glfw_Launch( program, ItemGetCPtr( item ) );
   xfree( program );

   return opened;
}

static int gt_glfw_Sound( ITEM *item )
{
   const char *configured = getenv( "XDEV_SOUND_PLAYER" );
   const char *players[] = { "paplay", "pw-play", "aplay" };
   char       *program = NULL;
   int         played;
   size_t      index;

   if( !item || !IS_STRING( item ) || ItemGetCLen( item ) != strlen( ItemGetCPtr( item ) ) )
      return 0;

   if( configured && *configured )
      program = gt_glfw_FindProgram( configured );
   for( index = 0; !program && index < sizeof( players ) / sizeof( players[0] ); ++index )
      program = gt_glfw_FindProgram( players[index] );
   if( !program )
      return 0;

   played = gt_glfw_Launch( program, ItemGetCPtr( item ) );
   xfree( program );

   return played;
}

static int gt_glfw_MessageBox( GT_GLFW *glfw, ITEM *text, ITEM *buttons )
{
   ITEM       *titleItem = NULL;
   ITEM       *parts[3] = { text, NULL, NULL };
   const char *title = glfw->title;
   char      **arguments;
   char      **allocated;
   char       *message, *target, *output = NULL;
   size_t      total = 1;
   int         buttonCount, argumentCount = 0, allocatedCount = 0, index, status, result = 0;

   if( text && IS_ARRAY( text ) )
   {
      titleItem = ArrayGetItemPtr( text, 1 );
      parts[0] = ArrayGetItemPtr( text, 2 );
      parts[1] = ArrayGetItemPtr( text, 3 );
      parts[2] = ArrayGetItemPtr( text, 4 );
      if( !buttons )
         buttons = ArrayGetItemPtr( text, 5 );
   }
   for( index = 0; index < 3; ++index )
      total += ItemGetCLen( parts[index] ) + 2;
   message = target = ( char * )xgrab( total );
   for( index = 0; index < 3; ++index )
   {
      size_t length = ItemGetCLen( parts[index] );

      if( length )
      {
         if( target != message )
         {
            *target++ = '\n';
            *target++ = '\n';
         }
         memcpy( target, ItemGetCPtr( parts[index] ), length );
         target += length;
      }
   }
   *target = '\0';
   buttonCount = IIF( buttons && IS_ARRAY( buttons ), ( int )ArrayLen( buttons ), 0 );
   arguments = ( char ** )xgrabzArray( ( size_t )buttonCount + 10, sizeof( char * ) );
   allocated = ( char ** )xgrabzArray( ( size_t )buttonCount + 4, sizeof( char * ) );
   arguments[argumentCount++] = ( char * )"zenity";
   arguments[argumentCount++] = ( char * )"--question";
   arguments[argumentCount++] = ( char * )"--modal";
   if( titleItem && IS_STRING( titleItem ) )
      title = ItemGetCPtr( titleItem );
   arguments[argumentCount++] = allocated[allocatedCount++] = gt_glfw_Option( "--title=", title );
   arguments[argumentCount++] = allocated[allocatedCount++] = gt_glfw_Option( "--text=", message );
   for( index = 0; index < buttonCount; ++index )
   {
      const char *label = ItemGetCPtr( ArrayGetItemPtr( buttons, index + 1 ) );
      const char *name = "--extra-button=";

      if( index == 0 )
         name = "--ok-label=";
      else if( index == 1 )
         name = "--cancel-label=";
      arguments[argumentCount++] = allocated[allocatedCount++] = gt_glfw_Option( name, label );
   }
   arguments[argumentCount] = NULL;
   status = gt_glfw_RunCapture( arguments, &output );
   if( output )
   {
      size_t length = strlen( output );

      while( length && ( output[length - 1] == '\r' || output[length - 1] == '\n' ) )
         output[--length] = '\0';
      for( index = 2; index < buttonCount; ++index )
         if( strcmp( output, ItemGetCPtr( ArrayGetItemPtr( buttons, index + 1 ) ) ) == 0 )
            result = index + 1;
   }
   if( result == 0 && status == 0 )
      result = 1;
   else if( result == 0 && status == 1 && buttonCount > 1 )
      result = 2;
   for( index = 0; index < allocatedCount; ++index )
      xfree( allocated[index] );
   xfree( output );
   xfree( allocated );
   xfree( arguments );
   xfree( message );

   return result;
}

static ITEM *gt_glfw_FileDialog( GT_GLFW *glfw, ITEM *options, ITEM *result )
{
   ITEM       *values[5] = { NULL, NULL, NULL, NULL, NULL };
   ITEM       *files = ItemArrayNew( 0 );
   char      **arguments = NULL, **allocated = NULL;
   char       *output = NULL;
   char       *option;
   const char *failure = "";
   int         mode = 0, many = 0, filterCount = 0;
   int         argumentCount = 0, allocatedCount = 0, index, status = -1;

   UNUSED( glfw );
   if( options && !IS_NIL( options ) )
   {
      if( !IS_ARRAY( options ) || ArrayLen( options ) > 5 )
      {
         failure = "File dialog options must be { type, title, location, filters, multiple }.";
         goto linuxFileDone;
      }
      for( index = 0; index < 5; ++index )
         values[index] = ArrayGetItemPtr( options, index + 1 );
   }
   if( values[0] && ItemGetCLen( values[0] ) )
   {
      if( strcasecmp( ItemGetCPtr( values[0] ), "SAVE" ) == 0 )
         mode = 1;
      else if( strcasecmp( ItemGetCPtr( values[0] ), "FOLDER" ) == 0 )
         mode = 2;
      else if( strcasecmp( ItemGetCPtr( values[0] ), "OPEN" ) != 0 )
      {
         failure = "File dialog type must be OPEN, SAVE or FOLDER.";
         goto linuxFileDone;
      }
   }
   many = mode != 1 && values[4] && IS_LOGICAL( values[4] ) && ItemGetL( values[4] );
   filterCount = IIF( mode != 2 && values[3] && IS_ARRAY( values[3] ), ( int )ArrayLen( values[3] ), 0 );
   arguments = ( char ** )xgrabzArray( ( size_t )filterCount + 12, sizeof( char * ) );
   allocated = ( char ** )xgrabzArray( ( size_t )filterCount + 4, sizeof( char * ) );
   arguments[argumentCount++] = ( char * )"zenity";
   arguments[argumentCount++] = ( char * )"--file-selection";
   arguments[argumentCount++] = ( char * )"--modal";
   arguments[argumentCount++] = ( char * )"--separator=\n";
   if( mode == 1 )
      arguments[argumentCount++] = ( char * )"--save";
   else if( mode == 2 )
      arguments[argumentCount++] = ( char * )"--directory";
   if( many )
      arguments[argumentCount++] = ( char * )"--multiple";
   if( values[1] && IS_STRING( values[1] ) )
   {
      option = gt_glfw_Option( "--title=", ItemGetCPtr( values[1] ) );
      arguments[argumentCount++] = allocated[allocatedCount++] = option;
   }
   if( values[2] && IS_STRING( values[2] ) )
   {
      option = gt_glfw_Option( "--filename=", ItemGetCPtr( values[2] ) );
      arguments[argumentCount++] = allocated[allocatedCount++] = option;
   }
   for( index = 0; index < filterCount; ++index )
   {
      ITEM       *entry = ArrayGetItemPtr( values[3], index + 1 );
      const char *label;
      const char *patterns;
      char       *filter, *target;
      size_t      capacity;

      if( !entry || !IS_ARRAY( entry ) || ArrayLen( entry ) < 2 )
      {
         failure = "Each file filter must be { label, extensions }.";
         goto linuxFileDone;
      }
      label = ItemGetCPtr( ArrayGetItemPtr( entry, 1 ) );
      patterns = ItemGetCPtr( ArrayGetItemPtr( entry, 2 ) );
      capacity = strlen( label ) + strlen( patterns ) * 3 + 32;
      filter = target = ( char * )xgrab( capacity );
      target += snprintf( target, capacity, "--file-filter=%s | ", label );
      while( *patterns )
      {
         const char *end = strchr( patterns, ';' );
         size_t      length = IIF( end, ( size_t )( end - patterns ), strlen( patterns ) );

         *target++ = '*';
         *target++ = '.';
         memcpy( target, patterns, length );
         target += length;
         *target++ = ' ';
         patterns += length + IIF( end, 1, 0 );
      }
      *target = '\0';
      arguments[argumentCount++] = allocated[allocatedCount++] = filter;
   }
   arguments[argumentCount] = NULL;
   status = gt_glfw_RunCapture( arguments, &output );
   if( status == 0 && output )
   {
      char  *position = output;
      size_t count = 0;

      while( *position )
      {
         char *end = strchr( position, '\n' );

         if( end )
            *end = '\0';
         if( *position )
            ++count;
         position = IIF( end, end + 1, position + strlen( position ) );
      }
      ArrayNew( files, count );
      position = output;
      count = 0;
      while( *position )
      {
         size_t length = strlen( position );

         if( length )
            ArraySetC( files, ++count, position );
         position += length + 1;
      }
   }
   else if( status == 127 )
      failure = "zenity was not found in PATH. Install zenity to use file dialogs.";
   else if( status != 1 && status != 5 )
      failure = "zenity could not open the file dialog.";

linuxFileDone:
   result = gt_glfw_FileDialogResult( result, status == 0 && ArrayLen( files ) > 0, files, 0, failure );
   if( allocated )
      for( index = 0; index < allocatedCount; ++index )
         xfree( allocated[index] );
   xfree( output );
   xfree( allocated );
   xfree( arguments );
   ItemRelease( files );

   return result;
}

#else

static const char *gt_glfw_SystemTheme( void )
{
   return "UNKNOWN";
}

static int gt_glfw_OpenUrl( ITEM *item )
{
   UNUSED( item );

   return 0;
}

static int gt_glfw_Sound( ITEM *item )
{
   UNUSED( item );

   return 0;
}

static int gt_glfw_MessageBox( GT_GLFW *glfw, ITEM *text, ITEM *buttons )
{
   UNUSED( glfw );
   UNUSED( text );
   UNUSED( buttons );

   return 0;
}

static ITEM *gt_glfw_FileDialog( GT_GLFW *glfw, ITEM *options, ITEM *result )
{
   ITEM *files = ItemArrayNew( 0 );
   UNUSED( glfw );
   UNUSED( options );
   result = gt_glfw_FileDialogResult( result, 0, files, 0, "File dialogs are unavailable." );
   ItemRelease( files );

   return result;
}

#endif

static int gt_glfw_Info( GT_BASE *gt, int type, GT_INFO *info )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   gt_glfw_PumpEvents();

   switch( type )
   {
      case GT_ISGRAPHIC:
      case GT_ISSCREENPOS:
      case GT_KBDSUPPORT:
      case GT_ISUNICODE: info->result = ItemPutL( info->result, 1 ); return 1;

      case GT_ISCT:
      case GT_ISMULTIWIN: info->result = ItemPutL( info->result, 0 ); return 1;

      case GT_ONLINE: info->result = ItemPutL( info->result, glfw->window != NULL ); return 1;

      case GT_VERSION:
         info->result = ItemPutC( info->result, gt_glfw_Version( gt, ItemGetNI( info->newValue ) ) );
         return 1;

      case GT_SCREENWIDTH:
      {
         int64_t value;

         info->result = ItemPutNI( info->result, glfw->canvasWidth );
         if( gtInfoInteger( info->newValue, 1, INT_MAX, &value ) )
            gt_glfw_SetScreenSize( glfw, ( int )value, glfw->canvasHeight );
         return 1;
      }

      case GT_SCREENHEIGHT:
      {
         int64_t value;

         info->result = ItemPutNI( info->result, glfw->canvasHeight );
         if( gtInfoInteger( info->newValue, 1, INT_MAX, &value ) )
            gt_glfw_SetScreenSize( glfw, glfw->canvasWidth, ( int )value );
         return 1;
      }

      case GT_SCREENSIZE:
      {
         int width, height;

         gtInfoPairResult( info, glfw->canvasWidth, glfw->canvasHeight );
         if( gt_glfw_InfoPairInput( info, &width, &height ) )
            gt_glfw_SetScreenSize( glfw, width, height );
         return 1;
      }

      case GT_WINDOWWIDTH:
         gt_glfw_UpdateMetrics( glfw );
         info->result = ItemPutNI( info->result, glfw->windowWidth );
         return 1;

      case GT_WINDOWHEIGHT:
         gt_glfw_UpdateMetrics( glfw );
         info->result = ItemPutNI( info->result, glfw->windowHeight );
         return 1;

      case GT_OUTPUTWIDTH:
         gt_glfw_UpdateMetrics( glfw );
         info->result = ItemPutNI( info->result, glfw->framebufferWidth );
         return 1;

      case GT_OUTPUTHEIGHT:
         gt_glfw_UpdateMetrics( glfw );
         info->result = ItemPutNI( info->result, glfw->framebufferHeight );
         return 1;

      case GT_LOGICALWIDTH: info->result = ItemPutNI( info->result, glfw->canvasWidth ); return 1;

      case GT_LOGICALHEIGHT: info->result = ItemPutNI( info->result, glfw->canvasHeight ); return 1;

      case GT_PIXELDENSITY:
      {
         double density;

         gt_glfw_UpdateMetrics( glfw );
         density = IIF( glfw->windowWidth > 0, glfw->framebufferWidth / ( double )glfw->windowWidth, 1.0 );
         info->result = ItemPutND( info->result, density );
         return 1;
      }

      case GT_DISPLAYSCALE:
         gt_glfw_UpdateMetrics( glfw );
         info->result = ItemPutND( info->result, glfw->contentScaleX );
         return 1;

      case GT_CONTENTSCALE:
      {
         double density;

         gt_glfw_UpdateMetrics( glfw );
         density = IIF( glfw->windowWidth > 0, glfw->framebufferWidth / ( double )glfw->windowWidth, 1.0 );
         info->result = ItemPutND( info->result, IIF( density > 0.0, glfw->contentScaleX / density, 1.0 ) );
         return 1;
      }

      case GT_SCREENDEPTH: info->result = ItemPutNI( info->result, 32 ); return 1;

      case GT_RENDERERNAME: info->result = gt_glfw_RendererName( info->result, glfw ); return 1;

      case GT_VIEWMAXHEIGHT:
      case GT_VIEWPORTHEIGHT: info->result = ItemPutNI( info->result, glfw->rows ); return 1;

      case GT_VIEWMAXWIDTH:
      case GT_VIEWPORTWIDTH: info->result = ItemPutNI( info->result, glfw->cols ); return 1;

      case GT_FONTSIZE: info->result = ItemPutNI( info->result, GT_GLFW_CELL_HEIGHT ); return 1;

      case GT_FONTWIDTH: info->result = ItemPutNI( info->result, GT_GLFW_CELL_WIDTH ); return 1;

      case GT_FONTWEIGHT: info->result = ItemPutNI( info->result, GT_FONTW_NORMAL ); return 1;

      case GT_FONTQUALITY: info->result = ItemPutNI( info->result, GT_FONTQ_DRAFT ); return 1;

      case GT_FONTNAME: info->result = ItemPutC( info->result, "Fixed 9x18" ); return 1;

      case GT_FONTSEL: info->result = ItemPutC( info->result, "" ); return 1;
      case GT_FONTGLYPH: info->result = ItemPutL( info->result, 1 ); return 1; /* GtSetGlyph(): drawn by gt_glfw_DrawPicture() */

      case GT_FONTATTRIBUTE:
         info->result = ItemPutNI( info->result, GT_FONTA_FIXMETRIC | GT_FONTA_CLRBKG );
         return 1;

      case GT_WINTITLE:
         info->result = ItemPutC( info->result, glfw->title );
         if( info->newValue )
         {
            const char *title;
            size_t      length;
            char       *copy;

            if( !IS_STRING( info->newValue ) )
               return 0;
            title = ItemGetCPtr( info->newValue );
            length = ItemGetCLen( info->newValue );
            if( memchr( title, '\0', length ) != NULL )
               return 0;
            copy = ( char * )xgrab( length + 1 );
            memcpy( copy, title, length );
            copy[length] = '\0';
            xfree( glfw->title );
            glfw->title = copy;
            glfwSetWindowTitle( glfw->window, glfw->title );
         }
         return 1;

      case GT_SETPOS_XY:
      case GT_SETPOS_ROWCOL:
      {
         int first, second;

         glfwGetWindowPos( glfw->window, &glfw->windowX, &glfw->windowY );
         if( type == GT_SETPOS_ROWCOL )
            gtInfoPairResult( info, glfw->windowY / GT_GLFW_CELL_HEIGHT, glfw->windowX / GT_GLFW_CELL_WIDTH );
         else
            gtInfoPairResult( info, glfw->windowX, glfw->windowY );
         if( gt_glfw_InfoPairInput( info, &first, &second ) )
         {
            int x = first;
            int y = second;

            if( type == GT_SETPOS_ROWCOL )
            {
               int64_t windowX = ( int64_t )second * GT_GLFW_CELL_WIDTH;
               int64_t windowY = ( int64_t )first * GT_GLFW_CELL_HEIGHT;

               if( windowX < INT_MIN || windowX > INT_MAX || windowY < INT_MIN || windowY > INT_MAX )
                  return 1;

               x = ( int )windowX;
               y = ( int )windowY;
            }
            glfwSetWindowPos( glfw->window, x, y );
            glfwGetWindowPos( glfw->window, &glfw->windowX, &glfw->windowY );
         }
         return 1;
      }

      case GT_WINHANDLE: info->result = gt_glfw_WindowHandle( info->result, glfw ); return 1;

      case GT_RESIZABLE:
         info->result = ItemPutL( info->result, glfw->resizable );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
         {
            int resizable = ItemGetL( info->newValue );

            if( resizable != glfw->resizable )
            {
               glfw->resizable = resizable;
               glfwSetWindowAttrib( glfw->window, GLFW_RESIZABLE, IIF( resizable, GLFW_TRUE, GLFW_FALSE ) );
            }
         }
         return 1;

      case GT_RESIZEFONT:
         /* TODO: .T. (fixed grid, the font follows the window) */
         info->result = ItemPutL( info->result, 0 );
         return 1;

      case GT_RESIZESTEP:
         info->result = ItemPutL( info->result, glfw->resizeStep );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
         {
            int resizeStep = ItemGetL( info->newValue );

            if( resizeStep != glfw->resizeStep )
            {
               glfw->resizeStep = resizeStep;
               if( resizeStep && !glfw->maximized && !glfw->fullscreen )
                  gt_glfw_ResetWindowSize( glfw );
            }
         }
         return 1;

      case GT_CLOSABLE:
         info->result = ItemPutL( info->result, glfw->closeMode == 0 );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
         {
            int closable = ItemGetL( info->newValue );

            if( IIF( closable, glfw->closeMode != 0, glfw->closeMode == 0 ) )
               glfw->closeMode = IIF( glfw->closeMode == 0, 1, 0 );
         }
         return 1;

      case GT_CLOSEMODE:
      {
         int64_t value;

         info->result = ItemPutNI( info->result, glfw->closeMode );
         if( gtInfoInteger( info->newValue, 0, 2, &value ) )
            glfw->closeMode = ( int )value;
         return 1;
      }

      case GT_ISFULLSCREEN:
         info->result = ItemPutL( info->result, glfw->fullscreen );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
            gt_glfw_SetFullscreen( glfw, ItemGetL( info->newValue ) );
         return 1;

      case GT_MAXIMIZED:
      {
         int maximized = glfwGetWindowAttrib( glfw->window, GLFW_MAXIMIZED ) == GLFW_TRUE;

         glfw->maximized = maximized;
         info->result = ItemPutL( info->result, maximized );
         if( info->newValue && IS_LOGICAL( info->newValue ) && !glfw->fullscreen )
         {
            if( ItemGetL( info->newValue ) )
               glfwMaximizeWindow( glfw->window );
            else if( maximized )
               glfwRestoreWindow( glfw->window );
         }
         return 1;
      }

      case GT_MINIMIZED:
      {
         int minimized = glfwGetWindowAttrib( glfw->window, GLFW_ICONIFIED ) == GLFW_TRUE;

         glfw->minimized = minimized;
         info->result = ItemPutL( info->result, minimized );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
         {
            if( ItemGetL( info->newValue ) )
               glfwIconifyWindow( glfw->window );
            else if( minimized )
               glfwRestoreWindow( glfw->window );
         }
         return 1;
      }

      case GT_ALTENTER:
         info->result = ItemPutL( info->result, glfw->altEnter );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
            glfw->altEnter = ItemGetL( info->newValue );
         return 1;

      case GT_CURSORBLINKRATE:
      {
         int64_t value;

         info->result = ItemPutNI( info->result, glfw->cursorBlinkRate );
         if( gtInfoInteger( info->newValue, 0, INT_MAX, &value ) )
         {
            glfw->cursorBlinkRate = ( int )value;
            glfw->cursorVisible = 1;
            glfw->cursorTime = glfwGetTime();
            glfw->presentPending = 1;
         }
         return 1;
      }

      case GT_KBDSHIFTS: info->result = ItemPutNI( info->result, gt_glfw_KbdShifts( glfw ) ); return 1;

      case GT_MOUSESTATUS:
         info->result = ItemPutL( info->result, glfw->mouseOn );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
         {
            glfw->mouseOn = ItemGetL( info->newValue );
            if( !glfw->mouseOn )
            {
               glfw->mouseButtons = 0;
               glfw->clickTime[0] = glfw->clickTime[1] = glfw->clickTime[2] = 0.0;
               glfw->wheelX = glfw->wheelY = 0.0;
               gt_glfw_ClearSelection( glfw, 1 );
            }
         }
         return 1;

      case GT_MOUSEPOS_XY:
      {
         double cursorX, cursorY;
         int    x, y;

         gtInfoPairResult( info, glfw->mouseX, glfw->mouseY );
         if( !gt_glfw_InfoPairInput( info, &x, &y ) )
            return 1;

         if( x >= 0 && x < glfw->canvasWidth && y >= 0 && y < glfw->canvasHeight )
         {
            gt_glfw_CanvasToWindow( glfw, x + 0.5, y + 0.5, &cursorX, &cursorY );
            glfwSetCursorPos( glfw->window, cursorX, cursorY );
            gt_glfw_UpdateMousePosition( glfw, cursorX, cursorY, 0 );
         }
         return 1;
      }

      case GT_PALETTE:
      {
         int changed = gtInfoPalette( info, glfw->colors );

         if( changed < 0 )
            return 0;
         if( changed )
         {
            GTSELF_EXPOSEAREA( gt, 0, 0, glfw->rows - 1, glfw->cols - 1 );
            glfw->canvasDirty = 1;
            glfw->presentPending = 1;
         }
         return 1;
      }

      case GT_SELECTCOPY:
         info->result = ItemPutL( info->result, glfw->selectCopy );
         if( info->newValue && IS_LOGICAL( info->newValue ) )
         {
            glfw->selectCopy = ItemGetL( info->newValue );
            if( !glfw->selectCopy )
               gt_glfw_ClearSelection( glfw, 1 );
         }
         return 1;

      case GT_CLIPBOARDDATA:
         if( info->newValue )
         {
            int set;

            if( !IS_STRING( info->newValue ) )
               return 0;
            set = gt_glfw_SetClipboard( ItemGetCPtr( info->newValue ), ItemGetCLen( info->newValue ) );
            info->result = ItemPutL( info->result, set );
         }
         else
         {
            if( !info->result )
               info->result = ItemNew( NULL );
            gt_glfw_GetClipboard( info->result );
         }
         return 1;

      case GT_CLIPBOARDPASTE:
      {
         ITEM *text = ItemNew( NULL );
         int   read = gt_glfw_GetClipboard( text );

         if( read )
            gt->funcs->InkeyAddText( gt, ItemGetCPtr( text ), ItemGetCLen( text ), 1 );
         ItemRelease( text );
         info->result = ItemPutL( info->result, read );
         return 1;
      }

      case GT_DESKTOPWIDTH:
      case GT_DESKTOPHEIGHT:
      case GT_DESKTOPROWS:
      case GT_DESKTOPCOLS:
      case GT_DESKTOPDEPTH:
      {
         GLFWmonitor       *monitor = gt_glfw_CurrentMonitor( glfw );
         const GLFWvidmode *mode = IIF( monitor, glfwGetVideoMode( monitor ), NULL );
         int                value = 0;

         if( mode )
         {
            switch( type )
            {
               case GT_DESKTOPWIDTH: value = mode->width; break;
               case GT_DESKTOPHEIGHT: value = mode->height; break;
               case GT_DESKTOPCOLS: value = mode->width / GT_GLFW_CELL_WIDTH; break;
               case GT_DESKTOPROWS: value = mode->height / GT_GLFW_CELL_HEIGHT; break;
               default: value = mode->redBits + mode->greenBits + mode->blueBits; break;
            }
         }
         info->result = ItemPutNI( info->result, value );
         return 1;
      }

      case GT_WINDOWBORDERED:
      {
         int bordered = glfwGetWindowAttrib( glfw->window, GLFW_DECORATED ) == GLFW_TRUE;
         int enable;

         info->result = ItemPutL( info->result, bordered );
         if( info->newValue && IS_LOGICAL( info->newValue ) && ItemGetL( info->newValue ) != bordered )
         {
            enable = IIF( ItemGetL( info->newValue ), GLFW_TRUE, GLFW_FALSE );
            glfwSetWindowAttrib( glfw->window, GLFW_DECORATED, enable );
         }
         return 1;
      }

      case GT_WINDOWALWAYSONTOP:
      {
         int floating = glfwGetWindowAttrib( glfw->window, GLFW_FLOATING ) == GLFW_TRUE;
         int enable;

         info->result = ItemPutL( info->result, floating );
         if( info->newValue && IS_LOGICAL( info->newValue ) && ItemGetL( info->newValue ) != floating )
         {
            enable = IIF( ItemGetL( info->newValue ), GLFW_TRUE, GLFW_FALSE );
            glfwSetWindowAttrib( glfw->window, GLFW_FLOATING, enable );
         }
         return 1;
      }

      case GT_WINDOWOPACITY:
      {
         float opacity = glfwGetWindowOpacity( glfw->window );

         info->result = ItemPutND( info->result, opacity );
         if( info->newValue && IS_NUMERIC( info->newValue ) )
         {
            double value = ItemGetND( info->newValue );

            if( isfinite( value ) )
               glfwSetWindowOpacity( glfw->window, ( float )MAX( 0.0, MIN( value, 1.0 ) ) );
         }
         return 1;
      }

      case GT_ICONFILE: info->result = ItemPutL( info->result, gt_glfw_SetIconFile( glfw, info->newValue ) ); return 1;

      case GT_ICONRES:
#if OS_WINDOWS
         info->result = ItemPutL( info->result, gt_glfw_SetIconResource( glfw, info->newValue ) );
#else
         info->result = ItemPutL( info->result, 0 );
#endif
         return 1;

      case GT_SYSTEMTHEME: info->result = ItemPutC( info->result, gt_glfw_SystemTheme() ); return 1;

      case GT_OPENURL: info->result = ItemPutL( info->result, gt_glfw_OpenUrl( info->newValue ) ); return 1;

      case GT_SOUND: info->result = ItemPutL( info->result, gt_glfw_Sound( info->newValue ) ); return 1;

      case GT_MSGBOX:
         if( !info->newValue || IS_LOGICAL( info->newValue ) || IS_NIL( info->newValue ) )
         {
            info->result = ItemPutL( info->result, glfw->msgAlert );
            if( info->newValue && IS_LOGICAL( info->newValue ) )
               glfw->msgAlert = ItemGetL( info->newValue );
         }
         else
            info->result = ItemPutNI( info->result, gt_glfw_MessageBox( glfw, info->newValue, info->newValue2 ) );
         return 1;

      case GT_FILEDIALOG: info->result = gt_glfw_FileDialog( glfw, info->newValue, info->result ); return 1;

      case GT_DISPIMAGE:
         info->result = ItemPutL( info->result, gt_glfw_DispImage( gt, glfw, info->newValue, info->newValue2 ) );
         return 1;

      default: return gt_glfw_super.Info( gt, type, info );
   }
}

static int gt_glfw_Alert( GT_BASE *gt, ITEM *message, ITEM *options, int normal, int high, double delay )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   if( glfw->msgAlert && delay * 100 < 1 )
      return gt_glfw_MessageBox( glfw, message, options );

   return gt_glfw_super.Alert( gt, message, options, normal, high, delay );
}

/* ---------------------------------------------------------------------------------------------
   Graphics on the shared 0xRRGGBB software canvas
   --------------------------------------------------------------------------------------------- */

static int gt_glfw_GetGfxClip( GT_GLFW *glfw, GTGLFW_RECT *clip )
{
   if( glfw->clipOn )
   {
      clip->top = MAX( glfw->clipTop, 0 );
      clip->left = MAX( glfw->clipLeft, 0 );
      clip->bottom = MIN( glfw->clipBottom, glfw->canvasHeight - 1 );
      clip->right = MIN( glfw->clipRight, glfw->canvasWidth - 1 );
   }
   else
   {
      clip->top = clip->left = 0;
      clip->bottom = glfw->canvasHeight - 1;
      clip->right = glfw->canvasWidth - 1;
   }

   return clip->top <= clip->bottom && clip->left <= clip->right;
}

static void gt_glfw_GfxPixel( GT_GLFW *glfw, int x, int y, uint32_t color )
{
   uint32_t *pixel = glfw->canvas + ( size_t )y * glfw->canvasWidth + x;

   if( glfw->gfxMode == GFX_MODE_XOR )
      *pixel ^= color;
   else
      *pixel = color;
}

static void gt_glfw_GfxPlot( GT_GLFW *glfw, const GTGLFW_RECT *clip, int64_t x, int64_t y, uint32_t color )
{
   if( x >= clip->left && x <= clip->right && y >= clip->top && y <= clip->bottom )
      gt_glfw_GfxPixel( glfw, ( int )x, ( int )y, color );
}

static void gt_glfw_GfxLine( GT_GLFW *glfw, const GTGLFW_RECT *clip, int64_t top, int64_t left, int64_t bottom,
                             int64_t right, uint32_t color )
{
   int64_t dx = llabs( right - left );
   int64_t dy = llabs( bottom - top );
   int64_t first, last, position;
   int     direction;

   if( dx == 0 && dy == 0 )
   {
      gt_glfw_GfxPlot( glfw, clip, left, top, color );
      return;
   }
   if( dx >= dy )
   {
      if( left > right )
      {
         int64_t temporary = left;

         left = right;
         right = temporary;
         temporary = top;
         top = bottom;
         bottom = temporary;
      }
      direction = IIF( bottom >= top, 1, -1 );
      first = MAX( left, clip->left );
      last = MIN( right, clip->right );
      for( position = first; position <= last; ++position )
      {
         int64_t offset = ( int64_t )( ( ( __int128 )( position - left ) * dy + dx / 2 ) / dx );

         gt_glfw_GfxPlot( glfw, clip, position, top + direction * offset, color );
      }
   }
   else
   {
      if( top > bottom )
      {
         int64_t temporary = top;

         top = bottom;
         bottom = temporary;
         temporary = left;
         left = right;
         right = temporary;
      }
      direction = IIF( right >= left, 1, -1 );
      first = MAX( top, clip->top );
      last = MIN( bottom, clip->bottom );
      for( position = first; position <= last; ++position )
      {
         int64_t offset = ( int64_t )( ( ( __int128 )( position - top ) * dx + dy / 2 ) / dy );

         gt_glfw_GfxPlot( glfw, clip, left + direction * offset, position, color );
      }
   }
}

static void gt_glfw_GfxEllipse( GT_GLFW *glfw, const GTGLFW_RECT *clip, int centerY, int centerX, int radiusY,
                                int radiusX, int filled, uint32_t color )
{
   int64_t top = ( int64_t )centerY - radiusY;
   int64_t bottom = ( int64_t )centerY + radiusY;
   int64_t left = ( int64_t )centerX - radiusX;
   int64_t right = ( int64_t )centerX + radiusX;
   int64_t start, end, position;

   if( radiusY < 0 || radiusX < 0 )
      return;

   if( radiusY == 0 )
   {
      gt_glfw_GfxLine( glfw, clip, centerY, left, centerY, right, color );
      return;
   }
   if( radiusX == 0 )
   {
      gt_glfw_GfxLine( glfw, clip, top, centerX, bottom, centerX, color );
      return;
   }

   start = MAX( ( int64_t )clip->top, top );
   end = MIN( ( int64_t )clip->bottom, bottom );
   for( position = start; position <= end; ++position )
   {
      int64_t offset = gtEllipseOffset( position, centerY, radiusY, radiusX );
      int64_t lineLeft = ( int64_t )centerX - offset;
      int64_t lineRight = ( int64_t )centerX + offset;

      if( filled )
         gt_glfw_GfxLine( glfw, clip, position, lineLeft, position, lineRight, color );
      else
      {
         gt_glfw_GfxPlot( glfw, clip, lineLeft, position, color );
         if( offset != 0 )
            gt_glfw_GfxPlot( glfw, clip, lineRight, position, color );
      }
   }
   if( !filled )
   {
      start = MAX( ( int64_t )clip->left, left );
      end = MIN( ( int64_t )clip->right, right );
      for( position = start; position <= end; ++position )
      {
         int64_t offset = gtEllipseOffset( position, centerX, radiusX, radiusY );
         int64_t rowOffset = gtEllipseOffset( ( int64_t )centerY - offset, centerY, radiusY, radiusX );

         if( llabs( position - centerX ) != rowOffset )
         {
            gt_glfw_GfxPlot( glfw, clip, position, ( int64_t )centerY - offset, color );
            if( offset != 0 )
               gt_glfw_GfxPlot( glfw, clip, position, ( int64_t )centerY + offset, color );
         }
      }
   }
}

static void gt_glfw_GfxFloodFill( GT_GLFW *glfw, const GTGLFW_RECT *clip, int startY, int startX, uint32_t color )
{
   if( startX >= clip->left && startX <= clip->right && startY >= clip->top && startY <= clip->bottom )
   {
      uint32_t source = glfw->canvas[( size_t )startY * glfw->canvasWidth + startX];
      uint32_t target = IIF( glfw->gfxMode == GFX_MODE_XOR, source ^ color, color );

      if( source != target )
      {
         size_t  used = 0;
         size_t *stack = ( size_t * )xgrabArray( ( size_t )glfw->canvasWidth * glfw->canvasHeight, sizeof( size_t ) );

         glfw->canvas[( size_t )startY * glfw->canvasWidth + startX] = target;
         stack[used++] = ( size_t )startY * glfw->canvasWidth + startX;
         while( used )
         {
            size_t index = stack[--used];
            int    x = ( int )( index % glfw->canvasWidth );
            int    y = ( int )( index / glfw->canvasWidth );
            int    direction;

            for( direction = 0; direction < 4; ++direction )
            {
               int nextX = x + gtFloodDX[direction];
               int nextY = y + gtFloodDY[direction];

               if( nextX >= clip->left && nextX <= clip->right && nextY >= clip->top && nextY <= clip->bottom )
               {
                  size_t next = ( size_t )nextY * glfw->canvasWidth + nextX;

                  if( glfw->canvas[next] == source )
                  {
                     glfw->canvas[next] = target;
                     stack[used++] = next;
                  }
               }
            }
         }
         xfree( stack );
      }
   }
}

static void gt_glfw_DrawGfxGlyph( GT_GLFW *glfw, uint16_t code, int top, int left, int height, int width, uint32_t color,
                                  const GTGLFW_RECT *clip )
{
   int glyph;
   int firstX, firstY, lastX, lastY;
   int scaleX, scaleY, offsetX, offsetY;
   int x, y;

   if( height <= 0 || width <= 0 )
      return;

   firstX = ( int )MIN( ( int64_t )width, MAX( 0, ( int64_t )clip->left - left ) );
   firstY = ( int )MIN( ( int64_t )height, MAX( 0, ( int64_t )clip->top - top ) );
   lastX = ( int )MIN( ( int64_t )width - 1, ( int64_t )clip->right - left );
   lastY = ( int )MIN( ( int64_t )height - 1, ( int64_t )clip->bottom - top );
   if( firstX > lastX || firstY > lastY )
      return;

   glyph = gtFindGlyph( code );
   if( glyph < 0 )
      return;

   /* a larger glyph takes whole multiples of the bitmap, centred in its cell, so every stroke keeps
      the same width; a smaller one samples the bitmap */
   scaleX = IIF( width >= XFONT9X18_WIDTH, width / XFONT9X18_WIDTH, 0 );
   scaleY = IIF( height >= XFONT9X18_HEIGHT, height / XFONT9X18_HEIGHT, 0 );
   offsetX = IIF( scaleX, ( width - scaleX * XFONT9X18_WIDTH ) / 2, 0 );
   offsetY = IIF( scaleY, ( height - scaleY * XFONT9X18_HEIGHT ) / 2, 0 );

   for( y = firstY; y <= lastY; ++y )
   {
      int      sourceY;
      int      targetY = top + y;
      uint16_t bits;

      if( scaleY )
      {
         if( y < offsetY || y >= offsetY + scaleY * XFONT9X18_HEIGHT )
            continue;
         sourceY = ( y - offsetY ) / scaleY;
      }
      else
         sourceY = ( int )( ( ( int64_t )y * 2 + 1 ) * XFONT9X18_HEIGHT / ( ( int64_t )height * 2 ) );
      bits = gtFont9x18Bitmaps[glyph][sourceY];

      for( x = firstX; x <= lastX; ++x )
      {
         int sourceX;
         int targetX = left + x;

         if( scaleX )
         {
            if( x < offsetX || x >= offsetX + scaleX * XFONT9X18_WIDTH )
               continue;
            sourceX = ( x - offsetX ) / scaleX;
         }
         else
            sourceX = ( int )( ( ( int64_t )x * 2 + 1 ) * XFONT9X18_WIDTH / ( ( int64_t )width * 2 ) );

         if( ( bits & ( 0x8000U >> sourceX ) ) != 0 )
            gt_glfw_GfxPixel( glfw, targetX, targetY, color );
      }
   }
}

static int gt_glfw_gfPrimitive( GT_BASE *gt, int type, int top, int left, int bottom, int right, int color )
{
   GT_GLFW     *glfw = GT_GLFW_GET( gt );
   GTGLFW_RECT clip;

   switch( type )
   {
      case GFX_ACQUIRESCREEN:
         ++glfw->gfxDepth;
         GTSELF_DISPBEGIN( gt );
         return 1;
      case GFX_RELEASESCREEN:
         if( glfw->gfxDepth == 0 )
            return 0;

         --glfw->gfxDepth;
         GTSELF_DISPEND( gt );
         return 1;
      case GFX_MAKECOLOR:
      {
         int red = MIN( MAX( top, 0 ), 255 );
         int green = MIN( MAX( left, 0 ), 255 );
         int blue = MIN( MAX( bottom, 0 ), 255 );

         return ( red << 16 ) | ( green << 8 ) | blue;
      }
      case GFX_CLIPTOP: return glfw->clipTop;
      case GFX_CLIPLEFT: return glfw->clipLeft;
      case GFX_CLIPBOTTOM: return glfw->clipBottom;
      case GFX_CLIPRIGHT: return glfw->clipRight;
      case GFX_SETCLIP:
         if( top == 0 && left == 0 && bottom == 0 && right == 0 )
         {
            glfw->clipTop = glfw->clipLeft = glfw->clipBottom = glfw->clipRight = 0;
            glfw->clipOn = 0;
         }
         else
         {
            glfw->clipTop = MIN( top, bottom );
            glfw->clipLeft = MIN( left, right );
            glfw->clipBottom = MAX( top, bottom );
            glfw->clipRight = MAX( left, right );
            glfw->clipOn = 1;
         }
         return 1;
      case GFX_DRAWINGMODE:
         if( top == GFX_MODE_SOLID || top == GFX_MODE_XOR )
            glfw->gfxMode = top;
         return glfw->gfxMode;
      case GFX_GETPIXEL:
         gt_glfw_super.Refresh( gt );
         if( top >= 0 && left >= 0 && top < glfw->canvasHeight && left < glfw->canvasWidth )
            return ( int )( glfw->canvas[( size_t )top * glfw->canvasWidth + left] & 0xFFFFFF );

         return 0;
      default: break;
   }

   if( type < GFX_PUTPIXEL || type > GFX_FLOODFILL )
      return gt_glfw_super.GfxPrimitive( gt, type, top, left, bottom, right, color );

   if( !gt_glfw_GetGfxClip( glfw, &clip ) )
      return 1;

   gt_glfw_super.Refresh( gt );
   if( type == GFX_PUTPIXEL || type == GFX_FLOODFILL )
      color = bottom;
   color &= 0xFFFFFF;

   switch( type )
   {
      case GFX_PUTPIXEL: gt_glfw_GfxPlot( glfw, &clip, left, top, ( uint32_t )color ); break;
      case GFX_LINE: gt_glfw_GfxLine( glfw, &clip, top, left, bottom, right, ( uint32_t )color ); break;
      case GFX_RECT:
      {
         int64_t firstY = MIN( top, bottom );
         int64_t lastY = MAX( top, bottom );
         int64_t firstX = MIN( left, right );
         int64_t lastX = MAX( left, right );

         gt_glfw_GfxLine( glfw, &clip, firstY, firstX, firstY, lastX, ( uint32_t )color );
         if( lastY != firstY )
            gt_glfw_GfxLine( glfw, &clip, lastY, firstX, lastY, lastX, ( uint32_t )color );
         if( lastY - firstY > 1 )
         {
            gt_glfw_GfxLine( glfw, &clip, firstY + 1, firstX, lastY - 1, firstX, ( uint32_t )color );
            if( lastX != firstX )
               gt_glfw_GfxLine( glfw, &clip, firstY + 1, lastX, lastY - 1, lastX, ( uint32_t )color );
         }
         break;
      }
      case GFX_FILLEDRECT:
      {
         int firstY = MAX( MIN( top, bottom ), clip.top );
         int lastY = MIN( MAX( top, bottom ), clip.bottom );
         int firstX = MAX( MIN( left, right ), clip.left );
         int lastX = MIN( MAX( left, right ), clip.right );
         int y;

         for( y = firstY; y <= lastY; ++y )
         {
            int x;

            for( x = firstX; x <= lastX; ++x )
               gt_glfw_GfxPixel( glfw, x, y, ( uint32_t )color );
         }
         break;
      }
      case GFX_ELLIPSE: gt_glfw_GfxEllipse( glfw, &clip, top, left, bottom, right, 0, ( uint32_t )color ); break;
      case GFX_FILLEDELLIPSE: gt_glfw_GfxEllipse( glfw, &clip, top, left, bottom, right, 1, ( uint32_t )color ); break;
      case GFX_FLOODFILL: gt_glfw_GfxFloodFill( glfw, &clip, top, left, ( uint32_t )color ); break;
      default: break;
   }

   glfw->canvasDirty = 1;
   glfw->presentPending = 1;
   if( glfw->gfxDepth == 0 )
      gt_glfw_InvalidateCanvas( glfw );

   return 1;
}

static void gt_glfw_gfText( GT_BASE *gt, int top, int left, const char *text, int color, int size, int width )
{
   GT_GLFW     *glfw = GT_GLFW_GET( gt );
   GTGLFW_RECT clip;
   uint16_t    stackBuffer[256];
   uint16_t   *characters;
   size_t      sourceLength = strlen( text );
   size_t      length;
   size_t      index;
   int64_t     position = left;
   uint32_t    glyphColor = ( uint32_t )color & 0xFFFFFF;

   size = IIF( size == 0, GT_GLFW_CELL_HEIGHT, size );
   width = IIF( width == 0, MAX( size / 2, 1 ), width );
   if( size <= 0 || width <= 0 || !gt_glfw_GetGfxClip( glfw, &clip ) )
      return;

   if( ( int64_t )top + size <= clip.top || top > clip.bottom || left > clip.right )
      return;

   characters = stackBuffer;
   if( sourceLength >= 256 )
      characters = ( uint16_t * )xgrabArray( sourceLength + 1, sizeof( uint16_t ) );
   length = utf8ToU16( text, sourceLength, characters, sourceLength + 1 );
   gt_glfw_super.Refresh( gt );

   for( index = 0; index < length && position <= clip.right; ++index, position += width )
   {
      if( characters[index] == '\r' || characters[index] == '\n' )
         break;
      if( position + width > clip.left )
         gt_glfw_DrawGfxGlyph( glfw, characters[index], top, ( int )position, size, width, glyphColor, &clip );
   }

   if( characters != stackBuffer )
      xfree( characters );
   glfw->canvasDirty = 1;
   glfw->presentPending = 1;
   if( glfw->gfxDepth == 0 )
      gt_glfw_InvalidateCanvas( glfw );
}

static void gt_glfw_Init( GT_BASE *gt, int stdinHandle, int stdoutHandle, int stderrHandle )
{
   GT_GLFW *glfw;

   if( !gt_glfw_Start() )
   {
      const char *description = IIF( gt_glfw_errorText[0], gt_glfw_errorText, "no error description" );

      fprintf( stderr, "xDev: GLFW initialization failed (%d): %s\n", gt_glfw_errorCode, description );
      quitRaise();
   }

   glfw = ( GT_GLFW * )xgrabz( sizeof( GT_GLFW ) );
   glfw->gt = gt;
   glfw->title = xstrdup( "xDev" );
   glfw->rows = GT_DEFAULT_ROWS;
   glfw->cols = GT_DEFAULT_COLS;
   glfw->canvasWidth = glfw->cols * GT_GLFW_CELL_WIDTH;
   glfw->canvasHeight = glfw->rows * GT_GLFW_CELL_HEIGHT;
   glfw->windowWidth = glfw->canvasWidth;
   glfw->windowHeight = glfw->canvasHeight;
   glfw->framebufferWidth = glfw->canvasWidth;
   glfw->framebufferHeight = glfw->canvasHeight;
   glfw->contentScaleX = 1.0f;
   glfw->contentScaleY = 1.0f;
   glfw->cursorRow = -1;
   glfw->cursorCol = -1;
   glfw->cursorStyle = SC_NONE;
   glfw->cursorBlinkRate = GT_CURSOR_BLINK;
   glfw->cursorTime = 0.0;
   glfw->cursorVisible = 1;
   glfw->mouseOn = 1;
   glfw->resizable = 1;
   glfw->resizeStep = 1;
   glfw->resizeMode = GT_RESIZEMODE_ROWS;
   glfw->gfxMode = GFX_MODE_SOLID;
   glfw->clipBottom = glfw->canvasHeight - 1;
   glfw->clipRight = glfw->canvasWidth - 1;
   glfw->clipOn = 1;
   glfw->canvasDirty = 1;
   glfw->presentPending = 1;
   memcpy( glfw->colors, gtDefaultColors, sizeof( glfw->colors ) );

   glfwDefaultWindowHints();
   glfwWindowHint( GLFW_CONTEXT_VERSION_MAJOR, 2 );
   glfwWindowHint( GLFW_CONTEXT_VERSION_MINOR, 1 );
   glfwWindowHint( GLFW_DOUBLEBUFFER, GLFW_TRUE );
   glfwWindowHint( GLFW_RESIZABLE, GLFW_TRUE );
   glfwWindowHint( GLFW_SCALE_TO_MONITOR, GLFW_TRUE );
#ifdef GLFW_SCALE_FRAMEBUFFER /* GLFW 3.4 */
   glfwWindowHint( GLFW_SCALE_FRAMEBUFFER, GLFW_TRUE );
#endif
   glfwWindowHint( GLFW_VISIBLE, GLFW_FALSE );
   glfw->window = glfwCreateWindow( glfw->windowWidth, glfw->windowHeight, glfw->title, NULL, NULL );
   if( !glfw->window )
   {
      gt_glfw_InitFailed( glfw, "cannot create the GLFW window or OpenGL 2.1 context" );
      return;
   }

   glfwSetWindowUserPointer( glfw->window, glfw );
   glfwSetInputMode( glfw->window, GLFW_LOCK_KEY_MODS, GLFW_TRUE );
   glfwMakeContextCurrent( glfw->window );
   glfwSwapInterval( 1 );
   if( glGetString( GL_VERSION ) == NULL )
   {
      gt_glfw_InitFailed( glfw, "the OpenGL context is unavailable" );
      return;
   }
   gt_glfw_UpdateMetrics( glfw );
   glfwGetWindowPos( glfw->window, &glfw->windowX, &glfw->windowY );
   gt_glfw_UpdateSizeLimits( glfw );
   gt_glfw_ResetWindowSize( glfw );
   if( !gt_glfw_CreateCanvas( glfw, glfw->rows, glfw->cols ) )
   {
      gt_glfw_InitFailed( glfw, "cannot create the RGB canvas and OpenGL texture" );
      return;
   }

   gt->driverData[gt_glfw_id] = glfw;
   gt_glfw_super.Init( gt, stdinHandle, stdoutHandle, stderrHandle );
   GTSELF_SETFLAG( gt, GT_COMPATBUFFER, 0 );
   GTSELF_RESIZE( gt, glfw->rows, glfw->cols );
   GTSELF_SETFLAG( gt, GT_REDRAWMAX, 1 );

   glfw->next = gt_glfw_windows;
   gt_glfw_windows = glfw;

   gt_glfw_RegisterWindowCallbacks( glfw );
   gt_glfw_CenterWindow( glfw );
   glfwShowWindow( glfw->window );
   gt_glfw_UpdateMetrics( glfw );
   /* Showing the window can change its actual size, for example when Windows starts it
      maximized or applies the monitor DPI.  Synchronize the character grid now; otherwise
      it stays at the creation size until the user resizes the window for the first time. */
   gt_glfw_ResizeFromWindow( glfw );
   glfwGetWindowPos( glfw->window, &glfw->windowX, &glfw->windowY );
   {
      double mouseX, mouseY;

      glfwGetCursorPos( glfw->window, &mouseX, &mouseY );
      gt_glfw_UpdateMousePosition( glfw, mouseX, mouseY, 0 );
   }
   glfw->cursorTime = glfwGetTime();
   GTSELF_SEMICOLD( gt );
   GTSELF_EXPOSEAREA( gt, 0, 0, glfw->rows - 1, glfw->cols - 1 );
   gt_glfw_Refresh( gt );
}

static void gt_glfw_Exit( GT_BASE *gt )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   if( glfw )
   {
      GT_GLFW **link = &gt_glfw_windows;

      while( *link && *link != glfw )
         link = &( *link )->next;
      if( *link )
         *link = glfw->next;

      if( glfw->window )
         gt_glfw_UnregisterWindowCallbacks( glfw );
      gt_glfw_DestroyCanvas( glfw );
#if OS_WINDOWS
      if( glfw->iconOwned && glfw->iconHandle )
         DestroyIcon( ( HICON )glfw->iconHandle );
#endif
      if( glfw->window )
         glfwDestroyWindow( glfw->window );
      xfree( glfw->title );
      gt->driverData[gt_glfw_id] = NULL;
      xfree( glfw );
      gt_glfw_Stop();
   }

   gt_glfw_super.Exit( gt );
}

static int gt_glfw_SetMode( GT_BASE *gt, int rows, int cols )
{
   GT_GLFW *glfw = GT_GLFW_GET( gt );

   if( !gt_glfw_SetWindowSize( glfw, rows, cols, 1, 1 ) )
      return 0;

   gt_glfw_Refresh( gt );

   return 1;
}

static const char *gt_glfw_Version( GT_BASE *gt, int type )
{
   UNUSED( gt );

   return IIF( type == 0, "GLFW", "xDev: GLFW" );
}

/* cells keep the 24-bit colors of DispOutAtExt() and DispBoxExt(), see gtCellColors() */
static int gt_glfw_TrueColor( GT_BASE *gt )
{
   UNUSED( gt );

   return 1;
}

static int gt_glfw_FuncInit( GT_FUNCS *funcs )
{
   funcs->Init             = gt_glfw_Init;
   funcs->Exit             = gt_glfw_Exit;
   funcs->SetMode          = gt_glfw_SetMode;
   funcs->Redraw           = gt_glfw_Redraw;
   funcs->Refresh          = gt_glfw_Refresh;
   funcs->Version          = gt_glfw_Version;
   funcs->Info             = gt_glfw_Info;
   funcs->Alert            = gt_glfw_Alert;
   funcs->ReadKey          = gt_glfw_ReadKey;
   funcs->TrueColor        = gt_glfw_TrueColor;
   funcs->MouseIsPresent   = gt_glfw_mouse_IsPresent;
   funcs->MouseGetPos      = gt_glfw_mouse_GetPos;
   funcs->MouseSetPos      = gt_glfw_mouse_SetPos;
   funcs->MouseButtonState = gt_glfw_mouse_ButtonState;
   funcs->MouseCountButton = gt_glfw_mouse_CountButton;
   funcs->MouseSetCursor   = gt_glfw_mouse_SetCursor;
   funcs->GfxPrimitive     = gt_glfw_gfPrimitive;
   funcs->GfxText          = gt_glfw_gfText;

   return 1;
}

static const GT_INIT gt_glfw_driverInit = { "GLFW", gt_glfw_FuncInit, &gt_glfw_super, &gt_glfw_id };

static void __attribute__( ( constructor ) ) gt_glfw_Register( void )
{
   gtRegister( &gt_glfw_driverInit );
}

/* REQUEST GTGLFW links the driver into the program */
FUNC( GTGLFW )
{
   UNUSED( ctx );
}
