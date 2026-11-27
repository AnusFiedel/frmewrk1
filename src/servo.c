#include "frmewrk/servo.h"

#ifdef __SERVO__

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"

#include <stddef.h>

#define SERVO_PWM_FREQUENCY_HZ 50u
#define SERVO_PWM_WRAP UINT16_MAX
#define SERVO_PWM_PERIOD_US 20000u
#define SERVO_MIN_SUPPORTED_PULSE_US 400u
#define SERVO_MAX_SUPPORTED_PULSE_US 2600u

static uint8_t slice_channels[NUM_PWM_SLICES];

bool servo_init(servo_t *servo, uint8_t gpio_pin,
                uint16_t minimum_pulse_us, uint16_t maximum_pulse_us)
{
    if (servo == NULL || !gpio_is_valid(gpio_pin) ||
        minimum_pulse_us < SERVO_MIN_SUPPORTED_PULSE_US ||
        maximum_pulse_us > SERVO_MAX_SUPPORTED_PULSE_US ||
        minimum_pulse_us >= maximum_pulse_us) {
        return false;
    }

    const uint32_t system_clock_hz = clock_get_hz(clk_sys);
    if (system_clock_hz == 0u) {
        return false;
    }

    const uint slice = pwm_gpio_to_slice_num(gpio_pin);
    const uint channel = pwm_gpio_to_channel(gpio_pin);
    const uint8_t channel_mask = (uint8_t)(1u << channel);
    if ((slice_channels[slice] & channel_mask) != 0u) {
        return false;
    }

    const float divider = (float)system_clock_hz /
        ((float)SERVO_PWM_FREQUENCY_HZ * ((float)SERVO_PWM_WRAP + 1.0f));
    if (divider < 1.0f || divider > 255.0f) {
        return false;
    }

    gpio_set_function(gpio_pin, GPIO_FUNC_PWM);
    if (slice_channels[slice] == 0u) {
        pwm_config config = pwm_get_default_config();
        pwm_config_set_clkdiv(&config, divider);
        pwm_config_set_wrap(&config, SERVO_PWM_WRAP);
        (void)pwm_init(slice, &config, true);
    }
    slice_channels[slice] |= channel_mask;

    *servo = (servo_t) {
        .gpio_pin = gpio_pin,
        .pwm_slice = (uint8_t)slice,
        .pwm_channel = (uint8_t)channel,
        .minimum_pulse_us = minimum_pulse_us,
        .maximum_pulse_us = maximum_pulse_us,
        .initialized = true
    };
    return servo_set_pulse_us(servo, minimum_pulse_us);
}

bool servo_set_pulse_us(servo_t *servo, uint16_t pulse_us)
{
    if (servo == NULL || !servo->initialized ||
        pulse_us < servo->minimum_pulse_us ||
        pulse_us > servo->maximum_pulse_us) {
        return false;
    }

    const uint32_t level =
        ((uint32_t)pulse_us * (SERVO_PWM_WRAP + 1u) +
         SERVO_PWM_PERIOD_US / 2u) / SERVO_PWM_PERIOD_US;
    pwm_set_gpio_level(servo->gpio_pin, (uint16_t)level);
    return true;
}

bool servo_set_angle(servo_t *servo, uint16_t angle_degrees)
{
    if (servo == NULL || !servo->initialized || angle_degrees > 180u) {
        return false;
    }

    const uint32_t pulse_range =
        servo->maximum_pulse_us - servo->minimum_pulse_us;
    const uint16_t pulse_us = (uint16_t)(
        servo->minimum_pulse_us +
        (pulse_range * angle_degrees + 90u) / 180u);
    return servo_set_pulse_us(servo, pulse_us);
}

void servo_deinit(servo_t *servo)
{
    if (servo == NULL || !servo->initialized) {
        return;
    }

    const uint8_t channel_mask =
        (uint8_t)(1u << servo->pwm_channel);
    pwm_set_gpio_level(servo->gpio_pin, 0u);
    gpio_set_function(servo->gpio_pin, GPIO_FUNC_SIO);
    gpio_set_dir(servo->gpio_pin, GPIO_OUT);
    gpio_put(servo->gpio_pin, 0u);
    slice_channels[servo->pwm_slice] &= (uint8_t)~channel_mask;
    if (slice_channels[servo->pwm_slice] == 0u) {
        pwm_set_enabled(servo->pwm_slice, false);
    }
    servo->initialized = false;
}

#endif
