#include "frmewrk/cmt2300a.h"

#ifdef __CMT2300A__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#define CMT2300A_REGISTER_FIFO_CONTROL 0x69u
#define CMT2300A_REGISTER_FIFO_CLEAR 0x6Cu
#define CMT2300A_FIFO_SELECT_RX 0x00u
#define CMT2300A_FIFO_SELECT_TX 0x04u
#define CMT2300A_FIFO_READ 0x00u
#define CMT2300A_FIFO_WRITE 0x01u
#define CMT2300A_FIFO_CLEAR_RX 0x02u
#define CMT2300A_FIFO_CLEAR_TX 0x01u
#define CMT2300A_FIFO_CONTROL_MASK 0x05u

static bool pins_valid(const cmt2300a_config_t *config)
{
    return config->sdio_pin < NUM_BANK0_GPIOS &&
        config->sck_pin < NUM_BANK0_GPIOS &&
        config->register_cs_pin < NUM_BANK0_GPIOS &&
        config->fifo_cs_pin < NUM_BANK0_GPIOS &&
        config->sdio_pin != config->sck_pin &&
        config->sdio_pin != config->register_cs_pin &&
        config->sdio_pin != config->fifo_cs_pin &&
        config->sck_pin != config->register_cs_pin &&
        config->sck_pin != config->fifo_cs_pin &&
        config->register_cs_pin != config->fifo_cs_pin;
}

static void wait_half_period(const cmt2300a_t *device)
{
    busy_wait_us_32(device->half_period_us);
}

static void send_bit(cmt2300a_t *device, bool value)
{
    gpio_put(device->config.sck_pin, 0u);
    gpio_put(device->config.sdio_pin, value ? 1u : 0u);
    wait_half_period(device);
    gpio_put(device->config.sck_pin, 1u);
    wait_half_period(device);
    gpio_put(device->config.sck_pin, 0u);
}

static bool receive_bit(cmt2300a_t *device)
{
    gpio_put(device->config.sck_pin, 0u);
    wait_half_period(device);
    gpio_put(device->config.sck_pin, 1u);
    wait_half_period(device);
    const bool value = gpio_get(device->config.sdio_pin) != 0u;
    gpio_put(device->config.sck_pin, 0u);
    return value;
}

static void send_bits(cmt2300a_t *device, uint8_t value, uint8_t bit_count)
{
    for (uint8_t bit = bit_count; bit > 0u; --bit) {
        send_bit(device, ((value >> (bit - 1u)) & 1u) != 0u);
    }
}

static uint8_t receive_byte(cmt2300a_t *device)
{
    uint8_t value = 0u;
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        value = (uint8_t)((value << 1u) |
                          (receive_bit(device) ? 1u : 0u));
    }
    return value;
}

static void begin_register_access(cmt2300a_t *device)
{
    gpio_put(device->config.register_cs_pin, 0u);
    busy_wait_us_32(1u);
}

static void end_register_access(cmt2300a_t *device)
{
    gpio_put(device->config.register_cs_pin, 1u);
    gpio_put(device->config.sck_pin, 0u);
    gpio_set_dir(device->config.sdio_pin, GPIO_IN);
}

static bool write_register(cmt2300a_t *device, uint8_t address,
                           uint8_t value)
{
    begin_register_access(device);
    gpio_set_dir(device->config.sdio_pin, GPIO_OUT);
    send_bit(device, false);
    send_bits(device, (uint8_t)(address & 0x7Fu), 7u);
    send_bits(device, value, 8u);
    end_register_access(device);
    return true;
}

bool cmt2300a_init(cmt2300a_t *device, const cmt2300a_config_t *config)
{
    if (device == NULL || config == NULL || !pins_valid(config) ||
        config->spi_clock_hz == 0u ||
        config->spi_clock_hz > CMT2300A_MAX_SPI_CLOCK_HZ) {
        return false;
    }

    const uint32_t half_period_us =
        (500000u + config->spi_clock_hz - 1u) / config->spi_clock_hz;

    gpio_init(config->sdio_pin);
    gpio_put(config->sdio_pin, 0u);
    gpio_set_dir(config->sdio_pin, GPIO_IN);
    gpio_init(config->sck_pin);
    gpio_put(config->sck_pin, 0u);
    gpio_set_dir(config->sck_pin, GPIO_OUT);
    gpio_init(config->register_cs_pin);
    gpio_put(config->register_cs_pin, 1u);
    gpio_set_dir(config->register_cs_pin, GPIO_OUT);
    gpio_init(config->fifo_cs_pin);
    gpio_put(config->fifo_cs_pin, 1u);
    gpio_set_dir(config->fifo_cs_pin, GPIO_OUT);

    *device = (cmt2300a_t) {
        .config = *config,
        .half_period_us = half_period_us,
        .initialized = true
    };
    return true;
}

