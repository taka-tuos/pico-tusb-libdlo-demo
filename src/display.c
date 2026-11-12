#include "display.h"
#include <stdio.h>
#include "pico/stdlib.h"
#include "tusb.h"
#include "libdlo.h"
#include "dlo_usb.h"
#include "network.h"
#include "scene.h"

static dlo_dev_t display;
static uint8_t display_addr;
static uint8_t pending_addr;
static bool detached;
static bool faulted;
static absolute_time_t next_frame;
static uint32_t frame;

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

static bool fill(void *ctx, unsigned x, unsigned y, unsigned w, unsigned h, uint32_t rgb) {
    (void)ctx;
    if (detached) return false;
    dlo_rect_t rect = {.origin = {(int32_t)x, (int32_t)y}, .width = w, .height = h};
    return dlo_fill_rect(display, NULL, &rect,
        DLO_RGB(rgb >> 16, rgb >> 8, rgb)) == dlo_ok;
}

void display_task(bool online) {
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
        puts("display: ready (640x480 request)");
        faulted = false;
        frame = 0;
        next_frame = get_absolute_time();
    }
    if (display && !faulted && time_reached(next_frame)) {
        bool ok = scene_draw(fill, NULL, frame, online);
        if (ok) ok = dlo_flush_usb(display, true) == dlo_ok;
        if (!ok) {
            puts("display: draw failed; reconnect adapter or reset Pico");
            faulted = true;
        }
        frame += 8;
        next_frame = make_timeout_time_ms(100); /* Modest 10 Hz; no full MCU framebuffer. */
    }
}
