#include "frmewrk/bmp180.h"

#include <assert.h>
#include <string.h>

#if defined(__BMP085__) || defined(__BMP180__)

typedef struct {
    uint8_t registers[256];
    uint8_t control_command;
} bmp180_test_bus_t;

static bool fake_read(void *context, uint8_t address, uint8_t reg,
                      uint8_t *data, uint8_t length)
{
    bmp180_test_bus_t *bus = context;
    assert(address == 0x77u);
    if (reg == 0xf6u && length == 2u &&
        bus->control_command == 0x2eu) {
        data[0] = 0x6cu;
        data[1] = 0xfau;
    } else if (reg == 0xf6u && length == 3u &&
               bus->control_command == 0x34u) {
        data[0] = 0x5du;
        data[1] = 0x23u;
        data[2] = 0x00u;
    } else {
        memcpy(data, &bus->registers[reg], length);
    }
    return true;
}

static bool fake_write(void *context, uint8_t address, uint8_t reg,
                       const uint8_t *data, uint8_t length)
{
    bmp180_test_bus_t *bus = context;
    assert(address == 0x77u);
    memcpy(&bus->registers[reg], data, length);
    if (reg == 0xf4u && length == 1u) {
        bus->control_command = data[0];
    }
    return true;
}

static void set_i16_be(uint8_t *registers, uint8_t reg, int16_t value)
{
    const uint16_t raw = (uint16_t)value;
    registers[reg] = (uint8_t)(raw >> 8);
    registers[(uint8_t)(reg + 1u)] = (uint8_t)raw;
}

static void set_u16_be(uint8_t *registers, uint8_t reg, uint16_t value)
{
    registers[reg] = (uint8_t)(value >> 8);
    registers[(uint8_t)(reg + 1u)] = (uint8_t)value;
}

static void prepare_sensor(bmp180_test_bus_t *bus)
{
    bus->registers[0xd0u] = 0x55u;
    set_i16_be(bus->registers, 0xaau, 408);
    set_i16_be(bus->registers, 0xacu, -72);
    set_i16_be(bus->registers, 0xaeu, -14383);
    set_u16_be(bus->registers, 0xb0u, 32741u);
    set_u16_be(bus->registers, 0xb2u, 32757u);
    set_u16_be(bus->registers, 0xb4u, 23153u);
    set_i16_be(bus->registers, 0xb6u, 6190);
    set_i16_be(bus->registers, 0xb8u, 4);
    set_i16_be(bus->registers, 0xbau, -32768);
    set_i16_be(bus->registers, 0xbcu, -8711);
    set_i16_be(bus->registers, 0xbeu, 2868);
}

static void test_async_temperature_pressure_and_deadline_wrap(void)
{
    bmp180_test_bus_t bus = {0};
    bmp180_t sensor;
    bmp180_sample_t sample;
    prepare_sensor(&bus);

    assert(bmp180_init(&sensor, fake_read, fake_write, &bus));
    assert(bmp180_start_measurement(&sensor, 0u, UINT32_MAX - 2u));
    assert(!bmp180_start_measurement(&sensor, 0u, 0u));
    assert(bmp180_poll(&sensor, 2u, &sample) == BMP180_POLL_PENDING);
    assert(bmp180_poll(&sensor, 3u, &sample) == BMP180_POLL_PENDING);
    assert(bus.control_command == 0x34u);
    assert(bmp180_poll(&sensor, 7u, &sample) == BMP180_POLL_PENDING);
    assert(bmp180_poll(&sensor, 8u, &sample) == BMP180_POLL_READY);
    assert(sample.temperature_centi_c >= 1490);
    assert(sample.temperature_centi_c <= 1510);
    assert(sample.pressure_pa >= 69500u);
    assert(sample.pressure_pa <= 70400u);
    assert(bmp180_poll(&sensor, 9u, &sample) == BMP180_POLL_ERROR);
}

static void test_rejects_bad_id_and_oversampling(void)
{
    bmp180_test_bus_t bus = {0};
    bmp180_t sensor;
    prepare_sensor(&bus);
    bus.registers[0xd0u] = 0u;
    assert(!bmp180_init(&sensor, fake_read, fake_write, &bus));
    prepare_sensor(&bus);
    assert(bmp180_init(&sensor, fake_read, fake_write, &bus));
    assert(!bmp180_start_measurement(&sensor, 4u, 0u));
}

int main(void)
{
    test_async_temperature_pressure_and_deadline_wrap();
    test_rejects_bad_id_and_oversampling();
    return 0;
}

#endif
