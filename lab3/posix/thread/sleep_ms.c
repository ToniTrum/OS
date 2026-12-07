#include <errno.h>
#include <time.h>

#include "thread.h"

#define NS_PER_MS 1000000L
#define MS_PER_SEC 1000

void thread_sleep_ms(unsigned int ms) {
    struct timespec req;
    req.tv_sec = (time_t)(ms / MS_PER_SEC);
    req.tv_nsec = (long)(ms % MS_PER_SEC) * NS_PER_MS;

    while (nanosleep(&req, &req) == -1 && errno == EINTR) {}
}