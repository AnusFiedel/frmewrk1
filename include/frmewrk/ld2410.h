#ifndef FRMEWRK_LD2410_H
#define FRMEWRK_LD2410_H

#include "frmewrk/config.h"

#ifdef __LD2410__

#include "FreeRTOS.h"
#include "hardware/uart.h"
#include "stream_buffer.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_LD2410_UART_INDEX
#define APP_LD2410_UART_INDEX 1u
#endif
#ifndef APP_LD2410_UART_TX_PIN
#define APP_LD2410_UART_TX_PIN 4u
#endif
#ifndef APP_LD2410_UART_RX_PIN
#define APP_LD2410_UART_RX_PIN 5u
#endif
#ifndef APP_LD2410_BAUD_RATE
#define APP_LD2410_BAUD_RATE 256000u
#endif
#ifndef APP_LD2410_RX_BUFFER_SIZE
#define APP_LD2410_RX_BUFFER_SIZE 256u
#endif
#ifndef APP_LD2410_TASK_STACK_SIZE
#define APP_LD2410_TASK_STACK_SIZE 1024u
#endif
#ifndef APP_LD2410_TASK_PRIORITY
#define APP_LD2410_TASK_PRIORITY 2u
#endif

#if APP_LD2410_UART_INDEX > 1u
#error "APP_LD2410_UART_INDEX must be 0 or 1"
#endif

typedef struct {
    uint32_t timestamp_ms;
    uint16_t moving_distance_cm;
    uint16_t stationary_distance_cm;
    uint16_t detection_distance_cm;
    uint8_t target_state;
    uint8_t moving_energy;
    uint8_t stationary_energy;
    bool moving_target;
    bool stationary_target;
} ld2410_sample_t;

typedef void (*ld2410_sample_callback_t)(void *context,
                                         const ld2410_sample_t *sample);

typedef struct {
    uart_inst_t *uart;
    StreamBufferHandle_t rx_stream;
    TaskHandle_t task_handle;
    ld2410_sample_callback_t callback;
    void *callback_context;
    uint8_t frame_buffer[74u];
    uint8_t frame_length;
    uint8_t expected_frame_length;
    uint32_t baud_rate;
    volatile uint32_t dropped_uart_bytes;
    volatile uint32_t malformed_frames;
    uint8_t rx_pin;
    uint8_t tx_pin;
    uint16_t rx_buffer_size;
    volatile bool stop_requested;
    bool initialized;
} ld2410_t;

bool ld2410_init(ld2410_t *sensor, uart_inst_t *uart, uint8_t tx_pin,
                 uint8_t rx_pin, uint32_t baud_rate,
                 uint16_t rx_buffer_size);
bool ld2410_start_task(ld2410_t *sensor, uint16_t stack_depth_words,
                       UBaseType_t priority,
                       ld2410_sample_callback_t callback,
                       void *callback_context);
bool ld2410_stop_task(ld2410_t *sensor);
bool ld2410_get_stats(const ld2410_t *sensor, uint32_t *dropped_uart_bytes,
                      uint32_t *malformed_frames);

#endif

#endif
