#include "background.h"
#include "frame_stats.h"
#include "cube.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
static uint16_t glyph_atlas[FRAME_STATS_ATLAS_HEIGHT][FRAME_STATS_ATLAS_WIDTH];
static unsigned char pixels[SCENE_HEIGHT][SCENE_WIDTH][3];
static bool blit(void *ctx, unsigned tile, unsigned sx, unsigned sy,
                 unsigned dx, unsigned dy, unsigned w, unsigned h) {
    (void)ctx;
    for (unsigned y = 0; y < h; ++y) {
        for (unsigned x = 0; x < w; ++x) {
            uint16_t c = demo_tiles[tile][(sy + y) * DEMO_TILE_SIZE + sx + x];
            uint32_t rgb = background_rgbx8888(c);
            pixels[dy+y][dx+x][0] = rgb;
            pixels[dy+y][dx+x][1] = rgb >> 8;
            pixels[dy+y][dx+x][2] = rgb >> 16;
        }
    }
    return true;
}
static bool text_blit(void *ctx, unsigned sx, unsigned sy, unsigned dx, unsigned dy) {
    (void)ctx;
    for (unsigned y=0; y<8; ++y) for (unsigned x=0; x<8; ++x) {
        unsigned char v = glyph_atlas[sy+y][sx+x] ? 255 : 0;
        pixels[dy+y][dx+x][0]=v; pixels[dy+y][dx+x][1]=v; pixels[dy+y][dx+x][2]=v;
    }
    return true;
}
static bool polygon_fill(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    (void)ctx;
    for(unsigned j=y;j<y+h;++j)for(unsigned i=x;i<x+w;++i) {
        pixels[j][i][0]=rgb>>16; pixels[j][i][1]=rgb>>8; pixels[j][i][2]=rgb;
    }
    return true;
}
static bool parse(const char *s, int32_t *value) {
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    if (errno || end == s || *end || n < INT32_MIN || n > INT32_MAX) return false;
    *value = (int32_t)n;
    return true;
}
int main(int argc, char **argv) {
    int32_t x = 0, y = 0, frame_us = 16667, cube_ms = 1500;
    if (argc < 2 || argc > 6 || (argc > 2 && !parse(argv[2], &x)) ||
        (argc > 3 && !parse(argv[3], &y)) ||
        (argc > 4 && (!parse(argv[4], &frame_us) || frame_us < 0)) ||
        (argc > 5 && (!parse(argv[5], &cube_ms) || cube_ms < 0))) {
        fprintf(stderr, "usage: %s output.ppm [scroll_x] [scroll_y] [previous_frame_us] [cube_ms]\n", argv[0]);
        return 1;
    }
    for (unsigned c=0; c<FRAME_STATS_GLYPH_COUNT; ++c) {
        uint16_t glyph[64];
        if (!frame_stats_glyph(c, glyph)) return 1;
        for (unsigned row=0; row<8; ++row) for (unsigned col=0; col<8; ++col)
            glyph_atlas[(c/16)*8+row][(c%16)*8+col]=glyph[row*8+col];
    }
    if (!background_draw(blit, NULL, x, y) ||
        !cube_draw(polygon_fill, NULL, (uint32_t)cube_ms) ||
        !frame_stats_draw(text_blit, NULL, (uint32_t)frame_us)) return 1;
    FILE *out = fopen(argv[1], "wb");
    if (!out) { perror(argv[1]); return 1; }
    bool ok = fprintf(out, "P6\n%u %u\n255\n", SCENE_WIDTH, SCENE_HEIGHT) > 0;
    ok = ok && fwrite(pixels, 1, sizeof(pixels), out) == sizeof(pixels);
    if (fclose(out)) ok = false;
    return ok ? 0 : 1;
}
