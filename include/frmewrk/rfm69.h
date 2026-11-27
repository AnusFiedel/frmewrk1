#ifndef FRMEWRK_RFM69_H
#define FRMEWRK_RFM69_H

#include "frmewrk/config.h"

#ifdef __RFM69__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RFM69_FIFO_SIZE 66u
#define RFM69_VERSION_REGISTER 0x10u
#define RFM69_EXPECTED_VERSION 0x24u

typedef enum {
    RFM69_MODE_SLEEP,
    RFM69_MODE_STANDBY,
    RFM69_MODE_SYNTHESIZER,
    RFM69_MODE_TX,
    RFM69_MODE_RX
} rfm69_mode_t;

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint8_t reset_pin;
    uint32_t spi_baud_rate;
    bool reset_active_high;
} rfm69_config_t;

typedef struct {
    rfm69_config_t config;
    bool initialized;
} rfm69_t;

bool rfm69_init(rfm69_t *device, const rfm69_config_t *config);
bool rfm69_read_register(rfm69_t *device, uint8_t address, uint8_t *value);
bool rfm69_write_register(rfm69_t *device, uint8_t address, uint8_t value);
bool rfm69_read_registers(rfm69_t *device, uint8_t address, uint8_t *data,
                          size_t length);
bool rfm69_write_registers(rfm69_t *device, uint8_t address,
                           const uint8_t *data, size_t length);
bool rfm69_read_fifo(rfm69_t *device, uint8_t *data, size_t length);
bool rfm69_write_fifo(rfm69_t *device, const uint8_t *data, size_t length);
bool rfm69_set_mode(rfm69_t *device, rfm69_mode_t mode);
bool rfm69_set_frequency(rfm69_t *device, uint32_t frequency_hz);
bool rfm69_get_version(rfm69_t *device, uint8_t *version);
bool rfm69_deinit(rfm69_t *device);

#endif

#endif
