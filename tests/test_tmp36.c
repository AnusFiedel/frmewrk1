#include "frmewrk/tmp36.h"

#include <assert.h>

#ifdef __TMP36__

typedef struct {
    uint16_t adc;
} tmp36_test_bus_t;

static uint16_t fake_adc_read(void *context)
{
    return ((tmp36_test_bus_t *)context)->adc;
}

int main(void)
{
    tmp36_test_bus_t bus = {.adc = 512u};
    tmp36_t sensor;
    assert(tmp36_init(&sensor, fake_adc_read, &bus, 3300u, 4095u));
    int32_t temperature;
    assert(tmp36_read_centi_c(&sensor, &temperature));
    assert(temperature > -100 && temperature < 500);

    bus.adc = 2048u;
    assert(tmp36_read_centi_c(&sensor, &temperature));
    assert(temperature >= 11480 && temperature <= 11500);

    bus.adc = 4096u;
    assert(!tmp36_read_centi_c(&sensor, &temperature));
    return 0;
}

#endif
