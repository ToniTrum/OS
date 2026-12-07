#include <windows.h>
#include <string.h>

#include "logger/internal.h"

bool logger_append(const char *path, const char *text) {
    if (!path || !text) {
        return false;
    }

    HANDLE h_file = CreateFileA(
        path,
        FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (h_file == INVALID_HANDLE_VALUE) {
        return false;
    }

    DWORD len = (DWORD)strlen(text);
    DWORD written = 0;
    BOOL ok = WriteFile(h_file, text, len, &written, NULL);

    CloseHandle(h_file);
    return ok && (written == len);
}