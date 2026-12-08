#include <stdio.h>
#include <string.h>

#include "logger/internal.h"

bool logger_append(logger_t *log, const clock_time_t *ts, double value) {
    if (!log || !log->file || !ts || log->capacity == 0U) {
        return false;
    }

    char text[LOGGER_RECORD_SIZE];
    int len = snprintf(
        text,
        sizeof(text),
        "%04d-%02d-%02d %02d:%02d:%02d | %+.2f",
        ts->year, ts->month, ts->day,
        ts->hour, ts->minute, ts->second,
        value
    );
    if (len < 0) {
        return false;
    }

    size_t copy_len = (size_t)len;
    if (copy_len >= LOGGER_RECORD_SIZE) {
        copy_len = LOGGER_RECORD_SIZE - 1U;
    }

    char slot[LOGGER_RECORD_SIZE];
    memset(slot, ' ', sizeof(slot));
    memcpy(slot, text, copy_len);
    slot[LOGGER_RECORD_SIZE - 1U] = '\n';

    long offset = (long)(LOGGER_HEADER_SIZE + log->head * LOGGER_RECORD_SIZE);
    if (fseek(log->file, offset, SEEK_SET) != 0) {
        return false;
    }
    if (fwrite(slot, 1U, sizeof(slot), log->file) != sizeof(slot)) {
        return false;
    }

    log->head = (log->head + 1U) % log->capacity;
    if (log->count < log->capacity) {
        log->count++;
    }

    return logger_write_header(log);
}