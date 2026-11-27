#ifndef FRMEWRK_MB85RC256V_H
#define FRMEWRK_MB85RC256V_H

#include "frmewrk/config.h"

#ifdef __MB85RC256V__

#include "frmewrk/pico_i2c.h"
#include "frmewrk/storage.h"

#include <stdbool.h>
#include <stdint.h>

#define MB85RC256V_CAPACITY 32768u

typedef struct {
    pico_i2c_bus_t *bus;
    uint8_t address;
} mb85rc256v_config_t;

typedef struct {
    mb85rc256v_config_t config;
    bool initialized;
} mb85rc256v_t;

bool mb85rc256v_init(mb85rc256v_t *fram,
                     const mb85rc256v_config_t *config);
bool mb85rc256v_get_storage_config(mb85rc256v_t *fram,
                                   storage_config_t *storage_config);

#endif

#endif
