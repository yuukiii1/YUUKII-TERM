<p align="center">
  <img src="docs/brand/readme-hero.svg" alt="yuukii — snow settles. the work stays." width="100%" />
</p>

<p align="center">
  <a href="../../releases/latest"><img alt="release 0.1.4" src="https://img.shields.io/badge/release-0.1.4-7AA2F7?style=flat-square&labelColor=181A1F" /></a>
  <img alt="windows x64" src="https://img.shields.io/badge/platform-windows%20x64-E8E9ED?style=flat-square&labelColor=181A1F" />
  <img alt="blood 0.0.27" src="https://img.shields.io/badge/built%20with-blood%200.0.27-5FD38D?style=flat-square&labelColor=181A1F" />
  <img alt="ram ~362MB total" src="https://img.shields.io/badge/ram-~362MB%20total-5FD38D?style=flat-square&labelColor=181A1F" />
  <img alt="license MIT" src="https://img.shields.io/badge/license-MIT-BB9AF7?style=flat-square&labelColor=181A1F" />
</p>

<p align="center">
  <a href="#preview">preview</a> &nbsp;·&nbsp;
  <a href="#why-yuukii-is-better">why better</a> &nbsp;·&nbsp;
  <a href="#what-is-original">original</a> &nbsp;·&nbsp;
  <a href="#customize-everything">customize</a> &nbsp;·&nbsp;
  <a href="#install">install</a> &nbsp;·&nbsp;
  <a href="#shortcuts">shortcuts</a> &nbsp;·&nbsp;
  <a href="#build">build</a>
</p>

<p align="center">
  A native Windows terminal built for people who run more than one AI agent at the same time. It tracks which agent is working, which one waits for you, how much quota is left, and what files just changed — all inside one 3.8 MB window without opening a separate editor or browser.
</p>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## preview

Fresh captures from `yuukii.exe` on Windows 11.

### what is new in 0.1.4
- **Under 500 MB RAM:** Total Working Set dropped from ~642 MB to **~362 MB** with 2 PowerShell tabs (`yuukii.exe` uses **~51 MB WS**). Native C stats (`yk_sys_stats`), PDH GPU engine counter (no WMI), lazy watcher, direct AI limit JSON reads, and on-demand `git` status.
- **Bundled out of the box:** `fastfetch.exe`, `lua55.dll`, and `oh-my-posh.exe` ship inside both the installer and zip.
- **3.5x faster `pwsh` tabs:** `-NoProfile`, cached Oh My Posh init (`omp-cache.ps1`), UTF-8 fix, and instant first-byte tab reveal.
- **Ghostty-inspired tools:** Split Zoom (`Ctrl+Shift+Enter`), Live Terminal Inspector (`Ctrl+Shift+I`), Leader Chords (`Ctrl+Space`), Custom HLSL Shaders (`shaders/custom.hlsl`), persistent OS Dark/Light theme sync, `settings.json` error validation, exact OSC 133 prompt jumping (`Alt+Up/Down`), and secure password prompt lamp (`🔒`).
- **Interactive `ls` navigator:** Run `ls` (no args) or `lsi` to browse folders with arrow keys; `Shift+Enter` selects a folder and exits.
- **Explorer integration:** Toggle **Open in Yuukii** right-click menu in Settings (no admin rights needed) for folders and `.ps1`, `.bat`, `.cmd`, `.sh`, `.py`, `.js`, `.ts`, `.rs`, `.go`, `.rb`, `.lua` scripts via `--run`.
- **Settings search, polish & updater:** Live Settings search bar, full-width bordered bottom bar, flush tab close buttons, red/green command fade toggle + intensity slider (0–100%), top-half seasonal snow (auto-off after Jan 15), in-app GitHub Releases updater, and MIT `LICENSE`.

<p align="center">
  <img src="docs/shots/main.png" alt="yuukii main window with workspace and live diff panel" width="100%" />
</p>

### multi-pane split & theme preview *(scripted demo)*

<p align="center">
  <img src="docs/shots/demo.png" alt="yuukii spiral split demo in default theme" width="49%" />
  <img src="docs/shots/tokyo.png" alt="yuukii spiral split demo in tokyo night theme" width="49%" />
</p>

