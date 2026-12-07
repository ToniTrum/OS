#include "counter/internal.h"
#include "counter.h"

bool counter_div(int64_t divisor) {
    if (divisor == 0 || !counter_lock()) {
        return false;
    }
    
    if (!g_counter_shm) {
        counter_unlock();
        return false;
    }

    g_counter_shm->value /= divisor;
    counter_unlock();
    return true;
}