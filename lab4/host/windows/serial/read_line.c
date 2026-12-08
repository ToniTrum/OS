#include "serial.h"

int serial_read_line(serial_port_t *port, char *buf, size_t size, unsigned int timeout_ms) {
    if (!port || port->handle == INVALID_SERIAL_HANDLE || !buf || size < 2) {
        return -1;
    }

    ULONGLONG deadline = GetTickCount64() + timeout_ms;
    size_t pos = 0;

    while (1) {
        ULONGLONG now = GetTickCount64();
        if (now >= deadline) {
            return 0;
        }

        COMMTIMEOUTS timeouts = {0};
        timeouts.ReadTotalTimeoutConstant = (DWORD)(deadline - now);
        if (!SetCommTimeouts(port->handle, &timeouts)) {
            return -1;
        }

        char ch = '\0';
        DWORD bytes_read = 0;
        if (!ReadFile(port->handle, &ch, 1, &bytes_read, NULL)) {
            return -1;
        }
        if (bytes_read == 0) {
            return 0;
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