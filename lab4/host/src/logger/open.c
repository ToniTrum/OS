#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "logger/internal.h"

static void pack_line_into_slot(char slot[LOGGER_RECORD_SIZE], const char *line) {
    size_t len = strlen(line);
    while (len > 0U && (line[len - 1U] == '\n' || line[len - 1U] == '\r' || line[len - 1U] == ' ')) {
        len--;
    }
    if (len >= LOGGER_RECORD_SIZE) {
        len = LOGGER_RECORD_SIZE - 1U;
    }

    memset(slot, ' ', LOGGER_RECORD_SIZE);
    memcpy(slot, line, len);
    slot[LOGGER_RECORD_SIZE - 1U] = '\n';
}

static bool try_resume_ring(FILE *f, logger_t *log) {
    char header[LOGGER_HEADER_SIZE + 1U];
    if (fseek(f, 0L, SEEK_SET) != 0) {
        return false;
    }
    if (fread(header, 1U, LOGGER_HEADER_SIZE, f) != LOGGER_HEADER_SIZE) {
        return false;
    }
    if (header[LOGGER_HEADER_SIZE - 1U] != '\n') {
        return false;
    }
    header[LOGGER_HEADER_SIZE] = '\0';

    size_t head = 0;
    size_t count = 0;
    size_t cap = 0;
    if (sscanf(header, "#RING head=%zu count=%zu cap=%zu", &head, &count, &cap) != 3) {
        return false;
    }
    if (cap != log->capacity || head >= log->capacity || count > log->capacity) {
        return false;
    }

    if (fseek(f, 0L, SEEK_END) != 0) {
        return false;
    }
    long fsize = ftell(f);
    long min_size = (long)(LOGGER_HEADER_SIZE + count * LOGGER_RECORD_SIZE);
    if (fsize < min_size) {
        return false;
    }

    log->file = f;
    log->head = head;
    log->count = count;
    
    return true;
}

static bool rebuild_from_existing(FILE *f, logger_t *log) {
    char (*slots)[LOGGER_RECORD_SIZE] = malloc(log->capacity * sizeof(*slots));
    if (!slots) {
        fclose(f);
        return false;
    }

    rewind(f);

    size_t write_idx = 0;
    size_t kept = 0;
    char line[128];

    while (fgets(line, (int)sizeof(line), f)) {
        if (line[0] == '#') {
            continue;
        }
        
        int64_t epoch = 0;
        if (!logger_parse_epoch(line, &epoch)) {
            continue;
        }
        
        pack_line_into_slot(slots[write_idx], line);
        write_idx = (write_idx + 1U) % log->capacity;
        if (kept < log->capacity) {
            kept++;
        }
    }

    fclose(f);

    FILE *out = fopen(log->path, "w+b");
    if (!out) {
        free(slots);
        return false;
    }

    log->file = out;
    log->count = kept;
    log->head = (kept == log->capacity) ? 0U : kept;

    if (!logger_write_header(log)) {
        free(slots);
        fclose(out);
        log->file = NULL;
        
        return false;
    }

    size_t start = (write_idx + log->capacity - kept) % log->capacity;
    for (size_t i = 0; i < kept; i++) {
        size_t idx = (start + i) % log->capacity;
        if (fwrite(slots[idx], 1U, LOGGER_RECORD_SIZE, out) != LOGGER_RECORD_SIZE) {
            free(slots);
            fclose(out);
            log->file = NULL;
            
            return false;
        }
    }

    free(slots);
    return fflush(out) == 0;
}

bool logger_open(logger_t *log, const char *path, size_t capacity, int64_t retention_sec) {
    if (!log || !path || capacity == 0U) {
        return false;
    }

    memset(log, 0, sizeof(*log));
    if (snprintf(log->path, sizeof(log->path), "%s", path) >= (int)sizeof(log->path)) {
        return false;
    }
    log->capacity = capacity;
    log->retention_sec = retention_sec;

    FILE *existing = fopen(log->path, "r+b");
    if (existing) {
        if (try_resume_ring(existing, log)) {
            return true;
        }
        return rebuild_from_existing(existing, log);
    }

    FILE *created = fopen(log->path, "w+b");
    if (!created) {
        return false;
    }

    log->file = created;
    log->head = 0U;
    log->count = 0U;

    if (!logger_write_header(log)) {
        fclose(created);
        log->file = NULL;
        return false;
    }

    return true;
}