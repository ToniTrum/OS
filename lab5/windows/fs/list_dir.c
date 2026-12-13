#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

    char pattern[1024];
    int n = snprintf(pattern, sizeof(pattern), "%s\\*", dir_path);
    if (n < 0 || (size_t)n >= sizeof(pattern)) {
        return false;
    }

    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) {
        return GetLastError() == ERROR_FILE_NOT_FOUND;
    }

    size_t capacity = 0U;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            continue;
        }

        size_t name_len = strlen(fd.cFileName);
        if (name_len == 0U || name_len >= sizeof(out_list->items[0].name)) {
            continue;
        }

        if (out_list->count == capacity) {
            size_t new_cap = (capacity == 0U) ? 16U : capacity * 2U;
            fs_entry_t *tmp = realloc(out_list->items, new_cap * sizeof(*tmp));
            if (!tmp) {
                FindClose(h);
                fs_dir_list_free(out_list);
                return false;
            }
            out_list->items = tmp;
            capacity = new_cap;
        }

        memcpy(out_list->items[out_list->count].name, fd.cFileName, name_len + 1U);
        out_list->items[out_list->count].size =
            ((uint64_t)fd.nFileSizeHigh << 32) | (uint64_t)fd.nFileSizeLow;
        out_list->count++;
    } while (FindNextFileA(h, &fd));

    FindClose(h);

    if (out_list->count > 1U) {
        qsort(out_list->items, out_list->count, sizeof(out_list->items[0]), compare_entries);
    }
    return true;
}