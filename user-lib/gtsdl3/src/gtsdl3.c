/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev GTSDL3
 * File......: gtsdl3.c
 *
 */

#include "gtsdl3.h"
#include "xfont-9x18.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define GT_SDL3_KEY_QUEUE_SIZE 1024
#define GT_SDL3_CELL_WIDTH XFONT9X18_WIDTH
#define GT_SDL3_CELL_HEIGHT XFONT9X18_HEIGHT
#define GT_SDL3_ATLAS_COLS 32
#define GT_SDL3_GFX_TEXT_STACK 256
#define GT_SDL3_SUPER ( &gt_sdl3_super )
#define GT_SDL3_ID_PTR ( &gt_sdl3_id )
#define GT_SDL3_LOCAL( gt ) ( ( gt )->driverData[gt_sdl3_id] )
#define GT_SDL3_GET( gt ) ( ( GT_SDL3 * )GT_SDL3_LOCAL( gt ) )

/* ---------------------------------------------------------------------------------------------
   Structures
   --------------------------------------------------------------------------------------------- */

typedef struct
{
   SDL_Texture  *oldTarget;
   SDL_Rect      oldClip;
   SDL_BlendMode oldBlend;
   Uint8         oldRed;
   Uint8         oldGreen;
   Uint8         oldBlue;
   Uint8         oldAlpha;
   int           hadClip;
} GTSDL3_GFX_STATE;

typedef struct _GTSDL3
{
   GT_BASE         *gt;
   struct _GTSDL3  *next;
   SDL_Window      *window;
   void            *titleHandle;
   const char      *title;
   SDL_Surface     *icon;
   SDL_AudioStream *sound;
   int              audioOn;
   SDL_WindowID     windowID;
   SDL_Renderer    *renderer;
   SDL_Texture     *font;
   SDL_Texture     *screen;
   int              rows;
   int              cols;
   int              winWidth;
   int              winHgt;
   int              outWidth;
   int              outHgt;
   int              logWidth;
   int              logHgt;
   float            density;
   float            dispScal;
   float            scale;
   Uint8            colors[16][3];
   Uint32           fgColor;
   int              curRow;
   int              curCol;
   int              curStyle;
   int              blink;
   Uint64           curTime;
   int              curOn;
   int              mouseRow;
   int              mouseCol;
   int              mouseX;
   int              mouseY;
   Uint32           buttons;
   Uint64           btnTime[3];
   float            wheelX;
   float            wheelY;
   int              mouseOn;
   int              copyOn;
   int              selectOn;
   int              skipUp;
   int              clipTop;
   int              clipLeft;
   int              clipBtm;
   int              clipRgt;
   int              clipOn;
   int              gfxDepth;
   int              gfxOn;
   GTSDL3_GFX_STATE gfxState;
   int              selRow;
   int              selCol;
   int              endRow;
   int              endCol;
   int              canSize;
   int              sizeStep;
   int              altEnter;
   int              msgAlert;
   int              resized;
   int              newWidth;
   int              newHgt;
   int              pixelChg;
   int              scaleChg;
   int              drawing;
   SDL_AtomicInt    paint;
   int              close;
   int              keyQueue[GT_SDL3_KEY_QUEUE_SIZE];
   SDL_Scancode     keyScan[GT_SDL3_KEY_QUEUE_SIZE];
   uint8_t          keyRpt[GT_SDL3_KEY_QUEUE_SIZE];
   int              keyIn;
   int              keyOut;
   SDL_Scancode     textScan;
   int              textFlag;
   int              textRpt;
} GT_SDL3;

typedef struct
{
   SDL_AtomicInt done;
   char        **files;
   int           count;
   int           filter;
   char         *error;
} GTSDL3_FILEDIALOG_RESULT;

static int      gt_sdl3_id;
static GT_FUNCS gt_sdl3_super;
static GT_SDL3  *gt_sdl3_windows;
static int      gt_sdl3_pumpingEvents;

static void gt_sdl3_BeginGfx( GT_SDL3 *sdl, GTSDL3_GFX_STATE *state, int useClip );
static void gt_sdl3_EndGfx( GT_SDL3 *sdl, GTSDL3_GFX_STATE *state );
static void gt_sdl3_ResizeFromWindow( GT_SDL3 *sdl, int width, int height );

static GT_SDL3 *gt_sdl3_FindByWindowID( SDL_WindowID windowID )
{
   GT_SDL3 *sdl = gt_sdl3_windows;

   while( sdl && sdl->windowID != windowID )
      sdl = sdl->next;

   return sdl;
}

static void gt_sdl3_CreateFontTexture( GT_SDL3 *sdl )
{
   int                           atlasW = GT_SDL3_ATLAS_COLS * XFONT9X18_WIDTH;
   int                           atlasRow = ( XFONT9X18_GLYPH_COUNT + GT_SDL3_ATLAS_COLS - 1 ) / GT_SDL3_ATLAS_COLS;
   int                           atlasH = atlasRow * XFONT9X18_HEIGHT;
   const SDL_PixelFormatDetails *format = SDL_GetPixelFormatDetails( SDL_PIXELFORMAT_RGBA32 );
   Uint32                        opaque;
   Uint32                        clear;
   Uint32                       *pixels;
   SDL_Texture                  *texture;
   int                           glyph;

   opaque = SDL_MapRGBA( format, NULL, 255, 255, 255, 255 );
   clear = SDL_MapRGBA( format, NULL, 255, 255, 255, 0 );
   pixels = ( Uint32 * )xgrabzArray( ( size_t )atlasW * atlasH, sizeof( Uint32 ) );

   for( glyph = 0; glyph < XFONT9X18_GLYPH_COUNT; ++glyph )
   {
      int atlasX = ( glyph % GT_SDL3_ATLAS_COLS ) * XFONT9X18_WIDTH;
      int atlasY = ( glyph / GT_SDL3_ATLAS_COLS ) * XFONT9X18_HEIGHT;
      int y, x;

      for( y = 0; y < XFONT9X18_HEIGHT; ++y )
      {
         uint16_t bits = gtFont9x18Bitmaps[glyph][y];

         for( x = 0; x < XFONT9X18_WIDTH; ++x )
            pixels[( atlasY + y ) * atlasW + atlasX + x] = IIF( ( bits & ( 0x8000 >> x ) ) != 0, opaque, clear );
      }
   }

   texture = SDL_CreateTexture( sdl->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, atlasW, atlasH );
   SDL_UpdateTexture( texture, NULL, pixels, atlasW * ( int )sizeof( Uint32 ) );
   SDL_SetTextureBlendMode( texture, SDL_BLENDMODE_BLEND );
   SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );

   xfree( pixels );
   sdl->font = texture;
   sdl->fgColor = -1;
}

static SDL_Texture *gt_sdl3_CreateCanvas( GT_SDL3 *sdl, int rows, int cols )
{
   SDL_Texture *texture;
   const Uint8 *bg = sdl->colors[0];
   int          width = cols * GT_SDL3_CELL_WIDTH;
   int          height = rows * GT_SDL3_CELL_HEIGHT;

   texture = SDL_CreateTexture( sdl->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, width, height );
   SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );
   SDL_SetRenderTarget( sdl->renderer, texture );
   SDL_SetRenderDrawColor( sdl->renderer, bg[0], bg[1], bg[2], SDL_ALPHA_OPAQUE );
   SDL_RenderClear( sdl->renderer );
   SDL_SetRenderTarget( sdl->renderer, NULL );

   return texture;
}

static void gt_sdl3_UpdateMetrics( GT_SDL3 *sdl )
{
   int    winWidth, winHgt, outWidth, outHgt;
   int    logWidth, logHgt;
   float  density, dispScal;
   double widthVal, hgtVal;

   SDL_GetWindowSize( sdl->window, &winWidth, &winHgt );
   SDL_GetRenderOutputSize( sdl->renderer, &outWidth, &outHgt );
   density = SDL_GetWindowPixelDensity( sdl->window );
   dispScal = SDL_GetWindowDisplayScale( sdl->window );
   widthVal = outWidth / ( double )dispScal;
   hgtVal = outHgt / ( double )dispScal;
   logWidth = MAX( ( int )( widthVal + 0.5 ), 1 );
   logHgt = MAX( ( int )( hgtVal + 0.5 ), 1 );

   if( logWidth != sdl->logWidth || logHgt != sdl->logHgt )
   {
      SDL_Texture *target = SDL_GetRenderTarget( sdl->renderer );

      SDL_SetRenderTarget( sdl->renderer, NULL );
      SDL_SetRenderLogicalPresentation( sdl->renderer, logWidth, logHgt, SDL_LOGICAL_PRESENTATION_STRETCH );
      SDL_SetRenderTarget( sdl->renderer, target );
   }

   sdl->winWidth = winWidth;
   sdl->winHgt = winHgt;
   sdl->outWidth = outWidth;
   sdl->outHgt = outHgt;
   sdl->logWidth = logWidth;
   sdl->logHgt = logHgt;
   sdl->density = density;
   sdl->dispScal = dispScal;
   sdl->scale = dispScal / density;
}

static void gt_sdl3_DrawGlyph( GT_SDL3 *sdl, uint16_t code, int row, int col, int height, int width )
{
   int glyph = gtFindGlyph( code );

   if( glyph >= 0 )
   {
      SDL_FRect src = { ( float )( ( glyph % GT_SDL3_ATLAS_COLS ) * XFONT9X18_WIDTH ),
                        ( float )( ( glyph / GT_SDL3_ATLAS_COLS ) * XFONT9X18_HEIGHT ), XFONT9X18_WIDTH,
                        XFONT9X18_HEIGHT };
      SDL_FRect dst = { ( float )col, ( float )row, ( float )width, ( float )height };

      /* a larger glyph takes whole multiples of the bitmap, centred in its cell, so every stroke keeps
         the same width */
      if( width >= XFONT9X18_WIDTH )
      {
         dst.w = ( float )( width / XFONT9X18_WIDTH * XFONT9X18_WIDTH );
         dst.x += ( float )( ( width - ( int )dst.w ) / 2 );
      }
      if( height >= XFONT9X18_HEIGHT )
      {
         dst.h = ( float )( height / XFONT9X18_HEIGHT * XFONT9X18_HEIGHT );
         dst.y += ( float )( ( height - ( int )dst.h ) / 2 );
      }

      SDL_RenderTexture( sdl->renderer, sdl->font, &src, &dst );
   }
}

/* GtSetGlyph(): the picture of a character over its cell, which is already filled with the background;
   a pixel that the picture covers in part takes a mix of the two colors */
static void gt_sdl3_DrawPicture( GT_SDL3 *sdl, const GT_GLYPH *picture, int top, int left, const Uint8 fore[3], const Uint8 back[3] )
{
   int x, y;

   for( y = 0; y < GT_SDL3_CELL_HEIGHT; ++y )
   {
      for( x = 0; x < GT_SDL3_CELL_WIDTH; ++x )
      {
         int alpha = gtGlyphAlpha( picture, x, y, GT_SDL3_CELL_WIDTH, GT_SDL3_CELL_HEIGHT ), rest = 255 - alpha;

         if( alpha )
         {
            SDL_FRect pixel = { ( float )( left + x ), ( float )( top + y ), 1, 1 };

            SDL_SetRenderDrawColor( sdl->renderer, ( Uint8 )( ( fore[0] * alpha + back[0] * rest ) / 255 ),
                                    ( Uint8 )( ( fore[1] * alpha + back[1] * rest ) / 255 ),
                                    ( Uint8 )( ( fore[2] * alpha + back[2] * rest ) / 255 ), SDL_ALPHA_OPAQUE );
            SDL_RenderFillRect( sdl->renderer, &pixel );
         }
      }
   }
}

static int gt_sdl3_UpdateCursor( GT_SDL3 *sdl, int syncPos )
{
   int    row, col, style;
   Uint64 now = SDL_GetTicks();

   GTSELF_GETSCRCURSOR( sdl->gt, &row, &col, &style );

   if( row < 0 || col < 0 || row >= sdl->rows || col >= sdl->cols || style < SC_NONE || style > SC_SPECIAL2 )
      style = SC_NONE;

   /* Keep the last visible position during consecutive automatic Flush()
      calls. ReadKey() synchronizes the final position after the application
      finishes its screen updates, like an asynchronous native caret. */
   if( ( syncPos || style == SC_NONE ) && ( row != sdl->curRow || col != sdl->curCol || style != sdl->curStyle ) )
   {
      sdl->curRow = row;
      sdl->curCol = col;
      sdl->curStyle = style;
      sdl->curOn = style != SC_NONE;
      sdl->curTime = now;
      return 1;
   }

   if( style == SC_NONE )
      return 0;

   if( sdl->blink == 0 )
   {
      if( !sdl->curOn )
      {
         sdl->curOn = 1;
         return 1;
      }
   }
   else
   {
      Uint64 interval = ( Uint64 )sdl->blink;
      Uint64 elapsed = now - sdl->curTime;

      if( elapsed >= interval )
      {
         Uint64 steps = elapsed / interval;

         sdl->curTime += steps * interval;

         if( ( steps & 1 ) != 0 )
         {
            sdl->curOn = !sdl->curOn;
            return 1;
         }
      }
   }

   return 0;
}

static void gt_sdl3_DrawCursor( GT_SDL3 *sdl )
{
   int y, height;

   if( !sdl->curOn || sdl->curStyle == SC_NONE )
      return;

   switch( sdl->curStyle )
   {
      case SC_NORMAL:
         height = 2;
         y = GT_SDL3_CELL_HEIGHT - 3;
         break;
      case SC_INSERT:
         height = ( GT_SDL3_CELL_HEIGHT - 2 ) >> 1;
         y = GT_SDL3_CELL_HEIGHT - height - 1;
         break;
      case SC_SPECIAL1:
         height = GT_SDL3_CELL_HEIGHT - 2;
         y = 1;
         break;
      case SC_SPECIAL2:
         height = ( GT_SDL3_CELL_HEIGHT - 2 ) >> 1;
         y = 1;
         break;
      default: return;
   }

   {
      int       color;
      uint8_t   attr;
      uint16_t  ch;
      uint32_t  fore, back;
      SDL_FRect rect = { ( float )( sdl->curCol * GT_SDL3_CELL_WIDTH ),
                         ( float )( sdl->curRow * GT_SDL3_CELL_HEIGHT + y ), GT_SDL3_CELL_WIDTH, ( float )height };

      if( !GTSELF_GETSCRCHAR( sdl->gt, sdl->curRow, sdl->curCol, &color, &attr, &ch ) )
         return;

      gtCellColors( sdl->gt, sdl->colors, sdl->curRow, sdl->curCol, color, &fore, &back );
      SDL_SetRenderDrawColor( sdl->renderer, ( Uint8 )( fore >> 16 ), ( Uint8 )( fore >> 8 ), ( Uint8 )fore, SDL_ALPHA_OPAQUE );
      SDL_RenderFillRect( sdl->renderer, &rect );
   }
}

static void gt_sdl3_DrawSelection( GT_SDL3 *sdl )
{
   int           left = MIN( sdl->selCol, sdl->endCol );
   int           top = MIN( sdl->selRow, sdl->endRow );
   int           right = MAX( sdl->selCol, sdl->endCol );
   int           bottom = MAX( sdl->selRow, sdl->endRow );
   SDL_BlendMode oldBlend = SDL_BLENDMODE_NONE;
   SDL_FRect     rect = { ( float )( left * GT_SDL3_CELL_WIDTH ), ( float )( top * GT_SDL3_CELL_HEIGHT ),
                          ( float )( ( right - left + 1 ) * GT_SDL3_CELL_WIDTH ),
                          ( float )( ( bottom - top + 1 ) * GT_SDL3_CELL_HEIGHT ) };

   SDL_GetRenderDrawBlendMode( sdl->renderer, &oldBlend );
   SDL_SetRenderDrawBlendMode( sdl->renderer, SDL_BLENDMODE_BLEND );
   SDL_SetRenderDrawColor( sdl->renderer, 64, 128, 255, 112 );
   SDL_RenderFillRect( sdl->renderer, &rect );
   SDL_SetRenderDrawBlendMode( sdl->renderer, oldBlend );
}

