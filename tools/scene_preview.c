#include "scene.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char pixels[SCENE_HEIGHT][SCENE_WIDTH][3];
static bool raster(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    (void)ctx;
    if (x >= SCENE_WIDTH || y >= SCENE_HEIGHT || w > SCENE_WIDTH - x || h > SCENE_HEIGHT - y)
        return false;
    for (unsigned row = y; row < y + h; ++row) {
        for (unsigned col = x; col < x + w; ++col) {
            pixels[row][col][0] = rgb >> 16;
            pixels[row][col][1] = rgb >> 8;
            pixels[row][col][2] = rgb;
        }
    }
    return true;
}
int main(int argc, char **argv) {
    if (argc < 2 || argc > 4) {
        fprintf(stderr, "usage: %s output.ppm [frame] [online|offline]\n", argv[0]);
        return 1;
    }
    uint32_t frame = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : 240;
    bool online = argc < 4 || strcmp(argv[3], "offline") != 0;
    if (!scene_draw(raster, NULL, frame, online)) return 1;
    FILE *out = fopen(argv[1], "wb");
    if (!out) { perror(argv[1]); return 1; }
    bool ok = fprintf(out, "P6\n%u %u\n255\n", SCENE_WIDTH, SCENE_HEIGHT) > 0;
    ok = ok && fwrite(pixels, 1, sizeof(pixels), out) == sizeof(pixels);
    if (fclose(out)) ok = false;
    return ok ? 0 : 1;
}
