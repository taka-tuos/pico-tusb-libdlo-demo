#ifndef DEMO_BACKGROUND_H
#define DEMO_BACKGROUND_H
#include <stdbool.h>
#include <stdint.h>
#include "scene.h"
#include "demo_tiles.h"
#define BACKGROUND_COLS 5u
#define BACKGROUND_ROWS 4u
#define BACKGROUND_WIDTH (BACKGROUND_COLS * DEMO_TILE_SIZE)
#define BACKGROUND_HEIGHT (BACKGROUND_ROWS * DEMO_TILE_SIZE)
/* Numeric 0x00BBGGRR, also RGBX byte order on little-endian Pico. */
static inline uint32_t background_rgbx8888(uint16_t c) {
    uint32_t r = c >> 11, g = (c >> 5) & 63u, b = c & 31u;
    return ((r << 3) | (r >> 2)) | (((g << 2) | (g >> 4)) << 8) |
           (((b << 3) | (b >> 2)) << 16);
}
/* Source rectangle is relative to one tile; all rectangles are nonempty/in bounds. */
typedef bool (*background_blit_fn)(void *ctx, unsigned tile, unsigned sx, unsigned sy,
                                  unsigned dx, unsigned dy, unsigned w, unsigned h);
/* Signed pixel scroll, wrapping over a 640x512 map. Stops on the first failed blit. */
bool background_draw(background_blit_fn blit, void *ctx, int32_t scroll_x, int32_t scroll_y);
#endif
