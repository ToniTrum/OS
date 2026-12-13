#include <stdio.h>

#include "client/internal.h"
#include "protocol.h"

void client_print_usage(const char *prog) {
    fprintf(
        stderr,
        "Usage: %s <%s://host[:port]/data/file> [options]\n"
        "Options:\n"
        "  --dir <path>    Directory to save downloaded file (default: user Downloads)\n"
        "  --out <path>    Explicit output file path (overrides --dir)\n"
        "  -h, --help      Show this message\n",
        prog,
        PROTOCOL_SCHEME
    );
}