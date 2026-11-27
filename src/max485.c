#include "frmewrk/max485.h"

#ifdef __MAX485__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

static void set_direction(max485_t *transceiver, bool transmit)
{
    const bool driver_level = transmit
        ? transceiver->config.driver_enable_active_high
        : !transceiver->config.driver_enable_active_high;
    const bool receiver_level = transmit
        ? transceiver->config.receiver_enable_active_low
        : !transceiver->config.receiver_enable_active_low;

    gpio_put(transceiver->config.driver_enable_pin, driver_level);
    if (transceiver->config.receiver_enable_pin !=
        transceiver->config.driver_enable_pin) {
        gpio_put(transceiver->config.receiver_enable_pin, receiver_level);
    }
}

bool max485_init(max485_t *transceiver, const max485_config_t *config)
{
    if (transceiver == NULL) {
        return false;
    }
    transceiver->initialized = false;
    if (config == NULL ||
        (config->uart != uart0 && config->uart != uart1) ||
        !gpio_is_valid(config->driver_enable_pin) ||
        !gpio_is_valid(config->receiver_enable_pin) ||
        (config->driver_enable_pin == config->receiver_enable_pin &&
         config->driver_enable_active_high !=
             config->receiver_enable_active_low)) {
        return false;
    }

    transceiver->config = *config;
    gpio_init(config->driver_enable_pin);
    if (config->receiver_enable_pin != config->driver_enable_pin) {
        gpio_init(config->receiver_enable_pin);
    }
    set_direction(transceiver, false);
    gpio_set_dir(config->driver_enable_pin, GPIO_OUT);
    if (config->receiver_enable_pin != config->driver_enable_pin) {
        gpio_set_dir(config->receiver_enable_pin, GPIO_OUT);
    }
    transceiver->initialized = true;
    return true;
}

bool max485_set_receive(max485_t *transceiver)
{
    if (transceiver == NULL || !transceiver->initialized) {
        return false;
    }
    set_direction(transceiver, false);
    return true;
}

bool max485_write(max485_t *transceiver, const uint8_t *data, size_t length)
{
    if (transceiver == NULL || !transceiver->initialized ||
        (length != 0u && data == NULL)) {
        return false;
    }
    if (length == 0u) {
        return true;
    }

    set_direction(transceiver, true);
    if (transceiver->config.tx_enable_delay_us != 0u) {
        busy_wait_us_32(transceiver->config.tx_enable_delay_us);
    }
    uart_write_blocking(transceiver->config.uart, data, length);
    uart_tx_wait_blocking(transceiver->config.uart);
    if (transceiver->config.tx_disable_delay_us != 0u) {
        busy_wait_us_32(transceiver->config.tx_disable_delay_us);
    }
    set_direction(transceiver, false);
    return true;
}

bool max485_deinit(max485_t *transceiver)
{
    if (transceiver == NULL || !transceiver->initialized) {
        return false;
    }
    set_direction(transceiver, false);
    transceiver->initialized = false;
    return true;
}

#endif
