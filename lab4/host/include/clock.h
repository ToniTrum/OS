#ifndef LAB4_CLOCK_H
#define LAB4_CLOCK_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
    int64_t epoch_sec;
} clock_time_t;

bool clock_get_local(clock_time_t *out_time);

#endif // LAB4_CLOCK_H