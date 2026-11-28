#ifndef FRMEWRK_CJMCU3247_H
#define FRMEWRK_CJMCU3247_H

#include "frmewrk/config.h"

#ifdef __CJMCU3247__

#include <stdbool.h>
#include <stdint.h>

typedef uint16_t (*cjmcu3247_adc_read_fn)(void *context);

typedef struct {
    cjmcu3247_adc_read_fn read;
    void *context;
    uint32_t reference_milli_volt;
    uint32_t adc_max;
    uint32_t shunt_milli_ohm;
} cjmcu3247_t;

bool cjmcu3247_init(cjmcu3247_t *sensor,
                    cjmcu3247_adc_read_fn read, void *context,
                    uint32_t reference_milli_volt, uint32_t adc_max,
                    uint32_t shunt_milli_ohm);
bool cjmcu3247_read_microamp(cjmcu3247_t *sensor,
                             uint32_t *current_microamp);

#endif

#endif
