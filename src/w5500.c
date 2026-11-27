#include "frmewrk/w5500.h"

#ifdef __W5x00__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <limits.h>
#include <string.h>

#define W5500_SPI_MAX_BAUD_RATE 80000000u
#define W5500_MODE_REGISTER 0x0000u
#define W5500_GATEWAY_REGISTER 0x0001u
#define W5500_SOFTWARE_RESET 0x80u
#define W5500_RESET_TIMEOUT_US 100000u

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const w5500_config_t *config)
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

static void select_device(w5500_t *device)
{
    gpio_put(device->config.cs_pin, 0u);
}

static void deselect_device(w5500_t *device)
{
    gpio_put(device->config.cs_pin, 1u);
}

static bool transfer(w5500_t *device, uint8_t block_select,
                     uint16_t address, bool write, const uint8_t *tx_data,
                     uint8_t *rx_data, size_t length)
{
    if (device == NULL || !device->initialized || block_select > 0x1Fu ||
        (write ? tx_data == NULL : rx_data == NULL) || length == 0u ||
        length > (size_t)INT_MAX ||
        length > 0x10000u - (size_t)address) {
        return false;
    }

    const uint8_t header[] = {
        (uint8_t)(address >> 8u),
        (uint8_t)address,
        (uint8_t)((block_select << 3u) | (write ? 0x04u : 0u))
    };
    select_device(device);
    const int header_written =
        spi_write_blocking(device->config.spi, header, sizeof(header));
    const int data_transferred = header_written == (int)sizeof(header)
        ? (write
            ? spi_write_blocking(device->config.spi, tx_data, length)
            : spi_read_blocking(device->config.spi, 0u, rx_data, length))
        : -1;
    deselect_device(device);
    return header_written == (int)sizeof(header) &&
        data_transferred == (int)length;
}

bool w5500_read(w5500_t *device, uint8_t block_select, uint16_t address,
                uint8_t *data, size_t length)
{
    return transfer(device, block_select, address, false, NULL, data, length);
}

bool w5500_write(w5500_t *device, uint8_t block_select, uint16_t address,
                 const uint8_t *data, size_t length)
{
    return transfer(device, block_select, address, true, data, NULL, length);
}

bool w5500_get_version(w5500_t *device, uint8_t *version)
{
    return w5500_read(device, W5500_BLOCK_COMMON,
                      W5500_VERSION_REGISTER, version, 1u);
}

bool w5500_init(w5500_t *device, const w5500_config_t *config)
{
    if (device == NULL) {
        return false;
    }
    device->initialized = false;
    if (config == NULL || !spi_pins_valid(config) ||
        !gpio_is_valid(config->cs_pin) || config->spi_baud_rate == 0u ||
        config->spi_baud_rate > W5500_SPI_MAX_BAUD_RATE ||
        config->cs_pin == config->miso_pin ||
        config->cs_pin == config->sck_pin ||
        config->cs_pin == config->mosi_pin) {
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
    gpio_set_dir(config->cs_pin, GPIO_OUT);
    gpio_put(config->cs_pin, 1u);
    device->initialized = true;

    const uint8_t reset = W5500_SOFTWARE_RESET;
    if (!w5500_write(device, W5500_BLOCK_COMMON, W5500_MODE_REGISTER,
                     &reset, 1u)) {
        goto initialization_failed;
    }
    busy_wait_ms(2u);

    const uint32_t started = time_us_32();
    uint8_t version = 0u;
    do {
        if (!w5500_get_version(device, &version)) {
            goto initialization_failed;
        }
        if (version == W5500_EXPECTED_VERSION) {
            return true;
        }
        tight_loop_contents();
    } while ((uint32_t)(time_us_32() - started) < W5500_RESET_TIMEOUT_US);

initialization_failed:
    deselect_device(device);
    spi_deinit(config->spi);
    device->initialized = false;
    return false;
}

static bool valid_unicast_mac(const uint8_t mac[6])
{
    uint8_t combined = 0u;
    for (size_t index = 0u; index < 6u; ++index) {
        combined |= mac[index];
    }
    return combined != 0u && (mac[0] & 0x01u) == 0u;
}

bool w5500_set_network(w5500_t *device,
                       const w5500_network_config_t *network)
{
    if (device == NULL || !device->initialized || network == NULL ||
        !valid_unicast_mac(network->mac)) {
        return false;
    }

    uint8_t registers[18];
    memcpy(&registers[0], network->gateway, sizeof(network->gateway));
    memcpy(&registers[4], network->subnet_mask, sizeof(network->subnet_mask));
    memcpy(&registers[8], network->mac, sizeof(network->mac));
    memcpy(&registers[14], network->ip, sizeof(network->ip));
    return w5500_write(device, W5500_BLOCK_COMMON,
                       W5500_GATEWAY_REGISTER, registers,
                       sizeof(registers));
}

bool w5500_get_network(w5500_t *device, w5500_network_config_t *network)
{
    if (device == NULL || !device->initialized || network == NULL) {
        return false;
    }

    uint8_t registers[18];
    if (!w5500_read(device, W5500_BLOCK_COMMON, W5500_GATEWAY_REGISTER,
                    registers, sizeof(registers))) {
        return false;
    }
    memcpy(network->gateway, &registers[0], sizeof(network->gateway));
    memcpy(network->subnet_mask, &registers[4],
           sizeof(network->subnet_mask));
    memcpy(network->mac, &registers[8], sizeof(network->mac));
    memcpy(network->ip, &registers[14], sizeof(network->ip));
    return true;
}

bool w5500_deinit(w5500_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    deselect_device(device);
    spi_deinit(device->config.spi);
    device->initialized = false;
    return true;
}

#endif
