use super::*;

/// Go's TestKeyNames, case for case.
#[test]
fn key_names() {
    const LEFT: u16 = 0x25;
    const SHIFT: u16 = 0x10;
    const F5: u16 = 0x74;
    const CTRL: u32 = 0x0008;
    for (vk, ch, state, want) in [
        (0x51, b'q' as u16, 0, "q"),
        (0x43, 3, CTRL, "q"),
        (0x26, 0, 0, "up"),
        (0x0d, 13, 0, "enter"),
        (0x1b, 27, 0, "escape"),
        (LEFT, 0, 0, OTHER_KEY),
        (F5, 0, 0, OTHER_KEY),
        (0xc0, 0xe9, 0, OTHER_KEY),
        (SHIFT, 0, 0, ""),
        (0x11, 0, 0, ""),
        (0x12, 0, 0, ""),
    ] {
        assert_eq!(key_name(vk, ch, state), want, "key_name({vk:#x}, {ch:#x})");
    }
}

/// Go's syscall.EscapeArg, for the forms its tests give.
#[test]
fn escape_args() {
    for (s, want) in [
        ("", "\"\""),
        ("a", "a"),
        ("a b", "\"a b\""),
        ("a\tb", "\"a\tb\""),
        (r"C:\Program Files\x.exe", r#""C:\Program Files\x.exe""#),
        (r"C:\x.exe", r"C:\x.exe"),
        ("a\"b", "a\\\"b"),
        ("a\\\"b", "a\\\\\\\"b"),
        ("a b\\", "\"a b\\\\\""),
        ("a \"b\" \\", "\"a \\\"b\\\" \\\\\""),
    ] {
        assert_eq!(escape_arg(s), want, "escape_arg({s:?})");
    }
}
