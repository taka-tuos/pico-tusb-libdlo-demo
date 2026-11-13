#ifndef DEMO_FRAME_STATS_H
#define DEMO_FRAME_STATS_H
#include <stdbool.h>
#include <stdint.h>
#define FRAME_STATS_GLYPH_SIZE 16u
#define FRAME_STATS_GLYPH_COUNT 128u
#define FRAME_STATS_ATLAS_WIDTH (16u * FRAME_STATS_GLYPH_SIZE)
#define FRAME_STATS_ATLAS_HEIGHT (8u * FRAME_STATS_GLYPH_SIZE)
#define FRAME_STATS_COLS 24u
#define FRAME_STATS_ROWS 4u
#define FRAME_STATS_WIDTH (FRAME_STATS_COLS * FRAME_STATS_GLYPH_SIZE)
#define FRAME_STATS_HEIGHT (FRAME_STATS_ROWS * FRAME_STATS_GLYPH_SIZE)
/* Zero means no previous measurement. Lines are ASCII, cells are 16x16 pixels. */
void frame_stats_format(uint32_t previous_us, uint32_t previous_calls,
                        char lines[FRAME_STATS_ROWS][FRAME_STATS_COLS + 1]);
/* Expand one glyph at initialization: row-major RGB565, white on opaque black. */
bool frame_stats_glyph(unsigned code, uint16_t pixels[FRAME_STATS_GLYPH_SIZE * FRAME_STATS_GLYPH_SIZE]);
/* All copies are 16x16, with source coordinates relative to the glyph atlas. */
typedef bool (*frame_stats_blit_fn)(void *ctx, unsigned sx, unsigned sy, unsigned dx, unsigned dy);
/* Copy all 24 cells per line, including spaces, so the panel stays opaque. */
bool frame_stats_draw(frame_stats_blit_fn blit, void *ctx, uint32_t previous_us, uint32_t previous_calls);
#endif
