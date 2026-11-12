#include "frame_stats.h"
#include <stddef.h>
#include <stdio.h>
extern const uint8_t bite_ascii[1024];

void frame_stats_format(uint32_t previous_us, char lines[2][FRAME_STATS_COLS + 1]) {
    if (!previous_us) {
        snprintf(lines[0], FRAME_STATS_COLS + 1, "FPS: --.-");
        snprintf(lines[1], FRAME_STATS_COLS + 1, "FRAME: --.--- ms");
        return;
    }
    unsigned long fps10 = (10000000ull + previous_us / 2u) / previous_us;
    snprintf(lines[0], FRAME_STATS_COLS + 1, "FPS: %lu.%lu", fps10 / 10, fps10 % 10);
    snprintf(lines[1], FRAME_STATS_COLS + 1, "FRAME: %lu.%03lu ms",
             (unsigned long)(previous_us / 1000u), (unsigned long)(previous_us % 1000u));
}

bool frame_stats_glyph(unsigned code, uint16_t pixels[64]) {
    if (code >= FRAME_STATS_GLYPH_COUNT || !pixels) return false;
    for (unsigned y = 0; y < 8; ++y)
        for (unsigned x = 0; x < 8; ++x)
            pixels[y * 8u + x] = (bite_ascii[code * 8u + y] & (0x80u >> x)) ? 0xffff : 0;
    return true;
}

bool frame_stats_draw(frame_stats_blit_fn blit, void *ctx, uint32_t previous_us) {
    if (!blit) return false;
    char lines[2][FRAME_STATS_COLS + 1];
    frame_stats_format(previous_us, lines);
    for (unsigned line = 0; line < 2; ++line) {
        bool padding = false;
        for (unsigned col = 0; col < FRAME_STATS_COLS; ++col) {
            if (!padding && !lines[line][col]) padding = true;
            unsigned c = padding ? ' ' : (unsigned char)lines[line][col];
            if (!blit(ctx, (c % 16u) * 8u, (c / 16u) * 8u, col * 8u, line * 8u))
                return false;
        }
    }
    return true;
}
