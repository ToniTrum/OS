#ifndef LAB4_SERIAL_H
#define LAB4_SERIAL_H

#include <stdbool.h>
#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
typedef HANDLE serial_handle_t;
#define INVALID_SERIAL_HANDLE INVALID_HANDLE_VALUE
#else
typedef int serial_handle_t;
#define INVALID_SERIAL_HANDLE (-1)
#endif

typedef struct {
    serial_handle_t handle;
} serial_port_t;

bool serial_open(serial_port_t *port, const char *device, unsigned int baud_rate);
int serial_read_line(serial_port_t *port, char *buf, size_t size, unsigned int timeout_ms);
void serial_close(serial_port_t *port);

#endif // LAB4_SERIAL_H