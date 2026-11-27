#include "frmewrk/enc28j60.h"

#if defined(__UIP_ENC28J60__) || defined(__LWIP_ENC28J60__) || \
    defined(__FRTCP_ENC28J60__)

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#define ENC28J60_SPI_MAX_BAUD_RATE 20000000u
#define ENC28J60_RESET_TIMEOUT_US 100000u
#define ENC28J60_TX_TIMEOUT_US 100000u
#define ENC28J60_MII_TIMEOUT_US 100000u

#define ENC28J60_RX_START 0x0000u
#define ENC28J60_RX_END 0x19FFu
#define ENC28J60_TX_START 0x1A00u
#define ENC28J60_OP_READ_CONTROL 0x00u
#define ENC28J60_OP_WRITE_CONTROL 0x40u
#define ENC28J60_OP_BIT_SET 0x80u
#define ENC28J60_OP_BIT_CLEAR 0xA0u
#define ENC28J60_OP_READ_BUFFER 0x3Au
#define ENC28J60_OP_WRITE_BUFFER 0x7Au
#define ENC28J60_OP_SOFT_RESET 0xFFu

#define ENC28J60_ECON1 0x1Fu
#define ENC28J60_ECON1_TXRST 0x80u
#define ENC28J60_ECON1_TXRTS 0x08u
#define ENC28J60_ECON1_RXEN 0x04u
#define ENC28J60_ECON1_BSEL 0x03u
#define ENC28J60_ECON2 0x1Eu
#define ENC28J60_ECON2_AUTOINC 0x80u
#define ENC28J60_ECON2_PKTDEC 0x40u
#define ENC28J60_ESTAT 0x1Du
#define ENC28J60_ESTAT_CLKRDY 0x01u
#define ENC28J60_EIR 0x1Cu
#define ENC28J60_EIR_TXIF 0x08u
#define ENC28J60_EIR_TXERIF 0x02u

#define ENC28J60_ERDPTL 0x00u
#define ENC28J60_EWRPTL 0x02u
#define ENC28J60_ETXSTL 0x04u
#define ENC28J60_ETXNDL 0x06u
#define ENC28J60_ERXSTL 0x08u
#define ENC28J60_ERXNDL 0x0Au
#define ENC28J60_ERXRDPTL 0x0Cu
#define ENC28J60_ERXFCON 0x18u
#define ENC28J60_EPKTCNT 0x19u

#define ENC28J60_MACON1 0x00u
#define ENC28J60_MACON2 0x01u
#define ENC28J60_MACON3 0x02u
#define ENC28J60_MABBIPG 0x04u
#define ENC28J60_MAIPGL 0x06u
#define ENC28J60_MAIPGH 0x07u
#define ENC28J60_MAMXFLL 0x0Au
#define ENC28J60_MIREGADR 0x14u
#define ENC28J60_MIWRL 0x16u
#define ENC28J60_MISTAT 0x0Au
#define ENC28J60_MISTAT_BUSY 0x01u

#define ENC28J60_MAADR5 0x00u
#define ENC28J60_MAADR6 0x01u
#define ENC28J60_MAADR3 0x02u
#define ENC28J60_MAADR4 0x03u
#define ENC28J60_MAADR1 0x04u
#define ENC28J60_MAADR2 0x05u

#define ENC28J60_PHY_PHCON1 0x00u
#define ENC28J60_PHY_PDPXMD 0x0100u

static bool pin_in_list(const uint8_t *pins, size_t count, uint8_t pin)
{
    for (size_t index = 0u; index < count; ++index) {
        if (pins[index] == pin) {
            return true;
        }
    }
    return false;
}

static bool spi_pins_valid(const enc28j60_config_t *config)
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

static void select_device(enc28j60_t *device)
{
    gpio_put(device->config.cs_pin, 0u);
}

static void deselect_device(enc28j60_t *device)
{
    gpio_put(device->config.cs_pin, 1u);
}

static bool command_only(enc28j60_t *device, uint8_t command)
{
    select_device(device);
    const int written =
        spi_write_blocking(device->config.spi, &command, 1u);
    deselect_device(device);
    return written == 1;
}

