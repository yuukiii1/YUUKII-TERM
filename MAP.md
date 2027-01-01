# Yuukii: map

A terminal for AI agents, written in Blood 0.0.28, Windows 11. Private repository: github.com/yuukiii1/YUUKII-TERM.

## Run, test, build (PowerShell, in the project root)
- Add Blood to PATH: `$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"`
- Test: `blood test`. Type-check: `blood check`. Build: `blood build yuukii.main -o yuukii.exe`. Run: `.\yuukii.exe`.
- Release for another PC: `python release.py` (Blood release build, icon, no console window, `vcruntime140.dll`, `README.txt`) writes `dist/yuukii-<version>-win64.zip`. `dist/` is not in git.
- Windows installer (custom native): `powershell -File installer/windows-custom/build.ps1` (MSVC 2022 Win32, zero deps) writes `dist/yuukii-<version>-installer-win64.exe` (frameless dark terminal UI, animated 雪 mark, embedded payload, `--uninstall`).
- Windows installer (Inno fallback): `powershell -File installer/windows/build_installer.ps1` (Inno Setup 6) writes `dist/yuukii-<version>-setup-win64.exe` from `dist/yuukii/`.
- macOS installer scaffold: `installer/macos/build_dmg.sh` + `Info.plist` + `README-MACOS.md` (requires native macOS binary; see porting blockers in `README-MACOS.md`).
- Test flags: `--splash` (show the start screen in a test run), `--screenshot <png>` (headless, saves after 6 s, exits), `--demo` (scripted tabs, split, commands, one shell exit), `--theme <0..40>` (start theme 40).

## Parts
`main.blood` owns the window and loop. It uses `Layout` (layout.blood) for the pane list and the areas, `palette` (theme.blood) for colors, `command_for` (keys.blood) for keys, `host.blood` for everything outside the window (watcher, alerts, saved files, worktrees), `agent.blood` for pure text rules. Terminal panes, PTY and window come from the packages `ui.terminal`, `pty`, `vt`, `ui`.
Screen (mockup `docs/design/b.html` with the tabs of `a.html`): bar, the only title bar of the window (`yuukii`, shell switch such as `⌘ pwsh`, waits button (its `!` blinks), `C: R: G: S:` (CPU, RAM, GPU, transfer speed of Yuukii and its shells), `│`, newest changed file name (branch when none) from width 1000, `│`, clock, own buttons `─ □ ×` in orange, green, red; no tabs, the left list is the only shell list; themes are in the settings menu), left (`account`, `settings` one under the other; their popup opens beside the list; panes, `+ new shell`, changed files), the middle area (one pane, or the split as a spiral with the main pane first; a new shell shows a loader) with one meter line below it (`5h` and `week` limits with the time left, then tokens, at the left; `+added -removed │ tool` at the far right) or the close question, diff (right): opens while its file changed in the last 90 s, else a thin strip `«`; window 900 wide or more. The wheel scrolls the diff. Drag the right edge of the list or the left edge of the diff to resize it.

## Keys
Ctrl+Shift+T new shell, D split, N new worktree shell, W close, E next theme, M animations, S shell profile, U settings menu, G open or close the diff panel, B fold the sidebar, L next AI tool in the meter line, Alt+Shift+Left/Right widen or narrow the diff, Alt+Shift+Up/Down widen or narrow the list, Up/Down/Left/Right previous or next pane. Ctrl+Tab next. Alt+1..9 by number. Ctrl+= Ctrl+- Ctrl+0 zoom. Escape closes the menu or keeps a shell; Enter closes it. Ctrl+click opens a web link. Right click pastes; a selection is copied. A click on a side cell of the split makes it the main one; a list entry of a split pane does the same. Click `yuukii` in the bar to fold or open the sidebar, a list entry to show it, a changed file to see it, `×` on the shown entry to close it, `+ new shell` to add one, the tool name in the meter line for the next tool. Ctrl+Shift+C/V/F come from `ui.terminal`.

