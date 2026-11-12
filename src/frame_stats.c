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

bool frame_stats_draw(scene_fill_fn fill, void *ctx, uint32_t previous_us) {
    if (!fill || !fill(ctx, 0, 0, FRAME_STATS_WIDTH, FRAME_STATS_HEIGHT, 0)) return false;
    char lines[2][FRAME_STATS_COLS + 1];
    frame_stats_format(previous_us, lines);
    for (unsigned line = 0; line < 2; ++line) {
        for (unsigned col = 0; lines[line][col]; ++col) {
            unsigned c = (unsigned char)lines[line][col];
            for (unsigned y = 0; y < 8; ++y) {
                uint8_t bits = bite_ascii[c * 8u + y]; /* ASCII, MSB is leftmost. */
                for (unsigned x = 0; x < 8;) {
                    if (!(bits & (0x80u >> x))) { ++x; continue; }
                    unsigned start = x++;
                    while (x < 8 && (bits & (0x80u >> x))) ++x;
                    if (!fill(ctx, col * 8u + start, line * 8u + y, x - start, 1, 0xffffff))
                        return false;
                }
            }
        }
    }
    return true;
}
