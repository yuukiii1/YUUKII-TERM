#!/usr/bin/env bash
# POSIX watcher counterpart to watch.blood for macOS.
# Emits system stats + git diff / line-numbered file view for a given folder and optional file path.
set -euo pipefail

DIR="${1:-.}"
PICK="${2:-}"
TOP="$(git -C "$DIR" rev-parse --show-toplevel 2>/dev/null || true)"
BRANCH="$(git -C "$DIR" branch --show-current 2>/dev/null || true)"

echo "BRANCH=${BRANCH}"
if [[ -n "$PICK" && -f "$PICK" ]]; then
  if [[ -n "$TOP" ]] && git -C "$TOP" diff --quiet -- "$PICK" 2>/dev/null; then
    nl -ba "$PICK" | head -n 8000
  elif [[ -n "$TOP" ]]; then
    git -C "$TOP" diff HEAD -U99999 -- "$PICK" | head -n 8000
  else
    nl -ba "$PICK" | head -n 8000
  fi
elif [[ -n "$TOP" ]]; then
  git -C "$TOP" status --short
fi