## Files
- `package.blood`: manifest (`version: "0.1.6+1"`, app label `0.1.6.1`); `ffi` symbols `yk_*` (incl. `yk_load_shader_file`, `yk_free_image`, `yk_trim_ws`, `yk_file_mtime`, `yk_sys_stats`, `yk_sys_dark`, `yk_context_menu`, `yk_context_menu_on`) from `native/win.c` (windows: comctl32, shell32, gdiplus, comdlg32, advapi32) and `native/mac.m` (macos: Cocoa, AppKit), dependencies `ui`, `ui.terminal`, `pty`, `vt`, `ui.tokens` from `.Blood`, grants for `http`, `schedule`, `tls`, `tls.io`.
- `release.py`: the release package; `run`, `add_icon(exe, ico)`, `no_console(exe)`, `README` (text for the friend). Version from `package.blood`.
- `installer/windows-custom/`: `setup.c` (bespoke frameless Win32 installer, double-buffered GDI, animated square-dot 雪 mark, dot wordmark, Ink/Panel/Snow/Frost/Flake palette, `Cascadia Mono`, live log, square progress bar, COM shortcuts, HKCU PATH, Windows Installed Apps `--uninstall`), `setup.rc`, `resource.h`, `build.ps1` (MSVC `cl` + `rc`).
- `installer/windows/`: `make_assets.py` (generates `wizard-sidebar.bmp` 164x314 and `wizard-small.bmp` 55x55 from `docs/brand/make.py` in exact Ink/Panel/Snow/Flake square dots), `yuukii.iss` (Inno Setup 6.7 `modern dark` themed installer with `Cascadia Mono`, lowercase Yuukii voice, per-user install, Start Menu, optional Desktop shortcut, optional HKCU PATH with uninstall cleanup), `build_installer.ps1` (builds `dist/yuukii-<version>-setup-win64.exe`).
- `native/mac.m`: macOS Cocoa FFI backend implementing all 23 `yk_*` symbols with Blood slice ABI (`yk_attach`, `yk_window`, `yk_clip`, `yk_pick`, `yk_new`, `yk_new_at`, `yk_move_win`, `yk_list_dir`, `yk_open_path`, plus safe stubs for shaders/hotkeys/docking/image-free/trim/sys-stats).
- `macos-build-kit/`: `README.md`, `check-prereqs.sh`, `build-macos.sh` (generates `.icns`, compiles macOS binary, builds `.dmg`), `install-mac.sh` (installs to `/Applications`), `native/mac_stub.m`, `native/watch_posix.sh` (POSIX git diff/file watcher).
- Release workflow rule: whenever the user says `"release"`, run `python release.py`, rebuild `installer/windows-custom/build.ps1`, and publish a GitHub Release (`gh release create`) with the zip and custom installer attached.
- `installer/macos/`: `Info.plist` (`com.yuukii.term`), `build_dmg.sh` (`hdiutil` `.app` -> `.dmg` builder with ad-hoc codesign), `build_pkg.sh` + `distribution.xml` + `welcome.html` (native `pkgbuild`/`productbuild` `.pkg` installer styled in Yuukii theme), `README-MACOS.md` (Win32/Direct3D/PowerShell porting blockers for native macOS). `.github/workflows/build-installers.yml`: manual `Build installers` workflow (`windows-latest` + `macos-latest`) building Windows installer/zip and macOS `.dmg`/`.pkg`.
- `package.lock`: locked package versions (generated).
- `.gitignore`: build output and PNG files.
- `MAP.md`: this index.
- `docs/superpowers/specs/2026-12-30-yuukii-design.md`: the design (goals, competitor table, features to win, parts, data flow, themes, loader, speed targets, order of work); approved.
- `docs/superpowers/plans/2026-12-30-yuukii-first-build.md`: plan of the first build (spec steps 0, 1 and theme colors).
- `main.blood`, `host.blood`, `agent.blood`, `watch.blood`, `layout.blood`, `theme.blood`, `keys.blood`: code, below.
- `status.blood`: loader, pane state words, meters, below.
- `splash.blood`, `splash_tests.blood`: the start screen, below.
- `brand.blood`, `brand_tests.blood`: the dot mark of snow, below.
- `fetch.blood`: `FETCH_PS1`, the fast fetch script (32 frames of the mark turning in 3D). Made by `docs/brand/spin.py`; `load` writes it to `%APPDATA%\yuukii\fetch.ps1`.
- `docs/brand/`: `BRAND.md` and `index.html` (identity: core, name, logo, color, type, shape, motion, voice, do not); `splash-1..3.png` (test pictures of the start screen); `make.py` draws from one grid: `mark`, `lockup`, `lockup-stacked`, `wordmark`, `social`, `avatar`, `grid` (SVG and PNG), `yuukii.ico`, and `brand.blood`; `make_readme_svgs.py` generates animated `readme-hero.svg` and `readme-divider.svg`; `make_previews.py` generates 12 animated feature preview SVGs (`preview-tabs.svg` .. `preview-themes.svg`). `.gitignore` keeps these PNG files.
- `%APPDATA%\yuukii\`: outside the project: `settings.json` (every choice by name, see `write_settings`; an edit is taken within 1 s), `tabs.txt` (`profile|claude|folder` per shell), `claude.json` (terminal bell and, when the user has no own `statusLine`, a status line that saves the limits; passed to Claude Code), `claude-status.ps1` (that status line), `claude-usage.json` (what it saves), `agy.json` and `agy-status.ps1` (status line passed to `agy` for one session), `agy-usage.json` (model and quota that the script saves). A test run (`--screenshot`) reads and writes none.
- `%TEMP%\yuukii-<start>.ps1/.req/.out`: the watcher script, its request and its answer.
- AI usage sources, all outside the project: `%USERPROFILE%\.claude\plugins\claude-hud\usage.json` (claude-hud writes it, `display.externalUsageWritePath`), `%USERPROFILE%\.codex\sessions\**\*.jsonl` (`rate_limits`), `agy-usage.json` above.
- `shell.blood`, `shell_tests.blood`: shell profiles and tab titles, below.
- `README.md`: the interactive repository page (animated SVG hero, flat-square badges, anchor nav, collapsible screenshot gallery, comparison table, full features, customization reference, install options, keybindings, brand palette, architecture map). `.github/`: `ISSUE_TEMPLATE/{bug_report.yml,feature_request.yml}`, `PULL_REQUEST_TEMPLATE.md`. `docs/GUIDE.md`: the user guide (install, window, palette, keys, agents, `settings.json`, problems, build); `site/build.py` makes `site/docs.html` from it. `docs/shots/`: `main.png`, `demo.png`, `tokyo.png`, `splash.png` (fresh headless captures 2026-12-31), `palette.png`, `settings.png`.
- `site/`: the website. `build.py` (`extract_frames`, `extract_splash`, `inline`, `slug`, `convert`, `run`) generates `frames.js` (32 3D ASCII frames from `fetch.blood`), `splash-data.js` (exact `PIECES` & `word()` from `docs/brand/make.py`), calls `build_docs.run()`, and copies fresh shots + installers. `build_docs.py` + `docs.css` generate the full interactive `docs.html` (overview, Blood 0.0.28 & limits pushed, own vs used, architecture, engineering solutions, roadmap, interactive `DIRECTORY` dropdown covering all 125 tracked files, 29-item FAQ, keys, `settings.json`, build instructions). `index.html` opens with the exact `splash.blood` falling-piece & right-slide wordmark `<canvas>` splash, starts clean with `--help` placeholder (no auto-fastfetch, code panel closed by default), shows ALL CAPS sidebar tabs (`HELP`, `FEATURES`, `COMPARE`, `THEME`, `FASTFETCH`, `DOCUMENTATION`, `REPO`, solid `DOWNLOAD` button), `CREDITS` (`@dheeemannn`, `BLOOD`, `CLAUDE AND ANTIGRAVITY`), in-depth `COMPARE` view (`WHY YUUKII?`, `01 / WHAT FEATURES ARE OUR OWN`, `02 / HOW IT IS BETTER`, `03 / THE LINUX EXPERIENCE ON WINDOWS`), live right diff panel, bottom meter line, and `Ctrl+Shift+P` palette. `style.css` uses enlarged `16px` zoom/readability. Deploy: `python release.py; python site/build.py; vercel deploy site --prod`.
- `docs/FEATURES.md`: Linux terminal and Tabby features with their state.
- `docs/design/`: three UI mockups with sample data; `b.html` was chosen and built. `index.html` shows all three.
- `layout_tests.blood`, `theme_tests.blood`, `keys_tests.blood`, `status_tests.blood`, `agent_tests.blood`: tests, below.

## main.blood
- `LIGHT_GREEN`, `LIGHT_ORANGE`, `LIGHT_RED`, `light(app, k)`: the state light `■` of a shell (green fine, orange waits, red failed); used by `entry`, `rail_entry`, `tile`.
- `window_button(app, view, key, mark, color, cmd)` (46 points wide, sends `Win(cmd)`), `waits_text(app, n)`, `shell_width(app, cw)` (shell switch; with `yuukii` as wide as the open sidebar), `bar_left(app)` (width of the clickable left part, for `yk_attach`); used by `draw`, `pump`.
- `cursor_cell(app, w, h) -> Rect`: cell under the cursor, in points of the middle area; used by `work`, `pump`.
- Effects: `Msg` `Win(cmd)`, `Effect(bit)`; `App` `fx`, `effects` (bit mask); `Pane.failed`; menu 6 is `effects`, 7 `appearance`. `pump` feeds `Fx` (typing, pointer, clicks, bell, drop, menus), redraws while `animating` (30 or 60 a second) and one more time, turns the hard cursor blink off for the soft one, clears effects when animations are off. `paste` falls back to `taken_paths(true)` without clipboard text.
- `FONT_PT` 13, `WIN_W` 1200, `WIN_H` 700: font size and first window size.
- `Pane { id, state, context, icon, cwd, status, waits, last_ns, run_since, note, profile, change, ready, born_ns }`: one terminal; `note` is the third list line, `change` its branch and last changed file with counts (from the watcher); `ready` false shows the loader (until the prompt reports a folder, else 3 s for pwsh, 0.6 s for the others).
- `Msg`: clicks outside the work area: `Select(i), Close(i), NewPane, NextTheme, NextShell, Section(n), ZoomIn, ZoomOut, ZoomReset, Motion, CodePanel, Waiting, Sidebar, Themes, Theme(i), AskYes, AskNo, Worktree, Notify, OpenSettings, PanelAuto, Fetch, Limits, Win(cmd), Effect(bit), Backdrop, Cursor`. `TabsTop` moves the tabs between the sidebar and the bar.
- `App`: draw model; `menu` 0 closed, 2 account, 3 settings, 5 theme grid, 6 effects, 7 appearance; `cursor` 0 block, 1 bar, 2 underline; `side_on` sidebar; `code` is the diff terminal and `diff` its text; `git` (branch), `added`, `removed`, `file`, `line`, `touched_ns` come from `report`; `limits` (six used percents) and `lim_pick` (chosen tool, 0 follows the shell) drive the meter line; `list_w`, `code_w`, `drag` hold the panel widths; `resets` time left of each limit window, `tokens` one text per shell with `~` between; `code_open`, `code_pin` (0 follows the agent, 1 open, 2 closed), `working` drive the diff panel; `system` bar numbers; `asking` (0 none, 1 shell `ask_id`, 2 window); `notify`, `focused`, `jump` (pane to show on focus), `alert`, `open_url` (next helper); `kids`, `claude` (one digit per pane (`claude` holds the tool: 0 none, 1 claude, 2 codex, 3 agy)); `files`, `pick` (changed files); `asked`, `seq` (last request); `temp`, `home`, `saved`; `splash`, `splash_ms` (start screen). Sessions are linear and sit in `shells` at the same index as `panes`. `tabs_top`: tabs in the bar, no sidebar.
- Panel and notices: `App` `auto_panel` (off: the panel stays closed at start), `panel_t`, `panel_ns`, `panel_was` (slide 220 ms open, 176 ms close, `pump` sets it, `draw` uses it for panel and shell width); `fetch` (new shells run `fastfetch`, off); `notice_ns`, `notice_seen`, `wait_ns`, `waits_seen`, `NOTICE_NS` 30 s: a notice or a new wait takes the place of the limits in `foot`, which `draw` also puts under the menu pages and `ask`.
- Mouse: middle click on a tab closes it (`pump` computes the row: 28 pt, 32 pt when folded; the column with tabs on top). Right click on the sidebar or the shell button: `shell_list` shows the shell types (`Msg` `ShellList`, `NewShell(i)`). `pump` uses `dispatch_host_event_with`, which keeps the mouse button. `PromptTheme` opens a pwsh shell with `pick_prompt` (`spawn_profile` mode 3).
- Tabs on top: `list_px(app)` is 0, `top_tab(app, view, i, w, cw)`, `top_tab_w(app, cw)` (64 to 150 pt), `strip_w(app, cw)` (tabs and `+`, or the shell types); `bar_left` includes the strip so that clicks there do not drag the window. `shell_pick(app, view, i, w, h)`: a shell type by its whole name. `foot_button(app, view, text, cw, id, on, solid)`: `account` and `settings` at the far right of the bottom line. A notice makes that line solid; `on_color(rgb)` picks black or white text.
- Smooth scroll: `roll_start(app, id, state, input, mods, now)` uses native Blood 0.0.28 `motion.WheelEase` (`WheelCurve.Chromium`, velocity-preserving `retarget`) and `motion.WheelDeltaKind` (0.5 s notched-vs-precise latch via `ui.engine.wheel_notch`); `roll_tick(app, now, actions)` advances `roll_ease` in pixel space and snaps with `motion.device_pixel`; `rolled(app, view, id, state)` draws the terminal `frac` of a row lower snapped to device pixels. Off in full screen programs, or with `smooth_scroll` false (it does not depend on `animations`) (`Msg` `Smooth`). Drawing is Direct3D (Blood), effects in `native/fx.hlsl`.
- Page scroll: `account_tab`, `settings_tab` and `themes` put their body in `v.scroll`, and the event loop sends the wheel to the scene while such a page is open (`app.menu >= 2`).
- Fades (the library `fade_exit` draws nothing here): `fade(now, start, end)` and `left_of(now, from)` (fx.blood, `FADE_NS` 200 ms). `notice_k(app, now)` colors the notice line in `foot` (`foot_button` takes a percent); `left_page`, `left_ns` and `over` in `draw` keep a closed settings, account or theme page while it fades. The loop redraws while either runs. Off with `animations` off. Tabs, panes and lists do not fade out.
- Bottom bar: `│` separators between the tool name, account and settings.
- Command palette: `palette.blood` has `matches(label, query)`, `rubbed(query)`, `commands(app, query) -> Vec<Act {name, keys, msg}>`, `palette_tab` (menu `PAL_MENU` 8). `Cmd.Palette` (Ctrl+Shift+P, keys.blood) opens and closes it; `pump` gives it typed letters (`ev.b`), arrows, Enter, wheel; `Msg` `Do(cmd)`, `Run(i)`. State `pal_text`, `pal_at`. `palette_tests.blood`: 1 test.
- Settings tab: `set_open` (set by `pump` when menu 3 shows), `settings_entry(app, view, w, h, top)`, `tab_count`, `in_settings`, `tab_at(app, x, y)`; `Msg` `ShowSettings`, `ShutSettings`.
- Drag out: `pull` is the held tab; on a release outside the window `tear_off(app, shells, n, window)` calls `yk_new(dir, shell)` (native/win.c, `--dir`, `--shell`; shell 4 opens settings). An idle shell closes here, a busy or only one stays. A pulled window has `own_tabs` off and does not write `tabs.txt`. win.c keeps the mouse captured while the left button is down.
- State lamp: `lamp_of(app, k)`: `■` fine, `◆` waits, `▲` failed. `tool_tag` shows the icon for an AI. Close targets are 24 pt. The shell button reads `new: <shell>`. Settings cards: actions, appearance, on / off, display; no zoom rows.
- Line above a shell: only for a pane with an AI (`tool_at`), with `topic_of(context, folder)` (shell.blood; empty until the chat has a topic). `shell_rect(app, k, cell)` gives a plain shell the whole cell; the loop relayouts when `app.claude` changes (`heads_seen`). Top tabs: `top_tab_w` grows to the longest name (150 to 320 pt), `words_in(bare_title(..), max)` shows whole words only, never `…`.
- Context percent: `CLAUDE_STATUS` writes `ctx-<session>.txt` in `%APPDATA%\yuukii`; `claude-context($id)` (watch.blood) reads it, else the last message of the transcript (200k window, 1M past 200k); `codex-context` uses `last_token_usage` / `model_context_window`. The `yks` title carries the percents in `tokens`; `foot` shows `gauge("ctx")`: green, yellow from 60, red from 85. The token totals are gone.
- Loader mark: `mark_row(view, key, text, cw, h, style)` puts each braille letter in its own cell, so a wider fallback font cannot wrap a row. Splash: `NAME_TOP` puts the name's small letters on the middle of the mark; the dot step follows `SPLASH_W`, so the picture is never wider than the window.
- Diff lines: `add-row` (watch.blood) wraps a long line under its text, up to 8000 rows; `take_answer` joins them with `std.text.push`; `code_view` keeps 20000 lines of scrollback.
- `ink(rgb)`, `vt_rgb(rgb)`: color conversions. `apply_theme(state, index)`: terminal palette; the cursor of the terminal gets the background color, so only the one of `fx.blood` is seen.
- `find(app, id) -> Option<index>`: pane id to list index.
- `on(app, msg, cmds)`: stores the click for `pump`.
- `cell(view, key, text, cw, style)`, `button_cell(..., msg)`: bar cells as wide as their text; the text is part of the key.
- `waiting(app) -> n`: number of panes that wait; used by `draw`.
- `state_text(app, k, palette) -> (word, color)`: `! WAITS`, `| run 00:05`, `idle`; used by `entry`.
- `entry(app, view, i, h)`: list entry: mark at the left of the shown one, icon (agent, else shell), context, state, note, `×` on the shown one; used by `draw`.
- `BAR_W` 64; `limit_text(label, percent, reset, bars)`, `limit_w(...)`: words and width of one limit; `gauge(app, view, label, percent, reset, bars)`: label, bar when wide, percent (warning from 70, removed from 85), time until reset as faint `(1h27m)`; used by `foot`.
- `running_tool(app)`: tool in the active shell. `foot(app, view, w)`: line below the active pane: 5h and week limits with the time left, tokens of the shell's conversation, then `+added -removed │ tool` at the far right (click: `Limits`); what has no room is left out, the limits first in line; used by `panel`.
- `rail_entry(app, view, i)`: icon (agent, else shell) of a pane in the folded sidebar; used by `draw`.
- `labelled(view, text, style)`: the mark in its own column, then the words; used by `choice`. `choice(app, view, key, text, w, msg, n)`: popup row; row `n` enters 30 ms after the one before.
- `themes(app, view, w, h)`: grid of all themes, each cell in its own colors, over the work area and code panel; used by `draw`.
- `split_area(app) -> Rect`: middle area without the meter line; used by `relayout`, `pump`, `run_command`. `loader(step) -> str`: `[   ===   ]`; used by `tile`.
- `tile(app, view, k, rect, main, many)`: one cell: header with title and state, then terminal or loader; glides and fades in; used by `work`.
- `work(app, view, w, h)`: the shown panes, each in its own padded layer of one stack, and `foot`; used by `draw`. Rows that change width use `Fill`: a key keeps its first fixed width.
- `panel(app, view, key, title, title_color, side, color, state, w, h)`: header and the diff; used by `draw`.
- `ask(app, view, w, h)`: the close question with `close (Enter)` and `keep (Esc)`; used by `draw`.
- `load_background(app, now, window)`: skips decoding when `bg_opacity == 0`, releases the old image and reads `bg_path` with `yk_image`, frees CPU RGBA buffer after uploading static images (`yk_free_image`); `Msg.BgOpacity` triggers lazy reload when crossing `0`. `yk_trim_ws()` trims startup/splash working set once `app.splash` ends. `pump` polls `sys_stats()` (`yk_sys_stats`) every 2 s in native C, starts the `pwsh.exe` watcher lazily (code panel open, picked/opened file, or AI agent running) and stops it after 30 s idle, and throttles `logo_view` redraws to 60 ms.
- `opacity_slider(app, view, w)`: the track in the settings actions card; `on_drag` sends `Msg.BgOpacity(percent)`. `agent.blood` `opacity(percent)` caps it at 60; stored as `background_opacity` (default 8), `App`/`Settings` `bg_opacity`, applied as the style opacity of `picture`. Also two palette commands (more, less). The first row of `themes` opens the Oh My Posh picker (`PromptTheme`).
- win.c: `yk_image(path) -> frames<<48|width<<24|height` (GDI+, all GIF frames, at most 300 and 96 MB, 1600 px a side, full alpha), `yk_frame_at(ms) -> index`, `yk_frame(index, out)`, `yk_pick(host, out) -> length` (Windows open dialog); `picked_image(host) -> path` (win.blood). `Msg` `BgPick`, `BgClear`; `App` `bg_path`, `bg_id`, `bg_w`, `bg_h`, `bg_load`, `bg_frames`, `bg_frame`, `bg_ns`.
- `line_color(palette) -> color`: the one color of all lines between the parts of the window (bar, sidebar, work area, meter line, panel borders); used by `draw`, `work`, `panel`.
- `draw(app, view)`: bar with shell switch and system numbers, list, `work` or the close question, diff or its `«` strip; the header shows the full folder when the program set no title; called by `pump`.
- `clock_text() -> str`: local `HH:MM`.
- `bind_font(window)`: Cascadia Nerd Font, else default mono. `metrics_for(window, face, pt, headless)`: cell size.
- `PROMPT`: PowerShell start command: puts `!` before the title when the last command failed, reports the folder (OSC 9;9), prompt `@ ` (git remote) and path, title = last command (else folder name), a `claude` function that adds `--settings claude.json`, an `agy` function that adds `--settings agy.json` (not when the user has an own `statusLine`), prediction list off, `Clear-Host`.
- `start_pane(app, id, profile, dir, shells) -> Option<Pane>`: starts a shell; used by `add_pane`.
- `relayout(app, shells, now, actions, window)`: a split pane gets the size of its cell, others the whole area; focus to the active one, code panel marked stale.
- `flush(app, shells, k, now, actions, window)`: pane actions: PTY write and resize, clipboard, title, bell and OSC notification (`raise_alert`), web link (`open_url`), folder change.
- `close_pane(app, shells, id, window) -> bool`: false for the last pane. `request_close(...)`: asks first when the shell is busy. `add_pane(app, shells, id, profile, dir, window)`: adds, or undoes with a notice.
- `set_font(app, pt, window)`: text size of all panes, 8 to 32.
- `run_command(app, shells, cmd, now, actions, window) -> bool`: does a `Cmd`; false means exit.
- `click(app, shells, msg, now, actions, window) -> bool`: does a `Msg`; used by `pump`.
- `code_view_sb(app, rows, cols, scrollback)`, `code_view(app, rows, cols)`: read only terminal for the diff (`8000` default; `0` when closed or used for title parsing).
- `triple(rgb) -> "r;g;b"`. `report(app, line, now)`: takes the first answer line into bar, diff header, meters; used by `take_answer`.
- `pump(app, shells, window, shot, demo)`: main loop: read shells and events (close question, window focus and jump, wheel over the diff, drag of a panel edge, window close asks when a shell is busy, a press on a side cell raises it, a press in the terminal holds the pointer until release, loaders, animation ticks for a headless window), pane states and notes, watcher titles `yks:` (numbers, busy, tools, limits) and `yk:n` (answer ready), open or close the diff panel, `ask_watcher` when stale (at most every 0.5 s), start notification and link helpers, `save` every second. Waits 0, 4, 8 or 16 ms (shortcut: polling).
- `env_or(name, fallback)`: environment value. `run(shot, demo, theme) -> exit code`: window, `load`, `restore`, loop, cleanup.
- `main()`: flags `--screenshot <png>`, `--demo`, `--theme <0..39>`.

## host.blood
- `busy(app, k)`, `any_busy(app) -> bool`: a program runs in the pane, or it waits; used by `request_close`, `pump`.
- `raise_alert(app, k)`: marks the pane; without window focus sets `alert` and `jump`; used by `flush`.
- `helper(helpers, program, args)`, `reap(helpers)`: hidden short programs (notification, link); used by `pump`.
- `start_watcher(app, meters)`: writes `WATCH_SCRIPT` to `%TEMP%` and starts it with `pwsh`, else Windows PowerShell (`-ExecutionPolicy Bypass`); used by `pump`.
- `ask_watcher(app)`: writes the request file; `take_answer(app, now)`: reads the answer: `report`, `files`, pane `change`, the diff terminal scrolled to the first change; used by `pump`.
- `current_settings(app)`, `tabs_text(app)`, `save(app)`, `saved_text(path)`, `load(app, keep_theme, window)`, `restore(app, shells, window)`, `seen(list, text)`: settings, shells of the last run, `claude --continue` once per folder.
- `git(dir, args) -> Option<str>`, `add_worktree(app, shells, window)`: `<repo>-wt<n>` on branch `yuukii/wt<n>` and a shell in it; never removes one.
- `there(path) -> bool`: the path exists. `refresh_limits(app)`: checks `file_mtime` before reading `claude-usage.json`, `claude-hud/usage.json`, and `agy-usage.json` directly in Blood (`app.lim_mtime`). `refresh_git_bar(app, now)`: fast-skips folders without `.git`, else runs short-lived `git` directly when the watcher is off to keep bar branch, file, and `+ / -` counts live.
- `edge_at(app, x, y) -> 0|1|2`, `drag_to(app, x) -> bool`, `move_edge(app, way)`, `whole(f32) -> u64`: resize of the list and the diff; used by `pump`, `click`.

## agent.blood
- `CLAUDE_SETTINGS`, `REPO_URL`, `APP_VERSION`, `UPDATE_SCRIPT` (GitHub Releases stream updater with byte-accurate progress & foreground launcher), `NAV_PS1` (PowerShell arrow-key `ls`/`lsi` with `-OutDir`, pure ASCII `[char]0x...` glyphs for Windows PowerShell 5.1), `NAV_SH` (POSIX/Bash/WSL arrow-key `ls`/`lsi` with `ykopen:` OSC 0), `NAV_CMD` / `NAV_CMD_LS` (`cmd.exe` `lsi.cmd`/`ls.cmd`), `Snippet`, `SAMPLE_SNIPPETS`, `parse_snippets`, `expand_snippet` (`{dir}`, `{branch}`, `{file}`), `parse_ssh_config`, `format_ssh_entry`, `is_suspicious_paste` (ClickFix check), `VAULT_EXPORT_PS1`, `VAULT_IMPORT_PS1`, `Tunnel`, `SAMPLE_TUNNELS`, `parse_tunnels` (`rdp`, `ssh-local`, `ssh-remote`, `cloudflared`), `E2EE_PUSH_PS1`, `E2EE_PULL_PS1`. `sync/`: `server.py` (zero-dep self-hostable ciphertext store), `mobile-remote.py` (zero-dep token-gated mobile/Linux web remote), `Dockerfile`, `README.md`. `claude_limits_settings(home)`: the same with a `statusLine` that runs the script by its full path (Git Bash and PowerShell); `CLAUDE_STATUS`: its script, saves `rate_limits` to `claude-usage.json` (ISO reset times), prints nothing; `load` (host.blood) writes `claude-status.ps1` and picks the settings. `split(text, sep)`, `plain(text)` (safe characters only), `short_name(name, max)` (cuts before the extension; used by `files`), `tool_icon(tool, shell)` (`✻` claude, `⬡` codex, `✧` agy, else the shell mark; used by `entry`, `rail_entry`, `tile`), `safe_url(url)` (http, https), `alert_script(body)`: toast and taskbar flash, `bit(digits, i)`.
- `reset_of(text, tool, which) -> str`: time left of one window (same places as `limit_of`). `nth(text, sep, i) -> str`: part i, empty when none; used by `reset_of`, `foot`.
- `json_obj_slice(text, key)`, `json_pct_after(text, key)`, `json_rem_used_pct(text)`, `parse_claude_usage(text)`, `parse_agy_usage(text)`: pure Blood JSON parsers for local AI limit files.
- `AGY_SETTINGS`, `AGY_STATUS`: session settings and status line script of `agy`. `tool_name(tool)`, `tool_at(digits, i)`, `limit_of(limits, tool, 0 five hours | 1 week)`, `has_limit`, `shown_tool(limits, pick, running)` (pick with numbers, else the running AI, else the first with numbers), `next_pick(...)`: rules of the meter line.
- `Settings`, `read_settings(text, base)`, `write_settings(s)`, `flat_line(line)` (a JSON line as `name=value`), `json_text(text)` (write_settings writes JSON), `number(text, fallback)`, `plain_line(line)`, `onoff(v)`; `Tab`, `write_tab(t)`, `read_tabs(text)` (12 at most). `cursor_name`, `named(v, count, name, fallback)` (a name or the old number), `theme_name`, `flag(bits, bit, on)`. Booleans for each bar part and effect, `notify_secs`, `prompt`.
- host.blood: `apply_settings(app, s, sh)` puts the choices into the running app (`load`, `reload`); `reload(app, sh)` takes an edit of `settings.json` (checked each second before `save`; `App.seen` is the last text). `notice_ns(app)` in main.blood: 10 s by default.

## watch.blood
- Window title: `yks:numbers#busy#tools#limits#resets#tokens`; `pump` reads six parts into `App.system, kids, claude, limits, resets, tokens`.
- Script helpers: `at(time)` time left (`12m`, `1h29m`, `3d11h`), `short(n)`, `num(line, name)`, `claude-tokens(pid)` (reads only new bytes of the transcript of that session; `tok` = input, cache write, output; `cached` = cache reads), `codex-tokens` (newest session file). `*-limits` return `percents|resets`.
- `claude-limits` reads the newer of `%APPDATA%\yuukii\claude-usage.json` and the claude-hud file, and keeps a value until its window resets (file 7 days at most). `state(top)`: branch, changed files and counts of one repository, kept 1.5 s; used by `answer`. The loop sleeps 50 ms. The meter line always names the AI of the active shell.
- `WATCH_SCRIPT`: the one hidden PowerShell. Every 2 s title `yks:C:n%  R:memory  G:n%  S:speed#busy#tools#limits` for the process tree of Yuukii only (`own`: CPU share, working set, bytes read and written; the GPU engines of those processes every 4 s; shells are children of Yuukii in start order). Request file: number, rows, cols, picked file, colors, folders (shown first), `end`. Answer file: report `branch|added|removed|file|line|fileAdded|fileRemoved|empty|empty|age`, changed files (tab separated `path|a|d`), one note per folder, first row, diff rows (1500 at most); then title `yk:number`. `clip`, `claude-limits`, `codex-limits`, `agy-limits` read the usage every 4 s; the first tool below a shell wins.

