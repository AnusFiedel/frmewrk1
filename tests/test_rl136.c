#include "frmewrk/rl136.h"

#include <assert.h>

#ifdef __RL136__

typedef struct {
    bool pin;
} rl136_test_bus_t;

static bool fake_read(void *context)
{
    return ((rl136_test_bus_t *)context)->pin;
}

int main(void)
{
    rl136_test_bus_t bus = {.pin = false};
    rl136_t sensor;
    assert(rl136_init(&sensor, fake_read, &bus, true));
    bool detected;
    assert(rl136_read_level(&sensor, &detected));
    assert(detected);
    bus.pin = true;
    assert(rl136_read_level(&sensor, &detected));
    assert(!detected);
    return 0;
}

#endif
