#include "usb_descriptors.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)

int main(void) {
    /* Synthetic vendor configuration, with no HID descriptor between interface
     * and endpoint. This 25-byte layout fails the upstream HID-based parser. */
    uint8_t plain[] = {
        9, 2, 25, 0, 1, 1, 0, 0x80, 50,
        9, 4, 0, 0, 1, 0xff, 0, 0, 0,
        7, 5, 1, 2, 64, 0, 0
    };
    CHECK(usb_find_displaylink_out(plain, sizeof(plain)) == plain + 18);
    uint8_t extra[] = {
        9, 2, 41, 0, 1, 1, 0, 0x80, 50,
        9, 4, 0, 0, 2, 0xff, 0, 0, 0,
        9, 0x21, 0, 0, 0, 0, 0, 0, 0,
        7, 5, 0x81, 2, 64, 0, 0,
        7, 5, 2, 2, 64, 0, 0
    };
    CHECK(usb_find_displaylink_out(extra, sizeof(extra)) == extra + 34);
    plain[21] = 3; /* interrupt OUT must not be opened as bulk */
    CHECK(!usb_find_displaylink_out(plain, sizeof(plain)));
    plain[21] = 2;
    plain[12] = 1; /* alternate setting not selected */
    CHECK(!usb_find_displaylink_out(plain, sizeof(plain)));
    plain[12] = 0;
    plain[14] = 3; /* HID interface */
    CHECK(!usb_find_displaylink_out(plain, sizeof(plain)));
    plain[14] = 0xff;
    CHECK(!usb_find_displaylink_out(plain, sizeof(plain) - 1));
    plain[18] = 0; /* no infinite loop on malformed length */
    CHECK(!usb_find_displaylink_out(plain, sizeof(plain)));
    plain[18] = 8; /* endpoint extends beyond total length */
    CHECK(!usb_find_displaylink_out(plain, sizeof(plain)));
    CHECK(!usb_find_displaylink_out(NULL, 0));
    puts("usb_descriptors: vendor bulk OUT, extra descriptors and invalid lengths OK");
    return 0;
}
