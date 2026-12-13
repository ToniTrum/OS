#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "fs.h"

static int compare_entries(const void *a, const void *b) {
    const fs_entry_t *ea = (const fs_entry_t *)a;
    const fs_entry_t *eb = (const fs_entry_t *)b;
    return strcmp(ea->name, eb->name);
}

bool fs_list_dir(const char *dir_path, fs_list_dir_t *out_list) {
    if (!dir_path || !out_list) {
        return false;
    }

    out_list->items = NULL;
    out_list->count = 0U;

    DIR *dir = opendir(dir_path);
    if (!dir) {
        return false;
    }

    size_t capacity = 0U;
    struct dirent *ent;

    while ((ent = readdir(dir)) != NULL) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }

        size_t name_len = strlen(ent->d_name);
        if (name_len == 0U || name_len >= sizeof(out_list->items[0].name)) {
            continue;
        }

        char full_path[1024];
        int n = snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, ent->d_name);
        if (n < 0 || (size_t)n >= sizeof(full_path)) {
            continue;
        }

        struct stat st;
        if (stat(full_path, &st) != 0 || !S_ISREG(st.st_mode)) {
            continue;
        }

        if (out_list->count == capacity) {
            size_t new_cap = (capacity == 0U) ? 16U : capacity * 2U;
            fs_entry_t *tmp = realloc(out_list->items, new_cap * sizeof(*tmp));
            if (!tmp) {
                closedir(dir);
                fs_dir_list_free(out_list);
                return false;
            }
            
            out_list->items = tmp;
            capacity = new_cap;
        }

        memcpy(out_list->items[out_list->count].name, ent->d_name, name_len + 1U);
        out_list->items[out_list->count].size = (uint64_t)st.st_size;
        out_list->count++;
    }

    closedir(dir);

    if (out_list->count > 1U) {
        qsort(out_list->items, out_list->count, sizeof(out_list->items[0]), compare_entries);
    }
    return true;
}