#include <limits.h>

#include "net.h"

int64_t net_send(net_socket_t sock, const void *buf, size_t len) {
    if (sock == INVALID_NET_SOCKET || (!buf && len > 0U)) {
        return -1;
    }

    int chunk = (len > (size_t)INT_MAX) ? INT_MAX : (int)len;
    int n = send(sock, (const char *)buf, chunk, 0);
    
    return (n == SOCKET_ERROR) ? -1 : (int64_t)n;
}