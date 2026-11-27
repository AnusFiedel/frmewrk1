#include "frmewrk/nrf24l01.h"

#ifdef __nRF24L01__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <limits.h>

#define NRF24L01_SPI_MAX_BAUD_RATE 10000000u
#define NRF24L01_REGISTER_COUNT 0x20u
#define NRF24L01_COMMAND_READ_REGISTER 0x00u
#define NRF24L01_COMMAND_WRITE_REGISTER 0x20u
#define NRF24L01_COMMAND_READ_RX_PAYLOAD 0x61u
#define NRF24L01_COMMAND_WRITE_TX_PAYLOAD 0xA0u
#define NRF24L01_COMMAND_FLUSH_TX 0xE1u
#define NRF24L01_COMMAND_FLUSH_RX 0xE2u
#define NRF24L01_COMMAND_NOP 0xFFu

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const nrf24l01_config_t *config)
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

static bool pins_valid(const nrf24l01_config_t *config)
{
    if (!spi_pins_valid(config) || !gpio_is_valid(config->csn_pin) ||
        !gpio_is_valid(config->ce_pin) ||
        (config->irq_pin != NRF24L01_NO_IRQ_PIN &&
         !gpio_is_valid(config->irq_pin))) {
        return false;
    }

    const uint8_t pins[] = {
        config->miso_pin, config->sck_pin, config->mosi_pin,
        config->csn_pin, config->ce_pin
    };
    for (size_t left = 0u; left < sizeof(pins); ++left) {
        if (config->irq_pin != NRF24L01_NO_IRQ_PIN &&
            pins[left] == config->irq_pin) {
            return false;
        }
        for (size_t right = left + 1u; right < sizeof(pins); ++right) {
            if (pins[left] == pins[right]) {
                return false;
            }
        }
    }
    return true;
}

static void select_device(nrf24l01_t *device)
{
    gpio_put(device->config.csn_pin, 0u);
}

static void deselect_device(nrf24l01_t *device)
{
    gpio_put(device->config.csn_pin, 1u);
}

static bool transfer_command(nrf24l01_t *device, uint8_t command,
                             const uint8_t *tx_data, uint8_t *rx_data,
                             size_t length, uint8_t *status)
{
    if (device == NULL || !device->initialized ||
        length > (size_t)INT_MAX ||
        (length > 0u && tx_data == NULL && rx_data == NULL) ||
        (tx_data != NULL && rx_data != NULL)) {
        return false;
    }

    uint8_t received_status = 0u;
    select_device(device);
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

bool nrf24l01_get_status(nrf24l01_t *device, uint8_t *status)
{
    return status != NULL &&
        transfer_command(device, NRF24L01_COMMAND_NOP, NULL, NULL, 0u,
                         status);
}

bool nrf24l01_read_registers(nrf24l01_t *device, uint8_t address,
                             uint8_t *data, size_t length)
{
    if (address >= NRF24L01_REGISTER_COUNT || data == NULL ||
        length == 0u || length > 5u ||
        length > NRF24L01_REGISTER_COUNT - (size_t)address) {
        return false;
    }
    const uint8_t command =
        (uint8_t)(NRF24L01_COMMAND_READ_REGISTER | address);
    return transfer_command(device, command, NULL, data, length, NULL);
}

bool nrf24l01_write_registers(nrf24l01_t *device, uint8_t address,
                              const uint8_t *data, size_t length)
{
    if (address >= NRF24L01_REGISTER_COUNT || data == NULL ||
        length == 0u || length > 5u ||
        length > NRF24L01_REGISTER_COUNT - (size_t)address) {
        return false;
    }
    const uint8_t command =
        (uint8_t)(NRF24L01_COMMAND_WRITE_REGISTER | address);
    return transfer_command(device, command, data, NULL, length, NULL);
}

bool nrf24l01_read_register(nrf24l01_t *device, uint8_t address,
                            uint8_t *value)
{
    return nrf24l01_read_registers(device, address, value, 1u);
}

bool nrf24l01_write_register(nrf24l01_t *device, uint8_t address,
                             uint8_t value)
{
    return nrf24l01_write_registers(device, address, &value, 1u);
}

bool nrf24l01_read_payload(nrf24l01_t *device, uint8_t *data, size_t length)
{
    if (data == NULL || length == 0u ||
        length > NRF24L01_MAX_PAYLOAD_SIZE) {
        return false;
    }
    return transfer_command(device, NRF24L01_COMMAND_READ_RX_PAYLOAD,
                            NULL, data, length, NULL);
}

bool nrf24l01_write_payload(nrf24l01_t *device, const uint8_t *data,
                            size_t length)
{
    if (data == NULL || length == 0u ||
        length > NRF24L01_MAX_PAYLOAD_SIZE) {
        return false;
    }
    return transfer_command(device, NRF24L01_COMMAND_WRITE_TX_PAYLOAD,
                            data, NULL, length, NULL);
}

static bool command_only(nrf24l01_t *device, uint8_t command)
{
    return transfer_command(device, command, NULL, NULL, 0u, NULL);
}

bool nrf24l01_flush_rx(nrf24l01_t *device)
{
    return command_only(device, NRF24L01_COMMAND_FLUSH_RX);
}

bool nrf24l01_flush_tx(nrf24l01_t *device)
{
    return command_only(device, NRF24L01_COMMAND_FLUSH_TX);
}

bool nrf24l01_set_ce(nrf24l01_t *device, bool enabled)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    gpio_put(device->config.ce_pin, enabled ? 1u : 0u);
    return true;
}

bool nrf24l01_irq_asserted(nrf24l01_t *device, bool *asserted)
{
    if (device == NULL || !device->initialized || asserted == NULL ||
        device->config.irq_pin == NRF24L01_NO_IRQ_PIN) {
        return false;
    }
    *asserted = gpio_get(device->config.irq_pin) == 0u;
    return true;
}

bool nrf24l01_init(nrf24l01_t *device, const nrf24l01_config_t *config)
{
    if (device == NULL) {
        return false;
    }
    device->initialized = false;
    if (config == NULL || !pins_valid(config) ||
        config->spi_baud_rate == 0u ||
        config->spi_baud_rate > NRF24L01_SPI_MAX_BAUD_RATE) {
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

    gpio_init(config->csn_pin);
    gpio_put(config->csn_pin, 1u);
    gpio_set_dir(config->csn_pin, GPIO_OUT);
    gpio_init(config->ce_pin);
    gpio_put(config->ce_pin, 0u);
    gpio_set_dir(config->ce_pin, GPIO_OUT);
    if (config->irq_pin != NRF24L01_NO_IRQ_PIN) {
        gpio_init(config->irq_pin);
        gpio_set_dir(config->irq_pin, GPIO_IN);
    }

    device->initialized = true;
    return true;
}

bool nrf24l01_deinit(nrf24l01_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }

    gpio_put(device->config.ce_pin, 0u);
    deselect_device(device);
    gpio_set_dir(device->config.csn_pin, GPIO_IN);
    gpio_set_dir(device->config.ce_pin, GPIO_IN);
    if (device->config.irq_pin != NRF24L01_NO_IRQ_PIN) {
        gpio_set_dir(device->config.irq_pin, GPIO_IN);
    }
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