/* clears the window with the SetColorExt() background, otherwise the background of the SetColor()
   standard colour, so the area outside the grid is the margin of a terminal */
static void gt_sdl3_FillEdges( GT_SDL3 *sdl )
{
   uint32_t     back = sdl->gt->background;
   const Uint8 *bg = sdl->colors[( sdl->gt->colors[0] >> 4 ) & 0x0F];
   Uint8        red = bg[0], green = bg[1], blue = bg[2];

   if( back != GT_RGB_DEFAULT )
   {
      red = ( Uint8 )( back >> 16 );
      green = ( Uint8 )( back >> 8 );
      blue = ( Uint8 )back;
   }
   SDL_SetRenderDrawColor( sdl->renderer, red, green, blue, SDL_ALPHA_OPAQUE );
   SDL_RenderClear( sdl->renderer );
}

static void gt_sdl3_InvalidateCanvas( GT_SDL3 *sdl )
{
   SDL_Texture *oldTarget;
   float        width = ( float )( sdl->cols * GT_SDL3_CELL_WIDTH );
   float        height = ( float )( sdl->rows * GT_SDL3_CELL_HEIGHT );
   SDL_FRect    rect = { 0.0f, 0.0f, width, height };

   if( sdl->drawing )
      return;

   sdl->drawing = 1;
   gt_sdl3_UpdateMetrics( sdl );
   SDL_SetAtomicInt( &sdl->paint, 0 );
   oldTarget = SDL_GetRenderTarget( sdl->renderer );
   SDL_SetRenderTarget( sdl->renderer, NULL );
   gt_sdl3_FillEdges( sdl );

   /* Logical presentation maps display-scaled content to physical output;
      the grid remains 8x16 and NEAREST keeps bitmap glyph edges sharp. */
   SDL_RenderTexture( sdl->renderer, sdl->screen, NULL, &rect );

   if( sdl->selectOn )
      gt_sdl3_DrawSelection( sdl );
   else
      gt_sdl3_DrawCursor( sdl );

   SDL_RenderPresent( sdl->renderer );
   SDL_SetRenderTarget( sdl->renderer, oldTarget );
   sdl->drawing = 0;
}

static bool SDLCALL gt_sdl3_EventWatch( void *cargo, SDL_Event *event )
{
   GT_SDL3 *sdl = ( GT_SDL3 * )cargo;
   Uint32  type = event->type;
   int     paint = type == SDL_EVENT_WINDOW_EXPOSED || type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
   int     resized = type == SDL_EVENT_WINDOW_RESIZED;

   if( type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED )
      paint = 1;
   if( ( !paint && !resized ) || event->window.windowID != sdl->windowID )
      return true;

   if( paint )
   {
      SDL_SetAtomicInt( &sdl->paint, 1 );

      /* Keep live resizing responsive, but never render from a foreign
         event-producing thread. */
      if( type == SDL_EVENT_WINDOW_EXPOSED && SDL_IsMainThread() )
         gt_sdl3_InvalidateCanvas( sdl );
   }
   else if( sdl->gt->resizeBlock && SDL_IsMainThread() )
   {
      int sizeStep = sdl->sizeStep;

      sdl->sizeStep = 0;
      gt_sdl3_ResizeFromWindow( sdl, event->window.data1, event->window.data2 );
      sdl->sizeStep = sizeStep;
      gt_sdl3_InvalidateCanvas( sdl );
   }

   return true;
}

static void gt_sdl3_AddKeyEvent( GT_SDL3 *sdl, int key, SDL_Scancode scancode, int repeat )
{
   int next = ( sdl->keyIn + 1 ) % GT_SDL3_KEY_QUEUE_SIZE;

   if( sdl->keyIn != sdl->keyOut )
   {
      int last = IIF( sdl->keyIn == 0, GT_SDL3_KEY_QUEUE_SIZE - 1, sdl->keyIn - 1 );

      if( key == K_RESIZE && sdl->keyQueue[last] == K_RESIZE )
         return;

      if( INKEY_ISMOUSEPOS( key ) && INKEY_ISMOUSEPOS( sdl->keyQueue[last] ) )
      {
         sdl->keyQueue[last] = key;
         sdl->keyScan[last] = scancode;
         sdl->keyRpt[last] = IIF( repeat, 1, 0 );
         return;
      }
   }

   if( next != sdl->keyOut )
   {
      sdl->keyQueue[sdl->keyIn] = key;
      sdl->keyScan[sdl->keyIn] = scancode;
      sdl->keyRpt[sdl->keyIn] = IIF( repeat, 1, 0 );
      sdl->keyIn = next;
   }
}

static void gt_sdl3_AddKey( GT_SDL3 *sdl, int key )
{
   gt_sdl3_AddKeyEvent( sdl, key, SDL_SCANCODE_UNKNOWN, 0 );
}

static void gt_sdl3_DiscardKeyRepeats( GT_SDL3 *sdl, SDL_Scancode scancode )
{
   int read = sdl->keyOut;
   int write = sdl->keyOut;

   while( read != sdl->keyIn )
   {
      int next = ( read + 1 ) % GT_SDL3_KEY_QUEUE_SIZE;

      if( !sdl->keyRpt[read] || ( scancode != SDL_SCANCODE_UNKNOWN && sdl->keyScan[read] != scancode ) )
      {
         if( write != read )
         {
            sdl->keyQueue[write] = sdl->keyQueue[read];
            sdl->keyScan[write] = sdl->keyScan[read];
            sdl->keyRpt[write] = sdl->keyRpt[read];
         }

         write = ( write + 1 ) % GT_SDL3_KEY_QUEUE_SIZE;
      }

      read = next;
   }

   sdl->keyIn = write;
}

static int gt_sdl3_KeyFlags( SDL_Keymod mod, SDL_Scancode scancode )
{
   int flags = 0;

   if( ( mod & SDL_KMOD_SHIFT ) != 0 )
      flags |= KF_SHIFT;
   if( ( mod & SDL_KMOD_CTRL ) != 0 )
      flags |= KF_CTRL;
   if( ( mod & SDL_KMOD_ALT ) != 0 )
      flags |= KF_ALT;
   if( scancode >= SDL_SCANCODE_KP_DIVIDE && scancode <= SDL_SCANCODE_KP_PERIOD )
      flags |= KF_KEYPAD;
   if( scancode == SDL_SCANCODE_KP_COMMA )
      flags |= KF_KEYPAD;

   return flags;
}

static int gt_sdl3_KbdShifts( void )
{
   SDL_Keymod mod = SDL_GetModState();
   int        shifts = 0;

   if( ( mod & SDL_KMOD_SHIFT ) != 0 )
      shifts |= GT_KBD_SHIFT;
   if( ( mod & SDL_KMOD_CTRL ) != 0 )
      shifts |= GT_KBD_CTRL;
   if( ( mod & SDL_KMOD_ALT ) != 0 )
      shifts |= GT_KBD_ALT;
   if( ( mod & SDL_KMOD_LSHIFT ) != 0 )
      shifts |= GT_KBD_LSHIFT;
   if( ( mod & SDL_KMOD_RSHIFT ) != 0 )
      shifts |= GT_KBD_RSHIFT;
   if( ( mod & SDL_KMOD_LCTRL ) != 0 )
      shifts |= GT_KBD_LCTRL;
   if( ( mod & SDL_KMOD_RCTRL ) != 0 )
      shifts |= GT_KBD_RCTRL;
   if( ( mod & SDL_KMOD_LALT ) != 0 )
      shifts |= GT_KBD_LALT;
   if( ( mod & SDL_KMOD_RALT ) != 0 )
      shifts |= GT_KBD_RALT;
   if( ( mod & SDL_KMOD_LGUI ) != 0 )
      shifts |= GT_KBD_LWIN;
   if( ( mod & SDL_KMOD_RGUI ) != 0 )
      shifts |= GT_KBD_RWIN;
   if( ( mod & SDL_KMOD_SCROLL ) != 0 )
      shifts |= GT_KBD_SCROLOCK;
   if( ( mod & SDL_KMOD_NUM ) != 0 )
      shifts |= GT_KBD_NUMLOCK;
   if( ( mod & SDL_KMOD_CAPS ) != 0 )
      shifts |= GT_KBD_CAPSLOCK;

   return shifts;
}

static int gt_sdl3_KeypadKey( SDL_Scancode scancode, SDL_Keymod mod, int *isText )
{
   int ch, key;

   switch( scancode )
   {
      case SDL_SCANCODE_KP_DIVIDE: *isText = 1; return '/';
      case SDL_SCANCODE_KP_MULTIPLY: *isText = 1; return '*';
      case SDL_SCANCODE_KP_MINUS: *isText = 1; return '-';
      case SDL_SCANCODE_KP_PLUS: *isText = 1; return '+';
      case SDL_SCANCODE_KP_COMMA: *isText = 1; return ',';
      case SDL_SCANCODE_KP_1:
         ch = '1';
         key = KX_END;
         break;
      case SDL_SCANCODE_KP_2:
         ch = '2';
         key = KX_DOWN;
         break;
      case SDL_SCANCODE_KP_3:
         ch = '3';
         key = KX_PGDN;
         break;
      case SDL_SCANCODE_KP_4:
         ch = '4';
         key = KX_LEFT;
         break;
      case SDL_SCANCODE_KP_5:
         ch = '5';
         key = KX_CENTER;
         break;
      case SDL_SCANCODE_KP_6:
         ch = '6';
         key = KX_RIGHT;
         break;
      case SDL_SCANCODE_KP_7:
         ch = '7';
         key = KX_HOME;
         break;
      case SDL_SCANCODE_KP_8:
         ch = '8';
         key = KX_UP;
         break;
      case SDL_SCANCODE_KP_9:
         ch = '9';
         key = KX_PGUP;
         break;
      case SDL_SCANCODE_KP_0:
         ch = '0';
         key = KX_INS;
         break;
      case SDL_SCANCODE_KP_PERIOD:
         ch = '.';
         key = KX_DEL;
         break;
      default: return 0;
   }

   if( ( mod & SDL_KMOD_NUM ) != 0 )
   {
      *isText = 1;
      return ch;
   }

   return key;
}

static int gt_sdl3_SpecialKey( SDL_Scancode scancode )
{
   switch( scancode )
   {
      case SDL_SCANCODE_ESCAPE: return KX_ESC;
      case SDL_SCANCODE_RETURN:
      case SDL_SCANCODE_KP_ENTER: return KX_ENTER;
      case SDL_SCANCODE_BACKSPACE: return KX_BS;
      case SDL_SCANCODE_TAB: return KX_TAB;
      case SDL_SCANCODE_UP: return KX_UP;
      case SDL_SCANCODE_DOWN: return KX_DOWN;
      case SDL_SCANCODE_LEFT: return KX_LEFT;
      case SDL_SCANCODE_RIGHT: return KX_RIGHT;
      case SDL_SCANCODE_HOME: return KX_HOME;
      case SDL_SCANCODE_END: return KX_END;
      case SDL_SCANCODE_PAGEUP: return KX_PGUP;
      case SDL_SCANCODE_PAGEDOWN: return KX_PGDN;
      case SDL_SCANCODE_INSERT: return KX_INS;
      case SDL_SCANCODE_DELETE: return KX_DEL;
      case SDL_SCANCODE_F1: return KX_F1;
      case SDL_SCANCODE_F2: return KX_F2;
      case SDL_SCANCODE_F3: return KX_F3;
      case SDL_SCANCODE_F4: return KX_F4;
      case SDL_SCANCODE_F5: return KX_F5;
      case SDL_SCANCODE_F6: return KX_F6;
      case SDL_SCANCODE_F7: return KX_F7;
      case SDL_SCANCODE_F8: return KX_F8;
      case SDL_SCANCODE_F9: return KX_F9;
      case SDL_SCANCODE_F10: return KX_F10;
      case SDL_SCANCODE_F11: return KX_F11;
      case SDL_SCANCODE_F12: return KX_F12;
      default: return 0;
   }
}

static Uint32 gt_sdl3_MouseButtonMask( int button )
{
   return IIF( button >= MBUTTON_LEFT && button <= MBUTTON_MIDDLE, ( Uint32 )1 << button, 0 );
}

static int gt_sdl3_MouseButtonIndex( Uint8 button )
{
   switch( button )
   {
      case SDL_BUTTON_LEFT: return MBUTTON_LEFT;
      case SDL_BUTTON_RIGHT: return MBUTTON_RIGHT;
      case SDL_BUTTON_MIDDLE: return MBUTTON_MIDDLE;
      default: return -1;
   }
}

static void gt_sdl3_SetMousePos( GT_SDL3 *sdl, int row, int col )
{
   sdl->mouseRow = row;
   sdl->mouseCol = col;
}

/* Puts the UTF-8 text on the clipboard; returns whether it was put. */
static int gt_sdl3_SetClipboard( const char *text, size_t length )
{
   char *copy;
   int   done;

   if( !text )
      return 0;

   copy = ( char * )xgrab( length + 1 );
   memcpy( copy, text, length );
   copy[length] = '\0';
   done = SDL_SetClipboardText( copy );
   xfree( copy );

   return done;
}

/* Puts the clipboard text into item, an empty string without text; returns whether text was read. */
static int gt_sdl3_GetClipboard( ITEM *item )
{
   char *text = SDL_GetClipboardText();
   int   read = text && *text;

   ItemPutStrUTF8( item, IIF( text, text, "" ) );
   SDL_free( text );

   return read;
}

static void gt_sdl3_UpdateMousePosition( GT_SDL3 *sdl, float x, float y, int addEvent )
{
   int mouseX = ( int )x;
   int mouseY = ( int )y;
   int col = mouseX / GT_SDL3_CELL_WIDTH;
   int row = mouseY / GT_SDL3_CELL_HEIGHT;
   int pixelChg = mouseX != sdl->mouseX || mouseY != sdl->mouseY;

   sdl->mouseX = mouseX;
   sdl->mouseY = mouseY;
   col = MAX( 0, MIN( col, sdl->cols - 1 ) );
   row = MAX( 0, MIN( row, sdl->rows - 1 ) );

   gt_sdl3_SetMousePos( sdl, row, col );
   /* Keep terminal coordinates cell-based, but wake pixel consumers for
      every logical-pixel change. Consecutive MPOS events are coalesced by
      gt_sdl3_AddKeyEvent(). */
   if( addEvent && pixelChg )
      gt_sdl3_AddKey( sdl, INKEY_NEW_MPOS( col, row ) );
}

static int gt_sdl3_MouseButtonKey( int button, int down, int dblClick )
{
   switch( button )
   {
      case MBUTTON_LEFT:
         if( !down )
            return K_LBUTTONUP;

         return IIF( dblClick, K_LDBLCLK, K_LBUTTONDOWN );

      case MBUTTON_RIGHT:
         if( !down )
            return K_RBUTTONUP;

         return IIF( dblClick, K_RDBLCLK, K_RBUTTONDOWN );

      case MBUTTON_MIDDLE:
         if( !down )
            return K_MBUTTONUP;

         return IIF( dblClick, K_MDBLCLK, K_MBUTTONDOWN );
   }

   return 0;
}

