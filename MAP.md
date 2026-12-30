# Yuukii: map

A terminal for AI agents, written in Blood 0.0.27, Windows 11. Private repository: github.com/yuukiii1/yuukii.

## Run, test, build (PowerShell, in the project root)
- Add Blood to PATH: `$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"`
- Test: `blood test`. Type-check: `blood check`. Build: `blood build yuukii.main -o yuukii.exe`. Run: `.\yuukii.exe`.
- Test flags: `--screenshot <png>` (headless, saves after 6 s, exits), `--demo` (scripted tabs, split, commands, one shell exit), `--theme 0|1|2`.

## Parts
`main.blood` owns the window and loop. It uses `Layout` (layout.blood) for tabs and panes, `palette` (theme.blood) for colors, `command_for` (keys.blood) for keys. Terminal panes, PTY and window come from the packages `ui.terminal`, `pty`, `vt`, `ui`.

## Keys
Ctrl+Shift+T new tab, D split, W close pane, E next theme, M animations on or off, Left/Right move focus, Enter swaps the focused pane into the main place. Ctrl+Shift+S next shell profile. Ctrl+Tab next tab. Alt+1..9 tab by number. Ctrl+= Ctrl+- Ctrl+0 zoom. Right click pastes; a selection is copied. Click a tab to select it. Click a side pane to swap it with the main (left) pane. In the bar: `x` closes a tab, `[+]` adds one, `<theme>` changes the theme. Ctrl+Shift+C/V/F (copy, paste, find) come from `ui.terminal`.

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
- `layout_tests.blood`, `theme_tests.blood`, `keys_tests.blood`, `status_tests.blood`: tests, below.

## main.blood
- `FONT_PT` 14, `WIN_W` 1000, `WIN_H` 620: font size and first window size.
- `Pane { id, state, context }`: one terminal pane (`ui.terminal.PaneState`) and what it is doing (header and tab title).
- `App { panes, layout, metrics, theme, face, win_w, win_h, dirty, notice, motion, clicked, meter, busy, step, clock, profile, font_pt, headless }`: draw model. Sessions are linear, so they sit in a separate `shells` list at the same index as `panes`.
- `ink(rgb) -> ui.Color`: 0xRRGGBB to UI color; used by `draw`.
- `vt_rgb(rgb) -> vt.Rgb`: 0xRRGGBB to terminal color; used by `apply_theme`.
- `apply_theme(state, index)`: sets the terminal palette; `min_contrast` 4.5 on light themes; used by `start_pane`, `run_command`.
- `find(app, id) -> Option<index>`: pane id to list index.
- `Msg`: clicks in the bar: `Select(tab)`, `Close(tab)`, `NewTab`, `NextTheme`, `NextShell`.
- `on(app, msg, cmds)`: stores the click for `pump`.
- `cell(view, key, text, w, style)`: one square text cell of the bar; used by `draw`.
- `tiles(app, view, i, w, h)`: draws pane `i` and the ones after it as a spiral (same boxes as `pane_rect`); calls `tile`, itself; used by `draw`.
- `tile(app, view, i, w, h)`: one pane: border (accent when focused), header `# context`, terminal; used by `tiles`.
- `draw(app, view)`: the one text bar (name, tabs, `[+]`, notice, loader and graph, theme, clock) and `tiles`; called by `pump`.
- `clock_text() -> str`: local `HH:MM`, `--:--` when the zone fails; used by `run`, `pump`.
- `close_tab(app, shells, tab, window) -> bool`: closes each pane of a tab; false for the last pane.
- `bind_font(window) -> face`: "CaskaydiaCove NFM", else "CaskaydiaMono NFM", else default mono; used by `run`.
- `set_font(app, pt, window)`: text size of all panes, 8 to 32 points; used by `run_command`.
- `metrics_for(window, face, pt, headless) -> CellMetrics`: cell size and display scale; used by `run`.
- `PROMPT`: PowerShell start command of Yuukii shells: prompt `@ ` (git remote) and path, sets the window title to the last command (else the folder name), then `Clear-Host` removes the profile start-up text; used by `spawn_profile`.
- `start_pane(app, id, shells) -> Option<Pane>`: starts the current profile, copy on select on; used by `add_pane`.
- `relayout(app, shells, now, actions, window)`: sends size and focus to visible panes, marks redraw.
- `flush(app, shells, k, now, actions, window)`: does pane actions: PTY write and resize, clipboard copy and paste, header context from the title, bell notice.
- `close_pane(app, shells, id, window) -> bool`: removes pane and ends its shell; false for the last pane.
- `add_pane(app, shells, id, window)`: adds the pane of a split or tab; on failure sets `notice` and undoes.
- `run_command(app, shells, cmd, now, actions, window) -> bool`: does a `Cmd`; false means exit.
- `pump(app, shells, window, shot, demo)`: main loop: read shells, close exited panes, route keys and mouse (a click on a side pane calls `promote`; mouse positions are relative to `term_rect`), give resize and `EV_TICK` to the draw engine (animations need ticks), ignore held keys for new and close, draw on change. Waits 0, 4, 8 or 50 ms (shortcut: polling).
- `run(shot, demo, theme) -> exit code`: opens window, first pane, runs `pump`, ends all shells.
- `main() -> exit code`: reads flags, provides services, calls `run`.

