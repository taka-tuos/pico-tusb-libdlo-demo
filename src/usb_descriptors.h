#pragma once
#include <stddef.h>
#include <stdint.h>

/* Find bulk OUT on a vendor interface at alternate setting zero.
 * Returns an endpoint descriptor inside config, or NULL on invalid/no match. */
const uint8_t *usb_find_displaylink_out(const uint8_t *config, size_t available);
