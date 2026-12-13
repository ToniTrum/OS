#include <stdio.h>

#include "protocol.h"
#include "server/internal.h"

void server_print_usage(const char *prog) {
    fprintf(
        stderr,
        "Usage: %s [options]\n"
        "Options:\n"
        "  --host <addr>   Bind address (default: %s)\n"
        "  --port <port>   Listen port (default: %u)\n"
        "  --dir <path>    Directory with files for /data (default: %s)\n"
        "  -h, --help      Show this message\n",
        prog,
        SERVER_DEFAULT_HOST,
        (unsigned int)PROTOCOL_DEFAULT_PORT,
        SERVER_DEFAULT_DIR
    );
}