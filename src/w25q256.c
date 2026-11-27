#include "frmewrk/w25q256.h"

#ifdef __W25Q256__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

#include <stddef.h>

#define W25Q256_COMMAND_WRITE_ENABLE 0x06u
#define W25Q256_COMMAND_READ_STATUS 0x05u
#define W25Q256_COMMAND_READ_DATA 0x03u
#define W25Q256_COMMAND_PAGE_PROGRAM 0x02u
#define W25Q256_COMMAND_SECTOR_ERASE 0x20u
#define W25Q256_COMMAND_JEDEC_ID 0x9fu
#define W25Q256_COMMAND_ENTER_4BYTE_MODE 0xb7u
#define W25Q256_COMMAND_EXIT_4BYTE_MODE 0xe9u
#define W25Q256_STATUS_BUSY 0x01u
#define W25Q256_STATUS_WRITE_ENABLE 0x02u

static bool spi_pins_valid(const w25q256_config_t *config)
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
        miso_count = 4u;
        sck_count = 4u;
        mosi_count = 4u;
    } else if (config->spi == spi1) {
        miso_pins = spi1_miso;
        sck_pins = spi1_sck;
        mosi_pins = spi1_mosi;
        miso_count = 4u;
        sck_count = 3u;
        mosi_count = 3u;
    } else {
        return false;
    }

    bool miso_valid = false;
    bool sck_valid = false;
    bool mosi_valid = false;
    for (size_t index = 0u; index < miso_count; ++index) {
        miso_valid = miso_valid || config->miso_pin == miso_pins[index];
    }
    for (size_t index = 0u; index < sck_count; ++index) {
        sck_valid = sck_valid || config->sck_pin == sck_pins[index];
    }
    for (size_t index = 0u; index < mosi_count; ++index) {
        mosi_valid = mosi_valid || config->mosi_pin == mosi_pins[index];
    }
    return miso_valid && sck_valid && mosi_valid &&
        config->miso_pin != config->sck_pin &&
        config->miso_pin != config->mosi_pin &&
        config->sck_pin != config->mosi_pin;
}

static void select_flash(w25q256_t *flash)
{
    (void)spi_set_baudrate(flash->config.spi, flash->config.baud_rate);
    spi_set_format(flash->config.spi, 8u, SPI_CPOL_0, SPI_CPHA_0,
                   SPI_MSB_FIRST);
    gpio_put(flash->config.chip_select_pin, 0u);
}

static void deselect_flash(w25q256_t *flash)
{
    gpio_put(flash->config.chip_select_pin, 1u);
}

static bool send_command(w25q256_t *flash, uint8_t command)
{
    select_flash(flash);
    const int written = spi_write_blocking(flash->config.spi, &command, 1u);
    deselect_flash(flash);
    return written == 1;
}

static bool read_status(w25q256_t *flash, uint8_t *status)
{
    const uint8_t transmit[2] = {W25Q256_COMMAND_READ_STATUS, 0u};
    uint8_t receive[2];
    select_flash(flash);
    const int transferred = spi_write_read_blocking(
        flash->config.spi, transmit, receive, sizeof(transmit));
    deselect_flash(flash);
    if (transferred != (int)sizeof(transmit)) {
        return false;
    }
    *status = receive[1];
    return true;
}

static bool wait_ready(w25q256_t *flash)
{
    const uint32_t start = time_us_32();
    const uint32_t timeout_us = flash->config.operation_timeout_ms * 1000u;
    for (;;) {
        uint8_t status;
        if (!read_status(flash, &status)) {
            return false;
        }
        if ((status & W25Q256_STATUS_BUSY) == 0u) {
            return true;
        }
        if ((uint32_t)(time_us_32() - start) >= timeout_us) {
            return false;
        }
        if (flash->config.wait_ms != NULL) {
            flash->config.wait_ms(flash->config.wait_context, 1u);
        } else {
            busy_wait_ms(1u);
        }
    }
}

