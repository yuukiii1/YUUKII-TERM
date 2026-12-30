# Yuukii: map

A terminal for AI agents, written in Blood 0.0.27, Windows 11. Private repository: github.com/yuukiii1/yuukii.

## Run, test, build (PowerShell, in the project root)
- Add Blood to PATH: `$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"`
- Test: `blood test`. Type-check: `blood check`. Build: `blood build yuukii.main -o yuukii.exe`. Run: `.\yuukii.exe`.
- Test flags: `--screenshot <png>` (headless, saves after 6 s, exits), `--demo` (scripted tabs, split, commands, one shell exit), `--theme <0..40>` (start theme 40).

## Parts
`main.blood` owns the window and loop. It uses `Layout` (layout.blood) for the pane list and the areas, `palette` (theme.blood) for colors, `command_for` (keys.blood) for keys. Terminal panes, PTY and window come from the packages `ui.terminal`, `pty`, `vt`, `ui`.
Screen (mockup `docs/design/b.html` with the tabs of `a.html`): bar (`yuukii`, tabs `1:name* x`, `[+]`, waits button, `cpu ram ↓`, branch from width 1200 with 3 panes or fewer, shell, theme from width 1100, clock), left (`account settings zoom`, panes, `+ new shell`), active pane with its meter line `week 5h out` (middle), changed file (right): opens while its file changed in the last 90 s, else a thin strip `«`; window 900 wide or more.

## Keys
Ctrl+Shift+T or D new shell, W close, E next theme, M animations, S shell profile, U settings menu, G open or close the code panel, B fold the sidebar, Up/Down/Left/Right previous or next pane. Ctrl+Tab next. Alt+1..9 by number. Ctrl+= Ctrl+- Ctrl+0 zoom. Escape closes the menu. Right click pastes; a selection is copied. Click `yuukii` in the bar to fold or open the sidebar, `<theme>` for the theme grid, a tab or a list entry to show it, `x` on a tab or `×` on the shown entry to close it, `[+]` to add one, `+ new shell` to add one. Ctrl+Shift+C/V/F come from `ui.terminal`.

## Files
- `package.blood`: manifest; `ffi: Ffi {}`, dependencies `ui`, `ui.terminal`, `pty`, `vt`, `ui.tokens` from `.Blood`, grants for `http`, `schedule`, `tls`, `tls.io`.
- `package.lock`: locked package versions (generated).
- `.gitignore`: build output and PNG files.
- `MAP.md`: this index.
- `docs/superpowers/specs/2026-12-30-yuukii-design.md`: the design (goals, competitor table, features to win, parts, data flow, themes, loader, speed targets, order of work); approved.
- `docs/superpowers/plans/2026-12-30-yuukii-first-build.md`: plan of the first build (spec steps 0, 1 and theme colors).
- `main.blood`, `layout.blood`, `theme.blood`, `keys.blood`: code, below.
- `status.blood`: loader, pane state words, meters, code panel script, below.
- `%USERPROFILE%\.claude\plugins\claude-hud\usage.json`: outside the project; claude-hud writes it (`display.externalUsageWritePath` in its `config.json`); source of the 5h and week meters.
- `shell.blood`, `shell_tests.blood`: shell profiles and tab titles, below.
- `docs/FEATURES.md`: Linux terminal and Tabby features with their state.
- `docs/design/`: three UI mockups with sample data; `b.html` was chosen and built. `index.html` shows all three.
- `layout_tests.blood`, `theme_tests.blood`, `keys_tests.blood`, `status_tests.blood`: tests, below.

