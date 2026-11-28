#ifndef FRMEWRK_HOST_SERIAL_H
#define FRMEWRK_HOST_SERIAL_H

#include "frmewrk/config.h"
#include "frmewrk/frame.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    intptr_t handle;
    char path[256];
    uint32_t baud_rate;
    bool initialized;
} host_serial_t;

bool host_serial_open(host_serial_t *serial, const char *device,
                      uint32_t baud_rate);
bool host_serial_close(host_serial_t *serial);
bool host_serial_write(host_serial_t *serial, const uint8_t *data,
                       size_t length);
bool host_serial_read(host_serial_t *serial, uint8_t *data,
                      size_t capacity, size_t *length,
                      uint32_t timeout_ms);
bool host_serial_write_frame(host_serial_t *serial, const frame_t *frame);
bool host_serial_read_frame(host_serial_t *serial, frame_t *frame,
                            uint32_t timeout_ms);

#endif
