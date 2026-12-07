#include "counter/internal.h"
#include "counter.h"

bool counter_set(int64_t value) {
    if (!counter_lock()) {
        return false;
    }
    
    if (!g_counter_shm) {
        counter_unlock();
        return false;
    }

    g_counter_shm->value = value;
    counter_unlock();
    
    return true;
}