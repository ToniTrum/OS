#include <pthread.h>
#include <stdlib.h>

#include "thread.h"

typedef struct {
    thread_fn_t fn;
    void *arg;
} thread_trampoline_t;

static void *thread_entry(void *param) {
    thread_trampoline_t *t = (thread_trampoline_t *)param;
    thread_fn_t fn = t->fn;
    void *arg = t->arg;
    free(t);

    fn(arg);
    return NULL;
}

bool thread_spawn_detached(thread_fn_t fn, void *arg) {
    if (!fn) {
        return false;
    }

    thread_trampoline_t *t = malloc(sizeof(*t));
    if (!t) {
        return false;
    }
    t->fn = fn;
    t->arg = arg;

    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0) {
        free(t);
        return false;
    }
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    pthread_t tid;
    int rc = pthread_create(&tid, &attr, thread_entry, t);
    pthread_attr_destroy(&attr);

    if (rc != 0) {
        free(t);
        return false;
    }
    return true;
}