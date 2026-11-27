#ifndef FRMEWRK_C256_PAIR_H
#define FRMEWRK_C256_PAIR_H

#include "frmewrk/config.h"

#ifdef __2xC256__

#include "frmewrk/pico_i2c.h"
#include "frmewrk/storage.h"

#include <stdbool.h>
#include <stdint.h>

#define C256_PAIR_DEVICE_CAPACITY 32768u
#define C256_PAIR_PAGE_SIZE 64u
#define C256_PAIR_CAPACITY 65536u

typedef void (*c256_pair_wait_ms_fn)(void *context, uint32_t milliseconds);

typedef struct {
    pico_i2c_bus_t *bus;
    uint8_t first_address;
    uint32_t write_cycle_timeout_ms;
    c256_pair_wait_ms_fn wait_ms;
    void *wait_context;
} c256_pair_config_t;

typedef struct {
    c256_pair_config_t config;
    bool initialized;
} c256_pair_t;

bool c256_pair_init(c256_pair_t *pair, const c256_pair_config_t *config);
bool c256_pair_get_storage_config(c256_pair_t *pair,
                                  storage_config_t *storage_config);

#endif

#endif
