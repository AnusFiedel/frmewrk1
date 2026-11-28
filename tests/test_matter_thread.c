#include "frmewrk/matter_thread.h"

#include <assert.h>

#ifdef __MATTER_THREAD__

typedef struct {
    unsigned int starts;
    unsigned int stops;
} matter_thread_test_t;

static bool fake_start(void *context)
{
    ++((matter_thread_test_t *)context)->starts;
    return true;
}

static bool fake_stop(void *context)
{
    ++((matter_thread_test_t *)context)->stops;
    return true;
}

static bool fake_commission(void *context, const char *dataset)
{
    (void)context;
    return dataset != 0;
}

int main(void)
{
    matter_thread_test_t test = {0};
    matter_thread_t matter;
    assert(matter_thread_init(&matter, fake_start, fake_stop,
                              fake_commission, 0, &test));
    assert(matter_thread_start(&matter));
    assert(matter_thread_get_state(&matter) == MATTER_THREAD_ATTACHED);
    assert(matter_thread_commission(&matter, "thread-dataset"));
    assert(matter_thread_stop(&matter));
    assert(matter_thread_get_state(&matter) == MATTER_THREAD_STOPPED);
    assert(test.starts == 1u && test.stops == 1u);
    return 0;
}

#endif
