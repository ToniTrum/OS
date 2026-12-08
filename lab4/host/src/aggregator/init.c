#include <stdio.h>
#include <string.h>

#include "aggregator.h"

#define SECONDLY_CAPACITY 86400U
#define SECONDLY_RETENTION_SEC (24LL * 3600LL)

#define HOURLY_CAPACITY (31U * 24U)
#define HOURLY_RETENTION_SEC (31LL * 24LL * 3600LL)

#define DAILY_CAPACITY 366U
#define DAILY_RETENTION_SEC (366LL * 24LL * 3600LL)

static bool build_log_path(char *dst, size_t dst_size, const char *dir, const char *name) {
    size_t len = strlen(dir);
    bool has_sep = (len > 0U && (dir[len - 1U] == '/' || dir[len - 1U] == '\\'));
    int written = snprintf(dst, dst_size, has_sep ? "%s%s" : "%s/%s", dir, name);
    
    return written > 0 && (size_t)written < dst_size;
}

bool aggregator_init(
    aggregator_t *agg,
    const char *log_dir,
    int64_t demo_hour_sec,
    int64_t demo_day_sec
) {
    if (!agg || !log_dir) {
        return false;
    }

    memset(agg, 0, sizeof(*agg));
    agg->demo_hour_sec = (demo_hour_sec > 0) ? demo_hour_sec : 0;
    agg->demo_day_sec = (demo_day_sec > 0) ? demo_day_sec : 0;

    char path[260];

    if (
        !build_log_path(path, sizeof(path), log_dir, "secondly.log") ||
        !logger_open(&agg->secondly_log, path, SECONDLY_CAPACITY, SECONDLY_RETENTION_SEC)
    ) {
        return false;
    }
    if (
        !build_log_path(path, sizeof(path), log_dir, "hourly.log") ||
        !logger_open(&agg->hourly_log, path, HOURLY_CAPACITY, HOURLY_RETENTION_SEC)
    ) {
        logger_finalize(&agg->secondly_log, NULL);
        return false;
    }
    if (
        !build_log_path(path, sizeof(path), log_dir, "daily.log") ||
        !logger_open(&agg->daily_log, path, DAILY_CAPACITY, DAILY_RETENTION_SEC)
    ) {
        logger_finalize(&agg->hourly_log, NULL);
        logger_finalize(&agg->secondly_log, NULL);
        return false;
    }

    return true;
}