#include "../../source/fps_overlay.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint16_t framebuffer[800 * 240];

static void check_framebuffer(unsigned width)
{
    const uint16_t background = 0x1357;
    for (unsigned i = 0; i < width * 240; ++i)
        framebuffer[i] = background;
    fps_badge_blit(framebuffer, width, FPS_HIDDEN);
    for (unsigned i = 0; i < width * 240; ++i)
        assert(framebuffer[i] == background);

    fps_badge_blit(framebuffer, width, 60);
    unsigned scale = width / 400, ink = 0;
    for (unsigned x = 0; x < width; ++x)
        for (unsigned y = 0; y < 240; ++y) {
            uint16_t color = framebuffer[x * 240 + 239 - y];
            if (x < 4 * scale || x >= (4 + FPS_BADGE_W) * scale || y < 4 || y >= 4 + FPS_BADGE_H)
                assert(color == background);
            else {
                assert(color == FPS_BADGE_BG || color == FPS_BADGE_INK);
                if (color == FPS_BADGE_INK) ++ink;
                if (scale == 2 && x % 2) assert(color == framebuffer[(x - 1) * 240 + 239 - y]);
            }
        }
    assert(ink > 30 * scale);
}

int main(void)
{
    struct fps_sample sample = {.start = 100};
    assert(fps_sample_update(&sample, 600, 30, 1000) == FPS_HIDDEN);
    assert(fps_sample_update(&sample, 1100, 30, 1000) == 60);
    assert(fps_sample_update(&sample, 2100, 180, 1000) == 180);
    assert(fps_sample_update(&sample, 6200, 1, 1000) == FPS_WAIT);
    assert(fps_sample_update(&sample, 7300, 65, 1000) == 59);

    uint8_t glyphs[FPS_BADGE_CELLS];
    fps_badge_glyphs(FPS_WAIT, glyphs);
    assert(glyphs[6] == FPS_DASH && glyphs[7] == FPS_DASH);
    fps_badge_glyphs(0, glyphs);
    assert(glyphs[5] == FPS_BLANK && glyphs[6] == FPS_BLANK && glyphs[7] == 0);
    fps_badge_glyphs(180, glyphs);
    assert(glyphs[5] == 1 && glyphs[6] == 8 && glyphs[7] == 0);
    check_framebuffer(400);
    check_framebuffer(800);
    puts("FPS overlay: measured/fast-forward rate, pause, visibility and 400/800-pixel rendering PASS");
    return 0;
}
