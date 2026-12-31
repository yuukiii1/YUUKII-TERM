#!/usr/bin/env bash
# Builds a native macOS .pkg installer (yuukii-<version>-macos.pkg) using pkgbuild + productbuild.
# Must run on macOS (local or GitHub Actions macos-latest runner).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
VERSION="$(grep -oE 'version: "[^"]+"' "$ROOT/package.blood" | head -n1 | cut -d'"' -f2)"
VERSION="${VERSION:-0.1.0}"
APP="${1:-$ROOT/dist/macos/yuukii.app}"
OUT_DIR="$ROOT/dist"
COMP_PKG="$OUT_DIR/yuukii-component-${VERSION}.pkg"
FINAL_PKG="$OUT_DIR/yuukii-${VERSION}-macos.pkg"
WORK="$OUT_DIR/pkg-stage"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "ERROR: build_pkg.sh must run on macOS (pkgbuild/productbuild are macOS-only)." >&2
  exit 1
fi
if [[ ! -d "$APP" ]]; then
  echo "ERROR: Missing app bundle: $APP. Run build_dmg.sh or build-macos.sh first." >&2
  exit 1
fi

rm -rf "$WORK" "$COMP_PKG" "$FINAL_PKG"
mkdir -p "$WORK/root/Applications" "$WORK/resources"
cp -R "$APP" "$WORK/root/Applications/yuukii.app"
sed "s|__VERSION__|${VERSION}|g" "$ROOT/installer/macos/welcome.html" > "$WORK/resources/welcome.html"
sed "s|__VERSION__|${VERSION}|g" "$ROOT/installer/macos/distribution.xml" > "$WORK/distribution.xml"

pkgbuild \
  --root "$WORK/root" \
  --identifier "com.yuukii.term" \
  --version "$VERSION" \
  --install-location "/" \
  "$COMP_PKG"

productbuild \
  --distribution "$WORK/distribution.xml" \
  --resources "$WORK/resources" \
  --package-path "$OUT_DIR" \
  "$FINAL_PKG"

rm -rf "$WORK" "$COMP_PKG"
echo "OK: $FINAL_PKG"