static void gt_sdl3_AddWheelEvents( GT_SDL3 *sdl, const SDL_MouseWheelEvent *wheel )
{
   float x = wheel->x;
   float y = wheel->y;
   int   flags = gt_sdl3_KeyFlags( SDL_GetModState(), SDL_SCANCODE_UNKNOWN );

   if( wheel->direction == SDL_MOUSEWHEEL_FLIPPED )
   {
      x = -x;
      y = -y;
   }

   sdl->wheelX += x;
   sdl->wheelY += y;

   while( sdl->wheelY >= 1.0f )
   {
      gt_sdl3_AddKey( sdl, INKEY_NEW_MKEY( K_MWFORWARD, flags ) );
      sdl->wheelY -= 1.0f;
   }

   while( sdl->wheelY <= -1.0f )
   {
      gt_sdl3_AddKey( sdl, INKEY_NEW_MKEY( K_MWBACKWARD, flags ) );
      sdl->wheelY += 1.0f;
   }

   while( sdl->wheelX >= 1.0f )
   {
      gt_sdl3_AddKey( sdl, INKEY_NEW_MKEY( K_MWRIGHT, flags ) );
      sdl->wheelX -= 1.0f;
   }

   while( sdl->wheelX <= -1.0f )
   {
      gt_sdl3_AddKey( sdl, INKEY_NEW_MKEY( K_MWLEFT, flags ) );
      sdl->wheelX += 1.0f;
   }
}

static void gt_sdl3_UpdateSelection( GT_SDL3 *sdl )
{
   if( sdl->selectOn && ( sdl->endRow != sdl->mouseRow || sdl->endCol != sdl->mouseCol ) )
   {
      sdl->endRow = sdl->mouseRow;
      sdl->endCol = sdl->mouseCol;
      SDL_SetAtomicInt( &sdl->paint, 1 );
   }
}

static void gt_sdl3_ClearSelection( GT_SDL3 *sdl, int skipUp )
{
   if( sdl->selectOn )
   {
      sdl->selectOn = 0;
      sdl->skipUp = skipUp;
      sdl->buttons &= ~gt_sdl3_MouseButtonMask( MBUTTON_LEFT );
      sdl->btnTime[MBUTTON_LEFT] = 0;
      SDL_CaptureMouse( false );
      SDL_SetAtomicInt( &sdl->paint, 1 );
   }
}

static void gt_sdl3_CopySelection( GT_SDL3 *sdl )
{
   int         left = MIN( sdl->selCol, sdl->endCol );
   int         top = MIN( sdl->selRow, sdl->endRow );
   int         right = MAX( sdl->selCol, sdl->endCol );
   int         bottom = MAX( sdl->selRow, sdl->endRow );
   size_t      rowCount = ( size_t )( bottom - top + 1 );
   size_t      colCount = ( size_t )( right - left + 1 );
   const char *eol = IIF( OS_WINDOWS, "\r\n", "\n" );
   size_t      eolLen = IIF( rowCount > 1, ( size_t )SDL_strlen( eol ), 0 );
   size_t      rowSize;
   size_t      bufSize;
   size_t      length = 0;
   char       *buffer;
   int         row;

   rowSize = colCount * 3 + eolLen;
   bufSize = rowCount * rowSize;
   buffer = ( char * )xgrab( bufSize + 1 );

   for( row = top; row <= bottom; ++row )
   {
      int col;

      for( col = left; col <= right; ++col )
      {
         int      color;
         uint8_t  attr;
         uint16_t ch;

         GTSELF_GETSCRCHAR( sdl->gt, row, col, &color, &attr, &ch );
         length += utf8Encode( buffer + length, ch );
      }

      if( eolLen > 0 )
      {
         SDL_memcpy( buffer + length, eol, eolLen );
         length += eolLen;
      }
   }

   buffer[length] = '\0';

   gt_sdl3_SetClipboard( buffer, length );
   SDL_SetPrimarySelectionText( buffer );
   xfree( buffer );
}

static void gt_sdl3_ToPixel( GT_SDL3 *sdl, int logWidth, int logHgt, int *width, int *height )
{
   *width = ( int )SDL_ceil( logWidth * ( double )sdl->scale );
   *height = ( int )SDL_ceil( logHgt * ( double )sdl->scale );
}

static void gt_sdl3_ResetWindowSize( GT_SDL3 *sdl, int rows, int cols )
{
   int width, height;

   gt_sdl3_ToPixel( sdl, cols * GT_SDL3_CELL_WIDTH, rows * GT_SDL3_CELL_HEIGHT, &width, &height );

   if( width != sdl->winWidth || height != sdl->winHgt )
   {
      SDL_SetWindowSize( sdl->window, width, height );
      SDL_SyncWindow( sdl->window );
   }

   gt_sdl3_UpdateMetrics( sdl );
}

static void gt_sdl3_UpdateSizeLimits( GT_SDL3 *sdl )
{
   int width, height;

   gt_sdl3_ToPixel( sdl, GT_SDL3_CELL_WIDTH, GT_SDL3_CELL_HEIGHT, &width, &height );
   SDL_SetWindowMinimumSize( sdl->window, width, height );
}

static void gt_sdl3_SetWindowSize( GT_SDL3 *sdl, int rows, int cols, int sizeWin )
{
   if( sizeWin )
      gt_sdl3_ResetWindowSize( sdl, rows, cols );
   if( rows == sdl->rows && cols == sdl->cols )
      return;

   SDL_DestroyTexture( sdl->screen );
   sdl->screen = gt_sdl3_CreateCanvas( sdl, rows, cols );
   GTSELF_RESIZE( sdl->gt, rows, cols );

   sdl->rows = rows;
   sdl->cols = cols;
   sdl->clipTop = 0;
   sdl->clipLeft = 0;
   sdl->clipBtm = rows * GT_SDL3_CELL_HEIGHT - 1;
   sdl->clipRgt = cols * GT_SDL3_CELL_WIDTH - 1;
   sdl->clipOn = 1;
   gt_sdl3_SetMousePos( sdl, MIN( sdl->mouseRow, rows - 1 ), MIN( sdl->mouseCol, cols - 1 ) );

   if( sdl->selectOn )
   {
      sdl->selRow = MIN( sdl->selRow, rows - 1 );
      sdl->selCol = MIN( sdl->selCol, cols - 1 );
      sdl->endRow = MIN( sdl->endRow, rows - 1 );
      sdl->endCol = MIN( sdl->endCol, cols - 1 );
   }

   sdl->resized = 1;
   GTSELF_EXPOSEAREA( sdl->gt, 0, 0, rows - 1, cols - 1 );
}

static void gt_sdl3_ResizeFromWindow( GT_SDL3 *sdl, int width, int height )
{
   SDL_WindowFlags winFlags;
   int             rows;
   int             cols;
   int             changed;

   if( width <= 0 || height <= 0 )
      return;

   SDL_SetAtomicInt( &sdl->paint, 1 );
   gt_sdl3_UpdateMetrics( sdl );
   rows = MAX( sdl->logHgt / GT_SDL3_CELL_HEIGHT, 1 );
   cols = MAX( sdl->logWidth / GT_SDL3_CELL_WIDTH, 1 );
   changed = rows != sdl->rows || cols != sdl->cols;

   if( changed )
   {
      gt_sdl3_SetWindowSize( sdl, rows, cols, 0 );
      gt_sdl3_AddKey( sdl, K_RESIZE );
      gtResizeNotify( sdl->gt );
   }

   winFlags = SDL_GetWindowFlags( sdl->window );

   if( sdl->sizeStep && ( winFlags & ( SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED ) ) == 0 )
      gt_sdl3_ResetWindowSize( sdl, sdl->rows, sdl->cols );
}

static void gt_sdl3_DisplayScaleChanged( GT_SDL3 *sdl )
{
   gt_sdl3_UpdateMetrics( sdl );
   gt_sdl3_UpdateSizeLimits( sdl );
   gt_sdl3_ResetWindowSize( sdl, sdl->rows, sdl->cols );
   SDL_SetAtomicInt( &sdl->paint, 1 );
}

static void gt_sdl3_CloseRequest( GT_SDL3 *sdl )
{
   switch( sdl->close )
   {
      case 0: quitRaise(); break;
      case 1: gt_sdl3_AddKey( sdl, K_CLOSE ); break;
      case 2: break;
   }
}

static SDL_WindowID gt_sdl3_EventWindowID( const SDL_Event *event )
{
   switch( event->type )
   {
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      case SDL_EVENT_WINDOW_EXPOSED:
      case SDL_EVENT_WINDOW_RESIZED:
      case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
      case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
      case SDL_EVENT_WINDOW_FOCUS_LOST:
      case SDL_EVENT_WINDOW_FOCUS_GAINED:
      case SDL_EVENT_WINDOW_MOUSE_LEAVE: return event->window.windowID;

      case SDL_EVENT_KEY_DOWN:
      case SDL_EVENT_KEY_UP: return event->key.windowID;

      case SDL_EVENT_TEXT_INPUT: return event->text.windowID;

      case SDL_EVENT_MOUSE_MOTION: return event->motion.windowID;

      case SDL_EVENT_MOUSE_BUTTON_DOWN:
      case SDL_EVENT_MOUSE_BUTTON_UP: return event->button.windowID;

      case SDL_EVENT_MOUSE_WHEEL: return event->wheel.windowID;
   }

   return 0;
}

static void gt_sdl3_DispatchEvent( GT_SDL3 *sdl, SDL_Event *event )
{
   int mouseUsed = sdl->mouseOn || sdl->copyOn || sdl->selectOn || sdl->skipUp;

   if( event->type == SDL_EVENT_WINDOW_CLOSE_REQUESTED )
      gt_sdl3_CloseRequest( sdl );
   else if( event->type == SDL_EVENT_WINDOW_EXPOSED )
      SDL_SetAtomicInt( &sdl->paint, 1 );
   else if( event->type == SDL_EVENT_WINDOW_RESIZED )
   {
      sdl->newWidth = event->window.data1;
      sdl->newHgt = event->window.data2;
   }
   else if( event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED )
   {
      sdl->outWidth = event->window.data1;
      sdl->outHgt = event->window.data2;
      sdl->pixelChg = 1;
      SDL_SetAtomicInt( &sdl->paint, 1 );
   }
   else if( event->type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED )
   {
      sdl->scaleChg = 1;
      SDL_SetAtomicInt( &sdl->paint, 1 );
   }
   else if( event->type == SDL_EVENT_WINDOW_MOUSE_LEAVE && sdl->mouseOn )
      gt_sdl3_AddKey( sdl, K_NCMOUSEMOVE );
   else if( event->type == SDL_EVENT_MOUSE_MOTION && ( sdl->mouseOn || sdl->selectOn ) )
   {
      SDL_ConvertEventToRenderCoordinates( sdl->renderer, event );
      gt_sdl3_UpdateMousePosition( sdl, event->motion.x, event->motion.y, sdl->mouseOn && !sdl->selectOn );
      gt_sdl3_UpdateSelection( sdl );
   }
   else if( ( event->type == SDL_EVENT_MOUSE_BUTTON_DOWN || event->type == SDL_EVENT_MOUSE_BUTTON_UP ) && mouseUsed )
   {
      int        button = gt_sdl3_MouseButtonIndex( event->button.button );
      int        down = event->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
      SDL_Keymod mods = SDL_GetModState();
      int        selStart = 0;
      int        moveEvent;
      int        dblClick = 0;
      Uint32     mask;
      int        key;

      if( down && button == MBUTTON_LEFT && sdl->copyOn && !sdl->selectOn )
         selStart = ( mods & SDL_KMOD_SHIFT ) != 0;
      moveEvent = sdl->mouseOn && !sdl->selectOn && !selStart;
      SDL_ConvertEventToRenderCoordinates( sdl->renderer, event );
      gt_sdl3_UpdateMousePosition( sdl, event->button.x, event->button.y, moveEvent );

      if( button == MBUTTON_LEFT )
      {
         if( down )
         {
            sdl->skipUp = 0;

            if( selStart )
            {
               sdl->selectOn = 1;
               sdl->selRow = sdl->endRow = sdl->mouseRow;
               sdl->selCol = sdl->endCol = sdl->mouseCol;
               sdl->buttons &= ~gt_sdl3_MouseButtonMask( MBUTTON_LEFT );
               sdl->btnTime[MBUTTON_LEFT] = 0;
               SDL_CaptureMouse( true );
               SDL_SetAtomicInt( &sdl->paint, 1 );
               return;
            }
         }
         else if( sdl->selectOn )
         {
            gt_sdl3_CopySelection( sdl );
            sdl->selectOn = 0;
            sdl->buttons &= ~gt_sdl3_MouseButtonMask( MBUTTON_LEFT );
            sdl->btnTime[MBUTTON_LEFT] = 0;
            SDL_CaptureMouse( false );
            SDL_SetAtomicInt( &sdl->paint, 1 );
            return;
         }
         else if( sdl->skipUp )
         {
            sdl->skipUp = 0;
            return;
         }
      }

      if( button < 0 || !sdl->mouseOn )
         return;

      mask = gt_sdl3_MouseButtonMask( button );

      if( down )
      {
         Uint64 now = SDL_NS_TO_MS( event->button.timestamp );
         int    speed = GTSELF_MOUSEGETDOUBLECLICKSPEED( sdl->gt );

         dblClick = sdl->btnTime[button] != 0 && now - sdl->btnTime[button] <= ( Uint64 )speed;
         sdl->btnTime[button] = now;
         sdl->buttons |= mask;
      }
      else
         sdl->buttons &= ~mask;

      key = gt_sdl3_MouseButtonKey( button, down, dblClick );
      gt_sdl3_AddKey( sdl, INKEY_NEW_MKEY( key, gt_sdl3_KeyFlags( mods, SDL_SCANCODE_UNKNOWN ) ) );
   }
   else if( event->type == SDL_EVENT_MOUSE_WHEEL && sdl->mouseOn )
   {
      SDL_ConvertEventToRenderCoordinates( sdl->renderer, event );
      gt_sdl3_UpdateMousePosition( sdl, event->wheel.mouse_x, event->wheel.mouse_y, 1 );
      gt_sdl3_AddWheelEvents( sdl, &event->wheel );
   }
   else if( event->type == SDL_EVENT_KEY_DOWN )
   {
      int key = gt_sdl3_SpecialKey( event->key.scancode );
      int flags = gt_sdl3_KeyFlags( event->key.mod, event->key.scancode );
      int isText = 0;
      int altEnter;

      altEnter = sdl->altEnter && !event->key.repeat && event->key.scancode == SDL_SCANCODE_RETURN;
      if( ( event->key.mod & SDL_KMOD_ALT ) == 0 || ( event->key.mod & SDL_KMOD_CTRL ) != 0 )
         altEnter = 0;
      if( altEnter )
      {
         SDL_WindowFlags winFlags = SDL_GetWindowFlags( sdl->window );

         SDL_SetWindowFullscreen( sdl->window, ( winFlags & SDL_WINDOW_FULLSCREEN ) == 0 );
         SDL_SyncWindow( sdl->window );
         sdl->textScan = SDL_SCANCODE_UNKNOWN;
         sdl->textFlag = 0;
         sdl->textRpt = 0;
         return;
      }

      if( key == 0 && ( flags & KF_KEYPAD ) != 0 )
         key = gt_sdl3_KeypadKey( event->key.scancode, event->key.mod, &isText );

      if( ( isText || key == 0 ) && ( flags & ( KF_CTRL | KF_ALT ) ) == 0 )
      {
         sdl->textScan = event->key.scancode;
         sdl->textFlag = IIF( isText, flags, flags & KF_SHIFT );
         sdl->textRpt = event->key.repeat;
      }
      else if( key != 0 )
         gt_sdl3_AddKeyEvent( sdl, INKEY_NEW_KEY( key, flags ), event->key.scancode, event->key.repeat );
      else if( ( flags & ( KF_CTRL | KF_ALT ) ) != ( KF_CTRL | KF_ALT ) )
      {
         SDL_Keycode keycode = event->key.key;

         if( keycode >= 'a' && keycode <= 'z' )
            keycode -= 'a' - 'A';

         if( keycode > 0 && keycode < 128 )
         {
            int keyEvent = INKEY_NEW_KEY( ( int )keycode, flags );

            gt_sdl3_AddKeyEvent( sdl, keyEvent, event->key.scancode, event->key.repeat );
         }
      }
      else
      {
         sdl->textScan = event->key.scancode;
         sdl->textFlag = 0;
         sdl->textRpt = event->key.repeat;
      }
   }
   else if( event->type == SDL_EVENT_KEY_UP )
   {
      gt_sdl3_DiscardKeyRepeats( sdl, event->key.scancode );

      if( event->key.scancode == sdl->textScan )
      {
         sdl->textScan = SDL_SCANCODE_UNKNOWN;
         sdl->textFlag = 0;
         sdl->textRpt = 0;
      }
   }
   else if( event->type == SDL_EVENT_WINDOW_FOCUS_LOST )
   {
      gt_sdl3_ClearSelection( sdl, 1 );
      sdl->textScan = SDL_SCANCODE_UNKNOWN;
      sdl->textFlag = 0;
      sdl->textRpt = 0;
      gt_sdl3_DiscardKeyRepeats( sdl, SDL_SCANCODE_UNKNOWN );
      sdl->buttons = 0;
      sdl->btnTime[0] = sdl->btnTime[1] = sdl->btnTime[2] = 0;
      sdl->wheelX = sdl->wheelY = 0.0f;
      gt_sdl3_AddKey( sdl, K_LOSTFOCUS );
   }
   else if( event->type == SDL_EVENT_WINDOW_FOCUS_GAINED )
   {
      gt_sdl3_AddKey( sdl, K_GOTFOCUS );
   }
   else if( event->type == SDL_EVENT_TEXT_INPUT )
   {
      const char  *text = event->text.text;
      size_t       length = SDL_strlen( text );
      SDL_Scancode textScan = sdl->textScan;
      int          textFlag = sdl->textFlag;
      int          textRpt = sdl->textRpt;

      sdl->textScan = SDL_SCANCODE_UNKNOWN;
      sdl->textFlag = 0;
      sdl->textRpt = 0;

      while( length > 0 )
      {
         Uint32 ch = SDL_StepUTF8( &text, &length );

         if( ch > 0 )
         {
            /* Extended input stores one Unicode value in 16 bits. */
            if( ch > INKEY_EXT_VALMASK )
               ch = SDL_INVALID_UNICODE_CODEPOINT;

            gt_sdl3_AddKeyEvent( sdl, INKEY_NEW_UNICODEF( ( int )ch, textFlag ), textScan, textRpt );
            textFlag = 0;
         }
      }
   }
}