## docs/brand/spin.py and fetch.blood
- `filled(x, y)`: is a grid point in the mark (reads `piece_rect` rows of `brand.blood`). `frame(turn)`: one view, `@ # %` front faces, `:` sides; writes `fetch.blood`. Run it again when the grid changes.
- `fetch.ps1` (in `FETCH_PS1`): `-Still`; `Get-Logo(i)` colors a frame; prints `fastfetch --logo none` at the right of the logo; turns until a key or 20 s; no logo under 72 columns; no turn when the lines do not fit the pane.

## posh.blood (Oh My Posh)
- `POSH_PS1`, written to `%APPDATA%\yuukii\posh.ps1`; each pwsh shell dot-sources it. `yk-posh(name)`: loads a theme into `$global:yk_posh`, which the Yuukii prompt calls. `yuukii-theme`: picker with live preview (Up, Down, letter, Enter, Esc); saves the name as `prompt_theme` in `settings.json`.

## brand.blood
- Made by `docs/brand/make.py`. `SNOW_ROWS` 7, `snow_row(i)`: the mark of 雪 as 12 braille characters; `flake_row(i, fall)`: the four flakes, `fall` 0 to 2 dots down; used by `tile` (loader). `brand_tests.blood`: 1 test.
- `make.py`: `STROKES`, `FLAKES`, `flake_cells(fall)`, `GLYPHS`, `word()`, `bold(cells)`, `layers`, `mark_at`, `word_at`, `svg`, `png_bytes`, `save`, `icon(path)`, `braille(cells)`, `blood()`; asserts that no flake meets a stroke or shares a character.

