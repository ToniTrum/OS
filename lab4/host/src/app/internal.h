#ifndef LAB4_APP_INTERNAL_H
#define LAB4_APP_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "app.h"

#define APP_DEFAULT_BAUD_RATE 115200U
#define APP_READ_TIMEOUT_MS 500U

typedef struct {
    const char *port_name;
    const char *log_dir;
    unsigned int baud_rate;
    int64_t demo_hour_sec;
    int64_t demo_day_sec;
} app_config_t;

void app_print_usage(const char *prog);
bool app_parse_args(int argc, char **argv, app_config_t *cfg);
bool app_parse_temperature(const char *line, double *out_temp);

#endif