#include <stdio.h>
#include <string.h>

#include "fs.h"

bool fs_join_path(char *dst, size_t dst_size, const char *dir, const char *name) {
    if (!dst || dst_size == 0U || !dir || !name) {
        return false;
    }

    size_t len = strlen(dir);
    if (len == 0U) {
        int n = snprintf(dst, dst_size, "%s", name);
        return n >= 0 && (size_t)n < dst_size;
    }

    bool has_sep = (dir[len - 1U] == '/' || dir[len - 1U] == '\\');
    int n = snprintf(dst, dst_size, has_sep ? "%s%s" : "%s/%s", dir, name);
    return n > 0 && (size_t)n < dst_size;
}