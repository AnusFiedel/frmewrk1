#include "frmewrk/rfm69.h"

#ifdef __RFM69__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <limits.h>

#define RFM69_SPI_MAX_BAUD_RATE 10000000u
#define RFM69_RESET_PULSE_US 1000u
#define RFM69_RESET_SETTLE_US 6000u
#define RFM69_REGISTER_FIFO 0x00u
#define RFM69_REGISTER_OP_MODE 0x01u
#define RFM69_REGISTER_FRF_MSB 0x07u
#define RFM69_MODE_MASK 0x07u
#define RFM69_MIN_FREQUENCY_HZ 290000000u
#define RFM69_MAX_FREQUENCY_HZ 1020000000u
#define RFM69_FRF_STEP_NUMERATOR (1ull << 19u)
#define RFM69_FRF_STEP_DENOMINATOR 32000000ull

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const rfm69_config_t *config)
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

static void select_device(rfm69_t *device)
{
    gpio_put(device->config.cs_pin, 0u);
}

static void deselect_device(rfm69_t *device)
{
    gpio_put(device->config.cs_pin, 1u);
}

static bool transfer_registers(rfm69_t *device, uint8_t address,
                               bool write, const uint8_t *tx_data,
                               uint8_t *rx_data, size_t length)
{
    if (device == NULL || !device->initialized || address > 0x7Fu ||
        length == 0u || length > (size_t)INT_MAX ||
        length > 0x80u - (size_t)address ||
        (write ? tx_data == NULL : rx_data == NULL)) {
        return false;
    }

    const uint8_t command = (uint8_t)(address | (write ? 0x80u : 0u));
    select_device(device);
    const int command_written =
        spi_write_blocking(device->config.spi, &command, 1u);
    const int data_transferred = command_written == 1
        ? (write
            ? spi_write_blocking(device->config.spi, tx_data, length)
            : spi_read_blocking(device->config.spi, 0u, rx_data, length))
        : -1;
    deselect_device(device);
    return command_written == 1 && data_transferred == (int)length;
}

bool rfm69_read_registers(rfm69_t *device, uint8_t address, uint8_t *data,
                          size_t length)
{
    return transfer_registers(device, address, false, NULL, data, length);
}

bool rfm69_write_registers(rfm69_t *device, uint8_t address,
                           const uint8_t *data, size_t length)
{
    return transfer_registers(device, address, true, data, NULL, length);
}

bool rfm69_read_register(rfm69_t *device, uint8_t address, uint8_t *value)
{
    return rfm69_read_registers(device, address, value, 1u);
}

bool rfm69_write_register(rfm69_t *device, uint8_t address, uint8_t value)
{
    return rfm69_write_registers(device, address, &value, 1u);
}

static bool transfer_fifo(rfm69_t *device, bool write, const uint8_t *tx_data,
                          uint8_t *rx_data, size_t length)
{
    if (device == NULL || !device->initialized || length == 0u ||
        length > RFM69_FIFO_SIZE || length > (size_t)INT_MAX ||
        (write ? tx_data == NULL : rx_data == NULL)) {
        return false;
    }

    const uint8_t command =
        (uint8_t)(RFM69_REGISTER_FIFO | (write ? 0x80u : 0u));
    select_device(device);
    const int command_written =
        spi_write_blocking(device->config.spi, &command, 1u);
    const int data_transferred = command_written == 1
        ? (write
            ? spi_write_blocking(device->config.spi, tx_data, length)
            : spi_read_blocking(device->config.spi, 0u, rx_data, length))
        : -1;
    deselect_device(device);
    return command_written == 1 && data_transferred == (int)length;
}

bool rfm69_read_fifo(rfm69_t *device, uint8_t *data, size_t length)
{
    return transfer_fifo(device, false, NULL, data, length);
}

bool rfm69_write_fifo(rfm69_t *device, const uint8_t *data, size_t length)
{
    return transfer_fifo(device, true, data, NULL, length);
}

