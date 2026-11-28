#include "frmewrk/rl136.h"

#ifdef __RL136__

#include <stddef.h>

#ifdef __PICO__
#include "hardware/gpio.h"

static bool pico_rl136_read(void *context)
{
    return gpio_get((uint)(uintptr_t)context) != 0u;
}
#endif

bool rl136_init(rl136_t *sensor, rl136_pin_read_fn read, void *context,
                bool active_low)
{
    if (sensor == NULL || read == NULL) {
        return false;
    }
    *sensor = (rl136_t) {
        .read = read,
        .context = context,
        .active_low = active_low,
        .initialized = true
    };
    return true;
}

bool rl136_read_level(rl136_t *sensor, bool *flood_detected)
{
    if (sensor == NULL || !sensor->initialized || flood_detected == NULL) {
        return false;
    }
    const bool pin = sensor->read(sensor->context);
    *flood_detected = sensor->active_low ? !pin : pin;
    return true;
}

#ifdef __PICO__
bool rl136_init_gpio(rl136_t *sensor, uint8_t gpio_pin, bool active_low)
{
    if (sensor == NULL || gpio_pin >= NUM_BANK0_GPIOS) {
        return false;
    }
    gpio_init(gpio_pin);
    gpio_set_dir(gpio_pin, GPIO_IN);
    gpio_pull_up(gpio_pin);
    return rl136_init(sensor, pico_rl136_read,
                      (void *)(uintptr_t)gpio_pin, active_low);
}
#endif

#endif