<details open>
  <summary><b>command palette, settings & start screen</b></summary>
  <br />
  <p align="center">
    <img src="docs/shots/palette.png" alt="yuukii command palette" width="32%" />
    <img src="docs/shots/settings.png" alt="yuukii settings panel" width="32%" />
    <img src="docs/shots/splash.png" alt="yuukii animated snow mark start screen" width="32%" />
  </p>
</details>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## why yuukii is better

Standard terminals treat an AI agent like any other text program. Once you run three agents across three repositories, you lose track of who stalled, what changed, and which session is close to its rate limit.

| problem | Windows Terminal / Tabby | yuukii |
| --- | --- | --- |
| **Knowing which agent waits** | Click through tabs one by one | `■ ◆ ▲` state shape on every tab, blinking waits button, Windows toast, taskbar flash, and click-to-jump |
| **Reading what changed** | Switch to VS Code or run `git diff` | Built-in right panel updates live as files change; `Ctrl+click` opens any file right there |
| **Tracking rate limits** | Install separate statuslines or check the browser | One meter line shows `5h`, `week`, reset countdowns, and `ctx %` for the active shell |
| **Running parallel agents** | Create branches and worktrees by hand | Press `Ctrl+Shift+N` to create `<repo>-wt<n>` and open a shell inside it |
| **Window chrome & space** | OS titlebar plus a separate tab bar | One 28 px frameless bar, folding sidebar rail, and spiral splits |
| **Memory & binary size** | Electron terminals (Tabby) use hundreds of MB | Compiled Blood + Win32 C + Direct3D (~3.8 MB executable) |

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## what is original

These parts were designed and written specifically for Yuukii rather than copied from a plugin or template:

- **Agent state lights (`■ ◆ ▲`).** Shape changes as well as color, so you can read healthy (green), waiting (amber), and failed PowerShell commands (red) at a glance.
- **Live diff + `Ctrl+click` file viewer.** The right panel streams the colored git diff of the newest changed file (wrapping long lines up to 8,000 rows). `Ctrl+click` any file link or tagged path (`@file`, `dir/file.ext`) to open it immediately inside Yuukii — colored diff if modified in git, or full line-numbered text if unchanged (up to 2 MB).
- **Unified AI meter line.** Follows the active shell across **Claude Code** (`✻`), **Codex** (`⬡`), and **agy** (`✧`), showing `5h` and `week` limits, reset timers, and `ctx %` (green below 60%, yellow 60–84%, red 85%+).
- **Worktree per agent (`Ctrl+Shift+N`).** Gives every agent its own folder and branch (`yuukii/wt<n>`) so parallel edits do not collide.
- **Scoped process-tree telemetry.** `C: R: G: S:` in the top bar counts CPU, RAM, GPU, and read/write speed **only** for Yuukii and its child shells — not the whole PC.
- **Single-grid square-dot brand.** The `雪` mark, wordmark, app icon, start screen animation, and optional 3D-spinning ASCII `fast_fetch` logo are all generated from one grid in `docs/brand/make.py`.
- **Direct3D HLSL effects.** Custom shaders drive the gliding cursor, cursor trail, soft blink, spotlight, dim side cells, CRT scanlines, bell flash, and screen shake.
- **Cross-shell `ls` / `lsi` navigator.** Arrow-key folder browser across `pwsh`, `cmd`, `bash`, and `wsl` — press `Shift+Enter` to enter a folder, open `.txt` files right in the code panel, or run/open any app or script.
- **SSH & Tunnels tab + Broadcast + Snippets.** Dedicated `ssh` tab between `account` and `settings` auto-reads `~/.ssh/config` and `tunnels.json` (`rdp` via `mstsc.exe`, `ssh -L/-R`, `cloudflared`). Press `Ctrl+Shift+Y` to broadcast input across split panes. Use `snippets.json` (`{dir}`, `{branch}`, `{file}`) from `Ctrl+Shift+P`.
- **Security & output flood guard.** OSC 8 link preview/confirm, ClickFix suspicious-paste warnings, and a `64 KB`/frame PTY byte cap keep `Ctrl+C` instant.
- **Self-hosted E2EE sync & mobile/Linux web remote.** Optional `sync/server.py` (Docker-ready ciphertext store) with client AES-256-CBC push/pull and `sync/mobile-remote.py` token-gated web console.
- **Bespoke native Win32 installer.** No Inno Setup dialog and no WebView2 download — `installer/windows-custom/setup.c` compiles into one self-contained ~4 MB executable with the animated snow mark, embedded payload, live extraction log, `PATH` toggle, and `--uninstall`.

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## customize everything

