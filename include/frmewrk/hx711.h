#ifndef FRMEWRK_HX711_H
#define FRMEWRK_HX711_H

#include "frmewrk/config.h"

#ifdef __HX711__

#include <stdbool.h>
#include <stdint.h>

#define HX711_MAX_WAIT_MS 60000u
#define HX711_MAX_AVERAGE_SAMPLES 256u

typedef enum {
    HX711_GAIN_A_128 = 1,
    HX711_GAIN_B_32 = 2,
    HX711_GAIN_A_64 = 3
} hx711_gain_t;

typedef struct {
    uint8_t data_pin;
    uint8_t clock_pin;
    hx711_gain_t gain;
    int32_t offset;
    float counts_per_unit;
    bool gain_change_pending;
    bool initialized;
} hx711_t;

bool hx711_init(hx711_t *sensor, uint8_t data_pin, uint8_t clock_pin,
                hx711_gain_t gain);
bool hx711_wait_ready(hx711_t *sensor, uint32_t timeout_ms);
bool hx711_read_raw(hx711_t *sensor, uint32_t timeout_ms, int32_t *raw);
bool hx711_read_average(hx711_t *sensor, uint16_t sample_count,
                        uint32_t timeout_ms, int32_t *raw_average);
bool hx711_tare(hx711_t *sensor, uint16_t sample_count,
                uint32_t timeout_ms);
bool hx711_set_gain(hx711_t *sensor, hx711_gain_t gain);
bool hx711_set_scale(hx711_t *sensor, float counts_per_unit);
bool hx711_read_units(hx711_t *sensor, uint32_t timeout_ms, float *units);

#endif

#endif
