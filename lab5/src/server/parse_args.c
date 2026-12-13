#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "protocol.h"
#include "server/internal.h"

static bool parse_port_arg(const char *str, uint16_t *out_port) {
    if (!str || *str == '\0') {
        return false;
    }

    errno = 0;
    char *end = NULL;
    long val = strtol(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0' || val <= 0 || val > 65535L) {
        return false;
    }

    *out_port = (uint16_t)val;
    return true;
}

bool server_parse_args(int argc, char **argv, server_config_t *cfg) {
    if (!cfg) {
        return false;
    }

    cfg->host = SERVER_DEFAULT_HOST;
    cfg->data_dir = SERVER_DEFAULT_DIR;
    cfg->port = (uint16_t)PROTOCOL_DEFAULT_PORT;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            return false;
        }
        if (strcmp(argv[i], "--host") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            cfg->host = argv[++i];
        } 
        else if (strcmp(argv[i], "--port") == 0) {
            if (i + 1 >= argc || !parse_port_arg(argv[++i], &cfg->port)) {
                return false;
            }
        } 
        else if (strcmp(argv[i], "--dir") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            cfg->data_dir = argv[++i];
        } 
        else {
            return false;
        }
    }

    return true;
}