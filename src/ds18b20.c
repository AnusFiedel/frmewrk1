#include "frmewrk/ds18b20.h"

#ifdef __DS18b20__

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

static bool reset_bus(ds18b20_bus_t *bus)
{
    const uint32_t interrupt_state = save_and_disable_interrupts();
    drive_low(bus->gpio_pin);
    busy_wait_us_32(480u);
    release_bus(bus->gpio_pin);
    busy_wait_us_32(70u);
    const bool present = gpio_get(bus->gpio_pin) == 0;
    busy_wait_us_32(410u);
    restore_interrupts(interrupt_state);
    return present;
}

static void write_bit(ds18b20_bus_t *bus, bool bit)
{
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
}

static bool read_bit(ds18b20_bus_t *bus)
{
    const uint32_t interrupt_state = save_and_disable_interrupts();
    drive_low(bus->gpio_pin);
    busy_wait_us_32(3u);
    release_bus(bus->gpio_pin);
    busy_wait_us_32(10u);
    const bool bit = gpio_get(bus->gpio_pin) != 0;
    busy_wait_us_32(53u);
    restore_interrupts(interrupt_state);
    return bit;
}

static void write_byte(ds18b20_bus_t *bus, uint8_t value)
{
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        write_bit(bus, (value & 1u) != 0u);
        value >>= 1;
    }
}

static uint8_t read_byte(ds18b20_bus_t *bus)
{
    uint8_t value = 0u;
    for (uint8_t bit = 0u; bit < 8u; ++bit) {
        if (read_bit(bus)) {
            value |= (uint8_t)(1u << bit);
        }
    }
    return value;
}

static bool search_next(ds18b20_bus_t *bus)
{
    uint8_t last_zero = 0u;
    uint8_t bit_number = 1u;
    uint8_t bit_mask = 1u;
    uint8_t rom_byte = 0u;

    if (!reset_bus(bus)) {
        return false;
    }
    write_byte(bus, ONEWIRE_SEARCH_ROM);

    while (bit_number <= 64u) {
        const bool id_bit = read_bit(bus);
        const bool complement_bit = read_bit(bus);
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
        write_bit(bus, direction);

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
    if (!reset_bus(bus)) {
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
    if (bus == NULL || bus->converting || bus->device_count == 0u ||
        !reset_bus(bus)) {
        return false;
    }

    write_byte(bus, ONEWIRE_SKIP_ROM);
    write_byte(bus, ONEWIRE_CONVERT_T);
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
        device->valid = false;
        if (!reset_bus(bus)) {
            all_valid = false;
            continue;
        }

        write_byte(bus, ONEWIRE_MATCH_ROM);
        for (uint8_t byte = 0u; byte < DS18B20_ROM_SIZE; ++byte) {
            write_byte(bus, device->rom[byte]);
        }
        write_byte(bus, ONEWIRE_READ_SCRATCHPAD);
        for (uint8_t byte = 0u; byte < sizeof(scratchpad); ++byte) {
            scratchpad[byte] = read_byte(bus);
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
