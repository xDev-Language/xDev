/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev Runtime
 * File......: xdev-gt-common.c
 *
 */

#include "terminal.h"
#include "xdev-ct.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------------------------------------
   Tables of the drivers
   --------------------------------------------------------------------------------------------- */

/* GT_FONTA_DRAWBOX: the arms of the box drawing characters U+2500 to U+257F, two bits for each
   arm from the centre of the cell (up, right, down, left): 0 none, 1 light, 2 heavy, 3 double.
   Dashed lines, arcs and diagonals take their arms from here and are drawn separately. */
#define GT_BOX_ARMS( up, right, down, left ) ( ( up ) | ( right ) << 2 | ( down ) << 4 | ( left ) << 6 )
const uint8_t gtBoxArms[0x80] = {
   GT_BOX_ARMS( 0, 1, 0, 1 ),
   GT_BOX_ARMS( 0, 2, 0, 2 ),
   GT_BOX_ARMS( 1, 0, 1, 0 ),
   GT_BOX_ARMS( 2, 0, 2, 0 ), /* ─ ━ │ ┃ */
   GT_BOX_ARMS( 0, 1, 0, 1 ),
   GT_BOX_ARMS( 0, 2, 0, 2 ),
   GT_BOX_ARMS( 1, 0, 1, 0 ),
   GT_BOX_ARMS( 2, 0, 2, 0 ), /* ┄ ┅ ┆ ┇ */
   GT_BOX_ARMS( 0, 1, 0, 1 ),
   GT_BOX_ARMS( 0, 2, 0, 2 ),
   GT_BOX_ARMS( 1, 0, 1, 0 ),
   GT_BOX_ARMS( 2, 0, 2, 0 ), /* ┈ ┉ ┊ ┋ */
   GT_BOX_ARMS( 0, 1, 1, 0 ),
   GT_BOX_ARMS( 0, 2, 1, 0 ),
   GT_BOX_ARMS( 0, 1, 2, 0 ),
   GT_BOX_ARMS( 0, 2, 2, 0 ), /* ┌ ┍ ┎ ┏ */
   GT_BOX_ARMS( 0, 0, 1, 1 ),
   GT_BOX_ARMS( 0, 0, 1, 2 ),
   GT_BOX_ARMS( 0, 0, 2, 1 ),
   GT_BOX_ARMS( 0, 0, 2, 2 ), /* ┐ ┑ ┒ ┓ */
   GT_BOX_ARMS( 1, 1, 0, 0 ),
   GT_BOX_ARMS( 1, 2, 0, 0 ),
   GT_BOX_ARMS( 2, 1, 0, 0 ),
   GT_BOX_ARMS( 2, 2, 0, 0 ), /* └ ┕ ┖ ┗ */
   GT_BOX_ARMS( 1, 0, 0, 1 ),
   GT_BOX_ARMS( 1, 0, 0, 2 ),
   GT_BOX_ARMS( 2, 0, 0, 1 ),
   GT_BOX_ARMS( 2, 0, 0, 2 ), /* ┘ ┙ ┚ ┛ */
   GT_BOX_ARMS( 1, 1, 1, 0 ),
   GT_BOX_ARMS( 1, 2, 1, 0 ),
   GT_BOX_ARMS( 2, 1, 1, 0 ),
   GT_BOX_ARMS( 1, 1, 2, 0 ), /* ├ ┝ ┞ ┟ */
   GT_BOX_ARMS( 2, 1, 2, 0 ),
   GT_BOX_ARMS( 2, 2, 1, 0 ),
   GT_BOX_ARMS( 1, 2, 2, 0 ),
   GT_BOX_ARMS( 2, 2, 2, 0 ), /* ┠ ┡ ┢ ┣ */
   GT_BOX_ARMS( 1, 0, 1, 1 ),
   GT_BOX_ARMS( 1, 0, 1, 2 ),
   GT_BOX_ARMS( 2, 0, 1, 1 ),
   GT_BOX_ARMS( 1, 0, 2, 1 ), /* ┤ ┥ ┦ ┧ */
   GT_BOX_ARMS( 2, 0, 2, 1 ),
   GT_BOX_ARMS( 2, 0, 1, 2 ),
   GT_BOX_ARMS( 1, 0, 2, 2 ),
   GT_BOX_ARMS( 2, 0, 2, 2 ), /* ┨ ┩ ┪ ┫ */
   GT_BOX_ARMS( 0, 1, 1, 1 ),
   GT_BOX_ARMS( 0, 1, 1, 2 ),
   GT_BOX_ARMS( 0, 2, 1, 1 ),
   GT_BOX_ARMS( 0, 2, 1, 2 ), /* ┬ ┭ ┮ ┯ */
   GT_BOX_ARMS( 0, 1, 2, 1 ),
   GT_BOX_ARMS( 0, 1, 2, 2 ),
   GT_BOX_ARMS( 0, 2, 2, 1 ),
   GT_BOX_ARMS( 0, 2, 2, 2 ), /* ┰ ┱ ┲ ┳ */
   GT_BOX_ARMS( 1, 1, 0, 1 ),
   GT_BOX_ARMS( 1, 1, 0, 2 ),
   GT_BOX_ARMS( 1, 2, 0, 1 ),
   GT_BOX_ARMS( 1, 2, 0, 2 ), /* ┴ ┵ ┶ ┷ */
   GT_BOX_ARMS( 2, 1, 0, 1 ),
   GT_BOX_ARMS( 2, 1, 0, 2 ),
   GT_BOX_ARMS( 2, 2, 0, 1 ),
   GT_BOX_ARMS( 2, 2, 0, 2 ), /* ┸ ┹ ┺ ┻ */
   GT_BOX_ARMS( 1, 1, 1, 1 ),
   GT_BOX_ARMS( 1, 1, 1, 2 ),
   GT_BOX_ARMS( 1, 2, 1, 1 ),
   GT_BOX_ARMS( 1, 2, 1, 2 ), /* ┼ ┽ ┾ ┿ */
   GT_BOX_ARMS( 2, 1, 1, 1 ),
   GT_BOX_ARMS( 1, 1, 2, 1 ),
   GT_BOX_ARMS( 2, 1, 2, 1 ),
   GT_BOX_ARMS( 2, 1, 1, 2 ), /* ╀ ╁ ╂ ╃ */
   GT_BOX_ARMS( 2, 2, 1, 1 ),
   GT_BOX_ARMS( 1, 1, 2, 2 ),
   GT_BOX_ARMS( 1, 2, 2, 1 ),
   GT_BOX_ARMS( 2, 2, 1, 2 ), /* ╄ ╅ ╆ ╇ */
   GT_BOX_ARMS( 1, 2, 2, 2 ),
   GT_BOX_ARMS( 2, 1, 2, 2 ),
   GT_BOX_ARMS( 2, 2, 2, 1 ),
   GT_BOX_ARMS( 2, 2, 2, 2 ), /* ╈ ╉ ╊ ╋ */
   GT_BOX_ARMS( 0, 1, 0, 1 ),
   GT_BOX_ARMS( 0, 2, 0, 2 ),
   GT_BOX_ARMS( 1, 0, 1, 0 ),
   GT_BOX_ARMS( 2, 0, 2, 0 ), /* ╌ ╍ ╎ ╏ */
   GT_BOX_ARMS( 0, 3, 0, 3 ),
   GT_BOX_ARMS( 3, 0, 3, 0 ),
   GT_BOX_ARMS( 0, 3, 1, 0 ),
   GT_BOX_ARMS( 0, 1, 3, 0 ), /* ═ ║ ╒ ╓ */
   GT_BOX_ARMS( 0, 3, 3, 0 ),
   GT_BOX_ARMS( 0, 0, 1, 3 ),
   GT_BOX_ARMS( 0, 0, 3, 1 ),
   GT_BOX_ARMS( 0, 0, 3, 3 ), /* ╔ ╕ ╖ ╗ */
   GT_BOX_ARMS( 1, 3, 0, 0 ),
   GT_BOX_ARMS( 3, 1, 0, 0 ),
   GT_BOX_ARMS( 3, 3, 0, 0 ),
   GT_BOX_ARMS( 1, 0, 0, 3 ), /* ╘ ╙ ╚ ╛ */
   GT_BOX_ARMS( 3, 0, 0, 1 ),
   GT_BOX_ARMS( 3, 0, 0, 3 ),
   GT_BOX_ARMS( 1, 3, 1, 0 ),
   GT_BOX_ARMS( 3, 1, 3, 0 ), /* ╜ ╝ ╞ ╟ */
   GT_BOX_ARMS( 3, 3, 3, 0 ),
   GT_BOX_ARMS( 1, 0, 1, 3 ),
   GT_BOX_ARMS( 3, 0, 3, 1 ),
   GT_BOX_ARMS( 3, 0, 3, 3 ), /* ╠ ╡ ╢ ╣ */
   GT_BOX_ARMS( 0, 3, 1, 3 ),
   GT_BOX_ARMS( 0, 1, 3, 1 ),
   GT_BOX_ARMS( 0, 3, 3, 3 ),
   GT_BOX_ARMS( 1, 3, 0, 3 ), /* ╤ ╥ ╦ ╧ */
   GT_BOX_ARMS( 3, 1, 0, 1 ),
   GT_BOX_ARMS( 3, 3, 0, 3 ),
   GT_BOX_ARMS( 1, 3, 1, 3 ),
   GT_BOX_ARMS( 3, 1, 3, 1 ), /* ╨ ╩ ╪ ╫ */
   GT_BOX_ARMS( 3, 3, 3, 3 ),
   GT_BOX_ARMS( 0, 1, 1, 0 ),
   GT_BOX_ARMS( 0, 0, 1, 1 ),
   GT_BOX_ARMS( 1, 0, 0, 1 ), /* ╬ ╭ ╮ ╯ */
   GT_BOX_ARMS( 1, 1, 0, 0 ),
   0,
   0,
   0, /* ╰ ╱ ╲ ╳ */
   GT_BOX_ARMS( 0, 0, 0, 1 ),
   GT_BOX_ARMS( 1, 0, 0, 0 ),
   GT_BOX_ARMS( 0, 1, 0, 0 ),
   GT_BOX_ARMS( 0, 0, 1, 0 ), /* ╴ ╵ ╶ ╷ */
   GT_BOX_ARMS( 0, 0, 0, 2 ),
   GT_BOX_ARMS( 2, 0, 0, 0 ),
   GT_BOX_ARMS( 0, 2, 0, 0 ),
   GT_BOX_ARMS( 0, 0, 2, 0 ), /* ╸ ╹ ╺ ╻ */
   GT_BOX_ARMS( 0, 2, 0, 1 ),
   GT_BOX_ARMS( 1, 0, 2, 0 ),
   GT_BOX_ARMS( 0, 1, 0, 2 ),
   GT_BOX_ARMS( 2, 0, 1, 0 ) /* ╼ ╽ ╾ ╿ */
};
#undef GT_BOX_ARMS

