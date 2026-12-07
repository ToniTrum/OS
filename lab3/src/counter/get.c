#include "counter/internal.h"
#include "counter.h"

bool counter_get(int64_t *out_value) {
    if (!out_value || !counter_lock()) {
        return false;
    }
    
    if (!g_counter_shm) {
        counter_unlock();
        return false;
    }

    *out_value = g_counter_shm->value;
    counter_unlock();
    
    return true;
}