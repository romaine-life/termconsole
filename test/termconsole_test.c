// The Rust's unit tests (rust/src/tests.rs, Go's carried over one for one), and the palette's rows
// and answers.
#include "../src/termconsole_internal.h"

#include <ammon_test.h>
#include <language.h>

// Go's TestKeyNames, case for case.
TEST(key_names) {
    const uint16_t left = 0x25;
    const uint16_t shift = 0x10;
    const uint16_t f5 = 0x74;
    const uint32_t ctrl = 0x0008;
    struct {
        uint16_t vk;
        uint16_t ch;
        uint32_t state;
        str want;
    } cases[] = {
        {0x51, 'q', 0, STR("q")},
        {0x43, 3, ctrl, STR("q")},
        {0x26, 0, 0, STR("up")},
        {0x0d, 13, 0, STR("enter")},
        {0x1b, 27, 0, STR("escape")},
        {left, 0, 0, STR(TERMCONSOLE_OTHER_KEY)},
        {f5, 0, 0, STR(TERMCONSOLE_OTHER_KEY)},
        {0xc0, 0xe9, 0, STR(TERMCONSOLE_OTHER_KEY)},
        {shift, 0, 0, STR("")},
        {0x11, 0, 0, STR("")},
        {0x12, 0, 0, STR("")},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        EXPECT_STR_EQ(termconsole_key_name(cases[i].vk, cases[i].ch, cases[i].state), cases[i].want);
    }
}

// Go's syscall.EscapeArg, for the forms its tests give.
TEST(escape_args) {
    struct {
        str s;
        str want;
    } cases[] = {
        {STR(""), STR("\"\"")},
        {STR("a"), STR("a")},
        {STR("a b"), STR("\"a b\"")},
        {STR("a\tb"), STR("\"a\tb\"")},
        {STR("C:\\Program Files\\x.exe"), STR("\"C:\\Program Files\\x.exe\"")},
        {STR("C:\\x.exe"), STR("C:\\x.exe")},
        {STR("a\"b"), STR("a\\\"b")},
        {STR("a\\\"b"), STR("a\\\\\\\"b")},
        {STR("a b\\"), STR("\"a b\\\\\"")},
        {STR("a \"b\" \\"), STR("\"a \\\"b\\\" \\\\\"")},
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        struct buf out;
        buf_init(&out, alloc_heap());
        termconsole_escape_arg(cases[i].s, &out);
        EXPECT_STR_EQ(buf_str(&out), cases[i].want);
        buf_drop(&out);
    }
}

// A row is its label, a tab and its action; a row with no tab is all label.
TEST(palette_rows_split_at_the_first_tab) {
    str label;
    str action;
    termconsole_row_split(STR("Pause / resume the desk\tpause"), &label, &action);
    EXPECT_STR_EQ(label, STR("Pause / resume the desk"));
    EXPECT_STR_EQ(action, STR("pause"));
    termconsole_row_split(STR("a\tb\tc"), &label, &action);
    EXPECT_STR_EQ(label, STR("a"));
    EXPECT_STR_EQ(action, STR("b\tc"));
    termconsole_row_split(STR("alone"), &label, &action);
    EXPECT_STR_EQ(label, STR("alone"));
    EXPECT_STR_EQ(action, STR(""));
}

static const str rows[] = {STR("Pause\tpause"), STR("Browse the archive\thistory"), STR("Live\tlive")};

// The picker answers a row's id, which is its place among the rows; its action is the pick.
TEST(the_row_answered_is_its_action) {
    struct lang_picker_answer answer = {0};
    lang_picker_answer_set_row(&answer, 1);
    struct buf picked;
    buf_init(&picked, alloc_heap());
    struct error err;
    CHECK_EQ(termconsole_picked(&answer, rows, 3, &picked, &err), status_ok);
    EXPECT_STR_EQ(buf_str(&picked), STR("history"));
    buf_drop(&picked);
}

// A cancel, or an answer with nothing in it, is the palette closed: nothing picked.
TEST(a_closed_palette_picks_nothing) {
    struct lang_picker_answer answer = {0};
    struct buf picked;
    buf_init(&picked, alloc_heap());
    struct error err;
    CHECK_EQ(termconsole_picked(&answer, rows, 3, &picked, &err), status_ok);
    EXPECT_EQ(picked.len, 0);
    struct lang_done done = {0};
    lang_picker_answer_set_cancelled(&answer, &done);
    CHECK_EQ(termconsole_picked(&answer, rows, 3, &picked, &err), status_ok);
    EXPECT_EQ(picked.len, 0);
    buf_drop(&picked);
}

// An id past the rows is the picker's mistake, said as one.
TEST(an_answer_past_the_rows_is_an_error) {
    struct lang_picker_answer answer = {0};
    lang_picker_answer_set_row(&answer, 3);
    struct buf picked;
    buf_init(&picked, alloc_heap());
    struct error err;
    CHECK_EQ(termconsole_picked(&answer, rows, 3, &picked, &err), status_failed);
    EXPECT_CONTAINS(error_text(&err), "row 3");
    buf_drop(&picked);
}

// Off a console (a test's output is a pipe or a file), the width is 80.
TEST(width_off_a_console_is_80) {
    struct error err;
    (void)err;
    if (!termconsole_vt(termconsole_stderr)) {
        EXPECT_EQ(termconsole_width(termconsole_stderr), 80);
    }
}