/* GT_FONTA_DRAWBOX: quadrants of U+2596 to U+259F, 1 upper left, 2 upper right, 4 lower left,
   8 lower right */
const uint8_t gtBoxQuadrants[10] = { 4, 8, 1, 13, 9, 7, 11, 2, 6, 14 };

/* The default palette of the drivers: red, green and blue of the 16 colors */
const uint8_t gtDefaultColors[16][3] = {
   { 0, 0, 0 },     { 0, 0, 170 },     { 0, 170, 0 },    { 0, 170, 170 },  { 170, 0, 0 },   { 170, 0, 170 },
   { 170, 85, 0 },  { 170, 170, 170 }, { 85, 85, 85 },   { 85, 85, 255 },  { 85, 255, 85 }, { 85, 255, 255 },
   { 255, 85, 85 }, { 255, 85, 255 },  { 255, 255, 85 }, { 255, 255, 255 }
};

/* The four neighbours visited by GFX_FLOODFILL */
const int gtFloodDX[4] = { -1, 1, 0, 0 };
const int gtFloodDY[4] = { 0, 0, -1, 1 };

/* ---------------------------------------------------------------------------------------------
   Shared by the drivers
   --------------------------------------------------------------------------------------------- */

/* A palette color as GT_PALETTE gives it: 0x00BBGGRR */
int gtPaletteValue( const uint8_t color[3] )
{
   return ( int )color[0] | ( ( int )color[1] << 8 ) | ( ( int )color[2] << 16 );
}

