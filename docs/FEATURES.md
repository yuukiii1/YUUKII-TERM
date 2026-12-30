# Yuukii features: Linux terminals and Tabby

State on 2026-12-30. "Done" means built. "Tested" says if it was checked in a real window.
"Library" means the Blood `ui.terminal` package gives it.

| Feature | From | State | Tested |
|---|---|---|---|
| Pane list on the left, close icon, new shell button | cmux, Tabby | done | yes |
| Infinite spiral split (Ctrl+Shift+D), click a side pane to make it the main one | user, both | done | headless picture; click not tested |
| Animations: panes glide and slide in, loader for a new shell, blinking wait button | user | done | loader picture; motion not seen |
| `C: R: G: S:` readouts with separators in the bar | user | done | yes |
| Brand: snow mark of square dots, dot letters, icon (`docs/brand`); flakes fall in the loader | user | done | picture; fall not seen |
| Start screen: falling pieces build the mark, the name decodes from the right | user | done | pictures |
| Brand identity book (`docs/brand/index.html`) | user | done | picture |
| State of each pane (run, waits, idle) from output and bell | Yuukii | done | bell from a command yes; Claude Code no |
| Code panel with the diff of the newest changed file | Yuukii | done, for git folders | yes |
| Themes, switch at run time | both | done (40 themes, grid picker) | yes |
| Sidebar that folds to a rail | cmux, Tabby | done | yes |
| Mockup B layout: branch in the bar, changed file with line numbers, 5h and week usage meters | design B | done | yes |
| Meter line with week usage, 5h usage and output graph; the tabs in the bar are removed | user | done | yes |
| Usage limits of Claude Code, Codex and Antigravity; the line follows the active shell | user | done | numbers yes, `agy` name yes; Codex in a shell no |
| Resize the list and the diff by drag or Alt+Shift+arrows | user | done | yes |
| Windows notification, taskbar flash and jump when an agent waits | user | done | script and jump yes; toast not seen by eye |
| Question before a busy shell or window closes | user | done | yes |
| One git worktree for each agent (Ctrl+Shift+N) | user | done | yes |
| Code panel opens while a file changes (off by default now); CPU, memory and transfer speed in the bar | user | done | yes |
| Theme files, custom colors, background opacity | both | done (`%APPDATA%\yuukii\themes\*.json`, `color_*` keys, opacity slider) | unit tests + build |
| Shell profiles: PowerShell, cmd, Git Bash, WSL | Tabby | done | WSL not tested |
| Custom shell profiles from a file | Tabby | done (`%APPDATA%\yuukii\profiles.json` or `profiles.txt`) | unit tests + build |
| Font zoom | Linux | done | yes |
| Alt+number tab switch | Linux | done | yes |
| Tab titles from the program | both | done | yes |
| Right click paste, copy on select | Tabby, Linux | done | paste yes, copy no |
| Copy and paste keys (Ctrl+Shift+C, V) | Linux | library | no |
| Find in scrollback (Ctrl+Shift+F) | Linux | library | yes |
| Jump between prompts (Ctrl+Shift+Up, Down) | Linux | blocked: Yuukii uses these keys to change the shell | no |
| Scrollback, mouse support, 256 and true color, Unicode | both | library | no |
| Multiline paste warning, bracketed paste | Tabby | library | no |
| Bell notice | Linux | done | no |
| Open links (Ctrl+click) | both | done | no |
| Font ligatures, font choice | Tabby | font choice done; `font_ligatures` preference saved (Blood 0.0.27 `ui.Font` does not expose OpenType `liga`/`calt` shaping) | unit tests + build |
| Settings file | Tabby | done | yes |
| Custom shortcuts | Tabby | done (`shortcut_<action>` in `settings.json`) | unit tests + build |
| Restore tabs after restart, then Claude Code sessions | Tabby | done | yes |
| Notice when a command ends, progress | Tabby | command-end notice done (`command_notice_seconds`); OSC progress not exposed by `ui.terminal` | build |
| Drop down window with a global hotkey | Tabby, guake | done (`dropdown_hotkey`, `dropdown_height` in `settings.json`) | build; live hotkey not tested |
| Tab bar on other sides | Tabby | later | |
| Send one command to all panes | Tabby plugin, Terminator | later | |
| Save output to a file | Tabby plugin | later | |
| SSH connection manager, SFTP, port forwarding | Tabby | later; `ssh` in a shell works now | |
| Serial terminal, Telnet | Tabby | later | |
| Sessions that stay after close (tmux attach) | Linux | later | |
| Plugins | Tabby | later | |
| Own window buttons (orange, green, red); no Windows title bar | user | done | live: hit test, maximize, minimize; close not clicked |
| State light on each shell: green fine, orange waits, red failed (PowerShell only) | user | done | green in a picture; red not tested |
| Own cursor that glides when you type: block, bar or underline (`settings > appearance`) | user | done | picture; live click changed the shape; motion not seen |
| Cursor trail, soft blink, spotlight, old screen lines | kitty, user | done (own shaders) | motion not seen |
| Bottom line: 5h and week limits with the time until reset, tokens of the conversation; the output graph is removed | user | done (Claude and Codex tokens; agy has none) | functions run on real data; picture |
| Lines between all parts of the window; `Files` list that folds; reset time in `()`; limits read every 4 s, Claude limits from a Yuukii status line; faster file load | user | done | pictures, 50 tests, watcher timed; live Claude limits not checked |
| Background image from a file, in place of the drawn backgrounds; the usage switch hides CPU and RAM; folded sidebar as wide as the name | user | done | picture with a test image, 50 tests; file dialog not clicked |
| GIF background; the image fills the whole window; the cursor trail has the cursor shape, with no taper | user | done | picture, live GIF and click check; trail not seen |
| Screen shake and flash on a bell; dim side cells (the light sweep and the click ripple are removed) | kitty, user | done | motion not seen |
| `account` and `settings` in a vertical list, each with a popup; `appearance` page holds theme, cursor, effects, zoom | user | done | pictures and live clicks |
| Code panel closed at start; it slides open and closed; `settings > panel opens itself` | user | done | live picture |
| Settings in `settings.json` (the old text file is still read) | user | done | test, live file |
| Fast fetch in new shells (pwsh, cmd), off until `settings > fast fetch`; needs `fastfetch` on the PC | user | done | live picture (pwsh) |
| Fast fetch shows the Yuukii mark in ASCII, turning in 3D, until you type | user | done | live window pictures (pwsh, cmd) |
| Oh My Posh themes in pwsh, with a picker and live preview (`settings > prompt theme`) | user | done | live window pictures |
| Middle click closes a tab; right click on the sidebar lists the shell types | user | done | live window pictures |
| Tabs on the side or on top (`settings > tabs`); `account` and `settings` at the bottom right; solid bottom line for a notice; `Files` list removed | user | done | live window pictures, 53 tests |
| Every setting by name in `settings.json`, taken while Yuukii runs; notifications stay 10 s | user | done | live file edit, 53 tests |
| Smooth wheel scroll (`smooth_scroll`); drawing checked on the GPU (Direct3D) | user | done | picture during a scroll, 54 tests |
| Command palette (Ctrl+Shift+P): every action and setting by name | user | done | pictures; shortcut by unit test |
| Settings opens in its own tab | user | done | pictures |
| Drag a tab out of the window to open a new window (a running program stays) | user | done | posted mouse messages, 2 windows |
| State shapes, 24 pt close targets, AI icon tabs, `new:` shell button, settings cards | design review | done | pictures |
| Context of the conversation in percent with green, yellow and red (replaces the token totals) | user | done | `ctx 0%` with a live Claude Code; 56 tests |
| Loader mark keeps its shape with any font; splash mark and name are one centred group | user | done | pictures |
| The line above a shell shows the chat topic, and only for an AI; tab names are not cut | user | done | pictures of a plain shell and of Claude Code, 56 tests |
| Notices fade in and out; closed pages fade away; separators in the bottom bar | user | done | pictures with a long test fade, 55 tests |
| Settings, account and theme pages scroll in a small window | user | done | settings page at 820x480 |
| Long lines in the diff panel wrap, up to 8000 rows | user | done | picture of the panel |
| Claude limits are saved again from Claude Code shells in Yuukii (the status command failed in Git Bash) | user | fixed | the command run in Bash; not yet with a live Claude answer |
| Notices show for 10 s (`notification_seconds`) in place of the limits | user | done | live picture |
| Start screen leaves with an animation | user | done | exit picture; motion not seen |
| Paste a picture or files as paths; drop files on the window | user | done | picture paste in a test program; drop not tested |
| `C: R: G: S:` count only Yuukii and its shells (S: data read and written each second) | user | done | yes |
| Opacity slider for the background image; Oh My Posh themes also from the Themes page | user | done | slider pressed in a test window, 58 tests |
| Text bending effects (curved CRT, water warp), smooth scroll | kitty | not possible: Blood shaders cannot read the screen | |
| Inline images (kitty graphics, sixel) | Linux | no: the terminal library does not draw them | |

Yuukii items that Tabby does not have, from the design: live follow of agent edits, replay of changes,
undo of one change, comment batches, loop and limit alerts. None of these is built yet.
