#include "frmewrk/c256_pair.h"

#ifdef __2xC256__

#include "pico/time.h"
#include "pico/stdlib.h"

#include <stddef.h>

static void encode_address(uint16_t address, uint8_t bytes[2])
{
    bytes[0] = (uint8_t)(address >> 8);
    bytes[1] = (uint8_t)address;
}

static uint8_t chip_address(const c256_pair_t *pair, uint32_t offset)
{
    return (uint8_t)(pair->config.first_address +
                     offset / C256_PAIR_DEVICE_CAPACITY);
}

static bool wait_chip_ready(c256_pair_t *pair, uint8_t address)
{
    const uint32_t start = time_us_32();
    const uint32_t timeout_us =
        pair->config.write_cycle_timeout_ms * 1000u;
    const uint8_t memory_address[2] = {0u, 0u};

    for (;;) {
        const int result = i2c_write_blocking_until(
            pair->config.bus->instance, address, memory_address,
            sizeof(memory_address), false,
            make_timeout_time_us(pair->config.bus->timeout_us));
        if (result == (int)sizeof(memory_address)) {
            return true;
        }
        if ((uint32_t)(time_us_32() - start) >= timeout_us) {
            return false;
        }
        if (pair->config.wait_ms != NULL) {
            pair->config.wait_ms(pair->config.wait_context, 1u);
        } else {
            busy_wait_ms(1u);
        }
    }
}

static bool storage_read_callback(void *context, uint32_t offset,
                                  uint8_t *data, uint32_t length)
{
    c256_pair_t *pair = context;
    if (pair == NULL || !pair->initialized ||
        offset > C256_PAIR_CAPACITY ||
        length > C256_PAIR_CAPACITY - offset ||
        (length != 0u && data == NULL)) {
        return false;
    }

    while (length != 0u) {
        const uint32_t device_offset =
            offset % C256_PAIR_DEVICE_CAPACITY;
        uint32_t chunk = C256_PAIR_DEVICE_CAPACITY - device_offset;
        if (chunk > length) {
            chunk = length;
        }
        if (chunk > UINT8_MAX) {
            chunk = UINT8_MAX;
        }

        uint8_t memory_address[2];
        encode_address((uint16_t)device_offset, memory_address);
        const absolute_time_t deadline =
            make_timeout_time_us(pair->config.bus->timeout_us);
        if (i2c_write_blocking_until(
                pair->config.bus->instance, chip_address(pair, offset),
                memory_address, sizeof(memory_address), true, deadline) !=
                (int)sizeof(memory_address) ||
            i2c_read_blocking_until(pair->config.bus->instance,
                                    chip_address(pair, offset), data,
                                    chunk, false, deadline) != (int)chunk) {
            return false;
        }

        offset += chunk;
        data += chunk;
        length -= chunk;
    }
    return true;
}

static bool storage_write_callback(void *context, uint32_t offset,
                                   const uint8_t *data, uint32_t length)
{
    c256_pair_t *pair = context;
    if (pair == NULL || !pair->initialized ||
        offset > C256_PAIR_CAPACITY ||
        length > C256_PAIR_CAPACITY - offset ||
        (length != 0u && data == NULL)) {
        return false;
    }

    uint8_t page[2u + C256_PAIR_PAGE_SIZE];
    while (length != 0u) {
        const uint32_t device_offset =
            offset % C256_PAIR_DEVICE_CAPACITY;
        uint32_t chunk = C256_PAIR_PAGE_SIZE -
            (device_offset % C256_PAIR_PAGE_SIZE);
        const uint32_t device_remaining =
            C256_PAIR_DEVICE_CAPACITY - device_offset;
        if (chunk > length) {
            chunk = length;
        }
        if (chunk > device_remaining) {
            chunk = device_remaining;
        }

        const uint8_t address = chip_address(pair, offset);
        encode_address((uint16_t)device_offset, page);
        for (uint32_t index = 0u; index < chunk; ++index) {
            page[index + 2u] = data[index];
        }
        if (i2c_write_blocking_until(
                pair->config.bus->instance, address, page,
                (size_t)chunk + 2u, false,
                make_timeout_time_us(pair->config.bus->timeout_us)) !=
                (int)chunk + 2 ||
            !wait_chip_ready(pair, address)) {
            return false;
        }

        offset += chunk;
        data += chunk;
        length -= chunk;
    }
    return true;
}

static bool storage_sync_callback(void *context)
{
    c256_pair_t *pair = context;
    return pair != NULL && pair->initialized &&
        wait_chip_ready(pair, pair->config.first_address) &&
        wait_chip_ready(pair, (uint8_t)(pair->config.first_address + 1u));
}

bool c256_pair_init(c256_pair_t *pair, const c256_pair_config_t *config)
{
    if (pair == NULL) {
        return false;
    }
    pair->initialized = false;
    if (config == NULL || config->bus == NULL ||
        config->bus->instance == NULL || config->bus->timeout_us == 0u ||
        config->first_address < 0x50u || config->first_address > 0x56u ||
        config->write_cycle_timeout_ms == 0u ||
        config->write_cycle_timeout_ms > UINT32_MAX / 1000u) {
        return false;
    }

    pair->config = *config;
    if (!wait_chip_ready(pair, config->first_address) ||
        !wait_chip_ready(pair, (uint8_t)(config->first_address + 1u))) {
        return false;
    }
    pair->initialized = true;
    return true;
}

bool c256_pair_get_storage_config(c256_pair_t *pair,
                                  storage_config_t *storage_config)
{
    if (pair == NULL || !pair->initialized || storage_config == NULL) {
        return false;
    }

    *storage_config = (storage_config_t) {
        .read = storage_read_callback,
        .write = storage_write_callback,
        .erase = NULL,
        .sync = storage_sync_callback,
        .context = pair,
        .capacity = C256_PAIR_CAPACITY,
        .erase_size = 0u,
        .write_alignment = 1u
    };
    return true;
}

#endif
