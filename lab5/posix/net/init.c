#include <signal.h>

#include "net.h"

bool net_init(void) {
    signal(SIGPIPE, SIG_IGN);
    return true;
}