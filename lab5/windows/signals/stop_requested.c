#include "signals.h"
#include "internal.h"

bool signals_stop_requested(void) {
    return InterlockedCompareExchange(&g_stop_requested, 0, 0) != 0;
}