#include "display.h"
#include <stdio.h>
#include "pico/stdlib.h"
#include "tusb.h"
#include "libdlo.h"
#include "dlo_usb.h"
#include "network.h"
#include "background.h"
#include "cube.h"
#include "frame_stats.h"

static dlo_dev_t display;
static uint8_t display_addr;
static uint8_t pending_addr;
static bool detached;
static bool faulted;
static dlo_view_t pages[2], atlas, glyph_atlas;
static unsigned back_page, upload_tile, upload_row, upload_glyph;
static uint64_t animation_start_ms;
static uint64_t previous_submit_us;
static uint32_t previous_frame_us, previous_drawcalls;
/* Incremented by the instrumented libdlo command encoders. */
uint32_t demo_dlo_command_count;
/* Conservative application ceiling; libdlo's reported size is not a probe. */
#ifndef DEMO_DISPLAY_MEMORY_BYTES
#define DEMO_DISPLAY_MEMORY_BYTES 2097152u
#endif

static void service(void) {
    tuh_task();
    network_task();
}

static bool prepare_views(void) {
    const dlo_mode_t *mode = dlo_get_mode(display);
    if (!mode || mode->view.width != SCENE_WIDTH ||
        mode->view.height != SCENE_HEIGHT || mode->view.bpp != 16) return false;
    const uint32_t page_bytes = SCENE_WIDTH * SCENE_HEIGHT * 2u;
    const uint32_t glyph_base = page_bytes * 2u + 256u * 256u * 2u;
    const uint32_t end = glyph_base + FRAME_STATS_ATLAS_WIDTH * FRAME_STATS_ATLAS_HEIGHT * 2u;
    if (end > DEMO_DISPLAY_MEMORY_BYTES || end > dlo_get_memory(display)) return false;
    pages[0] = mode->view;
    pages[0].base = 0;
    pages[1] = pages[0];
    pages[1].base = page_bytes;
    atlas = (dlo_view_t){.width=256, .height=256, .bpp=16, .base=page_bytes*2u};
    glyph_atlas = (dlo_view_t){.width=FRAME_STATS_ATLAS_WIDTH,
        .height=FRAME_STATS_ATLAS_HEIGHT, .bpp=16, .base=glyph_base};
    back_page = 1;
    upload_tile = upload_row = upload_glyph = 0;
    printf("display: pages + atlas use %lu bytes (configured ceiling %lu)\n",
           (unsigned long)end, (unsigned long)DEMO_DISPLAY_MEMORY_BYTES);
    return dlo_fill_rect(display, &pages[0], NULL, DLO_RGB(0,0,0)) == dlo_ok &&
           dlo_flush_usb(display, true) == dlo_ok;
}

/* One small flash-to-device upload per outer task; no 128 KiB RAM duplicate. */
static bool upload_step(void) {
    service();
    if (detached) return false;
    /* The pinned library's RGB565 reader can change the low green bit.
     * Expand one row and use its RGBX path, preserving all original 565 bits. */
    uint32_t row[DEMO_TILE_SIZE];
    for (unsigned y = 0; y < 8; ++y) {
        for (unsigned x = 0; x < DEMO_TILE_SIZE; ++x)
            row[x] = background_rgbx8888(demo_tiles[upload_tile][
                (upload_row + y) * DEMO_TILE_SIZE + x]);
        if (dlo_copy_rgbx8888_line(display, &atlas,
                (upload_tile % 2u) * DEMO_TILE_SIZE,
                (upload_tile / 2u) * DEMO_TILE_SIZE + upload_row + y,
                row, DEMO_TILE_SIZE) != dlo_ok) return false;
    }
    if (dlo_flush_usb(display, true) != dlo_ok) return false;
    upload_row += 8;
    if (upload_row == DEMO_TILE_SIZE) {
        upload_row = 0;
        ++upload_tile;
    }
    if (upload_tile == DEMO_TILE_COUNT)
        puts("display: tiles uploaded; uploading glyph atlas");
    return true;
}

