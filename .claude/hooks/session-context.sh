#!/usr/bin/env bash
# SessionStart: inject branch, active user goal, open ROI, modular agent pointer.
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

ROOT="${CLAUDE_PROJECT_DIR:-$(pwd)}"
cd "$ROOT" || exit 0

branch="unknown"
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  branch=$(git branch --show-current 2>/dev/null || echo "detached")
fi

goal=""
if [[ -f docs/user-goals/CURRENT.md ]]; then
  # Prefer YAML title + one-liner section; fall back to first 25 non-empty lines.
  title=$(grep -E '^title:' docs/user-goals/CURRENT.md 2>/dev/null | head -1 | sed 's/^title:[[:space:]]*//' || true)
  oneliner=$(awk '/^## One-liner/{getline; while($0 ~ /^[[:space:]]*$/)getline; print; exit}' docs/user-goals/CURRENT.md 2>/dev/null || true)
  goal="Active user goal (docs/user-goals/CURRENT.md)"
  [[ -n "$title" ]] && goal+=$'\n'"  title: ${title}"
  [[ -n "$oneliner" ]] && goal+=$'\n'"  ${oneliner}"
  goal+=$'\n'"  → product-orchestrator owns this file; specialists must align with it."
fi

roi=""
if [[ -f tasks/todo.md ]]; then
  roi=$(grep -E '^\- \[ \]|^\| [0-9]+ \|' tasks/todo.md 2>/dev/null | head -12 || true)
fi

ctx="Swish session context:
- Branch: ${branch}
- Units: WORLD_SCALE=1000 (1 m = 1000 WU). Reflections = IBL + SSR only (no RT on MoltenVK).
- Commit/push only when the user asks. Document non-trivial changes (skills: document-changes, changelog-entry).
- Global skills on every agent: document-changes, cpp-vulkan-baseline, explain-three-levels.
- Modular agents: .claude/README.md — start with @product-orchestrator when intent is unclear.
- Verify visuals by looking (window-only screenshot); rain at 0 and 1.0.
"

if [[ -n "$goal" ]]; then
  ctx+=$'\n'"${goal}"$'\n'
fi

if [[ -n "$roi" ]]; then
  ctx+=$'\n'"Open items snapshot from tasks/todo.md:"$'\n'"${roi}"$'\n'
fi

swish_context "SessionStart" "$ctx"
exit 0
