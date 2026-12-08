// The console the house's terminal programs draw in: virtual terminal mode, its width, keys and the
// command palette (the Rust crate termconsole, which was the Go package termconsole; ATT-138).
//
// On Windows it is the real console; elsewhere termconsole_open refuses, termconsole_vt says
// whether a stream is a character device and termconsole_width is 80, as the Go's
// console_other.go.
#ifndef TERMCONSOLE_H
#define TERMCONSOLE_H

#include <base.h>
#include <stddef.h>
#include <stdint.h>

// A key with no name of its own, such as an F key or a left arrow (Go's OtherKey).
#define TERMCONSOLE_OTHER_KEY "other"

// The streams a program asks about.
enum termconsole_stream : uint8_t {
    termconsole_stdout,
    termconsole_stderr,
};

// The console a dashboard draws in, with the modes it found to put back.
struct termconsole_console {
    void *input;  // the standard input's handle (a HANDLE on Windows)
    void *output; // the standard output's handle
    uint32_t old_in;
    uint32_t old_out;
};

// Opens the console of standard input and output and puts it in the dashboard's modes. It leaves
// the mouse with the terminal, so a drag selects text and the world turns the wheel into arrow
// keys. Off Windows it refuses: the interactive dashboard runs on the home Windows terminals.
STATUS enum status termconsole_open(struct termconsole_console *c, struct error *err);
// Puts the console in the dashboard's modes again, after a palette or termconsole_restore. Input
// records are read on the caller's thread: there is no input thread to steal keys when the
// palette takes the console.
STATUS enum status termconsole_resume(const struct termconsole_console *c, struct error *err);
// Puts back the modes the console had when opened; a failure is ignored, as in Go.
void termconsole_restore(const struct termconsole_console *c);
// The window's columns and rows, 80 by 24 when the console can't say.
void termconsole_size(const struct termconsole_console *c, int32_t *cols, int32_t *rows);

// Key names, each a str of a static literal.
struct termconsole_keys {
    str items[64];
    size_t len;
};

// The keys pressed since the last call, without waiting: up to 64 input records, each key-down
// named by termconsole_key_name (a modifier held alone is left out). Off Windows: none.
STATUS enum status termconsole_keys(const struct termconsole_console *c, struct termconsole_keys *out, struct error *err);

// Asks the world for the app's command palette: a popup over the app's pane, drawn by the
// fzt-automate the world keeps running (FZTA-25), so no program starts for it and the console stays
// the app's. Each row is "<label>\t<action>"; the label is what is shown and searched. The action
// of the row picked is appended to picked, nothing when the palette was closed.
//
// It is a typed PickerOpen request to the world the calling process is in, on the caller's own
// pane: the world finds the pane, so nothing is read from the environment, and the pick comes back
// as a row's id, so no text is parsed (kb c-world-strangers-enforced, ORD-219).
STATUS enum status termconsole_palette(const struct termconsole_console *c, str title, const str *rows, size_t count,
                                       struct buf *picked, struct error *err);

// Whether the stream is a console, turning on its escape sequences if so (Go's VT). Off Windows,
// whether it is a character device.
bool termconsole_vt(enum termconsole_stream s);
// The console's width in columns, 80 when the stream has none (Go's Width); 80 off Windows.
int32_t termconsole_width(enum termconsole_stream s);

// The name of a key read from the console: "" for a modifier held alone, and
// TERMCONSOLE_OTHER_KEY for a real key with no name here, so an "any key" prompt hears every key a
// person would press. vk is the virtual-key code, ch the UTF-16 character and state the
// control-key state, as a Windows key event gives them (Go's keyName). A one-character name lives
// in a static table, so every name returned is static.
str termconsole_key_name(uint16_t vk, uint16_t ch, uint32_t state);

// Go's syscall.EscapeArg: s quoted for a Windows command line, as the C runtime reads one back,
// appended to out.
void termconsole_escape_arg(str s, struct buf *out);
// A program path as a command line takes it, appended to out (Go's QuoteProgram): quoted as
// termconsole_escape_arg quotes on Windows, as it is elsewhere.
void termconsole_quote_program(str path, struct buf *out);

#endif