/* Expand and upload each RGB565 glyph only during initialization. */
static bool upload_glyph_step(void) {
    service();
    if (detached) return false;
    uint16_t pixels[FRAME_STATS_GLYPH_SIZE * FRAME_STATS_GLYPH_SIZE];
    if (!frame_stats_glyph(upload_glyph, pixels)) return false;
    /* Only 0x0000/0xffff: the pinned RGB565 reader preserves both exactly. */
    dlo_fbuf_t bmp = {.width=FRAME_STATS_GLYPH_SIZE, .height=FRAME_STATS_GLYPH_SIZE, .fmt=dlo_pixfmt_rgb565,
        .base=pixels, .stride=FRAME_STATS_GLYPH_SIZE};
    dlo_dot_t dest = {.x=(upload_glyph % 16u)*FRAME_STATS_GLYPH_SIZE, .y=(upload_glyph / 16u)*FRAME_STATS_GLYPH_SIZE};
    if (dlo_copy_host_bmp(display, (dlo_bmpflags_t){0}, &bmp, &glyph_atlas, &dest) != dlo_ok ||
        dlo_flush_usb(display, true) != dlo_ok) return false;
    if (++upload_glyph == FRAME_STATS_GLYPH_COUNT) {
        previous_submit_us = 0;
        previous_frame_us = previous_drawcalls = 0;
        animation_start_ms = time_us_64() / 1000u;
        puts("display: glyph atlas uploaded; scrolling background ready");
    }
    return true;
}

static bool blit(void *ctx, unsigned tile, unsigned sx, unsigned sy,
                 unsigned dx, unsigned dy, unsigned w, unsigned h) {
    (void)ctx;
    service();
    if (detached) return false;
    dlo_rect_t src = {.origin={(int32_t)((tile%2u)*DEMO_TILE_SIZE+sx),
                               (int32_t)((tile/2u)*DEMO_TILE_SIZE+sy)},
                      .width=w, .height=h};
    dlo_dot_t dest = {.x=(int32_t)dx, .y=(int32_t)dy};
    return dlo_copy_rect(display, &atlas, &src, &pages[back_page], &dest) == dlo_ok;
}

static bool polygon_fill(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    (void)ctx;
    service();
    if (detached) return false;
    dlo_rect_t rect = {.origin={(int32_t)x, (int32_t)y}, .width=w, .height=h};
    return dlo_fill_rect(display, &pages[back_page], &rect,
        DLO_RGB(rgb >> 16, rgb >> 8, rgb)) == dlo_ok;
}

static bool text_blit(void *ctx, unsigned sx, unsigned sy, unsigned dx, unsigned dy) {
    (void)ctx;
    service();
    if (detached) return false;
    dlo_rect_t src = {.origin={(int32_t)sx, (int32_t)sy}, .width=FRAME_STATS_GLYPH_SIZE, .height=FRAME_STATS_GLYPH_SIZE};
    dlo_dot_t dest = {.x=(int32_t)dx, .y=(int32_t)dy};
    return dlo_copy_rect(display, &glyph_atlas, &src, &pages[back_page], &dest) == dlo_ok;
}

/* Defer synchronous libdlo calls until after tuh_task() returns. */
void tuh_mount_cb(uint8_t addr) {
    uint16_t vid = 0, pid = 0;
    tuh_vid_pid_get(addr, &vid, &pid);
    printf("usb: mount %u vid=%04x pid=%04x\n", addr, vid, pid);
    if (vid == 0x17e9 && !display && !pending_addr) pending_addr = addr;
}
void tuh_umount_cb(uint8_t addr) {
    printf("usb: unmount %u\n", addr);
    if (addr == pending_addr) pending_addr = 0;
    if (addr == display_addr) detached = true;
}

bool display_init(void) {
    if (dlo_init((dlo_init_t){0}) != dlo_ok) return false;
    dlo_usb_set_idle_callback(network_task);
    const tusb_rhport_init_t init = {.role = TUSB_ROLE_HOST, .speed = TUSB_SPEED_FULL};
    return tusb_init(BOARD_TUH_RHPORT, &init);
}

