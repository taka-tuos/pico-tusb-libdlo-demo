#ifndef DEMO_FRAME_STATS_H
#define DEMO_FRAME_STATS_H
#include "scene.h"
#define FRAME_STATS_COLS 24u
#define FRAME_STATS_WIDTH (FRAME_STATS_COLS * 8u)
#define FRAME_STATS_HEIGHT 16u
/* Zero means no previous measurement. Lines are ASCII, cells are 8x8 pixels. */
void frame_stats_format(uint32_t previous_us, char lines[2][FRAME_STATS_COLS + 1]);
/* Opaque black panel at (0,0), white bite font; fail immediately on drawing error. */
bool frame_stats_draw(scene_fill_fn fill, void *ctx, uint32_t previous_us);
#endif