static bool write_enable(w25q256_t *flash)
{
    uint8_t status;
    return send_command(flash, W25Q256_COMMAND_WRITE_ENABLE) &&
        read_status(flash, &status) &&
        (status & W25Q256_STATUS_WRITE_ENABLE) != 0u;
}

static bool wait_operation_complete(w25q256_t *flash)
{
    uint8_t status;
    return wait_ready(flash) && read_status(flash, &status) &&
        (status & W25Q256_STATUS_WRITE_ENABLE) == 0u;
}

static void address_bytes(uint32_t address, uint8_t bytes[4])
{
    bytes[0] = (uint8_t)(address >> 24);
    bytes[1] = (uint8_t)(address >> 16);
    bytes[2] = (uint8_t)(address >> 8);
    bytes[3] = (uint8_t)address;
}

static bool storage_read_callback(void *context, uint32_t offset,
                                  uint8_t *data, uint32_t length)
{
    w25q256_t *flash = context;
    if (flash == NULL || !flash->initialized ||
        offset > W25Q256_CAPACITY_BYTES ||
        length > W25Q256_CAPACITY_BYTES - offset ||
        (length != 0u && data == NULL)) {
        return false;
    }
    if (length == 0u) {
        return true;
    }
    if (!wait_ready(flash)) {
        return false;
    }

    const uint8_t command[5] = {
        W25Q256_COMMAND_READ_DATA,
        (uint8_t)(offset >> 24),
        (uint8_t)(offset >> 16),
        (uint8_t)(offset >> 8),
        (uint8_t)offset
    };
    select_flash(flash);
    const int header_written =
        spi_write_blocking(flash->config.spi, command, sizeof(command));
    const int data_read = header_written == (int)sizeof(command)
        ? spi_read_blocking(flash->config.spi, 0u, data, length) : -1;
    deselect_flash(flash);
    return header_written == (int)sizeof(command) && data_read == (int)length;
}

static bool storage_write_callback(void *context, uint32_t offset,
                                   const uint8_t *data, uint32_t length)
{
    w25q256_t *flash = context;
    if (flash == NULL || !flash->initialized ||
        offset > W25Q256_CAPACITY_BYTES ||
        length > W25Q256_CAPACITY_BYTES - offset ||
        (length != 0u && data == NULL)) {
        return false;
    }
    if (length == 0u) {
        return true;
    }
    if (!wait_ready(flash)) {
        return false;
    }

    uint32_t remaining = length;
    while (remaining != 0u) {
        uint32_t page_remaining =
            W25Q256_PAGE_SIZE - (offset % W25Q256_PAGE_SIZE);
        const uint32_t chunk =
            remaining < page_remaining ? remaining : page_remaining;
        uint8_t command[5] = {W25Q256_COMMAND_PAGE_PROGRAM};
        address_bytes(offset, &command[1]);
        if (!write_enable(flash)) {
            return false;
        }

        select_flash(flash);
        const int header_written =
            spi_write_blocking(flash->config.spi, command, sizeof(command));
        const int data_written = header_written == (int)sizeof(command)
            ? spi_write_blocking(flash->config.spi, data, chunk) : -1;
        deselect_flash(flash);
        if (header_written != (int)sizeof(command) ||
            data_written != (int)chunk ||
            !wait_operation_complete(flash)) {
            return false;
        }
        offset += chunk;
        data += chunk;
        remaining -= chunk;
    }
    return true;
}

