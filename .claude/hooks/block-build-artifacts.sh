#!/usr/bin/env bash
# PreToolUse (Edit|Write): refuse edits under build artifacts / vendored build trees.
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

path="$(swish_file_path)"
[[ -z "$path" ]] && exit 0

# Normalize to forward slashes
norm="${path//\\//}"

if echo "$norm" | grep -qE '(^|/)(build|build-xcode)(/|$)'; then
  swish_deny \
    "Blocked by Swish hook: do not edit build artifacts under build/ or build-xcode/. Change sources under src/, shaders/, CMakeLists.txt, etc., then rebuild."
  exit 0
fi

exit 0
