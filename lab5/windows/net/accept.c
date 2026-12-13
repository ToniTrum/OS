#include "net.h"
#include <ws2tcpip.h>

int net_accept(
    net_socket_t server_sock,
    unsigned int timeout_ms,
    net_socket_t *out_client,
    char *peer_ip,
    size_t ip_size
) {
    if (server_sock == INVALID_NET_SOCKET || !out_client) {
        return -1;
    }

    *out_client = INVALID_NET_SOCKET;

    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(server_sock, &read_fds);

    struct timeval tv;
    tv.tv_sec = (long)(timeout_ms / 1000U);
    tv.tv_usec = (long)((timeout_ms % 1000U) * 1000U);

    int sr = select(0, &read_fds, NULL, NULL, &tv);
    if (sr == 0) {
        return 0;
    }
    if (sr == SOCKET_ERROR) {
        return -1;
    }

    struct sockaddr_storage addr;
    int addr_len = (int)sizeof(addr);
    SOCKET client_sock = accept(server_sock, (struct sockaddr *)&addr, &addr_len);
    if (client_sock == INVALID_SOCKET) {
        int err = WSAGetLastError();
        if (err == WSAEINTR || err == WSAEWOULDBLOCK || err == WSAECONNRESET) {
            return 0;
        }
        return -1;
    }

    if (peer_ip && ip_size > 0U) {
        peer_ip[0] = '\0';
        getnameinfo(
            (const struct sockaddr *)&addr,
            addr_len,
            peer_ip,
            (DWORD)ip_size,
            NULL,
            0,
            NI_NUMERICHOST
        );
    }

    *out_client = client_sock;
    return 1;
}