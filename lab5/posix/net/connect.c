#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "net.h"

net_socket_t net_connect(const char *host, uint16_t port) {
    if (!host || host[0] == '\0') {
        return INVALID_NET_SOCKET;
    }

    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%u", (unsigned int)port);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *res = NULL;
    if (getaddrinfo(host, port_str, &hints, &res) != 0) {
        return INVALID_NET_SOCKET;
    }

    net_socket_t sock = INVALID_NET_SOCKET;
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next) {
        int fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) {
            continue;
        }
        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0) {
            sock = fd;
            break;
        }
        close(fd);
    }

    freeaddrinfo(res);
    return sock;
}