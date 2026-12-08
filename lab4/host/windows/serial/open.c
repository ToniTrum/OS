#include <stdio.h>
#include <string.h>

#include "serial.h"

bool serial_open(serial_port_t *port, const char *device, unsigned int baud_rate) {
    if (!port || !device) {
        return false;
    }

    port->handle = INVALID_SERIAL_HANDLE;

    char full_name[64];
    if (strncmp(device, "\\\\.\\", 4) == 0) {
        snprintf(full_name, sizeof(full_name), "%s", device);
    } 
    else {
        snprintf(full_name, sizeof(full_name), "\\\\.\\%s", device);
    }

    HANDLE h = CreateFileA(
        full_name,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );
    if (h == INVALID_HANDLE_VALUE) {
        return false;
    }

    DCB dcb = {0};
    dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(h, &dcb)) {
        CloseHandle(h);
        return false;
    }

    dcb.BaudRate = baud_rate;
    dcb.ByteSize = 8;
    dcb.StopBits = ONESTOPBIT;
    dcb.Parity = NOPARITY;
    dcb.fBinary = TRUE;
    dcb.fOutX = FALSE;
    dcb.fInX = FALSE;
    dcb.fDtrControl = DTR_CONTROL_ENABLE;
    dcb.fRtsControl = RTS_CONTROL_ENABLE;

    if (!SetCommState(h, &dcb)) {
        CloseHandle(h);
        return false;
    }

    PurgeComm(h, PURGE_RXCLEAR | PURGE_TXCLEAR);
    port->handle = h;
    return true;
}