#ifndef FRMEWRK_CC2531_ZNP_H
#define FRMEWRK_CC2531_ZNP_H

#include "frmewrk/config.h"

#ifdef __CC2531__

#include "FreeRTOS.h"
#include "hardware/uart.h"
#include "semphr.h"
#include "stream_buffer.h"
#include "task.h"
#include "frmewrk/cc2531_znp_protocol.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef APP_CC2531_UART_INDEX
#define APP_CC2531_UART_INDEX 1u
#endif
#ifndef APP_CC2531_UART_TX_PIN
#define APP_CC2531_UART_TX_PIN 4u
#endif
#ifndef APP_CC2531_UART_RX_PIN
#define APP_CC2531_UART_RX_PIN 5u
#endif
#ifndef APP_CC2531_BAUD_RATE
#define APP_CC2531_BAUD_RATE 115200u
#endif
#ifndef APP_CC2531_RX_BUFFER_SIZE
#define APP_CC2531_RX_BUFFER_SIZE 512u
#endif
#ifndef APP_CC2531_TASK_STACK_SIZE
#define APP_CC2531_TASK_STACK_SIZE 1024u
#endif
#ifndef APP_CC2531_TASK_PRIORITY
#define APP_CC2531_TASK_PRIORITY 2u
#endif

#if APP_CC2531_UART_INDEX > 1u
#error "APP_CC2531_UART_INDEX must be 0 or 1"
#endif

typedef void (*cc2531_znp_frame_callback_t)(
    void *context, const cc2531_znp_frame_t *frame);

typedef struct {
    uart_inst_t *uart;
    StreamBufferHandle_t rx_stream;
    SemaphoreHandle_t tx_mutex;
    TaskHandle_t task_handle;
    cc2531_znp_parser_t parser;
    cc2531_znp_frame_callback_t callback;
    void *callback_context;
    uint32_t baud_rate;
    volatile uint32_t dropped_uart_bytes;
    volatile uint32_t malformed_frames;
    uint8_t tx_pin;
    uint8_t rx_pin;
    uint16_t rx_buffer_size;
    volatile bool stop_requested;
    bool initialized;
} cc2531_znp_t;

bool cc2531_znp_init(cc2531_znp_t *device, uart_inst_t *uart,
                     uint8_t tx_pin, uint8_t rx_pin, uint32_t baud_rate,
                     uint16_t rx_buffer_size);
bool cc2531_znp_start_task(cc2531_znp_t *device,
                           uint16_t stack_depth_words, UBaseType_t priority,
                           cc2531_znp_frame_callback_t callback,
                           void *callback_context);
bool cc2531_znp_send_command(cc2531_znp_t *device, uint8_t cmd0,
                             uint8_t cmd1, const uint8_t *data,
                             uint8_t data_length);
bool cc2531_znp_stop_task(cc2531_znp_t *device);
bool cc2531_znp_deinit(cc2531_znp_t *device);
bool cc2531_znp_get_stats(const cc2531_znp_t *device,
                          uint32_t *dropped_uart_bytes,
                          uint32_t *malformed_frames);

#endif

#endif
