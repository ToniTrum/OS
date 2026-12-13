#include <stdlib.h>

#include "fs.h"

void fs_dir_list_free(fs_list_dir_t *list) {
    if (!list) {
        return;
    }

    free(list->items);
    list->items = NULL;
    list->count = 0U;
}