static void gt_sdl3_FinishEvents( GT_SDL3 *sdl )
{
   int newWidth = sdl->newWidth;
   int newHgt = sdl->newHgt;
   int pixelChg = sdl->pixelChg;
   int scaleChg = sdl->scaleChg;

   sdl->newWidth = 0;
   sdl->newHgt = 0;
   sdl->pixelChg = 0;
   sdl->scaleChg = 0;

   if( scaleChg )
      gt_sdl3_DisplayScaleChanged( sdl );
   else if( newWidth > 0 && newHgt > 0 )
      gt_sdl3_ResizeFromWindow( sdl, newWidth, newHgt );
   else if( pixelChg )
      gt_sdl3_ResizeFromWindow( sdl, sdl->winWidth, sdl->winHgt );
}

static void gt_sdl3_PumpEvents( void )
{
   SDL_Event event;
   GT_SDL3   *sdl;

   if( gt_sdl3_pumpingEvents )
      return;

   gt_sdl3_pumpingEvents = 1;

   while( SDL_PollEvent( &event ) )
   {
      if( event.type == SDL_EVENT_QUIT )
         quitRaise();
      else
      {
         SDL_WindowID windowID = gt_sdl3_EventWindowID( &event );

         if( windowID != 0 && ( sdl = gt_sdl3_FindByWindowID( windowID ) ) != NULL )
            gt_sdl3_DispatchEvent( sdl, &event );
      }
   }

   sdl = gt_sdl3_windows;

   while( sdl )
   {
      GT_SDL3 *next = sdl->next;

      gt_sdl3_FinishEvents( sdl );
      sdl = next;
   }

   gt_sdl3_pumpingEvents = 0;
}

static void gt_sdl3_Init( GT_BASE *gt, int stdinHandle, int stdoutHandle, int stderrHandle )
{
   GT_SDL3         *sdl;
   const char     *driver = NULL;
   SDL_WindowFlags windowFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

   sdl = ( GT_SDL3 * )xgrabz( sizeof( GT_SDL3 ) );

   sdl->gt = gt;
   sdl->rows = GT_DEFAULT_ROWS;
   sdl->cols = GT_DEFAULT_COLS;
   sdl->winWidth = sdl->cols * GT_SDL3_CELL_WIDTH;
   sdl->winHgt = sdl->rows * GT_SDL3_CELL_HEIGHT;
   sdl->titleHandle = xstrdup( "xDev" );
   sdl->title = ( const char * )sdl->titleHandle;

   SDL_memcpy( sdl->colors, gtDefaultColors, sizeof( sdl->colors ) );
   GT_SDL3_LOCAL( gt ) = sdl;
   gt_sdl3_super.Init( gt, stdinHandle, stdoutHandle, stderrHandle );
   GTSELF_SETFLAG( gt, GT_COMPATBUFFER, 0 );

   SDL_InitSubSystem( SDL_INIT_VIDEO );
   SDL_SetHint( SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0" );

   sdl->curRow = -1;
   sdl->curCol = -1;
   sdl->curStyle = SC_NONE;
   sdl->blink = GT_CURSOR_BLINK;
   sdl->curOn = 1;
   sdl->curTime = SDL_GetTicks();
   sdl->mouseOn = 1;
   sdl->canSize = 1;
   sdl->sizeStep = 1;
   sdl->clipBtm = sdl->rows * GT_SDL3_CELL_HEIGHT - 1;
   sdl->clipRgt = sdl->cols * GT_SDL3_CELL_WIDTH - 1;
   sdl->clipOn = 1;

   sdl->window = SDL_CreateWindow( sdl->title, sdl->winWidth, sdl->winHgt, windowFlags );
   sdl->windowID = SDL_GetWindowID( sdl->window );

#if OS_WINDOWS
   driver = "software";
#endif
   sdl->renderer = SDL_CreateRenderer( sdl->window, driver );
   gt_sdl3_UpdateMetrics( sdl );
   gt_sdl3_ResetWindowSize( sdl, sdl->rows, sdl->cols );
   gt_sdl3_UpdateSizeLimits( sdl );
   gt_sdl3_CreateFontTexture( sdl );

   sdl->screen = gt_sdl3_CreateCanvas( sdl, sdl->rows, sdl->cols );

   SDL_AddEventWatch( gt_sdl3_EventWatch, sdl );
   SDL_StartTextInput( sdl->window );
   GTSELF_RESIZE( gt, sdl->rows, sdl->cols );
   sdl->next = gt_sdl3_windows;
   gt_sdl3_windows = sdl;
   GTSELF_SETFLAG( gt, GT_REDRAWMAX, 1 );
   GTSELF_SEMICOLD( gt );
}

static void gt_sdl3_Exit( GT_BASE *gt )
{
   GT_SDL3  *sdl = GT_SDL3_GET( gt );
   GT_SDL3 **current = &gt_sdl3_windows;

   SDL_RemoveEventWatch( gt_sdl3_EventWatch, sdl );

   while( *current != sdl )
      current = &( *current )->next;
   *current = sdl->next;

   if( sdl->selectOn )
      SDL_CaptureMouse( false );

   SDL_StopTextInput( sdl->window );

   if( sdl->gfxOn )
      gt_sdl3_EndGfx( sdl, &sdl->gfxState );

   SDL_DestroyTexture( sdl->screen );
   SDL_DestroyTexture( sdl->font );
   SDL_DestroyRenderer( sdl->renderer );
   SDL_DestroyWindow( sdl->window );
   SDL_DestroySurface( sdl->icon );
   if( sdl->sound )
      SDL_DestroyAudioStream( sdl->sound );
   if( sdl->audioOn )
      SDL_QuitSubSystem( SDL_INIT_AUDIO );

   xfree( sdl->titleHandle );
   SDL_QuitSubSystem( SDL_INIT_VIDEO );
   GT_SDL3_LOCAL( gt ) = NULL;
   xfree( sdl );
   gt_sdl3_super.Exit( gt );
}

static int gt_sdl3_SetMode( GT_BASE *gt, int rows, int cols )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );
   int     resume;
   int     changed;

   resume = sdl->gfxOn;

   if( resume )
   {
      gt_sdl3_EndGfx( sdl, &sdl->gfxState );
      sdl->gfxOn = 0;
   }

   changed = rows != sdl->rows || cols != sdl->cols;
   gt_sdl3_SetWindowSize( sdl, rows, cols, 1 );

   if( changed )
      gt_sdl3_AddKey( sdl, K_RESIZE );
   if( resume )
   {
      gt_sdl3_BeginGfx( sdl, &sdl->gfxState, 0 );
      sdl->gfxOn = 1;
   }

   return 1;
}

static void gt_sdl3_Redraw( GT_BASE *gt, int row, int col, int size )
{
   GT_SDL3      *sdl = GT_SDL3_GET( gt );
   SDL_Texture *target = SDL_GetRenderTarget( sdl->renderer );

   SDL_SetRenderTarget( sdl->renderer, sdl->screen );

   while( size-- > 0 )
   {
      int       color;
      uint8_t   attr;
      uint16_t  ch;
      uint32_t  foreRgb, backRgb;
      Uint8     fgRed, fgGreen, fgBlue;
      Uint8     bgRed, bgGreen, bgBlue;
      SDL_FRect rect = { ( float )( col * GT_SDL3_CELL_WIDTH ), ( float )( row * GT_SDL3_CELL_HEIGHT ),
                         GT_SDL3_CELL_WIDTH, GT_SDL3_CELL_HEIGHT };

      GTSELF_GETSCRCHAR( gt, row, col, &color, &attr, &ch );
      gtCellColors( gt, sdl->colors, row, col, color, &foreRgb, &backRgb );
      fgRed = ( Uint8 )( foreRgb >> 16 );
      fgGreen = ( Uint8 )( foreRgb >> 8 );
      fgBlue = ( Uint8 )foreRgb;
      bgRed = ( Uint8 )( backRgb >> 16 );
      bgGreen = ( Uint8 )( backRgb >> 8 );
      bgBlue = ( Uint8 )backRgb;
      SDL_SetRenderDrawColor( sdl->renderer, bgRed, bgGreen, bgBlue, SDL_ALPHA_OPAQUE );
      SDL_RenderFillRect( sdl->renderer, &rect );

      if( ch != ' ' && ch != 0x00A0 )
      {
         Uint32          fg = ( Uint32 )fgRed << 16 | ( Uint32 )fgGreen << 8 | fgBlue;
         int             top = row * GT_SDL3_CELL_HEIGHT;
         int             left = col * GT_SDL3_CELL_WIDTH;
         const GT_GLYPH *picture = gtGlyphFind( ch );

         if( picture )
         {
            const Uint8 fore[3] = { fgRed, fgGreen, fgBlue }, back[3] = { bgRed, bgGreen, bgBlue };

            gt_sdl3_DrawPicture( sdl, picture, top, left, fore, back );
         }
         else
         {
            if( sdl->fgColor != fg )
            {
               SDL_SetTextureColorMod( sdl->font, fgRed, fgGreen, fgBlue );
               sdl->fgColor = fg;
            }

            gt_sdl3_DrawGlyph( sdl, ch, top, left, GT_SDL3_CELL_HEIGHT, GT_SDL3_CELL_WIDTH );
         }
      }

      ++col;
   }

   SDL_SetRenderTarget( sdl->renderer, target );
}

static int gt_sdl3_TrueColor( GT_BASE *gt )
{
   UNUSED( gt );

   return 1;
}

static void gt_sdl3_Refresh( GT_BASE *gt )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );

   gt_sdl3_PumpEvents();
   gt_sdl3_super.Refresh( gt );
   sdl->resized = 0;
   gt_sdl3_UpdateCursor( sdl, 0 );
   gt_sdl3_InvalidateCanvas( sdl );
}

static int gt_sdl3_ReadKey( GT_BASE *gt, int mask )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );
   int     resized;
   int     changed;

   UNUSED( mask );
   gt_sdl3_PumpEvents();
   resized = sdl->resized;

   if( resized )
   {
      gt_sdl3_super.Refresh( gt );
      sdl->resized = 0;
   }

   changed = gt_sdl3_UpdateCursor( sdl, 1 );

   if( resized || changed || SDL_GetAtomicInt( &sdl->paint ) )
      gt_sdl3_InvalidateCanvas( sdl );

   if( sdl->keyOut != sdl->keyIn )
   {
      int key = sdl->keyQueue[sdl->keyOut];

      sdl->keyOut = ( sdl->keyOut + 1 ) % GT_SDL3_KEY_QUEUE_SIZE;
      return key;
   }

   return 0;
}

static int gt_sdl3_mouse_IsPresent( GT_BASE *gt )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );

   return sdl->mouseOn;
}

static void gt_sdl3_mouse_GetPos( GT_BASE *gt, int *row, int *col )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );

   *row = sdl->mouseRow;
   *col = sdl->mouseCol;
}

static void gt_sdl3_mouse_SetPos( GT_BASE *gt, int row, int col )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );
   float   renderX, renderY, windowX, windowY;

   row = MAX( 0, MIN( row, sdl->rows - 1 ) );
   col = MAX( 0, MIN( col, sdl->cols - 1 ) );
   gt_sdl3_SetMousePos( sdl, row, col );

   renderX = ( float )( col * GT_SDL3_CELL_WIDTH ) + GT_SDL3_CELL_WIDTH / 2.0f;
   renderY = ( float )( row * GT_SDL3_CELL_HEIGHT ) + GT_SDL3_CELL_HEIGHT / 2.0f;

   sdl->mouseX = ( int )renderX;
   sdl->mouseY = ( int )renderY;

   SDL_RenderCoordinatesToWindow( sdl->renderer, renderX, renderY, &windowX, &windowY );
   SDL_WarpMouseInWindow( sdl->window, windowX, windowY );
}

static void gt_sdl3_mouse_SetCursor( GT_BASE *gt, int visible )
{
   UNUSED( gt );

   if( visible )
      SDL_ShowCursor();
   else
      SDL_HideCursor();
}

static int gt_sdl3_mouse_ButtonState( GT_BASE *gt, int button )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );
   Uint32  mask = gt_sdl3_MouseButtonMask( button );

   return sdl->mouseOn && ( sdl->buttons & mask ) != 0;
}

static int gt_sdl3_mouse_CountButton( GT_BASE *gt )
{
   UNUSED( gt );

   return 3;
}

static const char *gt_sdl3_Version( GT_BASE *gt, int type )
{
   UNUSED( gt );

   if( type == 0 )
      return "SDL3";

   return "xDev: SDL3";
}

