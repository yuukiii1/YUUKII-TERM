# Yuukii: map

A terminal for AI agents, written in Blood 0.0.27, Windows 11. Private repository: github.com/yuukiii1/yuukii.

## Run, test, build (PowerShell, in the project root)
- Add Blood to PATH: `$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"`
- Test: `blood test`. Type-check: `blood check`. Build: `blood build yuukii.main -o yuukii.exe`. Run: `.\yuukii.exe`.
- Test flags: `--screenshot <png>` (headless, saves after 6 s, exits), `--demo` (scripted tabs, split, commands, one shell exit), `--theme <0..40>` (start theme 40).

## Parts
`main.blood` owns the window and loop. It uses `Layout` (layout.blood) for the pane list and the areas, `palette` (theme.blood) for colors, `command_for` (keys.blood) for keys, `host.blood` for everything outside the window (watcher, alerts, saved files, worktrees), `agent.blood` for pure text rules. Terminal panes, PTY and window come from the packages `ui.terminal`, `pty`, `vt`, `ui`.
Screen (mockup `docs/design/b.html` with the tabs of `a.html`): bar (`yuukii`, shell switch such as `⌘ pwsh`, waits button, `cpu ram ↓`, branch from width 1000 with 3 panes or fewer, clock; no tabs, the left list is the only shell list; themes are in the settings menu), left (`account settings zoom`, panes, `+ new shell`, changed files), active pane with its meter line (`week 5h out` at the left, the AI tool of the numbers at the far right) or the close question, diff (right): opens while its file changed in the last 90 s, else a thin strip `«`; window 900 wide or more. The wheel scrolls the diff. Drag the right edge of the list or the left edge of the diff to resize it.

## Keys
Ctrl+Shift+T or D new shell, N new worktree shell, W close, E next theme, M animations, S shell profile, U settings menu, G open or close the diff panel, B fold the sidebar, L next AI tool in the meter line, Alt+Shift+Left/Right widen or narrow the diff, Alt+Shift+Up/Down widen or narrow the list, Up/Down/Left/Right previous or next pane. Ctrl+Tab next. Alt+1..9 by number. Ctrl+= Ctrl+- Ctrl+0 zoom. Escape closes the menu or keeps a shell; Enter closes it. Ctrl+click opens a web link. Right click pastes; a selection is copied. Click `yuukii` in the bar to fold or open the sidebar, a list entry to show it, a changed file to see it, `×` on the shown entry to close it, `+ new shell` to add one, the tool name in the meter line for the next tool. Ctrl+Shift+C/V/F come from `ui.terminal`.

