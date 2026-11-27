#ifndef FRMEWRK_SEN_METRICS_H
#define FRMEWRK_SEN_METRICS_H

#include "frmewrk/config.h"

#if defined(__SEN_AVG__) || defined(__SEN_MINMAX__)

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __SEN_AVG__

#define SEN_HISTORY_LENGTH 10u

typedef struct {
    uint32_t timestamp_ms;
    int32_t value;
} sen_sample_t;

typedef struct {
    sen_sample_t samples[SEN_HISTORY_LENGTH];
    uint8_t count;
    uint8_t next;
} sen_series_t;

typedef struct {
    uint8_t sample_count;
    int32_t average;
    int64_t trend_delta;
} sen_stats_t;

void sen_series_reset(sen_series_t *series);
bool sen_series_add(sen_series_t *series, uint32_t timestamp_ms,
                    int32_t value);
bool sen_series_get_history(const sen_series_t *series, sen_sample_t *samples,
                            size_t capacity, size_t *count);
bool sen_series_get_stats(const sen_series_t *series, sen_stats_t *stats);

#endif

#ifdef __SEN_MINMAX__

typedef enum {
    SEN_MINMAX_CLEAR = 0,
    SEN_MINMAX_LOW,
    SEN_MINMAX_HIGH
} sen_minmax_state_t;

typedef struct {
    int32_t minimum;
    int32_t maximum;
    sen_minmax_state_t state;
} sen_minmax_t;

bool sen_minmax_init(sen_minmax_t *monitor, int32_t minimum, int32_t maximum);
bool sen_minmax_update(sen_minmax_t *monitor, int32_t value,
                       sen_minmax_state_t *state);

#endif

#endif

#endif
