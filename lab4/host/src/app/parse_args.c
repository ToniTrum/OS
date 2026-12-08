#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "app/internal.h"

static bool parse_positive_int64(const char *str, int64_t *out_val) {
    if (!str || *str == '\0') {
        return false;
    }

    errno = 0;
    char *end = NULL;
    long long v = strtoll(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0' || v <= 0) {
        return false;
    }

    *out_val = (int64_t)v;
    return true;
}

bool app_parse_args(int argc, char **argv, app_config_t *cfg) {
    cfg->port_name = NULL;
    cfg->log_dir = ".";
    cfg->baud_rate = APP_DEFAULT_BAUD_RATE;
    cfg->demo_hour_sec = 0;
    cfg->demo_day_sec = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            return false;
        }
        
        if (strcmp(argv[i], "--baud") == 0) {
            int64_t val = 0;
            if (i + 1 >= argc || !parse_positive_int64(argv[++i], &val)) {
                return false;
            }
            cfg->baud_rate = (unsigned int)val;
        } 
        else if (strcmp(argv[i], "--dir") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            cfg->log_dir = argv[++i];
        } 
        else if (strcmp(argv[i], "--demo-hour") == 0) {
            if (i + 1 >= argc || !parse_positive_int64(argv[++i], &cfg->demo_hour_sec)) {
                return false;
            }
        } 
        else if (strcmp(argv[i], "--demo-day") == 0) {
            if (i + 1 >= argc || !parse_positive_int64(argv[++i], &cfg->demo_day_sec)) {
                return false;
            }
        } 
        else if (argv[i][0] == '-') {
            return false;
        } 
        else if (!cfg->port_name) {
            cfg->port_name = argv[i];
        } 
        else {
            return false;
        }
    }

    return cfg->port_name != NULL;
}