/* Change a palette color to value 0x00BBGGRR of GT_PALETTE, 1 when it changed, 0 for the same color or a
   value outside 0 to 0xFFFFFF */
int gtSetPaletteValue( uint8_t color[3], int64_t value )
{
   if( value < 0 || value > 0xFFFFFF || value == gtPaletteValue( color ) )
      return 0;

   color[0] = ( uint8_t )value;
   color[1] = ( uint8_t )( value >> 8 );
   color[2] = ( uint8_t )( value >> 16 );

   return 1;
}

/* GT_PALETTE as 0x00BBGGRR: nIndex gives one color and nNew changes it, otherwise the result is the
   whole palette and aNew of 16 colors changes it, -1 for wrong arguments, 1 when the palette changed,
   otherwise 0 */
int gtInfoPalette( GT_INFO *info, uint8_t colors[16][3] )
{
   int     index;
   int64_t value;
   int     changed = 0;

   if( info->newValue && IS_NUMERIC( info->newValue ) )
   {
      if( !gtInfoInteger( info->newValue, 0, 15, &value ) )
         return -1;

      index = ( int )value;
      info->result = ItemPutNI( info->result, gtPaletteValue( colors[index] ) );
      if( gtInfoInteger( info->newValue2, 0, 0xFFFFFF, &value ) )
         changed = gtSetPaletteValue( colors[index], value );

      return changed;
   }

   if( !info->result )
      info->result = ItemNew( NULL );
   ArrayNew( info->result, 16 );
   for( index = 0; index < 16; ++index )
      ArraySetNI( info->result, index + 1, gtPaletteValue( colors[index] ) );

   if( info->newValue )
   {
      int64_t values[16];

      if( !IS_ARRAY( info->newValue ) || ArrayLen( info->newValue ) != 16 )
         return -1;

      for( index = 0; index < 16; ++index )
      {
         if( !gtInfoInteger( ArrayGetItemPtr( info->newValue, index + 1 ), 0, 0xFFFFFF, &values[index] ) )
            return -1;
      }

      for( index = 0; index < 16; ++index )
         changed |= gtSetPaletteValue( colors[index], values[index] );
   }

   return changed;
}

