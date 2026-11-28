#ifndef FRMEWRK_MATTER_THREAD_H
#define FRMEWRK_MATTER_THREAD_H

#include "frmewrk/config.h"

#ifdef __MATTER_THREAD__

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MATTER_THREAD_STOPPED = 0,
    MATTER_THREAD_JOINING,
    MATTER_THREAD_ATTACHED,
    MATTER_THREAD_ERROR
} matter_thread_state_t;

typedef bool (*matter_thread_start_fn)(void *context);
typedef bool (*matter_thread_stop_fn)(void *context);
typedef bool (*matter_thread_commission_fn)(void *context,
                                            const char *dataset);
typedef void (*matter_thread_state_fn)(void *context,
                                       matter_thread_state_t state);

typedef struct {
    matter_thread_start_fn start;
    matter_thread_stop_fn stop;
    matter_thread_commission_fn commission;
    matter_thread_state_fn state_callback;
    void *context;
    matter_thread_state_t state;
    bool initialized;
} matter_thread_t;

bool matter_thread_init(matter_thread_t *matter,
                        matter_thread_start_fn start,
                        matter_thread_stop_fn stop,
                        matter_thread_commission_fn commission,
                        matter_thread_state_fn state_callback,
                        void *context);
bool matter_thread_start(matter_thread_t *matter);
bool matter_thread_commission(matter_thread_t *matter,
                              const char *dataset);
bool matter_thread_stop(matter_thread_t *matter);
matter_thread_state_t matter_thread_get_state(
    const matter_thread_t *matter);

#endif

#endif
