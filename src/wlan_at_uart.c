#include "frmewrk/wlan_at_uart.h"

#if defined(__WLAN_RTL8723__) || defined(__WLAN_ESP8266_ATMODE__) || \
    defined(__WLAN_NinaW102__)

#include <string.h>

static bool uart_pins_valid(uart_inst_t *uart, uint8_t tx_pin, uint8_t rx_pin)
{
    static const uint8_t uart0_tx_pins[] = {0u, 12u, 16u, 28u};
    static const uint8_t uart0_rx_pins[] = {1u, 13u, 17u, 29u};
    static const uint8_t uart1_tx_pins[] = {4u, 8u, 20u, 24u};
    static const uint8_t uart1_rx_pins[] = {5u, 9u, 21u, 25u};
    const uint8_t *tx_pins;
    const uint8_t *rx_pins;

    if (uart == uart0) {
        tx_pins = uart0_tx_pins;
        rx_pins = uart0_rx_pins;
    } else if (uart == uart1) {
        tx_pins = uart1_tx_pins;
        rx_pins = uart1_rx_pins;
    } else {
        return false;
    }

    bool tx_valid = false;
    bool rx_valid = false;
    for (size_t index = 0u; index < 4u; ++index) {
        tx_valid = tx_valid || tx_pin == tx_pins[index];
        rx_valid = rx_valid || rx_pin == rx_pins[index];
    }
    return tx_valid && rx_valid && tx_pin != rx_pin;
}

bool wlan_at_uart_init(wlan_at_uart_t *transport, uart_inst_t *uart,
                       uint8_t tx_pin, uint8_t rx_pin, uint32_t baud_rate)
{
    if (transport == NULL) {
        return false;
    }
    transport->initialized = false;
    if (!uart_pins_valid(uart, tx_pin, rx_pin) || baud_rate == 0u) {
        return false;
    }

    transport->uart = uart;
    transport->tx_pin = tx_pin;
    transport->rx_pin = rx_pin;
    transport->rx_length = 0u;
    transport->discarding_line = false;
    if (uart_init(uart, baud_rate) == 0u) {
        return false;
    }
    uart_set_pin(uart, tx_pin, rx_pin, UART_PIN_NO_CHANGE,
                 UART_PIN_NO_CHANGE);
    uart_set_format(uart, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart, true);
    transport->initialized = true;
    return true;
}

bool wlan_at_uart_send_command(wlan_at_uart_t *transport,
                               const char *command)
{
    static const uint8_t terminator[] = {'\r', '\n'};
    if (transport == NULL || !transport->initialized || command == NULL) {
        return false;
    }

    const size_t length = strlen(command);
    if (length == 0u || length >= WLAN_AT_UART_LINE_CAPACITY) {
        return false;
    }
    for (size_t index = 0u; index < length; ++index) {
        if (command[index] == '\r' || command[index] == '\n') {
            return false;
        }
    }

    uart_write_blocking(transport->uart, (const uint8_t *)command, length);
    uart_write_blocking(transport->uart, terminator, sizeof(terminator));
    return true;
}

wlan_at_uart_line_status_t wlan_at_uart_poll_line(
    wlan_at_uart_t *transport, char *line, size_t line_capacity,
    size_t *line_length)
{
    if (transport == NULL || !transport->initialized || line == NULL ||
        line_capacity == 0u || line_length == NULL) {
        return WLAN_AT_UART_INVALID_LINE;
    }

    while (uart_is_readable(transport->uart)) {
        const char byte = (char)uart_getc(transport->uart);
        if (byte == '\r') {
            continue;
        }
        if (byte == '\n') {
            if (transport->discarding_line) {
                transport->discarding_line = false;
                transport->rx_length = 0u;
                return WLAN_AT_UART_LINE_TOO_LONG;
            }
            if (transport->rx_length == 0u) {
                continue;
            }
            if (transport->rx_length >= line_capacity) {
                transport->rx_length = 0u;
                return WLAN_AT_UART_LINE_TOO_LONG;
            }
            memcpy(line, transport->rx_line, transport->rx_length);
            line[transport->rx_length] = '\0';
            *line_length = transport->rx_length;
            transport->rx_length = 0u;
            return WLAN_AT_UART_LINE_READY;
        }
        if (byte == '\0') {
            transport->rx_length = 0u;
            transport->discarding_line = true;
            return WLAN_AT_UART_INVALID_LINE;
        }
        if (transport->discarding_line) {
            continue;
        }
        if (transport->rx_length >= sizeof(transport->rx_line)) {
            transport->rx_length = 0u;
            transport->discarding_line = true;
            continue;
        }
        transport->rx_line[transport->rx_length++] = byte;
    }
    return WLAN_AT_UART_NO_LINE;
}

bool wlan_at_uart_deinit(wlan_at_uart_t *transport)
{
    if (transport == NULL || !transport->initialized) {
        return false;
    }
    uart_deinit(transport->uart);
    transport->initialized = false;
    return true;
}

#endif
