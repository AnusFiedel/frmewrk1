#include "frmewrk/button.h"

#if defined(__PICO__) && \
    (defined(__BTN__) || defined(__MULTI_BTN__) || defined(__PIR__))

#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "pico/stdlib.h"

#include <stddef.h>

static button_manager_t *active_manager;
static bool gpio_callback_registered;

#ifdef __MULTI_BTN__
static void record_dropped_task(button_manager_t *manager)
{
    taskENTER_CRITICAL();
    ++manager->dropped_events;
    taskEXIT_CRITICAL();
}
#endif

static void post_event_from_isr(button_manager_t *manager,
                                const button_event_t *event,
                                BaseType_t *higher_priority_task_woken)
{
    if (xQueueSendFromISR(manager->event_queue, event,
                          higher_priority_task_woken) != pdPASS) {
        ++manager->dropped_events;
    }
}

#ifdef __MULTI_BTN__
static void post_event_from_task(button_manager_t *manager,
                                 const button_event_t *event)
{
    if (xQueueSend(manager->event_queue, event, 0u) != pdPASS) {
        record_dropped_task(manager);
    }
}

static button_event_type_t click_event_type(uint8_t click_count)
{
    if (click_count == 1u) {
        return BUTTON_EVENT_CLICK;
    }
    return click_count == 2u ? BUTTON_EVENT_DOUBLE_CLICK
                             : BUTTON_EVENT_TRIPLE_CLICK;
}

static button_event_t make_multi_event(const multibutton_t *button,
                                       button_event_type_t type,
                                       uint8_t click_count, uint32_t now_ms)
{
    return (button_event_t) {
        .user_id = button->user_id,
        .timestamp_ms = now_ms,
        .gpio_pin = button->gpio_pin,
        .click_count = click_count,
        .type = type
    };
}
#endif

static void button_gpio_irq(uint gpio, uint32_t event_mask)
{
    button_manager_t *manager = active_manager;
    if (manager == NULL ||
        (event_mask & (GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE)) == 0u) {
        return;
    }

#ifdef __BTN__
    for (button_t *button = manager->buttons; button != NULL;
         button = button->next) {
        if (button->gpio_pin != gpio) {
            continue;
        }

        const uint32_t now_us = time_us_32();
        if ((uint32_t)(now_us - button->last_edge_us) < button->debounce_us) {
            return;
        }
        button->last_edge_us = now_us;

        const bool active = (gpio_get(gpio) == 0) == button->active_low;
        if (active) {
            const button_event_t event = {
                .user_id = button->user_id,
                .timestamp_ms = to_ms_since_boot(get_absolute_time()),
                .gpio_pin = (uint8_t)gpio,
                .type = BUTTON_EVENT_PRESS
            };
            BaseType_t higher_priority_task_woken = pdFALSE;
            post_event_from_isr(manager, &event, &higher_priority_task_woken);
            portYIELD_FROM_ISR(higher_priority_task_woken);
        }
        return;
    }
#endif

#ifdef __MULTI_BTN__
    for (multibutton_t *button = manager->multibuttons; button != NULL;
         button = button->next) {
        if (button->gpio_pin != gpio) {
            continue;
        }

        const uint32_t now_us = time_us_32();
        if ((uint32_t)(now_us - button->last_edge_us) < button->debounce_us) {
            return;
        }
        button->last_edge_us = now_us;

        const bool active = (gpio_get(gpio) == 0) == button->active_low;
        if (active == button->pressed) {
            return;
        }

        const uint32_t now_ms = to_ms_since_boot(get_absolute_time());
        BaseType_t higher_priority_task_woken = pdFALSE;
        if (active) {
            if (button->pending_clicks != 0u &&
                (uint32_t)(now_ms - button->last_release_ms) >=
                    button->multi_click_window_ms) {
                const button_event_t event = make_multi_event(
                    button, click_event_type(button->pending_clicks),
                    button->pending_clicks, now_ms);
                button->pending_clicks = 0u;
                post_event_from_isr(manager, &event,
                                    &higher_priority_task_woken);
            }
            button->pressed = true;
            button->press_started_ms = now_ms;
            button->long_click_reported = false;
        } else {
            button->pressed = false;
            if (!button->long_click_reported &&
                (uint32_t)(now_ms - button->press_started_ms) >=
                    button->long_click_ms) {
                button->long_click_reported = true;
                const button_event_t event = make_multi_event(
                    button, BUTTON_EVENT_LONG_CLICK, 0u, now_ms);
                post_event_from_isr(manager, &event,
                                    &higher_priority_task_woken);
            }
            if (!button->long_click_reported) {
                if (button->pending_clicks < 3u) {
                    ++button->pending_clicks;
                }
                button->last_release_ms = now_ms;
                if (button->pending_clicks == 3u) {
                    const button_event_t event = make_multi_event(
                        button, BUTTON_EVENT_TRIPLE_CLICK, 3u, now_ms);
                    button->pending_clicks = 0u;
                    post_event_from_isr(manager, &event,
                                        &higher_priority_task_woken);
                }
            }
        }
        portYIELD_FROM_ISR(higher_priority_task_woken);
        return;
    }
#endif

#ifdef __PIR__
    for (pir_sensor_t *sensor = manager->pir_sensors; sensor != NULL;
         sensor = sensor->next) {
        if (sensor->gpio_pin != gpio) {
            continue;
        }

        const uint32_t now_us = time_us_32();
        if ((uint32_t)(now_us - sensor->last_edge_us) < sensor->debounce_us) {
            return;
        }
        sensor->last_edge_us = now_us;

        const bool active = (gpio_get(gpio) != 0) == sensor->active_high;
        if (active == sensor->motion_active) {
            return;
        }
        sensor->motion_active = active;

        const button_event_t event = {
            .user_id = sensor->user_id,
            .timestamp_ms = to_ms_since_boot(get_absolute_time()),
            .gpio_pin = (uint8_t)gpio,
            .type = active ? BUTTON_EVENT_MOTION : BUTTON_EVENT_MOTION_CLEAR
        };
        BaseType_t higher_priority_task_woken = pdFALSE;
        post_event_from_isr(manager, &event, &higher_priority_task_woken);
        portYIELD_FROM_ISR(higher_priority_task_woken);
        return;
    }
#endif
}

