//! The crate against the Go package: every case in `compare/cases.jsonl` is an answer the
//! Go gave (`keyName` and `QuoteProgram`'s syscall.EscapeArg), recorded on Windows by
//! `TERMCONSOLE_RECORD=1 go test -run TestRecordCompare .` from the repository root.

use crate::{escape_arg, key_name};

#[test]
fn matches_go() {
    let text = include_str!("../../compare/cases.jsonl");
    let (mut n, mut differ) = (0, Vec::new());
    for line in text.lines() {
        let case: serde_json::Value = serde_json::from_str(line).expect("a case");
        let want = case["want"].as_str().unwrap();
        let got = if let Some(k) = case["key"].as_array() {
            let n = |i: usize| k[i].as_u64().unwrap();
            key_name(n(0) as u16, n(1) as u16, n(2) as u32)
        } else {
            escape_arg(case["quote"].as_str().unwrap())
        };
        n += 1;
        if got != want {
            differ.push(format!("{case}: rust {got:?}"));
        }
    }
    assert!(n > 0, "no cases");
    assert!(
        differ.is_empty(),
        "{} of {n} differ:\n{}",
        differ.len(),
        differ.join("\n")
    );
}
