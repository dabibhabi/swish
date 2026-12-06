#!/usr/bin/env bash
# PreToolUse (Bash): block git push / destructive git; remind on commit.
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

cmd="$(swish_tool_cmd)"
[[ -z "$cmd" ]] && exit 0

# Normalize for matching (still check original for flags).
# Cloud sessions deliver work by pushing their own branch, so plain push is allowed there.
if [[ "${CLAUDE_CODE_REMOTE:-}" != "true" ]] && echo "$cmd" | grep -qE '(^|[[:space:];|&])git[[:space:]]+push([[:space:]]|$)'; then
  swish_deny \
    "Blocked by Swish hook: git push is only allowed when the user explicitly asks. Do not push unprompted (CLAUDE.md)."
  exit 0
fi

if echo "$cmd" | grep -qE 'git[[:space:]]+commit[^;&|]*--no-verify|git[[:space:]]+commit[^;&|]*--no-gpg-sign'; then
  swish_deny \
    "Blocked by Swish hook: do not skip git hooks (--no-verify / --no-gpg-sign) unless the user explicitly requests it."
  exit 0
fi

if echo "$cmd" | grep -qE 'git[[:space:]]+push[^;&|]*--force|git[[:space:]]+push[^;&|]*-f([[:space:]]|$)|git[[:space:]]+reset[[:space:]]+--hard'; then
  swish_deny \
    "Blocked by Swish hook: destructive git (force-push / hard reset) requires an explicit user request."
  exit 0
fi

if echo "$cmd" | grep -qE '(^|[[:space:];|&])git[[:space:]]+commit([[:space:]]|$)'; then
  swish_context "PreToolUse" \
    "Swish hook reminder: commit ONLY if the user explicitly asked in this conversation. If they did not ask to commit, cancel and wait. Never push unless asked."
fi
exit 0
