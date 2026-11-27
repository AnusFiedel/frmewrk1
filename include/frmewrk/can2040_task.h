#ifndef FRMEWRK_CAN2040_TASK_H
#define FRMEWRK_CAN2040_TASK_H

#include "frmewrk/config.h"

#ifdef __CAN2040__

#include <can2040.h>

#include "FreeRTOS.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_CAN2040_PIO_INDEX
#define APP_CAN2040_PIO_INDEX 0u
#endif
#ifndef APP_CAN2040_GPIO_RX_PIN
#define APP_CAN2040_GPIO_RX_PIN 4u
#endif
#ifndef APP_CAN2040_GPIO_TX_PIN
#define APP_CAN2040_GPIO_TX_PIN 5u
#endif
#ifndef APP_CAN2040_BITRATE
#define APP_CAN2040_BITRATE 500000u
#endif
#ifndef APP_CAN2040_EVENT_QUEUE_SIZE
#define APP_CAN2040_EVENT_QUEUE_SIZE 32u
#endif
#ifndef APP_CAN2040_TASK_STACK_SIZE
#define APP_CAN2040_TASK_STACK_SIZE 768u
#endif
#ifndef APP_CAN2040_TASK_PRIORITY
#define APP_CAN2040_TASK_PRIORITY 2u
#endif

#if APP_CAN2040_PIO_INDEX > 1u
#error "APP_CAN2040_PIO_INDEX must be 0 or 1"
#endif
#if APP_CAN2040_EVENT_QUEUE_SIZE < 2u || \
    (APP_CAN2040_EVENT_QUEUE_SIZE & (APP_CAN2040_EVENT_QUEUE_SIZE - 1u)) != 0u
#error "APP_CAN2040_EVENT_QUEUE_SIZE must be a power of two greater than one"
#endif

typedef enum {
    CAN2040_EVENT_RX = 0,
    CAN2040_EVENT_TX,
    CAN2040_EVENT_ERROR
} can2040_event_type_t;

typedef void (*can2040_event_callback_t)(
    void *context, can2040_event_type_t event,
    const struct can2040_msg *message);

typedef struct {
    can2040_event_type_t type;
    struct can2040_msg message;
} can2040_task_event_t;

typedef struct {
    struct can2040 driver;
    can2040_task_event_t events[APP_CAN2040_EVENT_QUEUE_SIZE];
    TaskHandle_t task_handle;
    can2040_event_callback_t callback;
    void *callback_context;
    volatile uint32_t event_write_index;
    volatile uint32_t event_read_index;
    volatile uint32_t dropped_events;
    uint32_t bitrate;
    uint8_t pio_index;
    uint8_t gpio_rx_pin;
    uint8_t gpio_tx_pin;
    volatile bool stop_requested;
    bool started;
    bool initialized;
} can2040_device_t;

bool can2040_device_init(can2040_device_t *device, uint8_t pio_index,
                         uint8_t gpio_rx_pin, uint8_t gpio_tx_pin,
                         uint32_t bitrate);
bool can2040_device_start_task(can2040_device_t *device,
                               uint16_t stack_depth_words,
                               UBaseType_t priority,
                               can2040_event_callback_t callback,
                               void *callback_context);
int can2040_device_send(can2040_device_t *device,
                        const struct can2040_msg *message);
bool can2040_device_stop_task(can2040_device_t *device);
bool can2040_device_deinit(can2040_device_t *device);
bool can2040_device_get_statistics(can2040_device_t *device,
                                   struct can2040_stats *statistics,
                                   uint32_t *dropped_events);

#endif

#endif
