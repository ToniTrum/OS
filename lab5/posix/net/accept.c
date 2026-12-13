#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>

#include "net.h"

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

    struct pollfd pfd;
    pfd.fd = server_sock;
    pfd.events = POLLIN;
    pfd.revents = 0;

    int pr = poll(&pfd, 1, (int)timeout_ms);
    if (pr == 0) {
        return 0;
    }
    if (pr < 0) {
        return (errno == EINTR) ? 0 : -1;
    }
    if (pfd.revents & (POLLERR | POLLNVAL)) {
        return -1;
    }

    struct sockaddr_storage addr;
    socklen_t addr_len = sizeof(addr);
    int client_fd = accept(server_sock, (struct sockaddr *)&addr, &addr_len);
    if (client_fd < 0) {
        if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK || errno == ECONNABORTED) {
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
            (socklen_t)ip_size,
            NULL,
            0,
            NI_NUMERICHOST
        );
    }

    *out_client = client_fd;
    return 1;
}