static bool storage_erase_callback(void *context, uint32_t offset,
                                   uint32_t length)
{
    w25q256_t *flash = context;
    if (flash == NULL || !flash->initialized ||
        offset > W25Q256_CAPACITY_BYTES ||
        length > W25Q256_CAPACITY_BYTES - offset ||
        offset % W25Q256_SECTOR_SIZE != 0u ||
        length % W25Q256_SECTOR_SIZE != 0u) {
        return false;
    }
    if (length == 0u) {
        return true;
    }
    if (!wait_ready(flash)) {
        return false;
    }

    while (length != 0u) {
        uint8_t command[5] = {W25Q256_COMMAND_SECTOR_ERASE};
        address_bytes(offset, &command[1]);
        if (!write_enable(flash)) {
            return false;
        }
        select_flash(flash);
        const int written =
            spi_write_blocking(flash->config.spi, command, sizeof(command));
        deselect_flash(flash);
        if (written != (int)sizeof(command) ||
            !wait_operation_complete(flash)) {
            return false;
        }
        offset += W25Q256_SECTOR_SIZE;
        length -= W25Q256_SECTOR_SIZE;
    }
    return true;
}

static bool storage_sync_callback(void *context)
{
    w25q256_t *flash = context;
    return flash != NULL && flash->initialized && wait_ready(flash);
}

bool w25q256_init(w25q256_t *flash, const w25q256_config_t *config)
{
    if (flash == NULL) {
        return false;
    }
    flash->initialized = false;
    if (config == NULL || config->spi == NULL ||
        config->baud_rate == 0u || config->operation_timeout_ms == 0u ||
        config->operation_timeout_ms > UINT32_MAX / 1000u ||
        !gpio_is_valid(config->chip_select_pin) ||
        !spi_pins_valid(config) ||
        config->chip_select_pin == config->miso_pin ||
        config->chip_select_pin == config->sck_pin ||
        config->chip_select_pin == config->mosi_pin) {
        return false;
    }

    flash->config = *config;
    if (spi_init(config->spi, config->baud_rate) == 0u) {
        return false;
    }
    gpio_set_function(config->miso_pin, GPIO_FUNC_SPI);
    gpio_set_function(config->sck_pin, GPIO_FUNC_SPI);
    gpio_set_function(config->mosi_pin, GPIO_FUNC_SPI);
    gpio_init(config->chip_select_pin);
    gpio_set_dir(config->chip_select_pin, GPIO_OUT);
    gpio_put(config->chip_select_pin, 1u);

    const uint8_t jedec_command = W25Q256_COMMAND_JEDEC_ID;
    uint8_t jedec_id[3];
    select_flash(flash);
    const int command_written =
        spi_write_blocking(config->spi, &jedec_command, 1u);
    const int id_read = command_written == 1
        ? spi_read_blocking(config->spi, 0u, jedec_id, sizeof(jedec_id)) : -1;
    deselect_flash(flash);
    if (command_written != 1 || id_read != (int)sizeof(jedec_id) ||
        jedec_id[0] != 0xefu || jedec_id[1] != 0x40u ||
        jedec_id[2] != 0x19u ||
        !send_command(flash, W25Q256_COMMAND_ENTER_4BYTE_MODE)) {
        return false;
    }

    flash->initialized = true;
    return true;
}

bool w25q256_deinit(w25q256_t *flash)
{
    if (flash == NULL || !flash->initialized) {
        return false;
    }
    if (!wait_ready(flash) ||
        !send_command(flash, W25Q256_COMMAND_EXIT_4BYTE_MODE)) {
        return false;
    }
    deselect_flash(flash);
    flash->initialized = false;
    return true;
}

bool w25q256_get_storage_config(w25q256_t *flash,
                                storage_config_t *storage_config)
{
    if (flash == NULL || !flash->initialized || storage_config == NULL) {
        return false;
    }

    *storage_config = (storage_config_t) {
        .read = storage_read_callback,
        .write = storage_write_callback,
        .erase = storage_erase_callback,
        .sync = storage_sync_callback,
        .context = flash,
        .capacity = W25Q256_CAPACITY_BYTES,
        .erase_size = W25Q256_SECTOR_SIZE,
        .write_alignment = 1u
    };
    return true;
}

#endif
