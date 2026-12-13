#ifndef LAB5_FS_H
#define LAB5_FS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    char name[256];
    uint64_t size;
} fs_entry_t;

typedef struct {
    fs_entry_t *items;
    size_t count;
} fs_list_dir_t;

bool fs_file_size(const char *path, uint64_t *out_size);
bool fs_list_dir(const char *dir_path, fs_list_dir_t *out_list);
void fs_dir_list_free(fs_list_dir_t *list);
bool fs_default_save_dir(char *buf, size_t size);
bool fs_join_path(char *dst, size_t dst_size, const char *dir, const char *name);
void fs_format_size(uint64_t bytes, char *dst, size_t dst_size);

#endif // LAB5_FS_H