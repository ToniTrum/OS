#include "signals.h"
#include "internal.h"

volatile LONG g_stop_requested = 0;

static BOOL WINAPI console_ctrl_handler(DWORD ctrl_type) {
    switch (ctrl_type) {
        case CTRL_C_EVENT:
        case CTRL_BREAK_EVENT:
        case CTRL_CLOSE_EVENT:
            InterlockedExchange(&g_stop_requested, 1);
            return TRUE;
        default:
            return FALSE;
    }
}

void signals_init(void) {
    SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
}