bool cmt2300a_read_register(cmt2300a_t *device, uint8_t address,
                            uint8_t *value)
{
    if (device == NULL || !device->initialized || value == NULL) {
        return false;
    }

    begin_register_access(device);
    gpio_set_dir(device->config.sdio_pin, GPIO_OUT);
    send_bit(device, true);
    send_bits(device, (uint8_t)(address & 0x7Fu), 7u);
    gpio_set_dir(device->config.sdio_pin, GPIO_IN);
    *value = receive_byte(device);
    end_register_access(device);
    return true;
}

bool cmt2300a_write_register(cmt2300a_t *device, uint8_t address,
                             uint8_t value)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    return write_register(device, address, value);
}

static bool select_fifo(cmt2300a_t *device, uint8_t direction)
{
    uint8_t control;
    if (!cmt2300a_read_register(device, CMT2300A_REGISTER_FIFO_CONTROL,
                                &control)) {
        return false;
    }
    control = (uint8_t)((control & (uint8_t)~CMT2300A_FIFO_CONTROL_MASK) |
                        direction);
    return write_register(device, CMT2300A_REGISTER_FIFO_CONTROL, control);
}

bool cmt2300a_read_fifo(cmt2300a_t *device, uint8_t *data, size_t length)
{
    if (device == NULL || !device->initialized || data == NULL ||
        length == 0u || !select_fifo(device, CMT2300A_FIFO_SELECT_RX |
                                            CMT2300A_FIFO_READ)) {
        return false;
    }

    gpio_put(device->config.fifo_cs_pin, 0u);
    busy_wait_us_32(1u);
    gpio_set_dir(device->config.sdio_pin, GPIO_IN);
    for (size_t index = 0u; index < length; ++index) {
        data[index] = receive_byte(device);
    }
    gpio_put(device->config.fifo_cs_pin, 1u);
    gpio_put(device->config.sck_pin, 0u);
    return true;
}

bool cmt2300a_write_fifo(cmt2300a_t *device, const uint8_t *data,
                         size_t length)
{
    if (device == NULL || !device->initialized || data == NULL ||
        length == 0u || !select_fifo(device, CMT2300A_FIFO_SELECT_TX |
                                            CMT2300A_FIFO_WRITE)) {
        return false;
    }

    gpio_put(device->config.fifo_cs_pin, 0u);
    busy_wait_us_32(1u);
    gpio_set_dir(device->config.sdio_pin, GPIO_OUT);
    for (size_t index = 0u; index < length; ++index) {
        send_bits(device, data[index], 8u);
    }
    gpio_put(device->config.fifo_cs_pin, 1u);
    gpio_put(device->config.sck_pin, 0u);
    gpio_set_dir(device->config.sdio_pin, GPIO_IN);
    return true;
}

static bool clear_fifo(cmt2300a_t *device, uint8_t fifo_mask)
{
    return device != NULL && device->initialized &&
        write_register(device, CMT2300A_REGISTER_FIFO_CLEAR, fifo_mask);
}

bool cmt2300a_clear_rx_fifo(cmt2300a_t *device)
{
    return clear_fifo(device, CMT2300A_FIFO_CLEAR_RX);
}

bool cmt2300a_clear_tx_fifo(cmt2300a_t *device)
{
    return clear_fifo(device, CMT2300A_FIFO_CLEAR_TX);
}

bool cmt2300a_deinit(cmt2300a_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }

    gpio_put(device->config.register_cs_pin, 1u);
    gpio_put(device->config.fifo_cs_pin, 1u);
    gpio_put(device->config.sck_pin, 0u);
    gpio_set_dir(device->config.sdio_pin, GPIO_IN);
    gpio_set_dir(device->config.sck_pin, GPIO_IN);
    gpio_set_dir(device->config.register_cs_pin, GPIO_IN);
    gpio_set_dir(device->config.fifo_cs_pin, GPIO_IN);
    device->initialized = false;
    return true;
}

#endif
