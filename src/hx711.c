#include "frmewrk/hx711.h"

#ifdef __PICO__
#ifdef __HX711__

#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

#include <float.h>
#include <stddef.h>

static bool gain_is_valid(hx711_gain_t gain)
{
    return gain == HX711_GAIN_A_128 || gain == HX711_GAIN_A_64 ||
        gain == HX711_GAIN_B_32;
}

bool hx711_init(hx711_t *sensor, uint8_t data_pin, uint8_t clock_pin,
                hx711_gain_t gain)
{
    if (sensor == NULL || data_pin == clock_pin ||
        !gpio_is_valid(data_pin) || !gpio_is_valid(clock_pin) ||
        !gain_is_valid(gain)) {
        return false;
    }

    *sensor = (hx711_t) {
        .data_pin = data_pin,
        .clock_pin = clock_pin,
        .gain = gain,
        .counts_per_unit = 1.0f,
        .gain_change_pending = gain != HX711_GAIN_A_128,
        .initialized = true
    };

    gpio_init(data_pin);
    gpio_set_dir(data_pin, GPIO_IN);
    gpio_init(clock_pin);
    gpio_set_dir(clock_pin, GPIO_OUT);
    gpio_put(clock_pin, false);
    return true;
}

bool hx711_wait_ready(hx711_t *sensor, uint32_t timeout_ms)
{
    if (sensor == NULL || !sensor->initialized || timeout_ms == 0u ||
        timeout_ms > HX711_MAX_WAIT_MS) {
        return false;
    }

    const uint32_t start_us = time_us_32();
    const uint32_t timeout_us = timeout_ms * 1000u;
    while (gpio_get(sensor->data_pin)) {
        if ((uint32_t)(time_us_32() - start_us) >= timeout_us) {
            return false;
        }
        tight_loop_contents();
    }
    return true;
}

static void clock_pulse(hx711_t *sensor, bool *data_bit)
{
    const uint32_t interrupt_state = save_and_disable_interrupts();
    gpio_put(sensor->clock_pin, true);
    busy_wait_us_32(1u);
    gpio_put(sensor->clock_pin, false);
    if (data_bit != NULL) {
        *data_bit = gpio_get(sensor->data_pin);
    }
    restore_interrupts(interrupt_state);
}

static bool read_conversion(hx711_t *sensor, uint32_t timeout_ms,
                            int32_t *raw)
{
    if (!hx711_wait_ready(sensor, timeout_ms)) {
        return false;
    }

    uint32_t value = 0u;
    for (uint8_t bit = 0u; bit < 24u; ++bit) {
        bool data_bit;
        clock_pulse(sensor, &data_bit);
        value = (value << 1) | (data_bit ? 1u : 0u);
    }

    for (uint8_t pulse = 0u; pulse < (uint8_t)sensor->gain; ++pulse) {
        clock_pulse(sensor, NULL);
    }

    *raw = (value & 0x00800000u) != 0u
        ? (int32_t)value - 0x01000000
        : (int32_t)value;
    return true;
}

bool hx711_read_raw(hx711_t *sensor, uint32_t timeout_ms, int32_t *raw)
{
    int32_t discarded;
    if (sensor == NULL || raw == NULL || !sensor->initialized ||
        timeout_ms == 0u || timeout_ms > HX711_MAX_WAIT_MS) {
        return false;
    }

    if (!read_conversion(sensor, timeout_ms, &discarded)) {
        return false;
    }
    if (sensor->gain_change_pending) {
        sensor->gain_change_pending = false;
        return read_conversion(sensor, timeout_ms, raw);
    }
    *raw = discarded;
    return true;
}

bool hx711_read_average(hx711_t *sensor, uint16_t sample_count,
                        uint32_t timeout_ms, int32_t *raw_average)
{
    if (sensor == NULL || raw_average == NULL ||
        sample_count == 0u || sample_count > HX711_MAX_AVERAGE_SAMPLES) {
        return false;
    }

    int64_t sum = 0;
    for (uint16_t sample = 0u; sample < sample_count; ++sample) {
        int32_t raw;
        if (!hx711_read_raw(sensor, timeout_ms, &raw)) {
            return false;
        }
        sum += raw;
    }
    *raw_average = (int32_t)(sum / sample_count);
    return true;
}

bool hx711_tare(hx711_t *sensor, uint16_t sample_count,
                uint32_t timeout_ms)
{
    int32_t average;
    if (sensor == NULL || !sensor->initialized ||
        !hx711_read_average(sensor, sample_count, timeout_ms, &average)) {
        return false;
    }
    sensor->offset = average;
    return true;
}

bool hx711_set_gain(hx711_t *sensor, hx711_gain_t gain)
{
    if (sensor == NULL || !sensor->initialized || !gain_is_valid(gain)) {
        return false;
    }
    if (sensor->gain != gain) {
        sensor->gain = gain;
        sensor->gain_change_pending = true;
    }
    return true;
}

bool hx711_set_scale(hx711_t *sensor, float counts_per_unit)
{
    if (sensor == NULL || !sensor->initialized ||
        counts_per_unit == 0.0f ||
        !(counts_per_unit >= -FLT_MAX && counts_per_unit <= FLT_MAX)) {
        return false;
    }
    sensor->counts_per_unit = counts_per_unit;
    return true;
}

bool hx711_read_units(hx711_t *sensor, uint32_t timeout_ms, float *units)
{
    int32_t raw;
    if (sensor == NULL || units == NULL || !sensor->initialized ||
        sensor->counts_per_unit == 0.0f ||
        !hx711_read_raw(sensor, timeout_ms, &raw)) {
        return false;
    }
    *units = ((float)raw - (float)sensor->offset) /
        sensor->counts_per_unit;
    return true;
}

#endif
#endif
