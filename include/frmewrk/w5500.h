#ifndef FRMEWRK_W5500_H
#define FRMEWRK_W5500_H

#include "frmewrk/config.h"

#ifdef __W5x00__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define W5500_SOCKET_COUNT 8u
#define W5500_BLOCK_COMMON 0u
#define W5500_SOCKET_REGISTER_BLOCK(socket) ((uint8_t)((socket) * 4u + 1u))
#define W5500_SOCKET_TX_BLOCK(socket) ((uint8_t)((socket) * 4u + 2u))
#define W5500_SOCKET_RX_BLOCK(socket) ((uint8_t)((socket) * 4u + 3u))
#define W5500_VERSION_REGISTER 0x0039u
#define W5500_EXPECTED_VERSION 0x04u

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint32_t spi_baud_rate;
} w5500_config_t;

typedef struct {
    uint8_t gateway[4];
    uint8_t subnet_mask[4];
    uint8_t mac[6];
    uint8_t ip[4];
} w5500_network_config_t;

typedef struct {
    w5500_config_t config;
    bool initialized;
} w5500_t;

bool w5500_init(w5500_t *device, const w5500_config_t *config);
bool w5500_get_version(w5500_t *device, uint8_t *version);
bool w5500_read(w5500_t *device, uint8_t block_select, uint16_t address,
                uint8_t *data, size_t length);
bool w5500_write(w5500_t *device, uint8_t block_select, uint16_t address,
                 const uint8_t *data, size_t length);
bool w5500_set_network(w5500_t *device,
                       const w5500_network_config_t *network);
bool w5500_get_network(w5500_t *device, w5500_network_config_t *network);
bool w5500_deinit(w5500_t *device);

#endif

#endif
