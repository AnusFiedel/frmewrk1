#include "frmewrk/mcp2515.h"

#ifdef __MCP2515__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <stddef.h>
#include <string.h>

#define MCP2515_COMMAND_RESET 0xC0u
#define MCP2515_COMMAND_READ 0x03u
#define MCP2515_COMMAND_WRITE 0x02u
#define MCP2515_COMMAND_BIT_MODIFY 0x05u
#define MCP2515_COMMAND_READ_STATUS 0xA0u
#define MCP2515_COMMAND_LOAD_TX0 0x40u
#define MCP2515_COMMAND_RTS_TX0 0x81u
#define MCP2515_MODE_MASK 0xE0u
#define MCP2515_MODE_TIMEOUT_US 100000u
#define MCP2515_SPI_MAX_BAUD_RATE 10000000u

#define MCP2515_REG_CANSTAT 0x0Eu
#define MCP2515_REG_CANCTRL 0x0Fu
#define MCP2515_REG_CNF3 0x28u
#define MCP2515_REG_CNF2 0x29u
#define MCP2515_REG_CNF1 0x2Au
#define MCP2515_REG_CANINTE 0x2Bu
#define MCP2515_REG_CANINTF 0x2Cu
#define MCP2515_REG_RXB0CTRL 0x60u
#define MCP2515_REG_RXB0SIDH 0x61u
#define MCP2515_REG_RXB1CTRL 0x70u
#define MCP2515_REG_RXB1SIDH 0x71u

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const mcp2515_config_t *config)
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

static bool mode_bits(mcp2515_mode_t mode, uint8_t *bits)
{
    if (bits == NULL) {
        return false;
    }
    switch (mode) {
    case MCP2515_MODE_NORMAL:
        *bits = 0x00u;
        return true;
    case MCP2515_MODE_SLEEP:
        *bits = 0x20u;
        return true;
    case MCP2515_MODE_LOOPBACK:
        *bits = 0x40u;
        return true;
    case MCP2515_MODE_LISTEN_ONLY:
        *bits = 0x60u;
        return true;
    case MCP2515_MODE_CONFIGURATION:
        *bits = 0x80u;
        return true;
    default:
        return false;
    }
}

static void select_controller(mcp2515_t *controller)
{
    gpio_put(controller->config.cs_pin, 0u);
}

static void deselect_controller(mcp2515_t *controller)
{
    gpio_put(controller->config.cs_pin, 1u);
}

static bool write_command(mcp2515_t *controller, uint8_t command)
{
    select_controller(controller);
    const int written =
        spi_write_blocking(controller->config.spi, &command, 1u);
    deselect_controller(controller);
    return written == 1;
}

static bool read_register(mcp2515_t *controller, uint8_t address,
                          uint8_t *value)
{
    const uint8_t command[] = {MCP2515_COMMAND_READ, address};
    if (value == NULL) {
        return false;
    }
    select_controller(controller);
    const int command_written =
        spi_write_blocking(controller->config.spi, command, sizeof(command));
    const int value_read = command_written == (int)sizeof(command)
        ? spi_read_blocking(controller->config.spi, 0u, value, 1u) : -1;
    deselect_controller(controller);
    return command_written == (int)sizeof(command) && value_read == 1;
}

static bool read_registers(mcp2515_t *controller, uint8_t address,
                           uint8_t *values, size_t length)
{
    const uint8_t command[] = {MCP2515_COMMAND_READ, address};
    if (values == NULL || length == 0u || length > 13u) {
        return false;
    }
    select_controller(controller);
    const int command_written =
        spi_write_blocking(controller->config.spi, command, sizeof(command));
    const int values_read = command_written == (int)sizeof(command)
        ? spi_read_blocking(controller->config.spi, 0u, values, length)
        : -1;
    deselect_controller(controller);
    return command_written == (int)sizeof(command) &&
        values_read == (int)length;
}

static bool write_register(mcp2515_t *controller, uint8_t address,
                           uint8_t value)
{
    const uint8_t command[] = {MCP2515_COMMAND_WRITE, address, value};
    select_controller(controller);
    const int written =
        spi_write_blocking(controller->config.spi, command, sizeof(command));
    deselect_controller(controller);
    return written == (int)sizeof(command);
}

static bool bit_modify(mcp2515_t *controller, uint8_t address, uint8_t mask,
                       uint8_t value)
{
    const uint8_t command[] = {
        MCP2515_COMMAND_BIT_MODIFY, address, mask, value
    };
    select_controller(controller);
    const int written =
        spi_write_blocking(controller->config.spi, command, sizeof(command));
    deselect_controller(controller);
    return written == (int)sizeof(command);
}

