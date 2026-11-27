#ifndef FRMEWRK_WLAN_NINA_W102_H
#define FRMEWRK_WLAN_NINA_W102_H

#include "frmewrk/config.h"

#ifdef __WLAN_NinaW102__

#include "frmewrk/wlan_at_uart.h"

typedef wlan_at_uart_t wlan_nina_w102_t;
typedef wlan_at_uart_line_status_t wlan_nina_w102_line_status_t;

#define WLAN_NINA_W102_LINE_CAPACITY WLAN_AT_UART_LINE_CAPACITY
#define WLAN_NINA_W102_NO_LINE WLAN_AT_UART_NO_LINE
#define WLAN_NINA_W102_LINE_READY WLAN_AT_UART_LINE_READY
#define WLAN_NINA_W102_LINE_TOO_LONG WLAN_AT_UART_LINE_TOO_LONG
#define WLAN_NINA_W102_INVALID_LINE WLAN_AT_UART_INVALID_LINE

bool wlan_nina_w102_init(wlan_nina_w102_t *module, uart_inst_t *uart,
                         uint8_t tx_pin, uint8_t rx_pin,
                         uint32_t baud_rate);
bool wlan_nina_w102_send_command(wlan_nina_w102_t *module,
                                 const char *command);
wlan_nina_w102_line_status_t wlan_nina_w102_poll_line(
    wlan_nina_w102_t *module, char *line, size_t line_capacity,
    size_t *line_length);
bool wlan_nina_w102_deinit(wlan_nina_w102_t *module);

#endif

#endif
