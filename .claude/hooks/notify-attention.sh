#!/usr/bin/env bash
# Notification: desktop ping when Claude needs attention (macOS: osascript, Linux: notify-send).
set -euo pipefail
# Best-effort on every platform; never block Claude.
TITLE="Swish / Claude Code"
MSG="Claude Code needs your attention"
case "$(uname -s)" in
  Darwin)
    if command -v osascript >/dev/null 2>&1; then
      osascript -e "display notification \"$MSG\" with title \"$TITLE\"" >/dev/null 2>&1 || true
    fi
    ;;
  Linux)
    # Needs libnotify (Arch: pacman -S libnotify) and a running notification daemon (mako, dunst, swaync ...).
    if command -v notify-send >/dev/null 2>&1; then
      notify-send --app-name="Claude Code" "$TITLE" "$MSG" >/dev/null 2>&1 || true
    fi
    ;;
esac
exit 0