- `PIECES`, `splash_data()`: the falling pieces (asserted to be exactly the mark) and the dot letters; written to `brand.blood` as `RECTS`, `piece_rect(i)`, `WORD_W`, `word_row(i)`.

## splash.blood
- `SPLASH_W` 154, `SPLASH_H` 58 (dot grid), `SPLASH_MS` 2500, `OUTRO_MS` 550, `SIDE`, `TOP` (margins).
- `splash_cells(ms) -> Vec<u64>`: the picture at one time (0 empty, 1 ink, 2 accent): pieces fall, then the name slides from the right and decodes; used by `splash_view`.
- `leave(grid, ms)`: the exit picture: columns fall out, accent dots fly out on an arc; used by `splash_cells`.
- `splash_view(app, view)`: single `v.col` canvas using `v.paint_rect` (avoids ~8,900 UI Box nodes) centered in the window; used by `draw` while `App.splash`.
- `splash_tests.blood`: 2 tests (starts empty and ends as mark and name; empties on leaving).
- `pump` ends it after `SPLASH_MS + OUTRO_MS`; a key or click jumps to the exit; animations off ends it at once; `run` turns it off for a test picture without `--splash`.

## fx.blood
- `FX_TRAIL` 1, `FX_CRT` 2, `FX_SPOT` 4, `FX_BLINK` 16, `FX_SWEEP` 32 (bell flash, shake, success pulse), `FX_DIM` 64, `FX_DEFAULT` 113; times `TRAIL_NS`, `GLIDE_NS` 100 ms, `FLASH_NS`, `SHAKE_NS`, `BLINK_STOP_NS`, `FADE_NS` 200 ms, `FADE_OUT_NS` 160 ms (20% shorter exits, quadratic ease-out).
- `Fx` (times and places of the events, incl. `knob_ns`, `press_ns`, `press_id`), `Fx.new()`, `phase(now, at, length) -> Option<0..1>`, `entered(fx, n)` (popup row ease-out), `knob_stretch(fx)` (12% slider knob stretch), `press_scale(fx, id)` (0.97 button press scale), `accent_edge(v, w, open, accent)` (2 pt animated accent sweep + colored shadow), `move_cursor(fx, x, y, now)`, `cursor_at(fx)` (gliding place), `gliding(fx)`, `blink_fade(now, typed)`, `copies(cells)` (cursor copies of a trail, 4 to 48; `fx_layer` draws them in the cursor shape), `shake(fx)`, `animating(fx, effects)`.
- `params`, `shade(view, rect, material, color, numbers)`: paint with a shader material. `fx_layer(...)`: background, own cursor (block see-through, bar, underline; a border without window focus), trail, spotlight, CRT, flash over the middle area; used by `work`.

