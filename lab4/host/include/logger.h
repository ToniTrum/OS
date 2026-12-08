#ifndef LAB4_LOGGER_H
#define LAB4_LOGGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "clock.h"

typedef struct {
    FILE *file;
    char path[260];
    size_t capacity;
    size_t head;
    size_t count;
    int64_t retention_sec;
} logger_t;

bool logger_open(logger_t *log, const char *path, size_t capacity, int64_t retention_sec);
bool logger_append(logger_t *log, const clock_time_t *ts, double value);
bool logger_finalize(logger_t *log, const clock_time_t *now);

#endif // LAB4_LOGGER_H