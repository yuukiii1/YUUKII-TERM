# Yuukii: map

A terminal for AI agents, written in Blood 0.0.27, Windows 11. Private repository: github.com/yuukiii1/yuukii.

## Run, test, build (PowerShell, in the project root)
- Add Blood to PATH: `$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"`
- Test: `blood test`. Type-check: `blood check`. Build: `blood build yuukii.main -o yuukii.exe`. Run: `.\yuukii.exe`.
- Test flags: `--screenshot <png>` (headless, saves after 6 s, exits), `--demo` (scripted tabs, split, commands, one shell exit), `--theme 0|1|2`.

## Parts
`main.blood` owns the window and loop. It uses `Layout` (layout.blood) for tabs and panes, `palette` (theme.blood) for colors, `command_for` (keys.blood) for keys. Terminal panes, PTY and window come from the packages `ui.terminal`, `pty`, `vt`, `ui`.

## Keys
Ctrl+Shift+T new tab, D split, W close pane, E next theme, Left/Right move focus. Ctrl+Tab next tab. Click a tab or a pane to select it. Ctrl+Shift+C/V/F (copy, paste, find) come from `ui.terminal`.

## Files
- `package.blood`: manifest; `ffi: Ffi {}`, dependencies `ui`, `ui.terminal`, `pty`, `vt`, `ui.tokens` from `.Blood`, grants for `http`, `schedule`, `tls`, `tls.io`.
- `package.lock`: locked package versions (generated).
- `.gitignore`: build output and PNG files.
- `MAP.md`: this index.
- `docs/superpowers/specs/2026-12-30-yuukii-design.md`: the design (goals, competitor table, features to win, parts, data flow, themes, loader, speed targets, order of work); approved.
- `docs/superpowers/plans/2026-12-30-yuukii-first-build.md`: plan of the first build (spec steps 0, 1 and theme colors).
- `main.blood`, `layout.blood`, `theme.blood`, `keys.blood`: code, below.
- `layout_tests.blood`, `theme_tests.blood`, `keys_tests.blood`: tests, below.

## main.blood
- `FONT_PT` 14, `WIN_W` 1000, `WIN_H` 620: font size and first window size.
- `Pane { id, state }`: one terminal pane (`ui.terminal.PaneState`).
- `App { panes, layout, metrics, theme, face, win_w, win_h, dirty, notice }`: draw model. Sessions are linear, so they sit in a separate `shells` list at the same index as `panes`.
- `ink(rgb) -> ui.Color`: 0xRRGGBB to UI color; used by `draw`.
- `vt_rgb(rgb) -> vt.Rgb`: 0xRRGGBB to terminal color; used by `apply_theme`.
- `apply_theme(state, index)`: sets the terminal palette; `min_contrast` 4.5 on light themes; used by `start_pane`, `run_command`.
- `find(app, id) -> Option<index>`: pane id to list index.
- `draw(app, view)`: tab bar, visible panes (focus ring when more than one), status line; called by `pump`.
- `bind_font(window) -> face`: "CaskaydiaCove NFM", else "CaskaydiaMono NFM", else default mono; used by `run`.
- `metrics_for(window, face, headless) -> CellMetrics`: cell size and display scale; used by `run`.
- `start_pane(app, id, shells) -> Option<Pane>`: starts `pwsh.exe`, else `powershell.exe`; used by `add_pane`.
- `relayout(app, shells, now, actions, window)`: sends size and focus to visible panes, marks redraw.
- `flush(app, shells, k, now, actions, window)`: does pane actions: PTY write and resize, clipboard copy and paste.
- `close_pane(app, shells, id, window) -> bool`: removes pane and ends its shell; false for the last pane.
- `add_pane(app, shells, id, window)`: adds the pane of a split or tab; on failure sets `notice` and undoes.
- `run_command(app, shells, cmd, now, actions, window) -> bool`: does a `Cmd`; false means exit.
- `pump(app, shells, window, shot, demo)`: main loop: read shells, close exited panes, route keys and mouse, draw on change. Waits 0, 8 or 50 ms (shortcut: polling).
- `run(shot, demo, theme) -> exit code`: opens window, first pane, runs `pump`, ends all shells.
- `main() -> exit code`: reads flags, provides services, calls `run`.

## layout.blood
- `TAB_BAR_H` 34, `STATUS_H` 26, `TAB_W` 120, `PANE_GAP` 1: sizes used by `draw`, `pane_rect`, mouse tests.
- `Tab { ids, focus }`, `Layout { tabs, active, next_id }`, `Rect { x, y, w, h }`.
- `Layout.new()`: one tab, pane 0.
- `Layout.focused() -> id`, `tab_count()`, `pane_count()` (active tab), `visible(i) -> id`.
- `Layout.split() -> id`, `new_tab() -> id`: add a pane and focus it.
- `Layout.close(id) -> bool`: removes a pane; empty tab goes; false for the last pane.
- `Layout.focus_visible(i)`, `move_focus(forward)`, `next_tab()`.
- `pane_rect(i, n, win_w, win_h) -> Rect`: equal columns between the bars.

## theme.blood
- `THEME_COUNT` 3. `Palette { name, light, bg, surface, text, muted, accent, added, removed, warning }`.
- `palette(i) -> Palette`: graphite, neon, paper; index wraps; used by `draw`, `apply_theme`.
- `channel(rgb, shift)`, `luminance(rgb)`, `contrast(a, b)`: WCAG contrast; used by tests.

## keys.blood
- `Cmd`: `NewTab, Split, Close, NextTab, FocusLeft, FocusRight, NextTheme`.
- `command_for(code, mods) -> Option<Cmd>`: `None` means the key goes to the shell; called by `pump` with `ui.terminal.mods_from_host_for` (on Windows the raw host bit 0 is Ctrl).

## Tests
- `layout_tests.blood`: 5 tests (ids and focus, close, hidden tab, wrap, rectangles).
- `theme_tests.blood`: 2 tests (contrast 4.5, index wraps).
- `keys_tests.blood`: constants `WIN_CTRL`, `WIN_SHIFT`, helper `on_windows`; 3 tests.