## Files
- `package.blood`: manifest; `ffi: Ffi {}`, dependencies `ui`, `ui.terminal`, `pty`, `vt`, `ui.tokens` from `.Blood`, grants for `http`, `schedule`, `tls`, `tls.io`.
- `package.lock`: locked package versions (generated).
- `.gitignore`: build output and PNG files.
- `MAP.md`: this index.
- `docs/superpowers/specs/2026-12-30-yuukii-design.md`: the design (goals, competitor table, features to win, parts, data flow, themes, loader, speed targets, order of work); approved.
- `docs/superpowers/plans/2026-12-30-yuukii-first-build.md`: plan of the first build (spec steps 0, 1 and theme colors).
- `main.blood`, `host.blood`, `agent.blood`, `watch.blood`, `layout.blood`, `theme.blood`, `keys.blood`: code, below.
- `status.blood`: loader, pane state words, meters, below.
- `%APPDATA%\yuukii\`: outside the project: `settings.txt` (`theme font shell animations sidebar notify sidebar_width panel_width`), `tabs.txt` (`profile|claude|folder` per shell), `claude.json` (terminal bell, passed to Claude Code), `agy.json` and `agy-status.ps1` (status line passed to `agy` for one session), `agy-usage.json` (model and quota that the script saves). A test run (`--screenshot`) reads and writes none.
- `%TEMP%\yuukii-<start>.ps1/.req/.out`: the watcher script, its request and its answer.
- AI usage sources, all outside the project: `%USERPROFILE%\.claude\plugins\claude-hud\usage.json` (claude-hud writes it, `display.externalUsageWritePath`), `%USERPROFILE%\.codex\sessions\**\*.jsonl` (`rate_limits`), `agy-usage.json` above.
- `shell.blood`, `shell_tests.blood`: shell profiles and tab titles, below.
- `docs/FEATURES.md`: Linux terminal and Tabby features with their state.
- `docs/design/`: three UI mockups with sample data; `b.html` was chosen and built. `index.html` shows all three.
- `layout_tests.blood`, `theme_tests.blood`, `keys_tests.blood`, `status_tests.blood`, `agent_tests.blood`: tests, below.

## main.blood
- `FONT_PT` 13, `WIN_W` 1200, `WIN_H` 700: font size and first window size.
- `Pane { id, state, context, icon, cwd, status, waits, last_ns, run_since, note, profile, change }`: one terminal; `note` is the third list line, `change` its branch and last changed file with counts (from the watcher).
- `Msg`: clicks outside the work area: `Select(i), Close(i), NewPane, NextTheme, NextShell, Section(n), ZoomIn, ZoomOut, ZoomReset, Motion, CodePanel, Waiting, Sidebar, Themes, Theme(i), AskYes, AskNo, Pick(i), Worktree, Notify, OpenSettings, Limits`.
- `App`: draw model; `menu` 0 closed, 2 account, 3 settings, 4 zoom, 5 theme grid; `side_on` sidebar; `code` is the diff terminal and `diff` its text; `git`, `file`, `line`, `touched_ns` come from `report`; `limits` (six used percents) and `lim_pick` (chosen tool, 0 follows the shell) drive the meter line; `list_w`, `code_w`, `drag` hold the panel widths; `meter` output graph; `code_open`, `code_pin` (0 follows the agent, 1 open, 2 closed), `working` drive the diff panel; `system` bar numbers; `asking` (0 none, 1 shell `ask_id`, 2 window); `notify`, `focused`, `jump` (pane to show on focus), `alert`, `open_url` (next helper); `kids`, `claude` (one digit per pane (`claude` holds the tool: 0 none, 1 claude, 2 codex, 3 agy)); `files`, `pick` (changed files); `asked`, `seq` (last request); `temp`, `home`, `saved`. Sessions are linear and sit in `shells` at the same index as `panes`.
- `ink(rgb)`, `vt_rgb(rgb)`: color conversions. `apply_theme(state, index)`: terminal palette.
- `find(app, id) -> Option<index>`: pane id to list index.
- `on(app, msg, cmds)`: stores the click for `pump`.
- `cell(view, key, text, cw, style)`, `button_cell(..., msg)`: bar cells as wide as their text; the text is part of the key.
- `waiting(app) -> n`: number of panes that wait; used by `draw`.
- `state_text(app, k, palette) -> (word, color)`: `! WAITS`, `| run 00:05`, `idle`; used by `entry`.
- `entry(app, view, i, h)`: list entry: mark at the left of the shown one, number, icon, context, state, note, `×` on the shown one; used by `draw`.
- `gauge(app, view, key, label, percent, color)`: `week ███████░░░ 70%`; used by `foot`.
- `running_tool(app)`: tool in the active shell. `foot(app, view, width)`: meter line `week`, `5h`, `out` graph (from width 470), then the tool name at the far right (click: `Limits`); used by `panel`.
- `rail_entry(app, view, i)`: number and icon of a pane in the folded sidebar; used by `draw`.
- `choice(app, view, key, text, w, msg)`: menu row. `section(view, name, id, w, style)`: menu title. `menu(app, view)`: titles and the open section; used by `draw`.
- `themes(app, view, w, h)`: grid of all themes, each cell in its own colors, over the work area and code panel; used by `draw`.
- `panel(app, view, key, title, title_color, meters, side, color, state, w, h, focused)`: header, terminal and, for the active pane, `foot`; used by `draw`.
- `ask(app, view, w, h)`: the close question with `close (Enter)` and `keep (Esc)`; used by `draw`.
- `files(app, view)`: changed files below the list; a click is `Pick(i)`; used by `draw`.
- `draw(app, view)`: bar with shell switch and system numbers, menu, list, changed files, active pane or the close question, diff or its `«` strip; the header shows the full folder when the program set no title; called by `pump`.
- `clock_text() -> str`: local `HH:MM`.
- `bind_font(window)`: Cascadia Nerd Font, else default mono. `metrics_for(window, face, pt, headless)`: cell size.
- `PROMPT`: PowerShell start command: reports the folder (OSC 9;9), prompt `@ ` (git remote) and path, title = last command (else folder name), a `claude` function that adds `--settings claude.json`, an `agy` function that adds `--settings agy.json` (not when the user has an own `statusLine`), prediction list off, `Clear-Host`.
- `start_pane(app, id, profile, dir, shells) -> Option<Pane>`: starts a shell; used by `add_pane`.
- `relayout(app, shells, now, actions, window)`: work area size to every pane, focus to the active one, code panel marked stale.
- `flush(app, shells, k, now, actions, window)`: pane actions: PTY write and resize, clipboard, title, bell and OSC notification (`raise_alert`), web link (`open_url`), folder change.
- `close_pane(app, shells, id, window) -> bool`: false for the last pane. `request_close(...)`: asks first when the shell is busy. `add_pane(app, shells, id, profile, dir, window)`: adds, or undoes with a notice.
- `set_font(app, pt, window)`: text size of all panes, 8 to 32.
- `run_command(app, shells, cmd, now, actions, window) -> bool`: does a `Cmd`; false means exit.
- `click(app, shells, msg, now, actions, window) -> bool`: does a `Msg`; used by `pump`.
- `code_view(app, rows, cols) -> PaneState`: read only terminal for the diff.
- `triple(rgb) -> "r;g;b"`. `report(app, line, now)`: takes the first answer line into bar, diff header, meters; used by `take_answer`.
- `pump(app, shells, window, shot, demo)`: main loop: read shells and events (close question, window focus and jump, wheel over the diff, drag of a panel edge, window close asks when a shell is busy), pane states and notes, watcher titles `yks:` (numbers, busy, tools, limits) and `yk:n` (answer ready), open or close the diff panel, `ask_watcher` when stale (at most every 0.5 s), start notification and link helpers, `save` every second. Waits 0, 4, 8 or 50 ms (shortcut: polling).
- `env_or(name, fallback)`: environment value. `run(shot, demo, theme) -> exit code`: window, `load`, `restore`, loop, cleanup.
- `main()`: flags `--screenshot <png>`, `--demo`, `--theme <0..39>`.

## host.blood
- `busy(app, k)`, `any_busy(app) -> bool`: a program runs in the pane, or it waits; used by `request_close`, `pump`.
- `raise_alert(app, k)`: marks the pane; without window focus sets `alert` and `jump`; used by `flush`.
- `helper(helpers, program, args)`, `reap(helpers)`: hidden short programs (notification, link); used by `pump`.
- `start_watcher(app, meters)`: writes `WATCH_SCRIPT` to `%TEMP%` and starts it; used by `pump`.
- `ask_watcher(app)`: writes the request file; `take_answer(app, now)`: reads the answer: `report`, `files`, pane `change`, the diff terminal scrolled to the first change; used by `pump`.
- `current_settings(app)`, `tabs_text(app)`, `save(app)`, `saved_text(path)`, `load(app, keep_theme, window)`, `restore(app, shells, window)`, `seen(list, text)`: settings, shells of the last run, `claude --continue` once per folder.
- `git(dir, args) -> Option<str>`, `add_worktree(app, shells, window)`: `<repo>-wt<n>` on branch `yuukii/wt<n>` and a shell in it; never removes one.
- `open_settings(app)`: Notepad. `there(path) -> bool`: the path exists.
- `edge_at(app, x, y) -> 0|1|2`, `drag_to(app, x) -> bool`, `move_edge(app, way)`, `whole(f32) -> u64`: resize of the list and the diff; used by `pump`, `click`.

## agent.blood
- `CLAUDE_SETTINGS`: JSON for Claude Code. `split(text, sep)`, `plain(text)` (safe characters only), `safe_url(url)` (http, https), `alert_script(body)`: toast and taskbar flash, `bit(digits, i)`.
- `AGY_SETTINGS`, `AGY_STATUS`: session settings and status line script of `agy`. `tool_name(tool)`, `tool_at(digits, i)`, `limit_of(limits, tool, 0 five hours | 1 week)`, `has_limit`, `shown_tool(limits, pick, running)`, `next_pick(...)`: rules of the meter line.
- `Settings`, `read_settings(text, base)`, `write_settings(s)`, `number(text, fallback)`, `plain_line(line)`, `onoff(v)`; `Tab`, `write_tab(t)`, `read_tabs(text)` (12 at most).

## watch.blood
- `WATCH_SCRIPT`: the one hidden PowerShell. Every 2 s title `yks:cpu ram ↓#busy#tools#limits` (processes every 4 s; shells are children of Yuukii in start order). Request file: number, rows, cols, picked file, colors, folders (shown first), `end`. Answer file: report `branch|added|removed|file|line|fileAdded|fileRemoved|empty|empty|age`, changed files (tab separated `path|a|d`), one note per folder, first row, diff rows (1500 at most); then title `yk:number`. `clip`, `claude-limits`, `codex-limits`, `agy-limits` read the usage every 16 s; the first tool below a shell wins.