static void gt_sdl3_SetScreenSize( GT_SDL3 *sdl, int width, int height )
{
   if( width > 0 && height > 0 )
   {
      int rows = MAX( height / GT_SDL3_CELL_HEIGHT, 1 );
      int cols = MAX( width / GT_SDL3_CELL_WIDTH, 1 );
      int changed = rows != sdl->rows || cols != sdl->cols;

      gt_sdl3_SetWindowSize( sdl, rows, cols, 1 );

      if( changed )
         gt_sdl3_AddKey( sdl, K_RESIZE );
   }
}

static ITEM *gt_sdl3_WindowHandle( ITEM *result, GT_SDL3 *sdl )
{
   SDL_PropertiesID props = SDL_GetWindowProperties( sdl->window );
   void            *handle;

   /* Return the native window object, not SDL_Window. Keep this lookup
      live because some backends, notably Wayland, can replace it. */
   handle = SDL_GetPointerProperty( props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL );

   if( !handle )
      handle = SDL_GetPointerProperty( props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL );
   if( !handle )
      handle = SDL_GetPointerProperty( props, SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER, NULL );
   if( !handle )
      handle = SDL_GetPointerProperty( props, SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, NULL );
   if( !handle )
      handle = SDL_GetPointerProperty( props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL );
   if( !handle )
      handle = SDL_GetPointerProperty( props, SDL_PROP_WINDOW_VIVANTE_WINDOW_POINTER, NULL );

   if( handle )
      return ItemPutPtr( result, handle );
   else
   {
      Sint64 x11Win = SDL_GetNumberProperty( props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0 );

      if( x11Win != 0 )
         return ItemPutNInt( result, ( int64_t )x11Win );
   }

   return ItemPutPtr( result, NULL );
}

static int gt_sdl3_SetIconFile( GT_SDL3 *sdl, ITEM *item )
{
   void       *stringHandle;
   const char *fileName = itemGetStrUTF8( item, &stringHandle, NULL );
#if SDL_VERSION_ATLEAST( 3, 4, 0 )
   SDL_Surface *icon = SDL_LoadSurface( fileName );
#else
   SDL_Surface *icon = SDL_LoadBMP( fileName );
#endif
   int result = SDL_SetWindowIcon( sdl->window, icon );

   xfree( stringHandle );
   SDL_DestroySurface( sdl->icon );
   sdl->icon = icon;

   return result;
}

#if OS_WINDOWS
static int gt_sdl3_SetIconResource( GT_SDL3 *sdl, ITEM *item )
{
   SDL_PropertiesID props = SDL_GetWindowProperties( sdl->window );
   HWND             window = ( HWND )SDL_GetPointerProperty( props, SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL );
   HINSTANCE        module = GetModuleHandle( NULL );
   HICON            icon;

   if( item && IS_STRING( item ) )
   {
      const char *name = ItemGetCPtr( item );

      icon = ( HICON )LoadImageA( module, name, IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED );
   }
   else
   {
      LPCSTR resource = MAKEINTRESOURCEA( ( WORD )ItemGetNI( item ) );

      icon = ( HICON )LoadImageA( module, resource, IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED );
   }
   SendMessage( window, WM_SETICON, ICON_SMALL, ( LPARAM )icon );
   SendMessage( window, WM_SETICON, ICON_BIG, ( LPARAM )icon );

   return icon != NULL;
}
#endif

static int gt_sdl3_MessageBox( GT_SDL3 *sdl, ITEM *text, ITEM *buttonsItem )
{
   ITEM                     *items[3] = { text, NULL, NULL };
   ITEM                     *titleItem = NULL;
   void                     *strings[3];
   void                     *titleHandle;
   size_t                    lengths[3];
   size_t                    total = 0;
   const char               *parts[3];
   const char               *title;
   SDL_MessageBoxButtonData  defBtn = { SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, "OK" };
   SDL_MessageBoxButtonData *buttons = NULL;
   void                    **handles = NULL;
   SDL_MessageBoxData        data;
   char                     *message;
   char                     *dest;
   int                       count, index, buttonID = 0;

   /* The documented message box descriptor is:
      { cTitle, cText, cInfo, cDetail, aButtons }. */
   if( text && IS_ARRAY( text ) )
   {
      if( !buttonsItem )
         buttonsItem = ArrayGetItemPtr( text, 5 );

      titleItem = ArrayGetItemPtr( text, 1 );
      items[0] = ArrayGetItemPtr( text, 2 );
      items[1] = ArrayGetItemPtr( text, 3 );
      items[2] = ArrayGetItemPtr( text, 4 );
   }

   for( index = 0; index < 3; ++index )
   {
      parts[index] = itemGetStrUTF8( items[index], &strings[index], &lengths[index] );
      total += lengths[index];
   }

   message = ( char * )xgrab( total + 5 );
   dest = message;

   for( index = 0; index < 3; ++index )
   {
      if( lengths[index] )
      {
         if( dest != message )
         {
            *dest++ = '\n';
            *dest++ = '\n';
         }

         memcpy( dest, parts[index], lengths[index] );
         dest += lengths[index];
      }

      xfree( strings[index] );
   }
   *dest = '\0';

   title = itemGetStrUTF8( titleItem, &titleHandle, NULL );
   count = IIF( buttonsItem, ( int )ArrayLen( buttonsItem ), 0 );

   if( count )
   {
      buttons = ( SDL_MessageBoxButtonData * )xgrabArray( count, sizeof( *buttons ) );
      handles = ( void ** )xgrabArray( count, sizeof( *handles ) );

      for( index = 0; index < count; ++index )
      {
         buttons[index].flags = IIF( index == 0, SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0 );
         buttons[index].buttonID = index + 1;
         buttons[index].text = arrayGetStrUTF8( buttonsItem, index + 1, &handles[index], NULL );
      }
   }

   SDL_zero( data );
   data.flags = SDL_MESSAGEBOX_INFORMATION;
   data.window = sdl->window;
   data.title = IIF( titleItem, title, SDL_GetWindowTitle( sdl->window ) );
   data.message = message;
   data.numbuttons = IIF( count, count, 1 );
   data.buttons = IIF( count, buttons, &defBtn );
   SDL_ShowMessageBox( &data, &buttonID );

   for( index = 0; index < count; ++index )
      xfree( handles[index] );

   xfree( handles );
   xfree( buttons );
   xfree( titleHandle );
   xfree( message );
   SDL_SetAtomicInt( &sdl->paint, 1 );

   return MAX( buttonID, 0 );
}

static void SDLCALL gt_sdl3_FileDialogCallback( void *userdata, const char *const *filelist, int filter )
{
   GTSDL3_FILEDIALOG_RESULT *result = ( GTSDL3_FILEDIALOG_RESULT * )userdata;
   int                       index;

   result->filter = filter;

   if( filelist )
   {
      while( filelist[result->count] )
         ++result->count;
      if( result->count )
      {
         result->files = ( char ** )xgrabArray( result->count, sizeof( *result->files ) );

         for( index = 0; index < result->count; ++index )
            result->files[index] = xstrdup( filelist[index] );
      }
   }
   else
      result->error = xstrdup( SDL_GetError() );

   SDL_SetAtomicInt( &result->done, 1 );
}

static ITEM *gt_sdl3_FileDialog( GT_SDL3 *sdl, ITEM *options, ITEM *result )
{
   SDL_FileDialogType       type = SDL_FILEDIALOG_OPENFILE;
   SDL_PropertiesID         props = SDL_CreateProperties();
   SDL_DialogFileFilter    *filters = NULL;
   GTSDL3_FILEDIALOG_RESULT dialog;

   /* File dialog options use { cType, cTitle, cDirectory, aFilters, lMany }.
      The result is { lOk, aFiles, nFilter, cError }. */
   int   optionsAreArray = options && IS_ARRAY( options );
   ITEM *typeItem = IIF( optionsAreArray, ArrayGetItemPtr( options, 1 ), NULL );
   ITEM *titleItem = IIF( optionsAreArray, ArrayGetItemPtr( options, 2 ), NULL );
   ITEM *dirItem = IIF( optionsAreArray, ArrayGetItemPtr( options, 3 ), NULL );
   ITEM *filtersItem = IIF( optionsAreArray, ArrayGetItemPtr( options, 4 ), NULL );
   ITEM *manyItem = IIF( optionsAreArray, ArrayGetItemPtr( options, 5 ), NULL );
   ITEM *files;
   ITEM  value = ITEM_NIL_INIT;

   void      **handles = NULL;
   void       *titleHandle;
   void       *dirHandle;
   const char *name = ItemGetCPtr( typeItem );
   const char *title = itemGetStrUTF8( titleItem, &titleHandle, NULL );
   const char *dir = itemGetStrUTF8( dirItem, &dirHandle, NULL );
   int         count = 0;
   int         index;
   int         many;

   SDL_zero( dialog );
   dialog.filter = -1;

   if( SDL_strcasecmp( name, "SAVE" ) == 0 )
      type = SDL_FILEDIALOG_SAVEFILE;
   else if( SDL_strcasecmp( name, "FOLDER" ) == 0 )
      type = SDL_FILEDIALOG_OPENFOLDER;

   if( type != SDL_FILEDIALOG_OPENFOLDER && filtersItem )
      count = ( int )ArrayLen( filtersItem );
   if( count )
   {
      filters = ( SDL_DialogFileFilter * )xgrabArray( count, sizeof( *filters ) );
      handles = ( void ** )xgrabArray( count, 2 * sizeof( *handles ) );

      for( index = 0; index < count; ++index )
      {
         ITEM *filter = ArrayGetItemPtr( filtersItem, index + 1 );

         filters[index].name = arrayGetStrUTF8( filter, 1, &handles[index * 2], NULL );
         filters[index].pattern = arrayGetStrUTF8( filter, 2, &handles[index * 2 + 1], NULL );
      }
   }

   SDL_SetPointerProperty( props, SDL_PROP_FILE_DIALOG_WINDOW_POINTER, sdl->window );

   if( titleItem )
      SDL_SetStringProperty( props, SDL_PROP_FILE_DIALOG_TITLE_STRING, title );
   if( dirItem )
      SDL_SetStringProperty( props, SDL_PROP_FILE_DIALOG_LOCATION_STRING, dir );

   many = ItemGetL( manyItem ) && type != SDL_FILEDIALOG_SAVEFILE;
   SDL_SetBooleanProperty( props, SDL_PROP_FILE_DIALOG_MANY_BOOLEAN, many );
   if( count )
   {
      SDL_SetPointerProperty( props, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, filters );
      SDL_SetNumberProperty( props, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, count );
   }

   SDL_ShowFileDialogWithProperties( type, gt_sdl3_FileDialogCallback, &dialog, props );
   SDL_DestroyProperties( props );

   while( SDL_GetAtomicInt( &dialog.done ) == 0 )
   {
      gt_sdl3_PumpEvents();
      SDL_Delay( 10 );
   }

   SDL_SetAtomicInt( &sdl->paint, 1 );

   if( result == NULL )
      result = ItemArrayNew( 4 );
   else
      ArrayNew( result, 4 );
   ItemPutL( &value, dialog.error == NULL && dialog.count > 0 );
   ArraySet( result, 1, &value );
   files = ItemArrayNew( dialog.count );

   for( index = 0; index < dialog.count; ++index )
   {
      arraySetStrUTF8( files, index + 1, dialog.files[index] );
      xfree( dialog.files[index] );
   }

   ArraySet( result, 2, files );
   ItemPutNI( &value, dialog.filter + 1 );
   ArraySet( result, 3, &value );
   ItemPutStrUTF8( &value, dialog.error );
   ArraySet( result, 4, &value );
   ItemRelease( files );
   ItemClear( &value );

   for( index = 0; index < count * 2; ++index )
      xfree( handles[index] );

   xfree( handles );
   xfree( filters );
   xfree( titleHandle );
   xfree( dirHandle );
   xfree( dialog.files );
   xfree( dialog.error );

   return result;
}

static int gt_sdl3_Alert( GT_BASE *gt, ITEM *message, ITEM *options, int colorNormal, int colorHigh, double delay )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );

   if( sdl->msgAlert )
   {
      /* SDL_ShowMessageBox() has no portable timeout. Preserve timed Alert()
         behavior by leaving such calls to the base implementation. */
      if( delay * 100 < 1 )
         return gt_sdl3_MessageBox( sdl, message, options );
   }

   return gt_sdl3_super.Alert( gt, message, options, colorNormal, colorHigh, delay );
}

static int gt_sdl3_DispImage( GT_BASE *gt, GT_SDL3 *sdl, ITEM *image, ITEM *areaItem );

