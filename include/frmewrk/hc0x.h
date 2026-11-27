#ifndef FRMEWRK_HC0X_H
#define FRMEWRK_HC0X_H

#include "frmewrk/config.h"

#ifdef __HC0x__

#include "hardware/uart.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uart_inst_t *uart;
    uint8_t tx_pin;
    uint8_t rx_pin;
    bool initialized;
} hc0x_t;

bool hc0x_init(hc0x_t *module, uart_inst_t *uart, uint8_t tx_pin,
               uint8_t rx_pin, uint32_t baud_rate);
bool hc0x_write(hc0x_t *module, const uint8_t *data, size_t length);
bool hc0x_read(hc0x_t *module, uint8_t *data, size_t capacity,
               size_t *bytes_read);
bool hc0x_deinit(hc0x_t *module);

#endif

#endif