/* The colors of a cell as 0xRRGGBB: the 24-bit colors of DispOutAtExt() and DispBoxExt(), otherwise the
   palette entries of its color attribute */
void gtCellColors( GT_BASE *gt, uint8_t colors[16][3], int row, int col, int color, uint32_t *fore, uint32_t *back )
{
   const GT_CELL *cell = &gt->screenBuffer[( size_t )row * gt->cols + col];
   const uint8_t *rgb;

   rgb = colors[color & 0x0F];
   *fore = cell->foreground;
   if( *fore == GT_RGB_DEFAULT )
      *fore = ( uint32_t )rgb[0] << 16 | ( uint32_t )rgb[1] << 8 | rgb[2];

   rgb = colors[( color >> 4 ) & 0x0F];
   *back = cell->background;
   if( *back == GT_RGB_DEFAULT )
      *back = ( uint32_t )rgb[0] << 16 | ( uint32_t )rgb[1] << 8 | rgb[2];
}

/* A gtInfo() number from minimum to maximum, 0 when the item is not one */
int gtInfoInteger( ITEM *item, int minimum, int maximum, int64_t *value )
{
   double number;

   if( !item || !IS_NUMERIC( item ) )
      return 0;

   number = ItemGetND( item );
   if( !isfinite( number ) || number < minimum || number > maximum )
      return 0;

   *value = ( int64_t )number;

   return 1;
}

/* A gtInfo() result of two numbers { first, second } */
void gtInfoPairResult( GT_INFO *info, int first, int second )
{
   if( !info->result )
      info->result = ItemNew( NULL );
   ArrayNew( info->result, 2 );
   ArraySetNI( info->result, 1, first );
   ArraySetNI( info->result, 2, second );
}

/* GFX_ELLIPSE: the half width of the ellipse at position, radius along the axis of position and
   otherRadius across it */
int64_t gtEllipseOffset( int64_t position, int center, int radius, int otherRadius )
{
   int64_t     distance = llabs( position - center );
   long double span = sqrtl( ( long double )( radius - distance ) * ( radius + distance ) );

   return ( int64_t )floorl( span * otherRadius / radius + 0.5L );
}

/* The pictures of GtSetGlyph(), ascending by character, one set for all the screens, as a font */
static GT_GLYPH *gtGlyphs;
static int       gtGlyphCount;

