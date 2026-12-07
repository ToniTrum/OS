#include <inttypes.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "app/internal.h"
#include "clock.h"
#include "counter.h"
#include "leader.h"
#include "logger.h"
#include "process.h"
#include "thread.h"

#define INCREMENT_TIME 300ULL
#define LOG_TIME 1000ULL
#define SPAWN_TIME 3000ULL

void app_timer_worker(void *arg) {
    atomic_bool *running = (atomic_bool *)arg;
    if (!running) {
        return;
    }

    char self_path[4096];
    bool has_self_path = process_get_self_path(self_path, sizeof(self_path));

    process_handle_t copy_1 = INVALID_PROC_HANDLE;
    process_handle_t copy_2 = INVALID_PROC_HANDLE;

    uint64_t now = clock_get_monotonic_ms();
    uint64_t next_inc_ms = now + INCREMENT_TIME;
    uint64_t next_log_ms = now + LOG_TIME;
    uint64_t next_spawn_ms = now + SPAWN_TIME;
    bool was_leader = false;

    while (atomic_load(running)) {
        now = clock_get_monotonic_ms();

        process_is_running(&copy_1);
        process_is_running(&copy_2);

        while (now >= next_inc_ms) {
            counter_add(1);
            next_inc_ms += INCREMENT_TIME;
        }

        if (leader_try_acquire()) {
            if (!was_leader) {
                next_log_ms = now + LOG_TIME;
                next_spawn_ms = now + SPAWN_TIME;
                was_leader = true;
            }

            if (now >= next_log_ms) {
                int64_t val = 0;
                if (counter_get(&val)) {
                    logger_write_counter(val);
                }
                
                next_log_ms += LOG_TIME;
                if (next_log_ms <= now) {
                    next_log_ms = now + LOG_TIME;
                }
            }

            if (now >= next_spawn_ms) {
                if (has_self_path) {
                    app_spawn_copy(self_path, "--copy1", "COPY_1", &copy_1);
                    app_spawn_copy(self_path, "--copy2", "COPY_2", &copy_2);
                } 
                else {
                    logger_write_error("Timer", "failed to resolve executable path");
                }

                next_spawn_ms += SPAWN_TIME;
                if (next_spawn_ms <= now) {
                    next_spawn_ms = now + SPAWN_TIME;
                }
            }
        }

        thread_sleep_ms(20);
    }

    process_close(&copy_1);
    process_close(&copy_2);
    leader_release();
}