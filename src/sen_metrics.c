#include "frmewrk/sen_metrics.h"

#if defined(__SEN_AVG__) || defined(__SEN_MINMAX__)

#include <string.h>

#ifdef __SEN_AVG__

void sen_series_reset(sen_series_t *series)
{
    if (series != NULL) {
        memset(series, 0, sizeof(*series));
    }
}

bool sen_series_add(sen_series_t *series, uint32_t timestamp_ms,
                    int32_t value)
{
    if (series == NULL || series->count > SEN_HISTORY_LENGTH ||
        series->next >= SEN_HISTORY_LENGTH) {
        return false;
    }

    series->samples[series->next] = (sen_sample_t) {
        .timestamp_ms = timestamp_ms,
        .value = value
    };
    series->next = (uint8_t)((series->next + 1u) % SEN_HISTORY_LENGTH);
    if (series->count < SEN_HISTORY_LENGTH) {
        ++series->count;
    }
    return true;
}

bool sen_series_get_history(const sen_series_t *series, sen_sample_t *samples,
                            size_t capacity, size_t *count)
{
    if (series == NULL || count == NULL ||
        series->count > SEN_HISTORY_LENGTH ||
        series->next >= SEN_HISTORY_LENGTH ||
        capacity < series->count ||
        (series->count != 0u && samples == NULL)) {
        return false;
    }

    const uint8_t oldest = series->count == SEN_HISTORY_LENGTH
        ? series->next : 0u;
    for (uint8_t index = 0u; index < series->count; ++index) {
        samples[index] = series->samples[
            (oldest + index) % SEN_HISTORY_LENGTH];
    }
    *count = series->count;
    return true;
}

bool sen_series_get_stats(const sen_series_t *series, sen_stats_t *stats)
{
    if (series == NULL || stats == NULL || series->count == 0u ||
        series->count > SEN_HISTORY_LENGTH ||
        series->next >= SEN_HISTORY_LENGTH) {
        return false;
    }

    int64_t sum = 0;
    const uint8_t oldest = series->count == SEN_HISTORY_LENGTH
        ? series->next : 0u;
    for (uint8_t index = 0u; index < series->count; ++index) {
        sum += series->samples[(oldest + index) % SEN_HISTORY_LENGTH].value;
    }
    const uint8_t newest = (uint8_t)(
        (series->next + SEN_HISTORY_LENGTH - 1u) % SEN_HISTORY_LENGTH);
    const int64_t trend_delta =
        (int64_t)series->samples[newest].value -
        series->samples[oldest].value;

    *stats = (sen_stats_t) {
        .sample_count = series->count,
        .average = (int32_t)(sum / series->count),
        .trend_delta = trend_delta
    };
    return true;
}

#endif

#ifdef __SEN_MINMAX__

bool sen_minmax_init(sen_minmax_t *monitor, int32_t minimum, int32_t maximum)
{
    if (monitor == NULL || minimum >= maximum) {
        return false;
    }

    *monitor = (sen_minmax_t) {
        .minimum = minimum,
        .maximum = maximum,
        .state = SEN_MINMAX_CLEAR
    };
    return true;
}

bool sen_minmax_update(sen_minmax_t *monitor, int32_t value,
                       sen_minmax_state_t *state)
{
    if (monitor == NULL || state == NULL ||
        monitor->minimum >= monitor->maximum ||
        (monitor->state != SEN_MINMAX_CLEAR &&
         monitor->state != SEN_MINMAX_LOW &&
         monitor->state != SEN_MINMAX_HIGH)) {
        return false;
    }

    sen_minmax_state_t next_state = SEN_MINMAX_CLEAR;
    if (value < monitor->minimum) {
        next_state = SEN_MINMAX_LOW;
    } else if (value > monitor->maximum) {
        next_state = SEN_MINMAX_HIGH;
    }

    const bool changed = next_state != monitor->state;
    monitor->state = next_state;
    *state = next_state;
    return changed;
}

#endif

#endif
