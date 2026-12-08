#ifndef LAB4_LOGGER_INTERNAL_H
#define LAB4_LOGGER_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "logger.h"

#define LOGGER_HEADER_SIZE 64U
#define LOGGER_RECORD_SIZE 32U

bool logger_write_header(logger_t *log);
bool logger_parse_epoch(const char *line, int64_t *out_epoch);

#endif