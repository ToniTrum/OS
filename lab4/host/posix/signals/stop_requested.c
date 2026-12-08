#include "signals.h"
#include "internal.h"

bool signals_stop_requested(void) {
    return g_stop_requested != 0;
}