static int gt_sdl3_Info( GT_BASE *gt, int type, GT_INFO *info )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );
   int     handled = 1;

   switch( type )
   {
      case GT_ISCT:
      case GT_ISMULTIWIN: info->result = ItemPutL( info->result, 0 ); break;
      case GT_ISGRAPHIC:
      case GT_ISSCREENPOS:
      case GT_KBDSUPPORT:
      case GT_ISUNICODE:
      case GT_ONLINE: info->result = ItemPutL( info->result, 1 ); break;
      case GT_VERSION:
         info->result = ItemPutC( info->result, gt_sdl3_Version( gt, ItemGetNI( info->newValue ) ) );
         break;

      case GT_SCREENWIDTH:
         info->result = ItemPutNI( info->result, sdl->logWidth );

         if( info->newValue )
            gt_sdl3_SetScreenSize( sdl, ItemGetNI( info->newValue ), sdl->logHgt );
         break;
      case GT_SCREENHEIGHT:
         info->result = ItemPutNI( info->result, sdl->logHgt );

         if( info->newValue )
            gt_sdl3_SetScreenSize( sdl, sdl->logWidth, ItemGetNI( info->newValue ) );
         break;
      case GT_WINDOWWIDTH: info->result = ItemPutNI( info->result, sdl->winWidth ); break;
      case GT_WINDOWHEIGHT: info->result = ItemPutNI( info->result, sdl->winHgt ); break;
      case GT_OUTPUTWIDTH: info->result = ItemPutNI( info->result, sdl->outWidth ); break;
      case GT_OUTPUTHEIGHT: info->result = ItemPutNI( info->result, sdl->outHgt ); break;
      case GT_LOGICALWIDTH: info->result = ItemPutNI( info->result, sdl->logWidth ); break;
      case GT_LOGICALHEIGHT: info->result = ItemPutNI( info->result, sdl->logHgt ); break;
      case GT_PIXELDENSITY: info->result = ItemPutND( info->result, sdl->density ); break;
      case GT_DISPLAYSCALE: info->result = ItemPutND( info->result, sdl->dispScal ); break;
      case GT_CONTENTSCALE: info->result = ItemPutND( info->result, sdl->scale ); break;
      case GT_RENDERERNAME:
      {
         static const char prefix[] = "SDL3/";
         const char       *name = SDL_GetRendererName( sdl->renderer );
         size_t            length;
         char             *value;

         if( !name )
            name = "";
         length = strlen( name ) + sizeof( prefix ) - 1;
         value = ( char * )xgrab( length + 1 );
         snprintf( value, length + 1, "%s%s", prefix, name );
         info->result = ItemPutCLPtr( info->result, value, length );
         break;
      }
      case GT_SCREENDEPTH: info->result = ItemPutNI( info->result, 32 ); break;
      case GT_DESKTOPWIDTH:
      case GT_DESKTOPHEIGHT:
      case GT_DESKTOPROWS:
      case GT_DESKTOPCOLS:
      {
         SDL_DisplayID display = SDL_GetDisplayForWindow( sdl->window );
         SDL_Rect      bounds = { 0, 0, 0, 0 };
         int           value = 0;

         /* No display or no bounds: every value is 0, no scale: rows and columns are 0 */
         if( display != 0 && SDL_GetDisplayBounds( display, &bounds ) )
         {
            switch( type )
            {
               case GT_DESKTOPWIDTH: value = bounds.w; break;
               case GT_DESKTOPHEIGHT: value = bounds.h; break;
               case GT_DESKTOPROWS:
                  value = IIF( sdl->scale > 0, ( int )( bounds.h / ( ( double )GT_SDL3_CELL_HEIGHT * sdl->scale ) ), 0 );
                  break;
               default:
                  value = IIF( sdl->scale > 0, ( int )( bounds.w / ( ( double )GT_SDL3_CELL_WIDTH * sdl->scale ) ), 0 );
                  break;
            }
         }

         info->result = ItemPutNI( info->result, value );
         break;
      }
      case GT_DESKTOPDEPTH:
      {
         SDL_DisplayID                 display = SDL_GetDisplayForWindow( sdl->window );
         const SDL_DisplayMode        *mode = SDL_GetDesktopDisplayMode( display );
         const SDL_PixelFormatDetails *format = IIF( mode, SDL_GetPixelFormatDetails( mode->format ), NULL );

         info->result = ItemPutNI( info->result, IIF( format, format->bits_per_pixel, 32 ) );
         break;
      }
      case GT_VIEWMAXHEIGHT:
      case GT_VIEWPORTHEIGHT: info->result = ItemPutNI( info->result, sdl->rows ); break;
      case GT_VIEWMAXWIDTH:
      case GT_VIEWPORTWIDTH: info->result = ItemPutNI( info->result, sdl->cols ); break;
      case GT_SCREENSIZE:
      {
         if( !info->result )
            info->result = ItemNew( NULL );

         ArrayNew( info->result, 2 );
         ArraySetNI( info->result, 1, sdl->logWidth );
         ArraySetNI( info->result, 2, sdl->logHgt );

         if( info->newValue )
         {
            int width = ArrayGetNI( info->newValue, 1 );
            int height = ArrayGetNI( info->newValue, 2 );

            gt_sdl3_SetScreenSize( sdl, width, height );
         }
         break;
      }
      case GT_SETPOS_XY:
      case GT_SETPOS_ROWCOL:
      {
         int x = 0;
         int y = 0;

         SDL_GetWindowPosition( sdl->window, &x, &y );

         if( !info->result )
            info->result = ItemNew( NULL );

         ArrayNew( info->result, 2 );

         if( type == GT_SETPOS_ROWCOL )
         {
            ArraySetNI( info->result, 1, y / GT_SDL3_CELL_HEIGHT );
            ArraySetNI( info->result, 2, x / GT_SDL3_CELL_WIDTH );
         }
         else
         {
            ArraySetNI( info->result, 1, x );
            ArraySetNI( info->result, 2, y );
         }

         if( info->newValue2 )
         {
            x = ItemGetNI( info->newValue );
            y = ItemGetNI( info->newValue2 );
         }
         else if( info->newValue )
         {
            x = ArrayGetNI( info->newValue, 1 );
            y = ArrayGetNI( info->newValue, 2 );
         }
         else
            break;

         if( type == GT_SETPOS_ROWCOL )
         {
            int64_t windowX = ( int64_t )y * GT_SDL3_CELL_WIDTH;
            int64_t windowY = ( int64_t )x * GT_SDL3_CELL_HEIGHT;

            if( windowX < INT_MIN || windowX > INT_MAX || windowY < INT_MIN || windowY > INT_MAX )
               break;

            x = ( int )windowX;
            y = ( int )windowY;
         }

         SDL_SetWindowPosition( sdl->window, x, y );
         SDL_SyncWindow( sdl->window );
         break;
      }

      case GT_FONTSIZE: info->result = ItemPutNI( info->result, GT_SDL3_CELL_HEIGHT ); break;
      case GT_FONTWIDTH: info->result = ItemPutNI( info->result, GT_SDL3_CELL_WIDTH ); break;
      case GT_FONTWEIGHT: info->result = ItemPutNI( info->result, GT_FONTW_NORMAL ); break;
      case GT_FONTQUALITY: info->result = ItemPutNI( info->result, GT_FONTQ_DRAFT ); break;
      case GT_FONTNAME: info->result = ItemPutC( info->result, "Fixed 9x18" ); break;
      case GT_FONTSEL: info->result = ItemPutC( info->result, NULL ); break;
      case GT_FONTGLYPH: info->result = ItemPutL( info->result, 1 ); break; /* GtSetGlyph(): drawn by gt_sdl3_DrawPicture() */
      case GT_FONTATTRIBUTE: info->result = ItemPutNI( info->result, GT_FONTA_FIXMETRIC | GT_FONTA_CLRBKG ); break;
      case GT_PALETTE:
      {
         int changed = gtInfoPalette( info, sdl->colors );

         if( changed < 0 )
            return 0;
         if( changed )
         {
            sdl->fgColor = -1; /* the glyphs take the text color again */
            GTSELF_EXPOSEAREA( gt, 0, 0, sdl->rows - 1, sdl->cols - 1 );
         }
         break;
      }

      case GT_KBDSHIFTS: info->result = ItemPutNI( info->result, gt_sdl3_KbdShifts() ); break;
      case GT_ALTENTER:
         info->result = ItemPutL( info->result, sdl->altEnter );

         if( info->newValue )
            sdl->altEnter = ItemGetL( info->newValue );
         break;

      /* SDL clipboard access is subject to the same main-thread contract as
         the other gtsdl3 window and renderer operations. */
      case GT_CLIPBOARDDATA:
      {
         if( info->newValue )
            gt_sdl3_SetClipboard( ItemGetCPtr( info->newValue ), ItemGetCLen( info->newValue ) );
         else
         {
            if( !info->result )
               info->result = ItemNew( NULL );
            gt_sdl3_GetClipboard( info->result );
         }
         break;
      }

      case GT_CLIPBOARDPASTE:
      {
         ITEM *text = ItemNew( NULL );
         int   read = gt_sdl3_GetClipboard( text );

         if( read )
            gt->funcs->InkeyAddText( gt, ItemGetCPtr( text ), ItemGetCLen( text ), 1 );
         ItemRelease( text );
         info->result = ItemPutL( info->result, read );
         break;
      }

      case GT_SOUND:
      {
         SDL_AudioSpec spec;
         Uint8        *data = NULL;
         Uint32        length = 0;
         int           played = 0;
         int           valid = info->newValue && IS_STRING( info->newValue );

         if( valid && ItemGetCLen( info->newValue ) != strlen( ItemGetCPtr( info->newValue ) ) )
            valid = 0;
         if( valid && !sdl->audioOn )
            sdl->audioOn = SDL_InitSubSystem( SDL_INIT_AUDIO );
         if( valid && !sdl->audioOn )
            valid = 0;
         if( valid && !SDL_LoadWAV( ItemGetCPtr( info->newValue ), &spec, &data, &length ) )
            valid = 0;
         if( valid && length > INT_MAX )
            valid = 0;
         if( valid )
         {
            /* A new sound stops the previous one, like PlaySound() with SND_ASYNC */
            if( sdl->sound )
               SDL_DestroyAudioStream( sdl->sound );
            sdl->sound = SDL_OpenAudioDeviceStream( SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL );
            played = sdl->sound != NULL;
            if( played )
               played = SDL_PutAudioStreamData( sdl->sound, data, ( int )length );
            if( played )
               played = SDL_FlushAudioStream( sdl->sound );
            if( played )
               played = SDL_ResumeAudioStreamDevice( sdl->sound );
         }
         SDL_free( data );
         info->result = ItemPutL( info->result, played );
         break;
      }

      case GT_CURSORBLINKRATE:
         info->result = ItemPutNI( info->result, sdl->blink );

         if( info->newValue )
         {
            sdl->blink = MAX( ItemGetNI( info->newValue ), 0 );
            sdl->curTime = SDL_GetTicks();
         }
         break;

      case GT_MOUSESTATUS:
         info->result = ItemPutL( info->result, sdl->mouseOn );

         if( info->newValue )
         {
            sdl->mouseOn = ItemGetL( info->newValue );

            if( !sdl->mouseOn )
            {
               sdl->buttons = 0;
               sdl->btnTime[0] = sdl->btnTime[1] = sdl->btnTime[2] = 0;
               sdl->wheelX = sdl->wheelY = 0.0f;
            }
         }
         break;
      case GT_MOUSEPOS_XY:
         if( !info->result )
            info->result = ItemNew( NULL );

         ArrayNew( info->result, 2 );
         ArraySetNI( info->result, 1, sdl->mouseX );
         ArraySetNI( info->result, 2, sdl->mouseY );
         break;

      case GT_WINTITLE:
      {
         info->result = ItemPutStrUTF8( info->result, sdl->title );

         if( info->newValue )
         {
            xfree( sdl->titleHandle );
            sdl->title = itemGetStrUTF8( info->newValue, &sdl->titleHandle, NULL );
            SDL_SetWindowTitle( sdl->window, sdl->title );
         }
         break;
      }
      case GT_SYSTEMTHEME:
      {
         switch( SDL_GetSystemTheme() )
         {
            case SDL_SYSTEM_THEME_LIGHT: info->result = ItemPutC( info->result, "LIGHT" ); break;
            case SDL_SYSTEM_THEME_DARK: info->result = ItemPutC( info->result, "DARK" ); break;
            default: info->result = ItemPutC( info->result, "UNKNOWN" ); break;
         }
         break;
      }
      case GT_OPENURL:
      {
         int opened = 0;

         if( info->newValue )
         {
            void       *stringHandle = NULL;
            const char *url = itemGetStrUTF8( info->newValue, &stringHandle, NULL );

            opened = SDL_OpenURL( url );
            xfree( stringHandle );
         }

         info->result = ItemPutL( info->result, opened );
         break;
      }
      case GT_FILEDIALOG: info->result = gt_sdl3_FileDialog( sdl, info->newValue, info->result ); break;
      case GT_WINDOWOPACITY:
         info->result = ItemPutND( info->result, SDL_GetWindowOpacity( sdl->window ) );

         if( info->newValue && IS_NUMERIC( info->newValue ) && isfinite( ItemGetND( info->newValue ) ) )
            SDL_SetWindowOpacity( sdl->window, ( float )MAX( 0.0, MIN( ItemGetND( info->newValue ), 1.0 ) ) );
         break;
      case GT_WINDOWALWAYSONTOP:
      {
         int onTop = ( SDL_GetWindowFlags( sdl->window ) & SDL_WINDOW_ALWAYS_ON_TOP ) != 0;

         info->result = ItemPutL( info->result, onTop );

         if( info->newValue && ItemGetL( info->newValue ) != onTop )
            SDL_SetWindowAlwaysOnTop( sdl->window, ItemGetL( info->newValue ) );
         break;
      }
      case GT_WINDOWBORDERED:
      {
         int bordered = ( SDL_GetWindowFlags( sdl->window ) & SDL_WINDOW_BORDERLESS ) == 0;

         info->result = ItemPutL( info->result, bordered );

         if( info->newValue && ItemGetL( info->newValue ) != bordered )
            SDL_SetWindowBordered( sdl->window, ItemGetL( info->newValue ) );
         break;
      }
      case GT_ICONFILE: info->result = ItemPutL( info->result, gt_sdl3_SetIconFile( sdl, info->newValue ) ); break;
      case GT_ICONRES:
#if OS_WINDOWS
         info->result = ItemPutL( info->result, gt_sdl3_SetIconResource( sdl, info->newValue ) );
#else
         info->result = ItemPutL( info->result, 0 );
#endif
         break;
      case GT_SELECTCOPY:
         info->result = ItemPutL( info->result, sdl->copyOn );

         if( info->newValue )
         {
            sdl->copyOn = ItemGetL( info->newValue );

            if( !sdl->copyOn )
               gt_sdl3_ClearSelection( sdl, 1 );
         }
         break;
      case GT_RESIZABLE:
      {
         info->result = ItemPutL( info->result, sdl->canSize );

         if( info->newValue )
         {
            int canSize = ItemGetL( info->newValue );

            SDL_SetWindowResizable( sdl->window, canSize );
            sdl->canSize = canSize;
         }
         break;
      }
      case GT_CLOSABLE:
         info->result = ItemPutL( info->result, sdl->close == 0 );

         if( info->newValue )
         {
            if( ItemGetL( info->newValue ) )
               sdl->close = 0;
            else if( sdl->close == 0 )
               sdl->close = 1;
         }
         break;
      case GT_RESIZEFONT:
         /* TODO: .T. (fixed grid, the font follows the window) */
         info->result = ItemPutL( info->result, 0 );
         break;
      case GT_ISFULLSCREEN:
      {
         int full = ( SDL_GetWindowFlags( sdl->window ) & SDL_WINDOW_FULLSCREEN ) != 0;

         info->result = ItemPutL( info->result, full );

         if( info->newValue && ItemGetL( info->newValue ) != full )
         {
            SDL_SetWindowFullscreen( sdl->window, !full );
            SDL_SyncWindow( sdl->window );
         }
         break;
      }
      case GT_MAXIMIZED:
      {
         int maxed = ( SDL_GetWindowFlags( sdl->window ) & SDL_WINDOW_MAXIMIZED ) != 0;

         info->result = ItemPutL( info->result, maxed );

         if( info->newValue )
         {
            if( ItemGetL( info->newValue ) )
            {
               SDL_MaximizeWindow( sdl->window );
               SDL_SyncWindow( sdl->window );
            }
            else if( maxed )
            {
               SDL_RestoreWindow( sdl->window );
               SDL_SyncWindow( sdl->window );
            }
         }
         break;
      }
      case GT_WINHANDLE: info->result = gt_sdl3_WindowHandle( info->result, sdl ); break;
      case GT_RESIZESTEP:
         info->result = ItemPutL( info->result, sdl->sizeStep );

         if( info->newValue )
         {
            int sizeStep = ItemGetL( info->newValue );

            if( sizeStep != sdl->sizeStep )
            {
               sdl->sizeStep = sizeStep;

               if( sizeStep )
                  gt_sdl3_ResizeFromWindow( sdl, sdl->winWidth, sdl->winHgt );
            }
         }
         break;
      case GT_CLOSEMODE:
      {
         int64_t value;

         info->result = ItemPutNI( info->result, sdl->close );

         if( gtInfoInteger( info->newValue, 0, 2, &value ) )
            sdl->close = ( int )value;
         break;
      }
      case GT_MINIMIZED:
      {
         int mined = ( SDL_GetWindowFlags( sdl->window ) & SDL_WINDOW_MINIMIZED ) != 0;

         info->result = ItemPutL( info->result, mined );

         if( info->newValue )
         {
            if( ItemGetL( info->newValue ) )
            {
               SDL_MinimizeWindow( sdl->window );
               SDL_SyncWindow( sdl->window );
            }
            else if( mined )
            {
               SDL_RestoreWindow( sdl->window );
               SDL_SyncWindow( sdl->window );
            }
         }
         break;
      }
      case GT_MSGBOX:
         if( !info->newValue || IS_LOGICAL( info->newValue ) || IS_NIL( info->newValue ) )
         {
            info->result = ItemPutL( info->result, sdl->msgAlert );

            if( info->newValue && IS_LOGICAL( info->newValue ) )
               sdl->msgAlert = ItemGetL( info->newValue );
         }
         else
         {
            int button = gt_sdl3_MessageBox( sdl, info->newValue, info->newValue2 );

            info->result = ItemPutNI( info->result, button );
         }
         break;

      case GT_DISPIMAGE:
      {
         int shown = gt_sdl3_DispImage( gt, sdl, info->newValue, info->newValue2 );

         info->result = ItemPutL( info->result, shown );
         break;
      }

      default: handled = 0; break;
   }

   return IIF( handled, 1, gt_sdl3_super.Info( gt, type, info ) );
}

