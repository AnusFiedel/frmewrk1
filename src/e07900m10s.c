#include "frmewrk/e07900m10s.h"

#ifdef __E07900M10S__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <limits.h>

#define E07900M10S_CMD_SET_STANDBY 0x80u
#define E07900M10S_CMD_SET_TX 0x83u
#define E07900M10S_CMD_SET_RX 0x82u
#define E07900M10S_CMD_SET_PACKET_TYPE 0x8au
#define E07900M10S_CMD_SET_RF_FREQUENCY 0x86u
#define E07900M10S_CMD_GET_STATUS 0xc0u
#define E07900M10S_CMD_GET_IRQ_STATUS 0x12u
#define E07900M10S_CMD_CLEAR_IRQ_STATUS 0x02u
#define E07900M10S_CMD_GET_RX_BUFFER_STATUS 0x13u
#define E07900M10S_CMD_WRITE_REGISTER 0x0du
#define E07900M10S_CMD_READ_REGISTER 0x1du
#define E07900M10S_CMD_WRITE_BUFFER 0x0eu
#define E07900M10S_CMD_READ_BUFFER 0x1eu
#define E07900M10S_RESET_LOW_US 200u
#define E07900M10S_RESET_SETTLE_US 5000u
#define E07900M10S_MIN_FREQUENCY_HZ 150000000u
#define E07900M10S_MAX_FREQUENCY_HZ 960000000u
#define E07900M10S_FREQUENCY_STEP 32000000ull
#define E07900M10S_FREQUENCY_SCALE (1ull << 25u)

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const e07900m10s_config_t *config)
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

static bool pins_valid(const e07900m10s_config_t *config)
{
    const uint8_t pins[] = {
        config->miso_pin, config->sck_pin, config->mosi_pin,
        config->cs_pin, config->reset_pin, config->busy_pin
    };
    for (size_t index = 0u; index < sizeof(pins); ++index) {
        if (!gpio_is_valid(pins[index])) {
            return false;
        }
        for (size_t other = index + 1u; other < sizeof(pins); ++other) {
            if (pins[index] == pins[other]) {
                return false;
            }
        }
    }
    return spi_pins_valid(config);
}

static bool wait_ready(e07900m10s_t *device)
{
    const uint32_t start = time_us_32();
    while (gpio_get(device->config.busy_pin)) {
        if ((uint32_t)(time_us_32() - start) >=
            device->config.busy_timeout_us) {
            return false;
        }
        tight_loop_contents();
    }
    return true;
}

static bool write_bytes(e07900m10s_t *device, const uint8_t *data,
                        size_t length)
{
    return length == 0u ||
        (data != NULL && length <= (size_t)INT_MAX &&
         spi_write_blocking(device->config.spi, data, length) ==
             (int)length);
}

static bool read_bytes(e07900m10s_t *device, uint8_t *data, size_t length)
{
    return length == 0u ||
        (data != NULL && length <= (size_t)INT_MAX &&
         spi_read_blocking(device->config.spi, 0u, data, length) ==
             (int)length);
}

static bool begin_transaction(e07900m10s_t *device)
{
    if (device == NULL || !device->initialized || !wait_ready(device)) {
        return false;
    }
    gpio_put(device->config.cs_pin, 0u);
    return true;
}

static bool end_transaction(e07900m10s_t *device, bool transfer_ok)
{
    gpio_put(device->config.cs_pin, 1u);
    return transfer_ok && wait_ready(device);
}

