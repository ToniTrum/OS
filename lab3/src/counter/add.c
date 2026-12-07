#include "counter/internal.h"
#include "counter.h"

bool counter_add(int64_t delta) {
    if (!counter_lock()) {
        return false;
    }
    
    if (!g_counter_shm) {
        counter_unlock();
        return false;
    }

    g_counter_shm->value += delta;
    counter_unlock();
    
    return true;
}