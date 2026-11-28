#ifndef FRMEWRK_NTC_H
#define FRMEWRK_NTC_H

#include "frmewrk/config.h"

#ifdef __NTC__

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    NTC_10K,
    NTC_20K
} ntc_type_t;

typedef uint16_t (*ntc_adc_read_fn)(void *context);

typedef struct {
    ntc_adc_read_fn read;
    void *context;
    ntc_type_t type;
    uint32_t adc_max;
    uint32_t beta;
    uint32_t nominal_celsius;
} ntc_t;

bool ntc_init(ntc_t *sensor, ntc_adc_read_fn read, void *context,
              ntc_type_t type, uint32_t adc_max, uint32_t beta,
              uint32_t nominal_celsius);
bool ntc_read_centi_c(ntc_t *sensor, int32_t *temperature_centi_c);

#endif

#endif
