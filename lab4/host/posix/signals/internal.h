#ifndef SIGNALS_POSIX_INTERNAL_H
#define SIGNALS_POSIX_INTERNAL_H

#include <signal.h>

extern volatile sig_atomic_t g_stop_requested;

#endif // SIGNALS_POSIX_INTERNAL_H