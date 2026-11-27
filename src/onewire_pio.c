#include "frmewrk/onewire_pio.h"

#ifdef __OW_PIO__

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "onewire_pio.pio.h"

static bool is_valid_pio(PIO pio)
{
    return pio == pio0 || pio == pio1;
}

bool onewire_pio_init(onewire_pio_t *bus, PIO pio, uint8_t state_machine,
                      uint8_t gpio_pin)
{
    if (bus == NULL || !is_valid_pio(pio) ||
        state_machine >= NUM_PIO_STATE_MACHINES ||
        gpio_pin >= NUM_BANK0_GPIOS ||
        pio_sm_is_claimed(pio, state_machine) ||
        !pio_can_add_program(pio, &onewire_pio_program)) {
        return false;
    }

    const uint offset = pio_add_program(pio, &onewire_pio_program);
    pio_claim_sm(pio, state_machine);
    gpio_pull_up(gpio_pin);
    pio_gpio_init(pio, gpio_pin);

    pio_sm_config config =
        onewire_pio_program_get_default_config(offset);
    sm_config_set_set_pins(&config, gpio_pin, 1u);
    sm_config_set_in_pins(&config, gpio_pin);
    sm_config_set_out_shift(&config, false, false, 32u);
    sm_config_set_in_shift(&config, false, false, 32u);
    sm_config_set_clkdiv(
        &config, (float)clock_get_hz(clk_sys) / 1000000.0f);

    pio_sm_init(pio, state_machine, offset, &config);
    pio_sm_set_pins_with_mask(pio, state_machine, 0u, 1u << gpio_pin);
    pio_sm_set_consecutive_pindirs(pio, state_machine, gpio_pin, 1u, false);
    pio_sm_clear_fifos(pio, state_machine);
    pio_sm_set_enabled(pio, state_machine, true);

    *bus = (onewire_pio_t) {
        .pio = pio,
        .offset = offset,
        .state_machine = state_machine,
        .gpio_pin = gpio_pin,
        .initialized = true
    };
    return true;
}

bool onewire_pio_init_default(onewire_pio_t *bus)
{
    PIO pio = APP_OW_PIO_INDEX == 0u ? pio0 : pio1;
    return onewire_pio_init(bus, pio, APP_OW_PIO_STATE_MACHINE,
                            APP_OW_PIO_GPIO);
}

void onewire_pio_deinit(onewire_pio_t *bus)
{
    if (bus == NULL || !bus->initialized) {
        return;
    }

    pio_sm_set_enabled(bus->pio, bus->state_machine, false);
    pio_sm_clear_fifos(bus->pio, bus->state_machine);
    pio_remove_program(bus->pio, &onewire_pio_program, bus->offset);
    pio_sm_unclaim(bus->pio, bus->state_machine);
    bus->initialized = false;
}

static bool send_command(onewire_pio_t *bus, uint32_t command,
                         uint32_t *result)
{
    if (bus == NULL || !bus->initialized) {
        return false;
    }

    pio_sm_put_blocking(bus->pio, bus->state_machine, command);
    const uint32_t response =
        pio_sm_get_blocking(bus->pio, bus->state_machine);
    if (result != NULL) {
        *result = response;
    }
    return true;
}

bool onewire_pio_reset(onewire_pio_t *bus, bool *presence_detected)
{
    uint32_t response;
    if (presence_detected == NULL ||
        !send_command(bus, 0u, &response)) {
        return false;
    }
    *presence_detected = (response & 1u) == 0u;
    return true;
}

bool onewire_pio_write_bit(onewire_pio_t *bus, bool value)
{
    const uint32_t command = 0x40000000u |
        (value ? 0x20000000u : 0u);
    return send_command(bus, command, NULL);
}

bool onewire_pio_read_bit(onewire_pio_t *bus, bool *value)
{
    uint32_t response;
    if (value == NULL ||
        !send_command(bus, 0x80000000u, &response)) {
        return false;
    }
    *value = (response & 1u) != 0u;
    return true;
}

bool onewire_pio_write_byte(onewire_pio_t *bus, uint8_t value)
{
    if (bus == NULL || !bus->initialized) {
        return false;
    }
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        if (!onewire_pio_write_bit(bus, ((value >> bit) & 1u) != 0u)) {
            return false;
        }
    }
    return true;
}

bool onewire_pio_read_byte(onewire_pio_t *bus, uint8_t *value)
{
    if (bus == NULL || !bus->initialized || value == NULL) {
        return false;
    }

    uint8_t result = 0u;
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        bool value_bit;
        if (!onewire_pio_read_bit(bus, &value_bit)) {
            return false;
        }
        if (value_bit) {
            result |= (uint8_t)(1u << bit);
        }
    }
    *value = result;
    return true;
}

#endif
