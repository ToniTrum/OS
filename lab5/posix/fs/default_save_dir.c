#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "fs.h"

bool fs_default_save_dir(char *buf, size_t size) {
    if (!buf || size < 2U) {
        return false;
    }

    const char *home = getenv("HOME");
    if (home && home[0] != '\0') {
        int n = snprintf(buf, size, "%s/Downloads", home);
        if (n > 0 && (size_t)n < size) {
            struct stat st;
            if (stat(buf, &st) == 0 && S_ISDIR(st.st_mode)) {
                return true;
            }
        }
        n = snprintf(buf, size, "%s", home);
        if (n > 0 && (size_t)n < size) {
            return true;
        }
    }

    buf[0] = '.';
    buf[1] = '\0';
    return true;
}