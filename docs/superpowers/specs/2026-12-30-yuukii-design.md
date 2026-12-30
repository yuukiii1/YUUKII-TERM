# Yuukii: design

Date: 2026-12-30. Status: waiting for approval.

## Intent
Yuukii is a terminal for people who work with AI agents. The user sees what the agent does without a search: the file, the changed lines, the cost and the state. It must look good and stay fast.

## Goals
- Run real shells and agent CLIs in tabs and split panes.
- Open the file that the agent changes and go to the changed lines.
- Let the user comment on a line and send the comment to the agent.
- Show a HUD with bars, a graph and a pie chart.
- Give themes and ASCII loader animations.

## The others: what they have, where we must win
Sources: web search of official pages, 2026-12-30. We did not run these products.

| Terminal | Strong at | Yuukii must win by | Version |
|---|---|---|---|
| Warp | Diff review, comments to Claude Code, agent tabs, blocks | Live follow, replay, charts, no account, works without Git | 1 |
| cmux | Agent tabs, alert rings, browser, socket API | Code panel and HUD in the same window, Windows native window | 1, 2 |
| iTerm2 | Agent state, status bar graphs, replay, triggers | Runs on Windows; replay of file changes, not only screen text | 1 |
| Wave | Previews, widgets, SSH, Windows | Follows the agent automatically | 1, 3 |
| Ghostty, kitty | Speed, graphics protocols, themes | Agent features. We aim to be close in speed, not above it | 1 |
| Alacritty | Small and fast | Features. We do not promise to beat its raw speed | 1 |
| WezTerm | Splits, multiplexer, config | Easier setup, agent features | 1 |
| Windows Terminal | Default on Windows, profiles, shaders | Speed at least equal, plus agent features | 1 |
| Tabby | SSH, profiles, plugins | Speed and agent features | 3 |

Warp already has diff comments to agents. Comments alone do not make Yuukii better.

## Features to win (my proposals, version 1)
| Feature | What the user gets |
|---|---|
| Live follow | The code panel moves to each line as the agent changes it |
| Replay timeline | A slider to see each file change again, in order |
| Undo one change | Restore the text before one agent edit, after a confirmation. Refuse if the file changed later |
| Comment batch | Several comments, sent together |
| Since you looked | A list of the changes made while the tab was not visible |
| Loop alert | A warning when the agent repeats the same failed command 3 times |
| Limit alert | A warning at 80% context or usage |

"Not found in other products" is not proved. Check this again before we publish a claim.

## Not goals (version 1)
Command blocks, command palette, socket API, SSH, previews, saved sessions, browser pane, phone app, team cloud, CPU and memory graphs, agents other than Claude Code.

## Failure even if it works
- Typing feels slow.
- Animations use the processor when the app is idle.
- Yuukii breaks the user's agent settings or removes their current status line.

## Constraints
- Windows 11 first. Language: Blood, pinned to 0.0.27.
- Blood is pre-alpha. Its Windows desktop UI is experimental.
- LLVM 23 and Visual Studio Build Tools are installed.

## Approaches
| Way | Good | Bad |
|---|---|---|
| A. Extend `bterm` | Much is ready | Its structure and look limit us |
| **B. New app on the Blood libraries (chosen by the user)** | Our design and structure | We build tabs, splits and settings |
| C. Text app inside Windows Terminal | Small | Weak charts and pane control |

Yuukii uses `ui`, `ui.terminal`, `pty`, `vt`, `diff` and `syntax` as dependencies. We do not write a terminal engine. `bterm` is a reference. Copied code keeps the MIT notice.

## Window
```
┌─ tabs ──────┬─ terminal panes ───────┬─ code panel ─────────┐
│ ● app       │ > fix the login bug    │ auth.ts        +4 -1 │
│ ◐ api  (!)  │ ⠹ editing              │  41   const user =.. │
│             │                        │▌ 42 + if (!user) ... │
├─────────────┴────────────────────────┴──────────────────────┤
│ Context ████░░ 45% │ Usage ██░░ │ Activity ▁▃▅▇ │ Tools ◔   │
└──────────────────────────────────────────────────────────────┘
```
The tab list, code panel and HUD can each be hidden. One primary action on each panel.

## Parts
| Part | Job | Depends on |
|---|---|---|
| `shell` | Window, tabs, splits, panes | `ui`, `ui.terminal`, `pty` |
| `events` | Read and check agent events, keep the state of each pane | `std` |
| `code` | Changed-file list, diff, line position, comments | `diff`, `syntax`, `events` |
| `hud` | Bars, graph, pie chart | `ui`, `events` |
| `theme` | Load one theme file, apply changes at once | `std` |
| `loader` | ASCII frames for each agent state | `theme` |
| `connect` | Show and apply the Claude Code settings change | `std` |

`events`, `code` (model), `theme` and `loader` have no window code, so tests run without a window.

