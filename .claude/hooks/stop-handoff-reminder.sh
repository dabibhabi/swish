#!/usr/bin/env bash
# Stop: soft gate — inject handoff checklist when the turn looks like code work finished.
#
# NOTE: injecting additionalContext on a Stop event DOES continue the turn — it is not
# "soft" in the sense of being loop-free. Without the stop_hook_active guard below, this
# hook re-fires every time the model tries to end, forever, because the working tree stays
# dirty for the whole session (commits happen only when the user asks).
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

# Already re-invoked by a stop hook → say nothing and let the turn end.
if [[ "$(swish_stop_hook_active)" == "true" ]]; then
  exit 0
fi

ROOT="${CLAUDE_PROJECT_DIR:-$(pwd)}"
cd "$ROOT" || exit 0

dirty=""
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  dirty=$(git status --porcelain -- src shaders CMakeLists.txt Makefile tests docs CHANGELOG.md 2>/dev/null | head -40 || true)
fi

if [[ -z "$dirty" ]]; then
  exit 0
fi

swish_context "Stop" \
  "Swish Stop reminder — working tree has changes under src/shaders/tests/docs. Before finishing:
- [ ] make build (and make debug if DebugParams/UI touched)
- [ ] make test green
- [ ] kill running app before shader rebuilds
- [ ] visual-verification for anything a human sees (rain at 0 and 1.0 if wetness)
- [ ] changelog-entry for non-trivial changes
- [ ] commit/push ONLY if the user asked
Dirty paths (sample):
${dirty}"
exit 0
