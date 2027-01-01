<p align="center">
  <img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/readme-hero.svg?v=3" width="100%" alt="Yuukii — Cleared for takeoff. No TERMINAL delay." />
</p>

<p align="center">
  <a href="https://github.com/yuukiii1/YUUKII-TERM/releases/latest"><img alt="release 0.1.6.1" src="https://img.shields.io/badge/release-0.1.6.1-7AA2F7?style=flat-square&labelColor=181A1F" /></a>
  <img alt="platform Windows 11" src="https://img.shields.io/badge/Windows%2011-native-3FD07A?style=flat-square&labelColor=181A1F" />
  <img alt="macOS coming soon" src="https://img.shields.io/badge/macOS-coming%20soon-9A9FAA?style=flat-square&labelColor=181A1F" />
  <img alt="tests 63/63 passing" src="https://img.shields.io/badge/tests-63%2F63-3FD07A?style=flat-square&labelColor=181A1F" />
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-E8E9ED?style=flat-square&labelColor=181A1F" /></a>
</p>

<p align="center">
  <a href="#install">install</a> &nbsp;·&nbsp;
  <a href="#compare">compare</a> &nbsp;·&nbsp;
  <a href="#features">features</a> &nbsp;·&nbsp;
  <a href="#keys">keys</a> &nbsp;·&nbsp;
  <a href="#customize">customize</a> &nbsp;·&nbsp;
  <a href="#macos">macOS</a>
</p>

<p align="center">
  <b>Cleared for takeoff. No TERMINAL delay.</b><br />
  Yuukii is a fast native Windows terminal written in <a href="https://github.com/anomalyco/blood">Blood</a>, Win32 C, and Direct3D 11. No Electron. No telemetry. No account.
</p>

<p align="center">
  <a href="https://github.com/yuukiii1/YUUKII-TERM/releases/latest"><b>↓ Download Yuukii v0.1.6.1 (Windows 11)</b></a>
  &nbsp;&nbsp;·&nbsp;&nbsp;
  <a href="https://yuukii-term.vercel.app"><b>↗ Website</b></a>
</p>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## compare

Where Yuukii stands next to popular Windows terminals:

| feature | **yuukii** | windows terminal | ghostty | wezterm | tabby | elio |
| --- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Native GPU engine (no Electron)** | **✓** | ✓ | ✓ | ✓ | ✕ | ✓ |
| **Live AI limits (`5h` / `week` / `ctx%`)** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **Agent state lamps (`■ ◆ ▲`) + alerts** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **Auto diff & `Ctrl+click` code panel** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **Cross-shell arrow-key `ls` / `lsi`** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **Git worktree shells (`Ctrl+Shift+N`)** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **Broadcast input (`Ctrl+Shift+Y`)** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **SSH tab (`~/.ssh/config`)** | **✓** | ✕ | ✕ | ✕ | ✓ | ✓ |
| **RDP & NAT tunnels (`tunnels.json`)** | **✓** | ✕ | ✕ | ✕ | ✕ | ✓ |
| **Snippets (`{dir}` `{branch}` `{file}`)** | **✓** | ✕ | ✕ | ✕ | ✕ | ✓ |
| **OSC 8 confirm + ClickFix paste guard** | **✓** | partial | ✓ | partial | ✕ | partial |
| **Output flood cap (`64 KB`/frame)** | **✓** | partial | ✓ | ✓ | ✕ | ✓ |
| **Self-hosted E2EE sync server** | **✓** | ✕ | ✕ | ✕ | ✕ | ✓ |
| **Mobile / Linux web remote** | **✓** | ✕ | ✕ | ✕ | ✕ | ✓ (native) |
| **Bundled `fastfetch` & `oh-my-posh`** | **✓** | ✕ | ✕ | ✕ | ✕ | ✕ |
| **Custom HLSL shaders (hot-reload)** | **✓** | ✓ | ✓ | ✓ | ✕ | ✕ |
| **Quake drop-down terminal** | **✓** | ✓ | ✓ | ✕ | ✓ | ✕ |
| **True HarfBuzz ligatures** | upstream* | ✓ | ✓ | ✓ | ✓ | ✓ |
| **macOS support** | **coming soon** | ✕ | ✓ | ✓ | ✓ | ✓ |

<sub>\* `font_ligatures` toggle is ready in Settings; full shaping awaits upstream Blood renderer support.</sub>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## features

Every feature ships in `v0.1.6.1` today.

### 1. vertical & top bar tabs
Switch between a folding vertical sidebar rail (full names + per-tab RAM) and a sleek horizontal top bar (`tabs_top: true`) for 100% terminal width. Middle-click closes any tab; drag a tab outside to tear it into a new window.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-tabs.svg?v=2" width="100%" alt="Vertical and top bar tabs preview" /></p>

