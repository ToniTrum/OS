#include "counter/internal.h"
#include "counter.h"

bool counter_mul(int64_t factor) {
    if (!counter_lock()) {
        return false;
    }
    
    if (!g_counter_shm) {
        counter_unlock();
        return false;
    }

    g_counter_shm->value *= factor;
    counter_unlock();
    
    return true;
}