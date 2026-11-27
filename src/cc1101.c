#include "frmewrk/cc1101.h"

#ifdef __CC1100__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <limits.h>

#define CC1101_SPI_MAX_BAUD_RATE 10000000u
#define CC1101_REGISTER_FREQ2 0x0Du
#define CC1101_REGISTER_CONFIG_LAST 0x2Eu
#define CC1101_REGISTER_STATUS_FIRST 0x30u
#define CC1101_REGISTER_STATUS_LAST 0x3Du
#define CC1101_REGISTER_FIFO 0x3Fu
#define CC1101_READ_FLAG 0x80u
#define CC1101_BURST_FLAG 0x40u
#define CC1101_RESET_CS_DELAY_US 40u
#define CC1101_DEFAULT_READY_TIMEOUT_US 10000u

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const cc1101_config_t *config)
{
    static const uint8_t spi0_miso[] = {0u, 4u, 16u, 20u};
    static const uint8_t spi0_sck[] = {2u, 6u, 18u, 22u};
    static const uint8_t spi0_mosi[] = {3u, 7u, 19u, 23u};
    static const uint8_t spi1_miso[] = {8u, 12u, 24u, 28u};
    static const uint8_t spi1_sck[] = {10u, 14u, 26u};
    static const uint8_t spi1_mosi[] = {11u, 15u, 27u};
    const uint8_t *miso_pins;
    const uint8_t *sck_pins;
    const uint8_t *mosi_pins;
    size_t miso_count;
    size_t sck_count;
    size_t mosi_count;

    if (config->spi == spi0) {
        miso_pins = spi0_miso;
        sck_pins = spi0_sck;
        mosi_pins = spi0_mosi;
        miso_count = sizeof(spi0_miso) / sizeof(spi0_miso[0]);
        sck_count = sizeof(spi0_sck) / sizeof(spi0_sck[0]);
        mosi_count = sizeof(spi0_mosi) / sizeof(spi0_mosi[0]);
    } else if (config->spi == spi1) {
        miso_pins = spi1_miso;
        sck_pins = spi1_sck;
        mosi_pins = spi1_mosi;
        miso_count = sizeof(spi1_miso) / sizeof(spi1_miso[0]);
        sck_count = sizeof(spi1_sck) / sizeof(spi1_sck[0]);
        mosi_count = sizeof(spi1_mosi) / sizeof(spi1_mosi[0]);
    } else {
        return false;
    }

    return pin_in_list(miso_pins, miso_count, config->miso_pin) &&
        pin_in_list(sck_pins, sck_count, config->sck_pin) &&
        pin_in_list(mosi_pins, mosi_count, config->mosi_pin) &&
        config->miso_pin != config->sck_pin &&
        config->miso_pin != config->mosi_pin &&
        config->sck_pin != config->mosi_pin;
}

static void select_device(cc1101_t *device)
{
    gpio_put(device->config.cs_pin, 0u);
}

static void deselect_device(cc1101_t *device)
{
    gpio_put(device->config.cs_pin, 1u);
}

static bool wait_ready(cc1101_t *device)
{
    const uint32_t started = time_us_32();
    do {
        if (gpio_get(device->config.miso_pin) == 0u) {
            return true;
        }
        tight_loop_contents();
    } while ((uint32_t)(time_us_32() - started) <
             device->config.ready_timeout_us);
    return false;
}

static bool transfer(cc1101_t *device, uint8_t command,
                     const uint8_t *tx_data, uint8_t *rx_data,
                     size_t length, uint8_t *status)
{
    if (device == NULL || !device->initialized ||
        length > (size_t)INT_MAX ||
        (length > 0u && tx_data == NULL && rx_data == NULL) ||
        (tx_data != NULL && rx_data != NULL)) {
        return false;
    }

    select_device(device);
    if (!wait_ready(device)) {
        deselect_device(device);
        return false;
    }

    uint8_t received_status = 0u;
    const int command_transferred = spi_write_read_blocking(
        device->config.spi, &command, &received_status, 1u);
    const int data_transferred = command_transferred == 1
        ? (tx_data != NULL
            ? spi_write_blocking(device->config.spi, tx_data, length)
            : (rx_data != NULL
                ? spi_read_blocking(device->config.spi, 0u, rx_data, length)
                : 0))
        : -1;
    deselect_device(device);

    if (status != NULL && command_transferred == 1) {
        *status = received_status;
    }
    return command_transferred == 1 &&
        data_transferred == (int)length;
}

static bool valid_register_range(uint8_t address, size_t length,
                                 bool write)
{
    if (length == 0u) {
        return false;
    }
    if (address <= CC1101_REGISTER_CONFIG_LAST) {
        return length <= (size_t)CC1101_REGISTER_CONFIG_LAST + 1u - address;
    }
    return !write && address >= CC1101_REGISTER_STATUS_FIRST &&
        address <= CC1101_REGISTER_STATUS_LAST &&
        length <= (size_t)CC1101_REGISTER_STATUS_LAST + 1u - address;
}

bool cc1101_read_registers(cc1101_t *device, uint8_t address, uint8_t *data,
                           size_t length)
{
    if (data == NULL || !valid_register_range(address, length, false)) {
        return false;
    }

    const bool status_register =
        address >= CC1101_REGISTER_STATUS_FIRST;
    const uint8_t command = (uint8_t)(address | CC1101_READ_FLAG |
        ((length > 1u || status_register) ? CC1101_BURST_FLAG : 0u));
    return transfer(device, command, NULL, data, length, NULL);
}

