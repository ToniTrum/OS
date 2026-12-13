#include <unistd.h>

#include "net.h"

void net_close(net_socket_t sock) {
    if (sock != INVALID_NET_SOCKET) {
        close(sock);
    }
}