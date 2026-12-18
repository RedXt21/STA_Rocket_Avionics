#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"

#define GPS_UART uart1
#define GPS_TX_PIN 4   // Pico TX -> GPS RX
#define GPS_RX_PIN 5   // Pico RX <- GPS TX

int main() {
    stdio_init_all();
    uart_init(GPS_UART, 9600);
    gpio_set_function(GPS_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(GPS_RX_PIN, GPIO_FUNC_UART);
    sleep_ms(2000);
    printf("GPS test start\n");
    while (true) {
        if (uart_is_readable(GPS_UART)) {
            putchar(uart_getc(GPS_UART));   // forward GPS text to USB
        }
    }
}