## layout.blood
- `NAV_H` 28, `TAB_W` 144, `TAB_MIN_W` 64, `NAV_SIDE_W` 640, `MIN_PANE_W` 100, `MIN_PANE_H` 72, `HEAD_H` 18 (pane header), `PANE_GAP` 1: sizes used by `draw`, `tiles`, `pane_rect`, mouse tests.
- `Tab { key, ids, focus }`, `Layout { tabs, active, next_id }`, `Rect { x, y, w, h }`.
- `Layout.new()`: one tab, pane 0.
- `Layout.focused() -> id`, `tab_count()`, `pane_count()` (active tab), `visible(i) -> id`.
- `Layout.split() -> id`: new pane takes the main place (index 0), others keep their order. `new_tab() -> id`: new tab with one pane. Both focus it.
- `Layout.promote(i)`: swaps visible pane `i` with the main pane and focuses it; used by `pump` (click) and `run_command` (`Promote`).
- `Layout.close(id) -> bool`: removes a pane; empty tab goes; false for the last pane.
- `Layout.tab_key(t)`, `tab_focus(t)`, `tab_ids(t)`: stable key for animation, pane ids of a tab.
- `Layout.focus_visible(i)`, `move_focus(forward)`, `next_tab()`.
- `pane_rect(i, n, win_w, win_h) -> Rect`: spiral below the bar: pane 0 left half, pane 1 top of the rest, pane 2 left of the rest, and so on; the last takes all of the rest.
- `term_rect(rect) -> Rect`: the pane without its header; used by `start_pane`, `relayout`, `pump`.
- `can_split(n, win_w, win_h) -> bool`: false when the smallest pane would be under `MIN_PANE_W` x `MIN_PANE_H`; used by `run_command`.
- `tab_width(tabs, win_w) -> f32`: tabs shrink between `TAB_W` and `TAB_MIN_W`; used by `draw`.

## theme.blood
- `THEME_COUNT` 3. `Palette { name, light, bg, surface, text, muted, accent, added, removed, warning }`.
- `palette(i) -> Palette`: graphite, neon, paper; index wraps; used by `draw`, `apply_theme`.
- `channel(rgb, shift)`, `luminance(rgb)`, `contrast(a, b)`: WCAG contrast; used by tests.

## keys.blood
- `Cmd`: `NewTab, Split, Close, NextTab, FocusLeft, FocusRight, NextTheme, ToggleMotion, NextShell, ZoomIn, ZoomOut, ZoomReset, GoTab(n), Promote`.
- `command_for(code, mods) -> Option<Cmd>`: `None` means the key goes to the shell; called by `pump` with `ui.terminal.mods_from_host_for` (on Windows the raw host bit 0 is Ctrl).

## status.blood
- `BUCKETS` 12, `BUCKET_NS` 0.5 s. `Meter { buckets, at_ns }`: shell output bytes of the last 6 s.
- `Meter.new(now)`, `add(bytes)`, `roll(now) -> bool` (true when the graph changed).
- `mark(level) -> str`: ASCII level `_.:-=+*#`. `Meter.spark() -> str`: the graph; used by `draw`.
- `spinner(step) -> str`: `|/-\` loader; used by `draw`.

## shell.blood
- `PROFILE_COUNT` 4. `profile_name(i) -> str`: pwsh, cmd, bash, wsl; index wraps; used by `draw`, `start_pane`, `run_command`.
- `profile_icon(i, nerd) -> str`: codicon of the shell (PowerShell, cmd, bash, Linux) for the bar; empty without a Nerd Font; the bar shows the icon, then the name; used by `draw`.
- `context_of(title) -> str`: program title for the header: `x.exe` becomes `x`, `cmd.exe - ` is removed, 80 characters; used by `flush`.
- `first(text, max) -> str`: first `max` characters; used by `context_of`, `tab_title`.
- `tab_title(context) -> str`: first 10 characters for the bar; used by `draw`, `flush`.
- `spawn_profile(i, size) -> Option<LocalSession>`: starts the shell (pwsh falls back to powershell; Git Bash has a fixed path); used by `start_pane`.

## Tests
- `layout_tests.blood`: tests of ids and focus, split order, promote, close, hidden tab, wrap, spiral rectangles, split limit, tab key, tab width.
- `status_tests.blood`: 3 tests (graph, period, loader wrap).
- `theme_tests.blood`: 2 tests (contrast 4.5, index wraps).
- `keys_tests.blood`: constants `WIN_CTRL`, `WIN_SHIFT`, helper `on_windows`; 4 tests.
- `shell_tests.blood`: 4 tests (profile names, icons, pane context, short tab title).
