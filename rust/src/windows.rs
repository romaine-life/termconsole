//! The Windows console (Go's console_windows.go).

use std::io;
use std::os::windows::io::AsRawHandle;

use windows_sys::Win32::Foundation::HANDLE;
use windows_sys::Win32::System::Console::{
    CONSOLE_SCREEN_BUFFER_INFO, ENABLE_EXTENDED_FLAGS, ENABLE_VIRTUAL_TERMINAL_PROCESSING,
    ENABLE_WINDOW_INPUT, GetConsoleMode, GetConsoleScreenBufferInfo, GetNumberOfConsoleInputEvents,
    GetStdHandle, INPUT_RECORD, ReadConsoleInputW, STD_INPUT_HANDLE, STD_OUTPUT_HANDLE,
    SetConsoleMode,
};

use crate::{Error, escape_arg, key_name};

/// A program path as a Windows command line takes it (Go's `QuoteProgram`).
pub fn quote_program(path: &str) -> String {
    escape_arg(path)
}

/// The console a dashboard draws in, with the modes it found to put back.
pub struct Console {
    input: HANDLE,
    output: HANDLE,
    old_in: u32,
    old_out: u32,
}

fn last_error() -> io::Error {
    io::Error::last_os_error()
}

impl Console {
    /// Opens the console of standard input and output. It leaves the mouse with the
    /// terminal, so a drag selects text and tmux turns the wheel into arrow keys.
    pub fn open() -> Result<Console, Error> {
        // SAFETY: GetStdHandle takes a constant and returns a handle or INVALID_HANDLE_VALUE.
        let (input, output) = unsafe {
            (
                GetStdHandle(STD_INPUT_HANDLE),
                GetStdHandle(STD_OUTPUT_HANDLE),
            )
        };
        let mut c = Console {
            input,
            output,
            old_in: 0,
            old_out: 0,
        };
        // SAFETY: the handles came from GetStdHandle; the modes are written to our fields.
        if unsafe { GetConsoleMode(c.input, &mut c.old_in) } == 0 {
            return Err(format!("open dashboard input: {}", last_error()).into());
        }
        // SAFETY: as above.
        if unsafe { GetConsoleMode(c.output, &mut c.old_out) } == 0 {
            return Err(format!("open dashboard output: {}", last_error()).into());
        }
        c.resume()?;
        Ok(c)
    }

    /// Puts the console in the dashboard's modes again, after a palette or [`restore`].
    /// Input records are read on the UI thread: there is no input thread left to steal
    /// keys when the real fzt palette takes ownership of the console.
    ///
    /// [`restore`]: Console::restore
    pub fn resume(&self) -> Result<(), Error> {
        // SAFETY: the handles are the console's own.
        if unsafe { SetConsoleMode(self.input, ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT) } == 0 {
            return Err(last_error().into());
        }
        // SAFETY: as above.
        if unsafe { SetConsoleMode(self.output, self.old_out | 0x04) } == 0 {
            return Err(last_error().into());
        }
        Ok(())
    }

    /// Puts back the modes the console had when opened.
    pub fn restore(&self) {
        // SAFETY: the handles are the console's own; a failure is ignored, as in Go.
        unsafe {
            SetConsoleMode(self.input, self.old_in);
            SetConsoleMode(self.output, self.old_out);
        }
    }

    /// The window's columns and rows, 80 by 24 when the console can't say.
    pub fn size(&self) -> (i32, i32) {
        // SAFETY: the info is written to a zeroed struct of the right type.
        let mut info: CONSOLE_SCREEN_BUFFER_INFO = unsafe { std::mem::zeroed() };
        if unsafe { GetConsoleScreenBufferInfo(self.output, &mut info) } == 0 {
            return (80, 24);
        }
        let w = info.srWindow;
        (
            i32::from(w.Right - w.Left) + 1,
            i32::from(w.Bottom - w.Top) + 1,
        )
    }

    /// The keys pressed since the last call, without waiting: up to 64 input records, each
    /// key-down named by [`key_name`].
    pub fn keys(&self) -> Result<Vec<String>, Error> {
        let mut n = 0u32;
        // SAFETY: the count is written to n.
        if unsafe { GetNumberOfConsoleInputEvents(self.input, &mut n) } == 0 {
            return Err(last_error().into());
        }
        if n == 0 {
            return Ok(Vec::new());
        }
        // SAFETY: an INPUT_RECORD is plain data; zeroed is a valid value.
        let mut records: [INPUT_RECORD; 64] = unsafe { std::mem::zeroed() };
        let mut read = 0u32;
        // SAFETY: at most 64 records are written to the array of 64.
        if unsafe { ReadConsoleInputW(self.input, records.as_mut_ptr(), n.min(64), &mut read) } == 0
        {
            return Err(last_error().into());
        }
        let mut keys = Vec::new();
        for r in &records[..read as usize] {
            // KEY_EVENT, key down.
            if r.EventType != 1 {
                continue;
            }
            // SAFETY: EventType 1 says the union holds a KEY_EVENT_RECORD.
            let k = unsafe { r.Event.KeyEvent };
            if k.bKeyDown == 0 {
                continue;
            }
            // SAFETY: both union fields are a u16.
            let ch = unsafe { k.uChar.UnicodeChar };
            let key = key_name(k.wVirtualKeyCode, ch, k.dwControlKeyState);
            if !key.is_empty() {
                keys.push(key);
            }
        }
        Ok(keys)
    }
}

/// Whether `f` is a console, turning on its escape sequences if so (Go's `VT`).
pub fn vt(f: &impl AsRawHandle) -> bool {
    let h = f.as_raw_handle() as HANDLE;
    let mut mode = 0u32;
    // SAFETY: the handle is the stream's own; the mode is written to `mode`.
    if unsafe { GetConsoleMode(h, &mut mode) } == 0 {
        return false;
    }
    // SAFETY: as above; a failure is ignored, as in Go.
    unsafe { SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) };
    true
}

/// The console's width in columns, 80 when `f` has none (Go's `Width`).
pub fn width(f: &impl AsRawHandle) -> i32 {
    // SAFETY: the info is written to a zeroed struct of the right type.
    let mut info: CONSOLE_SCREEN_BUFFER_INFO = unsafe { std::mem::zeroed() };
    if unsafe { GetConsoleScreenBufferInfo(f.as_raw_handle() as HANDLE, &mut info) } == 0 {
        return 80;
    }
    i32::from(info.srWindow.Right - info.srWindow.Left) + 1
}
