#include <string.h>

#include "protocol.h"

bool protocol_html_escape(const char *src, char *dst, size_t dst_size) {
    if (!src || !dst || dst_size == 0U) {
        return false;
    }

    size_t pos = 0U;

    for (size_t i = 0U; src[i] != '\0'; i++) {
        const char *rep = NULL;
        switch (src[i]) {
            case '&':
                rep = "&amp;";
                break;
            case '<':
                rep = "&lt;";
                break;
            case '>':
                rep = "&gt;";
                break;
            case '"':
                rep = "&quot;";
                break;
            case '\'':
                rep = "&#39;";
                break;
            default:
                break;
        }

        if (rep) {
            size_t rep_len = strlen(rep);
            if (pos + rep_len >= dst_size) {
                return false;
            }
            
            memcpy(dst + pos, rep, rep_len);
            pos += rep_len;
        } 
        else {
            if (pos + 1U >= dst_size) {
                return false;
            }
            
            dst[pos++] = src[i];
        }
    }

    dst[pos] = '\0';
    return true;
}