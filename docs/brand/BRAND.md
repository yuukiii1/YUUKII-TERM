# Yuukii brand identity

> cleared for takeoff. no terminal delay.

The visual book is `index.html` in this folder. This file is the same rules as text.

## 1. Core
- **What it is:** a fast native Windows terminal built in Blood, Win32 C, and Direct3D 11. Tabs, splits, live diffs, SSH, tunnels, snippets, and optional AI quota meters in one quiet window.
- **Who it is for:** developers who want a fast, zero-bloat terminal without Electron, telemetry, or forced accounts.
- **Idea:** cleared for takeoff. no terminal delay. No slow startup, no context switching, no clutter.
- **Character:** quiet, exact, square. Crisp contrast, single-grey hierarchy, restrained accent.

## 2. Name
- Write `yuukii`, in lower case, also at the start of a sentence where possible.
- Say it "yoo-kee".
- The mark is 雪, "snow", read "yuki" in Japanese. Do not claim that "yuukii" is the Japanese spelling.

## 3. Logo
The mark is 雪 built from square dots. The four rain drops are four flakes: the only colored part, and the only part that moves.
The two dots of `ii` are flakes too.

| File | Use |
|---|---|
| `lockup` | Default: headers, README, documents |
| `lockup-stacked` | Square or tall spaces |
| `mark` | Where the name already shows |
| `wordmark` | Narrow, low spaces |
| `avatar` (512) | Profile pictures |
| `social` (1280 x 640) | Link and repository preview |
| `yuukii.ico` | App and shortcut icon, 32 to 256 px |

All come from one grid: change `make.py`, then run `python docs/brand/make.py`.

### Construction
- The mark is 24 by 26 dots (`grid.svg`). Each stroke is 2 dots wide.
- The letters use the same dot and the same stroke.
- The gap between dots is 0.18 of the dot step. The icon has no gap.
- Clear space: 4 dots on each side.
- Smallest sizes: mark 32 px, lockup 160 px wide. Below that, use the icon.

## 4. Color
| Name | Value | Job | Contrast on Ink |
|---|---|---|---|
| Ink | `#101114` | Background | |
| Panel | `#181A1F` | Bars, lists | |
| Snow | `#E8E9ED` | Strokes, letters, text | 15.6 : 1 |
| Flake | `#7AA2F7` | Flakes, the one accent | 7.5 : 1 |
| Frost | `#9A9FAA` | Quiet text | 7.1 : 1 |

Signals, for state only, never for the logo: added `#5FD38D`, removed `#F7768E`, waits `#E5C07B`.

On a light background (`#F4F5F7`): strokes Ink (17.3 : 1), flakes `#2F5FD0` (5.2 : 1), quiet text `#5A606C` (5.8 : 1).

Proportion on a page: about 85% Ink and Panel, 12% Snow and Frost, 3% Flake.

In the app, a theme can replace these colors. The mark then takes the text and accent colors of the theme.

## 5. Type
- One family: **Cascadia Mono / Cascadia Code** (SIL Open Font License). Else the system monospace font.
- Regular 400 for text, Semibold 600 for headings. No italics.
- Sizes: 13 pt in the app. 16 px text, 20 px and 32 px headings on the web.
- The name beside the mark is always the dot letters, never a font.

## 6. Shape and layout
- Square corners. 1 px lines. No shadows, no gradients, no glow.
- Space in steps of 4 px.
- Symbols from the font (`⌘ ⌥ ✻ ⬡ ✧ │`), one color each. No emoji.

## 7. Motion
Motion shows state. Nothing moves for decoration.

| Moment | What happens | Time |
|---|---|---|
| Start, part 1 | The mark builds from 16 falling pieces, lowest first. A moving piece is Flake; it turns Snow when it lands. | 0 to 1.5 s |
| Start, part 2 | The name slides in from the right and decodes, left to right. | 0.9 to 1.9 s |
| Start, hold | The full lockup, in the center. | to 2.5 s |
| New shell | The mark, with the four flakes falling one, two, three dots. | until ready |
| Panels | Glide to the new place. | short |

- Any key or click ends the start screen. A key also goes to the shell.
- With animations off, there is no start screen.

## 8. Voice
Short, lower case in the app, plain words. Say what happens, not how good it is.

| Write | Do not write |
|---|---|
| `! waits` | `Your agent needs your attention!` |
| `no room for one more split` | `Oops! Something went wrong` |
| `starting pwsh` | `Warming up the magic...` |

Lines for use: "snow settles. the work stays." and "a quiet terminal for busy agents."

## 9. Do not
- Do not round the dots, or add outlines, shadows, gradients or frames.
- Do not color a stroke, or recolor one flake alone.
- Do not stretch, rotate or tilt the mark.
- Do not put the logo on a photo or a busy pattern.
- Do not show the logo of an agent tool as a part of the Yuukii brand.
