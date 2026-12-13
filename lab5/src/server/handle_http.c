#include <ctype.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fs.h"
#include "net.h"
#include "protocol.h"
#include "server/internal.h"

#define HTTP_MAX_HEADERS 64

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} str_buf_t;

static bool buf_appendf(str_buf_t *b, const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);

    va_list copy;
    va_copy(copy, args);
    int needed = vsnprintf(NULL, 0U, fmt, copy);
    va_end(copy);

    if (needed < 0) {
        va_end(args);
        return false;
    }

    size_t req = b->len + (size_t)needed + 1U;
    if (req > b->cap) {
        size_t new_cap = (b->cap == 0U) ? 4096U : b->cap;
        while (new_cap < req) {
            new_cap *= 2U;
        }
        
        char *tmp = realloc(b->data, new_cap);
        if (!tmp) {
            va_end(args);
            return false;
        }
        
        b->data = tmp;
        b->cap = new_cap;
    }

    vsnprintf(b->data + b->len, b->cap - b->len, fmt, args);
    b->len += (size_t)needed;
    va_end(args);
    
    return true;
}

static bool starts_with_ci(const char *str, const char *prefix) {
    while (*prefix != '\0') {
        if (*str == '\0') {
            return false;
        }
        if (tolower((unsigned char)*str) != tolower((unsigned char)*prefix)) {
            return false;
        }
        
        str++;
        prefix++;
    }
    return true;
}

static bool is_safe_host(const char *host) {
    if (!host || host[0] == '\0') {
        return false;
    }
    
    for (size_t i = 0U; host[i] != '\0'; i++) {
        unsigned char c = (unsigned char)host[i];
        bool ok = (c >= 'A' && c <= 'Z') ||
                  (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') ||
                  c == '.' || c == ':' || c == '-' || c == '[' || c == ']';
        if (!ok) {
            return false;
        }
    }
    
    return true;
}

static void send_http_response(
    net_socket_t sock,
    const char *status,
    const char *content_type,
    const char *body,
    size_t body_len
) {
    char header[512];
    int n = snprintf(
        header,
        sizeof(header),
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        status,
        content_type,
        body_len
    );
    if (n <= 0 || (size_t)n >= sizeof(header)) {
        return;
    }

    if (net_send_all(sock, header, (size_t)n) && body_len > 0U) {
        net_send_all(sock, body, body_len);
    }
}

void server_handle_http(const server_client_ctx_t *ctx, const char *first_line) {
    char method[16];
    char target[512];

    if (sscanf(first_line, "%15s %511s", method, target) != 2 || strcmp(method, "GET") != 0) {
        const char *msg = "400 Bad Request\n";
        send_http_response(ctx->sock, "400 Bad Request", "text/plain; charset=utf-8", msg, strlen(msg));
        return;
    }

    char host_header[256];
    snprintf(host_header, sizeof(host_header), "127.0.0.1:%u", (unsigned int)ctx->port);

    char hdr_line[1024];
    for (int i = 0; i < HTTP_MAX_HEADERS; i++) {
        int rc = net_recv_line(ctx->sock, hdr_line, sizeof(hdr_line));
        if (rc <= 0 || hdr_line[0] == '\0') {
            break;
        }

        if (starts_with_ci(hdr_line, "Host:")) {
            const char *val = hdr_line + 5;
            while (*val == ' ' || *val == '\t') {
                val++;
            }
            
            size_t len = strlen(val);
            while (len > 0U && (val[len - 1U] == ' ' || val[len - 1U] == '\t')) {
                len--;
            }
            
            if (len > 0U && len < sizeof(host_header)) {
                char candidate[256];
                memcpy(candidate, val, len);
                candidate[len] = '\0';
                if (is_safe_host(candidate)) {
                    memcpy(host_header, candidate, len + 1U);
                }
            }
        }
    }

    char *query = strchr(target, '?');
    if (query) {
        *query = '\0';
    }

    printf("[HTTP]   %s -> GET %s\n", ctx->peer_ip, target);
    fflush(stdout);

    if (strcmp(target, "/") != 0 && strcmp(target, "/index.html") != 0) {
        const char *msg = "404 Not Found\n";
        send_http_response(ctx->sock, "404 Not Found", "text/plain; charset=utf-8", msg, strlen(msg));
        return;
    }

    fs_list_dir_t list;
    if (!fs_list_dir(ctx->data_dir, &list)) {
        const char *msg = "500 Internal Server Error: cannot read data directory\n";
        send_http_response(
            ctx->sock,
            "500 Internal Server Error",
            "text/plain; charset=utf-8",
            msg,
            strlen(msg)
        );
        
        return;
    }

    str_buf_t html = {0};
    bool ok = buf_appendf(
        &html,
        "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "  <meta charset=\"utf-8\">\n"
        "  <title>Index of /data</title>\n"
        "  <style>\n"
        "    body { font-family: monospace; max-width: 860px; margin: 32px auto; padding: 0 16px; }\n"
        "    table { width: 100%%; border-collapse: collapse; }\n"
        "    th, td { text-align: left; padding: 8px 12px; border-bottom: 1px solid #ddd; }\n"
        "    td.size { text-align: right; white-space: nowrap; }\n"
        "  </style>\n"
        "</head>\n"
        "<body>\n"
        "  <h1>Index of /data</h1>\n"
        "  <table>\n"
        "    <thead><tr><th>File</th><th style=\"text-align:right\">Size</th></tr></thead>\n"
        "    <tbody>\n"
    );

    if (ok && list.count == 0U) {
        ok = buf_appendf(&html, "      <tr><td colspan=\"2\">(directory is empty)</td></tr>\n");
    }

    for (size_t i = 0U; ok && i < list.count; i++) {
        char encoded[768];
        char escaped[1536];
        char size_str[32];
        if (
            !protocol_url_encode(list.items[i].name, encoded, sizeof(encoded)) ||
            !protocol_html_escape(list.items[i].name, escaped, sizeof(escaped))
        ) {
            continue;
        }
        
        fs_format_size(list.items[i].size, size_str, sizeof(size_str));

        ok = buf_appendf(
            &html,
            "      <tr><td><a href=\"%s://%s%s%s\">%s</a></td><td class=\"size\">%s</td></tr>\n",
            PROTOCOL_SCHEME,
            host_header,
            PROTOCOL_DATA_PREFIX,
            encoded,
            escaped,
            size_str
        );
    }

    if (ok) {
        ok = buf_appendf(
            &html,
            "    </tbody>\n"
            "  </table>\n"
            "</body>\n"
            "</html>\n"
        );
    }

    fs_dir_list_free(&list);

    if (ok && html.data) {
        send_http_response(ctx->sock, "200 OK", "text/html; charset=utf-8", html.data, html.len);
    }
    else {
        const char *msg = "500 Internal Server Error\n";
        send_http_response(
            ctx->sock,
            "500 Internal Server Error",
            "text/plain; charset=utf-8",
            msg,
            strlen(msg)
        );
    }

    free(html.data);
}