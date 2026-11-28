#ifndef FRMEWRK_SOFTUART_H
#define FRMEWRK_SOFTUART_H

#include "frmewrk/config.h"

#ifdef __SOFTUART__

#ifdef __PICO__
#include "hardware/timer.h"
#endif

#include <stdbool.h>
#include <stdint.h>

#define SOFTUART_CHANNEL_COUNT 3u
#define SOFTUART_RX_BUFFER_SIZE 128u
#define SOFTUART_TX_BUFFER_SIZE 128u

typedef enum {
    SOFTUART_RX_IDLE,
    SOFTUART_RX_START,
    SOFTUART_RX_DATA,
    SOFTUART_RX_STOP
} softuart_rx_state_t;

typedef enum {
    SOFTUART_TX_IDLE,
    SOFTUART_TX_START,
    SOFTUART_TX_DATA,
    SOFTUART_TX_STOP
} softuart_tx_state_t;

typedef struct {
    uint8_t rx_buffer[SOFTUART_RX_BUFFER_SIZE];
    uint8_t tx_buffer[SOFTUART_TX_BUFFER_SIZE];
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    volatile uint16_t tx_head;
    volatile uint16_t tx_tail;
    volatile uint32_t rx_dropped;
    volatile uint32_t rx_framing_errors;
    volatile uint16_t tx_data;
    volatile uint8_t tx_bit;
    volatile uint8_t tx_half_ticks;
    volatile uint8_t rx_data;
    volatile uint8_t rx_bit;
    volatile uint8_t rx_wait_half_ticks;
    volatile softuart_rx_state_t rx_state;
    volatile softuart_tx_state_t tx_state;
    uint8_t rx_pin;
    uint8_t tx_pin;
    bool rx_enabled;
    bool tx_enabled;
} softuart_channel_t;

typedef struct {
    softuart_channel_t channel[SOFTUART_CHANNEL_COUNT];
    uint32_t baud_rate;
    uint32_t half_bit_us;
    bool initialized;
#ifdef __PICO__
    repeating_timer_t timer;
#endif
} softuart_t;

bool softuart_init(softuart_t *bus, uint32_t baud_rate);
bool softuart_configure_channel(softuart_t *bus, uint8_t index,
                                uint8_t tx_pin, uint8_t rx_pin);
bool softuart_disable_channel(softuart_t *bus, uint8_t index);
bool softuart_write(softuart_t *bus, uint8_t index, uint8_t byte);
uint16_t softuart_write_bytes(softuart_t *bus, uint8_t index,
                              const uint8_t *data, uint16_t length);
uint16_t softuart_available(const softuart_t *bus, uint8_t index);
bool softuart_read(softuart_t *bus, uint8_t index, uint8_t *byte);
uint32_t softuart_rx_dropped(const softuart_t *bus, uint8_t index);
uint32_t softuart_framing_errors(const softuart_t *bus, uint8_t index);
void softuart_deinit(softuart_t *bus);

#endif

#endif
