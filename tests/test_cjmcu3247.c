#include "frmewrk/cjmcu3247.h"

#include <assert.h>

#ifdef __CJMCU3247__

typedef struct {
    uint16_t adc;
} cjmcu3247_test_bus_t;

static uint16_t fake_adc_read(void *context)
{
    return ((cjmcu3247_test_bus_t *)context)->adc;
}

int main(void)
{
    cjmcu3247_test_bus_t bus = {.adc = 2048u};
    cjmcu3247_t sensor;
    assert(cjmcu3247_init(&sensor, fake_adc_read, &bus,
                          3300u, 4095u, 165000u));
    uint32_t microamp;
    assert(cjmcu3247_read_microamp(&sensor, &microamp));
    assert(microamp >= 9900u && microamp <= 10100u);

    bus.adc = 4095u;
    assert(cjmcu3247_read_microamp(&sensor, &microamp));
    assert(microamp >= 19900u && microamp <= 20100u);

    bus.adc = 4096u;
    assert(!cjmcu3247_read_microamp(&sensor, &microamp));
    assert(!cjmcu3247_init(&sensor, fake_adc_read, &bus,
                           0u, 4095u, 165u));
    return 0;
}

#endif
