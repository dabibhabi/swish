#!/usr/bin/env bash
# PreToolUse (Bash): kill running swish before rebuild/run so stale .spv is not loaded.
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

cmd="$(swish_tool_cmd)"
[[ -z "$cmd" ]] && exit 0

# Match build/run/test invocations that load or replace the binary/shaders.
if ! echo "$cmd" | grep -qiE '(^|[[:space:];|&])(make[[:space:]]+(build|run|debug|test)|cmake[[:space:]]+--build)'; then
  exit 0
fi

killed=0
# Match the app binary; avoid matching this hook script or unrelated paths.
if pgrep -f '/build/swish([[:space:]]|$)' >/dev/null 2>&1 \
  || pgrep -x swish >/dev/null 2>&1; then
  pkill -f '/build/swish([[:space:]]|$)' 2>/dev/null || true
  pkill -x swish 2>/dev/null || true
  sleep 0.3
  killed=1
fi

if [[ "$killed" -eq 1 ]]; then
  swish_context "PreToolUse" \
    "Swish hook: killed a running build/swish process before rebuild/run (app loads .spv at startup). Proceed with the build command."
fi
exit 0
