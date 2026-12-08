// house: os
// termconsole's calls into the OS, its one file that makes them (kb c-world-platforms, the
// exception for a small library whose Rust called the OS directly): the console's modes, its size
// and its input records on Windows (the Rust's windows.rs, Go's console_windows.go), and the
// character-device check elsewhere (other.rs, console_other.go).
#include "termconsole_internal.h"

#ifdef _WIN32

#include <windows.h>

// The OS's last error in words, after what.
static void termconsole_os_error(struct error *err, const char *what) {
    DWORD code = GetLastError();
    wchar_t text[512];
    DWORD n = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code, 0, text,
                             (DWORD)(sizeof text / sizeof text[0]), nullptr);
    while (n > 0 && (text[n - 1] == L'\r' || text[n - 1] == L'\n' || text[n - 1] == L' ' || text[n - 1] == L'.')) {
        n--;
    }
    char utf8[1024];
    int m = n == 0 ? 0 : WideCharToMultiByte(CP_UTF8, 0, text, (int)n, utf8, (int)sizeof utf8, nullptr, nullptr);
    error_set(err, "%s%s%.*s (os error %lu)", what, what[0] != '\0' ? ": " : "", m, utf8, (unsigned long)code);
}

static HANDLE termconsole_handle(intptr_t h) {
    return (HANDLE)h;
}

STATUS enum status termconsole_open(struct termconsole_console *c, struct error *err) {
    *c = (struct termconsole_console){
        .input = (intptr_t)GetStdHandle(STD_INPUT_HANDLE),
        .output = (intptr_t)GetStdHandle(STD_OUTPUT_HANDLE),
    };
    DWORD mode = 0;
    if (GetConsoleMode(termconsole_handle(c->input), &mode) == 0) {
        termconsole_os_error(err, "open dashboard input");
        return status_failed;
    }
    c->old_in = mode;
    if (GetConsoleMode(termconsole_handle(c->output), &mode) == 0) {
        termconsole_os_error(err, "open dashboard output");
        return status_failed;
    }
    c->old_out = mode;
    return termconsole_resume(c, err);
}

STATUS enum status termconsole_resume(const struct termconsole_console *c, struct error *err) {
    if (SetConsoleMode(termconsole_handle(c->input), ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT) == 0) {
        termconsole_os_error(err, "");
        return status_failed;
    }
    if (SetConsoleMode(termconsole_handle(c->output), c->old_out | ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0) {
        termconsole_os_error(err, "");
        return status_failed;
    }
    return status_ok;
}

void termconsole_restore(const struct termconsole_console *c) {
    SetConsoleMode(termconsole_handle(c->input), c->old_in);
    SetConsoleMode(termconsole_handle(c->output), c->old_out);
}

void termconsole_size(const struct termconsole_console *c, int32_t *cols, int32_t *rows) {
    CONSOLE_SCREEN_BUFFER_INFO info = {0};
    if (GetConsoleScreenBufferInfo(termconsole_handle(c->output), &info) == 0) {
        *cols = 80;
        *rows = 24;
        return;
    }
    *cols = (int32_t)info.srWindow.Right - info.srWindow.Left + 1;
    *rows = (int32_t)info.srWindow.Bottom - info.srWindow.Top + 1;
}

STATUS enum status termconsole_keys(const struct termconsole_console *c, struct termconsole_keys *out, struct error *err) {
    out->len = 0;
    DWORD n = 0;
    if (GetNumberOfConsoleInputEvents(termconsole_handle(c->input), &n) == 0) {
        termconsole_os_error(err, "");
        return status_failed;
    }
    if (n == 0) {
        return status_ok;
    }
    INPUT_RECORD records[64] = {0};
    DWORD read = 0;
    if (ReadConsoleInputW(termconsole_handle(c->input), records, n < 64 ? n : 64, &read) == 0) {
        termconsole_os_error(err, "");
        return status_failed;
    }
    for (DWORD i = 0; i < read; i++) {
        const INPUT_RECORD *r = &records[i];
        if (r->EventType != KEY_EVENT || !r->Event.KeyEvent.bKeyDown) {
            continue;
        }
        const KEY_EVENT_RECORD *k = &r->Event.KeyEvent;
        str key = termconsole_key_name(k->wVirtualKeyCode, k->uChar.UnicodeChar, k->dwControlKeyState);
        if (key.len > 0) {
            out->items[out->len++] = key;
        }
    }
    return status_ok;
}

static HANDLE termconsole_stream_handle(enum termconsole_stream s) {
    switch (s) {
    case termconsole_stdout:
        return GetStdHandle(STD_OUTPUT_HANDLE);
    case termconsole_stderr:
        return GetStdHandle(STD_ERROR_HANDLE);
    }
    return INVALID_HANDLE_VALUE;
}

bool termconsole_vt(enum termconsole_stream s) {
    HANDLE h = termconsole_stream_handle(s);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode) == 0) {
        return false;
    }
    SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    return true;
}

int32_t termconsole_width(enum termconsole_stream s) {
    CONSOLE_SCREEN_BUFFER_INFO info = {0};
    if (GetConsoleScreenBufferInfo(termconsole_stream_handle(s), &info) == 0) {
        return 80;
    }
    return (int32_t)info.srWindow.Right - info.srWindow.Left + 1;
}

#else

#include <sys/stat.h>
#include <unistd.h>

STATUS enum status termconsole_open(struct termconsole_console *c, struct error *err) {
    *c = (struct termconsole_console){0};
    error_set(err, "the interactive dashboard currently runs on the home Windows terminals; use activity snapshot "
                   "for a rendered frame");
    return status_failed;
}

STATUS enum status termconsole_resume(const struct termconsole_console *c, struct error *err) {
    (void)c;
    (void)err;
    return status_ok;
}

void termconsole_restore(const struct termconsole_console *c) {
    (void)c;
}

void termconsole_size(const struct termconsole_console *c, int32_t *cols, int32_t *rows) {
    (void)c;
    *cols = 80;
    *rows = 24;
}

STATUS enum status termconsole_keys(const struct termconsole_console *c, struct termconsole_keys *out, struct error *err) {
    (void)c;
    (void)err;
    out->len = 0;
    return status_ok;
}

static int termconsole_stream_fd(enum termconsole_stream s) {
    switch (s) {
    case termconsole_stdout:
        return STDOUT_FILENO;
    case termconsole_stderr:
        return STDERR_FILENO;
    }
    return -1;
}

bool termconsole_vt(enum termconsole_stream s) {
    struct stat st;
    return fstat(termconsole_stream_fd(s), &st) == 0 && S_ISCHR(st.st_mode);
}

int32_t termconsole_width(enum termconsole_stream s) {
    (void)s;
    return 80;
}

#endif