static bool read_command_data(e07900m10s_t *device, uint8_t command,
                              uint8_t *data, size_t length)
{
    if (data == NULL || length == 0u || length > (size_t)INT_MAX) {
        return false;
    }

    bool transfer_ok = begin_transaction(device);
    if (!transfer_ok) {
        return false;
    }
    uint8_t status;
    transfer_ok = write_bytes(device, &command, 1u) &&
        read_bytes(device, &status, 1u) &&
        read_bytes(device, data, length);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_init(e07900m10s_t *device,
                     const e07900m10s_config_t *config)
{
    if (device == NULL || config == NULL || !pins_valid(config) ||
        config->spi_baud_rate == 0u ||
        config->spi_baud_rate > E07900M10S_SPI_MAX_BAUD_RATE ||
        config->busy_timeout_us == 0u) {
        return false;
    }

    *device = (e07900m10s_t) {
        .config = *config
    };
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
    gpio_put(config->reset_pin, 1u);
    gpio_set_dir(config->reset_pin, GPIO_OUT);
    gpio_init(config->busy_pin);
    gpio_set_dir(config->busy_pin, GPIO_IN);
    device->initialized = true;

    gpio_put(config->reset_pin, 0u);
    busy_wait_us_32(E07900M10S_RESET_LOW_US);
    gpio_put(config->reset_pin, 1u);
    busy_wait_us_32(E07900M10S_RESET_SETTLE_US);
    if (!wait_ready(device)) {
        (void)e07900m10s_deinit(device);
        return false;
    }
    return true;
}

bool e07900m10s_deinit(e07900m10s_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }

    e07900m10s_config_t *config = &device->config;
    gpio_put(config->cs_pin, 1u);
    gpio_put(config->reset_pin, 1u);
    gpio_set_function(config->cs_pin, GPIO_FUNC_SIO);
    gpio_set_function(config->reset_pin, GPIO_FUNC_SIO);
    gpio_set_function(config->busy_pin, GPIO_FUNC_SIO);
    gpio_set_function(config->miso_pin, GPIO_FUNC_SIO);
    gpio_set_function(config->sck_pin, GPIO_FUNC_SIO);
    gpio_set_function(config->mosi_pin, GPIO_FUNC_SIO);
    gpio_set_dir(config->cs_pin, GPIO_IN);
    gpio_set_dir(config->reset_pin, GPIO_IN);
    gpio_set_dir(config->busy_pin, GPIO_IN);
    gpio_set_dir(config->miso_pin, GPIO_IN);
    gpio_set_dir(config->sck_pin, GPIO_IN);
    gpio_set_dir(config->mosi_pin, GPIO_IN);
    spi_deinit(config->spi);
    device->initialized = false;
    return true;
}

