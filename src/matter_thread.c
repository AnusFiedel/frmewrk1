#include "frmewrk/matter_thread.h"

#ifdef __MATTER_THREAD__

#include <stddef.h>

static void set_state(matter_thread_t *matter,
                      matter_thread_state_t state)
{
    matter->state = state;
    if (matter->state_callback != NULL) {
        matter->state_callback(matter->context, state);
    }
}

bool matter_thread_init(matter_thread_t *matter,
                        matter_thread_start_fn start,
                        matter_thread_stop_fn stop,
                        matter_thread_commission_fn commission,
                        matter_thread_state_fn state_callback,
                        void *context)
{
    if (matter == NULL || start == NULL || stop == NULL ||
        commission == NULL) {
        return false;
    }
    *matter = (matter_thread_t) {
        .start = start,
        .stop = stop,
        .commission = commission,
        .state_callback = state_callback,
        .context = context,
        .state = MATTER_THREAD_STOPPED,
        .initialized = true
    };
    return true;
}

bool matter_thread_start(matter_thread_t *matter)
{
    if (matter == NULL || !matter->initialized) {
        return false;
    }
    set_state(matter, MATTER_THREAD_JOINING);
    if (!matter->start(matter->context)) {
        set_state(matter, MATTER_THREAD_ERROR);
        return false;
    }
    set_state(matter, MATTER_THREAD_ATTACHED);
    return true;
}

bool matter_thread_commission(matter_thread_t *matter,
                              const char *dataset)
{
    if (matter == NULL || !matter->initialized || dataset == NULL) {
        return false;
    }
    set_state(matter, MATTER_THREAD_JOINING);
    if (!matter->commission(matter->context, dataset)) {
        set_state(matter, MATTER_THREAD_ERROR);
        return false;
    }
    return true;
}

bool matter_thread_stop(matter_thread_t *matter)
{
    if (matter == NULL || !matter->initialized) {
        return false;
    }
    if (!matter->stop(matter->context)) {
        set_state(matter, MATTER_THREAD_ERROR);
        return false;
    }
    set_state(matter, MATTER_THREAD_STOPPED);
    return true;
}

matter_thread_state_t matter_thread_get_state(
    const matter_thread_t *matter)
{
    return matter == NULL ? MATTER_THREAD_ERROR : matter->state;
}

#endif
