#ifndef FRMEWRK_DS18B20_H
#define FRMEWRK_DS18B20_H

#include "frmewrk/config.h"

#ifdef __DS18b20__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __OW_PIO__
struct onewire_pio;
#endif

#define DS18B20_MAX_DEVICES 8u
#define DS18B20_ROM_SIZE 8u

typedef enum {
    DS18B20_POLL_ERROR = -1,
    DS18B20_POLL_PENDING = 0,
    DS18B20_POLL_READY = 1
} ds18b20_poll_result_t;

typedef struct {
    uint8_t rom[DS18B20_ROM_SIZE];
    int32_t temperature_milli_c;
    bool valid;
} ds18b20_device_t;

typedef struct {
    uint32_t gpio_pin;
    uint32_t conversion_ready_ms;
    uint8_t max_devices;
    uint8_t device_count;
    uint8_t last_discrepancy;
    bool last_device;
    bool converting;
#ifdef __OW_PIO__
    struct onewire_pio *pio_bus;
#endif
    uint8_t search_rom[DS18B20_ROM_SIZE];
    ds18b20_device_t devices[DS18B20_MAX_DEVICES];
} ds18b20_bus_t;

bool ds18b20_bus_init(ds18b20_bus_t *bus, uint32_t gpio_pin,
                      uint8_t max_devices);
#ifdef __OW_PIO__
bool ds18b20_bus_init_pio(ds18b20_bus_t *bus, struct onewire_pio *pio_bus,
                          uint8_t max_devices);
#endif
bool ds18b20_discover(ds18b20_bus_t *bus);
bool ds18b20_start_conversion(ds18b20_bus_t *bus, uint32_t now_ms);
ds18b20_poll_result_t ds18b20_poll(ds18b20_bus_t *bus, uint32_t now_ms);

uint8_t ds18b20_crc8(const uint8_t *data, size_t length);
bool ds18b20_decode_scratchpad(const uint8_t scratchpad[9],
                               int32_t *temperature_milli_c);

#endif

#endif
