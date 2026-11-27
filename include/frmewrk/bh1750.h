#ifndef FRMEWRK_BH1750_H
#define FRMEWRK_BH1750_H

#include "frmewrk/config.h"

#ifdef __BH1750__

#include "frmewrk/i2c_registers.h"

#include <stdbool.h>
#include <stdint.h>

#define BH1750_ADDRESS_LOW 0x23u
#define BH1750_ADDRESS_HIGH 0x5cu
#define BH1750_DEFAULT_MTREG 69u

typedef enum {
    BH1750_RESOLUTION_LOW,
    BH1750_RESOLUTION_HIGH,
    BH1750_RESOLUTION_HIGH2
} bh1750_resolution_t;

typedef enum {
    BH1750_POLL_ERROR = -1,
    BH1750_POLL_PENDING = 0,
    BH1750_POLL_READY = 1
} bh1750_poll_result_t;

typedef enum {
    BH1750_IDLE,
    BH1750_WAITING
} bh1750_state_t;

typedef struct {
    uint16_t raw;
    uint32_t illuminance_milli_lux;
} bh1750_sample_t;

typedef struct {
    i2c_raw_read_fn read;
    i2c_raw_write_fn write;
    void *bus_context;
    uint32_t ready_at_ms;
    uint8_t address;
    uint8_t mtreg;
    bh1750_resolution_t resolution;
    bh1750_state_t state;
    bool initialized;
} bh1750_t;

bool bh1750_init(bh1750_t *sensor, uint8_t address,
                 bh1750_resolution_t resolution, uint8_t mtreg,
                 i2c_raw_read_fn read, i2c_raw_write_fn write,
                 void *bus_context);
bool bh1750_start_measurement(bh1750_t *sensor, uint32_t now_ms);
bh1750_poll_result_t bh1750_poll(bh1750_t *sensor, uint32_t now_ms,
                                 bh1750_sample_t *sample);

#endif

#endif
