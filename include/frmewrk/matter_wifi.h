#ifndef FRMEWRK_MATTER_WIFI_H
#define FRMEWRK_MATTER_WIFI_H

#include "frmewrk/config.h"

#ifdef __MATTER_WIFI__

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MATTER_WIFI_STOPPED = 0,
    MATTER_WIFI_CONNECTING,
    MATTER_WIFI_CONNECTED,
    MATTER_WIFI_ERROR
} matter_wifi_state_t;

typedef bool (*matter_wifi_start_fn)(void *context);
typedef bool (*matter_wifi_stop_fn)(void *context);
typedef bool (*matter_wifi_configure_fn)(
    void *context, const char *ssid, const char *password);

typedef struct {
    matter_wifi_start_fn start;
    matter_wifi_stop_fn stop;
    matter_wifi_configure_fn configure;
    void *context;
    matter_wifi_state_t state;
    bool initialized;
} matter_wifi_t;

bool matter_wifi_init(matter_wifi_t *matter,
                      matter_wifi_start_fn start,
                      matter_wifi_stop_fn stop,
                      matter_wifi_configure_fn configure,
                      void *context);
bool matter_wifi_start(matter_wifi_t *matter);
bool matter_wifi_configure(matter_wifi_t *matter,
                           const char *ssid, const char *password);
bool matter_wifi_stop(matter_wifi_t *matter);
matter_wifi_state_t matter_wifi_get_state(const matter_wifi_t *matter);

#endif

#endif
