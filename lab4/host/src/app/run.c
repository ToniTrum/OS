#include <stdio.h>

#include "aggregator.h"
#include "app/internal.h"
#include "clock.h"
#include "serial.h"
#include "signals.h"

int app_run(int argc, char **argv) {
    app_config_t cfg;
    if (!app_parse_args(argc, argv, &cfg)) {
        app_print_usage(argc > 0 ? argv[0] : "lab4");
        return 1;
    }

    signals_init();

    serial_port_t port;
    if (!serial_open(&port, cfg.port_name, cfg.baud_rate)) {
        fprintf(stderr, "Failed to open serial port: %s\n", cfg.port_name);
        return 1;
    }

    aggregator_t agg;
    if (!aggregator_init(&agg, cfg.log_dir, cfg.demo_hour_sec, cfg.demo_day_sec)) {
        fprintf(stderr, "Failed to initialize log files in: %s\n", cfg.log_dir);
        serial_close(&port);
        return 1;
    }

    printf("Listening on %s (%u baud). Press Ctrl+C to stop and sort logs.\n", cfg.port_name, cfg.baud_rate);
    if (cfg.demo_hour_sec > 0 || cfg.demo_day_sec > 0) {
        printf(
            "Demo mode active: hour=%lld s, day=%lld s\n",
            (long long)cfg.demo_hour_sec,
            (long long)cfg.demo_day_sec
        );
    }

    char line[64];
    while (!signals_stop_requested()) {
        int rc = serial_read_line(&port, line, sizeof(line), APP_READ_TIMEOUT_MS);
        if (rc == 0) {
            continue;
        }
        if (rc < 0) {
            if (!signals_stop_requested()) {
                fprintf(stderr, "Serial port disconnected or read error.\n");
            }
            break;
        }

        double temp_c = 0.0;
        if (!app_parse_temperature(line, &temp_c)) {
            continue;
        }

        clock_time_t now;
        if (!clock_get_local(&now)) {
            continue;
        }

        if (!aggregator_push(&agg, &now, temp_c)) {
            fprintf(stderr, "Failed to write measurement to log.\n");
            break;
        }
    }

    printf("\nStopping... finalizing and sorting logs.\n");
    serial_close(&port);

    clock_time_t end_time;
    const clock_time_t *end_ptr = clock_get_local(&end_time) ? &end_time : NULL;
    aggregator_close(&agg, end_ptr);

    printf("Done.\n");
    return 0;
}