static bool wait_for_mode(mcp2515_t *controller, uint8_t expected_mode)
{
    const uint32_t started = time_us_32();
    do {
        uint8_t status;
        if (!read_register(controller, MCP2515_REG_CANSTAT, &status)) {
            return false;
        }
        if ((status & MCP2515_MODE_MASK) == expected_mode) {
            return true;
        }
        tight_loop_contents();
    } while ((uint32_t)(time_us_32() - started) < MCP2515_MODE_TIMEOUT_US);
    return false;
}

bool mcp2515_set_mode(mcp2515_t *controller, mcp2515_mode_t mode)
{
    uint8_t requested_mode;
    if (controller == NULL || !controller->initialized ||
        !mode_bits(mode, &requested_mode)) {
        return false;
    }
    if (!bit_modify(controller, MCP2515_REG_CANCTRL, MCP2515_MODE_MASK,
                    requested_mode) ||
        !wait_for_mode(controller, requested_mode)) {
        return false;
    }
    controller->config.mode = mode;
    return true;
}

bool mcp2515_init(mcp2515_t *controller, const mcp2515_config_t *config)
{
    uint8_t initial_mode;
    if (controller == NULL) {
        return false;
    }
    controller->initialized = false;
    if (config == NULL || !spi_pins_valid(config) ||
        !gpio_is_valid(config->cs_pin) || config->spi_baud_rate == 0u ||
        config->spi_baud_rate > MCP2515_SPI_MAX_BAUD_RATE ||
        config->cs_pin == config->miso_pin ||
        config->cs_pin == config->sck_pin ||
        config->cs_pin == config->mosi_pin ||
        !mode_bits(config->mode, &initial_mode)) {
        return false;
    }

    controller->config = *config;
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
    controller->initialized = true;

    if (!write_command(controller, MCP2515_COMMAND_RESET)) {
        goto initialization_failed;
    }
    busy_wait_ms(2u);
    if (!wait_for_mode(controller, 0x80u) ||
        !write_register(controller, MCP2515_REG_CNF1, config->cnf1) ||
        !write_register(controller, MCP2515_REG_CNF2, config->cnf2) ||
        !write_register(controller, MCP2515_REG_CNF3, config->cnf3) ||
        !write_register(controller, MCP2515_REG_CANINTE, 0u) ||
        !write_register(controller, MCP2515_REG_CANINTF, 0u) ||
        !write_register(controller, MCP2515_REG_RXB0CTRL, 0x64u) ||
        !write_register(controller, MCP2515_REG_RXB1CTRL, 0x60u) ||
        !bit_modify(controller, MCP2515_REG_CANCTRL, MCP2515_MODE_MASK,
                    initial_mode) ||
        !wait_for_mode(controller, initial_mode)) {
        goto initialization_failed;
    }
    return true;

initialization_failed:
    deselect_controller(controller);
    spi_deinit(config->spi);
    controller->initialized = false;
    return false;
}

static bool encode_frame(const mcp2515_frame_t *frame, uint8_t registers[13])
{
    if (frame == NULL || frame->dlc > 8u ||
        (frame->extended ? frame->id > 0x1FFFFFFFu : frame->id > 0x7FFu)) {
        return false;
    }

    if (frame->extended) {
        registers[0] = (uint8_t)(frame->id >> 21u);
        registers[1] = (uint8_t)(((frame->id >> 13u) & 0xE0u) |
                                 ((frame->id >> 16u) & 0x03u) | 0x08u);
        registers[2] = (uint8_t)(frame->id >> 8u);
        registers[3] = (uint8_t)frame->id;
    } else {
        registers[0] = (uint8_t)(frame->id >> 3u);
        registers[1] = (uint8_t)((frame->id & 0x07u) << 5u);
        registers[2] = 0u;
        registers[3] = 0u;
    }

    registers[4] = (uint8_t)(frame->dlc | (frame->remote ? 0x40u : 0u));
    for (uint8_t index = 0u; index < 8u; ++index) {
        registers[5u + index] =
            !frame->remote && index < frame->dlc ? frame->data[index] : 0u;
    }
    return true;
}

