#ifndef FRMEWRK_W25Q256_H
#define FRMEWRK_W25Q256_H

#include "frmewrk/config.h"

#ifdef __W25Q256__

#include "frmewrk/storage.h"
#include "hardware/spi.h"

#include <stdbool.h>
#include <stdint.h>

#define W25Q256_CAPACITY_BYTES 33554432u
#define W25Q256_PAGE_SIZE 256u
#define W25Q256_SECTOR_SIZE 4096u

typedef void (*w25q256_wait_ms_fn)(void *context, uint32_t milliseconds);

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t chip_select_pin;
    uint32_t baud_rate;
    uint32_t operation_timeout_ms;
    w25q256_wait_ms_fn wait_ms;
    void *wait_context;
} w25q256_config_t;

typedef struct {
    w25q256_config_t config;
    bool initialized;
} w25q256_t;

bool w25q256_init(w25q256_t *flash, const w25q256_config_t *config);
bool w25q256_deinit(w25q256_t *flash);
bool w25q256_get_storage_config(w25q256_t *flash,
                                storage_config_t *storage_config);

#endif

#endif
