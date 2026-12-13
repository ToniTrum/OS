#include <ctype.h>
#include <string.h>

#include "protocol.h"

static bool match_scheme(const char *uri, const char **out_rest) {
    const char *scheme = PROTOCOL_SCHEME;
    size_t i = 0U;

    while (scheme[i] != '\0') {
        if (uri[i] == '\0') {
            return false;
        }
        if (tolower((unsigned char)uri[i]) != tolower((unsigned char)scheme[i])) {
            return false;
        }
        i++;
    }

    if (strncmp(uri + i, "://", 3U) != 0) {
        return false;
    }

    *out_rest = uri + i + 3U;
    return true;
}

static int hex_value(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return 10 + (ch - 'a');
    }
    if (ch >= 'A' && ch <= 'F') {
        return 10 + (ch - 'A');
    }
    
    return -1;
}

static bool url_decode(const char *src, char *dst, size_t dst_size) {
    size_t pos = 0U;

    for (size_t i = 0U; src[i] != '\0'; i++) {
        unsigned char out_ch;

        if (src[i] == '%') {
            int hi = hex_value(src[i + 1U]);
            int lo = (hi >= 0) ? hex_value(src[i + 2U]) : -1;
            if (hi < 0 || lo < 0) {
                return false;
            }
            
            out_ch = (unsigned char)((hi << 4) | lo);
            if (out_ch == 0U) {
                return false;
            }
            
            i += 2U;
        } 
        else {
            out_ch = (unsigned char)src[i];
        }

        if (pos + 1U >= dst_size) {
            return false;
        }
        dst[pos++] = (char)out_ch;
    }

    dst[pos] = '\0';
    return true;
}

static bool parse_port(const char *str, size_t len, uint16_t *out_port) {
    if (len == 0U || len > 5U) {
        return false;
    }

    uint32_t value = 0U;
    for (size_t i = 0U; i < len; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return false;
        }
        value = value * 10U + (uint32_t)(str[i] - '0');
    }

    if (value == 0U || value > 65535U) {
        return false;
    }

    *out_port = (uint16_t)value;
    return true;
}

bool protocol_parse_uri(const char *uri, protocol_uri_t *out) {
    if (!uri || !out) {
        return false;
    }

    memset(out, 0, sizeof(*out));

    const char *authority = NULL;
    if (!match_scheme(uri, &authority)) {
        return false;
    }

    const char *slash = strchr(authority, '/');
    if (!slash || slash == authority) {
        return false;
    }

    const char *host_start = authority;
    size_t host_len = 0U;
    uint16_t port = (uint16_t)PROTOCOL_DEFAULT_PORT;

    if (authority[0] == '[') {
        const char *close_bracket = memchr(authority + 1, ']', (size_t)(slash - authority - 1));
        if (!close_bracket) {
            return false;
        }
        
        host_start = authority + 1;
        host_len = (size_t)(close_bracket - host_start);

        const char *after = close_bracket + 1;
        if (after != slash) {
            if (*after != ':' || !parse_port(after + 1, (size_t)(slash - (after + 1)), &port)) {
                return false;
            }
        }
    } 
    else {
        const char *colon = memchr(authority, ':', (size_t)(slash - authority));
        if (colon) {
            if (memchr(colon + 1, ':', (size_t)(slash - (colon + 1))) != NULL) {
                return false;
            }
            
            host_len = (size_t)(colon - authority);
            if (!parse_port(colon + 1, (size_t)(slash - (colon + 1)), &port)) {
                return false;
            }
        } 
        else {
            host_len = (size_t)(slash - authority);
        }
    }

    if (host_len == 0U || host_len >= sizeof(out->host)) {
        return false;
    }

    for (size_t i = 0U; i < host_len; i++) {
        unsigned char c = (unsigned char)host_start[i];
        if (c <= 0x20U || c >= 0x7FU) {
            return false;
        }
    }

    memcpy(out->host, host_start, host_len);
    out->host[host_len] = '\0';
    out->port = port;

    if (!url_decode(slash, out->path, sizeof(out->path))) {
        return false;
    }

    return protocol_validate_path(out->path, out->filename, sizeof(out->filename));
}