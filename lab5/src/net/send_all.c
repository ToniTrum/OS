#include <stdint.h>

#include "net.h"

bool net_send_all(net_socket_t sock, const void *buf, size_t len) {
    if (sock == INVALID_NET_SOCKET || (!buf && len > 0U)) {
        return false;
    }

    const uint8_t *ptr = (const uint8_t *)buf;
    size_t total_sent = 0U;

    while (total_sent < len) {
        int64_t n = net_send(sock, ptr + total_sent, len - total_sent);
        if (n <= 0) {
            return false;
        }
        total_sent += (size_t)n;
    }

    return true;
}