#include <limits.h>

#include "net.h"

int64_t net_recv(net_socket_t sock, void *buf, size_t len) {
    if (sock == INVALID_NET_SOCKET || (!buf && len > 0U)) {
        return -1;
    }

    int chunk = (len > (size_t)INT_MAX) ? INT_MAX : (int)len;
    int n = recv(sock, (char *)buf, chunk, 0);
    
    return (n == SOCKET_ERROR) ? -1 : (int64_t)n;
}