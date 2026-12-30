<p align="center"><img src="docs/brand/lockup.png" alt="yuukii, with the mark of snow in square dots" width="520"></p>

<p align="center"><b>snow settles. the work stays.</b><br>A Windows terminal for people who run more than one AI agent.</p>

![Two shells on the left, the diff of the changed file on the right](docs/shots/main.png)

## Why

Agents move at once. You need to see **what changed** and **who waits**, without a hunt through windows.

| | |
|---|---|
| `■ ◆ ▲` | every tab shows fine, waits for you, or failed |
| diff panel | the changes of the newest changed file, as the agent writes them |
| `5h` `week` `ctx` | AI limits, reset times and how full the conversation is |
| `Ctrl+Shift+P` | every action and setting by name |
| `Ctrl+Shift+N` | a git worktree for each agent, so two agents do not collide |
| drag a tab out | a new window |
| 40+ themes | plus background pictures and GIFs, cursor trail, smooth scroll |

Claude Code, Codex and agy run in pwsh, cmd, bash or wsl.

![The command palette](docs/shots/palette.png)

## Get it

1. Download `yuukii-0.1.0-win64.zip` from [Releases](../../releases/latest).
2. Unzip the folder and run `yuukii.exe`.
3. Windows can warn you, because the app is not signed. Select **More info**, then **Run anyway**.

Windows 10 (1809+) or 11, 64 bit.

## Read more

- [Guide](docs/GUIDE.md): keys, settings, agents, problems
- [Features and their state](docs/FEATURES.md)
- [Brand](docs/brand/BRAND.md)

## Build

Written in [Blood](https://github.com/anomalyco/blood) (MIT), with a little C and HLSL for Windows.

```powershell
blood test
blood build yuukii.main -o yuukii.exe
python release.py                                  # dist/yuukii-<version>-win64.zip
python site/build.py; vercel deploy site --prod    # the website
```

First version. Tell us what broke and what you did before it.
