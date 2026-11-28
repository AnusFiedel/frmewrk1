#include "frmewrk/matter_wifi.h"

#ifdef __MATTER_WIFI__

#include <stddef.h>

bool matter_wifi_init(matter_wifi_t *matter,
                      matter_wifi_start_fn start,
                      matter_wifi_stop_fn stop,
                      matter_wifi_configure_fn configure,
                      void *context)
{
    if (matter == NULL || start == NULL || stop == NULL ||
        configure == NULL) {
        return false;
    }
    *matter = (matter_wifi_t) {
        .start = start,
        .stop = stop,
        .configure = configure,
        .context = context,
        .state = MATTER_WIFI_STOPPED,
        .initialized = true
    };
    return true;
}

bool matter_wifi_start(matter_wifi_t *matter)
{
    if (matter == NULL || !matter->initialized) {
        return false;
    }
    matter->state = MATTER_WIFI_CONNECTING;
    if (!matter->start(matter->context)) {
        matter->state = MATTER_WIFI_ERROR;
        return false;
    }
    matter->state = MATTER_WIFI_CONNECTED;
    return true;
}

bool matter_wifi_configure(matter_wifi_t *matter,
                           const char *ssid, const char *password)
{
    if (matter == NULL || !matter->initialized ||
        ssid == NULL || password == NULL) {
        return false;
    }
    matter->state = MATTER_WIFI_CONNECTING;
    if (!matter->configure(matter->context, ssid, password)) {
        matter->state = MATTER_WIFI_ERROR;
        return false;
    }
    return true;
}

bool matter_wifi_stop(matter_wifi_t *matter)
{
    if (matter == NULL || !matter->initialized) {
        return false;
    }
    if (!matter->stop(matter->context)) {
        matter->state = MATTER_WIFI_ERROR;
        return false;
    }
    matter->state = MATTER_WIFI_STOPPED;
    return true;
}

matter_wifi_state_t matter_wifi_get_state(const matter_wifi_t *matter)
{
    return matter == NULL ? MATTER_WIFI_ERROR : matter->state;
}

#endif
