#ifndef FRMEWRK_ENC28J60_H
#define FRMEWRK_ENC28J60_H

#include "frmewrk/config.h"

#if defined(__UIP_ENC28J60__) || defined(__LWIP_ENC28J60__) || \
    defined(__FRTCP_ENC28J60__)

#include "hardware/spi.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ENC28J60_MAX_FRAME_SIZE 1514u

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint32_t spi_baud_rate;
    uint8_t mac_address[6];
} enc28j60_config_t;

typedef struct {
    enc28j60_config_t config;
    uint16_t next_packet_pointer;
    uint8_t current_bank;
    bool initialized;
} enc28j60_t;

typedef enum {
    ENC28J60_RECEIVE_ERROR = -1,
    ENC28J60_RECEIVE_NO_PACKET = 0,
    ENC28J60_RECEIVE_FRAME = 1,
    ENC28J60_RECEIVE_BUFFER_TOO_SMALL = 2,
    ENC28J60_RECEIVE_BAD_PACKET = 3
} enc28j60_receive_result_t;

bool enc28j60_init(enc28j60_t *device, const enc28j60_config_t *config);
bool enc28j60_send_frame(enc28j60_t *device, const uint8_t *frame,
                         size_t frame_length);
enc28j60_receive_result_t enc28j60_receive_frame(
    enc28j60_t *device, uint8_t *frame, size_t frame_capacity,
    size_t *frame_length);
bool enc28j60_deinit(enc28j60_t *device);

#endif

#endif
