#!/usr/bin/env bash
# Builds a native macOS .app bundle and .dmg installer on macOS.
# Requires a compiled native macOS `yuukii` binary (see README-MACOS.md).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="$(grep -oE 'version: "[^"]+"' "$ROOT/package.blood" | head -n1 | cut -d'"' -f2)"
VERSION="${VERSION:-0.1.0}"
BINARY="${1:-$ROOT/dist/macos/yuukii}"
ICON="${2:-$ROOT/docs/brand/yuukii.icns}"
APP_NAME="yuukii.app"
OUT_DIR="$ROOT/dist"
STAGE="$OUT_DIR/macos-stage"
DMG="$OUT_DIR/yuukii-${VERSION}-macos.dmg"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "ERROR: build_dmg.sh must run on macOS (hdiutil is macOS-only)." >&2
  exit 1
fi

if [[ ! -f "$BINARY" ]]; then
  echo "ERROR: Missing native macOS binary: $BINARY" >&2
  echo "NOTE: yuukii.exe (Windows PE) cannot run natively on macOS. See README-MACOS.md." >&2
  exit 1
fi

rm -rf "$STAGE" "$DMG"
mkdir -p "$STAGE/$APP_NAME/Contents/MacOS" "$STAGE/$APP_NAME/Contents/Resources"

cp "$BINARY" "$STAGE/$APP_NAME/Contents/MacOS/yuukii"
chmod +x "$STAGE/$APP_NAME/Contents/MacOS/yuukii"
sed "s|<string>0.1.0</string>|<string>${VERSION}</string>|g" "$ROOT/installer/macos/Info.plist" > "$STAGE/$APP_NAME/Contents/Info.plist"

if [[ -f "$ICON" ]]; then
  cp "$ICON" "$STAGE/$APP_NAME/Contents/Resources/yuukii.icns"
fi

# Optional ad-hoc signing so Apple Silicon will launch locally
if command -v codesign >/dev/null 2>&1; then
  codesign --force --deep --sign "${CODESIGN_IDENTITY:--}" "$STAGE/$APP_NAME"
fi

ln -s /Applications "$STAGE/Applications"
hdiutil create -volname "yuukii ${VERSION}" -srcfolder "$STAGE" -ov -format UDZO "$DMG"
rm -rf "$STAGE"
echo "OK: $DMG"
