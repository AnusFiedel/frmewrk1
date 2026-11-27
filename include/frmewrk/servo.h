#ifndef FRMEWRK_SERVO_H
#define FRMEWRK_SERVO_H

#include "frmewrk/config.h"

#ifdef __SERVO__

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t gpio_pin;
    uint8_t pwm_slice;
    uint8_t pwm_channel;
    uint16_t minimum_pulse_us;
    uint16_t maximum_pulse_us;
    bool initialized;
} servo_t;

bool servo_init(servo_t *servo, uint8_t gpio_pin,
                uint16_t minimum_pulse_us, uint16_t maximum_pulse_us);
bool servo_set_pulse_us(servo_t *servo, uint16_t pulse_us);
bool servo_set_angle(servo_t *servo, uint16_t angle_degrees);
void servo_deinit(servo_t *servo);

#endif

#endif
