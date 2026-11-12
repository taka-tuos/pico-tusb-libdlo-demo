#include "background.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"line %d: %s\n",__LINE__,#e); exit(1); } } while (0)
static uint16_t pixels[SCENE_HEIGHT][SCENE_WIDTH];
static unsigned char covered[SCENE_HEIGHT][SCENE_WIDTH];
static unsigned calls, fail_at;
static bool blit(void *ctx, unsigned tile, unsigned sx, unsigned sy,
                 unsigned dx, unsigned dy, unsigned w, unsigned h) {
    CHECK(ctx == pixels);
    ++calls;
    if (fail_at && calls == fail_at) return false;
    CHECK(tile < DEMO_TILE_COUNT && w && h);
    CHECK(sx < DEMO_TILE_SIZE && sy < DEMO_TILE_SIZE);
    CHECK(w <= DEMO_TILE_SIZE - sx && h <= DEMO_TILE_SIZE - sy);
    CHECK(dx < SCENE_WIDTH && dy < SCENE_HEIGHT);
    CHECK(w <= SCENE_WIDTH-dx && h <= SCENE_HEIGHT-dy);
    for (unsigned y = 0; y < h; ++y)
        for (unsigned x = 0; x < w; ++x) {
            CHECK(!covered[dy+y][dx+x]++);
            pixels[dy+y][dx+x] = demo_tiles[tile][(sy+y)*DEMO_TILE_SIZE+sx+x];
        }
    return true;
}
static void check_frame(int32_t scroll_x, int32_t scroll_y) {
    memset(covered,0,sizeof(covered)); calls=0;
    CHECK(background_draw(blit,pixels,scroll_x,scroll_y));
    CHECK(calls >= 20 && calls <= 30);
    /* Independent per-pixel reference, including negative/extreme scrolls. */
    for (unsigned y=0;y<SCENE_HEIGHT;++y)
        for (unsigned x=0;x<SCENE_WIDTH;++x) {
            int64_t mx=((int64_t)scroll_x+x)%640;
            int64_t my=((int64_t)scroll_y+y)%512;
            if(mx<0)mx+=640;
            if(my<0)my+=512;
            unsigned tile=((unsigned)mx/128+(unsigned)my/128)%4;
            CHECK(covered[y][x]==1);
            CHECK(pixels[y][x]==demo_tiles[tile][(my%128)*128+mx%128]);
        }
}
int main(void) {
    CHECK(background_rgbx8888(0xf800) == 0x0000ff);
    CHECK(background_rgbx8888(0x07e0) == 0x00ff00);
    CHECK(background_rgbx8888(0x001f) == 0xff0000);
    for (unsigned c=0; c<=UINT16_MAX; ++c) {
        uint32_t rgb=background_rgbx8888((uint16_t)c);
        unsigned restored=((rgb&0xf8)<<8) | ((rgb>>5)&0x7e0) | ((rgb>>19)&0x1f);
        CHECK(restored==c);
    }
    const int32_t cases[][2]={{0,0},{1,1},{127,127},{128,128},{639,511},
        {640,512},{-1,-1},{-128,33},{19,32},{19,33},{INT32_MIN,INT32_MAX}};
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i)
        check_frame(cases[i][0],cases[i][1]);
    fail_at=3; calls=0; memset(covered,0,sizeof(covered));
    CHECK(!background_draw(blit,pixels,17,41) && calls==3);
    CHECK(!background_draw(NULL,pixels,0,0));
    puts("background: RGB565 pixels, clipping, wrap, coverage and error propagation OK");
    return 0;
}
