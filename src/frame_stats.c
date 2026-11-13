#include "frame_stats.h"
#include <stddef.h>
#include <stdio.h>
extern const uint8_t bite_ascii[1024];

void frame_stats_format(uint32_t previous_us, uint32_t previous_calls,
                        char lines[FRAME_STATS_ROWS][FRAME_STATS_COLS + 1]) {
    if (previous_calls)
        snprintf(lines[2], FRAME_STATS_COLS + 1, "DRAWCALL: %lu", (unsigned long)previous_calls);
    else
        snprintf(lines[2], FRAME_STATS_COLS + 1, "DRAWCALL: --");
    if (previous_us && previous_calls) {
        uint64_t ns = ((uint64_t)previous_us * 1000u + previous_calls / 2u) / previous_calls;
        snprintf(lines[3], FRAME_STATS_COLS + 1, "CALL: %lu.%03lu us",
                 (unsigned long)(ns / 1000u), (unsigned long)(ns % 1000u));
    } else {
        snprintf(lines[3], FRAME_STATS_COLS + 1, "CALL: --.--- us");
    }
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

bool frame_stats_glyph(unsigned code, uint16_t pixels[FRAME_STATS_GLYPH_SIZE * FRAME_STATS_GLYPH_SIZE]) {
    if (code >= FRAME_STATS_GLYPH_COUNT || !pixels) return false;
    for (unsigned y = 0; y < FRAME_STATS_GLYPH_SIZE; ++y)
        for (unsigned x = 0; x < FRAME_STATS_GLYPH_SIZE; ++x)
            pixels[y * FRAME_STATS_GLYPH_SIZE + x] = (bite_ascii[code * 8u + y / 2u] & (0x80u >> (x / 2u))) ? 0xffff : 0;
    return true;
}

bool frame_stats_draw(frame_stats_blit_fn blit, void *ctx, uint32_t previous_us, uint32_t previous_calls) {
    if (!blit) return false;
    char lines[FRAME_STATS_ROWS][FRAME_STATS_COLS + 1];
    frame_stats_format(previous_us, previous_calls, lines);
    for (unsigned line = 0; line < FRAME_STATS_ROWS; ++line) {
        bool padding = false;
        for (unsigned col = 0; col < FRAME_STATS_COLS; ++col) {
            if (!padding && !lines[line][col]) padding = true;
            unsigned c = padding ? ' ' : (unsigned char)lines[line][col];
            if (!blit(ctx, (c % 16u) * FRAME_STATS_GLYPH_SIZE, (c / 16u) * FRAME_STATS_GLYPH_SIZE, col * FRAME_STATS_GLYPH_SIZE, line * FRAME_STATS_GLYPH_SIZE))
                return false;
        }
    }
    return true;
}
