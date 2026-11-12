#include <stdio.h>
#include "pico/stdlib.h"
#include "display.h"
#include "network.h"

int main(void) {
    stdio_init_all();
    puts("Pico W: DisplayLink + Wi-Fi demo (UART 115200)");
    network_init();
    if (!display_init()) {
        puts("usb: initialization failed");
        while (true) { network_task(); sleep_ms(1); }
    }
    while (true) {
        network_task();
        display_task(network_online());
        tight_loop_contents();
    }
}
