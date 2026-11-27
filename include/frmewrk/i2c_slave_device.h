#ifndef FRMEWRK_I2C_SLAVE_DEVICE_H
#define FRMEWRK_I2C_SLAVE_DEVICE_H

#include "frmewrk/config.h"

#ifdef __I2C_SLAVE__

#include "hardware/i2c.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t rx_overflows;
    uint32_t tx_underruns;
    uint32_t stop_events;
} i2c_slave_stats_t;

typedef struct {
    i2c_inst_t *i2c;
    uint8_t address;
    uint8_t sda_pin;
    uint8_t scl_pin;
    uint8_t *rx_buffer;
    uint8_t *tx_buffer;
    uint16_t buffer_capacity;
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    volatile uint16_t tx_head;
    volatile uint16_t tx_tail;
    uint8_t tx_idle_byte;
    volatile uint32_t rx_overflows;
    volatile uint32_t tx_underruns;
    volatile uint32_t stop_events;
    bool initialized;
} i2c_slave_device_t;

bool i2c_slave_device_init(i2c_slave_device_t *device, i2c_inst_t *i2c,
                           uint8_t address, uint8_t sda_pin, uint8_t scl_pin,
                           uint32_t baud_rate, uint8_t *rx_buffer,
                           uint8_t *tx_buffer, uint16_t buffer_capacity,
                           uint8_t tx_idle_byte);
size_t i2c_slave_device_read(i2c_slave_device_t *device, uint8_t *data,
                             size_t capacity);
size_t i2c_slave_device_write(i2c_slave_device_t *device,
                              const uint8_t *data, size_t length);
bool i2c_slave_device_get_stats(const i2c_slave_device_t *device,
                                i2c_slave_stats_t *stats);
bool i2c_slave_device_deinit(i2c_slave_device_t *device);

#endif

#endif
