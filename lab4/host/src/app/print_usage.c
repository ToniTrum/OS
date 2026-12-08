#include <stdio.h>

#include "app/internal.h"

void app_print_usage(const char *prog) {
    fprintf(
        stderr,
        "Usage: %s <serial_port> [options]\n"
        "Options:\n"
        "  --baud <rate>       Baud rate (default: %u)\n"
        "  --dir <path>        Directory for log files (default: .)\n"
        "  --demo-hour <sec>   Demo mode: hourly bucket duration in seconds\n"
        "  --demo-day <sec>    Demo mode: daily bucket duration in seconds\n"
        "  -h, --help          Show this message\n",
        prog,
        APP_DEFAULT_BAUD_RATE
    );
}