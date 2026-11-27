#include "frmewrk/ds18b20.h"

#ifdef __DS18b20__

#ifdef __OW_PIO__
#include "frmewrk/onewire_pio.h"
#endif

#include "hardware/gpio.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

#include <stddef.h>
#include <string.h>

#define DS18B20_FAMILY_CODE 0x28u
#define ONEWIRE_SEARCH_ROM 0xf0u
#define ONEWIRE_MATCH_ROM 0x55u
#define ONEWIRE_SKIP_ROM 0xccu
#define ONEWIRE_CONVERT_T 0x44u
#define ONEWIRE_READ_SCRATCHPAD 0xbeu
#define DS18B20_CONVERSION_MS 750u

static void drive_low(uint32_t pin)
{
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, false);
}

static void release_bus(uint32_t pin)
{
    gpio_set_dir(pin, GPIO_IN);
}

static bool reset_bus(ds18b20_bus_t *bus, bool *present)
{
#ifdef __OW_PIO__
    if (bus->pio_bus != NULL) {
        return onewire_pio_reset(bus->pio_bus, present);
    }
#endif
    const uint32_t interrupt_state = save_and_disable_interrupts();
    drive_low(bus->gpio_pin);
    busy_wait_us_32(480u);
    release_bus(bus->gpio_pin);
    busy_wait_us_32(70u);
    *present = gpio_get(bus->gpio_pin) == 0;
    busy_wait_us_32(410u);
    restore_interrupts(interrupt_state);
    return true;
}

static bool write_bit(ds18b20_bus_t *bus, bool bit)
{
#ifdef __OW_PIO__
    if (bus->pio_bus != NULL) {
        return onewire_pio_write_bit(bus->pio_bus, bit);
    }
#endif
    const uint32_t interrupt_state = save_and_disable_interrupts();
    drive_low(bus->gpio_pin);
    if (bit) {
        busy_wait_us_32(6u);
        release_bus(bus->gpio_pin);
        busy_wait_us_32(64u);
    } else {
        busy_wait_us_32(60u);
        release_bus(bus->gpio_pin);
        busy_wait_us_32(10u);
    }
    restore_interrupts(interrupt_state);
    return true;
}

static bool read_bit(ds18b20_bus_t *bus, bool *value)
{
#ifdef __OW_PIO__
    if (bus->pio_bus != NULL) {
        return onewire_pio_read_bit(bus->pio_bus, value);
    }
#endif
    const uint32_t interrupt_state = save_and_disable_interrupts();
    drive_low(bus->gpio_pin);
    busy_wait_us_32(3u);
    release_bus(bus->gpio_pin);
    busy_wait_us_32(10u);
    *value = gpio_get(bus->gpio_pin) != 0;
    busy_wait_us_32(53u);
    restore_interrupts(interrupt_state);
    return true;
}

static bool write_byte(ds18b20_bus_t *bus, uint8_t value)
{
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        if (!write_bit(bus, (value & 1u) != 0u)) {
            return false;
        }
        value >>= 1;
    }
    return true;
}

static bool read_byte(ds18b20_bus_t *bus, uint8_t *value)
{
    uint8_t result = 0u;
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        bool value_bit;
        if (!read_bit(bus, &value_bit)) {
            return false;
        }
        if (value_bit) {
            result |= (uint8_t)(1u << bit);
        }
    }
    *value = result;
    return true;
}

static bool search_next(ds18b20_bus_t *bus)
{
    uint8_t last_zero = 0u;
    uint8_t bit_number = 1u;
    uint8_t bit_mask = 1u;
    uint8_t rom_byte = 0u;
    bool present;

    if (!reset_bus(bus, &present) || !present ||
        !write_byte(bus, ONEWIRE_SEARCH_ROM)) {
        return false;
    }

    while (bit_number <= 64u) {
        bool id_bit;
        bool complement_bit;
        if (!read_bit(bus, &id_bit) || !read_bit(bus, &complement_bit)) {
            return false;
        }
        bool direction;

        if (id_bit && complement_bit) {
            return false;
        }
        if (id_bit != complement_bit) {
            direction = id_bit;
        } else {
            if (bit_number < bus->last_discrepancy) {
                direction = (bus->search_rom[(bit_number - 1u) / 8u] &
                             (uint8_t)(1u << ((bit_number - 1u) % 8u))) != 0u;
            } else {
                direction = bit_number == bus->last_discrepancy;
            }
            if (!direction) {
                last_zero = bit_number;
            }
        }

        if (direction) {
            bus->search_rom[rom_byte] |= bit_mask;
        } else {
            bus->search_rom[rom_byte] &= (uint8_t)~bit_mask;
        }
        if (!write_bit(bus, direction)) {
            return false;
        }

        ++bit_number;
        bit_mask <<= 1;
        if (bit_mask == 0u) {
            ++rom_byte;
            bit_mask = 1u;
        }
    }

    bus->last_discrepancy = last_zero;
    bus->last_device = last_zero == 0u;
    return true;
}

