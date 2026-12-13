#include "protocol.h"

static bool is_unreserved(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           c == '-' || c == '_' || c == '.' || c == '~';
}

bool protocol_url_encode(const char *src, char *dst, size_t dst_size) {
    if (!src || !dst || dst_size == 0U) {
        return false;
    }

    static const char hex_digits[] = "0123456789ABCDEF";
    size_t pos = 0U;

    for (size_t i = 0U; src[i] != '\0'; i++) {
        unsigned char c = (unsigned char)src[i];
        if (is_unreserved(c)) {
            if (pos + 1U >= dst_size) {
                return false;
            }
            dst[pos++] = (char)c;
        } 
        else {
            if (pos + 3U >= dst_size) {
                return false;
            }
            
            dst[pos++] = '%';
            dst[pos++] = hex_digits[(c >> 4) & 0x0FU];
            dst[pos++] = hex_digits[c & 0x0FU];
        }
    }

    dst[pos] = '\0';
    return true;
}