static bool gpio_pin_is_registered(button_manager_t *manager,
                                   uint32_t gpio_pin)
{
#ifdef __BTN__
    for (button_t *button = manager->buttons; button != NULL;
         button = button->next) {
        if (button->gpio_pin == gpio_pin) {
            return true;
        }
    }
#endif
#ifdef __MULTI_BTN__
    for (multibutton_t *button = manager->multibuttons; button != NULL;
         button = button->next) {
        if (button->gpio_pin == gpio_pin) {
            return true;
        }
    }
#endif
#ifdef __PIR__
    for (pir_sensor_t *sensor = manager->pir_sensors; sensor != NULL;
         sensor = sensor->next) {
        if (sensor->gpio_pin == gpio_pin) {
            return true;
        }
    }
#endif
    return false;
}

static void configure_gpio_input(uint32_t gpio_pin, bool active_low)
{
    gpio_init(gpio_pin);
    if (active_low) {
        gpio_pull_up(gpio_pin);
    } else {
        gpio_pull_down(gpio_pin);
    }
    gpio_set_dir(gpio_pin, GPIO_IN);
}

static void enable_gpio_irq(uint32_t gpio_pin)
{
    const uint32_t edges = GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE;
    if (!gpio_callback_registered) {
        gpio_set_irq_enabled_with_callback(gpio_pin, edges, true,
                                           button_gpio_irq);
        gpio_callback_registered = true;
    } else {
        gpio_set_irq_enabled(gpio_pin, edges, true);
    }
    irq_set_enabled(IO_IRQ_BANK0, true);
}

bool button_manager_init(button_manager_t *manager, uint32_t queue_length)
{
    if (manager == NULL || queue_length == 0u || active_manager != NULL) {
        return false;
    }

    *manager = (button_manager_t) {0};
    manager->event_queue = xQueueCreate(queue_length, sizeof(button_event_t));
    if (manager->event_queue == NULL) {
        return false;
    }

    active_manager = manager;
    return true;
}

#ifdef __BTN__
bool button_manager_add(button_manager_t *manager, button_t *button,
                        uint32_t gpio_pin, uint32_t user_id, bool active_low,
                        uint32_t debounce_ms)
{
    if (manager == NULL || manager != active_manager ||
        manager->event_queue == NULL || button == NULL ||
        gpio_pin >= NUM_BANK0_GPIOS ||
        debounce_ms > UINT32_MAX / 1000u ||
        gpio_pin_is_registered(manager, gpio_pin)) {
        return false;
    }
    for (button_t *item = manager->buttons; item != NULL; item = item->next) {
        if (item == button) {
            return false;
        }
    }

    *button = (button_t) {
        .manager = manager,
        .next = manager->buttons,
        .debounce_us = debounce_ms * 1000u,
        .last_edge_us = time_us_32() - debounce_ms * 1000u,
        .user_id = user_id,
        .gpio_pin = (uint8_t)gpio_pin,
        .active_low = active_low
    };
    manager->buttons = button;
    configure_gpio_input(gpio_pin, active_low);
    enable_gpio_irq(gpio_pin);
    return true;
}
#endif