static bool read_control_raw(enc28j60_t *device, uint8_t address,
                             bool has_dummy_byte, uint8_t *value)
{
    const uint8_t command =
        (uint8_t)(ENC28J60_OP_READ_CONTROL | (address & 0x1Fu));
    if (value == NULL) {
        return false;
    }
    select_device(device);
    const int command_written =
        spi_write_blocking(device->config.spi, &command, 1u);
    uint8_t discarded;
    const int dummy_read = command_written == 1 && has_dummy_byte
        ? spi_read_blocking(device->config.spi, 0u, &discarded, 1u) : 0;
    const int value_read = command_written == 1 &&
        (!has_dummy_byte || dummy_read == 1)
        ? spi_read_blocking(device->config.spi, 0u, value, 1u) : -1;
    deselect_device(device);
    return command_written == 1 &&
        (!has_dummy_byte || dummy_read == 1) && value_read == 1;
}

static bool write_control_raw(enc28j60_t *device, uint8_t address,
                              uint8_t value)
{
    const uint8_t command[] = {
        (uint8_t)(ENC28J60_OP_WRITE_CONTROL | (address & 0x1Fu)), value
    };
    select_device(device);
    const int written =
        spi_write_blocking(device->config.spi, command, sizeof(command));
    deselect_device(device);
    return written == (int)sizeof(command);
}

static bool set_bank(enc28j60_t *device, uint8_t bank)
{
    if (bank > 3u) {
        return false;
    }
    if (device->current_bank == bank) {
        return true;
    }

    uint8_t econ1;
    if (!read_control_raw(device, ENC28J60_ECON1, false, &econ1) ||
        !write_control_raw(
            device, ENC28J60_ECON1,
            (uint8_t)((econ1 & (uint8_t)~ENC28J60_ECON1_BSEL) | bank))) {
        device->current_bank = 0xFFu;
        return false;
    }
    device->current_bank = bank;
    return true;
}

static bool read_control(enc28j60_t *device, uint8_t bank, uint8_t address,
                         bool has_dummy_byte, uint8_t *value)
{
    return set_bank(device, bank) &&
        read_control_raw(device, address, has_dummy_byte, value);
}

static bool write_control(enc28j60_t *device, uint8_t bank, uint8_t address,
                          uint8_t value)
{
    return set_bank(device, bank) &&
        write_control_raw(device, address, value);
}

static bool bit_field(enc28j60_t *device, uint8_t bank, uint8_t address,
                      uint8_t mask, bool set)
{
    const uint8_t command = (uint8_t)(
        (set ? ENC28J60_OP_BIT_SET : ENC28J60_OP_BIT_CLEAR) |
        (address & 0x1Fu));
    if (!set_bank(device, bank)) {
        return false;
    }
    const uint8_t data[] = {command, mask};
    select_device(device);
    const int written =
        spi_write_blocking(device->config.spi, data, sizeof(data));
    deselect_device(device);
    return written == (int)sizeof(data);
}

static bool write_register16(enc28j60_t *device, uint8_t bank,
                             uint8_t address, uint16_t value)
{
    return write_control(device, bank, address, (uint8_t)value) &&
        write_control(device, bank, (uint8_t)(address + 1u),
                      (uint8_t)(value >> 8u));
}

static bool read_buffer_memory(enc28j60_t *device, uint8_t *data,
                               size_t length)
{
    if (data == NULL || length == 0u) {
        return false;
    }
    const uint8_t command = ENC28J60_OP_READ_BUFFER;
    select_device(device);
    const int command_written =
        spi_write_blocking(device->config.spi, &command, 1u);
    const int read_count = command_written == 1
        ? spi_read_blocking(device->config.spi, 0u, data, length) : -1;
    deselect_device(device);
    return command_written == 1 && read_count == (int)length;
}