bool rfm69_set_mode(rfm69_t *device, rfm69_mode_t mode)
{
    uint8_t mode_bits;
    switch (mode) {
    case RFM69_MODE_SLEEP:
        mode_bits = 0x00u;
        break;
    case RFM69_MODE_STANDBY:
        mode_bits = 0x01u;
        break;
    case RFM69_MODE_SYNTHESIZER:
        mode_bits = 0x02u;
        break;
    case RFM69_MODE_TX:
        mode_bits = 0x03u;
        break;
    case RFM69_MODE_RX:
        mode_bits = 0x04u;
        break;
    default:
        return false;
    }

    uint8_t operation_mode;
    if (!rfm69_read_register(device, RFM69_REGISTER_OP_MODE,
                             &operation_mode)) {
        return false;
    }
    operation_mode = (uint8_t)((operation_mode & (uint8_t)~RFM69_MODE_MASK) |
                               mode_bits);
    return rfm69_write_register(device, RFM69_REGISTER_OP_MODE,
                                operation_mode);
}

bool rfm69_set_frequency(rfm69_t *device, uint32_t frequency_hz)
{
    if (device == NULL || !device->initialized ||
        frequency_hz < RFM69_MIN_FREQUENCY_HZ ||
        frequency_hz > RFM69_MAX_FREQUENCY_HZ ||
        !rfm69_set_mode(device, RFM69_MODE_STANDBY)) {
        return false;
    }

    const uint32_t frf = (uint32_t)(
        ((uint64_t)frequency_hz * RFM69_FRF_STEP_NUMERATOR +
         RFM69_FRF_STEP_DENOMINATOR / 2u) /
        RFM69_FRF_STEP_DENOMINATOR);
    const uint8_t frequency_registers[] = {
        (uint8_t)(frf >> 16u),
        (uint8_t)(frf >> 8u),
        (uint8_t)frf
    };
    return rfm69_write_registers(device, RFM69_REGISTER_FRF_MSB,
                                 frequency_registers,
                                 sizeof(frequency_registers));
}

bool rfm69_get_version(rfm69_t *device, uint8_t *version)
{
    return rfm69_read_register(device, RFM69_VERSION_REGISTER, version);
}

bool rfm69_init(rfm69_t *device, const rfm69_config_t *config)
{
    if (device == NULL) {
        return false;
    }
    device->initialized = false;
    if (config == NULL || !spi_pins_valid(config) ||
        !gpio_is_valid(config->cs_pin) ||
        !gpio_is_valid(config->reset_pin) ||
        config->spi_baud_rate == 0u ||
        config->spi_baud_rate > RFM69_SPI_MAX_BAUD_RATE ||
        config->cs_pin == config->miso_pin ||
        config->cs_pin == config->sck_pin ||
        config->cs_pin == config->mosi_pin ||
        config->reset_pin == config->miso_pin ||
        config->reset_pin == config->sck_pin ||
        config->reset_pin == config->mosi_pin ||
        config->reset_pin == config->cs_pin) {
        return false;
    }

    device->config = *config;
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
    gpio_init(config->reset_pin);
    const uint32_t reset_asserted = config->reset_active_high ? 1u : 0u;
    gpio_put(config->reset_pin, reset_asserted);
    gpio_set_dir(config->reset_pin, GPIO_OUT);
    busy_wait_us_32(RFM69_RESET_PULSE_US);
    gpio_put(config->reset_pin, config->reset_active_high ? 0u : 1u);
    busy_wait_us_32(RFM69_RESET_SETTLE_US);
    device->initialized = true;

    uint8_t version;
    if (!rfm69_get_version(device, &version) ||
        version != RFM69_EXPECTED_VERSION ||
        !rfm69_set_mode(device, RFM69_MODE_STANDBY)) {
        (void)rfm69_deinit(device);
        return false;
    }
    return true;
}

bool rfm69_deinit(rfm69_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }

    deselect_device(device);
    gpio_put(device->config.reset_pin,
             device->config.reset_active_high ? 0u : 1u);
    gpio_set_dir(device->config.cs_pin, GPIO_IN);
    gpio_set_dir(device->config.reset_pin, GPIO_IN);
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
