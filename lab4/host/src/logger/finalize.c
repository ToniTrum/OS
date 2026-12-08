#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "logger/internal.h"

typedef struct {
    int64_t epoch_sec;
    size_t order;
    char line[LOGGER_RECORD_SIZE + 1U];
} log_entry_t;

static int compare_entries(const void *a, const void *b) {
    const log_entry_t *ea = (const log_entry_t *)a;
    const log_entry_t *eb = (const log_entry_t *)b;

    if (ea->epoch_sec < eb->epoch_sec) {
        return -1;
    }
    if (ea->epoch_sec > eb->epoch_sec) {
        return 1;
    }
    if (ea->order < eb->order) {
        return -1;
    }
    if (ea->order > eb->order) {
        return 1;
    }
    return 0;
}

bool logger_finalize(logger_t *log, const clock_time_t *now) {
    if (!log || !log->file) {
        return false;
    }

    if (log->count == 0U) {
        fclose(log->file);
        log->file = NULL;

        FILE *empty = fopen(log->path, "wb");
        if (!empty) {
            return false;
        }
        
        fclose(empty);
        log->head = 0U;
        
        return true;
    }

    log_entry_t *entries = malloc(log->count * sizeof(*entries));
    if (!entries) {
        fclose(log->file);
        log->file = NULL;
        return false;
    }

    size_t start = (log->head + log->capacity - log->count) % log->capacity;
    size_t kept = 0U;
    char raw[LOGGER_RECORD_SIZE + 1U];

    for (size_t i = 0; i < log->count; i++) {
        size_t slot_idx = (start + i) % log->capacity;
        long offset = (long)(LOGGER_HEADER_SIZE + slot_idx * LOGGER_RECORD_SIZE);

        if (fseek(log->file, offset, SEEK_SET) != 0) {
            continue;
        }
        if (fread(raw, 1U, LOGGER_RECORD_SIZE, log->file) != LOGGER_RECORD_SIZE) {
            continue;
        }
        raw[LOGGER_RECORD_SIZE] = '\0';

        size_t len = LOGGER_RECORD_SIZE;
        while (len > 0U && (raw[len - 1U] == '\n' || raw[len - 1U] == '\r' || raw[len - 1U] == ' ')) {
            raw[--len] = '\0';
        }

        int64_t rec_epoch = 0;
        if (!logger_parse_epoch(raw, &rec_epoch)) {
            continue;
        }
        if (log->retention_sec > 0 && now && (now->epoch_sec - rec_epoch) > log->retention_sec) {
            continue;
        }

        entries[kept].epoch_sec = rec_epoch;
        entries[kept].order = i;
        memcpy(entries[kept].line, raw, len + 1U);
        kept++;
    }

    fclose(log->file);
    log->file = NULL;

    if (kept > 1U) {
        qsort(entries, kept, sizeof(*entries), compare_entries);
    }

    char tmp_path[sizeof(log->path) + 8U];
    if (snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", log->path) >= (int)sizeof(tmp_path)) {
        free(entries);
        return false;
    }

    FILE *out = fopen(tmp_path, "wb");
    if (!out) {
        free(entries);
        return false;
    }

    bool write_ok = true;
    for (size_t i = 0; i < kept; i++) {
        if (fprintf(out, "%s\n", entries[i].line) < 0) {
            write_ok = false;
            break;
        }
    }

    if (fclose(out) != 0) {
        write_ok = false;
    }
    free(entries);

    if (!write_ok) {
        remove(tmp_path);
        return false;
    }

    remove(log->path);
    if (rename(tmp_path, log->path) != 0) {
        return false;
    }

    log->head = 0U;
    log->count = 0U;
    return true;
}