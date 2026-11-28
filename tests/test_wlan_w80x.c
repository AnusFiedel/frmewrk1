#include "frmewrk/wlan_w80x.h"

#include <assert.h>
#include <string.h>

#ifdef __WLAN_W80x__

typedef struct {
    unsigned int calls;
} wlan_w80x_test_t;

static bool fake_execute(void *context, const char *command,
                         char *response, uint16_t capacity)
{
    wlan_w80x_test_t *test = context;
    ++test->calls;
    assert(command != NULL);
    assert(response != NULL);
    assert(capacity >= 16u);
    (void)command;
    strcpy(response, "OK");
    return true;
}

int main(void)
{
    wlan_w80x_test_t test = {0};
    wlan_w80x_t wlan;
    assert(wlan_w80x_init(&wlan, fake_execute, &test));
    assert(wlan_w80x_connect(&wlan, "ssid", "password", 1000u));
    assert(wlan_w80x_is_connected(&wlan));
    assert(wlan_w80x_deinit(&wlan));
    assert(!wlan_w80x_is_connected(&wlan));
    assert(test.calls == 3u);
    return 0;
}

#endif
