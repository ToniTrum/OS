#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>

#include "serial.h"

static uint64_t monotonic_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}

int serial_read_line(serial_port_t *port, char *buf, size_t size, unsigned int timeout_ms) {
    if (!port || port->handle == INVALID_SERIAL_HANDLE || !buf || size < 2) {
        return -1;
    }

    uint64_t deadline = monotonic_ms() + timeout_ms;
    size_t pos = 0;

    while (1) {
        uint64_t now = monotonic_ms();
        if (now >= deadline) {
            return 0;
        }

        int remaining = (int)(deadline - now);
        struct pollfd pfd;
        pfd.fd = port->handle;
        pfd.events = POLLIN;
        pfd.revents = 0;

        int pr = poll(&pfd, 1, remaining);
        if (pr == 0) {
            return 0;
        }
        if (pr < 0) {
            return (errno == EINTR) ? 0 : -1;
        }

        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            return -1;
        }

        if (pfd.revents & POLLIN) {
            char ch = '\0';
            ssize_t n = read(port->handle, &ch, 1);
            if (n == 0) {
                return -1;
            }
            if (n < 0) {
                if (errno == EAGAIN || errno == EWOULDBLOCK) {
                    continue;
                }
                return (errno == EINTR) ? 0 : -1;
            }

            if (ch == '\r') {
                continue;
            }
            if (ch == '\n') {
                if (pos == 0) {
                    continue;
                }
                buf[pos] = '\0';
                return 1;
            }
            if (pos < size - 1) {
                buf[pos++] = ch;
            }
        }
    }
}