#ifndef FRMEWRK_STEPPER_H
#define FRMEWRK_STEPPER_H

#include "frmewrk/config.h"

#if defined(__A4988__) || defined(__DRV8825__)

#include <stdbool.h>
#include <stdint.h>

#define STEPPER_NO_PIN 0xffu
#define STEPPER_MIN_STEP_PERIOD_US 6u

typedef enum {
    STEPPER_MICROSTEP_FULL = 1,
    STEPPER_MICROSTEP_HALF = 2,
    STEPPER_MICROSTEP_QUARTER = 4,
    STEPPER_MICROSTEP_EIGHTH = 8,
    STEPPER_MICROSTEP_SIXTEENTH = 16,
    STEPPER_MICROSTEP_THIRTY_SECOND = 32
} stepper_microstep_t;

typedef struct {
    uint8_t step_pin;
    uint8_t direction_pin;
    uint8_t enable_pin;
    uint8_t mode_pins[3];
    bool direction_positive_high;
    bool enable_active_low;
} stepper_pins_t;

typedef enum {
    STEPPER_DRIVER_A4988,
    STEPPER_DRIVER_DRV8825
} stepper_driver_t;

typedef struct {
    stepper_pins_t pins;
    stepper_driver_t driver;
    stepper_microstep_t microstep;
    bool enabled;
    bool moving;
    bool initialized;
} stepper_t;

#ifdef __A4988__
bool stepper_a4988_init(stepper_t *motor, const stepper_pins_t *pins);
#endif

#ifdef __DRV8825__
bool stepper_drv8825_init(stepper_t *motor, const stepper_pins_t *pins);
#endif

bool stepper_set_microstep(stepper_t *motor, stepper_microstep_t microstep);
bool stepper_enable(stepper_t *motor);
bool stepper_disable(stepper_t *motor);
bool stepper_move_steps(stepper_t *motor, int32_t steps,
                        uint32_t step_period_us);

#endif

#endif
