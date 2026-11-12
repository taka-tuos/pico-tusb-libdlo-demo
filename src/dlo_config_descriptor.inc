/* Project compatibility shim: included in the generated dlo_usb.c copy. */
#include "usb_descriptors.h"
uint8_t parse_config_descriptor(uint8_t dev_addr, tusb_desc_configuration_t const *desc_cfg)
{
    /* dlo_usb_open() fetches the configuration into uint16_t temp_buf[128]. */
    const uint8_t *raw = usb_find_displaylink_out((const uint8_t *)desc_cfg, 256);
    if (!raw) {
        puts("display: no bulk OUT endpoint in vendor interface (invalid or >256-byte configuration?)");
        return 0;
    }
    const tusb_desc_endpoint_t *ep = (const tusb_desc_endpoint_t *)raw;
    if (!tuh_edpt_open(dev_addr, ep)) {
        printf("display: cannot open bulk OUT ep=%02x\n", ep->bEndpointAddress);
        return 0;
    }
    printf("display: opened bulk OUT dev=%u ep=%02x packet=%u\n",
           dev_addr, ep->bEndpointAddress, tu_le16toh(ep->wMaxPacketSize));
    return ep->bEndpointAddress;
}

