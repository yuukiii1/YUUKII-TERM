# Yuukii features: Linux terminals and Tabby

State on 2026-12-30. "Done" means built. "Tested" says if it was checked in a real window.
"Library" means the Blood `ui.terminal` package gives it.

| Feature | From | State | Tested |
|---|---|---|---|
| Pane list on the left, close icon, new shell button | cmux, Tabby | done | yes |
| Split panes | both | removed: the new design shows one pane at a time | |
| State of each pane (run, waits, idle) from output and bell | Yuukii | done | bell from a command yes; Claude Code no |
| Code panel with the diff of the newest changed file | Yuukii | done, for git folders | yes |
| Themes, switch at run time | both | done (40 themes, grid picker) | yes |
| Sidebar that folds to a rail | cmux, Tabby | done | yes |
| Mockup B layout: branch in the bar, changed file with line numbers, 5h and week usage meters | design B | done | yes |
| Tabs in the bar, and a meter line with week usage, 5h usage and output graph | user pictures | done | yes |
| Code panel opens only while a file changes; CPU, memory and download speed in the bar | user | done | yes |
| Theme files, custom colors, background opacity | both | next | |
| Shell profiles: PowerShell, cmd, Git Bash, WSL | Tabby | done | WSL not tested |
| Custom shell profiles from a file | Tabby | next | |
| Font zoom | Linux | done | yes |
| Alt+number tab switch | Linux | done | yes |
| Tab titles from the program | both | done | yes |
| Right click paste, copy on select | Tabby, Linux | done | paste yes, copy no |
| Copy and paste keys (Ctrl+Shift+C, V) | Linux | library | no |
| Find in scrollback (Ctrl+Shift+F) | Linux | library | no |
| Jump between prompts (Ctrl+Shift+Up, Down) | Linux | library, needs shell marks | no |
| Scrollback, mouse support, 256 and true color, Unicode | both | library | no |
| Multiline paste warning, bracketed paste | Tabby | library | no |
| Bell notice | Linux | done | no |
| Open links | both | next | |
| Font ligatures, font choice | Tabby | next | |
| Settings file, custom shortcuts | Tabby | next | |
| Restore tabs after restart | Tabby | next | |
| Notice when a command ends, progress | Tabby | next | |
| Drop down window with a global hotkey | Tabby, guake | next | |
| Tab bar on other sides | Tabby | later | |
| Send one command to all panes | Tabby plugin, Terminator | later | |
| Save output to a file | Tabby plugin | later | |
| SSH connection manager, SFTP, port forwarding | Tabby | later; `ssh` in a shell works now | |
| Serial terminal, Telnet | Tabby | later | |
| Sessions that stay after close (tmux attach) | Linux | later | |
| Plugins | Tabby | later | |
| Inline images | Linux (kitty, sixel) | to check in the library | |

Yuukii items that Tabby does not have, from the design: live follow of agent edits, replay of changes,
undo of one change, comment batches, loop and limit alerts. None of these is built yet.
