#include "frmewrk/storage.h"

#if defined(__STORAGE__) || defined(__LFS__) || defined(__W25Q256__) || \
    defined(__2xC256__) || defined(__MB85RC256V__)

#include <stddef.h>

static bool range_valid(const storage_t *storage, uint32_t offset,
                        uint32_t length)
{
    return storage != NULL && storage->initialized &&
        offset <= storage->config.capacity &&
        length <= storage->config.capacity - offset;
}

bool storage_init(storage_t *storage, const storage_config_t *config)
{
    if (storage == NULL) {
        return false;
    }
    storage->initialized = false;
    if (config == NULL || config->read == NULL || config->write == NULL ||
        config->capacity == 0u || config->write_alignment == 0u ||
        ((config->erase == NULL) != (config->erase_size == 0u))) {
        return false;
    }

    storage->config = *config;
    storage->initialized = true;
    return true;
}

bool storage_read(const storage_t *storage, uint32_t offset,
                  uint8_t *data, uint32_t length)
{
    if (!range_valid(storage, offset, length) ||
        (length != 0u && data == NULL)) {
        return false;
    }
    return length == 0u ||
        storage->config.read(storage->config.context, offset, data, length);
}

bool storage_write(const storage_t *storage, uint32_t offset,
                   const uint8_t *data, uint32_t length)
{
    if (!range_valid(storage, offset, length) ||
        (length != 0u && data == NULL) ||
        offset % storage->config.write_alignment != 0u ||
        length % storage->config.write_alignment != 0u) {
        return false;
    }
    return length == 0u ||
        storage->config.write(storage->config.context, offset, data, length);
}

bool storage_erase(const storage_t *storage, uint32_t offset,
                   uint32_t length)
{
    if (!range_valid(storage, offset, length)) {
        return false;
    }
    if (length == 0u) {
        return true;
    }
    if (storage->config.erase == NULL ||
        offset % storage->config.erase_size != 0u ||
        length % storage->config.erase_size != 0u) {
        return false;
    }
    return storage->config.erase(storage->config.context, offset, length);
}

bool storage_sync(const storage_t *storage)
{
    if (storage == NULL || !storage->initialized) {
        return false;
    }
    return storage->config.sync == NULL ||
        storage->config.sync(storage->config.context);
}

#endif