Every choice is stored in `%APPDATA%\yuukii\settings.json`. Edit it from `settings > open settings file` or directly in any editor — **Yuukii picks up changes within 1 second** without restarting.

| category | keys / files | what you can change |
| --- | --- | --- |
| **themes & colors** | `theme`, `themes\*.json`, `color_*` | 41 built-in WCAG-checked themes (contrast ≥ 4.5:1), custom JSON theme files, and per-role hex overrides (`bg`, `surface`, `text`, `muted`, `accent`, `second`, `added`, `removed`, `warning`) |
| **background media** | `background_image`, `background_opacity` | Full-window static image or animated GIF with a live 0–60% opacity slider |
| **font & cursor** | `font`, `font_family`, `font_ligatures`, `cursor` | Size `8–32`, font picker, `block`, `bar`, or `underline` cursor |
| **shells & prompt** | `shell`, `profiles.json`, `prompt_theme`, `fast_fetch` | `pwsh`, `cmd`, `bash`, `wsl`, custom shell profiles, Oh My Posh live preview picker, and 3D ASCII fastfetch logo |
| **layout** | `tabs_top`, `sidebar`, `panel_opens_itself`, `sidebar_width`, `panel_width` | Tabs on the side or top, folding rail, auto-opening code panel, remembered drag widths |
| **display toggles** | `show_limits`, `show_usage`, `show_clock`, `show_file_name`, `show_line_counts` | Show or hide every bar readout independently |
| **shader effects** | `animations`, `smooth_scroll`, `cursor_trail`, `soft_blink`, `bell_and_success`, `dim_side_cells`, `spotlight`, `old_screen` | Turn every effect on or off one by one (`smooth_scroll` works independently of `animations`) |
| **alerts & hotkeys** | `notify`, `notification_seconds`, `command_notice_seconds`, `dropdown_hotkey`, `dropdown_height`, `shortcut_<action>` | Wait notification duration (`1–600 s`), command-end notice, global Quake-style drop-down hotkey, and custom keybindings |

<details>
  <summary><b>default brand palette (<code>yuukii</code> theme)</b></summary>
  <br />

  | role | hex | job |
  | --- | --- | --- |
  | `ink` | `#101114` | window and terminal background |
  | `panel` | `#181A1F` | bar, sidebar, and meter line |
  | `snow` | `#E8E9ED` | primary text and mark strokes |
  | `frost` | `#9A9FAA` | secondary labels and quiet text |
  | `flake` | `#7AA2F7` | the four flakes and active accent |
  | `added` | `#5FD38D` | added lines and healthy state |
  | `removed` | `#F7768E` | removed lines and error state |
  | `warning` | `#E5C07B` | agent waiting signal |
</details>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## install

Requires **Windows 10 (1809+) or Windows 11, 64-bit**. Optional tools: PowerShell 7, Cascadia Code Nerd Font, Git, Claude Code / Codex / agy, `fastfetch`, Oh My Posh.

<details open>
  <summary><b>option 1 — custom native win32 installer (recommended)</b></summary>
  <br />
  Download <code>yuukii-0.1.4-installer-win64.exe</code> from <a href="../../releases/latest">Releases</a> and run it.
  <ul>
    <li>Per-user install (no admin prompt) into <code>%LOCALAPPDATA%\Programs\yuukii</code>.</li>
    <li>Optional Desktop shortcut, optional per-user <code>PATH</code> entry, and Start Menu + Windows Installed Apps uninstaller.</li>
    <li>Settings in <code>%APPDATA%\yuukii</code> are preserved on uninstall.</li>
    <li>The binary is unsigned, so Windows SmartScreen may ask — click <b>More info</b>, then <b>Run anyway</b>.</li>
  </ul>
</details>

<details>
  <summary><b>option 2 — portable zip</b></summary>
  <br />
  1. Download <code>yuukii-0.1.4-win64.zip</code> from <a href="../../releases/latest">Releases</a>.<br />
  2. Unzip the whole folder and keep <code>yuukii.exe</code> and <code>vcruntime140.dll</code> together.<br />
  3. Run <code>yuukii.exe</code>.
