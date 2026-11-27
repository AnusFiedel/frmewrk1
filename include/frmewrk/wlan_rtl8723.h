#ifndef FRMEWRK_WLAN_RTL8723_H
#define FRMEWRK_WLAN_RTL8723_H

#include "frmewrk/config.h"

#ifdef __WLAN_RTL8723__

#include "frmewrk/wlan_at_uart.h"

typedef wlan_at_uart_t wlan_rtl8723_t;
typedef wlan_at_uart_line_status_t wlan_rtl8723_line_status_t;

#define WLAN_RTL8723_LINE_CAPACITY WLAN_AT_UART_LINE_CAPACITY
#define WLAN_RTL8723_NO_LINE WLAN_AT_UART_NO_LINE
#define WLAN_RTL8723_LINE_READY WLAN_AT_UART_LINE_READY
#define WLAN_RTL8723_LINE_TOO_LONG WLAN_AT_UART_LINE_TOO_LONG
#define WLAN_RTL8723_INVALID_LINE WLAN_AT_UART_INVALID_LINE

bool wlan_rtl8723_init(wlan_rtl8723_t *module, uart_inst_t *uart,
                       uint8_t tx_pin, uint8_t rx_pin, uint32_t baud_rate);
bool wlan_rtl8723_send_command(wlan_rtl8723_t *module,
                               const char *command);
wlan_rtl8723_line_status_t wlan_rtl8723_poll_line(
    wlan_rtl8723_t *module, char *line, size_t line_capacity,
    size_t *line_length);
bool wlan_rtl8723_deinit(wlan_rtl8723_t *module);

#endif

#endif
