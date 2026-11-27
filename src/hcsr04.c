#include "frmewrk/hcsr04.h"

#ifdef __HCSR04__

#include "hardware/gpio.h"
#include "pico/stdlib.h"

static bool wait_for_echo_level(hcsr04_t *sensor, bool level,
                                uint32_t timeout_us, uint32_t *edge_time_us)
{
    const uint32_t start_us = time_us_32();
    while (!sensor->stop_requested) {
        if ((gpio_get(sensor->echo_pin) != 0) == level) {
            if (edge_time_us != NULL) {
                *edge_time_us = time_us_32();
            }
            return true;
        }
        if ((uint32_t)(time_us_32() - start_us) >= timeout_us) {
            return false;
        }
        tight_loop_contents();
    }
    return false;
}

static hcsr04_sample_t measure_distance(hcsr04_t *sensor)
{
    hcsr04_sample_t sample = {
        .status = HCSR04_STATUS_CANCELLED
    };
    if (!wait_for_echo_level(sensor, false, sensor->timeout_us, NULL)) {
        if (!sensor->stop_requested) {
            sample.status = HCSR04_STATUS_ECHO_STUCK_HIGH;
        }
        return sample;
    }

    gpio_put(sensor->trigger_pin, 0);
    busy_wait_us_32(2u);
    gpio_put(sensor->trigger_pin, 1);
    busy_wait_us_32(10u);
    gpio_put(sensor->trigger_pin, 0);

    uint32_t rising_edge_us;
    if (!wait_for_echo_level(sensor, true, sensor->timeout_us,
                             &rising_edge_us)) {
        if (!sensor->stop_requested) {
            sample.status = HCSR04_STATUS_NO_RISING_EDGE;
        }
        return sample;
    }

    uint32_t falling_edge_us;
    if (!wait_for_echo_level(sensor, false, sensor->timeout_us,
                             &falling_edge_us)) {
        if (!sensor->stop_requested) {
            sample.status = HCSR04_STATUS_ECHO_STUCK_HIGH;
        }
        return sample;
    }

    const uint32_t pulse_width_us = falling_edge_us - rising_edge_us;
    sample.status = HCSR04_STATUS_OK;
    sample.distance_mm = (pulse_width_us * 10u) / 58u;
    return sample;
}

static void hcsr04_task(void *argument)
{
    hcsr04_t *sensor = argument;
    TickType_t interval_ticks = pdMS_TO_TICKS(sensor->interval_ms);
    if (interval_ticks == 0u) {
        interval_ticks = 1u;
    }

    while (!sensor->stop_requested) {
        hcsr04_sample_t sample = measure_distance(sensor);
        if (sample.status != HCSR04_STATUS_CANCELLED) {
            sample.timestamp_ms =
                to_ms_since_boot(get_absolute_time());
            sensor->callback(sensor->callback_context, &sample);
        }
        if (!sensor->stop_requested) {
            vTaskDelay(interval_ticks);
        }
    }

    sensor->task_handle = NULL;
    vTaskDelete(NULL);
}

bool hcsr04_init(hcsr04_t *sensor, uint8_t trigger_pin, uint8_t echo_pin,
                 uint32_t timeout_us, uint32_t interval_ms)
{
    if (sensor == NULL || trigger_pin >= NUM_BANK0_GPIOS ||
        echo_pin >= NUM_BANK0_GPIOS || trigger_pin == echo_pin ||
        timeout_us == 0u || timeout_us > 100000u || interval_ms < 60u) {
        return false;
    }

    *sensor = (hcsr04_t) {
        .timeout_us = timeout_us,
        .interval_ms = interval_ms,
        .trigger_pin = trigger_pin,
        .echo_pin = echo_pin,
        .initialized = true
    };

    gpio_init(trigger_pin);
    gpio_put(trigger_pin, 0);
    gpio_set_dir(trigger_pin, GPIO_OUT);
    gpio_init(echo_pin);
    gpio_set_dir(echo_pin, GPIO_IN);
    gpio_pull_down(echo_pin);
    return true;
}

bool hcsr04_start_task(hcsr04_t *sensor, uint16_t stack_depth_words,
                       UBaseType_t priority,
                       hcsr04_sample_callback_t callback,
                       void *callback_context)
{
    if (sensor == NULL || !sensor->initialized ||
        sensor->task_handle != NULL || stack_depth_words == 0u ||
        callback == NULL) {
        return false;
    }

    sensor->callback = callback;
    sensor->callback_context = callback_context;
    sensor->stop_requested = false;
    if (xTaskCreate(hcsr04_task, "hcsr04", stack_depth_words, sensor,
                    priority, &sensor->task_handle) != pdPASS) {
        sensor->task_handle = NULL;
        sensor->callback = NULL;
        sensor->callback_context = NULL;
        return false;
    }
    return true;
}

bool hcsr04_stop_task(hcsr04_t *sensor)
{
    if (sensor == NULL || sensor->task_handle == NULL) {
        return false;
    }
    sensor->stop_requested = true;
    return true;
}

#endif
