#include "frmewrk/ntc.h"

#include <assert.h>

#ifdef __NTC__

typedef struct {
    uint16_t adc;
} ntc_test_bus_t;

static uint16_t fake_adc_read(void *context)
{
    return ((ntc_test_bus_t *)context)->adc;
}

int main(void)
{
    ntc_test_bus_t bus = {.adc = 2048u};
    ntc_t sensor;
    assert(ntc_init(&sensor, fake_adc_read, &bus, NTC_10K, 4096u, 3950u, 25u));
    int32_t temperature;
    assert(ntc_read_centi_c(&sensor, &temperature));
    assert(temperature >= 2480 && temperature <= 2520);

    bus.adc = 4095u;
    assert(!ntc_read_centi_c(&sensor, &temperature));
    bus.adc = 0u;
    assert(!ntc_read_centi_c(&sensor, &temperature));
    return 0;
}

#endif