bool cc1101_write_registers(cc1101_t *device, uint8_t address,
                            const uint8_t *data, size_t length)
{
    if (data == NULL || !valid_register_range(address, length, true)) {
        return false;
    }

    const uint8_t command = (uint8_t)(address |
        (length > 1u ? CC1101_BURST_FLAG : 0u));
    return transfer(device, command, data, NULL, length, NULL);
}

bool cc1101_read_register(cc1101_t *device, uint8_t address, uint8_t *value)
{
    return cc1101_read_registers(device, address, value, 1u);
}

bool cc1101_write_register(cc1101_t *device, uint8_t address, uint8_t value)
{
    return cc1101_write_registers(device, address, &value, 1u);
}

bool cc1101_strobe(cc1101_t *device, cc1101_strobe_t strobe,
                   uint8_t *status)
{
    const uint8_t command = (uint8_t)strobe;
    if (command < 0x30u || command > 0x3Du) {
        return false;
    }
    return transfer(device, command, NULL, NULL, 0u, status);
}

bool cc1101_get_status(cc1101_t *device, uint8_t *status)
{
    return cc1101_strobe(device, CC1101_STROBE_NO_OPERATION, status);
}

bool cc1101_read_fifo(cc1101_t *device, uint8_t *data, size_t length)
{
    if (data == NULL || length == 0u || length > CC1101_FIFO_SIZE) {
        return false;
    }
    return transfer(device, CC1101_REGISTER_FIFO |
                    CC1101_READ_FLAG | CC1101_BURST_FLAG,
                    NULL, data, length, NULL);
}

bool cc1101_write_fifo(cc1101_t *device, const uint8_t *data, size_t length)
{
    if (data == NULL || length == 0u || length > CC1101_FIFO_SIZE) {
        return false;
    }
    return transfer(device, CC1101_REGISTER_FIFO | CC1101_BURST_FLAG,
                    data, NULL, length, NULL);
}

bool cc1101_set_frequency(cc1101_t *device, uint32_t frequency_hz)
{
    const bool supported_band =
        (frequency_hz >= 300000000u && frequency_hz <= 348000000u) ||
        (frequency_hz >= 387000000u && frequency_hz <= 464000000u) ||
        (frequency_hz >= 779000000u && frequency_hz <= 928000000u);
    if (device == NULL || !device->initialized || !supported_band ||
        device->config.crystal_hz == 0u ||
        !cc1101_strobe(device, CC1101_STROBE_IDLE, NULL)) {
        return false;
    }

    const uint32_t frequency_word = (uint32_t)(
        ((uint64_t)frequency_hz * 65536u +
         device->config.crystal_hz / 2u) /
        device->config.crystal_hz);
    const uint8_t registers[] = {
        (uint8_t)(frequency_word >> 16u),
        (uint8_t)(frequency_word >> 8u),
        (uint8_t)frequency_word
    };
    return cc1101_write_registers(device, CC1101_REGISTER_FREQ2,
                                  registers, sizeof(registers));
}

bool cc1101_init(cc1101_t *device, const cc1101_config_t *config)
{
    if (device == NULL) {
        return false;
    }
    device->initialized = false;
    if (config == NULL || !spi_pins_valid(config) ||
        !gpio_is_valid(config->cs_pin) ||
        config->cs_pin == config->miso_pin ||
        config->cs_pin == config->sck_pin ||
        config->cs_pin == config->mosi_pin ||
        config->spi_baud_rate == 0u ||
        config->spi_baud_rate > CC1101_SPI_MAX_BAUD_RATE ||
        config->crystal_hz == 0u) {
        return false;
    }

    device->config = *config;
    if (device->config.ready_timeout_us == 0u) {
        device->config.ready_timeout_us =
            CC1101_DEFAULT_READY_TIMEOUT_US;
    }
    if (spi_init(config->spi, config->spi_baud_rate) == 0u) {
        return false;
    }
    spi_set_format(config->spi, 8u, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(config->miso_pin, GPIO_FUNC_SPI);
    gpio_set_function(config->sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(config->mosi_pin, GPIO_FUNC_SPI);
    gpio_init(config->cs_pin);
    gpio_put(config->cs_pin, 1u);
    gpio_set_dir(config->cs_pin, GPIO_OUT);
    device->initialized = true;

    busy_wait_us_32(CC1101_RESET_CS_DELAY_US);
    select_device(device);
    const bool ready_before_reset = wait_ready(device);
    deselect_device(device);
    if (!ready_before_reset) {
        (void)cc1101_deinit(device);
        return false;
    }
    busy_wait_us_32(CC1101_RESET_CS_DELAY_US);
    if (!cc1101_strobe(device, CC1101_STROBE_RESET, NULL)) {
        (void)cc1101_deinit(device);
        return false;
    }
    select_device(device);
    const bool reset_complete = wait_ready(device);
    deselect_device(device);
    if (!reset_complete) {
        (void)cc1101_deinit(device);
        return false;
    }
    return true;
}

bool cc1101_deinit(cc1101_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }

    deselect_device(device);
    gpio_set_dir(device->config.cs_pin, GPIO_IN);
    gpio_set_function(device->config.miso_pin, GPIO_FUNC_SIO);
    gpio_set_function(device->config.sck_pin, GPIO_FUNC_SIO);
    gpio_set_function(device->config.mosi_pin, GPIO_FUNC_SIO);
    gpio_set_dir(device->config.miso_pin, GPIO_IN);
    gpio_set_dir(device->config.sck_pin, GPIO_IN);
    gpio_set_dir(device->config.mosi_pin, GPIO_IN);
    spi_deinit(device->config.spi);
    device->initialized = false;
    return true;
}

#endif