/* The position of a character among the pictures, or the position where it belongs */
static int gtGlyphIndex( int code, int *found )
{
   int low = 0, high = gtGlyphCount;

   while( low < high )
   {
      int middle = ( low + high ) / 2;

      if( gtGlyphs[middle].code < code )
         low = middle + 1;
      else
         high = middle;
   }

   *found = low < gtGlyphCount && gtGlyphs[low].code == code;

   return low;
}

/* The picture of a character, NULL for a character drawn from the font */
const GT_GLYPH *gtGlyphFind( uint16_t code )
{
   int found, index;

   if( !gtGlyphCount || code < gtGlyphs[0].code || code > gtGlyphs[gtGlyphCount - 1].code )
      return NULL;

   index = gtGlyphIndex( code, &found );

   return IIF( found, &gtGlyphs[index], NULL );
}

/* GtSetGlyph(): picture has width * height characters, row by row, a space or a dot for a pixel of the
   background, NULL gives the character back to the font. The driver that draws pictures answers
   GT_FONTGLYPH with .T., and the cells are then drawn again. */
int gtGlyphSet( int code, int width, int height, const char *picture )
{
   ITEM character = ITEM_NIL_INIT;
   ITEM result = ITEM_NIL_INIT;
   int  found, index, drawn;

   if( code <= 0 || code > 0xFFFF )
      return 0;

   index = gtGlyphIndex( code, &found );
   if( picture )
   {
      size_t   size, pixel;
      uint8_t *pixels;

      if( width < 1 || width > GT_GLYPH_MAX || height < 1 || height > GT_GLYPH_MAX )
         return 0;

      size = ( size_t )width * height;
      if( strlen( picture ) < size )
         return 0;

      pixels = ( uint8_t * )xgrab( size );
      for( pixel = 0; pixel < size; ++pixel )
         pixels[pixel] = picture[pixel] != ' ' && picture[pixel] != '.';

      if( found )
         xfree( gtGlyphs[index].pixels );
      else
      {
         gtGlyphs = ( GT_GLYPH * )xrealloc( gtGlyphs, ( ( size_t )gtGlyphCount + 1 ) * sizeof( GT_GLYPH ) );
         memmove( &gtGlyphs[index + 1], &gtGlyphs[index], ( size_t )( gtGlyphCount - index ) * sizeof( GT_GLYPH ) );
         ++gtGlyphCount;
      }

      gtGlyphs[index].code = ( uint16_t )code;
      gtGlyphs[index].width = width;
      gtGlyphs[index].height = height;
      gtGlyphs[index].pixels = pixels;
   }
   else if( found )
   {
      xfree( gtGlyphs[index].pixels );
      --gtGlyphCount;
      memmove( &gtGlyphs[index], &gtGlyphs[index + 1], ( size_t )( gtGlyphCount - index ) * sizeof( GT_GLYPH ) );
   }

   ItemPutNI( &character, code );
   gtInfo( GT_FONTGLYPH, &character, NULL, &result );
   drawn = IS_LOGICAL( &result ) && ItemGetL( &result );
   ItemClear( &result );
   if( drawn )
   {
      /* the cells are drawn from the real screen, also while CT windows are open */
      GT_BASE *gt = ctScreen( gtCurrent() );

      gt->funcs->ExposeArea( gt, 0, 0, gt->rows - 1, gt->cols - 1 );
   }

   return drawn;
}

/* How much of the pixel x, y of a cell of width by height pixels the picture covers, 0 to 255. The
   picture is stretched over the cell and the pixel takes the part of the picture that lies under it,
   so a picture of the size of the cell is drawn as it is and any other one with smooth edges. */
int gtGlyphAlpha( const GT_GLYPH *glyph, int x, int y, int width, int height )
{
   /* across in parts of 1 / width of a pixel of the picture, down in parts of 1 / height */
   int  left = x * glyph->width, right = left + glyph->width;
   int  top = y * glyph->height, bottom = top + glyph->height;
   long covered = 0;
   int  px, py;

   for( py = top / height; py * height < bottom; ++py )
   {
      int down = MIN( bottom, ( py + 1 ) * height ) - MAX( top, py * height );

      for( px = left / width; px * width < right; ++px )
      {
         if( glyph->pixels[py * glyph->width + px] )
            covered += ( long )down * ( MIN( right, ( px + 1 ) * width ) - MAX( left, px * width ) );
      }
   }

   return ( int )( covered * 255 / ( ( long )glyph->width * glyph->height ) );
}
