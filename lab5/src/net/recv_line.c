#include "net.h"

int net_recv_line(net_socket_t sock, char *buf, size_t size) {
    if (sock == INVALID_NET_SOCKET || !buf || size == 0U) {
        return -1;
    }

    size_t pos = 0U;

    while (1) {
        char ch = '\0';
        int64_t n = net_recv(sock, &ch, 1U);
        if (n < 0) {
            return -1;
        }
        if (n == 0) {
            return (pos == 0U) ? 0 : -1;
        }

        if (ch == '\r') {
            continue;
        }
        if (ch == '\n') {
            buf[pos] = '\0';
            return 1;
        }
        if (pos >= size - 1U) {
            return -1;
        }
        
        buf[pos++] = ch;
    }
}