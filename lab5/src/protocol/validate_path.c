#include <string.h>

#include "protocol.h"

bool protocol_validate_path(const char *req_path, char *out_name, size_t out_size) {
    if (!req_path || !out_name || out_size == 0U) {
        return false;
    }

    size_t prefix_len = strlen(PROTOCOL_DATA_PREFIX);
    if (strncmp(req_path, PROTOCOL_DATA_PREFIX, prefix_len) != 0) {
        return false;
    }

    const char *name = req_path + prefix_len;
    size_t name_len = strlen(name);
    if (name_len == 0U || name_len >= out_size) {
        return false;
    }

    if (strcmp(name, ".") == 0 || strstr(name, "..") != NULL) {
        return false;
    }

    for (size_t i = 0U; i < name_len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c < 0x20U || c == 0x7FU || c == '/' || c == '\\' || c == ':') {
            return false;
        }
    }

    memcpy(out_name, name, name_len + 1U);
    return true;
}