static int gt_sdl3_GetGfxClip( GT_SDL3 *sdl, SDL_Rect *clip )
{
   int left, top, right, bottom;

   if( sdl->clipOn )
   {
      left = MAX( sdl->clipLeft, 0 );
      top = MAX( sdl->clipTop, 0 );
      right = MIN( sdl->clipRgt, sdl->cols * GT_SDL3_CELL_WIDTH - 1 );
      bottom = MIN( sdl->clipBtm, sdl->rows * GT_SDL3_CELL_HEIGHT - 1 );
   }
   else
   {
      left = top = 0;
      right = sdl->cols * GT_SDL3_CELL_WIDTH - 1;
      bottom = sdl->rows * GT_SDL3_CELL_HEIGHT - 1;
   }

   if( left > right || top > bottom )
   {
      clip->x = clip->y = clip->w = clip->h = 0;
      return 0;
   }

   clip->x = left;
   clip->y = top;
   clip->w = right - left + 1;
   clip->h = bottom - top + 1;

   return 1;
}

static void gt_sdl3_BeginGfx( GT_SDL3 *sdl, GTSDL3_GFX_STATE *state, int useClip )
{
   SDL_Rect clip;

   state->oldTarget = SDL_GetRenderTarget( sdl->renderer );
   SDL_SetRenderTarget( sdl->renderer, sdl->screen );

   state->hadClip = SDL_RenderClipEnabled( sdl->renderer );

   if( state->hadClip )
      SDL_GetRenderClipRect( sdl->renderer, &state->oldClip );

   SDL_GetRenderDrawBlendMode( sdl->renderer, &state->oldBlend );
   SDL_GetRenderDrawColor( sdl->renderer, &state->oldRed, &state->oldGreen, &state->oldBlue, &state->oldAlpha );

   if( useClip && sdl->clipOn )
   {
      gt_sdl3_GetGfxClip( sdl, &clip );
      SDL_SetRenderClipRect( sdl->renderer, &clip );
   }
   else
      SDL_SetRenderClipRect( sdl->renderer, NULL );

   SDL_SetRenderDrawBlendMode( sdl->renderer, SDL_BLENDMODE_NONE );
}

static void gt_sdl3_EndGfx( GT_SDL3 *sdl, GTSDL3_GFX_STATE *state )
{
   SDL_SetRenderDrawColor( sdl->renderer, state->oldRed, state->oldGreen, state->oldBlue, state->oldAlpha );
   SDL_SetRenderDrawBlendMode( sdl->renderer, state->oldBlend );
   SDL_SetRenderClipRect( sdl->renderer, IIF( state->hadClip, &state->oldClip, NULL ) );
   SDL_SetRenderTarget( sdl->renderer, state->oldTarget );
   SDL_SetAtomicInt( &sdl->paint, 1 );
}

static void gt_sdl3_BeginGfxOperation( GT_SDL3 *sdl, GTSDL3_GFX_STATE *state, int useClip )
{
   SDL_Rect clip;

   if( !sdl->gfxOn )
   {
      gt_sdl3_BeginGfx( sdl, state, useClip );
      return;
   }

   SDL_SetRenderTarget( sdl->renderer, sdl->screen );

   if( useClip && sdl->clipOn )
   {
      gt_sdl3_GetGfxClip( sdl, &clip );
      SDL_SetRenderClipRect( sdl->renderer, &clip );
   }
   else
      SDL_SetRenderClipRect( sdl->renderer, NULL );

   SDL_SetRenderDrawBlendMode( sdl->renderer, SDL_BLENDMODE_NONE );
}

static void gt_sdl3_EndGfxOperation( GT_SDL3 *sdl, GTSDL3_GFX_STATE *state )
{
   if( sdl->gfxOn )
   {
      /* Do not leave a GFX clip active between VM calls: pending terminal
         redraws and asynchronous window presentation share the renderer. */
      SDL_SetRenderClipRect( sdl->renderer, NULL );
   }
   else
      gt_sdl3_EndGfx( sdl, state );
}

static SDL_Surface *gt_sdl3_ImageLoadRaw( ITEM *image )
{
   ITEM           *data;
   size_t          imageLength;
   size_t          dataLength;
   size_t          required;
   int             width;
   int             height;
   int             depth;
   int             tight, pitch;
   const void     *pixels;
   SDL_PixelFormat format;
   SDL_Surface    *surface;

   if( !image || !IS_ARRAY( image ) || ( imageLength = ArrayLen( image ) ) < 3 )
      return NULL;

   data = ArrayGetItemPtr( image, 1 );
   width = ArrayGetNI( image, 2 );
   height = ArrayGetNI( image, 3 );
   depth = IIF( imageLength == 4, ArrayGetNI( image, 4 ), 32 );
   if( width <= 0 || height <= 0 )
      return NULL;

   if( depth == 0 )
      depth = 32;
   switch( depth )
   {
      case 1: format = SDL_PIXELFORMAT_INDEX1MSB; break;
      case 16: format = SDL_PIXELFORMAT_RGB565; break;
      case 24: format = SDL_PIXELFORMAT_RGB24; break;
      case 32: format = SDL_PIXELFORMAT_XRGB8888; break;
      default: return NULL;
   }

   if( ( int64_t )width * depth > INT_MAX - 7 )
      return NULL;

   tight = ( width * depth + 7 ) / 8;
   pitch = ( tight + 3 ) & ~3;
   if( pitch <= 0 || ( size_t )height > SIZE_MAX / ( size_t )pitch )
      return NULL;

   if( data && IS_STRING( data ) )
   {
      pixels = ItemGetCPtr( data );
      dataLength = ItemGetCLen( data );

      if( dataLength == ( size_t )height * tight )
         pitch = tight;
      required = ( size_t )height * pitch;
      if( dataLength < required )
         return NULL;
   }
   else
      pixels = ItemGetPtr( data );

   if( !pixels )
      return NULL;

   surface = SDL_CreateSurfaceFrom( width, height, format, GT_SDL3_UNCONST( pixels ), pitch );

   if( surface && depth == 1 )
      SDL_CreateSurfacePalette( surface );

   return surface;
}

static int gt_sdl3_ImageDestination( GT_SDL3 *sdl, SDL_Surface *surface, ITEM *areaItem, SDL_FRect *dest )
{
   int scrWidth = sdl->cols * GT_SDL3_CELL_WIDTH;
   int scrHgt = sdl->rows * GT_SDL3_CELL_HEIGHT;

   dest->x = 0.0f;
   dest->y = 0.0f;
   dest->w = ( float )scrWidth;
   dest->h = ( float )scrHgt;

   if( areaItem && IS_ARRAY( areaItem ) )
   {
      size_t length = ArrayLen( areaItem );
      int    left, top;

      left = ArrayGetNI( areaItem, 1 );
      top = ArrayGetNI( areaItem, 2 );
      dest->x = ( float )left;
      dest->y = ( float )top;

      if( length == 2 )
      {
         int64_t width = IIF( surface, surface->w, ( int64_t )scrWidth - left );
         int64_t height = IIF( surface, surface->h, ( int64_t )scrHgt - top );

         if( width <= 0 || height <= 0 || width > INT_MAX || height > INT_MAX )
            return 0;

         dest->w = ( float )width;
         dest->h = ( float )height;
      }
      else
      {
         int64_t width, height;
         int     right, bottom;

         right = ArrayGetNI( areaItem, 3 );
         bottom = ArrayGetNI( areaItem, 4 );
         width = ( int64_t )right - left + 1;
         height = ( int64_t )bottom - top + 1;

         if( width <= 0 || height <= 0 || width > INT_MAX || height > INT_MAX )
            return 0;

         dest->w = ( float )width;
         dest->h = ( float )height;
      }
   }
   else if( surface && ItemGetL( areaItem ) )
   {
      double scaleX = ( double )scrWidth / surface->w;
      double scaleY = ( double )scrHgt / surface->h;
      double scale = MIN( scaleX, scaleY );
      int    width = MAX( ( int )SDL_floor( surface->w * scale + 0.5 ), 1 );
      int    height = MAX( ( int )SDL_floor( surface->h * scale + 0.5 ), 1 );

      dest->x = ( float )( ( scrWidth - width ) / 2 );
      dest->y = ( float )( ( scrHgt - height ) / 2 );
      dest->w = ( float )width;
      dest->h = ( float )height;
   }

   return dest->x < scrWidth && dest->y < scrHgt && dest->x + dest->w > 0.0f && dest->y + dest->h > 0.0f;
}

static int gt_sdl3_RestoreImageArea( GT_BASE *gt, GT_SDL3 *sdl, ITEM *areaItem )
{
   SDL_FRect dest;
   int       scrWidth = sdl->cols * GT_SDL3_CELL_WIDTH;
   int       scrHgt = sdl->rows * GT_SDL3_CELL_HEIGHT;
   double    rightEnd, btmEnd;
   int       left, top, right, bottom;

   if( !gt_sdl3_ImageDestination( sdl, NULL, areaItem, &dest ) )
      return 0;

   left = ( int )SDL_floor( MAX( ( double )dest.x, 0.0 ) );
   top = ( int )SDL_floor( MAX( ( double )dest.y, 0.0 ) );
   rightEnd = MIN( ( double )dest.x + dest.w, ( double )scrWidth );
   btmEnd = MIN( ( double )dest.y + dest.h, ( double )scrHgt );
   right = ( int )SDL_ceil( rightEnd ) - 1;
   bottom = ( int )SDL_ceil( btmEnd ) - 1;

   /* the pixel area in text cells */
   top /= GT_SDL3_CELL_HEIGHT;
   left /= GT_SDL3_CELL_WIDTH;
   bottom /= GT_SDL3_CELL_HEIGHT;
   right /= GT_SDL3_CELL_WIDTH;
   GTSELF_EXPOSEAREA( gt, top, left, bottom, right );
   gt_sdl3_super.Refresh( gt );

   if( GTSELF_DISPCOUNT( gt ) == 0 )
      gt_sdl3_InvalidateCanvas( sdl );

   return 1;
}

static int gt_sdl3_DispImage( GT_BASE *gt, GT_SDL3 *sdl, ITEM *image, ITEM *areaItem )
{
   SDL_Surface     *surface;
   SDL_Texture     *texture;
   SDL_FRect        dest;
   GTSDL3_GFX_STATE state;
   int              result;

   if( image && IS_STRING( image ) )
   {
      void       *stringHandle = NULL;
      size_t      length = 0;
      const char *fileName = itemGetStrUTF8( image, &stringHandle, &length );

      if( length == 0 )
      {
         xfree( stringHandle );
         return gt_sdl3_RestoreImageArea( gt, sdl, areaItem );
      }
#if SDL_VERSION_ATLEAST( 3, 4, 0 )
      surface = SDL_LoadSurface( fileName );
#else
      surface = SDL_LoadBMP( fileName );
#endif
      xfree( stringHandle );
   }
   else
      surface = gt_sdl3_ImageLoadRaw( image );

   if( !surface )
      return 0;

   if( !gt_sdl3_ImageDestination( sdl, surface, areaItem, &dest ) )
   {
      SDL_DestroySurface( surface );
      return 0;
   }

   {
      SDL_Surface *convert = SDL_ConvertSurface( surface, SDL_PIXELFORMAT_RGBA32 );

      SDL_DestroySurface( surface );
      surface = convert;
   }

   if( !surface )
      return 0;

   texture = SDL_CreateTextureFromSurface( sdl->renderer, surface );
   if( !texture )
   {
      SDL_DestroySurface( surface );
      return 0;
   }

   SDL_SetTextureBlendMode( texture, SDL_BLENDMODE_BLEND );
   SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_LINEAR );

   gt_sdl3_super.Refresh( gt );
   gt_sdl3_BeginGfx( sdl, &state, 0 );
   result = SDL_RenderTexture( sdl->renderer, texture, NULL, &dest );
   gt_sdl3_EndGfx( sdl, &state );

   if( GTSELF_DISPCOUNT( gt ) == 0 )
      gt_sdl3_InvalidateCanvas( sdl );

   SDL_DestroyTexture( texture );
   SDL_DestroySurface( surface );

   return result;
}

static void gt_sdl3_GfxLine( GT_SDL3 *sdl, const SDL_Rect *clip, int top, int left, int bottom, int right )
{
   int64_t dx, dy, error;
   int     sx, sy;

   if( !SDL_GetRectAndLineIntersection( clip, &left, &top, &right, &bottom ) )
      return;

   dx = IIF( left < right, ( int64_t )right - left, ( int64_t )left - right );
   dy = IIF( top < bottom, ( int64_t )bottom - top, ( int64_t )top - bottom );
   sx = IIF( left < right, 1, -1 );
   sy = IIF( top < bottom, 1, -1 );
   error = dx - dy;

   for( ;; )
   {
      int64_t twice;

      SDL_RenderPoint( sdl->renderer, ( float )left, ( float )top );

      if( left == right && top == bottom )
         break;

      twice = error * 2;

      if( twice > -dy )
      {
         error -= dy;
         left += sx;
      }

      if( twice < dx )
      {
         error += dx;
         top += sy;
      }
   }
}

static void gt_sdl3_GfxFilledRect( GT_SDL3 *sdl, const SDL_Rect *clip, int top, int left, int bottom, int right )
{
   SDL_FRect rect;
   int       value;

   if( top > bottom )
   {
      value = top;
      top = bottom;
      bottom = value;
   }

   if( left > right )
   {
      value = left;
      left = right;
      right = value;
   }

   top = MAX( top, clip->y );
   left = MAX( left, clip->x );
   bottom = MIN( bottom, clip->y + clip->h - 1 );
   right = MIN( right, clip->x + clip->w - 1 );

   if( top > bottom || left > right )
      return;

   rect.x = ( float )left;
   rect.y = ( float )top;
   rect.w = ( float )( right - left + 1 );
   rect.h = ( float )( bottom - top + 1 );
   SDL_RenderFillRect( sdl->renderer, &rect );
}

static void gt_sdl3_GfxRect( GT_SDL3 *sdl, const SDL_Rect *clip, int top, int left, int bottom, int right )
{
   int value;

   if( top > bottom )
   {
      value = top;
      top = bottom;
      bottom = value;
   }

   if( left > right )
   {
      value = left;
      left = right;
      right = value;
   }

   gt_sdl3_GfxLine( sdl, clip, top, left, top, right );
   gt_sdl3_GfxLine( sdl, clip, bottom, left, bottom, right );
   gt_sdl3_GfxLine( sdl, clip, top, left, bottom, left );
   gt_sdl3_GfxLine( sdl, clip, top, right, bottom, right );
}

static int gt_sdl3_ClampInt( int64_t value )
{
   if( value < INT_MIN )
      return INT_MIN;

   if( value > INT_MAX )
      return INT_MAX;

   return ( int )value;
}

