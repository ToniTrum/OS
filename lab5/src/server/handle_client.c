#include <stdlib.h>
#include <string.h>

#include "net.h"
#include "server/internal.h"

void server_handle_client(void *arg) {
    server_client_ctx_t *ctx = (server_client_ctx_t *)arg;
    if (!ctx) {
        return;
    }

    char line[1024];
    int rc = net_recv_line(ctx->sock, line, sizeof(line));
    if (rc == 1) {
        if (strncmp(line, "MYPROT ", 7U) == 0) {
            server_handle_myprot(ctx, line);
        }
        else if (strncmp(line, "GET ", 4U) == 0) {
            server_handle_http(ctx, line);
        }
        else {
            const char *err = "ERR 400 Unknown protocol\n";
            net_send_all(ctx->sock, err, strlen(err));
        }
    }

    net_close(ctx->sock);
    free(ctx);
}