static bool read_rx_ring(enc28j60_t *device, uint16_t *pointer,
                         uint8_t *data, size_t length)
{
    if (pointer == NULL || data == NULL) {
        return false;
    }
    while (length != 0u) {
        if (*pointer > ENC28J60_RX_END) {
            return false;
        }
        const size_t available =
            (size_t)ENC28J60_RX_END - *pointer + 1u;
        const size_t chunk = length < available ? length : available;
        if (!write_register16(device, 0u, ENC28J60_ERDPTL, *pointer) ||
            !read_buffer_memory(device, data, chunk)) {
            return false;
        }
        *pointer = (uint16_t)(*pointer + chunk);
        if (*pointer > ENC28J60_RX_END) {
            *pointer = ENC28J60_RX_START;
        }
        data += chunk;
        length -= chunk;
    }
    return true;
}

static bool write_phy_register(enc28j60_t *device, uint8_t address,
                               uint16_t value)
{
    if (!write_control(device, 2u, ENC28J60_MIREGADR, address) ||
        !write_register16(device, 2u, ENC28J60_MIWRL, value)) {
        return false;
    }

    const uint32_t started = time_us_32();
    do {
        uint8_t status;
        if (!read_control(device, 3u, ENC28J60_MISTAT, true, &status)) {
            return false;
        }
        if ((status & ENC28J60_MISTAT_BUSY) == 0u) {
            return true;
        }
        tight_loop_contents();
    } while ((uint32_t)(time_us_32() - started) < ENC28J60_MII_TIMEOUT_US);
    return false;
}

static bool set_buffer_bounds(enc28j60_t *device)
{
    return write_register16(device, 0u, ENC28J60_ERXSTL, ENC28J60_RX_START) &&
        write_register16(device, 0u, ENC28J60_ERXNDL, ENC28J60_RX_END) &&
        write_register16(device, 0u, ENC28J60_ERXRDPTL, ENC28J60_RX_END) &&
        write_register16(device, 0u, ENC28J60_ETXSTL, ENC28J60_TX_START) &&
        write_register16(device, 0u, ENC28J60_ETXNDL, ENC28J60_TX_START);
}

static bool configure_mac(enc28j60_t *device)
{
    return write_control(device, 1u, ENC28J60_ERXFCON, 0xA1u) &&
        write_control(device, 2u, ENC28J60_MACON1, 0x0Du) &&
        write_control(device, 2u, ENC28J60_MACON2, 0x00u) &&
        write_control(device, 2u, ENC28J60_MACON3, 0x33u) &&
        write_control(device, 2u, ENC28J60_MABBIPG, 0x15u) &&
        write_control(device, 2u, ENC28J60_MAIPGL, 0x12u) &&
        write_control(device, 2u, ENC28J60_MAIPGH, 0x0Cu) &&
        write_register16(device, 2u, ENC28J60_MAMXFLL, 1518u) &&
        write_phy_register(device, ENC28J60_PHY_PHCON1,
                           ENC28J60_PHY_PDPXMD) &&
        write_control(device, 3u, ENC28J60_MAADR5,
                      device->config.mac_address[0]) &&
        write_control(device, 3u, ENC28J60_MAADR6,
                      device->config.mac_address[1]) &&
        write_control(device, 3u, ENC28J60_MAADR3,
                      device->config.mac_address[2]) &&
        write_control(device, 3u, ENC28J60_MAADR4,
                      device->config.mac_address[3]) &&
        write_control(device, 3u, ENC28J60_MAADR1,
                      device->config.mac_address[4]) &&
        write_control(device, 3u, ENC28J60_MAADR2,
                      device->config.mac_address[5]);
}

static bool valid_mac_address(const uint8_t address[6])
{
    uint8_t combined = 0u;
    for (size_t index = 0u; index < 6u; ++index) {
        combined |= address[index];
    }
    return combined != 0u && (address[0] & 0x01u) == 0u;
}

