#ifndef FRMEWRK_CMT2300A_H
#define FRMEWRK_CMT2300A_H

#include "frmewrk/config.h"

#ifdef __CMT2300A__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CMT2300A_MAX_SPI_CLOCK_HZ 500000u

typedef struct {
    uint8_t sdio_pin;
    uint8_t sck_pin;
    uint8_t register_cs_pin;
    uint8_t fifo_cs_pin;
    uint32_t spi_clock_hz;
} cmt2300a_config_t;

typedef struct {
    cmt2300a_config_t config;
    uint32_t half_period_us;
    bool initialized;
} cmt2300a_t;

bool cmt2300a_init(cmt2300a_t *device, const cmt2300a_config_t *config);
bool cmt2300a_read_register(cmt2300a_t *device, uint8_t address,
                            uint8_t *value);
bool cmt2300a_write_register(cmt2300a_t *device, uint8_t address,
                             uint8_t value);
bool cmt2300a_read_fifo(cmt2300a_t *device, uint8_t *data, size_t length);
bool cmt2300a_write_fifo(cmt2300a_t *device, const uint8_t *data,
                         size_t length);
bool cmt2300a_clear_rx_fifo(cmt2300a_t *device);
bool cmt2300a_clear_tx_fifo(cmt2300a_t *device);
bool cmt2300a_deinit(cmt2300a_t *device);

#endif

#endif
