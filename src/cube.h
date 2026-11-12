#ifndef DEMO_CUBE_H
#define DEMO_CUBE_H
#include "scene.h"
/* Perspective cube centered on the screen; time is milliseconds, not frame count. */
bool cube_draw(scene_fill_fn fill, void *ctx, uint32_t elapsed_ms);
#endif
