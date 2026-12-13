#ifndef LAB5_THREAD_H
#define LAB5_THREAD_H

#include <stdbool.h>

typedef void (*thread_fn_t)(void *arg);

bool thread_spawn_detached(thread_fn_t fn, void *arg);

#endif // LAB5_THREAD_H