# Yuukii first build plan

**Goal:** a window that runs real shells, with tabs, side by side panes and 3 themes.
**Spec:** `../specs/2026-12-30-yuukii-design.md` (steps 0 and 1, and the theme colors of step 2).
**Execution:** in one session, no subagents (user rule).

## Global constraints
- Blood 0.0.27, Windows 11. Packages with `source: .Blood`, locked in `package.lock`.
- Theme colors: the values in the design table.
- Draw only when something changes.

## Tasks
1. **Spike (`main.blood`):** one `ui.terminal.PaneState` with one `LocalSession` (PowerShell) in a `ui.Window`. Check: build, headless screenshot shows shell output, live typing.
2. **Tabs and panes (`layout.blood`, test first):** pure model of tabs and pane columns: new tab, split, close, move focus, pane rectangle. Check: `blood test`.
3. **Themes (`theme.blood`, test first):** Graphite, Neon, Paper as data; text contrast 4.5:1 or more on background and surface. Check: `blood test`.
4. **Connect (`main.blood`):** tab bar, panes, status line, keys. Check: build, screenshot, no shell process stays after close.

## Keys
Ctrl+Shift+T new tab, Ctrl+Shift+D split, Ctrl+Shift+W close pane, Ctrl+Tab next tab, Ctrl+Shift+Left/Right move focus, Ctrl+Shift+E next theme.

## Review focus
Shell exit closes its pane. A failed spawn shows a message and does not crash. Resize keeps each pane in its rectangle. A click selects the pane under the pointer. The last pane closed exits the app.

## Later
Live theme files, speed test script, events, code panel, comments, replay, HUD, loaders.
