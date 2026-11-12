#include "scene.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)
static uint32_t pixels[SCENE_HEIGHT][SCENE_WIDTH];
static unsigned calls;
static bool raster(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    (void)ctx;
    CHECK(w && h && x < SCENE_WIDTH && y < SCENE_HEIGHT);
    CHECK(w <= SCENE_WIDTH - x && h <= SCENE_HEIGHT - y);
    ++calls;
    for (unsigned row = y; row < y + h; ++row)
        for (unsigned col = x; col < x + w; ++col) pixels[row][col] = rgb;
    return true;
}
static bool fail(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    (void)ctx; (void)x; (void)y; (void)w; (void)h; (void)rgb;
    ++calls;
    return false;
}
int main(void) {
    CHECK(scene_draw(raster, NULL, 0, false));
    CHECK(pixels[0][0] == 0xffffff && pixels[0][160] == 0x00ffff);
    CHECK(pixels[140][20] == SCENE_OFFLINE);
    CHECK(pixels[260][0] == 0xffffff && pixels[260][64] == SCENE_BACKGROUND);
    CHECK(scene_draw(raster, NULL, 576, true));
    CHECK(pixels[140][20] == SCENE_ONLINE);
    CHECK(pixels[260][0] == SCENE_BACKGROUND && pixels[323][639] == 0xffffff);
    CHECK(scene_draw(raster, NULL, 577, true));
    CHECK(pixels[260][0] == 0xffffff && pixels[260][576] == SCENE_BACKGROUND);
    CHECK(scene_draw(raster, NULL, UINT32_MAX, false));
    calls = 0;
    CHECK(!scene_draw(fail, NULL, 0, false));
    CHECK(calls == 1);
    CHECK(!scene_draw(NULL, NULL, 0, false));
    puts("scene: color bars, status, movement/wrap, bounds and error propagation OK");
    return 0;
}
