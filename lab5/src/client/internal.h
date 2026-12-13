#ifndef LAB5_CLIENT_INTERNAL_H
#define LAB5_CLIENT_INTERNAL_H

#include <stdbool.h>

#include "client.h"
#include "protocol.h"

typedef struct {
    const char *uri;
    const char *save_dir;
    const char *out_path;
} client_config_t;

void client_print_usage(const char *prog);
bool client_parse_args(int argc, char **argv, client_config_t *cfg);
bool client_download(const protocol_uri_t *uri, const char *out_path);

#endif // LAB5_CLIENT_INTERNAL_H