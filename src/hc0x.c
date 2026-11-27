#include "frmewrk/hc0x.h"

#ifdef __HC0x__

static bool uart_pins_valid(uart_inst_t *uart, uint8_t tx_pin,
                            uint8_t rx_pin)
{
    static const uint8_t uart0_tx[] = {0u, 12u, 16u, 28u};
    static const uint8_t uart0_rx[] = {1u, 13u, 17u, 29u};
    static const uint8_t uart1_tx[] = {4u, 8u, 20u, 24u};
    static const uint8_t uart1_rx[] = {5u, 9u, 21u, 25u};
    const uint8_t *tx_pins;
    const uint8_t *rx_pins;
    if (uart == uart0) {
        tx_pins = uart0_tx;
        rx_pins = uart0_rx;
    } else if (uart == uart1) {
        tx_pins = uart1_tx;
        rx_pins = uart1_rx;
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

bool hc0x_init(hc0x_t *module, uart_inst_t *uart, uint8_t tx_pin,
               uint8_t rx_pin, uint32_t baud_rate)
{
    if (module == NULL || baud_rate == 0u ||
        !uart_pins_valid(uart, tx_pin, rx_pin)) {
        return false;
    }

    *module = (hc0x_t) {
        .uart = uart,
        .tx_pin = tx_pin,
        .rx_pin = rx_pin
    };
    if (uart_init(uart, baud_rate) == 0u) {
        return false;
    }
    uart_set_pin(uart, tx_pin, rx_pin,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_set_format(uart, 8u, 1u, UART_PARITY_NONE);
    uart_set_fifo_enabled(uart, true);
    module->initialized = true;
    return true;
}

bool hc0x_write(hc0x_t *module, const uint8_t *data, size_t length)
{
    if (module == NULL || !module->initialized ||
        (length != 0u && data == NULL)) {
        return false;
    }
    if (length != 0u) {
        uart_write_blocking(module->uart, data, length);
    }
    return true;
}

bool hc0x_read(hc0x_t *module, uint8_t *data, size_t capacity,
               size_t *bytes_read)
{
    if (module == NULL || !module->initialized || bytes_read == NULL ||
        (capacity != 0u && data == NULL)) {
        return false;
    }

    size_t count = 0u;
    while (count < capacity && uart_is_readable(module->uart)) {
        data[count++] = (uint8_t)uart_getc(module->uart);
    }
    *bytes_read = count;
    return true;
}

bool hc0x_deinit(hc0x_t *module)
{
    if (module == NULL || !module->initialized) {
        return false;
    }
    uart_deinit(module->uart);
    module->initialized = false;
    return true;
}

#endif
