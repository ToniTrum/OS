#include <stdio.h>
#include <string.h>

#include "client/internal.h"
#include "fs.h"
#include "net.h"
#include "protocol.h"
#include "signals.h"


int client_run(int argc, char **argv) {
    client_config_t cfg;
    if (!client_parse_args(argc, argv, &cfg)) {
        client_print_usage(argc > 0 ? argv[0] : "lab5_client");
        return 1;
    }

    protocol_uri_t uri;
    if (!protocol_parse_uri(cfg.uri, &uri)) {
        fprintf(stderr, "Invalid URI: %s\n", cfg.uri);
        fprintf(
            stderr,
            "Expected format: %s://host[:port]%s<filename>\n",
            PROTOCOL_SCHEME,
            PROTOCOL_DATA_PREFIX
        );

        return 1;
    }

    char out_path[1024];
    if (cfg.out_path) {
        int n = snprintf(out_path, sizeof(out_path), "%s", cfg.out_path);
        if (n <= 0 || (size_t)n >= sizeof(out_path)) {
            fprintf(stderr, "Output path is too long.\n");
            return 1;
        }
    }
    else {
        char save_dir[512];
        if (cfg.save_dir) {
            int n = snprintf(save_dir, sizeof(save_dir), "%s", cfg.save_dir);
            if (n <= 0 || (size_t)n >= sizeof(save_dir)) {
                fprintf(stderr, "Save directory path is too long.\n");
                return 1;
            }
        }
        else if (!fs_default_save_dir(save_dir, sizeof(save_dir))) {
            fprintf(stderr, "Cannot determine default save directory.\n");
            return 1;
        }

        if (!fs_join_path(out_path, sizeof(out_path), save_dir, uri.filename)) {
            fprintf(stderr, "Resulting output path is too long.\n");
            return 1;
        }
    }

    signals_init();

    if (!net_init()) {
        fprintf(stderr, "Failed to initialize networking.\n");
        return 1;
    }

    bool ok = client_download(&uri, out_path);
    net_cleanup();
    
    return ok ? 0 : 1;
}