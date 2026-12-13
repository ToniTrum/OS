#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>

#include "fs.h"

bool fs_default_save_dir(char *buf, size_t size) {
    if (!buf || size < 2U) {
        return false;
    }

    const char *profile = getenv("USERPROFILE");
    if (profile && profile[0] != '\0') {
        int n = snprintf(buf, size, "%s\\Downloads", profile);
        if (n > 0 && (size_t)n < size) {
            DWORD attr = GetFileAttributesA(buf);
            if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                return true;
            }
        }
        n = snprintf(buf, size, "%s", profile);
        if (n > 0 && (size_t)n < size) {
            return true;
        }
    }

    buf[0] = '.';
    buf[1] = '\0';
    return true;
}