## win.blood and native/
- `win.blood`: `extern service Native` (`yk_attach`, `yk_window`, `yk_drop`, `yk_clip`, `yk_shaders`, `yk_image`, `yk_free_image`, `yk_frame_at`, `yk_frame`, `yk_trim_ws`, `yk_file_mtime`, `yk_sys_stats`, etc.); `file_mtime(path) -> u64`, `sys_stats() -> str`, `taken_paths(clip) -> str`: quoted paths of dropped files, or of a clipboard picture or files.
- `native/win.c`: `proc` (window subclass: own buttons and left bar take clicks, file drop), `add_path`, `add_drop`, `pt_scale`, `yk_attach` (no Windows buttons), `yk_window` (0 min, 1 max or restore, 2 close), `yk_drop`, `yk_clip` (picture saved to `%TEMP%\yuukii-<n>.png`), `yk_shaders` (loads the shaders), `yk_image` (`BG_SIDE` 1280, `BG_BYTES` 32 MB), `yk_free_image`, `yk_trim_ws` (`K32EmptyWorkingSet`), `yk_file_mtime` (`GetFileAttributesExW` 64-bit `ftLastWriteTime`), `yk_sys_stats` (single `OpenProcess` pass caching `cur_ws`/`cur_ct` + `CreateToolhelp32Snapshot` + `K32GetProcessMemoryInfo` + `GetProcessTimes` + `GetProcessIoCounters` + `read_node_tool` PEB command-line check + `sample_gpu_pdh` dynamic `pdh.dll` GPU engine counter → `C:n%  R:mem  G:n%  S:speed#busy#tools#tabMems`).
- `native/fx.hlsl`: `yk_material`: 1 cursor trail, 2 background, 3 CRT lines, 5 spotlight, 7 bell flash, 8 soft color (glow of the main cell).
- `native/make.py`: puts fx.hlsl into Blood's shader file and writes `native/shaders_inc.h` (generated). Run it after each change of fx.hlsl.