## main.blood
- `FONT_PT` 13, `WIN_W` 1200, `WIN_H` 700: font size and first window size.
- `Pane { id, state, context, icon, cwd, status, waits, last_ns, run_since, note, change }`: one terminal; `note` is the third list line, `change` its changed file with counts.
- `Msg`: clicks outside the work area: `Select(i), Close(i), NewPane, NextTheme, NextShell, Section(n), ZoomIn, ZoomOut, ZoomReset, Motion, CodePanel, Waiting, Sidebar, Themes, Theme(i)`.
- `App`: draw model; `menu` 0 closed, 2 account, 3 settings, 4 zoom, 5 theme grid; `side_on` sidebar open; `code` is the diff terminal; `git`, `file`, `line`, `five_hour`, `week`, `touched_ns` come from `report`; `meter` is the output graph; `code_open`, `code_pin` (0 follows the agent, 1 open, 2 closed) and `working` drive the code panel; `system` is the bar numbers. Sessions are linear and sit in `shells` at the same index as `panes`.
- `ink(rgb)`, `vt_rgb(rgb)`: color conversions. `apply_theme(state, index)`: terminal palette.
- `find(app, id) -> Option<index>`: pane id to list index.
- `on(app, msg, cmds)`: stores the click for `pump`.
- `cell(view, key, text, cw, style)`, `button_cell(..., msg)`: bar cells as wide as their text; the text is part of the key.
- `waiting(app) -> n`: number of panes that wait; used by `draw`.
- `state_text(app, k, palette) -> (word, color)`: `! WAITS`, `| run 00:05`, `idle`; used by `entry`.
- `entry(app, view, i, h)`: list entry: mark at the left of the shown one, number, icon, context, state, note, `×` on the shown one; used by `draw`.
- `gauge(app, view, key, label, percent, color)`: `week ███████░░░ 70%`; used by `foot`.
- `foot(app, view, width)`: meter line `week`, `5h`, `out` graph; a meter with no value is left out; used by `panel`.
- `tab(app, view, i, cw)`: tab `1:name*` and its `x`; shorter names from 5 and 7 panes; used by `draw`.
- `rail_entry(app, view, i)`: number and icon of a pane in the folded sidebar; used by `draw`.
- `choice(app, view, key, text, w, msg)`: menu row. `section(view, name, id, w, style)`: menu title. `menu(app, view)`: titles and the open section; used by `draw`.
- `themes(app, view, w, h)`: grid of all themes, each cell in its own colors, over the work area and code panel; used by `draw`.
- `panel(app, view, key, title, title_color, meters, side, color, state, w, h, focused)`: header, terminal and, for the active pane, `foot`; used by `draw`.
- `draw(app, view)`: bar with tabs and system numbers, menu, list, active pane, changed file or its `«` strip (a click on the strip or the file header runs `CodePanel`); called by `pump`.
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
- `triple(rgb) -> "r;g;b"`. `report(app, text, pane_id)`: takes the script report (window title after `yk:`) into bar, code header, meters and pane `change`; used by `pump`.
- `pump(app, shells, window, shot, demo)`: main loop: read shells, keys and mouse (outside the work area goes to the draw engine), pane states, set each pane note, read the system numbers from a hidden `SYSTEM_SCRIPT` shell, open or close the code panel (`panel_open`), refresh it every 4 s while a shell prints, run `diff_script` in a hidden pwsh when stale (switch, theme, folder change, a pane went quiet), also when the panel is hidden, draw on change. Waits 0, 4, 8 or 50 ms (shortcut: polling).
- `env_or(name, fallback)`: environment value. `run(shot, demo, theme) -> exit code`: window, first pane, loop, cleanup.
- `main()`: flags `--screenshot <png>`, `--demo`, `--theme <0..39>`.

## layout.blood
- `NAV_H` 28, `HEAD_H` 20, `FOOT_H` 20 (meter line), `STRIP_W` 24 (closed code panel), `WORKING_NS` 90 s, `LIST_W` 252, `RAIL_W` 48 (folded sidebar), `GAP` 0, `CODE_MIN_WIN` 900: sizes.
- `Layout { ids, active, next_id }`, `Rect { x, y, w, h }`.
- `Layout.new()`, `count()`, `id_at(i)`, `focused()`.
- `Layout.add() -> id` (shows it), `close(id) -> bool` (false for the last pane), `select(i)`, `step(forward)`.
- `code_shown(win_w, on)`, `list_width(open)`, `code_width(win_w, list_w, on)`: code panel is the room beside the sidebar divided by 2.1, or `STRIP_W` when closed (window 900 or wider).
- `panel_open(pin, working) -> bool`, `toggled_pin(open, working) -> pin`: the rule of the code panel; used by `pump`, `run_command`.
- `work_rect(win_w, win_h, list_w, code) -> Rect`: active pane with header. `term_rect(rect)`: below the header. `pane_rect(rect)`: the active terminal, above the meter line.
- `item_height(count, list_h) -> f32`: 66, 48 or 22, so that many panes fit.
- `cell_px(text, cw) -> f32`: width of a bar cell.

