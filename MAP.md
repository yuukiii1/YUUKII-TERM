# Yuukii: map

A terminal for AI agents, written in Blood 0.0.27, Windows 11. Private repository: github.com/yuukiii1/yuukii.

## Run, test, build (PowerShell, in the project root)
- Add Blood to PATH: `$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"`
- Test: `blood test`. Type-check: `blood check`. Build: `blood build yuukii.main -o yuukii.exe`. Run: `.\yuukii.exe`.
- Test flags: `--screenshot <png>` (headless, saves after 6 s, exits), `--demo` (scripted tabs, split, commands, one shell exit), `--theme 0|1|2`.

## Parts
`main.blood` owns the window and loop. It uses `Layout` (layout.blood) for the pane list and the areas, `palette` (theme.blood) for colors, `command_for` (keys.blood) for keys. Terminal panes, PTY and window come from the packages `ui.terminal`, `pty`, `vt`, `ui`.
Screen: bar (top), `account settings zoom` and the list of panes (left), active pane (middle), code changes (right, window 900 wide or more).

## Keys
Ctrl+Shift+T or D new shell, W close, E theme, M animations, S shell profile, U settings menu, G code panel, Up/Down/Left/Right previous or next pane. Ctrl+Tab next. Alt+1..9 by number. Ctrl+= Ctrl+- Ctrl+0 zoom. Escape closes the menu. Right click pastes; a selection is copied. Click a list entry to show it, `x` to close it, `[+] new shell` to add one. Ctrl+Shift+C/V/F come from `ui.terminal`.

## Files
- `package.blood`: manifest; `ffi: Ffi {}`, dependencies `ui`, `ui.terminal`, `pty`, `vt`, `ui.tokens` from `.Blood`, grants for `http`, `schedule`, `tls`, `tls.io`.
- `package.lock`: locked package versions (generated).
- `.gitignore`: build output and PNG files.
- `MAP.md`: this index.
- `docs/superpowers/specs/2026-12-30-yuukii-design.md`: the design (goals, competitor table, features to win, parts, data flow, themes, loader, speed targets, order of work); approved.
- `docs/superpowers/plans/2026-12-30-yuukii-first-build.md`: plan of the first build (spec steps 0, 1 and theme colors).
- `main.blood`, `layout.blood`, `theme.blood`, `keys.blood`: code, below.
- `status.blood`: activity graph and loader, below.
- `shell.blood`, `shell_tests.blood`: shell profiles and tab titles, below.
- `docs/FEATURES.md`: Linux terminal and Tabby features with their state.
- `docs/design/`: three UI mockups with sample data; `b.html` was chosen and built. `index.html` shows all three.
- `layout_tests.blood`, `theme_tests.blood`, `keys_tests.blood`, `status_tests.blood`: tests, below.

## main.blood
- `FONT_PT` 14, `WIN_W` 1200, `WIN_H` 700: font size and first window size.
- `Pane { id, state, context, icon, cwd, status, waits, last_ns, run_since }`: one terminal, its title, shell icon, folder (OSC 9;9), list state, bell flag, output times.
- `Msg`: clicks outside the work area: `Select(i), Close(i), NewPane, NextTheme, NextShell, Section(n), ZoomIn, ZoomOut, ZoomReset, Motion, CodePanel, Waiting`.
- `App`: draw model; `menu` 0 closed, 2 account, 3 settings, 4 zoom; `code` is the diff terminal; `user`, `host` from the environment. Sessions are linear and sit in `shells` at the same index as `panes`.
- `ink(rgb)`, `vt_rgb(rgb)`: color conversions. `apply_theme(state, index)`: terminal palette.
- `find(app, id) -> Option<index>`: pane id to list index.
- `on(app, msg, cmds)`: stores the click for `pump`.
- `cell(view, key, text, w, style)`: one square text cell of the bar.
- `waiting(app) -> n`: number of panes that wait; used by `draw`.
- `entry(app, view, i, h)`: list entry: number, icon, context, `x`, state, folder; used by `draw`.
- `choice(app, view, key, text, w, msg)`: menu row. `section(view, name, id, w, style)`: menu title. `menu(app, view)`: titles and the open section; used by `draw`.
- `panel(app, view, key, title, state, w, h, focused)`: header and terminal; used by `draw` for the active pane and the code panel.
- `draw(app, view)`: bar, menu, list, active pane, code panel; called by `pump`.
- `clock_text() -> str`: local `HH:MM`.
- `bind_font(window)`: Cascadia Nerd Font, else default mono. `metrics_for(window, face, pt, headless)`: cell size.
- `PROMPT`: PowerShell start command: reports the folder (OSC 9;9), prompt `@ ` (git remote) and path, title = last command (else folder name), `Clear-Host`.
- `start_pane(app, id, shells) -> Option<Pane>`: starts the current shell profile; used by `add_pane`.
- `relayout(app, shells, now, actions, window)`: work area size to every pane, focus to the active one, code panel marked stale.
- `flush(app, shells, k, now, actions, window)`: pane actions: PTY write and resize, clipboard, title, bell (`waits`), folder change.
- `close_pane(app, shells, id, window) -> bool`: false for the last pane. `add_pane(app, shells, id, window)`: adds, or undoes with a notice.
- `set_font(app, pt, window)`: text size of all panes, 8 to 32.
- `run_command(app, shells, cmd, now, actions, window) -> bool`: does a `Cmd`; false means exit.
- `click(app, shells, msg, now, actions, window) -> bool`: does a `Msg`; used by `pump`.
- `code_view(app, rows, cols) -> PaneState`: read only terminal for the diff.
- `pump(app, shells, window, shot, demo)`: main loop: read shells, keys and mouse (outside the work area goes to the draw engine), pane states, run `diff_script` in a hidden pwsh when the panel is stale (switch, folder change, a pane went quiet), draw on change. Waits 0, 4, 8 or 50 ms (shortcut: polling).
- `env_or(name, fallback)`: environment value. `run(shot, demo, theme) -> exit code`: window, first pane, loop, cleanup.
- `main()`: flags `--screenshot <png>`, `--demo`, `--theme 0|1|2`.

