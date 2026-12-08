#include <errno.h>
#include <stdlib.h>

#include "app/internal.h"

bool app_parse_temperature(const char *line, double *out_temp) {
    if (!line || !out_temp) {
        return false;
    }

    while (*line == ' ' || *line == '\t') {
        line++;
    }
    if (*line == '\0' || *line == '.') {
        return false;
    }

    errno = 0;
    char *end = NULL;
    double value = strtod(line, &end);
    if (errno != 0 || end == line) {
        return false;
    }

    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (*end != '\0') {
        return false;
    }

    if (!(value >= -100.0 && value <= 200.0)) {
        return false;
    }

    *out_temp = value;
    return true;
}