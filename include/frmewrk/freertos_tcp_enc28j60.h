#ifndef FRMEWRK_FREERTOS_TCP_ENC28J60_H
#define FRMEWRK_FREERTOS_TCP_ENC28J60_H

#include "frmewrk/config.h"

#ifdef __FRTCP_ENC28J60__

#include "frmewrk/enc28j60.h"

#include "FreeRTOS.h"

#include <stddef.h>

BaseType_t freertos_tcp_enc28j60_configure(
    const enc28j60_config_t *controller_config);
BaseType_t freertos_tcp_enc28j60_poll(size_t packet_budget,
                                      size_t *packets_processed);
BaseType_t freertos_tcp_enc28j60_deinit(void);

#endif

#endif