## How agent data arrives (my choice)
- Yuukii gives each pane an ID in the variable `YUUKII_PANE`.
- Claude Code hooks call `yuukii hook`. It appends one JSON line to a file in `%LOCALAPPDATA%\Yuukii\events\`.
- Hook data used: `hook_event_name`, `tool_name`, `tool_input`, `tool_response`.
- Hooks used: `PreToolUse`, `PostToolUse`, `PostToolUseFailure`, `Notification` and `Stop`. They give the loader state, including waiting, done and failed.
- Before an edit, the `PreToolUse` hook saves a copy of the file. Replay and undo use this copy. Copies have a size limit and the same 7 day rule.
- The status line command `yuukii status` saves context and rate limit data. Then it runs the user's earlier status line command and prints its output.
- Yuukii reads new lines. A file needs no network port. A socket API comes in version 2.
- **Connect Claude Code** shows the exact settings change first. It writes only after the user accepts. It saves a copy of the old settings, and **Disconnect** restores them.
- Without hooks, Yuukii is a normal terminal.
- Event data is untrusted: limit the line length, reject bad JSON, never run text from an event. Show file content without control characters.
- Delete event files that are older than 7 days.

## Code panel
- A `Read`, `Edit` or `Write` event opens that file for that pane.
- The panel scrolls to the first changed line and marks added and removed lines.
- **Follow** is on by default. A scroll by the user turns it off. A button turns it on.
- A comment goes to the input of the agent pane as `path:line comment`. Yuukii does not press Enter for the user.
- Large or binary files show a short message, not the content.

## HUD
- Context bar and usage bar: from the status line data.
- Activity graph: tool events for each minute.
- Pie chart: share of each tool type.
- Git branch of the pane folder.
- No data: the item shows "no data", not zero.

## Theming
One TOML file for each theme: colors, font, spacing (steps of 8), corner radius, motion speed, loader set, acrylic on or off. A saved change applies at once. A bad file keeps the last good theme and shows the error.

| Role | Graphite | Neon | Paper |
|---|---|---|---|
| bg | #101114 | #0B0A14 | #FAFAF7 |
| surface | #181A1F | #151327 | #FFFFFF |
| text | #E8E9ED | #F2EFFF | #1C1D21 |
| muted | #9A9FAA | #A59FC4 | #5C616B |
| accent | #7AA2F7 | #FF5FD2 | #2456C9 |
| added | #5FD38D | #3DF5B0 | #12703C |
| removed | #F7768E | #FF6B81 | #B3263E |
| warning | #E5C07B | #FFD166 | #8A5A00 |

Each text color has a contrast of 4.5:1 or more on `bg` and `surface`. Added and removed lines also show `+` and `-`. Focus is always visible. All actions work with the keyboard. A setting reduces motion.

## Loader
| State | Frames | Words |
|---|---|---|
| thinking | `⠋ ⠙ ⠹ ⠸ ⠼ ⠴ ⠦ ⠧ ⠇ ⠏` | thinking |
| reading | `[=   ] [ =  ] [  = ] [   =]` | reading |
| editing | `▖ ▘ ▝ ▗` | editing |
| running | `- \ | /` | running |
| waiting | `(!)` blinks slowly | waiting for you |
| done, failed | `✓`, `✗` | done, failed |

The loader moves only while the agent works.

## Performance
Draw only when something changes. Stop timers when idle. Parse output off the window thread. Keep a limit on scrollback and replay memory.

We cannot promise to beat every terminal at every measure. We compare on one computer with the same tests: Yuukii, Windows Terminal, and WezTerm and Alacritty if the user permits their install.

| Measure | Target |
|---|---|
| Start to first prompt | Not slower than Windows Terminal |
| Key press to screen | Not slower than Windows Terminal; goal below 16 ms |
| Print a 100 MB text file | Within 1.5 times the fastest one tested |
| Processor use when idle | 0% to 1% |
| Memory, 4 panes | Not more than Windows Terminal |
| Agent event to code panel | Below 200 ms |

These are targets, not results. A missed target is reported, with the cause.

## Order of work
| Step | Result | Check |
|---|---|---|
| 0. Spike | One pane from our own project runs PowerShell and Claude Code | Type, resize, copy, paste, scroll. Look at the cut letter "g". |
| 1. Shell | Tabs and splits | Open and close 10 panes. No process stays. |
| 1b. Speed test | A script measures the table above | Results for Yuukii and Windows Terminal are saved. Run it after each later step. |
| 2. Theme | 3 themes, live reload | Test: good file, bad file. |
| 3. Events | `hook`, `status`, Connect | Tests with saved hook JSON and bad input. Restore of old settings. |
| 4. Code panel | Follow and diff | Tests for line position. Live test with an agent edit. |
| 5. Comments | Comment batch reaches the agent | Live test. |
| 5b. Replay and undo | Timeline, undo one change, since you looked | Tests: undo, refusal when the file changed, memory limit. |
| 6. HUD, alerts and loader | Bars, graph, pie, loop and limit alerts, loaders | Tests for values. Idle processor use. |

**If step 0 fails:** stop and report. The choices are to repair the Blood Windows code or to change the platform.

## Release
Local build only. Publishing needs a new approval.

## Left to the builder
File layout inside each part, default key bindings and panel sizes.

## Not yet verified
- Live typing in a Blood terminal window on Windows.
- A project outside the Blood repository that uses `ui.terminal`.
- The exact fields of `tool_response` for each tool.
- The exact field names of the status line data.
