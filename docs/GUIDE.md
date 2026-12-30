# Yuukii guide

Yuukii is a Windows terminal for AI agents. It shows what each agent changes, and when an agent waits.

## Install

1. Download the zip and unzip the whole folder. Keep the files together.
2. Run `yuukii.exe`.
3. Windows can say "Windows protected your PC", because the app has no paid signature. Select **More info**, then **Run anyway**.

## What you need

| Need | For |
|---|---|
| Windows 10 (1809 or later) or Windows 11, 64 bit | the app |
| PowerShell 7 and a Nerd Font (optional) | better looks |
| Git (optional) | changed files, the diff panel, worktrees |
| Claude Code, Codex or agy (optional) | the agent features |
| fastfetch, Oh My Posh (optional) | the fast fetch and prompt theme settings |

## The window

- **Tabs** are on the side or on top (`settings > tabs`). `+` or `new shell` opens one. Right click it to choose pwsh, cmd, bash or wsl.
- **A tab light** shows the state: `■` fine, `◆` waits for you, `▲` the last command failed (PowerShell only).
- **Split:** `Ctrl+Shift+D` splits the view. Select a small pane to make it the main one.
- **Diff panel:** shows the changes in the newest changed file of a git folder. Long lines wrap.
- **Top bar:** CPU, RAM, GPU and data speed of Yuukii and its shells, the newest changed file and the clock.
- **Bottom bar:** AI limits (5 hours and week) with the time until reset, the context of the conversation, account and settings.
- **Settings** open in their own tab. Choose a background picture there and drag the **image opacity** slider.
- **Prompt themes:** `settings > prompt theme (oh my posh)`, or the first row of the Themes page. A pwsh tab lists the themes with a preview.
- **New window:** drag a tab out of the window. A running program cannot move, so a busy shell stays and the new window starts a fresh shell in the same folder.

## Command palette

Press `Ctrl+Shift+P`. Type a part of a name. Use the arrows, press `Enter` to run, or `Esc` to close. Every action and setting is in the list.

## Keys

| Keys | Action |
|---|---|
| `Ctrl+Shift+P` | command palette |
| `Ctrl+Shift+T` | new shell |
| `Ctrl+Shift+D` | split |
| `Ctrl+Shift+W` | close shell |
| `Ctrl+Shift+N` | new git worktree with its own shell |
| `Ctrl+Shift+S` | change the shell type for new shells |
| `Ctrl+Tab`, `Alt+1`..`9` | next shell, shell by number |
| `Ctrl+Shift+Arrows` | previous or next pane |
| `Alt+Shift+Arrows` | resize the side panels |
| `Ctrl+Shift+U` | settings menu |
| `Ctrl+Shift+E` | next theme |
| `Ctrl+Shift+B` | sidebar |
| `Ctrl+Shift+G` | diff panel |
| `Ctrl+Shift+L` | next AI tool in the limit line |
| `Ctrl+Shift+M` | animations |
| `Ctrl+=`, `Ctrl+-`, `Ctrl+0` | zoom |
| `Ctrl+Shift+C`, `V`, `F` | copy, paste, search |
| `Ctrl+Z` | take back your last typing in a shell |
| `Ctrl+click` | open a web link or a tagged file |

A middle click closes a tab. Drop a file on the window, or paste a picture, to type its path.

## AI agents

- **Claude Code, Codex, agy:** run them in a shell as usual. The tab shows the agent's icon.
- **Waiting:** when an agent waits, Yuukii can send a Windows notification and flash the taskbar.
- **Context:** `ctx` shows how full the conversation is. Green is fine, yellow from 60%, red from 85%. Claude Code and Codex have it; agy does not. A Claude Code chat that you start outside Yuukii gets an estimate.
- **Restore:** Yuukii opens your shells again after a restart, and continues Claude Code in its folder.

## Settings

All choices are in `%APPDATA%\yuukii\settings.json` (`settings > open settings file`). Yuukii reads an edit within 1 second.

| Name | Values |
|---|---|
| `theme` | a theme name; 40 themes and the `yuukii` theme |
| `font` | 8 to 32 |
| `font_family` | a font from `settings > font` |
| `cursor` | block, bar, underline |
| `shell` | pwsh, cmd, bash, wsl |
| `prompt_theme` | an Oh My Posh theme, or empty |
| `background_image` | path of a picture or GIF |
| `background_opacity` | 0 to 60 percent (slider in settings) |
| `tabs_top`, `sidebar`, `panel_opens_itself` | true, false |
| `sidebar_width`, `panel_width` | points (`panel_width` 0 is automatic) |
| `animations`, `smooth_scroll`, `notify`, `fast_fetch` | true, false |
| `notification_seconds` | 1 to 600 |
| `show_limits`, `show_usage`, `show_clock`, `show_file_name`, `show_line_counts` | true, false |
| `cursor_trail`, `soft_blink`, `bell_and_success`, `dim_side_cells`, `spotlight`, `old_screen` | true, false |

## Problems

- **The app does not start:** keep `vcruntime140.dll` in the same folder as `yuukii.exe`.
- **No changed files:** the folder must be a git repository, and Git must be installed.
- **No limits:** run Claude Code or Codex in a Yuukii shell and wait for one answer.
- **Remove the app:** delete the app folder and `%APPDATA%\yuukii`.

## Build from source

Yuukii is written in [Blood](https://github.com/anomalyco/blood) 0.0.27.

```powershell
blood test
blood build yuukii.main -o yuukii.exe
python release.py
```
