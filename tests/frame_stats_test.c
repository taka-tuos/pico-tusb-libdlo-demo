#include "frame_stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"line %d: %s\n",__LINE__,#e); exit(1); } } while (0)
static uint16_t atlas[FRAME_STATS_ATLAS_HEIGHT][FRAME_STATS_ATLAS_WIDTH];
static unsigned char covered[FRAME_STATS_ROWS][FRAME_STATS_COLS];
static uint32_t pixels[FRAME_STATS_HEIGHT][FRAME_STATS_WIDTH];
static unsigned calls, fail_at;
static bool blit(void *ctx, unsigned sx, unsigned sy, unsigned dx, unsigned dy) {
    CHECK(ctx == pixels);
    ++calls;
    if (calls == fail_at) return false;
    CHECK(sx % FRAME_STATS_GLYPH_SIZE == 0 && sy % FRAME_STATS_GLYPH_SIZE == 0 && dx % FRAME_STATS_GLYPH_SIZE == 0 && dy % FRAME_STATS_GLYPH_SIZE == 0);
    CHECK(sx + FRAME_STATS_GLYPH_SIZE <= FRAME_STATS_ATLAS_WIDTH && sy + FRAME_STATS_GLYPH_SIZE <= FRAME_STATS_ATLAS_HEIGHT);
    CHECK(dx + FRAME_STATS_GLYPH_SIZE <= FRAME_STATS_WIDTH && dy + FRAME_STATS_GLYPH_SIZE <= FRAME_STATS_HEIGHT);
    CHECK(!covered[dy/FRAME_STATS_GLYPH_SIZE][dx/FRAME_STATS_GLYPH_SIZE]++);
    for(unsigned y=0; y<FRAME_STATS_GLYPH_SIZE; ++y) for(unsigned x=0; x<FRAME_STATS_GLYPH_SIZE; ++x)
        pixels[dy+y][dx+x]=atlas[sy+y][sx+x] ? 0xffffff : 0;
    return true;
}
/* A fresh scene must survive to the right of every line, including after
 * the displayed values shrink. Spaces inside the text remain opaque. */
static void check_text(uint32_t us, uint32_t commands) {
    char lines[FRAME_STATS_ROWS][FRAME_STATS_COLS+1];
    frame_stats_format(us, commands, lines);
    memset(covered, 0, sizeof(covered));
    for (unsigned y=0; y<FRAME_STATS_HEIGHT; ++y)
        for (unsigned x=0; x<FRAME_STATS_WIDTH; ++x) pixels[y][x]=0x123456;
    calls=0;
    CHECK(frame_stats_draw(blit,pixels,us,commands));
    unsigned expected=0;
    for (unsigned row=0; row<FRAME_STATS_ROWS; ++row) {
        unsigned length=(unsigned)strlen(lines[row]);
        expected+=length;
        for (unsigned col=0; col<FRAME_STATS_COLS; ++col) {
            CHECK(covered[row][col] == (col < length));
            for (unsigned y=0; y<FRAME_STATS_GLYPH_SIZE; ++y)
                for (unsigned x=0; x<FRAME_STATS_GLYPH_SIZE; ++x) {
                    uint32_t pixel=pixels[row*FRAME_STATS_GLYPH_SIZE+y][col*FRAME_STATS_GLYPH_SIZE+x];
                    if (col >= length) CHECK(pixel==0x123456);
                    else if (lines[row][col]==' ') CHECK(pixel==0);
                }
        }
    }
    CHECK(calls==expected);
}
int main(void) {
    uint16_t glyph[FRAME_STATS_GLYPH_SIZE * FRAME_STATS_GLYPH_SIZE];
    CHECK(!frame_stats_glyph(128, glyph) && !frame_stats_glyph(0, NULL));
    for (unsigned c=0; c<FRAME_STATS_GLYPH_COUNT; ++c) {
        CHECK(frame_stats_glyph(c, glyph));
        for(unsigned y=0; y<FRAME_STATS_GLYPH_SIZE; ++y) for(unsigned x=0; x<FRAME_STATS_GLYPH_SIZE; ++x) {
            CHECK(glyph[y*FRAME_STATS_GLYPH_SIZE+x] == 0 || glyph[y*FRAME_STATS_GLYPH_SIZE+x] == 0xffff);
            atlas[(c/16)*FRAME_STATS_GLYPH_SIZE+y][(c%16)*FRAME_STATS_GLYPH_SIZE+x]=glyph[y*FRAME_STATS_GLYPH_SIZE+x];
        }
    }
    char lines[FRAME_STATS_ROWS][FRAME_STATS_COLS+1];
    frame_stats_format(16667,1000,lines);
    CHECK(!strcmp(lines[0],"FPS: 60.0") && !strcmp(lines[1],"FRAME: 16.667 ms"));
    CHECK(!strcmp(lines[2], "DRAWCALL: 1000") && !strcmp(lines[3], "CALL: 16.667 us"));
    frame_stats_format(100000,1000,lines);
    CHECK(!strcmp(lines[0],"FPS: 10.0") && !strcmp(lines[1],"FRAME: 100.000 ms"));
    frame_stats_format(0,1000,lines); CHECK(!strcmp(lines[0],"FPS: --.-"));
    frame_stats_format(1,1000,lines); CHECK(!strcmp(lines[0],"FPS: 1000000.0"));
    frame_stats_format(UINT32_MAX,1000,lines); CHECK(!strcmp(lines[1],"FRAME: 4294967.295 ms"));
    frame_stats_format(UINT32_MAX,1,lines);
    CHECK(!strcmp(lines[3], "CALL: 4294967295.000 us"));
    frame_stats_format(1,UINT32_MAX,lines);
    CHECK(!strcmp(lines[2], "DRAWCALL: 4294967295") && !strcmp(lines[3], "CALL: 0.000 us"));
    frame_stats_format(16667,0,lines);
    CHECK(!strcmp(lines[3], "CALL: --.--- us"));
    frame_stats_format(0,0,lines);
    CHECK(!strcmp(lines[2], "DRAWCALL: --") && !strcmp(lines[3], "CALL: --.--- us"));
    check_text(16667,1000);
    CHECK(calls==54);
    /* bite's F, expanded into 2x2 blocks: check orientation and exact size. */
    const unsigned char f[8]={0xfe,0x80,0x80,0xfc,0x80,0x80,0x80,0};
    for(unsigned y=0;y<FRAME_STATS_GLYPH_SIZE;++y)for(unsigned x=0;x<FRAME_STATS_GLYPH_SIZE;++x)
        CHECK(pixels[y][x]==((f[y/2]&(128u>>(x/2)))?0xffffffu:0));
    check_text(UINT32_MAX,1);
    check_text(0,0);
    memset(covered,0,sizeof(covered)); calls=0;fail_at=3; CHECK(!frame_stats_draw(blit,pixels,16667,1000) && calls==3);
    CHECK(!frame_stats_draw(NULL,pixels,1,1));
    puts("frame stats: formatting, RGB565 glyph atlas, text-only blits, untouched margins and errors OK");
    return 0;
}
