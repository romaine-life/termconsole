//! The command palette, drawn by the world's picker.

use std::io::{Read, Write};
use std::process::Stdio;

use crate::{Console, Error};

impl Console {
    /// Asks the world for the app's command palette: a popup over the app's pane, drawn by the
    /// fzt-automate the world keeps running (`picker open`, FZTA-25), so no program starts for
    /// it and the console stays the app's. It returns the action picked, or "" when the palette
    /// was closed.
    ///
    /// The world's command line is started by the role call (this build's ordos.exe with the
    /// noun first), never a `tmux` found on PATH by its name (ORD-95), on the pane the world
    /// gave this program (`ORDOS_PANE`).
    pub fn palette(&self, title: &str, rows: &[String]) -> Result<String, Error> {
        let pane = std::env::var("ORDOS_PANE").unwrap_or_default();
        if pane.is_empty() {
            return Err(
                "the command palette opens in the world, and this isn't running in a world's pane"
                    .into(),
            );
        }
        let mut child = at_language::role::command("picker")
            .map_err(|e| format!("command palette: {e}"))?
            .args([
                "open",
                "-t",
                &pane,
                "-b",
                "none",
                "fzt-automate",
                "pick",
                "--layout=reverse",
                "--border",
                &format!("--title={title}"),
                "--nth=1",
                "--accept-nth=2",
            ])
            .stdin(Stdio::piped())
            .stdout(Stdio::piped())
            .stderr(Stdio::piped())
            .spawn()
            .map_err(|e| format!("command palette: {e}"))?;
        let input = rows.join("\n");
        let mut stdin = child.stdin.take().expect("piped");
        let writer = std::thread::spawn(move || {
            let _ = stdin.write_all(input.as_bytes());
        });
        let mut stderr = child.stderr.take().expect("piped");
        let errs = std::thread::spawn(move || {
            let mut s = String::new();
            let _ = stderr.read_to_string(&mut s);
            s
        });
        let mut out = Vec::new();
        let _ = child.stdout.take().expect("piped").read_to_end(&mut out);
        let _ = writer.join();
        let errs = errs.join().unwrap_or_default();
        let status = child.wait().map_err(|e| format!("command palette: {e}"))?;
        if !status.success() {
            if status.code() == Some(130) {
                return Ok(String::new());
            }
            let text = errs.trim();
            if !text.is_empty() {
                return Err(format!("command palette: {text}").into());
            }
            let why = match status.code() {
                Some(c) => format!("exit status {c}"),
                None => "signal: killed".to_string(),
            };
            return Err(format!("command palette: {why}").into());
        }
        Ok(String::from_utf8_lossy(&out).trim().to_string())
    }
}
