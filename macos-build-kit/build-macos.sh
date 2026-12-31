#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(grep -oE 'version: "[^"]+"' "$ROOT/package.blood" | head -n1 | cut -d'"' -f2)"
VERSION="${VERSION:-0.1.0}"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "ERROR: build-macos.sh must run on macOS." >&2
  exit 1
fi

"$ROOT/macos-build-kit/check-prereqs.sh"

# Generate yuukii.icns from docs/brand/mark.png if not already built
ICNS="$ROOT/docs/brand/yuukii.icns"
if [[ ! -f "$ICNS" && -f "$ROOT/docs/brand/avatar.png" ]]; then
  ICONSET="$ROOT/dist/yuukii.iconset"
  rm -rf "$ICONSET"
  mkdir -p "$ICONSET"
  for sz in 16 32 128 256 512; do
    sips -z "$sz" "$sz" "$ROOT/docs/brand/avatar.png" --out "$ICONSET/icon_${sz}x${sz}.png" >/dev/null
    dbl=$((sz * 2))
    if [[ "$dbl" -le 1024 ]]; then
      sips -z "$dbl" "$dbl" "$ROOT/docs/brand/avatar.png" --out "$ICONSET/icon_${sz}x${sz}@2x.png" >/dev/null
    fi
  done
  iconutil -c icns "$ICONSET" -o "$ICNS"
  rm -rf "$ICONSET"
  echo "Generated $ICNS"
fi

mkdir -p "$ROOT/dist/macos"
OUT_BIN="$ROOT/dist/macos/yuukii"
echo "Compiling yuukii $VERSION for macOS ($(uname -m))..."
(cd "$ROOT" && blood build yuukii.main --release -o "$OUT_BIN")

echo "Packaging DMG..."
"$ROOT/installer/macos/build_dmg.sh" "$OUT_BIN" "$ICNS"
echo "Done: $ROOT/dist/yuukii-${VERSION}-macos.dmg"
