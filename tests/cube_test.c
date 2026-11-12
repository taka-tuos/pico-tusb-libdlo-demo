#include "cube.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define CHECK(e) do { if (!(e)) { fprintf(stderr,"line %d: %s\n",__LINE__,#e); exit(1); } } while (0)
static uint32_t pixels[SCENE_HEIGHT][SCENE_WIDTH];
static unsigned calls, fail_at, seen;
static bool fill(void *ctx,unsigned x,unsigned y,unsigned w,unsigned h,uint32_t rgb) {
    CHECK(ctx==pixels); ++calls;
    if (fail_at && calls==fail_at) return false;
    CHECK(w && h==1 && x<SCENE_WIDTH && y<SCENE_HEIGHT && w<=SCENE_WIDTH-x);
    unsigned c=((rgb>>21)&4)|((rgb>>14)&2)|((rgb>>7)&1);
    CHECK(c>=1 && c<=6);
    CHECK(rgb==((c&4?0xff0000u:0)|(c&2?0x00ff00u:0)|(c&1?0xffu:0)));
    seen|=1u<<c;
    for(unsigned i=x;i<x+w;++i) pixels[y][i]=rgb;
    return true;
}
static void frame(uint32_t time) {
    memset(pixels,0,sizeof(pixels)); calls=0;
    CHECK(cube_draw(fill,pixels,time));
    CHECK(calls>0 && calls<=600 && pixels[240][320]);
    unsigned area=0;
    for(unsigned y=0;y<SCENE_HEIGHT;++y) {
        unsigned first=SCENE_WIDTH,last=0;
        for(unsigned x=0;x<SCENE_WIDTH;++x)if(pixels[y][x]) {
            if(first==SCENE_WIDTH)first=x;
            last=x; ++area;
            CHECK(x>=220 && x<420 && y>=140 && y<340);
        }
        if(first<SCENE_WIDTH)for(unsigned x=first;x<=last;++x)CHECK(pixels[y][x]);
    }
    CHECK(area>10000);
}
int main(void) {
    frame(0);
    /* Front face: z=4, focal=260, extent +/-65, not orthographic +/-52. */
    CHECK(calls==130);
    for(unsigned y=0;y<SCENE_HEIGHT;++y)for(unsigned x=0;x<SCENE_WIDTH;++x)
        CHECK(pixels[y][x]==((x>=255 && x<385 && y>=175 && y<305)?0x0000ffu:0));
    for(uint32_t t=0;t<180000;t+=1379)frame(t);
    frame(UINT32_MAX);
    CHECK(seen==0x7e);
    fail_at=3; calls=0; CHECK(!cube_draw(fill,pixels,1234) && calls==3);
    CHECK(!cube_draw(NULL,pixels,0));
    puts("cube: perspective, six RGB colors, rotated bounds/coverage and errors OK");
    return 0;
}
