# Wayland compositor playground

Workspace for hacking on a custom Linux dev environment built around labwc.
Each subdirectory is a separate fork checked out for source-level edits.

## Layout

- `labwc/` — wlroots-based compositor (the shell)
- `sfwbar/` — taskbar/panel
- `swaybg/` — wallpaper
- `fuzzel/` — application launcher (bound to Super+Space)

Each builds with `meson setup build && ninja -C build`. Resulting binaries
live at `<project>/build/<binary>`. Nothing is installed system-wide; we run
everything from build dirs.

## Running the stack

labwc auto-detects nested mode when `WAYLAND_DISPLAY` is set, so just:

```
labwc/build/labwc
```

opens a nested compositor window. Autostart is wired (see below) — swaybg and
sfwbar come up automatically. To run from a TTY instead, expect the DRM
backend; same binary either way.

## Customization convention: sibling files, not overwrites

These are forks but we still want upstream pulls to merge cleanly. Rule:
**never edit upstream config defaults directly.** Instead add a sibling file
and point ~/.config at it via symlink.

Current pattern:

| Upstream default                              | Personal sibling                              | Symlinked from                       |
| --------------------------------------------- | --------------------------------------------- | ------------------------------------ |
| `labwc/docs/autostart`                        | `labwc/docs/autostart.dev`                    | `~/.config/labwc/autostart`          |
| `labwc/docs/rc.xml`                           | `labwc/docs/rc.xml.dev`                       | `~/.config/labwc/rc.xml`             |
| `labwc/docs/environment`                      | `labwc/docs/environment.dev`                  | `~/.config/labwc/environment`        |
| `sfwbar/config/sfwbar.config`                 | `sfwbar/config/dev.config`                    | (not symlinked; passed via `-f`)     |

sfwbar is launched with `-f <abs path>` from autostart. labwc's autostart is
itself the symlink.

There is **no** `~/.config/sfwbar/` directory. Don't recreate one — the `-f`
flag bypasses all the XDG search-path complexity.

## labwc spawn quirks

`spawn_async_no_shell` (used for `-s` and inside `<Execute>` actions in
rc.xml) parses args via `g_shell_parse_argv` then `execvp`. Implications:

- **No tilde expansion** — use absolute paths in `-s` strings and rc.xml.
- **No shell metacharacters** — no `&`, no pipes, no env-var expansion.
- The **autostart file is different**: it's executed as a real shell script,
  so `&`, env vars, tilde, etc. all work normally there.

If something works in autostart but breaks in `-s`/rc.xml, this is why.

## sfwbar config lookup (relevant when not using -f)

`get_xdg_config_file` searches in this order:

1. Absolute path as-is
2. Directory containing the parent config (lets widgets live next to the
   config file that includes them)
3. `$XDG_CONFIG_HOME/sfwbar/` (typically `~/.config/sfwbar/`)
4. `$XDG_DATA_DIRS/sfwbar/` (system data dirs — *not* `XDG_DATA_HOME`)
5. Compile-time `SYSTEM_CONF_DIR`

Important: step 4 reads `XDG_DATA_DIRS`, not `~/.local/share`. Putting things
under `~/.local/share/sfwbar/` does nothing unless you explicitly add
`~/.local/share` to `XDG_DATA_DIRS`.

We sidestep all this by passing `-f <abs path>` — the `dev.config` lives in
the source tree and its directory becomes the search root (step 2) for any
widget includes.
