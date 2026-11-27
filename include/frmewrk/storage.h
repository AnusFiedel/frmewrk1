#ifndef FRMEWRK_STORAGE_H
#define FRMEWRK_STORAGE_H

#include "frmewrk/config.h"

#if defined(__STORAGE__) || defined(__LFS__) || defined(__W25Q256__) || \
    defined(__2xC256__) || defined(__MB85RC256V__)

#include <stdbool.h>
#include <stdint.h>

typedef bool (*storage_read_fn)(void *context, uint32_t offset,
                                uint8_t *data, uint32_t length);
typedef bool (*storage_write_fn)(void *context, uint32_t offset,
                                 const uint8_t *data, uint32_t length);
typedef bool (*storage_erase_fn)(void *context, uint32_t offset,
                                 uint32_t length);
typedef bool (*storage_sync_fn)(void *context);

typedef struct {
    storage_read_fn read;
    storage_write_fn write;
    storage_erase_fn erase;
    storage_sync_fn sync;
    void *context;
    uint32_t capacity;
    uint32_t erase_size;
    uint32_t write_alignment;
} storage_config_t;

typedef struct {
    storage_config_t config;
    bool initialized;
} storage_t;

bool storage_init(storage_t *storage, const storage_config_t *config);
bool storage_read(const storage_t *storage, uint32_t offset,
                  uint8_t *data, uint32_t length);
bool storage_write(const storage_t *storage, uint32_t offset,
                   const uint8_t *data, uint32_t length);
bool storage_erase(const storage_t *storage, uint32_t offset,
                   uint32_t length);
bool storage_sync(const storage_t *storage);

#endif

#endif
