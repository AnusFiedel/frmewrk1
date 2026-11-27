#ifndef FRMEWRK_CC1101_H
#define FRMEWRK_CC1101_H

#include "frmewrk/config.h"

#ifdef __CC1100__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CC1101_FIFO_SIZE 64u
#define CC1101_REGISTER_PARTNUM 0x30u
#define CC1101_REGISTER_VERSION 0x31u

typedef enum {
    CC1101_STROBE_RESET = 0x30,
    CC1101_STROBE_RX = 0x34,
    CC1101_STROBE_TX = 0x35,
    CC1101_STROBE_IDLE = 0x36,
    CC1101_STROBE_POWER_DOWN = 0x39,
    CC1101_STROBE_FLUSH_RX = 0x3A,
    CC1101_STROBE_FLUSH_TX = 0x3B,
    CC1101_STROBE_NO_OPERATION = 0x3D
} cc1101_strobe_t;

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint32_t spi_baud_rate;
    uint32_t crystal_hz;
    uint32_t ready_timeout_us;
} cc1101_config_t;

typedef struct {
    cc1101_config_t config;
    bool initialized;
} cc1101_t;

bool cc1101_init(cc1101_t *device, const cc1101_config_t *config);
bool cc1101_strobe(cc1101_t *device, cc1101_strobe_t strobe,
                   uint8_t *status);
bool cc1101_get_status(cc1101_t *device, uint8_t *status);
bool cc1101_read_register(cc1101_t *device, uint8_t address, uint8_t *value);
bool cc1101_write_register(cc1101_t *device, uint8_t address, uint8_t value);
bool cc1101_read_registers(cc1101_t *device, uint8_t address, uint8_t *data,
                           size_t length);
bool cc1101_write_registers(cc1101_t *device, uint8_t address,
                            const uint8_t *data, size_t length);
bool cc1101_read_fifo(cc1101_t *device, uint8_t *data, size_t length);
bool cc1101_write_fifo(cc1101_t *device, const uint8_t *data, size_t length);
bool cc1101_set_frequency(cc1101_t *device, uint32_t frequency_hz);
bool cc1101_deinit(cc1101_t *device);

#endif

#endif
