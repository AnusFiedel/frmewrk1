#include "frmewrk/bmp280.h"

#include <assert.h>
#include <string.h>

#if defined(__BMP280__) || defined(__BME280__)

typedef struct {
    uint8_t registers[256];
    unsigned int writes;
} bmp_test_bus_t;

static bool fake_read(void *context, uint8_t address, uint8_t reg,
                      uint8_t *data, uint8_t length)
{
    bmp_test_bus_t *bus = context;
    assert(address == 0x76u || address == 0x77u);
    memcpy(data, &bus->registers[reg], length);
    return true;
}

static bool fake_write(void *context, uint8_t address, uint8_t reg,
                       const uint8_t *data, uint8_t length)
{
    bmp_test_bus_t *bus = context;
    assert(address == 0x76u || address == 0x77u);
    memcpy(&bus->registers[reg], data, length);
    ++bus->writes;
    return true;
}

static void set_u16_le(uint8_t *registers, uint8_t reg, uint16_t value)
{
    registers[reg] = (uint8_t)value;
    registers[(uint8_t)(reg + 1u)] = (uint8_t)(value >> 8);
}

static void set_i16_le(uint8_t *registers, uint8_t reg, int16_t value)
{
    set_u16_le(registers, reg, (uint16_t)value);
}

static void prepare_calibration(bmp_test_bus_t *bus, uint8_t chip_id)
{
    bus->registers[0xd0u] = chip_id;
    set_u16_le(bus->registers, 0x88u, 27504u);
    set_i16_le(bus->registers, 0x8au, 26435);
    set_i16_le(bus->registers, 0x8cu, -1000);
    set_u16_le(bus->registers, 0x8eu, 36477u);
    set_i16_le(bus->registers, 0x90u, -10685);
    set_i16_le(bus->registers, 0x92u, 3024);
    set_i16_le(bus->registers, 0x94u, 2855);
    set_i16_le(bus->registers, 0x96u, 140);
    set_i16_le(bus->registers, 0x98u, -7);
    set_i16_le(bus->registers, 0x9au, 15500);
    set_i16_le(bus->registers, 0x9cu, -14600);
    set_i16_le(bus->registers, 0x9eu, 6000);
    bus->registers[0xa1u] = 75u;
    set_i16_le(bus->registers, 0xe1u, 362);
    bus->registers[0xe3u] = 0u;
    bus->registers[0xe4u] = 0x10u;
    bus->registers[0xe5u] = 0x2eu;
    bus->registers[0xe6u] = 0x03u;
    bus->registers[0xe7u] = 30u;

    bus->registers[0xf7u] = 0x65u;
    bus->registers[0xf8u] = 0x5au;
    bus->registers[0xf9u] = 0xc0u;
    bus->registers[0xfau] = 0x7eu;
    bus->registers[0xfbu] = 0xefu;
    bus->registers[0xfcu] = 0x00u;
    bus->registers[0xfdu] = 0x80u;
    bus->registers[0xfeu] = 0x00u;
}

static void test_bmp280_compensation(void)
{
#ifdef __BMP280__
    bmp_test_bus_t bus = {0};
    bmp280_t sensor;
    bmp280_sample_t sample;
    prepare_calibration(&bus, 0x58u);

    assert(bmp280_init(&sensor, 0x76u, fake_read, fake_write, &bus));
    assert(sensor.model == BMP280_MODEL_BMP280);
    assert(bus.registers[0xf4u] == 0x27u);
    assert(bmp280_read_sample(&sensor, &sample));
    assert(sample.temperature_centi_c >= 2500);
    assert(sample.temperature_centi_c <= 2515);
    assert(sample.pressure_pa >= 100000u);
    assert(sample.pressure_pa <= 101000u);
    assert(sample.humidity_percent_x100 == 0u);
#endif
}

static void test_bme280_humidity_and_busy_state(void)
{
#ifdef __BME280__
    bmp_test_bus_t bus = {0};
    bmp280_t sensor;
    bmp280_sample_t sample;
    prepare_calibration(&bus, 0x60u);

    assert(bmp280_init(&sensor, 0x77u, fake_read, fake_write, &bus));
    assert(sensor.model == BMP280_MODEL_BME280);
    assert(bus.registers[0xf2u] == 1u);
    assert(bus.registers[0xf4u] == 0x27u);
    assert(bmp280_read_sample(&sensor, &sample));
    assert(sample.humidity_percent_x100 <= 10000u);

    bus.registers[0xf3u] = 0x08u;
    assert(!bmp280_read_sample(&sensor, &sample));
#endif
}

static void test_rejects_bad_address_and_chip_id(void)
{
    bmp_test_bus_t bus = {0};
    bmp280_t sensor;
    prepare_calibration(&bus, 0u);

    assert(!bmp280_init(&sensor, 0x75u, fake_read, fake_write, &bus));
    assert(!bmp280_init(&sensor, 0x76u, fake_read, fake_write, &bus));
}

int main(void)
{
    test_bmp280_compensation();
    test_bme280_humidity_and_busy_state();
    test_rejects_bad_address_and_chip_id();
    return 0;
}

#endif
