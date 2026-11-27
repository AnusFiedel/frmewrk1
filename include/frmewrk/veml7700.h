#ifndef FRMEWRK_VEML7700_H
#define FRMEWRK_VEML7700_H

#include "frmewrk/config.h"

#ifdef __VEML7700__

#include "frmewrk/i2c_registers.h"

#include <stdbool.h>
#include <stdint.h>

#define VEML7700_I2C_ADDRESS 0x10u

typedef enum {
    VEML7700_INTEGRATION_100_MS,
    VEML7700_INTEGRATION_200_MS,
    VEML7700_INTEGRATION_400_MS,
    VEML7700_INTEGRATION_800_MS,
    VEML7700_INTEGRATION_50_MS,
    VEML7700_INTEGRATION_25_MS
} veml7700_integration_t;

typedef enum {
    VEML7700_GAIN_1X,
    VEML7700_GAIN_2X,
    VEML7700_GAIN_1_8X,
    VEML7700_GAIN_1_4X
} veml7700_gain_t;

typedef enum {
    VEML7700_POLL_ERROR = -1,
    VEML7700_POLL_PENDING = 0,
    VEML7700_POLL_READY = 1
} veml7700_poll_result_t;

typedef enum {
    VEML7700_IDLE,
    VEML7700_INTEGRATING
} veml7700_state_t;

typedef struct {
    uint16_t als_raw;
    uint16_t white_raw;
    uint32_t illuminance_milli_lux;
    bool saturated;
} veml7700_sample_t;

typedef struct {
    i2c_register_read_fn read;
    i2c_register_write_fn write;
    void *bus_context;
    uint32_t ready_at_ms;
    uint16_t integration_ms;
    uint16_t gain_numerator;
    uint16_t gain_denominator;
    uint16_t configuration;
    veml7700_integration_t integration;
    veml7700_state_t state;
    bool initialized;
} veml7700_t;

bool veml7700_init(veml7700_t *sensor,
                   veml7700_integration_t integration, veml7700_gain_t gain,
                   i2c_register_read_fn read, i2c_register_write_fn write,
                   void *bus_context);
bool veml7700_start_measurement(veml7700_t *sensor, uint32_t now_ms);
veml7700_poll_result_t veml7700_poll(veml7700_t *sensor, uint32_t now_ms,
                                     veml7700_sample_t *sample);

#endif

#endif