## layout.blood
- `NAV_H` 28, `HEAD_H` 20, `FOOT_H` 20 (meter line), `FILES_HEAD` 26, `FILE_H` 18 (changed files, `files_height(count)`), `STRIP_W` 24 (closed diff panel), `WORKING_NS` 90 s, `LIST_W` 252, `LIST_MIN` 200, `LIST_MAX` 420, `CODE_MIN` 240, `WORK_MIN` 320, `GRIP` 4, `RAIL_W` 48 (folded sidebar), `GAP` 0, `CODE_MIN_WIN` 900: sizes.
- `Layout { ids, active, next_id }`, `Rect { x, y, w, h }`.
- `Layout.new()`, `count()`, `id_at(i)`, `focused()`.
- `Layout.add() -> id` (shows it), `close(id) -> bool` (false for the last pane), `select(i)`, `step(forward)`.
- `code_shown(win_w, on)`, `clamp_to(v, low, high)`, `list_width(open, wide)`, `code_width(win_w, list_w, on, wide)`: the chosen width in its range, else the room beside the list divided by 2.1; `STRIP_W` when closed (window 900 or wider).
- `panel_open(pin, working) -> bool`, `toggled_pin(open, working) -> pin`: the rule of the code panel; used by `pump`, `run_command`.
- `work_rect(win_w, win_h, list_w, code, wide) -> Rect`: active pane with header. `term_rect(rect)`: below the header. `pane_rect(rect)`: the active terminal, above the meter line.
- `item_height(count, list_h) -> f32`: 66, 48 or 22, so that many panes fit.
- `cell_px(text, cw) -> f32`: width of a bar cell.

