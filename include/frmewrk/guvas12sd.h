#ifndef FRMEWRK_GUVAS12SD_H
#define FRMEWRK_GUVAS12SD_H

#include "frmewrk/config.h"

#ifdef __GUVAS12SD__

#include "frmewrk/adc_sensor.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    adc_sensor_config_t adc;
    uint16_t adc_reference_mv;
    uint16_t dark_offset_mv;
    uint16_t millivolts_per_uv_index;
} guvas12sd_config_t;

typedef struct {
    uint16_t raw;
    uint16_t millivolts;
    uint32_t uv_index_x100;
} guvas12sd_sample_t;

typedef struct {
    adc_sensor_t adc;
    guvas12sd_config_t config;
    bool initialized;
} guvas12sd_t;

bool guvas12sd_init(guvas12sd_t *sensor,
                    const guvas12sd_config_t *config);
bool guvas12sd_read_sample(guvas12sd_t *sensor,
                           guvas12sd_sample_t *sample);

#endif

#endif