bool enc28j60_init(enc28j60_t *device, const enc28j60_config_t *config)
{
    if (device == NULL) {
        return false;
    }
    device->initialized = false;
    if (config == NULL || !spi_pins_valid(config) ||
        !gpio_is_valid(config->cs_pin) || config->spi_baud_rate == 0u ||
        config->spi_baud_rate > ENC28J60_SPI_MAX_BAUD_RATE ||
        config->cs_pin == config->miso_pin ||
        config->cs_pin == config->sck_pin ||
        config->cs_pin == config->mosi_pin ||
        !valid_mac_address(config->mac_address)) {
        return false;
    }

    device->config = *config;
    device->current_bank = 0xFFu;
    device->next_packet_pointer = ENC28J60_RX_START;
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

    if (!command_only(device, ENC28J60_OP_SOFT_RESET)) {
        goto initialization_failed;
    }
    busy_wait_ms(2u);
    device->current_bank = 0u;

    const uint32_t started = time_us_32();
    uint8_t estat;
    do {
        if (!read_control(device, 0u, ENC28J60_ESTAT, false, &estat)) {
            goto initialization_failed;
        }
        if ((estat & ENC28J60_ESTAT_CLKRDY) != 0u) {
            break;
        }
        tight_loop_contents();
    } while ((uint32_t)(time_us_32() - started) <
             ENC28J60_RESET_TIMEOUT_US);
    if ((estat & ENC28J60_ESTAT_CLKRDY) == 0u ||
        !bit_field(device, 0u, ENC28J60_ECON2,
                   ENC28J60_ECON2_AUTOINC, true) ||
        !set_buffer_bounds(device) || !configure_mac(device) ||
        !bit_field(device, 0u, ENC28J60_ECON1,
                   ENC28J60_ECON1_RXEN, true)) {
        goto initialization_failed;
    }
    return true;

initialization_failed:
    deselect_device(device);
    spi_deinit(config->spi);
    device->initialized = false;
    return false;
}

bool enc28j60_send_frame(enc28j60_t *device, const uint8_t *frame,
                         size_t frame_length)
{
    if (device == NULL || !device->initialized || frame == NULL ||
        frame_length == 0u || frame_length > ENC28J60_MAX_FRAME_SIZE) {
        return false;
    }

    uint8_t control;
    if (!read_control(device, 0u, ENC28J60_ECON1, false, &control) ||
        (control & ENC28J60_ECON1_TXRTS) != 0u ||
        !write_register16(device, 0u, ENC28J60_EWRPTL,
                          ENC28J60_TX_START)) {
        return false;
    }

    const uint8_t per_packet_control = 0u;
    select_device(device);
    const uint8_t command = ENC28J60_OP_WRITE_BUFFER;
    const int command_written =
        spi_write_blocking(device->config.spi, &command, 1u);
    const int control_written = command_written == 1
        ? spi_write_blocking(device->config.spi, &per_packet_control, 1u)
        : -1;
    const int frame_written = control_written == 1
        ? spi_write_blocking(device->config.spi, frame, frame_length) : -1;
    deselect_device(device);
    if (command_written != 1 || control_written != 1 ||
        frame_written != (int)frame_length ||
        !write_register16(device, 0u, ENC28J60_ETXSTL, ENC28J60_TX_START) ||
        !write_register16(device, 0u, ENC28J60_ETXNDL,
                          (uint16_t)(ENC28J60_TX_START + frame_length)) ||
        !bit_field(device, 0u, ENC28J60_EIR,
                   ENC28J60_EIR_TXIF | ENC28J60_EIR_TXERIF, false) ||
        !bit_field(device, 0u, ENC28J60_ECON1,
                   ENC28J60_ECON1_TXRTS, true)) {
        return false;
    }

    const uint32_t started = time_us_32();
    do {
        if (!read_control(device, 0u, ENC28J60_ECON1, false, &control)) {
            return false;
        }
        if ((control & ENC28J60_ECON1_TXRTS) == 0u) {
            uint8_t interrupt_flags;
            if (!read_control(device, 0u, ENC28J60_EIR, false,
                              &interrupt_flags)) {
                return false;
            }
            const bool tx_error =
                (interrupt_flags & ENC28J60_EIR_TXERIF) != 0u;
            if (tx_error) {
                (void)bit_field(device, 0u, ENC28J60_EIR,
                                ENC28J60_EIR_TXERIF, false);
            }
            return !tx_error;
        }
        tight_loop_contents();
    } while ((uint32_t)(time_us_32() - started) < ENC28J60_TX_TIMEOUT_US);

    (void)bit_field(device, 0u, ENC28J60_ECON1,
                    ENC28J60_ECON1_TXRST, true);
    (void)bit_field(device, 0u, ENC28J60_ECON1,
                    ENC28J60_ECON1_TXRST, false);
    (void)bit_field(device, 0u, ENC28J60_ECON1,
                    ENC28J60_ECON1_TXRTS, false);
    return false;
}

