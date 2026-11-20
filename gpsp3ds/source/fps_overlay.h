/* Top-screen emulation FPS counter. GPL-3.0. */
#ifndef UD_FPS_OVERLAY_H
#define UD_FPS_OVERLAY_H

#include <stdint.h>

enum {
   FPS_WAIT = -2, FPS_HIDDEN = -1, FPS_MAX = 999,
   FPS_GLYPH_W = 4, FPS_BADGE_H = 8, FPS_BADGE_CELLS = 8,
   FPS_BADGE_W = FPS_GLYPH_W * FPS_BADGE_CELLS,
   FPS_ATLAS_W = 64
};

#define FPS_BADGE_BG ((uint16_t)0x1082)
#define FPS_BADGE_INK ((uint16_t)0xffff)

struct fps_sample {
   uint64_t start;
   unsigned frames;
};

/* Return a new sample about once per second. A long pause (e.g. sleep)
 * starts a fresh window instead of making the next reading look too low. */
static inline int fps_sample_update(struct fps_sample *sample, uint64_t now,
                                    unsigned frames, uint64_t clock_hz)
{
   uint64_t elapsed = now - sample->start;
   if (elapsed > 3 * clock_hz)
   {
      *sample = (struct fps_sample){.start = now};
      return FPS_WAIT;
   }
   sample->frames += frames;
   if (elapsed < clock_hz)
      return FPS_HIDDEN; /* no new reading */
   uint64_t fps = ((uint64_t)sample->frames * clock_hz + elapsed / 2) / elapsed;
   *sample = (struct fps_sample){.start = now};
   return fps > FPS_MAX ? FPS_MAX : (int)fps;
}

enum { FPS_F = 10, FPS_P, FPS_S, FPS_BLANK, FPS_DASH };

static inline void fps_badge_glyphs(int fps, uint8_t out[FPS_BADGE_CELLS])
{
   out[0] = FPS_BLANK;
   out[1] = FPS_F;
   out[2] = FPS_P;
   out[3] = FPS_S;
   out[4] = FPS_BLANK;
   out[5] = fps >= 100 ? fps / 100 : FPS_BLANK;
   out[6] = fps == FPS_WAIT ? FPS_DASH : fps >= 10 ? fps / 10 % 10 : FPS_BLANK;
   out[7] = fps == FPS_WAIT ? FPS_DASH : fps % 10;
}

/* The software renderer and GPU atlas use the same opaque RGB565 pixels. */
static inline uint16_t fps_glyph_pixel(unsigned glyph, unsigned x, unsigned y)
{
   static const uint8_t glyphs[][5] = {
      {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1},
      {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1}, {7,5,7,5,7}, {7,5,7,1,7},
      {7,4,6,4,4}, {7,5,7,4,4}, {7,4,7,1,7}, {0,0,0,0,0}, {0,0,7,0,0}
   };
   return glyph < sizeof(glyphs) / sizeof(*glyphs) && x < 3 && y >= 1 && y < 6 &&
          (glyphs[glyph][y - 1] & (4 >> x)) ? FPS_BADGE_INK : FPS_BADGE_BG;
}

static inline void fps_badge_blit(uint16_t *fb, unsigned width, int fps)
{
   if (fps == FPS_HIDDEN)
      return;
   unsigned scale = width / 400;
   uint8_t glyphs[FPS_BADGE_CELLS];
   fps_badge_glyphs(fps, glyphs);
   for (unsigned x = 0; x < FPS_BADGE_W * scale; ++x)
   {
      unsigned px = x / scale;
      uint16_t *column = fb + (4 * scale + x) * 240 + 239 - 4;
      for (unsigned y = 0; y < FPS_BADGE_H; ++y)
         column[-(int)y] = fps_glyph_pixel(glyphs[px / FPS_GLYPH_W], px % FPS_GLYPH_W, y);
   }
}

#endif
