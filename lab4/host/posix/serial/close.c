#include <unistd.h>

#include "serial.h"

void serial_close(serial_port_t *port) {
    if (!port || port->handle == INVALID_SERIAL_HANDLE) {
        return;
    }

    close(port->handle);
    port->handle = INVALID_SERIAL_HANDLE;
}