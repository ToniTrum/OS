#include "net.h"

void net_cleanup(void) {
    WSACleanup();
}