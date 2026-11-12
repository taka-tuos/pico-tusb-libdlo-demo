#include "usb_descriptors.h"
#include <stdbool.h>

const uint8_t *usb_find_displaylink_out(const uint8_t *config, size_t available) {
    if (!config || available < 9 || config[0] < 9 || config[1] != 2) return NULL;
    size_t total = config[2] | ((size_t)config[3] << 8);
    if (total < config[0] || total > available) return NULL;
    bool vendor = false;
    const uint8_t *out = NULL;
    for (size_t pos = config[0]; pos < total;) {
        if (total - pos < 2) return NULL;
        const uint8_t *desc = config + pos;
        size_t len = desc[0];
        if (len < 2 || len > total - pos) return NULL;
        if (desc[1] == 4) { /* interface */
            if (len < 9) return NULL;
            vendor = desc[3] == 0 && desc[5] == 0xff;
        } else if (desc[1] == 5) { /* endpoint */
            if (len < 7) return NULL;
            if (vendor && !out && (desc[2] & 0x80) == 0 &&
                (desc[2] & 0x0f) != 0 && (desc[3] & 3) == 2) out = desc;
        }
        pos += len;
    }
    return out;
}