## theme.blood
- `THEME_COUNT` 41, `OPTION_B` 40 (theme `yuukii`: the exact mockup colors, start theme). `Palette { name, light, bg, surface, text, muted, accent, second, added, removed, warning }`.
- `Seed { name, light, primary, secondary }`, `seed(i)`: the user theme table (midnight first; github light and paper are light).
- `mix(a, b, percent)`, `readable(color, bg, surface, light)`: move an ink toward white or black until contrast is 4.5.
- `palette(i) -> Palette`: derives all colors from a seed; a very dark second color becomes the panel color; index wraps.
- `channel`, `luminance`, `contrast(a, b)`: WCAG contrast.

## keys.blood
- `Cmd`: `NewTab, Split, Close, NextTab, FocusLeft, FocusRight, NextTheme, ToggleMotion, NextShell, ZoomIn, ZoomOut, ZoomReset, GoTab(n), Menu, CodePanel, Sidebar, Worktree, Edge(way), Limits`.
- `command_for(code, mods) -> Option<Cmd>`: `None` means the key goes to the shell; called by `pump` with `ui.terminal.mods_from_host_for` (on Windows the raw host bit 0 is Ctrl).

## status.blood
- `spinner(step) -> str`: `|/-\` loader; used by `entry`.
- `QUIET_NS` 2 s. `two(n)`: two digits. `state_label(waits, now, last_ns, run_since) -> str`: `WAITS`, `run mm:ss`, `idle`; used by `pump`.
- `BUCKETS` 12, `BUCKET_NS` 0.5 s. `Meter { buckets, at_ns }`, `Meter.new(now)`, `add(bytes)`, `roll(now) -> bool` (true when the picture changes), `mark(level)`, `spark() -> str` (blocks ▁ to █): shell output of the last 6 s; used by `pump`, `foot`.
- `ago(ns) -> str`: `40s` (steps of 10), `3m`. `filled(percent) -> 0..10`, `repeat(mark, n)`: meter cells. `fields(text) -> Vec<str>`: `split` at `|`. `percent_of(text) -> Option<u64>`.

## shell.blood
- `PROFILE_COUNT` 4. `profile_name(i) -> str`: pwsh, cmd, bash, wsl; index wraps; used by `draw`, `start_pane`, `run_command`.
- `profile_icon(i) -> str`: mark of the shell from the user icon table (pwsh ⌘, cmd ⌨, bash ⌥, wsl ♟); used by `draw`, `start_pane`.
- `context_of(title) -> str`: program title for the header: `x.exe` becomes `x`, `cmd.exe - ` is removed, 80 characters; used by `flush`.
- `first(text, max) -> str`: first `max` characters; used by `context_of`.
- `folder_of(path) -> str`: last part of a folder path; used by `draw`, `entry`.
- `spawn_profile(i, dir, size) -> Option<LocalSession>`: starts the shell in `dir` (pwsh falls back to powershell; Git Bash has a fixed path); used by `start_pane`.

## Tests
- `layout_tests.blood`: 8 tests (add, close, step, areas, folded sidebar, entry height, code panel rule, dragged widths).
- `status_tests.blood`: 6 tests (loader wrap, state line, meter and age, report fields, graph, graph period).
- `theme_tests.blood`: 3 tests (contrast 4.5 for all 40, index wraps, given colors kept).
- `keys_tests.blood`: constants `WIN_CTRL`, `WIN_SHIFT`, helper `on_windows`; 4 tests.
- `shell_tests.blood`: 4 tests (profile names, icons, pane context, folder name).
- `agent_tests.blood`: 6 tests (safe notification text, web links only, busy digits, settings, saved shells, meter line tools).
