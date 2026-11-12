#ifndef DEMO_SCENE_H
#define DEMO_SCENE_H
#include <stdbool.h>
#include <stdint.h>
#define SCENE_WIDTH 640u
#define SCENE_HEIGHT 480u
#define SCENE_BACKGROUND 0x101820u
#define SCENE_ONLINE 0x20c060u
#define SCENE_OFFLINE 0xe09020u
/* Colors use 0xRRGGBB, independent of the DisplayLink pixel format. */
typedef bool (*scene_fill_fn)(void *ctx, unsigned x, unsigned y,
                              unsigned w, unsigned h, uint32_t rgb);
/* Returns false immediately if a drawing operation fails. */
bool scene_draw(scene_fill_fn fill, void *ctx, uint32_t frame, bool online);
#endif
