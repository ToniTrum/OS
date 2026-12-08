#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include "serial.h"

static bool baud_rate_to_speed(unsigned int baud_rate, speed_t *out_speed) {
    switch (baud_rate) {
        case 9600:
            *out_speed = B9600;
            return true;
        case 19200:
            *out_speed = B19200;
            return true;
        case 38400:
            *out_speed = B38400;
            return true;
#ifdef B57600
        case 57600:
            *out_speed = B57600;
            return true;
#endif
#ifdef B115200
        case 115200:
            *out_speed = B115200;
            return true;
#endif
#ifdef B230400
        case 230400:
            *out_speed = B230400;
            return true;
#endif
        default:
            return false;
    }
}

bool serial_open(serial_port_t *port, const char *device, unsigned int baud_rate) {
    if (!port || !device) {
        return false;
    }

    port->handle = INVALID_SERIAL_HANDLE;

    speed_t speed;
    if (!baud_rate_to_speed(baud_rate, &speed)) {
        return false;
    }

    int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        return false;
    }

    struct termios tty;
    if (tcgetattr(fd, &tty) != 0) {
        close(fd);
        return false;
    }

    tty.c_iflag &= (tcflag_t)~(IGNBRK | BRKINT | PARMRK | ISTRIP |
                               INLCR | IGNCR | ICRNL | IXON | IXOFF);
    tty.c_oflag &= (tcflag_t)~OPOST;
    tty.c_lflag &= (tcflag_t)~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
    tty.c_cflag &= (tcflag_t)~(CSIZE | PARENB | CSTOPB);
    tty.c_cflag |= (tcflag_t)(CS8 | CREAD | CLOCAL);

    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;

    cfsetispeed(&tty, speed);
    cfsetospeed(&tty, speed);

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        close(fd);
        return false;
    }

    tcflush(fd, TCIFLUSH);
    port->handle = fd;
    
    return true;
}