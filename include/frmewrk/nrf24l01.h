#ifndef FRMEWRK_NRF24L01_H
#define FRMEWRK_NRF24L01_H

#include "frmewrk/config.h"

#ifdef __nRF24L01__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NRF24L01_MAX_PAYLOAD_SIZE 32u
#define NRF24L01_NO_IRQ_PIN 0xFFu

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t csn_pin;
    uint8_t ce_pin;
    uint8_t irq_pin;
    uint32_t spi_baud_rate;
} nrf24l01_config_t;

typedef struct {
    nrf24l01_config_t config;
    bool initialized;
} nrf24l01_t;

bool nrf24l01_init(nrf24l01_t *device, const nrf24l01_config_t *config);
bool nrf24l01_get_status(nrf24l01_t *device, uint8_t *status);
bool nrf24l01_read_register(nrf24l01_t *device, uint8_t address,
                            uint8_t *value);
bool nrf24l01_write_register(nrf24l01_t *device, uint8_t address,
                             uint8_t value);
bool nrf24l01_read_registers(nrf24l01_t *device, uint8_t address,
                             uint8_t *data, size_t length);
bool nrf24l01_write_registers(nrf24l01_t *device, uint8_t address,
                              const uint8_t *data, size_t length);
bool nrf24l01_read_payload(nrf24l01_t *device, uint8_t *data, size_t length);
bool nrf24l01_write_payload(nrf24l01_t *device, const uint8_t *data,
                            size_t length);
bool nrf24l01_flush_rx(nrf24l01_t *device);
bool nrf24l01_flush_tx(nrf24l01_t *device);
bool nrf24l01_set_ce(nrf24l01_t *device, bool enabled);
bool nrf24l01_irq_asserted(nrf24l01_t *device, bool *asserted);
bool nrf24l01_deinit(nrf24l01_t *device);

#endif

#endif
