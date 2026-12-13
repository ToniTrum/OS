#include <errno.h>
#include <sys/socket.h>

#include "net.h"

int64_t net_send(net_socket_t sock, const void *buf, size_t len) {
    if (sock == INVALID_NET_SOCKET || (!buf && len > 0U)) {
        return -1;
    }

    int flags = 0;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif

    ssize_t n;
    do {
        n = send(sock, buf, len, flags);
    } while (n < 0 && errno == EINTR);

    return (int64_t)n;
}