## layout.blood
- `NAV_H` 28, `HEAD_H` 20, `LIST_W` 232, `GAP` 1, `CODE_MIN_WIN` 900: sizes.
- `Layout { ids, active, next_id }`, `Rect { x, y, w, h }`.
- `Layout.new()`, `count()`, `id_at(i)`, `focused()`.
- `Layout.add() -> id` (shows it), `close(id) -> bool` (false for the last pane), `select(i)`, `step(forward)`.
- `code_shown(win_w, on)`, `code_width(win_w, on)`: code panel is 45% of the room beside the list.
- `work_rect(win_w, win_h, code) -> Rect`: active pane with header. `term_rect(rect)`: below the header.
- `item_height(count, list_h) -> f32`: 60, 40 or 22, so that many panes fit.

## theme.blood
- `THEME_COUNT` 3. `Palette { name, light, bg, surface, text, muted, accent, added, removed, warning }`.
- `palette(i) -> Palette`: graphite, neon, paper; index wraps; used by `draw`, `apply_theme`.
- `channel(rgb, shift)`, `luminance(rgb)`, `contrast(a, b)`: WCAG contrast; used by tests.

## keys.blood
- `Cmd`: `NewTab, Split, Close, NextTab, FocusLeft, FocusRight, NextTheme, ToggleMotion, NextShell, ZoomIn, ZoomOut, ZoomReset, GoTab(n), Menu, CodePanel`.
- `command_for(code, mods) -> Option<Cmd>`: `None` means the key goes to the shell; called by `pump` with `ui.terminal.mods_from_host_for` (on Windows the raw host bit 0 is Ctrl).

## status.blood
- `BUCKETS` 12, `BUCKET_NS` 0.5 s. `Meter { buckets, at_ns }`: shell output bytes of the last 6 s.
- `Meter.new(now)`, `add(bytes)`, `roll(now) -> bool` (true when the graph changed).
- `mark(level) -> str`: ASCII level `_.:-=+*#`. `Meter.spark() -> str`: the graph; used by `draw`.
- `spinner(step) -> str`: `|/-\` loader; used by `entry`.
- `QUIET_NS` 2 s. `two(n)`: two digits. `state_label(waits, now, last_ns, run_since) -> str`: `! WAITS`, `run mm:ss`, `idle`, `idle 3m`; used by `pump`.
- `diff_script(lines) -> str`: PowerShell that prints the newest changed file and its diff; used by `pump`.

## shell.blood
- `PROFILE_COUNT` 4. `profile_name(i) -> str`: pwsh, cmd, bash, wsl; index wraps; used by `draw`, `start_pane`, `run_command`.
- `profile_icon(i, nerd) -> str`: codicon of the shell (PowerShell, cmd, bash, Linux) for the bar; empty without a Nerd Font; the bar shows the icon, then the name; used by `draw`.
- `context_of(title) -> str`: program title for the header: `x.exe` becomes `x`, `cmd.exe - ` is removed, 80 characters; used by `flush`.
- `first(text, max) -> str`: first `max` characters; used by `context_of`, `tab_title`.
- `tab_title(context) -> str`: first 10 characters; used in the bell text.
- `folder_of(path) -> str`: last part of a folder path; used by `draw`, `entry`.
- `spawn_profile(i, size) -> Option<LocalSession>`: starts the shell (pwsh falls back to powershell; Git Bash has a fixed path); used by `start_pane`.

## Tests
- `layout_tests.blood`: 5 tests (add, close, step, areas, entry height).
- `status_tests.blood`: 4 tests (graph, period, loader wrap, state line).
- `theme_tests.blood`: 2 tests (contrast 4.5, index wraps).
- `keys_tests.blood`: constants `WIN_CTRL`, `WIN_SHIFT`, helper `on_windows`; 4 tests.
- `shell_tests.blood`: 5 tests (profile names, icons, pane context, short title, folder name).
