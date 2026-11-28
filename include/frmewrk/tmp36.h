#ifndef FRMEWRK_TMP36_H
#define FRMEWRK_TMP36_H

#include "frmewrk/config.h"

#ifdef __TMP36__

#include <stdbool.h>
#include <stdint.h>

typedef uint16_t (*tmp36_adc_read_fn)(void *context);

typedef struct {
    tmp36_adc_read_fn read;
    void *context;
    uint32_t supply_milli_volt;
    uint32_t adc_max;
} tmp36_t;

bool tmp36_init(tmp36_t *sensor, tmp36_adc_read_fn read, void *context,
                uint32_t supply_milli_volt, uint32_t adc_max);
bool tmp36_read_centi_c(tmp36_t *sensor, int32_t *temperature_centi_c);

#endif

#endif