#ifdef __MULTI_BTN__
bool multibutton_add(button_manager_t *manager, multibutton_t *button,
                     uint32_t gpio_pin, uint32_t user_id, bool active_low,
                     uint32_t debounce_ms, uint32_t multi_click_window_ms,
                     uint32_t long_click_ms)
{
    if (manager == NULL || manager != active_manager ||
        manager->event_queue == NULL || button == NULL ||
        gpio_pin >= NUM_BANK0_GPIOS ||
        debounce_ms > UINT32_MAX / 1000u ||
        multi_click_window_ms == 0u || long_click_ms == 0u ||
        gpio_pin_is_registered(manager, gpio_pin)) {
        return false;
    }
    for (multibutton_t *item = manager->multibuttons; item != NULL;
         item = item->next) {
        if (item == button) {
            return false;
        }
    }

    *button = (multibutton_t) {
        .manager = manager,
        .next = manager->multibuttons,
        .user_id = user_id,
        .debounce_us = debounce_ms * 1000u,
        .last_edge_us = time_us_32() - debounce_ms * 1000u,
        .long_click_ms = long_click_ms,
        .multi_click_window_ms = multi_click_window_ms,
        .gpio_pin = (uint8_t)gpio_pin,
        .active_low = active_low
    };
    manager->multibuttons = button;
    configure_gpio_input(gpio_pin, active_low);
    button->pressed = (gpio_get(gpio_pin) == 0) == active_low;
    button->press_started_ms = to_ms_since_boot(get_absolute_time());
    enable_gpio_irq(gpio_pin);
    return true;
}

bool multibutton_process(button_manager_t *manager, uint32_t now_ms)
{
    if (manager == NULL || manager != active_manager ||
        manager->event_queue == NULL) {
        return false;
    }

    for (multibutton_t *button = manager->multibuttons; button != NULL;
         button = button->next) {
        button_event_t events[2];
        size_t event_count = 0u;
        taskENTER_CRITICAL();
        if (button->pressed && !button->long_click_reported &&
            (uint32_t)(now_ms - button->press_started_ms) >=
                button->long_click_ms) {
            button->long_click_reported = true;
            events[event_count++] = make_multi_event(
                button, BUTTON_EVENT_LONG_CLICK, 0u, now_ms);
        }
        if (!button->pressed && button->pending_clicks != 0u &&
            (uint32_t)(now_ms - button->last_release_ms) >=
                button->multi_click_window_ms) {
            const uint8_t clicks = button->pending_clicks;
            button->pending_clicks = 0u;
            events[event_count++] = make_multi_event(
                button, click_event_type(clicks), clicks, now_ms);
        }
        taskEXIT_CRITICAL();

        for (size_t index = 0u; index < event_count; ++index) {
            post_event_from_task(manager, &events[index]);
        }
    }
    return true;
}
#endif

#ifdef __PIR__
bool pir_sensor_add(button_manager_t *manager, pir_sensor_t *sensor,
                    uint32_t gpio_pin, uint32_t user_id, bool active_high,
                    uint32_t debounce_ms)
{
    if (manager == NULL || manager != active_manager ||
        manager->event_queue == NULL || sensor == NULL ||
        gpio_pin >= NUM_BANK0_GPIOS ||
        debounce_ms > UINT32_MAX / 1000u ||
        gpio_pin_is_registered(manager, gpio_pin)) {
        return false;
    }
    for (pir_sensor_t *item = manager->pir_sensors; item != NULL;
         item = item->next) {
        if (item == sensor) {
            return false;
        }
    }

    *sensor = (pir_sensor_t) {
        .manager = manager,
        .next = manager->pir_sensors,
        .user_id = user_id,
        .debounce_us = debounce_ms * 1000u,
        .last_edge_us = time_us_32() - debounce_ms * 1000u,
        .gpio_pin = (uint8_t)gpio_pin,
        .active_high = active_high
    };
    manager->pir_sensors = sensor;
    configure_gpio_input(gpio_pin, !active_high);
    sensor->motion_active =
        ((gpio_get(gpio_pin) != 0) == sensor->active_high);
    enable_gpio_irq(gpio_pin);
    return true;
}
#endif

bool button_manager_get_event(button_manager_t *manager,
                              button_event_t *event, TickType_t wait_ticks)
{
    if (manager == NULL || manager != active_manager ||
        manager->event_queue == NULL || event == NULL) {
        return false;
    }
    return xQueueReceive(manager->event_queue, event, wait_ticks) == pdPASS;
}

uint32_t button_manager_dropped_events(button_manager_t *manager)
{
    if (manager == NULL || manager != active_manager) {
        return 0u;
    }

    taskENTER_CRITICAL();
    const uint32_t dropped = manager->dropped_events;
    taskEXIT_CRITICAL();
    return dropped;
}

#endif