### 2. ai agent hud & live quotas
Track **Claude Code** (`✻`), **Codex** (`⬡`), and **agy** (`✧`) simultaneously. Shape-coded lamps (`■` fine, `◆` waits, `▲` failed, `🔒` password prompt) pair with a single meter line showing `5h`, `week`, reset countdowns, and `ctx%` directly from local JSON files with zero idle PowerShell watcher.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-ai-hud.svg?v=2" width="100%" alt="AI agent HUD and limits preview" /></p>

### 3. live diff & `Ctrl+click` code panel
The right panel streams colored git diffs (up to 8,000 wrapped rows). `Ctrl+click` any file link or tagged path (`@file`, `src/main.blood`) to open its diff or full line-numbered file right inside Yuukii without switching editors.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-diff.svg?v=2" width="100%" alt="Live diff and Ctrl+click code panel preview" /></p>

### 4. cross-shell arrow-key `ls` / `lsi` navigator
Type `ls` (no arguments) or `lsi` in **`pwsh`**, **`cmd`**, **`bash`**, or **`wsl`**. Navigate folders with arrow keys, press `Shift+Enter` to enter a folder, open **`.txt` files directly in the code panel**, or run/open any script or application.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-ls.svg?v=2" width="100%" alt="Cross-shell ls and lsi navigator preview" /></p>

### 5. dedicated `ssh` & tunnels tab
Click **`ssh`** between `account` and `settings` in the bottom bar (or use the collapsible sidebar groups). Yuukii automatically reads `~/.ssh/config` and `tunnels.json` for one-click SSH sessions, native Windows RDP (`mstsc.exe`), `ssh -L/-R` forwards, and `cloudflared` quick tunnels.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-ssh.svg?v=2" width="100%" alt="Dedicated SSH and tunnels tab preview" /></p>

### 6. broadcast input (`Ctrl+Shift+Y`)
Toggle broadcast mode to mirror your keystrokes live across every visible split pane — ideal for running deploys, pulls, or checks across multiple servers at once. A `[BROADCAST]` badge keeps it unmistakable.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-broadcast.svg?v=2" width="100%" alt="Broadcast input preview" /></p>

### 7. command palette & reusable snippets (`Ctrl+Shift+P`)
Run every command, theme, SSH host, tunnel, or snippet from the keyboard. Store reusable commands in `%APPDATA%\yuukii\snippets.json` with automatic `{dir}`, `{branch}`, and `{file}` placeholder expansion.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-palette.svg?v=2" width="100%" alt="Command palette and snippets preview" /></p>

### 8. osc 8 link confirmation & clickfix paste guard
Hidden phishing URLs cannot auto-open: Yuukii displays the full address before launching. Pasted commands are scanned for ClickFix patterns (`powershell -enc`, `iex(`, `curl | bash`, `mshta`, `certutil -urlcache`) and ask before running.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-security.svg?v=2" width="100%" alt="OSC 8 link confirm and ClickFix paste guard preview" /></p>

### 9. hlsl shaders, sliders & motion
Custom Direct3D 11 HLSL shaders (`%APPDATA%\yuukii\shaders\custom.hlsl` hot-reload) power cursor trails, soft blink, spotlight, dim side panes, CRT scanlines, and adjustable red/green command fade intensity. Sliders stretch 12% while moving, action buttons scale to `0.97` on press, exits finish 20% faster, and seasonal 2-tone snow runs at 20 FPS (auto-off after Jan 15).
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-fx.svg?v=2" width="100%" alt="HLSL shaders, sliders and motion preview" /></p>

### 10. spiral splits, split zoom & git worktrees
Split panes in a clean spiral (`Ctrl+Shift+D`), zoom any split to full screen (`Ctrl+Shift+Enter`), jump between OSC 133 prompts (`Alt+Up/Down`), inspect live VT state (`Ctrl+Shift+I`), or spin up an isolated git worktree (`Ctrl+Shift+N`) per agent.
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-splits.svg?v=2" width="100%" alt="Spiral splits, zoom and worktrees preview" /></p>

### 11. self-hosted e2ee sync & mobile / linux web remote
Export/import local backups to `Desktop\yuukii-backup.zip`, or run the zero-dependency Docker-ready `sync/server.py` ciphertext store with client AES-256-CBC push/pull (`sync-config.json`). Control commands from iOS, Android, or Linux via `sync/mobile-remote.py` (token-gated, port `8788`).
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-sync.svg?v=2" width="100%" alt="E2EE sync and mobile remote preview" /></p>

### 12. 41 wcag themes, oh my posh & bundled `fastfetch`
Every theme meets 4.5:1 contrast with optional OS dark/light sync. The installer and zip bundle `fastfetch.exe`, `oh-my-posh.exe`, and `lua55.dll` with cached prompt init (`omp-cache.ps1`, ~5 ms overhead) and 5 built-in shell profiles (`pwsh`, `cmd`, `bash`, `wsl`, `nu`).
<p align="center"><img src="https://raw.githubusercontent.com/yuukiii1/YUUKII-TERM/main/docs/brand/preview-themes.svg?v=2" width="100%" alt="41 themes, Oh My Posh and fastfetch preview" /></p>

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

