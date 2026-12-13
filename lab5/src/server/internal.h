#ifndef LAB5_SERVER_INTERNAL_H
#define LAB5_SERVER_INTERNAL_H

#include <stdbool.h>
#include <stdint.h>

#include "net.h"
#include "server.h"

#define SERVER_DEFAULT_HOST "0.0.0.0"
#define SERVER_DEFAULT_DIR "data"
#define SERVER_ACCEPT_TIMEOUT_MS 500U

typedef struct {
    const char *host;
    const char *data_dir;
    uint16_t port;
} server_config_t;

typedef struct {
    net_socket_t sock;
    char peer_ip[64];
    char data_dir[512];
    uint16_t port;
} server_client_ctx_t;

void server_print_usage(const char *prog);
bool server_parse_args(int argc, char **argv, server_config_t *cfg);
void server_handle_myprot(const server_client_ctx_t *ctx, const char *first_line);
void server_handle_http(const server_client_ctx_t *ctx, const char *first_line);
void server_handle_client(void *arg);

#endif // LAB5_SERVER_INTERNAL_H