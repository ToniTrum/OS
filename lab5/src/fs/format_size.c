#include <inttypes.h>
#include <stdio.h>

#include "fs.h"

void fs_format_size(uint64_t bytes, char *dst, size_t dst_size) {
    if (!dst || dst_size == 0U) {
        return;
    }

    static const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double val = (double)bytes;
    size_t idx = 0U;

    while (val >= 1024.0 && idx < 4U) {
        val /= 1024.0;
        idx++;
    }

    if (idx == 0U) {
        snprintf(dst, dst_size, "%" PRIu64 " B", bytes);
    } 
    else {
        snprintf(dst, dst_size, "%.2f %s", val, units[idx]);
    }
}