#include "frmewrk/sen_metrics.h"

#include <assert.h>
#include <limits.h>

#ifdef __SEN_AVG__
static void test_history_and_statistics(void)
{
    sen_series_t series;
    sen_sample_t history[SEN_HISTORY_LENGTH];
    sen_stats_t stats;
    size_t count = 0u;

    sen_series_reset(&series);
    assert(!sen_series_get_stats(&series, &stats));

    for (uint32_t index = 0u; index < SEN_HISTORY_LENGTH + 2u; ++index) {
        assert(sen_series_add(&series, index * 100u, (int32_t)index));
    }
    assert(sen_series_get_history(&series, history, SEN_HISTORY_LENGTH, &count));
    assert(count == SEN_HISTORY_LENGTH);
    assert(history[0].timestamp_ms == 200u);
    assert(history[SEN_HISTORY_LENGTH - 1u].timestamp_ms == 1100u);
    assert(sen_series_get_stats(&series, &stats));
    assert(stats.sample_count == SEN_HISTORY_LENGTH);
    assert(stats.average == 6);
    assert(stats.trend_delta == 9);
    assert(!sen_series_get_history(&series, history, SEN_HISTORY_LENGTH - 1u,
                                  &count));
}
#endif

#ifdef __SEN_MINMAX__
static void test_alarm_edges(void)
{
    sen_minmax_t monitor;
    sen_minmax_state_t state;

    assert(!sen_minmax_init(&monitor, 10, 10));
    assert(sen_minmax_init(&monitor, 10, 20));
    assert(!sen_minmax_update(&monitor, 10, &state));
    assert(state == SEN_MINMAX_CLEAR);
    assert(sen_minmax_update(&monitor, 9, &state));
    assert(state == SEN_MINMAX_LOW);
    assert(!sen_minmax_update(&monitor, 8, &state));
    assert(sen_minmax_update(&monitor, 15, &state));
    assert(state == SEN_MINMAX_CLEAR);
    assert(sen_minmax_update(&monitor, 21, &state));
    assert(state == SEN_MINMAX_HIGH);
    assert(!sen_minmax_update(&monitor, INT32_MAX, &state));
}
#endif

int main(void)
{
#ifdef __SEN_AVG__
    test_history_and_statistics();
#endif
#ifdef __SEN_MINMAX__
    test_alarm_edges();
#endif
    return 0;
}
