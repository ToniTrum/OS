#include <time.h>

#include "clock.h"

bool clock_get_local(clock_time_t *out_time) {
    if (!out_time) {
        return false;
    }

    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
        return false;
    }

    struct tm local_tm;
    if (!localtime_r(&ts.tv_sec, &local_tm)) {
        return false;
    }

    out_time->year = local_tm.tm_year + 1900;
    out_time->month = local_tm.tm_mon + 1;
    out_time->day = local_tm.tm_mday;
    out_time->hour = local_tm.tm_hour;
    out_time->minute = local_tm.tm_min;
    out_time->second = local_tm.tm_sec;
    out_time->epoch_sec = (int64_t)ts.tv_sec;
    
    return true;
}