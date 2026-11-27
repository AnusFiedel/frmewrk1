#ifndef FRMEWRK_RFM95_H
#define FRMEWRK_RFM95_H

#include "frmewrk/config.h"

#ifdef __RFM95__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RFM95_FIFO_SIZE 256u
#define RFM95_VERSION_REGISTER 0x42u
#define RFM95_EXPECTED_VERSION 0x12u

typedef enum {
    RFM95_MODE_SLEEP,
    RFM95_MODE_STANDBY,
    RFM95_MODE_TX,
    RFM95_MODE_RX_CONTINUOUS,
    RFM95_MODE_RX_SINGLE
} rfm95_mode_t;

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint8_t reset_pin;
    uint32_t spi_baud_rate;
} rfm95_config_t;

typedef struct {
    rfm95_config_t config;
    bool initialized;
} rfm95_t;

bool rfm95_init(rfm95_t *device, const rfm95_config_t *config);
bool rfm95_read_register(rfm95_t *device, uint8_t address, uint8_t *value);
bool rfm95_write_register(rfm95_t *device, uint8_t address, uint8_t value);
bool rfm95_read_registers(rfm95_t *device, uint8_t address, uint8_t *data,
                          size_t length);
bool rfm95_write_registers(rfm95_t *device, uint8_t address,
                           const uint8_t *data, size_t length);
bool rfm95_read_fifo(rfm95_t *device, uint8_t *data, size_t length);
bool rfm95_write_fifo(rfm95_t *device, const uint8_t *data, size_t length);
bool rfm95_set_mode(rfm95_t *device, rfm95_mode_t mode);
bool rfm95_set_frequency(rfm95_t *device, uint32_t frequency_hz);
bool rfm95_get_version(rfm95_t *device, uint8_t *version);
bool rfm95_deinit(rfm95_t *device);

#endif

#endif