void display_task(bool online) {
    (void)online; /* Wi-Fi status remains on UART/LED; status is independent of the performance overlay. */
    tuh_task();
    if (detached) {
        dlo_release_device(display);
        display = NULL;
        display_addr = 0;
        detached = false;
        faulted = false;
    }
    if (pending_addr) {
        uint8_t addr = pending_addr;
        pending_addr = 0;
        display_addr = addr;
        dlo_retcode_t err = dlo_check_device(addr);
        if (err != dlo_ok) {
            const char *message = dlo_strerror(err);
            printf("display: device check failed: %u (%s)\n", (unsigned)err,
                   message ? message : "USB error details unavailable");
            display_addr = 0;
            return;
        }
        display = dlo_claim_first_device((dlo_claim_t){0}, 1000);
        if (!display) {
            puts("display: claim failed; check bulk endpoint log, then reconnect or reset Pico");
            display_addr = 0;
            return;
        }
        puts("display: claimed; requesting 640x480@60");
        /* The upstream mode table requires bpp=24 for lookup; the scanout
         * option converts the selected mode to RGB565 (16 bpp). */
        dlo_mode_t mode = {
            .view = {.width = SCENE_WIDTH, .height = SCENE_HEIGHT, .bpp = 24, .base = 0},
            .refresh = 60
        };
        err = dlo_set_mode(display, &mode);
        if (err != dlo_ok) {
            const char *message = dlo_strerror(err);
            printf("display: mode failed: %u (%s); reconnect or reset Pico\n",
                   (unsigned)err, message ? message : "USB error details unavailable");
            dlo_release_device(display);
            display = NULL;
            display_addr = 0;
            return;
        }
        faulted = !prepare_views();
        if (faulted) puts("display: RGB565 layout/clear failed; reconnect or reset Pico");
        else puts("display: uploading four RGB565 tiles");
    }
    if (display && !faulted && upload_tile < DEMO_TILE_COUNT) {
        if (!upload_step()) {
            puts("display: tile upload failed; reconnect adapter or reset Pico");
            faulted = true;
        }
        return;
    }
    if (display && !faulted && upload_glyph < FRAME_STATS_GLYPH_COUNT) {
        if (!upload_glyph_step()) {
            puts("display: glyph upload failed; reconnect adapter or reset Pico");
            faulted = true;
        }
        return;
    }
    if (display && !faulted) {
        /* Uncapped rendering; USB backpressure controls throughput.
         * Keep motion time-based: 40 px/s horizontally, 25 px/s vertically. */
        uint64_t frame_start = time_us_64();
        uint64_t elapsed = frame_start / 1000u - animation_start_ms;
        demo_dlo_command_count = 0;
        bool ok = background_draw(blit, NULL,
            (int32_t)((elapsed / 25u) % BACKGROUND_WIDTH),
            (int32_t)((elapsed / 40u) % BACKGROUND_HEIGHT));
        if (ok) ok = cube_draw(polygon_fill, NULL, (uint32_t)(elapsed % 180000u));
        if (ok) ok = frame_stats_draw(text_blit, NULL, previous_frame_us, previous_drawcalls);
        if (ok && !detached) ok = dlo_set_view_base(display, pages[back_page].base) == dlo_ok;
        else ok = false;
        if (ok) ok = dlo_flush_usb(display, true) == dlo_ok;
        if (!ok) {
            puts("display: draw failed; reconnect adapter or reset Pico");
            faulted = true;
        } else {
            /* Completed submission intervals include text rendering and USB
             * backpressure, plus the outer polling between frames. Not scanout time. */
            uint64_t now = time_us_64();
            uint64_t duration = now - (previous_submit_us ? previous_submit_us : frame_start);
            previous_frame_us = duration > UINT32_MAX ? UINT32_MAX : (uint32_t)duration;
            previous_submit_us = now;
            previous_drawcalls = demo_dlo_command_count;
            back_page ^= 1u;
        }
    }
}
