#ifndef FRMEWRK_BLUETOOTH_H
#define FRMEWRK_BLUETOOTH_H

#include "frmewrk/config.h"

#if defined(__BLUETOOTH__) || defined(__BT__)

#include "FreeRTOS.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BLUETOOTH_NUS_MAX_PAYLOAD 20u

typedef enum {
    BLUETOOTH_STATE_STOPPED = 0,
    BLUETOOTH_STATE_STARTING,
    BLUETOOTH_STATE_ADVERTISING,
    BLUETOOTH_STATE_CONNECTED,
    BLUETOOTH_STATE_ERROR
} bluetooth_state_t;

typedef void (*bluetooth_nus_rx_callback_t)(
    void *context, const uint8_t *data, size_t length);
typedef void (*bluetooth_state_callback_t)(
    void *context, bluetooth_state_t state);

bool bluetooth_init(bluetooth_nus_rx_callback_t rx_callback,
                    bluetooth_state_callback_t state_callback,
                    void *callback_context);
bool bluetooth_send(const uint8_t *data, size_t length);
bool bluetooth_is_connected(void);
bluetooth_state_t bluetooth_get_state(void);
uint32_t bluetooth_get_dropped_tx_packets(void);

#endif

#endif
