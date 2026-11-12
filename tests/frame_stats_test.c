#include "frame_stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"line %d: %s\n",__LINE__,#e); exit(1); } } while (0)
static uint16_t atlas[FRAME_STATS_ATLAS_HEIGHT][FRAME_STATS_ATLAS_WIDTH];
static unsigned char covered[2][FRAME_STATS_COLS];
static uint32_t pixels[FRAME_STATS_HEIGHT][FRAME_STATS_WIDTH];
static unsigned calls, fail_at;
static bool blit(void *ctx, unsigned sx, unsigned sy, unsigned dx, unsigned dy) {
    CHECK(ctx == pixels);
    ++calls;
    if (calls == fail_at) return false;
    CHECK(sx % 8 == 0 && sy % 8 == 0 && dx % 8 == 0 && dy % 8 == 0);
    CHECK(sx + 8 <= FRAME_STATS_ATLAS_WIDTH && sy + 8 <= FRAME_STATS_ATLAS_HEIGHT);
    CHECK(dx + 8 <= FRAME_STATS_WIDTH && dy + 8 <= FRAME_STATS_HEIGHT);
    CHECK(!covered[dy/8][dx/8]++);
    for(unsigned y=0; y<8; ++y) for(unsigned x=0; x<8; ++x)
        pixels[dy+y][dx+x]=atlas[sy+y][sx+x] ? 0xffffff : 0;
    return true;
}
int main(void) {
    uint16_t glyph[64];
    CHECK(!frame_stats_glyph(128, glyph) && !frame_stats_glyph(0, NULL));
    for (unsigned c=0; c<FRAME_STATS_GLYPH_COUNT; ++c) {
        CHECK(frame_stats_glyph(c, glyph));
        for(unsigned y=0; y<8; ++y) for(unsigned x=0; x<8; ++x) {
            CHECK(glyph[y*8+x] == 0 || glyph[y*8+x] == 0xffff);
            atlas[(c/16)*8+y][(c%16)*8+x]=glyph[y*8+x];
        }
    }
    char lines[2][FRAME_STATS_COLS+1];
    frame_stats_format(16667,lines);
    CHECK(!strcmp(lines[0],"FPS: 60.0") && !strcmp(lines[1],"FRAME: 16.667 ms"));
    frame_stats_format(100000,lines);
    CHECK(!strcmp(lines[0],"FPS: 10.0") && !strcmp(lines[1],"FRAME: 100.000 ms"));
    frame_stats_format(0,lines); CHECK(!strcmp(lines[0],"FPS: --.-"));
    frame_stats_format(1,lines); CHECK(!strcmp(lines[0],"FPS: 1000000.0"));
    frame_stats_format(UINT32_MAX,lines); CHECK(!strcmp(lines[1],"FRAME: 4294967.295 ms"));
    CHECK(frame_stats_draw(blit,pixels,16667) && calls==48);
    for(unsigned y=0;y<2;++y)for(unsigned x=0;x<FRAME_STATS_COLS;++x)CHECK(covered[y][x]==1);
    /* bite's F: FE 80 80 FC 80 80 80 00; check orientation and exact size. */
    const unsigned char f[8]={0xfe,0x80,0x80,0xfc,0x80,0x80,0x80,0};
    for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x)
        CHECK(pixels[y][x]==((f[y]&(128u>>x))?0xffffffu:0));
    memset(covered,0,sizeof(covered));
    CHECK(frame_stats_draw(blit,pixels,0));
    for(unsigned y=0;y<16;++y)for(unsigned x=21*8;x<FRAME_STATS_WIDTH;++x)
        CHECK(pixels[y][x]==0);
    memset(covered,0,sizeof(covered)); calls=0;fail_at=3; CHECK(!frame_stats_draw(blit,pixels,16667) && calls==3);
    CHECK(!frame_stats_draw(NULL,pixels,1));
    puts("frame stats: formatting, RGB565 glyph atlas, 48 blits, opaque panel and errors OK");
    return 0;
}
