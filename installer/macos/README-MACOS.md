# Yuukii macOS Installer Notes

## Why `yuukii.exe` cannot be wrapped directly as a native macOS app
`dist/yuukii/yuukii.exe` is a 64-bit Windows PE executable compiled with **Blood 0.0.27** against Windows-only system libraries:

1. **`native/win.c`** (`package.blood` `windows: Link`): uses Win32 APIs (`comctl32`, `shell32`, `gdiplus`, `comdlg32`) for frameless window chrome, drag-and-drop, clipboard images, hotkeys, and file dialogs.
2. **`native/fx.hlsl`**: Direct3D HLSL shaders for cursor trail, CRT lines, spotlight, and bell flash.
3. **`watch.blood` & `shell.blood`**: spawns PowerShell (`pwsh` / `powershell.exe`) for git/process watching and defaults to `%APPDATA%\yuukii`.

Because of this, macOS cannot run `yuukii.exe` natively.

## Building a real native macOS `.dmg`
Once a macOS backend is added to `package.blood`:
1. Implement a macOS FFI layer (`native/mac.m`, Objective-C/Cocoa/Metal) matching the `yk_*` symbols in `package.blood`.
2. Port `watch.blood` to a POSIX shell / `zsh` watcher and use `~/Library/Application Support/yuukii`.
3. Generate `docs/brand/yuukii.icns` from the brand PNGs (`iconutil -c icns`).
4. Compile on macOS: `blood build yuukii.main --release -o dist/macos/yuukii`.
5. Run `./installer/macos/build_dmg.sh` to produce `dist/yuukii-<version>-macos.dmg`.