bool e07900m10s_command(e07900m10s_t *device, uint8_t command,
                        const uint8_t *data, size_t length)
{
    if (length != 0u && (data == NULL || length > (size_t)INT_MAX)) {
        return false;
    }
    if (!begin_transaction(device)) {
        return false;
    }
    const bool transfer_ok = write_bytes(device, &command, 1u) &&
        write_bytes(device, data, length);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_read_registers(e07900m10s_t *device, uint16_t address,
                               uint8_t *data, size_t length)
{
    if (device == NULL || !device->initialized || data == NULL ||
        length == 0u || length > (size_t)INT_MAX ||
        length > 65536u - (size_t)address) {
        return false;
    }
    const uint8_t command = E07900M10S_CMD_READ_REGISTER;
    const uint8_t address_bytes[] = {
        (uint8_t)(address >> 8u), (uint8_t)address
    };
    const uint8_t dummy = 0u;
    if (!begin_transaction(device)) {
        return false;
    }
    const bool transfer_ok = write_bytes(device, &command, 1u) &&
        write_bytes(device, address_bytes, sizeof(address_bytes)) &&
        write_bytes(device, &dummy, 1u) &&
        read_bytes(device, data, length);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_write_registers(e07900m10s_t *device, uint16_t address,
                                const uint8_t *data, size_t length)
{
    if (device == NULL || !device->initialized || data == NULL ||
        length == 0u || length > (size_t)INT_MAX ||
        length > 65536u - (size_t)address) {
        return false;
    }
    const uint8_t command = E07900M10S_CMD_WRITE_REGISTER;
    const uint8_t address_bytes[] = {
        (uint8_t)(address >> 8u), (uint8_t)address
    };
    if (!begin_transaction(device)) {
        return false;
    }
    const bool transfer_ok = write_bytes(device, &command, 1u) &&
        write_bytes(device, address_bytes, sizeof(address_bytes)) &&
        write_bytes(device, data, length);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_read_buffer(e07900m10s_t *device, uint8_t offset,
                            uint8_t *data, size_t length)
{
    if (device == NULL || !device->initialized || data == NULL ||
        length == 0u || length > (size_t)INT_MAX ||
        length > 256u - (size_t)offset) {
        return false;
    }
    const uint8_t command = E07900M10S_CMD_READ_BUFFER;
    const uint8_t dummy = 0u;
    if (!begin_transaction(device)) {
        return false;
    }
    const bool transfer_ok = write_bytes(device, &command, 1u) &&
        write_bytes(device, &offset, 1u) &&
        write_bytes(device, &dummy, 1u) &&
        read_bytes(device, data, length);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_write_buffer(e07900m10s_t *device, uint8_t offset,
                             const uint8_t *data, size_t length)
{
    if (device == NULL || !device->initialized || data == NULL ||
        length == 0u || length > (size_t)INT_MAX ||
        length > 256u - (size_t)offset) {
        return false;
    }
    const uint8_t command = E07900M10S_CMD_WRITE_BUFFER;
    if (!begin_transaction(device)) {
        return false;
    }
    const bool transfer_ok = write_bytes(device, &command, 1u) &&
        write_bytes(device, &offset, 1u) &&
        write_bytes(device, data, length);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_set_standby(e07900m10s_t *device,
                            e07900m10s_standby_mode_t mode)
{
    const uint8_t parameter = (uint8_t)mode;
    if (mode != E07900M10S_STANDBY_RC &&
        mode != E07900M10S_STANDBY_XOSC) {
        return false;
    }
    return e07900m10s_command(device, E07900M10S_CMD_SET_STANDBY,
                              &parameter, 1u);
}

bool e07900m10s_set_packet_type(e07900m10s_t *device,
                                e07900m10s_packet_type_t packet_type)
{
    const uint8_t parameter = (uint8_t)packet_type;
    if (packet_type != E07900M10S_PACKET_GFSK &&
        packet_type != E07900M10S_PACKET_LORA) {
        return false;
    }
    return e07900m10s_command(device, E07900M10S_CMD_SET_PACKET_TYPE,
                              &parameter, 1u);
}

bool e07900m10s_set_frequency(e07900m10s_t *device, uint32_t frequency_hz)
{
    if (frequency_hz < E07900M10S_MIN_FREQUENCY_HZ ||
        frequency_hz > E07900M10S_MAX_FREQUENCY_HZ) {
        return false;
    }

    const uint32_t register_value = (uint32_t)(
        ((uint64_t)frequency_hz * E07900M10S_FREQUENCY_SCALE) /
        E07900M10S_FREQUENCY_STEP);
    const uint8_t parameters[] = {
        (uint8_t)(register_value >> 24u),
        (uint8_t)(register_value >> 16u),
        (uint8_t)(register_value >> 8u),
        (uint8_t)register_value
    };
    return e07900m10s_command(device, E07900M10S_CMD_SET_RF_FREQUENCY,
                              parameters, sizeof(parameters));
}

static bool set_radio_timeout(e07900m10s_t *device, uint8_t command,
                              uint32_t timeout)
{
    if (timeout > 0x00ffffffu) {
        return false;
    }
    const uint8_t parameters[] = {
        (uint8_t)(timeout >> 16u),
        (uint8_t)(timeout >> 8u),
        (uint8_t)timeout
    };
    return e07900m10s_command(device, command, parameters,
                              sizeof(parameters));
}

bool e07900m10s_set_tx(e07900m10s_t *device, uint32_t timeout)
{
    return set_radio_timeout(device, E07900M10S_CMD_SET_TX, timeout);
}

bool e07900m10s_set_rx(e07900m10s_t *device, uint32_t timeout)
{
    return set_radio_timeout(device, E07900M10S_CMD_SET_RX, timeout);
}

bool e07900m10s_get_status(e07900m10s_t *device, uint8_t *status)
{
    if (status == NULL || !begin_transaction(device)) {
        return false;
    }
    const uint8_t command = E07900M10S_CMD_GET_STATUS;
    const bool transfer_ok = write_bytes(device, &command, 1u) &&
        read_bytes(device, status, 1u);
    return end_transaction(device, transfer_ok);
}

bool e07900m10s_get_irq_status(e07900m10s_t *device, uint16_t *irq_status)
{
    if (irq_status == NULL) {
        return false;
    }
    uint8_t response[2];
    if (!read_command_data(device, E07900M10S_CMD_GET_IRQ_STATUS,
                           response, sizeof(response))) {
        return false;
    }
    *irq_status = (uint16_t)((uint16_t)response[0] << 8u) | response[1];
    return true;
}

bool e07900m10s_clear_irq_status(e07900m10s_t *device, uint16_t irq_status)
{
    const uint8_t parameters[] = {
        (uint8_t)(irq_status >> 8u), (uint8_t)irq_status
    };
    return e07900m10s_command(device, E07900M10S_CMD_CLEAR_IRQ_STATUS,
                              parameters, sizeof(parameters));
}

bool e07900m10s_get_rx_buffer_status(e07900m10s_t *device,
                                     uint8_t *payload_length,
                                     uint8_t *start_offset)
{
    if (payload_length == NULL || start_offset == NULL) {
        return false;
    }
    uint8_t response[2];
    if (!read_command_data(device, E07900M10S_CMD_GET_RX_BUFFER_STATUS,
                           response, sizeof(response))) {
        return false;
    }
    *payload_length = response[0];
    *start_offset = response[1];
    return true;
}

#endif