static bool release_received_packet(enc28j60_t *device,
                                   uint16_t next_packet_pointer)
{
    if (next_packet_pointer > ENC28J60_RX_END) {
        return false;
    }
    const uint16_t read_pointer =
        next_packet_pointer == ENC28J60_RX_START
            ? ENC28J60_RX_END : (uint16_t)(next_packet_pointer - 1u);
    if (!write_register16(device, 0u, ENC28J60_ERXRDPTL, read_pointer) ||
        !bit_field(device, 0u, ENC28J60_ECON2,
                   ENC28J60_ECON2_PKTDEC, true)) {
        return false;
    }
    device->next_packet_pointer = next_packet_pointer;
    return true;
}

enc28j60_receive_result_t enc28j60_receive_frame(
    enc28j60_t *device, uint8_t *frame, size_t frame_capacity,
    size_t *frame_length)
{
    if (frame_length != NULL) {
        *frame_length = 0u;
    }
    if (device == NULL || !device->initialized || frame == NULL ||
        frame_length == NULL) {
        return ENC28J60_RECEIVE_ERROR;
    }

    uint8_t packet_count;
    if (!read_control(device, 1u, ENC28J60_EPKTCNT, false, &packet_count)) {
        return ENC28J60_RECEIVE_ERROR;
    }
    if (packet_count == 0u) {
        return ENC28J60_RECEIVE_NO_PACKET;
    }

    uint16_t pointer = device->next_packet_pointer;
    uint8_t header[6];
    if (!read_rx_ring(device, &pointer, header, sizeof(header))) {
        return ENC28J60_RECEIVE_ERROR;
    }
    const uint16_t next_packet_pointer =
        (uint16_t)header[0] | ((uint16_t)header[1] << 8u);
    const uint16_t received_count =
        (uint16_t)header[2] | ((uint16_t)header[3] << 8u);
    const uint16_t receive_status =
        (uint16_t)header[4] | ((uint16_t)header[5] << 8u);
    if (next_packet_pointer > ENC28J60_RX_END) {
        return ENC28J60_RECEIVE_BAD_PACKET;
    }

    const bool frame_valid = received_count >= 18u &&
        received_count <= 1518u && (receive_status & 0x0080u) != 0u;
    if (!frame_valid) {
        return release_received_packet(device, next_packet_pointer)
            ? ENC28J60_RECEIVE_BAD_PACKET : ENC28J60_RECEIVE_ERROR;
    }

    const size_t payload_length = (size_t)received_count - 4u;
    *frame_length = payload_length;
    if (payload_length > frame_capacity) {
        return release_received_packet(device, next_packet_pointer)
            ? ENC28J60_RECEIVE_BUFFER_TOO_SMALL : ENC28J60_RECEIVE_ERROR;
    }
    if (!read_rx_ring(device, &pointer, frame, payload_length) ||
        !release_received_packet(device, next_packet_pointer)) {
        return ENC28J60_RECEIVE_ERROR;
    }
    return ENC28J60_RECEIVE_FRAME;
}

bool enc28j60_deinit(enc28j60_t *device)
{
    if (device == NULL || !device->initialized) {
        return false;
    }
    (void)bit_field(device, 0u, ENC28J60_ECON1,
                    ENC28J60_ECON1_RXEN, false);
    deselect_device(device);
    spi_deinit(device->config.spi);
    device->initialized = false;
    return true;
}

#endif