</details>

<details>
  <summary><b>option 3 — build installers from source</b></summary>
  <br />

  ```powershell
  python release.py                                       # dist/yuukii-0.1.4-win64.zip
  powershell -File installer/windows-custom/build.ps1     # dist/yuukii-0.1.4-installer-win64.exe
  powershell -File installer/windows/build_installer.ps1  # dist/yuukii-0.1.4-setup-win64.exe (Inno fallback)
  ```
</details>

<details>
  <summary><b>macOS status</b></summary>
  <br />
  <code>yuukii.exe</code> is a Windows PE64 binary built against Win32 (<code>native/win.c</code>), Direct3D (<code>native/fx.hlsl</code>), and PowerShell (<code>watch.blood</code>). The native macOS <code>.dmg</code> packager lives in <a href="installer/macos/build_dmg.sh">installer/macos/build_dmg.sh</a>; see <a href="installer/macos/README-MACOS.md">README-MACOS.md</a> for the porting steps required to compile a native macOS binary.
</details>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## shortcuts

<details open>
  <summary><b>keyboard and mouse controls</b></summary>
  <br />

  | input | action |
  | --- | --- |
  | `Ctrl+Shift+P` | command palette (every action and setting) |
  | `Ctrl+Shift+T` | new shell |
  | `Ctrl+Shift+D` | split pane (infinite spiral) |
  | `Ctrl+Shift+N` | new git worktree shell |
  | `Ctrl+Shift+W` | close shell (asks first if busy) |
  | `Ctrl+Shift+S` | switch shell profile (`pwsh` / `cmd` / `bash` / `wsl`) |
  | `Ctrl+Shift+U` | settings tab |
  | `Ctrl+Shift+E` | next theme |
  | `Ctrl+Shift+G` | open or close code / diff panel |
  | `Ctrl+Shift+B` | fold or open sidebar |
  | `Ctrl+Shift+L` | next AI tool in the meter line |
  | `Ctrl+Shift+M` | toggle animations |
  | `Ctrl+click` | open file in right code panel (web links open in browser) |
  | `Ctrl+Tab` / `Alt+1..9` | switch shells |
  | `Alt+Shift+Arrows` | resize sidebar and code panel |
  | `Ctrl+=` / `Ctrl+-` / `Ctrl+0` | zoom in / out / reset |
  | `Ctrl+Shift+C / V / F` | copy / paste / search scrollback |
  | `Ctrl+Z` | undo last typing in a shell |
  | middle-click tab | close tab |
  | right-click sidebar | pick shell type |
  | drag tab out | open shell in a new window |
  | drop file / paste image | type its quoted path into the shell |
</details>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## build

Written in [Blood](https://github.com/anomalyco/blood) 0.0.27 (MIT), with Win32 C and Direct3D HLSL.

```powershell
$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"
blood check
blood test
blood build yuukii.main --release -o yuukii.exe
python release.py
```

<details>
  <summary><b>repository map</b></summary>
  <br />

  - `main.blood` — window, event loop, rendering, split layout, command palette
  - `host.blood` — watcher bridge, alerts, settings hot-reload, git worktrees
  - `watch.blood` — hidden PowerShell watcher (git diff, file viewer, AI limits, telemetry)
  - `agent.blood` — Claude Code, Codex, and agy rules and usage parsing
  - `theme.blood` — 41 WCAG-checked palettes and custom JSON themes
  - `fx.blood` + `native/` — Win32 chrome, Direct3D shaders, cursor trail, smooth scroll
  - `installer/` — custom native Win32 installer, Inno Setup fallback, macOS DMG scaffold
  - `docs/brand/` — single-grid brand generator (`make.py`, `spin.py`, `make_readme_svgs.py`)
  - [`MAP.md`](MAP.md) — complete index of every file and function
</details>

## docs

- [User Guide](docs/GUIDE.md) — setup, keys, agents, `settings.json`, troubleshooting
- [Features & State](docs/FEATURES.md) — what is built, tested, or planned
- [Brand Identity](docs/brand/BRAND.md) — logo grid, colors, typography, and voice

<p align="center">
  <sub>snow settles. the work stays. — first version, open an issue if anything breaks.</sub>
</p>
