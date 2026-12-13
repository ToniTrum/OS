#ifndef LAB5_PROTOCOL_H
#define LAB5_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PROTOCOL_SCHEME "myprot"
#define PROTOCOL_DEFAULT_PORT 8080U
#define PROTOCOL_DATA_PREFIX "/data/"
#define PROTOCOL_CHUNK_SIZE 65536U

typedef struct {
    char host[256];
    uint16_t port;
    char path[512];
    char filename[256];
} protocol_uri_t;

bool protocol_parse_uri(const char *uri, protocol_uri_t *out);
bool protocol_validate_path(const char *req_path, char *out_name, size_t out_size);
bool protocol_url_encode(const char *src, char *dst, size_t dst_size);
bool protocol_html_escape(const char *src, char *dst, size_t dst_size);

#endif // LAB5_PROTOCOL_H