## theme.blood
- `THEME_COUNT` 41, `OPTION_B` 40 (theme `yuukii`: the exact mockup colors, start theme). `Palette { name, light, bg, surface, text, muted, accent, second, added, removed, warning }`.
- `Seed { name, light, primary, secondary }`, `seed(i)`: the user theme table (midnight first; github light and paper are light).
- `mix(a, b, percent)`, `readable(color, bg, surface, light)`: move an ink toward white or black until contrast is 4.5.
- `palette(i) -> Palette`: derives all colors from a seed; a very dark second color becomes the panel color; index wraps.
- `channel`, `luminance`, `contrast(a, b)`: WCAG contrast.

## keys.blood
- `Cmd`: `NewTab, Split, Close, NextTab, FocusLeft, FocusRight, NextTheme, ToggleMotion, NextShell, ZoomIn, ZoomOut, ZoomReset, GoTab(n), Menu, CodePanel, Sidebar`.
- `command_for(code, mods) -> Option<Cmd>`: `None` means the key goes to the shell; called by `pump` with `ui.terminal.mods_from_host_for` (on Windows the raw host bit 0 is Ctrl).

## status.blood
- `spinner(step) -> str`: `|/-\` loader; used by `entry`.
- `QUIET_NS` 2 s. `two(n)`: two digits. `state_label(waits, now, last_ns, run_since) -> str`: `WAITS`, `run mm:ss`, `idle`; used by `pump`.
- `BUCKETS` 12, `BUCKET_NS` 0.5 s. `Meter { buckets, at_ns }`, `Meter.new(now)`, `add(bytes)`, `roll(now) -> bool` (true when the picture changes), `mark(level)`, `spark() -> str` (blocks ▁ to █): shell output of the last 6 s; used by `pump`, `foot`.
- `ago(ns) -> str`: `40s` (steps of 10), `3m`. `filled(percent) -> 0..10`, `repeat(mark, n)`: meter cells. `fields(text) -> Vec<str>`: split at `|`. `percent_of(text) -> Option<u64>`.
- `diff_script(lines, cols, muted, add, del, add_bg, del_bg) -> str`: PowerShell that prints the newest changed file with line numbers and colored changed rows, and sets the title to `yk:branch|added|removed|file|line|fileAdded|fileRemoved|5h|week|age` (seconds since the file changed); used by `pump`.
- `SYSTEM_SCRIPT`: PowerShell that sets the title `yks:cpu N%  ram N%  ↓ N KB/s` every 2 s; used by `pump`.

## shell.blood
- `PROFILE_COUNT` 4. `profile_name(i) -> str`: pwsh, cmd, bash, wsl; index wraps; used by `draw`, `start_pane`, `run_command`.
- `profile_icon(i) -> str`: mark of the shell from the user icon table (pwsh ⌘, cmd ⌨, bash ⌥, wsl ♟); used by `draw`, `start_pane`.
- `context_of(title) -> str`: program title for the header: `x.exe` becomes `x`, `cmd.exe - ` is removed, 80 characters; used by `flush`.
- `first(text, max) -> str`: first `max` characters; used by `context_of`, `tab_title`.
- `tab_title(context) -> str`: first 10 characters; used in the bell text.
- `folder_of(path) -> str`: last part of a folder path; used by `draw`, `entry`.
- `spawn_profile(i, size) -> Option<LocalSession>`: starts the shell (pwsh falls back to powershell; Git Bash has a fixed path); used by `start_pane`.

## Tests
- `layout_tests.blood`: 7 tests (add, close, step, areas, folded sidebar, entry height, code panel rule).
- `status_tests.blood`: 6 tests (loader wrap, state line, meter and age, report fields, graph, graph period).
- `theme_tests.blood`: 3 tests (contrast 4.5 for all 40, index wraps, given colors kept).
- `keys_tests.blood`: constants `WIN_CTRL`, `WIN_SHIFT`, helper `on_windows`; 4 tests.
- `shell_tests.blood`: 5 tests (profile names, icons, pane context, short title, folder name).
