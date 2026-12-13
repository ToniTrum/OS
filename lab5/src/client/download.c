#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "client/internal.h"
#include "net.h"
#include "protocol.h"
#include "signals.h"
#include "fs.h"

#define PROGRESS_STEP_BYTES (1024ULL * 1024ULL)

static bool parse_uint64_strict(const char *str, uint64_t *out_val) {
    if (!str || str[0] < '0' || str[0] > '9') {
        return false;
    }

    errno = 0;
    char *end = NULL;
    unsigned long long val = strtoull(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0') {
        return false;
    }

    *out_val = (uint64_t)val;
    return true;
}

static void print_progress(uint64_t received, uint64_t total) {
    char recv_str[32];
    char total_str[32];
    fs_format_size(received, recv_str, sizeof(recv_str));
    fs_format_size(total, total_str, sizeof(total_str));

    double pct = (total > 0U) ? ((double)received * 100.0 / (double)total) : 100.0;
    printf("\rProgress: %s / %s (%.1f%%)   ", recv_str, total_str, pct);
    fflush(stdout);
}

bool client_download(const protocol_uri_t *uri, const char *out_path) {
    if (!uri || !out_path || out_path[0] == '\0') {
        return false;
    }

    printf("Connecting to %s:%u...\n", uri->host, (unsigned int)uri->port);
    fflush(stdout);

    net_socket_t sock = net_connect(uri->host, uri->port);
    if (sock == INVALID_NET_SOCKET) {
        fprintf(stderr, "Failed to connect to %s:%u\n", uri->host, (unsigned int)uri->port);
        return false;
    }

    char request[600];
    int req_len = snprintf(request, sizeof(request), "MYPROT GET %s\n", uri->path);
    if (
        req_len <= 0 ||
        (size_t)req_len >= sizeof(request) ||
        !net_send_all(sock, request, (size_t)req_len)
    ) {
        fprintf(stderr, "Failed to send request.\n");
        net_close(sock);
        return false;
    }

    char response[256];
    int rc = net_recv_line(sock, response, sizeof(response));
    if (rc != 1) {
        fprintf(stderr, "Server closed connection or sent invalid header.\n");
        net_close(sock);
        return false;
    }

    if (strncmp(response, "ERR ", 4U) == 0) {
        fprintf(stderr, "Server error: %s\n", response + 4);
        net_close(sock);
        return false;
    }

    uint64_t expected_size = 0U;
    if (strncmp(response, "OK ", 3U) != 0 || !parse_uint64_strict(response + 3, &expected_size)) {
        fprintf(stderr, "Unexpected server response: %s\n", response);
        net_close(sock);
        return false;
    }

    char part_path[1088];
    int part_len = snprintf(part_path, sizeof(part_path), "%s.part", out_path);
    if (part_len <= 0 || (size_t)part_len >= sizeof(part_path)) {
        fprintf(stderr, "Output path is too long.\n");
        net_close(sock);
        return false;
    }

    FILE *f = fopen(part_path, "wb");
    if (!f) {
        fprintf(stderr, "Cannot create output file: %s\n", part_path);
        net_close(sock);
        return false;
    }

    uint8_t *chunk = malloc(PROTOCOL_CHUNK_SIZE);
    if (!chunk) {
        fprintf(stderr, "Out of memory.\n");
        fclose(f);
        remove(part_path);
        net_close(sock);

        return false;
    }

    printf("Downloading %s -> %s (%" PRIu64 " bytes)\n", uri->filename, out_path, expected_size);
    print_progress(0U, expected_size);

    uint64_t received = 0U;
    uint64_t next_report = PROGRESS_STEP_BYTES;
    bool ok = true;

    while (received < expected_size && !signals_stop_requested()) {
        size_t to_read = PROTOCOL_CHUNK_SIZE;
        uint64_t remaining = expected_size - received;
        if (remaining < (uint64_t)to_read) {
            to_read = (size_t)remaining;
        }

        int64_t n = net_recv(sock, chunk, to_read);
        if (n <= 0) {
            ok = false;
            break;
        }

        if (fwrite(chunk, 1U, (size_t)n, f) != (size_t)n) {
            fprintf(stderr, "\nDisk write error.\n");
            ok = false;
            break;
        }

        received += (uint64_t)n;
        if (received >= next_report || received == expected_size) {
            print_progress(received, expected_size);
            while (next_report <= received) {
                next_report += PROGRESS_STEP_BYTES;
            }
        }
    }

    printf("\n");
    free(chunk);
    net_close(sock);

    if (fclose(f) != 0) {
        ok = false;
    }

    if (!ok || received != expected_size) {
        if (signals_stop_requested()) {
            fprintf(stderr, "Download interrupted by user.\n");
        } 
        else {
            fprintf(
                stderr,
                "Download incomplete: received %" PRIu64 " of %" PRIu64 " bytes.\n",
                received,
                expected_size
            );
        }
        remove(part_path);
        
        return false;
    }

    remove(out_path);
    if (rename(part_path, out_path) != 0) {
        fprintf(stderr, "Failed to finalize output file: %s\n", out_path);
        remove(part_path);
        return false;
    }

    printf("Saved: %s\n", out_path);
    return true;
}