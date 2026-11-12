#include "network.h"
#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"
#ifdef DEMO_HAS_WIFI_CONFIG
#include "wifi_config.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#endif

static bool initialized;
static bool joining;
static bool online;
static absolute_time_t deadline;
static absolute_time_t retry_at;
static int last_status = 999;

bool network_init(void) {
    if (cyw43_arch_init()) {
        puts("wifi: CYW43 init failed; USB demo continues");
        return false;
    }
    initialized = true;
    cyw43_arch_enable_sta_mode();
    retry_at = get_absolute_time();
    if (!WIFI_SSID[0]) puts("wifi: no SSID configured; drawing demo only");
    return true;
}

bool network_online(void) { return online; }

void network_task(void) {
    if (!initialized) return;
    cyw43_arch_poll();
    if (!WIFI_SSID[0]) return;
    int status = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
    if (status != last_status) {
        printf("wifi: link status %d\n", status);
        last_status = status;
    }
    bool now_online = status == CYW43_LINK_UP;
    if (now_online && !online) {
        printf("wifi: IPv4 %s (ping this address from the LAN)\n",
               ip4addr_ntoa(netif_ip4_addr(&cyw43_state.netif[CYW43_ITF_STA])));
    }
    if (online != now_online) {
        online = now_online;
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, online);
        if (!online) {
            joining = false;
            retry_at = make_timeout_time_ms(10000);
        }
    }
    if (online) { joining = false; return; }
    if (joining && (status < 0 || time_reached(deadline))) {
        puts("wifi: connection failed/timed out; retry in 10s");
        cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA);
        joining = false;
        retry_at = make_timeout_time_ms(10000);
    }
    if (!joining && time_reached(retry_at)) {
        puts("wifi: connecting (30s timeout)");
        int rc = cyw43_arch_wifi_connect_async(WIFI_SSID, WIFI_PASSWORD,
            WIFI_PASSWORD[0] ? CYW43_AUTH_WPA2_AES_PSK : CYW43_AUTH_OPEN);
        joining = rc == 0;
        deadline = make_timeout_time_ms(30000);
        retry_at = make_timeout_time_ms(10000);
        if (rc) printf("wifi: connect start failed: %d\n", rc);
    }
}
