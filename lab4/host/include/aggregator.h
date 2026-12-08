#ifndef LAB4_AGGREGATOR_H
#define LAB4_AGGREGATOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "clock.h"
#include "logger.h"

typedef struct {
    logger_t secondly_log;
    logger_t hourly_log;
    logger_t daily_log;

    bool has_hour_bucket;
    int64_t cur_hour_id;
    clock_time_t cur_hour_ts;
    double hour_sum;
    size_t hour_count;

    bool has_day_bucket;
    int64_t cur_day_id;
    clock_time_t cur_day_ts;
    double day_sum;
    size_t day_count;

    int64_t demo_hour_sec;
    int64_t demo_day_sec;
} aggregator_t;

bool aggregator_init(
    aggregator_t *agg,
    const char *log_dir,
    int64_t demo_hour_sec,
    int64_t demo_day_sec
);
bool aggregator_push(aggregator_t *agg, const clock_time_t *ts, double temp_c);
void aggregator_close(aggregator_t *agg, const clock_time_t *now);

#endif // LAB4_AGGREGATOR_H