bool ds18b20_bus_init(ds18b20_bus_t *bus, uint32_t gpio_pin,
                      uint8_t max_devices)
{
    if (bus == NULL || gpio_pin >= NUM_BANK0_GPIOS ||
        max_devices == 0u || max_devices > DS18B20_MAX_DEVICES) {
        return false;
    }

    gpio_init(gpio_pin);
    gpio_pull_up(gpio_pin);
    gpio_set_dir(gpio_pin, GPIO_IN);
    *bus = (ds18b20_bus_t) {
        .gpio_pin = gpio_pin,
        .max_devices = max_devices
    };
    return true;
}

#ifdef __OW_PIO__
bool ds18b20_bus_init_pio(ds18b20_bus_t *bus, struct onewire_pio *pio_bus,
                          uint8_t max_devices)
{
    if (bus == NULL || pio_bus == NULL || !pio_bus->initialized ||
        max_devices == 0u || max_devices > DS18B20_MAX_DEVICES) {
        return false;
    }

    *bus = (ds18b20_bus_t) {
        .gpio_pin = pio_bus->gpio_pin,
        .max_devices = max_devices,
        .pio_bus = pio_bus
    };
    return true;
}
#endif

bool ds18b20_discover(ds18b20_bus_t *bus)
{
    if (bus == NULL || bus->converting) {
        return false;
    }

    bus->device_count = 0u;
    bus->last_discrepancy = 0u;
    bus->last_device = false;
    memset(bus->search_rom, 0, sizeof(bus->search_rom));
    memset(bus->devices, 0, sizeof(bus->devices));
    bool present;
    if (!reset_bus(bus, &present)) {
        return false;
    }
    if (!present) {
        return true;
    }

    while (!bus->last_device && bus->device_count < bus->max_devices) {
        if (!search_next(bus)) {
            return false;
        }
        if (bus->search_rom[0] == DS18B20_FAMILY_CODE &&
            ds18b20_crc8(bus->search_rom, 7u) == bus->search_rom[7]) {
            ds18b20_device_t *device = &bus->devices[bus->device_count++];
            memcpy(device->rom, bus->search_rom, DS18B20_ROM_SIZE);
        }
    }
    return true;
}

bool ds18b20_start_conversion(ds18b20_bus_t *bus, uint32_t now_ms)
{
    bool present;
    if (bus == NULL || bus->converting || bus->device_count == 0u ||
        !reset_bus(bus, &present) || !present ||
        !write_byte(bus, ONEWIRE_SKIP_ROM) ||
        !write_byte(bus, ONEWIRE_CONVERT_T)) {
        return false;
    }

    bus->conversion_ready_ms = now_ms + DS18B20_CONVERSION_MS;
    bus->converting = true;
    return true;
}

static bool deadline_reached(uint32_t now_ms, uint32_t deadline_ms)
{
    return now_ms == deadline_ms ||
        (uint32_t)(now_ms - deadline_ms) < UINT32_C(0x80000000);
}

ds18b20_poll_result_t ds18b20_poll(ds18b20_bus_t *bus, uint32_t now_ms)
{
    if (bus == NULL || !bus->converting || bus->device_count == 0u) {
        return DS18B20_POLL_ERROR;
    }
    if (!deadline_reached(now_ms, bus->conversion_ready_ms)) {
        return DS18B20_POLL_PENDING;
    }

    bool all_valid = true;
    for (uint8_t index = 0u; index < bus->device_count; ++index) {
        ds18b20_device_t *device = &bus->devices[index];
        uint8_t scratchpad[9];
        bool present;
        device->valid = false;
        if (!reset_bus(bus, &present) || !present) {
            all_valid = false;
            continue;
        }

        bool transaction_ok = write_byte(bus, ONEWIRE_MATCH_ROM);
        for (uint8_t byte = 0u; byte < DS18B20_ROM_SIZE; ++byte) {
            if (!transaction_ok ||
                !write_byte(bus, device->rom[byte])) {
                transaction_ok = false;
                break;
            }
        }
        if (!transaction_ok ||
            !write_byte(bus, ONEWIRE_READ_SCRATCHPAD)) {
            all_valid = false;
            continue;
        }
        for (uint8_t byte = 0u; byte < sizeof(scratchpad); ++byte) {
            if (!read_byte(bus, &scratchpad[byte])) {
                transaction_ok = false;
                break;
            }
        }
        if (!transaction_ok) {
            all_valid = false;
            continue;
        }
        if (!ds18b20_decode_scratchpad(scratchpad,
                                       &device->temperature_milli_c)) {
            all_valid = false;
            continue;
        }
        device->valid = true;
    }

    bus->converting = false;
    return all_valid ? DS18B20_POLL_READY : DS18B20_POLL_ERROR;
}

#endif
