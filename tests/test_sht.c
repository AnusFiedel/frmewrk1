#include "frmewrk/sht.h"

#include <assert.h>
#include <stdint.h>

#ifdef __SHT__

typedef struct {
    uint8_t temp_data[3];
    uint8_t humidity_data[3];
    uint8_t sht3_data[6];
    unsigned int reads;
    unsigned int writes;
} sht_test_bus_t;

static uint8_t crc8(const uint8_t *data, uint8_t length)
{
    uint8_t crc = 0xffu;
    for (uint8_t i = 0u; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 0x80u) != 0u
                ? (uint8_t)((crc << 1) ^ 0x31u)
                : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

static bool fake_read(void *context, uint8_t address, uint8_t *data,
                      uint8_t length)
{
    sht_test_bus_t *bus = context;
    assert(address == SHT2X_ADDRESS ||
           address == SHT3X_ADDRESS_LOW ||
           address == SHT3X_ADDRESS_HIGH);
    if (length == 6u) {
        for (uint8_t i = 0u; i < length; ++i) {
            data[i] = bus->sht3_data[i];
        }
    } else if (bus->reads++ == 0u) {
        for (uint8_t i = 0u; i < length; ++i) {
            data[i] = bus->temp_data[i];
        }
    } else {
        for (uint8_t i = 0u; i < length; ++i) {
            data[i] = bus->humidity_data[i];
        }
    }
    return true;
}

static bool fake_write(void *context, uint8_t address, const uint8_t *data,
                       uint8_t length)
{
    sht_test_bus_t *bus = context;
    assert(address == SHT2X_ADDRESS ||
           address == SHT3X_ADDRESS_LOW ||
           address == SHT3X_ADDRESS_HIGH);
    assert(data != 0);
    assert(length == 1u || length == 2u);
    ++bus->writes;
    return true;
}

static void prepare_sht2x(sht_test_bus_t *bus)
{
    bus->temp_data[0] = 0x27u;
    bus->temp_data[1] = 0x10u;
    bus->temp_data[2] = crc8(bus->temp_data, 2u);
    bus->humidity_data[0] = 0x75u;
    bus->humidity_data[1] = 0x30u;
    bus->humidity_data[2] = crc8(bus->humidity_data, 2u);
}

static void prepare_sht3x(sht_test_bus_t *bus)
{
    bus->sht3_data[0] = 0x27u;
    bus->sht3_data[1] = 0x10u;
    bus->sht3_data[2] = crc8(bus->sht3_data, 2u);
    bus->sht3_data[3] = 0x75u;
    bus->sht3_data[4] = 0x30u;
    bus->sht3_data[5] = crc8(&bus->sht3_data[3], 2u);
}

int main(void)
{
    sht_test_bus_t bus = {0};
    prepare_sht2x(&bus);
    prepare_sht3x(&bus);

    sht_t sensor;
    assert(sht_init(&sensor, SHT_MODEL_20, SHT2X_ADDRESS,
                    fake_read, fake_write, &bus));
    assert(sht_start_measurement(&sensor, 100u));
    sht_sample_t sample;
    assert(sht_poll(&sensor, 184u, &sample) == SHT_POLL_PENDING);
    assert(sht_poll(&sensor, 185u, &sample) == SHT_POLL_PENDING);
    assert(sht_poll(&sensor, 213u, &sample) == SHT_POLL_PENDING);
    assert(sht_poll(&sensor, 214u, &sample) == SHT_POLL_READY);
    assert(sample.temperature_centi_c == -2003);
    assert(sample.humidity_percent_x100 == 5662u);

    bus.reads = 0u;
    assert(sht_init(&sensor, SHT_MODEL_30, SHT3X_ADDRESS_LOW,
                    fake_read, fake_write, &bus));
    assert(sht_start_measurement(&sensor, 500u));
    assert(sht_poll(&sensor, 514u, &sample) == SHT_POLL_PENDING);
    assert(sht_poll(&sensor, 515u, &sample) == SHT_POLL_READY);

    assert(sht_start_measurement(&sensor, 600u));
    assert(sht_poll(&sensor, 615u, &sample) == SHT_POLL_READY);
    assert(sample.temperature_centi_c == -2003);
    assert(sample.humidity_percent_x100 == 5662u);

    assert(!sht_init(&sensor, SHT_MODEL_30, SHT2X_ADDRESS,
                     fake_read, fake_write, &bus));
    return 0;
}

#endif
