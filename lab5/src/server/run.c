#include <stdio.h>
#include <stdlib.h>

#include "fs.h"
#include "net.h"
#include "server/internal.h"
#include "signals.h"
#include "thread.h"

int server_run(int argc, char **argv) {
    server_config_t cfg;
    if (!server_parse_args(argc, argv, &cfg)) {
        server_print_usage(argc > 0 ? argv[0] : "lab5_server");
        return 1;
    }

    fs_list_dir_t probe;
    if (!fs_list_dir(cfg.data_dir, &probe)) {
        fprintf(stderr, "Data directory is missing or unreadable: %s\n", cfg.data_dir);
        return 1;
    }
    fs_dir_list_free(&probe);

    signals_init();

    if (!net_init()) {
        fprintf(stderr, "Failed to initialize networking.\n");
        return 1;
    }

    net_socket_t listen_sock = net_listen(cfg.host, cfg.port);
    if (listen_sock == INVALID_NET_SOCKET) {
        fprintf(stderr, "Failed to bind/listen on %s:%u\n", cfg.host, (unsigned int)cfg.port);
        net_cleanup();
        return 1;
    }

    printf("Server listening on %s:%u\n", cfg.host, (unsigned int)cfg.port);
    printf("Data directory: %s\n", cfg.data_dir);
    printf("HTTP index:     http://127.0.0.1:%u/index.html\n", (unsigned int)cfg.port);
    printf("Press Ctrl+C to stop.\n");
    fflush(stdout);

    while (!signals_stop_requested()) {
        net_socket_t client_sock = INVALID_NET_SOCKET;
        char peer_ip[64] = {0};

        int rc = net_accept(
            listen_sock,
            SERVER_ACCEPT_TIMEOUT_MS,
            &client_sock,
            peer_ip,
            sizeof(peer_ip)
        );
        if (rc == 0) {
            continue;
        }
        if (rc < 0) {
            if (!signals_stop_requested()) {
                fprintf(stderr, "Accept error.\n");
            }
            break;
        }

        server_client_ctx_t *ctx = malloc(sizeof(*ctx));
        if (!ctx) {
            net_close(client_sock);
            continue;
        }

        ctx->sock = client_sock;
        ctx->port = cfg.port;
        snprintf(ctx->peer_ip, sizeof(ctx->peer_ip), "%s", peer_ip[0] ? peer_ip : "unknown");
        snprintf(ctx->data_dir, sizeof(ctx->data_dir), "%s", cfg.data_dir);

        if (!thread_spawn_detached(server_handle_client, ctx)) {
            fprintf(stderr, "Failed to spawn worker thread for %s\n", ctx->peer_ip);
            net_close(client_sock);
            free(ctx);
        }
    }

    printf("\nStopping server...\n");
    net_close(listen_sock);
    net_cleanup();
    
    return 0;
}