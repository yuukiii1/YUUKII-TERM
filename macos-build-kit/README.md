# Yuukii macOS Build Kit

Everything needed to check prerequisites, build a native macOS `.app` / `.dmg`, and install `yuukii` on Apple Silicon (`arm64`) or Intel (`x86_64`) Macs.

## Current Port Status
`yuukii` currently targets Windows (`native/win.c`, Direct3D `native/fx.hlsl`, PowerShell `watch.blood`).
This kit includes:
1. `check-prereqs.sh` — verifies macOS toolchain (`xcode-select`, `blood`, `iconutil`, `hdiutil`).
2. `native/mac_stub.m` — Objective-C FFI stub matching every `yk_*` symbol declared in `package.blood` (starting point for the Cocoa/Metal backend).
3. `build-macos.sh` — builds `dist/macos/yuukii`, generates `yuukii.icns` from `docs/brand/mark.png`, and packages `dist/yuukii-<version>-macos.dmg`.
4. `install-mac.sh` — mounts the `.dmg`, copies `yuukii.app` to `/Applications`, and clears local quarantine.

## Quick Start (on macOS)
```bash
chmod +x macos-build-kit/*.sh
./macos-build-kit/check-prereqs.sh
./macos-build-kit/build-macos.sh
./macos-build-kit/install-mac.sh
```

## What Still Needs Porting to Run Natively
- Implement the `yk_*` functions in `macos-build-kit/native/mac_stub.m` using Cocoa (`NSWindow`, `NSPasteboard`, `NSOpenPanel`) and Metal.
- Replace PowerShell calls in `watch.blood` with POSIX shell (`ps`, `git`, `zsh`) and use `~/Library/Application Support/yuukii`.
- Add a `macos: Link` block in `package.blood` pointing to `macos-build-kit/native/mac_stub.m`.
