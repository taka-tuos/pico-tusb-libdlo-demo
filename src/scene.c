#include "scene.h"
#include <stddef.h>

bool scene_draw(scene_fill_fn fill, void *ctx, uint32_t frame, bool online) {
    static const uint32_t bars[] = {
        0xffffff, 0xffff00, 0x00ffff, 0x00ff00,
        0xff00ff, 0xff0000, 0x0000ff, 0x000000
    };
    if (fill == NULL || !fill(ctx, 0, 0, SCENE_WIDTH, SCENE_HEIGHT, SCENE_BACKGROUND))
        return false;
    for (unsigned i = 0; i < 8; ++i) {
        if (!fill(ctx, i * 80, 0, 80, 120, bars[i])) return false;
    }
    if (!fill(ctx, 20, 140, 600, 32, online ? SCENE_ONLINE : SCENE_OFFLINE))
        return false;
    /* 0..576 keeps the 64-pixel square inside the viewport, including wrap. */
    return fill(ctx, (frame % 577u), 260, 64, 64, 0xffffff);
}
