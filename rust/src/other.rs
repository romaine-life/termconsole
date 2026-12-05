//! Off Windows (Go's console_other.go): the interactive dashboard runs on the home Windows
//! terminals only.

use std::os::fd::AsFd;
use std::os::unix::fs::FileTypeExt;

use crate::Error;

/// A program path as a command line takes it: as it is.
pub fn quote_program(path: &str) -> String {
    path.to_string()
}

/// No console off Windows: [`Console::open`] refuses.
pub struct Console;

impl Console {
    pub fn open() -> Result<Console, Error> {
        Err("the interactive dashboard currently runs on the home Windows terminals; use activity snapshot for a rendered frame".into())
    }
    pub fn resume(&self) -> Result<(), Error> {
        Ok(())
    }
    pub fn restore(&self) {}
    pub fn size(&self) -> (i32, i32) {
        (80, 24)
    }
    pub fn keys(&self) -> Result<Vec<String>, Error> {
        Ok(Vec::new())
    }
}

/// Whether `f` is a character device, as Go's `VT` reads `os.ModeCharDevice`.
pub fn vt(f: &impl AsFd) -> bool {
    f.as_fd()
        .try_clone_to_owned()
        .map(std::fs::File::from)
        .and_then(|file| file.metadata())
        .is_ok_and(|m| m.file_type().is_char_device())
}

/// 80 off Windows, where nothing yet draws to its width.
pub fn width(_: &impl AsFd) -> i32 {
    80
}
