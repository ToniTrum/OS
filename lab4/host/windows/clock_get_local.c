#include <windows.h>

#include "clock.h"

#define WINDOWS_TO_UNIX_EPOCH_SEC 11644473600ULL
#define TICKS_PER_SEC 10000000ULL

bool clock_get_local(clock_time_t *out_time) {
    if (!out_time) {
        return false;
    }

    SYSTEMTIME utc_st;
    SYSTEMTIME local_st;
    FILETIME ft;

    GetSystemTime(&utc_st);
    if (!SystemTimeToTzSpecificLocalTime(NULL, &utc_st, &local_st)) {
        return false;
    }
    if (!SystemTimeToFileTime(&utc_st, &ft)) {
        return false;
    }

    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;

    out_time->year = local_st.wYear;
    out_time->month = local_st.wMonth;
    out_time->day = local_st.wDay;
    out_time->hour = local_st.wHour;
    out_time->minute = local_st.wMinute;
    out_time->second = local_st.wSecond;
    out_time->epoch_sec = (int64_t)(uli.QuadPart / TICKS_PER_SEC - WINDOWS_TO_UNIX_EPOCH_SEC);
    
    return true;
}