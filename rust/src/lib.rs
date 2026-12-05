//! The console the house's terminal programs draw in: virtual terminal mode, its width,
//! keys and the palette. The Go package termconsole in Rust (ATT-138, part of ATT-52); the
//! Go stays beside it in this repository while Go programs (feed, home-sync) import it.
//!
//! On Windows it is the real console; elsewhere [`Console::open`] refuses, [`vt`] says
//! whether a stream is a character device and [`width`] is 80, as the Go's
//! console_other.go.

#[cfg(not(windows))]
mod other;
mod palette;
#[cfg(windows)]
mod windows;

#[cfg(not(windows))]
pub use other::{Console, quote_program, vt, width};
#[cfg(windows)]
pub use windows::{Console, quote_program, vt, width};

/// A key with no name of its own, such as an F key or a left arrow (Go's `OtherKey`).
pub const OTHER_KEY: &str = "other";

/// A console call's failure.
pub type Error = Box<dyn std::error::Error + Send + Sync>;

/// The name of a key read from the console: "" for a modifier held alone, and
/// [`OTHER_KEY`] for a real key with no name here, so an "any key" prompt hears every key a
/// person would press. `vk` is the virtual-key code, `ch` the UTF-16 character and `state`
/// the control-key state, as a Windows key event gives them (Go's `keyName`).
pub fn key_name(vk: u16, ch: u16, state: u32) -> String {
    if vk == 0x43 && state & 0x0c != 0 {
        return "q".to_string();
    }
    let named = match vk {
        0x26 => "up",
        0x28 => "down",
        0x21 => "pageup",
        0x22 => "pagedown",
        0x24 => "home",
        0x23 => "end",
        0x0d => "enter",
        0x1b => "escape",
        0x00 | 0x10 | 0x11 | 0x12 | 0x14 | 0x5b | 0x5c | 0x90 | 0x91 | 0xa0 | 0xa1 | 0xa2
        | 0xa3 | 0xa4 | 0xa5 => "",
        _ if ch > 0 && ch < 128 => return char::from(ch as u8).to_string(),
        _ => OTHER_KEY,
    };
    named.to_string()
}

/// Go's `syscall.EscapeArg`: `s` quoted for a Windows command line, as the C runtime reads
/// one back.
pub fn escape_arg(s: &str) -> String {
    if s.is_empty() {
        return "\"\"".to_string();
    }
    let b = s.as_bytes();
    let needs_backslash = b.iter().any(|&c| c == b'"' || c == b'\\');
    let has_space = b.iter().any(|&c| c == b' ' || c == b'\t');
    if !needs_backslash && !has_space {
        return s.to_string();
    }
    if !needs_backslash {
        return format!("\"{s}\"");
    }
    let mut out = String::with_capacity(s.len() + 2);
    if has_space {
        out.push('"');
    }
    let mut slashes = 0;
    for c in s.chars() {
        match c {
            '\\' => slashes += 1,
            '"' => {
                out.extend(std::iter::repeat_n('\\', slashes + 1));
                slashes = 0;
            }
            _ => slashes = 0,
        }
        out.push(c);
    }
    if has_space {
        out.extend(std::iter::repeat_n('\\', slashes));
        out.push('"');
    }
    out
}

#[cfg(test)]
mod tests;

#[cfg(test)]
mod compare;