## layout.blood
- `NAV_H` 28, `HEAD_H` 20, `FOOT_H` 20 (meter line), `STRIP_W` 24 (closed diff panel), `WORKING_NS` 90 s, `LIST_W` 252, `LIST_MIN` 200, `LIST_MAX` 420, `CODE_MIN` 240, `WORK_MIN` 320, `GRIP` 4, `RAIL_W` 66 (folded sidebar, also the width of `yuukii` in the bar), `GAP` 1 (lines between the parts), `SPLIT_GAP` 1, `MIN_CELL_W` 160, `MIN_CELL_H` 90 (split), `CODE_MIN_WIN` 900: sizes.
- `Layout { ids, active, next_id, group }` (`group`: split panes, main first), `Rect { x, y, w, h }`.
- `Layout.new()`, `count()`, `id_at(i)`, `focused()`.
- `Layout.add() -> id` (shows it alone), `split() -> id` (new main pane of the split), `close(id) -> bool` (false for the last pane), `select(i)`, `step(forward)`.
- `Layout.place(id) -> Option<index in the split>`, `shown() -> Vec<id>` (focused first), `raise()` (the focused split pane goes first).
- `split_rect(i, n, rect) -> Rect`: spiral cell; `can_split(n, rect) -> bool`: the smallest cell stays readable.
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
- `ago(ns) -> str`: `40s` (steps of 10), `3m`. `repeat(mark, n)`: a mark n times. The output graph (`Meter`) is removed. `fields(text) -> Vec<str>`: `split` at `|`. `percent_of(text) -> Option<u64>`.

