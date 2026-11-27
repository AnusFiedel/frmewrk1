#ifndef FRMEWRK_LWIP_ENC28J60_H
#define FRMEWRK_LWIP_ENC28J60_H

#include "frmewrk/config.h"

#ifdef __LWIP_ENC28J60__

#include "frmewrk/enc28j60.h"

#include "FreeRTOS.h"
#include "semphr.h"
#include "lwip/err.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    enc28j60_config_t controller_config;
    enc28j60_t controller;
    struct netif *netif;
    SemaphoreHandle_t io_mutex;
    uint8_t rx_frame[ENC28J60_MAX_FRAME_SIZE];
    uint8_t tx_frame[ENC28J60_MAX_FRAME_SIZE];
    bool initialized;
} lwip_enc28j60_t;

err_t lwip_enc28j60_add(
    struct netif *netif, lwip_enc28j60_t *device,
    const enc28j60_config_t *controller_config, const ip4_addr_t *ip,
    const ip4_addr_t *netmask, const ip4_addr_t *gateway,
    netif_input_fn input);
err_t lwip_enc28j60_poll(lwip_enc28j60_t *device, size_t packet_budget,
                         size_t *packets_processed);
err_t lwip_enc28j60_remove(lwip_enc28j60_t *device);

#endif

#endif
