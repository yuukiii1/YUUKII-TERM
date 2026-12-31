#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(grep -oE 'version: "[^"]+"' "$ROOT/package.blood" | head -n1 | cut -d'"' -f2)"
VERSION="${VERSION:-0.1.0}"
DMG="$ROOT/dist/yuukii-${VERSION}-macos.dmg"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "ERROR: install-mac.sh must run on macOS." >&2
  exit 1
fi
if [[ ! -f "$DMG" ]]; then
  echo "ERROR: Missing $DMG. Run ./macos-build-kit/build-macos.sh first." >&2
  exit 1
fi

MOUNT="$(mktemp -d /tmp/yuukii-dmg.XXXXXX)"
hdiutil attach "$DMG" -mountpoint "$MOUNT" -nobrowse -quiet
rm -rf /Applications/yuukii.app
cp -R "$MOUNT/yuukii.app" /Applications/yuukii.app
hdiutil detach "$MOUNT" -quiet
rmdir "$MOUNT"
xattr -dr com.apple.quarantine /Applications/yuukii.app 2>/dev/null || true
echo "Installed /Applications/yuukii.app"
