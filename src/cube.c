#include "cube.h"
#include <math.h>
#include <stddef.h>

typedef struct { float x, y, z; } vec3;
typedef struct { float x, y; } point2;
typedef struct { unsigned id; float z; } sorted_face;
static const vec3 model[8] = {
    {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1},
    {-1,-1, 1}, {1,-1, 1}, {1,1, 1}, {-1,1, 1}
};
/* Counterclockwise seen from outside. Colors are RGB bits 001..110. */
static const unsigned char faces[6][4] = {
    {0,3,2,1}, {4,5,6,7}, {0,4,7,3},
    {1,2,6,5}, {0,1,5,4}, {3,7,6,2}
};
static const uint32_t colors[6] = {
    0x0000ff, 0x00ff00, 0x00ffff, 0xff0000, 0xff00ff, 0xffff00
};

/* Convex planar quad, sampled at pixel centers, half-open edge intervals.
 * Direct quad spans avoid a diagonal seam and unnecessary triangle splitting. */
static bool draw_face(scene_fill_fn fill, void *ctx, const point2 p[4], uint32_t color) {
    float ymin = p[0].y, ymax = p[0].y;
    for (unsigned i=1; i<4; ++i) {
        if (p[i].y < ymin) ymin=p[i].y;
        if (p[i].y > ymax) ymax=p[i].y;
    }
    int start=(int)ceilf(ymin-0.5f), end=(int)ceilf(ymax-0.5f);
    if (start<0) start=0;
    if (end>(int)SCENE_HEIGHT) end=SCENE_HEIGHT;
    for (int y=start; y<end; ++y) {
        float sample=y+0.5f, left=0, right=0;
        unsigned hits=0;
        for (unsigned i=0; i<4; ++i) {
            point2 a=p[i], b=p[(i+1)%4];
            if (a.y>b.y) { point2 tmp=a; a=b; b=tmp; }
            if (sample<a.y || sample>=b.y) continue; /* Also rejects horizontal edges. */
            float x=a.x+(sample-a.y)*(b.x-a.x)/(b.y-a.y);
            if (!hits || x<left) left=x;
            if (!hits || x>right) right=x;
            ++hits;
        }
        if (hits<2) continue;
        int x0=(int)ceilf(left-0.5f), x1=(int)ceilf(right-0.5f);
        if (x0<0) x0=0;
        if (x1>(int)SCENE_WIDTH) x1=SCENE_WIDTH;
        if (x0<x1 && !fill(ctx, (unsigned)x0, (unsigned)y, (unsigned)(x1-x0), 1, color))
            return false;
    }
    return true;
}

bool cube_draw(scene_fill_fn fill, void *ctx, uint32_t elapsed_ms) {
    if (!fill) return false;
    const float tau=6.28318530718f;
    float ax=(elapsed_ms%18000u)*(tau/18000.0f);
    float ay=(elapsed_ms%12000u)*(tau/12000.0f);
    float az=(elapsed_ms%30000u)*(tau/30000.0f);
    float sx=sinf(ax), cx=cosf(ax), sy=sinf(ay), cy=cosf(ay), sz=sinf(az), cz=cosf(az);
    vec3 camera[8];
    point2 projected[8];
    for (unsigned i=0; i<8; ++i) {
        vec3 a=model[i];
        float y=a.y*cx-a.z*sx, z=a.y*sx+a.z*cx;
        float x=a.x*cy+z*sy;
        z=-a.x*sy+z*cy;
        camera[i]=(vec3){x*cz-y*sz, x*sz+y*cz, z+5.0f};
        /* Fixed camera: the whole unit cube stays beyond z=3, safely past near=1. */
        if (camera[i].z<=1.0f) return false;
        projected[i]=(point2){SCENE_WIDTH*0.5f+260.0f*camera[i].x/camera[i].z,
                             SCENE_HEIGHT*0.5f-260.0f*camera[i].y/camera[i].z};
    }
    sorted_face order[6];
    unsigned count=0;
    for (unsigned f=0; f<6; ++f) {
        vec3 a=camera[faces[f][0]], b=camera[faces[f][1]], c=camera[faces[f][2]];
        vec3 u={b.x-a.x,b.y-a.y,b.z-a.z}, v={c.x-a.x,c.y-a.y,c.z-a.z};
        vec3 n={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
        if (n.x*a.x+n.y*a.y+n.z*a.z>=0) continue; /* Back-face culling. */
        float z=0;
        for(unsigned j=0;j<4;++j) z+=camera[faces[f][j]].z;
        sorted_face item={f,z*0.25f};
        unsigned pos=count++;
        while(pos && order[pos-1].z<item.z) { order[pos]=order[pos-1]; --pos; }
        order[pos]=item;
    }
    for(unsigned i=0;i<count;++i) {
        point2 p[4];
        for(unsigned j=0;j<4;++j) p[j]=projected[faces[order[i].id][j]];
        if (!draw_face(fill,ctx,p,colors[order[i].id])) return false;
    }
    return true;
}
