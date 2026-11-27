#ifndef FRMEWRK_BUTTON_H
#define FRMEWRK_BUTTON_H

#include "frmewrk/config.h"

#if defined(__BTN__) || defined(__MULTI_BTN__) || defined(__PIR__)

#include "FreeRTOS.h"
#include "queue.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct button_manager button_manager_t;
typedef struct button button_t;
typedef struct multibutton multibutton_t;
typedef struct pir_sensor pir_sensor_t;

typedef enum {
    BUTTON_EVENT_PRESS = 0,
    BUTTON_EVENT_CLICK,
    BUTTON_EVENT_DOUBLE_CLICK,
    BUTTON_EVENT_TRIPLE_CLICK,
    BUTTON_EVENT_LONG_CLICK,
    BUTTON_EVENT_MOTION,
    BUTTON_EVENT_MOTION_CLEAR
} button_event_type_t;

typedef struct {
    uint32_t user_id;
    uint32_t timestamp_ms;
    uint8_t gpio_pin;
    uint8_t click_count;
    button_event_type_t type;
} button_event_t;

#ifdef __BTN__
struct button {
    button_manager_t *manager;
    button_t *next;
    uint32_t debounce_us;
    uint32_t last_edge_us;
    uint32_t user_id;
    uint8_t gpio_pin;
    bool active_low;
};
#endif

struct button_manager {
    QueueHandle_t event_queue;
#ifdef __BTN__
    button_t *buttons;
#endif
#ifdef __MULTI_BTN__
    multibutton_t *multibuttons;
#endif
#ifdef __PIR__
    pir_sensor_t *pir_sensors;
#endif
    volatile uint32_t dropped_events;
};

bool button_manager_init(button_manager_t *manager, uint32_t queue_length);
#ifdef __BTN__
bool button_manager_add(button_manager_t *manager, button_t *button,
                        uint32_t gpio_pin, uint32_t user_id, bool active_low,
                        uint32_t debounce_ms);
#endif
bool button_manager_get_event(button_manager_t *manager,
                              button_event_t *event, TickType_t wait_ticks);
uint32_t button_manager_dropped_events(button_manager_t *manager);

#ifdef __MULTI_BTN__
struct multibutton {
    button_manager_t *manager;
    multibutton_t *next;
    uint32_t user_id;
    uint32_t debounce_us;
    uint32_t last_edge_us;
    uint32_t long_click_ms;
    uint32_t multi_click_window_ms;
    uint32_t press_started_ms;
    uint32_t last_release_ms;
    uint8_t gpio_pin;
    uint8_t pending_clicks;
    bool active_low;
    bool pressed;
    bool long_click_reported;
};

bool multibutton_add(button_manager_t *manager, multibutton_t *button,
                     uint32_t gpio_pin, uint32_t user_id, bool active_low,
                     uint32_t debounce_ms, uint32_t multi_click_window_ms,
                     uint32_t long_click_ms);
bool multibutton_process(button_manager_t *manager, uint32_t now_ms);
#endif

#ifdef __PIR__
struct pir_sensor {
    button_manager_t *manager;
    pir_sensor_t *next;
    uint32_t user_id;
    uint32_t debounce_us;
    uint32_t last_edge_us;
    uint8_t gpio_pin;
    bool active_high;
    bool motion_active;
};

bool pir_sensor_add(button_manager_t *manager, pir_sensor_t *sensor,
                    uint32_t gpio_pin, uint32_t user_id, bool active_high,
                    uint32_t debounce_ms);
#endif

#endif

#endif
