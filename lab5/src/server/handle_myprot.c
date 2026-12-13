#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fs.h"
#include "net.h"
#include "protocol.h"
#include "server/internal.h"
#include "signals.h"

static void send_error(net_socket_t sock, int code, const char *msg) {
    char buf[128];
    int n = snprintf(buf, sizeof(buf), "ERR %d %s\n", code, msg);
    if (n > 0 && (size_t)n < sizeof(buf)) {
        net_send_all(sock, buf, (size_t)n);
    }
}

void server_handle_myprot(const server_client_ctx_t *ctx, const char *first_line) {
    const char *prefix = "MYPROT GET ";
    size_t prefix_len = strlen(prefix);

    if (strncmp(first_line, prefix, prefix_len) != 0) {
        send_error(ctx->sock, 400, "Bad request");
        return;
    }

    char filename[256];
    if (!protocol_validate_path(first_line + prefix_len, filename, sizeof(filename))) {
        send_error(ctx->sock, 400, "Invalid path");
        return;
    }

    char full_path[1024];
    if (!fs_join_path(full_path, sizeof(full_path), ctx->data_dir, filename)) {
        send_error(ctx->sock, 400, "Path too long");
        return;
    }

    uint64_t file_size = 0U;
    if (!fs_file_size(full_path, &file_size)) {
        send_error(ctx->sock, 404, "File not found");
        return;
    }

    FILE *f = fopen(full_path, "rb");
    if (!f) {
        send_error(ctx->sock, 500, "Cannot open file");
        return;
    }

    uint8_t *chunk = malloc(PROTOCOL_CHUNK_SIZE);
    if (!chunk) {
        fclose(f);
        send_error(ctx->sock, 500, "Out of memory");
        return;
    }

    char header[64];
    int header_len = snprintf(header, sizeof(header), "OK %" PRIu64 "\n", file_size);
    if (
        header_len <= 0 || (size_t)header_len >= sizeof(header) ||
        !net_send_all(ctx->sock, header, (size_t)header_len)
    ) {
        free(chunk);
        fclose(f);
        return;
    }

    printf("[MYPROT] %s -> %s (%" PRIu64 " bytes)\n", ctx->peer_ip, filename, file_size);
    fflush(stdout);

    uint64_t sent_total = 0U;
    bool ok = true;

    while (sent_total < file_size && !signals_stop_requested()) {
        size_t to_read = PROTOCOL_CHUNK_SIZE;
        uint64_t remaining = file_size - sent_total;
        if (remaining < (uint64_t)to_read) {
            to_read = (size_t)remaining;
        }

        size_t nread = fread(chunk, 1U, to_read, f);
        if (nread == 0U) {
            ok = false;
            break;
        }

        if (!net_send_all(ctx->sock, chunk, nread)) {
            ok = false;
            break;
        }
        sent_total += (uint64_t)nread;
    }

    free(chunk);
    fclose(f);

    if (ok && sent_total == file_size) {
        printf("[MYPROT] %s <- completed %s\n", ctx->peer_ip, filename);
    } 
    else {
        printf(
            "[MYPROT] %s <- aborted %s (%" PRIu64 "/%" PRIu64 " bytes)\n",
            ctx->peer_ip,
            filename,
            sent_total,
            file_size
        );
    }
    fflush(stdout);
}