## shell.blood
- `PROFILE_COUNT` 5. `profile_name(i) -> str`: pwsh, cmd, bash, wsl, nu; index wraps; used by `draw`, `start_pane`, `run_command`.
- `profile_icon(i) -> str`: mark of the shell from the user icon table (pwsh ⌘, cmd ⌨, bash ⌥, wsl ♟, nu ◇); used by `draw`, `start_pane`.
- `failed_title(title) -> (failed, rest)`: the `!` that `PROMPT` puts before the title; used by `flush`.
- `context_of(title) -> str`: program title for the header: `x.exe` becomes `x`, `cmd.exe - ` is removed, 80 characters; used by `flush`.
- `first(text, max) -> str`: first `max` characters; used by `context_of`.
- `folder_of(path) -> str`: last part of a folder path; used by `draw`, `entry`.
- `spawn_profile(i, fetch, dir, size) -> Option<LocalSession>`: starts the shell in `dir` (pwsh falls back to powershell; Git Bash has a fixed path); used by `start_pane`. `fetch` 1 (spin) or 2 (still, when animations are off): pwsh and cmd run `fetch.ps1` as a script block.

## Tests
- `layout_tests.blood`: 10 tests (add, close, step, split, split cells, areas, folded sidebar, entry height, code panel rule, dragged widths).
- `status_tests.blood`: 5 tests (loader wrap, state line, age and marks, report fields, graph).
- `theme_tests.blood`: 3 tests (contrast 4.5 for all 40, index wraps, given colors kept).
- `keys_tests.blood`: constants `WIN_CTRL`, `WIN_SHIFT`, helper `on_windows`; 4 tests.
- `shell_tests.blood`: 5 tests (profile names, icons, pane context, folder name, failed mark).
- `agent_tests.blood`: 9 tests (agent marks, file names, safe notification text, web links only, busy digits, settings, saved shells, meter line tools, reset times and tokens).
- `fx_tests.blood`: 5 tests (phase, trail jump, blink, menu stagger, cursor glide).

