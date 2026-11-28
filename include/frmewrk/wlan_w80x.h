#ifndef FRMEWRK_WLAN_W80X_H
#define FRMEWRK_WLAN_W80X_H

#include "frmewrk/config.h"

#ifdef __WLAN_W80x__

#include <stdbool.h>
#include <stdint.h>

typedef bool (*wlan_w80x_command_fn)(void *context, const char *command,
                                     char *response, uint16_t capacity);

typedef struct {
    wlan_w80x_command_fn execute;
    void *context;
    bool initialized;
    bool connected;
} wlan_w80x_t;

bool wlan_w80x_init(wlan_w80x_t *wlan, wlan_w80x_command_fn execute,
                    void *context);
bool wlan_w80x_connect(wlan_w80x_t *wlan, const char *ssid,
                       const char *password, uint32_t timeout_ms);
bool wlan_w80x_is_connected(const wlan_w80x_t *wlan);
void wlan_w80x_set_connected(wlan_w80x_t *wlan, bool connected);
bool wlan_w80x_deinit(wlan_w80x_t *wlan);

#endif

#endif
