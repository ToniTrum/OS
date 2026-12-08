#include "aggregator.h"

static int64_t calc_hour_id(const aggregator_t *agg, const clock_time_t *ts) {
    if (agg->demo_hour_sec > 0) {
        return ts->epoch_sec / agg->demo_hour_sec;
    }
    return (int64_t)ts->year * 1000000LL +
           (int64_t)ts->month * 10000LL +
           (int64_t)ts->day * 100LL +
           (int64_t)ts->hour;
}

static int64_t calc_day_id(const aggregator_t *agg, const clock_time_t *ts) {
    if (agg->demo_day_sec > 0) {
        return ts->epoch_sec / agg->demo_day_sec;
    }
    return (int64_t)ts->year * 10000LL +
           (int64_t)ts->month * 100LL +
           (int64_t)ts->day;
}

static clock_time_t make_hour_stamp(const aggregator_t *agg, const clock_time_t *ts) {
    clock_time_t stamp = *ts;
    if (agg->demo_hour_sec == 0) {
        stamp.minute = 0;
        stamp.second = 0;
    }
    
    return stamp;
}

static clock_time_t make_day_stamp(const aggregator_t *agg, const clock_time_t *ts) {
    clock_time_t stamp = *ts;
    if (agg->demo_day_sec == 0) {
        stamp.hour = 0;
        stamp.minute = 0;
        stamp.second = 0;
    }
    
    return stamp;
}

bool aggregator_push(aggregator_t *agg, const clock_time_t *ts, double temp_c) {
    if (!agg || !ts) {
        return false;
    }

    if (!logger_append(&agg->secondly_log, ts, temp_c)) {
        return false;
    }

    int64_t hour_id = calc_hour_id(agg, ts);
    if (!agg->has_hour_bucket) {
        agg->has_hour_bucket = true;
        agg->cur_hour_id = hour_id;
        agg->cur_hour_ts = make_hour_stamp(agg, ts);
        agg->hour_sum = 0.0;
        agg->hour_count = 0U;
    } 
    else if (hour_id != agg->cur_hour_id) {
        if (agg->hour_count > 0U) {
            double avg = agg->hour_sum / (double)agg->hour_count;
            if (!logger_append(&agg->hourly_log, &agg->cur_hour_ts, avg)) {
                return false;
            }
        }
        
        agg->cur_hour_id = hour_id;
        agg->cur_hour_ts = make_hour_stamp(agg, ts);
        agg->hour_sum = 0.0;
        agg->hour_count = 0U;
    }
    agg->hour_sum += temp_c;
    agg->hour_count++;

    int64_t day_id = calc_day_id(agg, ts);
    if (!agg->has_day_bucket) {
        agg->has_day_bucket = true;
        agg->cur_day_id = day_id;
        agg->cur_day_ts = make_day_stamp(agg, ts);
        agg->day_sum = 0.0;
        agg->day_count = 0U;
    } 
    else if (day_id != agg->cur_day_id) {
        if (agg->day_count > 0U) {
            double avg = agg->day_sum / (double)agg->day_count;
            if (!logger_append(&agg->daily_log, &agg->cur_day_ts, avg)) {
                return false;
            }
        }
        
        agg->cur_day_id = day_id;
        agg->cur_day_ts = make_day_stamp(agg, ts);
        agg->day_sum = 0.0;
        agg->day_count = 0U;
    }
    agg->day_sum += temp_c;
    agg->day_count++;

    return true;
}