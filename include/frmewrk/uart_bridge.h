#ifndef FRMEWRK_UART_BRIDGE_H
#define FRMEWRK_UART_BRIDGE_H

#include "frmewrk/config.h"

#ifdef __BRIDGE_UART__

#include "FreeRTOS.h"
#include "hardware/uart.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_BRIDGE_UART_BAUD_RATE
#define APP_BRIDGE_UART_BAUD_RATE APP_UART_BAUD_RATE
#endif
#ifndef APP_BRIDGE_UART0_TX_PIN
#define APP_BRIDGE_UART0_TX_PIN 0u
#endif
#ifndef APP_BRIDGE_UART0_RX_PIN
#define APP_BRIDGE_UART0_RX_PIN 1u
#endif
#ifndef APP_BRIDGE_UART1_TX_PIN
#define APP_BRIDGE_UART1_TX_PIN 4u
#endif
#ifndef APP_BRIDGE_UART1_RX_PIN
#define APP_BRIDGE_UART1_RX_PIN 5u
#endif
#ifndef APP_BRIDGE_UART_TASK_STACK_SIZE
#define APP_BRIDGE_UART_TASK_STACK_SIZE 1024u
#endif
#ifndef APP_BRIDGE_UART_TASK_PRIORITY
#define APP_BRIDGE_UART_TASK_PRIORITY 2u
#endif
#ifndef APP_BRIDGE_UART_BUFFER_SIZE
#define APP_BRIDGE_UART_BUFFER_SIZE 512u
#endif

typedef struct {
    uart_inst_t *uart0;
    uart_inst_t *uart1;
    uint8_t uart0_rx_pin;
    uint8_t uart0_tx_pin;
    uint8_t uart1_rx_pin;
    uint8_t uart1_tx_pin;
    uint8_t *buffer_0_to_1;
    uint8_t *buffer_1_to_0;
    uint16_t buffer_capacity;
    volatile uint16_t head_0_to_1;
    volatile uint16_t tail_0_to_1;
    volatile uint16_t head_1_to_0;
    volatile uint16_t tail_1_to_0;
    volatile uint32_t dropped_0_to_1;
    volatile uint32_t dropped_1_to_0;
    TaskHandle_t task_handle;
    volatile bool stop_requested;
    bool initialized;
} uart_bridge_t;

bool uart_bridge_init(uart_bridge_t *bridge, uint32_t baud_rate,
                      uint8_t uart0_tx_pin, uint8_t uart0_rx_pin,
                      uint8_t uart1_tx_pin, uint8_t uart1_rx_pin,
                      uint8_t *buffer_0_to_1, uint8_t *buffer_1_to_0,
                      uint16_t buffer_capacity);
bool uart_bridge_start_task(uart_bridge_t *bridge,
                            uint16_t stack_depth_words,
                            UBaseType_t priority);
bool uart_bridge_stop_task(uart_bridge_t *bridge);
bool uart_bridge_get_dropped_bytes(const uart_bridge_t *bridge,
                                   uint32_t *dropped_0_to_1,
                                   uint32_t *dropped_1_to_0);

#endif

#endif
