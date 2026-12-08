#include "aggregator.h"

void aggregator_close(aggregator_t *agg, const clock_time_t *now) {
    if (!agg) {
        return;
    }

    logger_finalize(&agg->secondly_log, now);
    logger_finalize(&agg->hourly_log, now);
    logger_finalize(&agg->daily_log, now);
}