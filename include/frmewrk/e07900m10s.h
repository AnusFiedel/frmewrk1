#ifndef FRMEWRK_E07900M10S_H
#define FRMEWRK_E07900M10S_H

#include "frmewrk/config.h"

#ifdef __E07900M10S__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define E07900M10S_SPI_MAX_BAUD_RATE 16000000u

typedef enum {
    E07900M10S_PACKET_GFSK = 0x00,
    E07900M10S_PACKET_LORA = 0x01
} e07900m10s_packet_type_t;

typedef enum {
    E07900M10S_STANDBY_RC = 0x00,
    E07900M10S_STANDBY_XOSC = 0x01
} e07900m10s_standby_mode_t;

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint8_t reset_pin;
    uint8_t busy_pin;
    uint32_t spi_baud_rate;
    uint32_t busy_timeout_us;
} e07900m10s_config_t;

typedef struct {
    e07900m10s_config_t config;
    bool initialized;
} e07900m10s_t;

bool e07900m10s_init(e07900m10s_t *device,
                     const e07900m10s_config_t *config);
bool e07900m10s_deinit(e07900m10s_t *device);
bool e07900m10s_command(e07900m10s_t *device, uint8_t command,
                        const uint8_t *data, size_t length);
bool e07900m10s_read_registers(e07900m10s_t *device, uint16_t address,
                               uint8_t *data, size_t length);
bool e07900m10s_write_registers(e07900m10s_t *device, uint16_t address,
                                const uint8_t *data, size_t length);
bool e07900m10s_read_buffer(e07900m10s_t *device, uint8_t offset,
                            uint8_t *data, size_t length);
bool e07900m10s_write_buffer(e07900m10s_t *device, uint8_t offset,
                             const uint8_t *data, size_t length);
bool e07900m10s_set_standby(e07900m10s_t *device,
                            e07900m10s_standby_mode_t mode);
bool e07900m10s_set_packet_type(e07900m10s_t *device,
                                e07900m10s_packet_type_t packet_type);
bool e07900m10s_set_frequency(e07900m10s_t *device, uint32_t frequency_hz);
bool e07900m10s_set_tx(e07900m10s_t *device, uint32_t timeout);
bool e07900m10s_set_rx(e07900m10s_t *device, uint32_t timeout);
bool e07900m10s_get_status(e07900m10s_t *device, uint8_t *status);
bool e07900m10s_get_irq_status(e07900m10s_t *device, uint16_t *irq_status);
bool e07900m10s_clear_irq_status(e07900m10s_t *device, uint16_t irq_status);
bool e07900m10s_get_rx_buffer_status(e07900m10s_t *device,
                                     uint8_t *payload_length,
                                     uint8_t *start_offset);

#endif

#endif