bool mcp2515_send(mcp2515_t *controller, const mcp2515_frame_t *frame)
{
    static const uint8_t tx_request_masks[] = {0x04u, 0x10u, 0x40u};
    static const uint8_t rts_commands[] = {0x81u, 0x82u, 0x84u};
    uint8_t registers[13];
    if (controller == NULL || !controller->initialized ||
        (controller->config.mode != MCP2515_MODE_NORMAL &&
         controller->config.mode != MCP2515_MODE_LOOPBACK) ||
        !encode_frame(frame, registers)) {
        return false;
    }

    const uint8_t status_command = MCP2515_COMMAND_READ_STATUS;
    uint8_t status;
    select_controller(controller);
    const int command_written =
        spi_write_blocking(controller->config.spi, &status_command, 1u);
    const int status_read = command_written == 1
        ? spi_read_blocking(controller->config.spi, 0u, &status, 1u) : -1;
    deselect_controller(controller);
    if (command_written != 1 || status_read != 1) {
        return false;
    }

    uint8_t buffer_index = 0u;
    while (buffer_index < 3u &&
           (status & tx_request_masks[buffer_index]) != 0u) {
        ++buffer_index;
    }
    if (buffer_index == 3u) {
        return false;
    }

    const uint8_t load_command =
        (uint8_t)(MCP2515_COMMAND_LOAD_TX0 + 2u * buffer_index);
    select_controller(controller);
    const int load_command_written =
        spi_write_blocking(controller->config.spi, &load_command, 1u);
    const int registers_written = load_command_written == 1
        ? spi_write_blocking(controller->config.spi, registers,
                             sizeof(registers)) : -1;
    deselect_controller(controller);
    if (load_command_written != 1 ||
        registers_written != (int)sizeof(registers)) {
        return false;
    }
    return write_command(controller, rts_commands[buffer_index]);
}

static void decode_frame(const uint8_t registers[13], mcp2515_frame_t *frame)
{
    const bool extended = (registers[1] & 0x08u) != 0u;
    frame->extended = extended;
    if (extended) {
        frame->id = ((uint32_t)registers[0] << 21u) |
            ((uint32_t)(registers[1] & 0xE0u) << 13u) |
            ((uint32_t)(registers[1] & 0x03u) << 16u) |
            ((uint32_t)registers[2] << 8u) | registers[3];
    } else {
        frame->id = ((uint32_t)registers[0] << 3u) |
            ((uint32_t)registers[1] >> 5u);
    }
    frame->dlc = (uint8_t)(registers[4] & 0x0Fu);
    frame->remote = (registers[4] & 0x40u) != 0u;
    memset(frame->data, 0, sizeof(frame->data));
    if (!frame->remote && frame->dlc <= 8u) {
        memcpy(frame->data, &registers[5], frame->dlc);
    }
}

mcp2515_receive_result_t mcp2515_receive(mcp2515_t *controller,
                                         mcp2515_frame_t *frame)
{
    if (controller == NULL || !controller->initialized || frame == NULL) {
        return MCP2515_RECEIVE_ERROR;
    }

    uint8_t interrupt_flags;
    if (!read_register(controller, MCP2515_REG_CANINTF, &interrupt_flags)) {
        return MCP2515_RECEIVE_ERROR;
    }
    uint8_t receive_flag;
    uint8_t receive_address;
    if ((interrupt_flags & 0x01u) != 0u) {
        receive_flag = 0x01u;
        receive_address = MCP2515_REG_RXB0SIDH;
    } else if ((interrupt_flags & 0x02u) != 0u) {
        receive_flag = 0x02u;
        receive_address = MCP2515_REG_RXB1SIDH;
    } else {
        return MCP2515_RECEIVE_NO_FRAME;
    }

    uint8_t registers[13];
    if (!read_registers(controller, receive_address, registers,
                        sizeof(registers)) ||
        !bit_modify(controller, MCP2515_REG_CANINTF, receive_flag, 0u)) {
        return MCP2515_RECEIVE_ERROR;
    }

    mcp2515_frame_t received = {0};
    decode_frame(registers, &received);
    if (received.dlc > 8u) {
        return MCP2515_RECEIVE_ERROR;
    }
    *frame = received;
    return MCP2515_RECEIVE_FRAME;
}

bool mcp2515_deinit(mcp2515_t *controller)
{
    if (controller == NULL || !controller->initialized) {
        return false;
    }
    const bool configuration_mode =
        mcp2515_set_mode(controller, MCP2515_MODE_CONFIGURATION);
    deselect_controller(controller);
    spi_deinit(controller->config.spi);
    controller->initialized = false;
    return configuration_mode;
}

#endif
