#include "background.h"
#include <stddef.h>

/* A deliberately simple 5x4 map using all four supplied pictures. */
static const unsigned char map[BACKGROUND_ROWS][BACKGROUND_COLS] = {
    {0, 1, 2, 3, 0}, {1, 2, 3, 0, 1},
    {2, 3, 0, 1, 2}, {3, 0, 1, 2, 3}
};
static unsigned wrap(int32_t value, unsigned period) {
    int32_t n = value % (int32_t)period;
    return (unsigned)(n < 0 ? n + (int32_t)period : n);
}
bool background_draw(background_blit_fn blit, void *ctx, int32_t scroll_x, int32_t scroll_y) {
    if (!blit) return false;
    unsigned x = wrap(scroll_x, BACKGROUND_WIDTH);
    unsigned y = wrap(scroll_y, BACKGROUND_HEIGHT);
    unsigned row = y / DEMO_TILE_SIZE;
    unsigned sy = y % DEMO_TILE_SIZE;
    for (unsigned dy = 0; dy < SCENE_HEIGHT; ++row) {
        unsigned h = DEMO_TILE_SIZE - sy;
        if (h > SCENE_HEIGHT - dy) h = SCENE_HEIGHT - dy;
        unsigned col = x / DEMO_TILE_SIZE;
        unsigned sx = x % DEMO_TILE_SIZE;
        for (unsigned dx = 0; dx < SCENE_WIDTH; ++col) {
            unsigned w = DEMO_TILE_SIZE - sx;
            if (w > SCENE_WIDTH - dx) w = SCENE_WIDTH - dx;
            if (!blit(ctx, map[row % BACKGROUND_ROWS][col % BACKGROUND_COLS],
                      sx, sy, dx, dy, w, h)) return false;
            dx += w;
            sx = 0;
        }
        dy += h;
        sy = 0;
    }
    return true;
}
