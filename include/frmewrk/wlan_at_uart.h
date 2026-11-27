#ifndef FRMEWRK_WLAN_AT_UART_H
#define FRMEWRK_WLAN_AT_UART_H

#include "frmewrk/config.h"

#if defined(__WLAN_RTL8723__) || defined(__WLAN_ESP8266_ATMODE__) || \
    defined(__WLAN_NinaW102__)

#include "hardware/uart.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WLAN_AT_UART_LINE_CAPACITY 128u

typedef enum {
    WLAN_AT_UART_NO_LINE,
    WLAN_AT_UART_LINE_READY,
    WLAN_AT_UART_LINE_TOO_LONG,
    WLAN_AT_UART_INVALID_LINE
} wlan_at_uart_line_status_t;

typedef struct {
    uart_inst_t *uart;
    uint8_t tx_pin;
    uint8_t rx_pin;
    char rx_line[WLAN_AT_UART_LINE_CAPACITY];
    size_t rx_length;
    bool discarding_line;
    bool initialized;
} wlan_at_uart_t;

bool wlan_at_uart_init(wlan_at_uart_t *transport, uart_inst_t *uart,
                       uint8_t tx_pin, uint8_t rx_pin, uint32_t baud_rate);
bool wlan_at_uart_send_command(wlan_at_uart_t *transport,
                               const char *command);
wlan_at_uart_line_status_t wlan_at_uart_poll_line(
    wlan_at_uart_t *transport, char *line, size_t line_capacity,
    size_t *line_length);
bool wlan_at_uart_deinit(wlan_at_uart_t *transport);

#endif

#endif
