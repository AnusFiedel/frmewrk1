#ifndef FRMEWRK_SPI_SLAVE_DEVICE_H
#define FRMEWRK_SPI_SLAVE_DEVICE_H

#include "frmewrk/config.h"

#ifdef __SPI_SLAVE__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t rx_overflows;
    uint32_t rx_timeouts;
    uint32_t rx_overruns;
} spi_slave_stats_t;

typedef struct {
    spi_inst_t *spi;
    uint8_t rx_pin;
    uint8_t sck_pin;
    uint8_t tx_pin;
    uint8_t cs_pin;
    uint8_t *rx_buffer;
    uint8_t *tx_buffer;
    uint16_t buffer_capacity;
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    volatile uint16_t tx_head;
    volatile uint16_t tx_tail;
    volatile uint32_t rx_overflows;
    volatile uint32_t rx_timeouts;
    volatile uint32_t rx_overruns;
    bool initialized;
} spi_slave_device_t;

bool spi_slave_device_init(spi_slave_device_t *device, spi_inst_t *spi,
                           uint8_t rx_pin, uint8_t sck_pin, uint8_t tx_pin,
                           uint8_t cs_pin, uint32_t baud_rate,
                           spi_cpol_t polarity, spi_cpha_t phase,
                           uint8_t *rx_buffer, uint8_t *tx_buffer,
                           uint16_t buffer_capacity);
size_t spi_slave_device_read(spi_slave_device_t *device, uint8_t *data,
                             size_t capacity);
size_t spi_slave_device_write(spi_slave_device_t *device,
                              const uint8_t *data, size_t length);
bool spi_slave_device_get_stats(const spi_slave_device_t *device,
                                spi_slave_stats_t *stats);
bool spi_slave_device_deinit(spi_slave_device_t *device);

#endif

#endif