## Additions by Antigravity (2026-12-30, names from its handoff note; inputs and callers not yet listed)
- Keys: `Cmd.Paste` (`Ctrl+V`), `Cmd.Undo` (`Ctrl+Z`, per pane `undo_len`, `undo_at`). `flush` pastes plain multiline text with no question; control characters still ask (`asking` 3).
- `Ctrl+click` opens a file in the right code panel: `win_path`, `is_abs_path`, `resolve_file`, `strip_line_suffix`, `clean_file_tag`, `tag_at`; `app.open_file` sets `app.pick`, pins `code_open` (`code_pin = 1`), relayouts, and calls `ask_watcher` immediately. `watch.blood` shows git diff if changed, else full line-numbered file text (up to 2 MB / 8000 rows).
- Sidebar: `tool_tag(tool, profile)`; `account_tab`, `settings_tab` replace the popups.
- Fonts: `FONT_COUNT`, `font_label`, `font_slug`, `font_install_script`; downloads from Google Fonts and registers for the user; `font_family` in `settings.json`.
- Motion: `LOGO_MS`, `word_cells`, `logo_view`, `SCRAMBLE_NS`, `scramble_text`, `scrambling`, `scr`.
- Display switches (`UI_USAGE` is the CPU, RAM, GPU and speed readout; `UI_LIMIT` is the limits and tokens): `UI_LIMIT`, `UI_USAGE`, `UI_CLOCK`, `UI_FILE`, `UI_LINES`, `UI_DEFAULT`; `ui_flags` in `settings.json`, `Msg` `UiToggle(bit)`.
- Ghostty-inspired features (2026-12-31): OSC 133 (`A`/`B`/`D`) in `PROMPT`, `prompt_rows`, `Alt+Up/Down` (`PrevPrompt`/`NextPrompt`), exit status/duration badge (`✓/✕ Ns`); Split Zoom (`Ctrl+Shift+Enter`, `split_zoom`, `[ZOOM]` + hidden wait badge); User Shader folder (`%APPDATA%\yuukii\shaders\custom.hlsl`, `yk_load_shader_file`, `open_shaders_dir`, `reload_user_shader`); OS Dark/Light sync (`yk_sys_dark`, `theme_sync`); Leader Chord (`Ctrl+Space`, `chord_cmd`, bottom-bar hint); Settings JSON validation (`validate_settings_json`, `settings_err`); Live Terminal Inspector (`Ctrl+Shift+I`, `inspect_on`, `inspector_panel`); Secure Password Input lamp (`is_password_prompt`, `secure`, `🔒`).
- Blood 0.0.28 upgrades (2027-01-01): `layout.blood` adds `split_rect_ratio(i, n, r, ratio)` (clamped `0.2..0.8`) and `split_rect` delegating to 50/50. `host.blood`: `edge_at` returns `3` on the split divider and `drag_to` resizes `app.split_ratio`. `main.blood`: `split_ratio` field used across `work()`, `relayout()`, and `pump()` hit tests; native `motion.WheelEase` smooth scroll. `watch.blood`: `$script:paneSid` caches resolved Claude session ID per PID to avoid flicker/collisions. `history.blood` + `history_tests.blood`: persistent `bsqlite` FTS5 search archive (`sql_quote`, `history_init`, `history_add`, `history_search`).
