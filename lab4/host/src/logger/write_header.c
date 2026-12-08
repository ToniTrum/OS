#include <stdio.h>
#include <string.h>

#include "logger/internal.h"

bool logger_write_header(logger_t *log) {
    if (!log || !log->file) {
        return false;
    }

    char text[LOGGER_HEADER_SIZE];
    int len = snprintf(
        text,
        sizeof(text),
        "#RING head=%010zu count=%010zu cap=%010zu",
        log->head,
        log->count,
        log->capacity
    );
    if (len < 0) {
        return false;
    }

    size_t copy_len = (size_t)len;
    if (copy_len >= LOGGER_HEADER_SIZE) {
        copy_len = LOGGER_HEADER_SIZE - 1U;
    }

    char header[LOGGER_HEADER_SIZE];
    memset(header, ' ', sizeof(header));
    memcpy(header, text, copy_len);
    header[LOGGER_HEADER_SIZE - 1U] = '\n';

    if (fseek(log->file, 0L, SEEK_SET) != 0) {
        return false;
    }
    if (fwrite(header, 1U, sizeof(header), log->file) != sizeof(header)) {
        return false;
    }
    
    return fflush(log->file) == 0;
}