#include <string.h>

#include "client/internal.h"

bool client_parse_args(int argc, char **argv, client_config_t *cfg) {
    if (!cfg) {
        return false;
    }

    cfg->uri = NULL;
    cfg->save_dir = NULL;
    cfg->out_path = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            return false;
        }
        if (strcmp(argv[i], "--dir") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            cfg->save_dir = argv[++i];
        } 
        else if (strcmp(argv[i], "--out") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            cfg->out_path = argv[++i];
        } 
        else if (argv[i][0] == '-') {
            return false;
        } 
        else if (!cfg->uri) {
            cfg->uri = argv[i];
        } 
        else {
            return false;
        }
    }

    return cfg->uri != NULL;
}