#ifndef FRMEWRK_HCSR04_H
#define FRMEWRK_HCSR04_H

#include "frmewrk/config.h"

#ifdef __HCSR04__

#include "FreeRTOS.h"
#include "task.h"

#include <stdbool.h>
#include <stdint.h>

#ifndef APP_HCSR04_TRIGGER_PIN
#define APP_HCSR04_TRIGGER_PIN 2u
#endif
#ifndef APP_HCSR04_ECHO_PIN
#define APP_HCSR04_ECHO_PIN 3u
#endif
#ifndef APP_HCSR04_TIMEOUT_US
#define APP_HCSR04_TIMEOUT_US 30000u
#endif
#ifndef APP_HCSR04_INTERVAL_MS
#define APP_HCSR04_INTERVAL_MS 60u
#endif
#ifndef APP_HCSR04_TASK_STACK_SIZE
#define APP_HCSR04_TASK_STACK_SIZE 512u
#endif
#ifndef APP_HCSR04_TASK_PRIORITY
#define APP_HCSR04_TASK_PRIORITY 2u
#endif

#if APP_HCSR04_TRIGGER_PIN >= 30u || APP_HCSR04_ECHO_PIN >= 30u
#error "HC-SR04 GPIO pins must be in the range 0-29"
#endif
#if APP_HCSR04_TRIGGER_PIN == APP_HCSR04_ECHO_PIN
#error "HC-SR04 trigger and echo pins must be different"
#endif

typedef enum {
    HCSR04_STATUS_OK = 0,
    HCSR04_STATUS_NO_RISING_EDGE,
    HCSR04_STATUS_ECHO_STUCK_HIGH,
    HCSR04_STATUS_CANCELLED
} hcsr04_status_t;

typedef struct {
    uint32_t timestamp_ms;
    uint32_t distance_mm;
    hcsr04_status_t status;
} hcsr04_sample_t;

typedef void (*hcsr04_sample_callback_t)(void *context,
                                         const hcsr04_sample_t *sample);

typedef struct {
    TaskHandle_t task_handle;
    hcsr04_sample_callback_t callback;
    void *callback_context;
    uint32_t timeout_us;
    uint32_t interval_ms;
    uint8_t trigger_pin;
    uint8_t echo_pin;
    volatile bool stop_requested;
    bool initialized;
} hcsr04_t;

bool hcsr04_init(hcsr04_t *sensor, uint8_t trigger_pin, uint8_t echo_pin,
                 uint32_t timeout_us, uint32_t interval_ms);
bool hcsr04_start_task(hcsr04_t *sensor, uint16_t stack_depth_words,
                       UBaseType_t priority,
                       hcsr04_sample_callback_t callback,
                       void *callback_context);
bool hcsr04_stop_task(hcsr04_t *sensor);

#endif

#endif
