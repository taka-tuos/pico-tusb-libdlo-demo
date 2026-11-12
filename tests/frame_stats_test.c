#include "frame_stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"line %d: %s\n",__LINE__,#e); exit(1); } } while (0)
static uint32_t pixels[FRAME_STATS_HEIGHT][FRAME_STATS_WIDTH];
static unsigned calls, fail_at;
static bool fill(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    CHECK(ctx == pixels);
    ++calls;
    if (calls == fail_at) return false;
    CHECK(w && h && x < FRAME_STATS_WIDTH && y < FRAME_STATS_HEIGHT);
    CHECK(w <= FRAME_STATS_WIDTH-x && h <= FRAME_STATS_HEIGHT-y);
    CHECK(rgb == 0 || rgb == 0xffffff);
    for(unsigned j=y;j<y+h;++j)for(unsigned i=x;i<x+w;++i)pixels[j][i]=rgb;
    return true;
}
int main(void) {
    char lines[2][FRAME_STATS_COLS+1];
    frame_stats_format(16667,lines);
    CHECK(!strcmp(lines[0],"FPS: 60.0") && !strcmp(lines[1],"FRAME: 16.667 ms"));
    frame_stats_format(100000,lines);
    CHECK(!strcmp(lines[0],"FPS: 10.0") && !strcmp(lines[1],"FRAME: 100.000 ms"));
    frame_stats_format(0,lines); CHECK(!strcmp(lines[0],"FPS: --.-"));
    frame_stats_format(1,lines); CHECK(!strcmp(lines[0],"FPS: 1000000.0"));
    frame_stats_format(UINT32_MAX,lines); CHECK(!strcmp(lines[1],"FRAME: 4294967.295 ms"));
    CHECK(frame_stats_draw(fill,pixels,16667));
    /* bite's F: FE 80 80 FC 80 80 80 00; check orientation and exact size. */
    const unsigned char f[8]={0xfe,0x80,0x80,0xfc,0x80,0x80,0x80,0};
    for(unsigned y=0;y<8;++y)for(unsigned x=0;x<8;++x)
        CHECK(pixels[y][x]==((f[y]&(128u>>x))?0xffffffu:0));
    CHECK(frame_stats_draw(fill,pixels,0));
    for(unsigned y=0;y<16;++y)for(unsigned x=21*8;x<FRAME_STATS_WIDTH;++x)
        CHECK(pixels[y][x]==0);
    calls=0;fail_at=3; CHECK(!frame_stats_draw(fill,pixels,16667) && calls==3);
    CHECK(!frame_stats_draw(NULL,pixels,1));
    puts("frame stats: formatting, bite glyph orientation, opaque panel and errors OK");
    return 0;
}
