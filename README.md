# Pomo

![Pomo running a focus session](screenshot.png)

A keyboard-driven Pomodoro focus timer for [Omarchy](https://omarchy.org). One
dark window, one job: **Focus** for 25 minutes, a **Short break** of 5 minutes,
and a **Long break** of 15 minutes after every fourth focus session. Space starts
and pauses, the arrow keys change the current phase length, and everything else
is one key away.

## Shortcuts

| Key | Action |
| --- | --- |
| `Space` | Start or pause |
| `R` | Reset the current timer |
| `S` | Skip to the next phase |
| `↑` / `↓` | Lengthen or shorten this phase by a minute (1–90) |
| `1` / `2` / `3` | Focus, short break, or long break |
| `Ctrl + Z` | Undo |
| `Ctrl + Shift + Z` | Redo |
| `?` | Show or hide the shortcut overlay |
| `Esc` | Close the overlay or dismiss a notice |
| `Q` | Quit (asks first while a session is in progress) |

The mode chips and the Reset / Start / Skip buttons do the same with the mouse.

## How it behaves

- **Focus cycle.** Finishing a focus session counts it for today and moves to a
  short break, or a long break on every fourth round. Finishing or skipping a
  long break resets the round. The next phase waits for you to start it; Pomo
  sends a desktop notification and shows an in-window notice when a phase ends.
- **Live Omarchy theme.** The accent comes from Omarchy's `colors.toml`, and
  corners follow Hyprland's `decoration:rounding`. Both update while the window
  is open. Without Omarchy it falls back to `#FFD60A` with sharp corners, and
  ink on the accent switches between black and white for contrast (WCAG
  luminance).
- **Live language.** Follows the language chosen under Setup > Language.
  All 50 Omarchy languages ship as catalogs compiled into the binary; missing
  strings fall back to English. Numbers use Omarchy's format locale for the
  language, and right-to-left languages mirror the whole window. Pomo keeps its
  name in every language.
- **Undo and redo.** Resetting, skipping, switching phase, and adjusting a
  phase length are undoable. Undoing pauses the timer.
- **Careful state.** Phase lengths (clamped to 1–90 minutes), the round, and
  today's completed focus count live in
  `$XDG_STATE_HOME/pomo/state.json` (default `~/.local/state/pomo/state.json`),
  written atomically with `QSaveFile`. The count starts over on a new day.
  Unreadable state falls back to defaults with a visible warning, and failed
  saves or unavailable notifications are reported in the window instead of
  being skipped silently.

## Build, test, install

```sh
bin/build    # qmake6 + make → build/pomo
bin/test     # Qt Test suite, offscreen
bin/install  # build, package, and install with makepkg -fsi
```

`bin/install` packages `pkgbuild/` with `makepkg -fsi`, installing the binary,
desktop entry, icon, and license, so Pomo appears in the Omarchy app launcher
(`Super + Space`).

Requires Qt 6 (`qt6-base`, `qt6-declarative`, `qt6-wayland`, `qt6-svg`), `gcc`,
and `make`.

## License

MIT © 2026 juarchy. The `Theme` and `Translator` classes follow Omacut and
Monologue (MIT, David Heinemeier Hansson); see [`LICENSE`](LICENSE).
