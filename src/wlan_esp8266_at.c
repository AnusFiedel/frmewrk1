#include "frmewrk/wlan_esp8266_at.h"

#ifdef __WLAN_ESP8266_ATMODE__

bool wlan_esp8266_at_init(wlan_esp8266_at_t *module, uart_inst_t *uart,
                          uint8_t tx_pin, uint8_t rx_pin,
                          uint32_t baud_rate)
{
    return wlan_at_uart_init(module, uart, tx_pin, rx_pin, baud_rate);
}

bool wlan_esp8266_at_send_command(wlan_esp8266_at_t *module,
                                  const char *command)
{
    return wlan_at_uart_send_command(module, command);
}

wlan_esp8266_at_line_status_t wlan_esp8266_at_poll_line(
    wlan_esp8266_at_t *module, char *line, size_t line_capacity,
    size_t *line_length)
{
    return wlan_at_uart_poll_line(module, line, line_capacity, line_length);
}

bool wlan_esp8266_at_deinit(wlan_esp8266_at_t *module)
{
    return wlan_at_uart_deinit(module);
}

#endif
