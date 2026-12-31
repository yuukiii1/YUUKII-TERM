#!/usr/bin/env bash
set -euo pipefail

echo "=== yuukii macOS build kit prerequisites ==="
echo "OS: $(uname -s) $(sw_vers -productVersion 2>/dev/null || echo 'non-macOS')"
echo "Arch: $(uname -m)"

MISSING=0
for tool in clang xcode-select iconutil sips hdiutil git python3; do
  if command -v "$tool" >/dev/null 2>&1; then
    echo "  [ok] $tool -> $(command -v "$tool")"
  else
    echo "  [missing] $tool"
    MISSING=1
  fi
done

if command -v blood >/dev/null 2>&1; then
  echo "  [ok] blood -> $(blood --version)"
else
  echo "  [missing] blood (install from https://github.com/anomalyco/blood)"
  MISSING=1
fi

exit $MISSING