static void gt_sdl3_GfxEllipse( GT_SDL3 *sdl, const SDL_Rect *clip, int centerY, int centerX, int radiusY, int radiusX,
                                int filled )
{
   int64_t start, end;
   int     position;

   if( radiusY < 0 || radiusX < 0 )
      return;

   if( radiusY == 0 )
   {
      int left = gt_sdl3_ClampInt( ( int64_t )centerX - radiusX );
      int right = gt_sdl3_ClampInt( ( int64_t )centerX + radiusX );

      gt_sdl3_GfxLine( sdl, clip, centerY, left, centerY, right );
      return;
   }

   if( radiusX == 0 )
   {
      int top = gt_sdl3_ClampInt( ( int64_t )centerY - radiusY );
      int bottom = gt_sdl3_ClampInt( ( int64_t )centerY + radiusY );

      gt_sdl3_GfxLine( sdl, clip, top, centerX, bottom, centerX );
      return;
   }

   start = MAX( ( int64_t )clip->y, ( int64_t )centerY - radiusY );
   end = MIN( ( int64_t )clip->y + clip->h - 1, ( int64_t )centerY + radiusY );

   for( position = ( int )start; position <= ( int )end; ++position )
   {
      double  ratio = ( ( double )position - centerY ) / radiusY;
      double  value = 1.0 - ratio * ratio;
      int     offset = ( int )SDL_floor( radiusX * SDL_sqrt( MAX( value, 0.0 ) ) + 0.5 );
      int64_t left = ( int64_t )centerX - offset;
      int64_t right = ( int64_t )centerX + offset;

      if( filled )
         gt_sdl3_GfxLine( sdl, clip, position, gt_sdl3_ClampInt( left ), position, gt_sdl3_ClampInt( right ) );
      else
      {
         SDL_RenderPoint( sdl->renderer, ( float )left, ( float )position );

         if( right != left )
            SDL_RenderPoint( sdl->renderer, ( float )right, ( float )position );
      }
   }

   if( !filled )
   {
      start = MAX( ( int64_t )clip->x, ( int64_t )centerX - radiusX );
      end = MIN( ( int64_t )clip->x + clip->w - 1, ( int64_t )centerX + radiusX );

      for( position = ( int )start; position <= ( int )end; ++position )
      {
         double  ratio = ( ( double )position - centerX ) / radiusX;
         double  value = 1.0 - ratio * ratio;
         int     offset = ( int )SDL_floor( radiusY * SDL_sqrt( MAX( value, 0.0 ) ) + 0.5 );
         int64_t top = ( int64_t )centerY - offset;
         int64_t bottom = ( int64_t )centerY + offset;

         SDL_RenderPoint( sdl->renderer, ( float )position, ( float )top );

         if( bottom != top )
            SDL_RenderPoint( sdl->renderer, ( float )position, ( float )bottom );
      }
   }
}

static Uint32 *gt_sdl3_SurfacePixel( SDL_Surface *surface, int x, int y )
{
   return &( ( Uint32 * )( ( Uint8 * )surface->pixels + y * surface->pitch ) )[x];
}

static int gt_sdl3_GfxFloodFill( GT_SDL3 *sdl, const SDL_Rect *clip, int startY, int startX, int color )
{
   SDL_Surface                  *readback;
   SDL_Surface                  *surface;
   SDL_Texture                  *texture;
   SDL_FRect                     dest;
   size_t                       *stack;
   size_t                        used = 0;
   Uint32                        srcColor, dstColor;
   int                           result;
   Uint8                         red = ( Uint8 )( ( color >> 16 ) & 0xFF );
   Uint8                         green = ( Uint8 )( ( color >> 8 ) & 0xFF );
   Uint8                         blue = ( Uint8 )( color & 0xFF );
   const SDL_PixelFormatDetails *format = SDL_GetPixelFormatDetails( SDL_PIXELFORMAT_RGBA32 );

   if( startX < clip->x || startX >= clip->x + clip->w || startY < clip->y || startY >= clip->y + clip->h )
      return 1;

   readback = SDL_RenderReadPixels( sdl->renderer, NULL );
   if( !readback )
      return 0;

   surface = SDL_ConvertSurface( readback, SDL_PIXELFORMAT_RGBA32 );
   SDL_DestroySurface( readback );
   if( !surface )
      return 0;

   srcColor = *gt_sdl3_SurfacePixel( surface, startX, startY );
   dstColor = SDL_MapRGBA( format, NULL, red, green, blue, SDL_ALPHA_OPAQUE );
   if( srcColor == dstColor )
   {
      SDL_DestroySurface( surface );
      return 1;
   }

   stack = ( size_t * )xgrabArray( ( size_t )surface->w * surface->h, sizeof( size_t ) );
   *gt_sdl3_SurfacePixel( surface, startX, startY ) = dstColor;
   stack[used++] = ( size_t )startY * surface->w + startX;

   while( used > 0 )
   {
      size_t index = stack[--used];
      int    x = ( int )( index % surface->w );
      int    y = ( int )( index / surface->w );

#define GT_SDL3_FLOOD_NEIGHBOR( nx, ny )                                                                                \
   do                                                                                                                  \
   {                                                                                                                   \
      Uint32 *pixel = gt_sdl3_SurfacePixel( surface, ( nx ), ( ny ) );                                                 \
      if( *pixel == srcColor )                                                                                         \
      {                                                                                                                \
         *pixel = dstColor;                                                                                            \
         stack[used++] = ( size_t )( ny ) * surface->w + ( nx );                                                       \
      }                                                                                                                \
   } while( 0 )

      if( x > clip->x )
         GT_SDL3_FLOOD_NEIGHBOR( x - 1, y );
      if( x + 1 < clip->x + clip->w )
         GT_SDL3_FLOOD_NEIGHBOR( x + 1, y );
      if( y > clip->y )
         GT_SDL3_FLOOD_NEIGHBOR( x, y - 1 );
      if( y + 1 < clip->y + clip->h )
         GT_SDL3_FLOOD_NEIGHBOR( x, y + 1 );

#undef GT_SDL3_FLOOD_NEIGHBOR
   }

   texture = SDL_CreateTextureFromSurface( sdl->renderer, surface );
   dest.x = dest.y = 0.0f;
   dest.w = ( float )surface->w;
   dest.h = ( float )surface->h;
   SDL_SetTextureBlendMode( texture, SDL_BLENDMODE_NONE );
   SDL_SetTextureScaleMode( texture, SDL_SCALEMODE_NEAREST );
   result = SDL_RenderTexture( sdl->renderer, texture, NULL, &dest );
   SDL_DestroyTexture( texture );
   xfree( stack );
   SDL_DestroySurface( surface );

   return result;
}

static int gt_sdl3_GfxGetPixel( GT_BASE *gt, GT_SDL3 *sdl, int top, int left )
{
   GTSDL3_GFX_STATE state;
   SDL_Surface     *surface;
   SDL_Rect         rect = { left, top, 1, 1 };
   Uint8            red = 0, green = 0, blue = 0;

   if( top < 0 || left < 0 || top >= sdl->rows * GT_SDL3_CELL_HEIGHT || left >= sdl->cols * GT_SDL3_CELL_WIDTH )
      return 0;

   gt_sdl3_super.Refresh( gt );
   gt_sdl3_BeginGfxOperation( sdl, &state, 0 );
   surface = SDL_RenderReadPixels( sdl->renderer, &rect );
   if( !surface || !SDL_ReadSurfacePixel( surface, 0, 0, &red, &green, &blue, NULL ) )
      red = green = blue = 0;
   SDL_DestroySurface( surface );
   gt_sdl3_EndGfxOperation( sdl, &state );

   return ( red << 16 ) | ( green << 8 ) | blue;
}

static int gt_sdl3_GfxDraw( GT_BASE *gt, GT_SDL3 *sdl, int type, int top, int left, int bottom, int right, int color )
{
   GTSDL3_GFX_STATE state;
   SDL_Rect         clip;
   int              hasClip;
   int              result;
   int              drawColor = color;

   if( type == GFX_PUTPIXEL || type == GFX_FLOODFILL )
      drawColor = bottom;

   gt_sdl3_super.Refresh( gt );
   gt_sdl3_BeginGfxOperation( sdl, &state, type != GFX_FLOODFILL );

   hasClip = gt_sdl3_GetGfxClip( sdl, &clip );

   if( !hasClip )
      result = 1;
   else if( type == GFX_FLOODFILL )
      result = gt_sdl3_GfxFloodFill( sdl, &clip, top, left, drawColor );
   else
   {
      Uint8 red = ( Uint8 )( drawColor >> 16 );
      Uint8 green = ( Uint8 )( drawColor >> 8 );
      Uint8 blue = ( Uint8 )drawColor;

      SDL_SetRenderDrawColor( sdl->renderer, red, green, blue, SDL_ALPHA_OPAQUE );
      result = 1;

      switch( type )
      {
         case GFX_PUTPIXEL: result = SDL_RenderPoint( sdl->renderer, ( float )left, ( float )top ); break;
         case GFX_LINE: gt_sdl3_GfxLine( sdl, &clip, top, left, bottom, right ); break;
         case GFX_RECT: gt_sdl3_GfxRect( sdl, &clip, top, left, bottom, right ); break;
         case GFX_FILLEDRECT: gt_sdl3_GfxFilledRect( sdl, &clip, top, left, bottom, right ); break;
         case GFX_ELLIPSE: gt_sdl3_GfxEllipse( sdl, &clip, top, left, bottom, right, 0 ); break;
         case GFX_FILLEDELLIPSE: gt_sdl3_GfxEllipse( sdl, &clip, top, left, bottom, right, 1 ); break;
      }
   }

   gt_sdl3_EndGfxOperation( sdl, &state );

   return result;
}

static int gt_sdl3_gfPrimitive( GT_BASE *gt, int type, int top, int left, int bottom, int right, int color )
{
   GT_SDL3 *sdl = GT_SDL3_GET( gt );
   int     handled = 1;
   int     result = 0;

   switch( type )
   {
      case GFX_ACQUIRESCREEN:
         gt_sdl3_super.Refresh( gt );

         if( sdl->gfxDepth == 0 )
         {
            gt_sdl3_BeginGfx( sdl, &sdl->gfxState, 0 );
            sdl->gfxOn = 1;
         }

         ++sdl->gfxDepth;
         GTSELF_DISPBEGIN( gt );
         result = 1;
         break;
      case GFX_RELEASESCREEN:
         if( sdl->gfxDepth > 0 )
         {
            --sdl->gfxDepth;

            if( sdl->gfxDepth == 0 && sdl->gfxOn )
            {
               gt_sdl3_EndGfx( sdl, &sdl->gfxState );
               sdl->gfxOn = 0;
            }
         }

         result = 1;
         GTSELF_DISPEND( gt );
         break;

      case GFX_MAKECOLOR:
      {
         int red = MIN( MAX( top, 0 ), 255 );
         int green = MIN( MAX( left, 0 ), 255 );
         int blue = MIN( MAX( bottom, 0 ), 255 );

         result = ( red << 16 ) | ( green << 8 ) | blue;
         break;
      }

      case GFX_CLIPTOP: result    = sdl->clipTop;  break;
      case GFX_CLIPLEFT: result   = sdl->clipLeft; break;
      case GFX_CLIPBOTTOM: result = sdl->clipBtm;  break;
      case GFX_CLIPRIGHT: result  = sdl->clipRgt;  break;
      case GFX_SETCLIP:
         /* hbgfx.ch defines inclusive top, left, bottom and right
          * coordinates, consistently with GTALLEG and all other
          * coordinate-based GFX_* primitives. */
         if( top == 0 && left == 0 && bottom == 0 && right == 0 )
         {
            sdl->clipTop = 0;
            sdl->clipLeft = 0;
            sdl->clipBtm = 0;
            sdl->clipRgt = 0;
            sdl->clipOn = 0;
         }
         else
         {
            sdl->clipTop = MIN( top, bottom );
            sdl->clipLeft = MIN( left, right );
            sdl->clipBtm = MAX( top, bottom );
            sdl->clipRgt = MAX( left, right );
            sdl->clipOn = 1;
         }

         result = 1;
         break;

      /* SDL3 implements the portable SOLID drawing mode. */
      case GFX_DRAWINGMODE: result = GFX_MODE_SOLID; break;

      case GFX_GETPIXEL: result = gt_sdl3_GfxGetPixel( gt, sdl, top, left ); break;
      case GFX_PUTPIXEL:
      case GFX_LINE:
      case GFX_RECT:
      case GFX_FILLEDRECT:
      case GFX_ELLIPSE:
      case GFX_FILLEDELLIPSE:
      case GFX_FLOODFILL: result = gt_sdl3_GfxDraw( gt, sdl, type, top, left, bottom, right, color ); break;

      default: handled = 0; break;
   }

   return IIF( handled, result, gt_sdl3_super.GfxPrimitive( gt, type, top, left, bottom, right, color ) );
}

static void gt_sdl3_gfText( GT_BASE *gt, int top, int startLeft, const char *text, int color, int size, int charWidth )
{
   GT_SDL3          *sdl = GT_SDL3_GET( gt );
   int              scrWidth = sdl->cols * GT_SDL3_CELL_WIDTH;
   int              scrHgt = sdl->rows * GT_SDL3_CELL_HEIGHT;
   int              height = IIF( size == 0, GT_SDL3_CELL_HEIGHT, MIN( size, scrHgt ) );
   int              width = IIF( charWidth == 0, MAX( height / 2, 1 ), MIN( charWidth, scrWidth ) );
   GTSDL3_GFX_STATE state;
   uint16_t         stackBuf[GT_SDL3_GFX_TEXT_STACK];
   size_t           srcLen = strlen( text );
   uint16_t        *wideText;
   size_t           length;
   size_t           index;
   int64_t          left = startLeft;

   if( ( int64_t )top + height <= 0 || top >= scrHgt )
      return;

   wideText = stackBuf;
   if( srcLen >= GT_SDL3_GFX_TEXT_STACK )
      wideText = ( uint16_t * )xgrabArray( srcLen + 1, sizeof( uint16_t ) );
      
   length = utf8ToU16( text, srcLen, wideText, srcLen + 1 );
   gt_sdl3_super.Refresh( gt );
   gt_sdl3_BeginGfxOperation( sdl, &state, 1 );
   SDL_SetTextureColorMod( sdl->font, ( Uint8 )( color >> 16 ), ( Uint8 )( color >> 8 ), ( Uint8 )color );
   sdl->fgColor = -1;

   for( index = 0; index < length && left < scrWidth; ++index, left += width )
   {
      if( wideText[index] == '\r' || wideText[index] == '\n' )
         break;
      if( left + width > 0 )
         gt_sdl3_DrawGlyph( sdl, wideText[index], top, ( int )left, height, width );
   }

   gt_sdl3_EndGfxOperation( sdl, &state );

   if( wideText != stackBuf )
      xfree( wideText );
}

static int gt_sdl3_FuncInit( GT_FUNCS *funcs )
{
   funcs->Init             = gt_sdl3_Init;
   funcs->Exit             = gt_sdl3_Exit;
   funcs->SetMode          = gt_sdl3_SetMode;
   funcs->Redraw           = gt_sdl3_Redraw;
   funcs->Refresh          = gt_sdl3_Refresh;
   funcs->Version          = gt_sdl3_Version;
   funcs->Info             = gt_sdl3_Info;
   funcs->Alert            = gt_sdl3_Alert;
   funcs->ReadKey          = gt_sdl3_ReadKey;
   funcs->TrueColor        = gt_sdl3_TrueColor;
   funcs->MouseIsPresent   = gt_sdl3_mouse_IsPresent;
   funcs->MouseGetPos      = gt_sdl3_mouse_GetPos;
   funcs->MouseSetPos      = gt_sdl3_mouse_SetPos;
   funcs->MouseButtonState = gt_sdl3_mouse_ButtonState;
   funcs->MouseCountButton = gt_sdl3_mouse_CountButton;
   funcs->MouseSetCursor   = gt_sdl3_mouse_SetCursor;
   funcs->GfxPrimitive     = gt_sdl3_gfPrimitive;
   funcs->GfxText          = gt_sdl3_gfText;

   return 1;
}

static const GT_INIT gt_sdl3_driverInit = { "SDL3", gt_sdl3_FuncInit, &gt_sdl3_super, &gt_sdl3_id };

static void __attribute__( ( constructor ) ) gt_sdl3_Register( void )
{
   gtRegister( &gt_sdl3_driverInit );
}

/* REQUEST GTSDL3 links the driver into the program */
FUNC( GTSDL3 )
{
   UNUSED( ctx );
}
