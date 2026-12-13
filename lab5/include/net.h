#ifndef LAB5_NET_H
#define LAB5_NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET net_socket_t;
#define INVALID_NET_SOCKET INVALID_SOCKET
#else
typedef int net_socket_t;
#define INVALID_NET_SOCKET (-1)
#endif

bool net_init(void);
void net_cleanup(void);
net_socket_t net_listen(const char *host, uint16_t port);
int net_accept(
    net_socket_t server_sock,
    unsigned int timeout_ms,
    net_socket_t *out_client,
    char *peer_ip,
    size_t ip_size
);
net_socket_t net_connect(const char *host, uint16_t port);
int64_t net_send(net_socket_t sock, const void *buf, size_t len);
int64_t net_recv(net_socket_t sock, void *buf, size_t len);
bool net_send_all(net_socket_t sock, const void *buf, size_t len);
int net_recv_line(net_socket_t sock, char *buf, size_t size);
void net_close(net_socket_t sock);

#endif // LAB5_NET_H