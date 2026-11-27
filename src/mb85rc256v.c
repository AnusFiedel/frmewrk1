#include "frmewrk/mb85rc256v.h"

#ifdef __MB85RC256V__

#include "pico/time.h"

#include <stddef.h>

#define MB85RC256V_ADDRESS_SIZE 2u
#define MB85RC256V_WRITE_CHUNK 32u

static void encode_address(uint16_t address, uint8_t bytes[2])
{
    bytes[0] = (uint8_t)(address >> 8);
    bytes[1] = (uint8_t)address;
}

static bool storage_read_callback(void *context, uint32_t offset,
                                  uint8_t *data, uint32_t length)
{
    mb85rc256v_t *fram = context;
    if (fram == NULL || !fram->initialized ||
        offset > MB85RC256V_CAPACITY ||
        length > MB85RC256V_CAPACITY - offset ||
        (length != 0u && data == NULL)) {
        return false;
    }

    while (length != 0u) {
        uint32_t chunk = length;
        if (chunk > UINT8_MAX) {
            chunk = UINT8_MAX;
        }

        uint8_t memory_address[MB85RC256V_ADDRESS_SIZE];
        encode_address((uint16_t)offset, memory_address);
        const absolute_time_t deadline =
            make_timeout_time_us(fram->config.bus->timeout_us);
        if (i2c_write_blocking_until(
                fram->config.bus->instance, fram->config.address,
                memory_address, sizeof(memory_address), true, deadline) !=
                (int)sizeof(memory_address) ||
            i2c_read_blocking_until(fram->config.bus->instance,
                                    fram->config.address, data, chunk, false,
                                    deadline) != (int)chunk) {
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
    mb85rc256v_t *fram = context;
    if (fram == NULL || !fram->initialized ||
        offset > MB85RC256V_CAPACITY ||
        length > MB85RC256V_CAPACITY - offset ||
        (length != 0u && data == NULL)) {
        return false;
    }

    uint8_t buffer[MB85RC256V_ADDRESS_SIZE + MB85RC256V_WRITE_CHUNK];
    while (length != 0u) {
        uint32_t chunk = length;
        if (chunk > MB85RC256V_WRITE_CHUNK) {
            chunk = MB85RC256V_WRITE_CHUNK;
        }
        encode_address((uint16_t)offset, buffer);
        for (uint32_t index = 0u; index < chunk; ++index) {
            buffer[index + MB85RC256V_ADDRESS_SIZE] = data[index];
        }

        if (i2c_write_blocking_until(
                fram->config.bus->instance, fram->config.address, buffer,
                (size_t)chunk + MB85RC256V_ADDRESS_SIZE, false,
                make_timeout_time_us(fram->config.bus->timeout_us)) !=
                (int)chunk + (int)MB85RC256V_ADDRESS_SIZE) {
            return false;
        }
        offset += chunk;
        data += chunk;
        length -= chunk;
    }
    return true;
}

bool mb85rc256v_init(mb85rc256v_t *fram,
                     const mb85rc256v_config_t *config)
{
    if (fram == NULL) {
        return false;
    }
    fram->initialized = false;
    if (config == NULL || config->bus == NULL ||
        config->bus->instance == NULL || config->bus->timeout_us == 0u ||
        config->address < 0x50u || config->address > 0x57u) {
        return false;
    }

    fram->config = *config;
    const uint8_t memory_address[MB85RC256V_ADDRESS_SIZE] = {0u, 0u};
    if (i2c_write_blocking_until(
            config->bus->instance, config->address, memory_address,
            sizeof(memory_address), false,
            make_timeout_time_us(config->bus->timeout_us)) !=
        (int)sizeof(memory_address)) {
        return false;
    }
    fram->initialized = true;
    return true;
}

bool mb85rc256v_get_storage_config(mb85rc256v_t *fram,
                                   storage_config_t *storage_config)
{
    if (fram == NULL || !fram->initialized || storage_config == NULL) {
        return false;
    }

    *storage_config = (storage_config_t) {
        .read = storage_read_callback,
        .write = storage_write_callback,
        .erase = NULL,
        .sync = NULL,
        .context = fram,
        .capacity = MB85RC256V_CAPACITY,
        .erase_size = 0u,
        .write_alignment = 1u
    };
    return true;
}

#endif
