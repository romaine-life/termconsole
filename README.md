# termconsole

> A library of [ordos](https://forgejo.romaine.life/ix/ix): ordos is its first consumer,
> and what ordos needs decides a change here. Repositories outside ordos use it too, from
> `forgejo.romaine.life/ix/termconsole`; what they need comes second.

The console the house's terminal programs draw in: virtual terminal mode, its width, keys and
the command palette.

- `vt(f)`: whether `f` is a console, turning on its escape sequences if so; `width(f)` is its
  width in columns, 80 when it has none.
- `Console::open()`: the console for reading keys, leaving the mouse with the terminal so a
  drag selects text and tmux turns the wheel into arrow keys. An "any key" prompt hears every
  key a person would press: a key with no name of its own is `OTHER_KEY`. `resume`, `restore`,
  `size` and `keys` work the open console.
- `Console::palette(title, rows)`: the app's command palette, as a tmux popup over its pane
  drawn by the fzt-automate tmux keeps running (`tmux display-picker`, FZTA-25), so no
  program starts for it; returns the action picked, or `""` when it was closed.
- `quote_program(path)`: a program path quoted for a Windows command line; `key_name` names
  a Windows key event.

Windows is the real implementation; elsewhere `Console::open` refuses and `vt` and `width`
answer plainly, so a program still builds there. It was at-home-tools' `termconsole` package
until shared packages got repositories of their own
([AGT-85](https://openproject.home.romaine.life/wp/AGT-85),
[AHT-258](https://openproject.home.romaine.life/wp/AHT-258)).

## Using it

The crate `termconsole` in `rust/` ([ATT-138](https://openproject.home.romaine.life/wp/ATT-138)).
The Go package it was converted from went with
[ORD-124](https://openproject.home.romaine.life/wp/ORD-124), once no Go program imported it;
v0.1.10 is the last tag with it.

```toml
termconsole = { git = "https://forgejo.romaine.life/ix/termconsole", tag = "<this repo's newest tag>" }
```

## Testing

`cargo test`; the console tests are Windows-only.

## Shipping

A library: the `release-module` topic tags each merge that changes the code, and a user takes
the crate by that tag.
