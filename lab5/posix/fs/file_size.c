#include <sys/stat.h>

#include "fs.h"

bool fs_file_size(const char *path, uint64_t *out_size) {
    if (!path || !out_size) {
        return false;
    }

    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)) {
        return false;
    }

    *out_size = (uint64_t)st.st_size;
    return true;
}