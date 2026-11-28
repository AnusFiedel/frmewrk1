#include "frmewrk/matter_wifi.h"

#include <assert.h>

#ifdef __MATTER_WIFI__

typedef struct {
    unsigned int starts;
    unsigned int stops;
} matter_wifi_test_t;

static bool fake_start(void *context)
{
    ++((matter_wifi_test_t *)context)->starts;
    return true;
}

static bool fake_stop(void *context)
{
    ++((matter_wifi_test_t *)context)->stops;
    return true;
}

static bool fake_configure(void *context, const char *ssid,
                           const char *password)
{
    (void)context;
    return ssid != 0 && password != 0;
}

int main(void)
{
    matter_wifi_test_t test = {0};
    matter_wifi_t matter;
    assert(matter_wifi_init(&matter, fake_start, fake_stop,
                            fake_configure, &test));
    assert(matter_wifi_start(&matter));
    assert(matter_wifi_get_state(&matter) == MATTER_WIFI_CONNECTED);
    assert(matter_wifi_configure(&matter, "ssid", "password"));
    assert(matter_wifi_stop(&matter));
    assert(matter_wifi_get_state(&matter) == MATTER_WIFI_STOPPED);
    assert(test.starts == 1u && test.stops == 1u);
    return 0;
}

#endif
