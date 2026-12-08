# termconsole

> A library of [ordos](https://forgejo.romaine.life/ix/ix): ordos is its first consumer,
> and what ordos needs decides a change here. Repositories outside ordos use it too, from
> `forgejo.romaine.life/ix/termconsole`; what they need comes second.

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
require forgejo.romaine.life/ix/termconsole v0.1.0
```

```go
import "forgejo.romaine.life/ix/termconsole"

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

## C

`include/termconsole.h` is the package in C, a component of the ix world (ORD-167, ORD-219). It
replaced the Rust crate (ATT-138), which is in this repository's history up to `531e330`. A world
component builds it in through Ammon, beside ix/base, ix/language and ix/platform:

```c
#include "termconsole.h"

struct termconsole_console c;
struct error err;
if (termconsole_open(&c, &err) != status_ok) { /* off Windows, or no console */ }
struct termconsole_keys keys;
if (termconsole_keys(&c, &keys, &err) == status_ok) { /* keys.items[0 .. keys.len) */ }
termconsole_restore(&c);
```

- `termconsole_open`, `termconsole_resume`, `termconsole_restore`, `termconsole_size` and
  `termconsole_keys`: the console, as the Rust's `Console`. Its calls into the OS are in
  `src/os.c`, termconsole's one OS file (kb `c-world-platforms`).
- `termconsole_vt` and `termconsole_width` take the stream (`termconsole_stdout` or
  `termconsole_stderr`); `termconsole_key_name`, `termconsole_escape_arg` and
  `termconsole_quote_program` are the Rust's `key_name`, `escape_arg` and `quote_program`.
- `termconsole_palette(console, title, rows, count, picked, err)`: rows are `label\taction` as
  before, and the action picked is appended to `picked` (nothing when it was closed). It no longer
  reads `ORDOS_PANE` or runs `picker open` and reads what it prints. It sends a typed
  `PickerOpen` to the world the calling process is in, on the caller's own pane, with each row's
  place as its id, and maps the id the world answers back to the row's action (kb
  `c-world-strangers-enforced`; music-core's palette did the same in Rust). Outside a world's pane
  it fails as the Rust did.

Its tests (`test/termconsole_test.c`) are the Rust's key-name and quoting tests, case for case,
and the palette's rows and answers. Ammon builds and runs them; the C suite runs them on Windows
and Linux under the sanitizers.

The Go stays beside it while Go programs (feed, home-sync) import it, and goes with the last of
them.