## install

### Windows 11 (recommended)
Download **`yuukii-0.1.6.1-installer-win64.exe`** from [Releases](https://github.com/yuukiii1/YUUKII-TERM/releases/latest) and run it.
- Frameless native Win32 installer (no Electron, no WebView2).
- Bundles `fastfetch.exe`, `oh-my-posh.exe`, and `lua55.dll`.
- Registers Start Menu shortcut, optional `HKCU` `PATH`, Windows Explorer **"Open in Yuukii"** right-click menu (`--run` for `.ps1`, `.bat`, `.cmd`, `.sh`, `.py`, `.js`, `.ts`, `.rs`, `.go`, `.rb`, `.lua`), and clean `--uninstall`.

### Portable zip
Download **`yuukii-0.1.6.1-win64.zip`** from [Releases](https://github.com/yuukiii1/YUUKII-TERM/releases/latest), unzip, and run `yuukii.exe`.

### Build from source
```powershell
$env:Path = "$env:LOCALAPPDATA\Programs\Blood\bin;$env:Path"
blood check
blood test                                          # 63/63 passing
python release.py                                   # dist/yuukii-0.1.6.1-win64.zip
powershell -File installer/windows-custom/build.ps1 # dist/yuukii-0.1.6.1-installer-win64.exe
```

## macOS
**macOS support: coming soon.**
The Cocoa FFI layer (`native/mac.m`) and `.dmg`/`.pkg` scaffolding (`installer/macos/`) are in progress. Native macOS releases will follow once the Blood macOS UI backend stabilizes.

<p align="center"><img src="docs/brand/readme-divider.svg" width="100%" alt="" /></p>

<details id="keys">
  <summary><b>keyboard shortcuts</b></summary>
  <br />

  | shortcut | action |
  | --- | --- |
  | `Ctrl+Shift+P` | command palette (actions, themes, snippets, SSH, tunnels) |
  | `Ctrl+Shift+T` / `W` | new shell / close pane |
  | `Ctrl+Shift+D` / `Enter` | split pane / toggle split zoom |
  | `Ctrl+Shift+Y` | broadcast input to all visible split panes |
  | `Ctrl+Shift+N` | new git worktree shell (`yuukii/wt<n>`) |
  | `Ctrl+Shift+G` / `B` | toggle diff panel / sidebar rail |
  | `Ctrl+Shift+E` / `S` | next theme / next default shell (`pwsh`/`cmd`/`bash`/`wsl`/`nu`) |
  | `Ctrl+Shift+I` / `M` | live terminal inspector / toggle animations |
  | `Ctrl+Space` | leader chord (`d` split, `t` tab, `w` close, `y` broadcast, `p` palette) |
  | `Alt+Up` / `Alt+Down` | jump between OSC 133 command prompts |
  | `Alt+1..9` / `Ctrl+Tab` | switch tab by number / next tab |
  | `Ctrl+=` / `Ctrl+-` / `Ctrl+0` | zoom in / zoom out / reset |
</details>

<details id="customize">
  <summary><b>configuration files (<code>%APPDATA%\yuukii\</code>)</b></summary>
  <br />

  | file | purpose |
  | --- | --- |
  | `settings.json` | all choices, theme overrides, display toggles, hotkeys (live-reloaded in 1 s) |
  | `snippets.json` | reusable commands with `{dir}`, `{branch}`, `{file}` placeholders |
  | `tunnels.json` | `rdp`, `ssh-local`, `ssh-remote`, and `cloudflared` quick tunnels |
  | `profiles.json` | custom shell profiles |
  | `themes/*.json` | custom color themes |
  | `shaders/custom.hlsl` | hot-reloadable Direct3D 11 pixel shader override |
  | `sync-config.json` | optional self-hosted E2EE sync (`url`, `token`, `passphrase`) |
</details>

<details>
  <summary><b>brand palette (60-30-10)</b></summary>
  <br />

  | role | hex | share |
  | --- | --- | --- |
  | `ink` | `#101114` | 60% background |
  | `panel` | `#181A1F` | 30% bar, sidebar, meter line |
  | `flake` | `#7AA2F7` | 10% accent & active states |
  | `snow` | `#E8E9ED` | primary text |
  | `frost` | `#9A9FAA` | secondary labels (single grey) |
</details>

<details>
  <summary><b>architecture & map</b></summary>
  <br />
  See <a href="MAP.md"><code>MAP.md</code></a> for the complete index of every file, function, test, and native FFI symbol.
</details>

<p align="center">
  <br />
  <sub>Built by <a href="https://github.com/yuukiii1">@dheeemannn</a> · MIT License · <a href="https://github.com/yuukiii1/YUUKII-TERM/releases/latest">Releases</a></sub>
</p>
