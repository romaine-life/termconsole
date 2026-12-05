# termconsole

> A library of [ordos](https://forgejo.romaine.life/ordos/ordos): ordos is its first consumer,
> and what ordos needs decides a change here. Repositories outside ordos use it too, from
> `forgejo.romaine.life/ordos/termconsole`; what they need comes second.

The console the house's terminal programs draw in: virtual terminal mode, its width, keys and
the command palette.

- `VT(f)`: whether `f` is a console, turning on its escape sequences if so; `Width(f)` is its
  width in columns, 80 when it has none.
- `Open()`: the console for reading keys, leaving the mouse with the terminal so a drag
  selects text and tmux turns the wheel into arrow keys. An "any key" prompt hears every key a
  person would press: a key with no name of its own is `OtherKey`.
- `Console.Palette(title, rows)`: the app's command palette, as a tmux popup over its pane
  drawn by the fzt-automate tmux keeps running (`tmux display-picker`, FZTA-25), so no
  program starts for it; returns the action picked, or `""` when it was closed.
- `QuoteProgram(path)`: a program path quoted for a Windows command line.

Windows is the real implementation; elsewhere `Open` refuses and `VT` and `Width` answer plainly, so a program still builds there. It was
at-home-tools' `termconsole` package until shared packages got repositories of their own
([AGT-85](https://openproject.home.romaine.life/wp/AGT-85),
[AHT-258](https://openproject.home.romaine.life/wp/AHT-258)).

## Using it

```text
require forgejo.romaine.life/ordos/termconsole v0.1.0
```

```go
import "forgejo.romaine.life/ordos/termconsole"

if termconsole.VT(os.Stdout) {
    width := termconsole.Width(os.Stdout)
    ...
}
```

## Testing

`go test ./...`; the console tests are Windows-only.

## Shipping

A library: the `release-module` topic in
[pipeline-templates](https://forgejo.romaine.life/romaine-life/pipeline-templates)' `fleet.json`
tags each merge that changes the code, and every fleet repository whose `go.mod` requires it
gets a take-up. Forgejo pushes it to its public GitHub copy, which `proxy.golang.org` serves to
builds outside CI.

## Rust

`rust/` is the same package as a Rust crate (ATT-138, part of the Go-to-Rust conversion,
ATT-52): `Console` (`open`, `resume`, `restore`, `size`, `keys`, `palette`), `vt`,
`width`, `quote_program`, `key_name` and `OTHER_KEY`. Take it by tag:
`termconsole = { git = "https://forgejo.romaine.life/ordos/termconsole", tag = "..." }`.
The Go stays beside it while Go programs (feed, home-sync) import it, and goes with the
last of them.

`cargo test` compares the crate with the Go: `compare/cases.jsonl` holds the Go's
`keyName` for every virtual-key code against a spread of characters and control-key states,
and its `QuoteProgram` (syscall.EscapeArg) for odd paths, recorded on Windows by
`TERMCONSOLE_RECORD=1 go test -run TestRecordCompare .`.
