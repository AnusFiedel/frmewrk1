#ifndef FRMEWRK_MAX485_H
#define FRMEWRK_MAX485_H

#include "frmewrk/config.h"

#ifdef __MAX485__

#include "hardware/uart.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uart_inst_t *uart;
    uint8_t driver_enable_pin;
    uint8_t receiver_enable_pin;
    bool driver_enable_active_high;
    bool receiver_enable_active_low;
    uint32_t tx_enable_delay_us;
    uint32_t tx_disable_delay_us;
} max485_config_t;

typedef struct {
    max485_config_t config;
    bool initialized;
} max485_t;

bool max485_init(max485_t *transceiver, const max485_config_t *config);
bool max485_set_receive(max485_t *transceiver);
bool max485_write(max485_t *transceiver, const uint8_t *data, size_t length);
bool max485_deinit(max485_t *transceiver);

#endif

#endif
