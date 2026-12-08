// Key names, command-line quoting and the command palette (the Rust's lib.rs and palette.rs).
#include "termconsole_internal.h"

#include <language.h>
#include <platform.h>

// One byte per ASCII character, so a one-character key name is a static str.
static const char termconsole_ascii[128] = {
    0,   1,   2,   3,   4,   5,   6,   7,   8,   9,   10,  11,  12,  13,  14,  15,  16,  17,  18,
    19,  20,  21,  22,  23,  24,  25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,  36,  37,
    38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,  50,  51,  52,  53,  54,  55,  56,
    57,  58,  59,  60,  61,  62,  63,  64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,
    76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87,  88,  89,  90,  91,  92,  93,  94,
    95,  96,  97,  98,  99,  100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113,
    114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
};

str termconsole_key_name(uint16_t vk, uint16_t ch, uint32_t state) {
    if (vk == 0x43 && (state & 0x0c) != 0) {
        return STR("q");
    }
    switch (vk) {
    case 0x26:
        return STR("up");
    case 0x28:
        return STR("down");
    case 0x21:
        return STR("pageup");
    case 0x22:
        return STR("pagedown");
    case 0x24:
        return STR("home");
    case 0x23:
        return STR("end");
    case 0x0d:
        return STR("enter");
    case 0x1b:
        return STR("escape");
    case 0x00:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x14:
    case 0x5b:
    case 0x5c:
    case 0x90:
    case 0x91:
    case 0xa0:
    case 0xa1:
    case 0xa2:
    case 0xa3:
    case 0xa4:
    case 0xa5:
        return STR("");
    default:
        break;
    }
    if (ch > 0 && ch < 128) {
        return str_slice((str){termconsole_ascii, sizeof termconsole_ascii}, ch, 1);
    }
    return STR(TERMCONSOLE_OTHER_KEY);
}

static void termconsole_put_repeat(struct buf *out, char c, size_t n) {
    for (size_t i = 0; i < n; i++) {
        buf_put_byte(out, c);
    }
}

void termconsole_escape_arg(str s, struct buf *out) {
    if (s.len == 0) {
        buf_put(out, STR("\"\""));
        return;
    }
    bool needs_backslash = false;
    bool has_space = false;
    for (size_t i = 0; i < s.len; i++) {
        char c = s.ptr[i];
        needs_backslash = needs_backslash || c == '"' || c == '\\';
        has_space = has_space || c == ' ' || c == '\t';
    }
    if (!needs_backslash && !has_space) {
        buf_put(out, s);
        return;
    }
    if (!needs_backslash) {
        buf_put_byte(out, '"');
        buf_put(out, s);
        buf_put_byte(out, '"');
        return;
    }
    if (has_space) {
        buf_put_byte(out, '"');
    }
    size_t slashes = 0;
    for (size_t i = 0; i < s.len; i++) {
        char c = s.ptr[i];
        if (c == '\\') {
            slashes++;
        } else if (c == '"') {
            termconsole_put_repeat(out, '\\', slashes + 1);
            slashes = 0;
        } else {
            slashes = 0;
        }
        buf_put_byte(out, c);
    }
    if (has_space) {
        termconsole_put_repeat(out, '\\', slashes);
        buf_put_byte(out, '"');
    }
}

void termconsole_quote_program(str path, struct buf *out) {
#ifdef _WIN32
    termconsole_escape_arg(path, out);
#else
    buf_put(out, path);
#endif
}

// ---- the command palette

void termconsole_row_split(str row, str *label, str *action) {
    size_t tab = str_find(row, STR("\t"));
    *label = str_slice(row, 0, tab);
    *action = tab < row.len ? str_slice(row, tab + 1, row.len) : STR("");
}

STATUS enum status termconsole_picked(const struct lang_picker_answer *answer, const str *rows, size_t count,
                                      struct buf *picked, struct error *err) {
    const uint32_t *row = lang_picker_answer_get_row(answer);
    if (row == nullptr) {
        return status_ok; // cancelled, or no answer: the palette was closed
    }
    if (*row >= count) {
        error_set(err, "command palette: the picker answered row %lu, which is no row of the palette",
                  (unsigned long)*row);
        return status_failed;
    }
    str label;
    str action;
    termconsole_row_split(rows[*row], &label, &action);
    buf_put(picked, action);
    return status_ok;
}

// The picker's words: fzt reads the sessions role's rows (depth, then name, description, hint, id
// and tags) as a tree, searches a row's name, and prints its id (music-core's palette's FIELDS).
static void termconsole_picker_args(struct allocator *a, str title, struct lang_strs *args) {
    lang_strs_push(a, args, STR("pick"));
    lang_strs_push(a, args, STR("--layout=reverse"));
    lang_strs_push(a, args, STR("--border"));
    struct buf t;
    buf_init(&t, a);
    buf_put(&t, STR("--title="));
    buf_put(&t, title);
    lang_strs_push(a, args, buf_str(&t));
    buf_drop(&t);
    lang_strs_push(a, args, STR("--tiered"));
    lang_strs_push(a, args, STR("--nth=1"));
    lang_strs_push(a, args, STR("--accept-nth=4"));
}

STATUS enum status termconsole_palette(const struct termconsole_console *c, str title, const str *rows, size_t count,
                                       struct buf *picked, struct error *err) {
    (void)c;
    struct allocator *a = alloc_heap();
    struct platform_caller_facts f;
    platform_caller_facts(a, &f);
    struct lang_caller_facts facts = {
        .tty = buf_str(&f.tty),
        .working_directory = buf_str(&f.working_directory),
        .parent_pids = {f.parent_pids.items, f.parent_pids.len},
        .pid = f.pid,
    };
    struct lang_mine mine;
    struct lang_world_error werr;
    enum status st = lang_world_connect_caller(a, buf_str(&f.ix), &facts, &mine, &werr);
    platform_caller_facts_drop(&f);
    if (st != status_ok) {
        error_set(err, "command palette: %s", werr.text.text);
        return status_failed;
    }
    if (!mine.has_pane) {
        lang_world_close(mine.world);
        lang_mine_drop(&mine);
        error_set(err, "the command palette opens in the world, and this isn't running in a world's pane");
        return status_failed;
    }

    // Built owned, every part from a, so lang_clear frees it whole.
    struct lang_picker_open open = {0};
    open.target = lang_new(a, &lang_target_desc);
    lang_target_set_caller(open.target, lang_new(a, &lang_caller_desc));
    open.has_border_lines = true;
    open.border_lines = lang_str_copy(a, STR("none"));
    open.capability = lang_str_copy(a, STR("fzt-automate"));
    termconsole_picker_args(a, title, &open.args);
    for (size_t i = 0; i < count; i++) {
        struct lang_row *row = lang_list_push(a, &lang_row_desc, &open.rows);
        str label;
        str action;
        termconsole_row_split(rows[i], &label, &action);
        row->name = lang_str_copy(a, label);
        row->id = (uint32_t)i;
    }

    struct lang_picker_answer *answer = nullptr;
    st = lang_world_picker_open(mine.world, &open, &answer, &werr);
    lang_clear(a, &lang_picker_open_desc, &open);
    lang_world_close(mine.world);
    lang_mine_drop(&mine);
    if (st != status_ok) {
        error_set(err, "command palette: %s", werr.text.text);
        return status_failed;
    }
    st = termconsole_picked(answer, rows, count, picked, err);
    lang_free(a, &lang_picker_answer_desc, answer);
    return st;
}
