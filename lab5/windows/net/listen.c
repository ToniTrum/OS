#include "net.h"
#include <ws2tcpip.h>

#include <stdio.h>
#include <string.h>

net_socket_t net_listen(const char *host, uint16_t port) {
    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%u", (unsigned int)port);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    const char *bind_host = (host && host[0] != '\0') ? host : NULL;
    struct addrinfo *res = NULL;
    if (getaddrinfo(bind_host, port_str, &hints, &res) != 0) {
        return INVALID_NET_SOCKET;
    }

    net_socket_t sock = INVALID_NET_SOCKET;
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next) {
        SOCKET s = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (s == INVALID_SOCKET) {
            continue;
        }

        BOOL opt = TRUE;
        setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

        if (bind(s, p->ai_addr, (int)p->ai_addrlen) == 0 && listen(s, SOMAXCONN) == 0) {
            sock = s;
            break;
        }
        closesocket(s);
    }

    freeaddrinfo(res);
    return sock;
}