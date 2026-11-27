#ifndef FRMEWRK_WLAN_ESP8266_AT_H
#define FRMEWRK_WLAN_ESP8266_AT_H

#include "frmewrk/config.h"

#ifdef __WLAN_ESP8266_ATMODE__

#include "frmewrk/wlan_at_uart.h"

typedef wlan_at_uart_t wlan_esp8266_at_t;
typedef wlan_at_uart_line_status_t wlan_esp8266_at_line_status_t;

#define WLAN_ESP8266_AT_NO_LINE WLAN_AT_UART_NO_LINE
#define WLAN_ESP8266_AT_LINE_READY WLAN_AT_UART_LINE_READY
#define WLAN_ESP8266_AT_LINE_TOO_LONG WLAN_AT_UART_LINE_TOO_LONG
#define WLAN_ESP8266_AT_INVALID_LINE WLAN_AT_UART_INVALID_LINE

bool wlan_esp8266_at_init(wlan_esp8266_at_t *module, uart_inst_t *uart,
                          uint8_t tx_pin, uint8_t rx_pin,
                          uint32_t baud_rate);
bool wlan_esp8266_at_send_command(wlan_esp8266_at_t *module,
                                  const char *command);
wlan_esp8266_at_line_status_t wlan_esp8266_at_poll_line(
    wlan_esp8266_at_t *module, char *line, size_t line_capacity,
    size_t *line_length);
bool wlan_esp8266_at_deinit(wlan_esp8266_at_t *module);

#endif

#endif
