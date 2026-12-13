#include <errno.h>
#include <sys/socket.h>

#include "net.h"

int64_t net_recv(net_socket_t sock, void *buf, size_t len) {
    if (sock == INVALID_NET_SOCKET || (!buf && len > 0U)) {
        return -1;
    }

    ssize_t n;
    do {
        n = recv(sock, buf, len, 0);
    } while (n < 0 && errno == EINTR);

    return (int64_t)n;
}