#ifndef FRMEWRK_UART_I2C_BRIDGE_H
#define FRMEWRK_UART_I2C_BRIDGE_H

#include "frmewrk/config.h"

#ifdef __BRIDGE_i2C__

#include "frmewrk/frame.h"

#include "FreeRTOS.h"
#include "hardware/i2c.h"
#include "hardware/uart.h"
#include "queue.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_BRIDGE_I2C_UART_BAUD_RATE
#define APP_BRIDGE_I2C_UART_BAUD_RATE APP_UART_BAUD_RATE
#endif
#ifndef APP_BRIDGE_I2C_UART_TX_PIN
#define APP_BRIDGE_I2C_UART_TX_PIN 0u
#endif
#ifndef APP_BRIDGE_I2C_UART_RX_PIN
#define APP_BRIDGE_I2C_UART_RX_PIN 1u
#endif
#ifndef APP_BRIDGE_I2C_UART_INDEX
#define APP_BRIDGE_I2C_UART_INDEX 0u
#endif
#ifndef APP_BRIDGE_I2C_SDA_PIN
#define APP_BRIDGE_I2C_SDA_PIN 8u
#endif
#ifndef APP_BRIDGE_I2C_SCL_PIN
#define APP_BRIDGE_I2C_SCL_PIN 9u
#endif
#ifndef APP_BRIDGE_I2C_INDEX
#define APP_BRIDGE_I2C_INDEX 0u
#endif
#ifndef APP_BRIDGE_I2C_BAUD_RATE
#define APP_BRIDGE_I2C_BAUD_RATE 400000u
#endif
#ifndef APP_BRIDGE_I2C_TIMEOUT_US
#define APP_BRIDGE_I2C_TIMEOUT_US 100000u
#endif
#ifndef APP_BRIDGE_I2C_QUEUE_LENGTH
#define APP_BRIDGE_I2C_QUEUE_LENGTH 4u
#endif
#ifndef APP_BRIDGE_I2C_TASK_STACK_SIZE
#define APP_BRIDGE_I2C_TASK_STACK_SIZE 1536u
#endif
#ifndef APP_BRIDGE_I2C_TASK_PRIORITY
#define APP_BRIDGE_I2C_TASK_PRIORITY 3u
#endif

#if APP_BRIDGE_I2C_UART_INDEX > 1u
#error "APP_BRIDGE_I2C_UART_INDEX must be 0 or 1"
#endif
#if APP_BRIDGE_I2C_INDEX > 1u
#error "APP_BRIDGE_I2C_INDEX must be 0 or 1"
#endif

#define UART_I2C_BRIDGE_OP_WRITE 0x01u
#define UART_I2C_BRIDGE_OP_READ 0x02u
#define UART_I2C_BRIDGE_OP_WRITE_READ 0x03u

typedef struct {
    uart_inst_t *uart;
    i2c_inst_t *i2c;
    QueueHandle_t request_queue;
    TaskHandle_t task_handle;
    frame_parser_t parser;
    uint32_t i2c_timeout_us;
    volatile uint32_t dropped_requests;
    volatile uint32_t malformed_frames;
    volatile uint32_t i2c_errors;
    volatile uint32_t response_errors;
    uint8_t uart_rx_pin;
    uint8_t uart_tx_pin;
    uint8_t i2c_sda_pin;
    uint8_t i2c_scl_pin;
    uint32_t uart_baud_rate;
    uint32_t i2c_baud_rate;
    uint8_t queue_length;
    volatile bool stop_requested;
    bool initialized;
} uart_i2c_bridge_t;

bool uart_i2c_bridge_init(uart_i2c_bridge_t *bridge,
                          uart_inst_t *uart, uint8_t uart_tx_pin,
                          uint8_t uart_rx_pin, uint32_t uart_baud_rate,
                          i2c_inst_t *i2c, uint8_t i2c_sda_pin,
                          uint8_t i2c_scl_pin, uint32_t i2c_baud_rate,
                          uint32_t i2c_timeout_us, uint8_t queue_length);
bool uart_i2c_bridge_start_task(uart_i2c_bridge_t *bridge,
                                uint16_t stack_depth_words,
                                UBaseType_t priority);
bool uart_i2c_bridge_stop_task(uart_i2c_bridge_t *bridge);
bool uart_i2c_bridge_get_stats(const uart_i2c_bridge_t *bridge,
                               uint32_t *dropped_requests,
                               uint32_t *malformed_frames,
                               uint32_t *i2c_errors,
                               uint32_t *response_errors);

#endif

#endif
