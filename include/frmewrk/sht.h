#ifndef FRMEWRK_SHT_H
#define FRMEWRK_SHT_H

#include "frmewrk/config.h"

#ifdef __SHT__

#include "frmewrk/i2c_registers.h"

#include <stdbool.h>
#include <stdint.h>

#define SHT2X_ADDRESS 0x40u
#define SHT3X_ADDRESS_LOW 0x44u
#define SHT3X_ADDRESS_HIGH 0x45u

typedef enum {
    SHT_MODEL_20,
    SHT_MODEL_21,
    SHT_MODEL_25,
    SHT_MODEL_30,
    SHT_MODEL_31,
    SHT_MODEL_35
} sht_model_t;

typedef enum {
    SHT_POLL_ERROR = -1,
    SHT_POLL_PENDING = 0,
    SHT_POLL_READY = 1
} sht_poll_result_t;

typedef struct {
    int32_t temperature_centi_c;
    uint16_t humidity_percent_x100;
} sht_sample_t;

typedef enum {
    SHT_STATE_IDLE,
    SHT_STATE_WAITING_TEMP,
    SHT_STATE_WAITING_HUMIDITY
} sht_state_t;

typedef struct {
    i2c_raw_read_fn read;
    i2c_raw_write_fn write;
    void *bus_context;
    uint32_t ready_at_ms;
    uint8_t address;
    sht_model_t model;
    sht_state_t state;
    bool initialized;
} sht_t;

bool sht_init(sht_t *sensor, sht_model_t model, uint8_t address,
              i2c_raw_read_fn read, i2c_raw_write_fn write,
              void *bus_context);
bool sht_start_measurement(sht_t *sensor, uint32_t now_ms);
sht_poll_result_t sht_poll(sht_t *sensor, uint32_t now_ms,
                           sht_sample_t *sample);

#endif

#endif
