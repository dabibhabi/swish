#!/usr/bin/env bash
# SubagentStop: domain handoff checklists by agent_type.
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

# Same re-entrancy guard as stop-handoff-reminder.sh: additionalContext on a stop
# event continues the turn, so injecting unconditionally would re-trigger this hook.
if [[ "$(swish_stop_hook_active)" == "true" ]]; then
  exit 0
fi

agent="$(swish_agent_type)"
# Also accept agent_id naming quirks — prefer agent_type.
[[ -z "$agent" ]] && agent=$(jq -r '.agent_id // empty' <<<"$SWISH_HOOK_INPUT")

# Read-only research/exploration agents never touch code — the handoff checklist
# (build/test/visual-verify/CHANGELOG) doesn't apply and injecting it just clobbers
# their actual findings as the last message the caller sees.
case "$agent" in
  Explore|general-purpose|Plan|claude-code-guide|feature-dev:code-explorer)
    exit 0
    ;;
esac

msg=""
case "$agent" in
  rain-weather-engineer)
    msg="Handoff (rain-weather-engineer): confirm rain tested at intensity 0 AND 1.0 (rain-extremes). Keep tests/test_rain.cpp green. CHANGELOG if non-trivial. Next: build-verify-engineer if screenshots not yet taken."
    ;;
  vehicle-dynamics-engineer)
    msg="Handoff (vehicle-dynamics): if you wrote a spec, it must list state, suspension_step order, stability arithmetic, substep accumulator, draw-matrix-only rule and numeric tests; do not invent weight-transfer scope. Draw matrices only (never m_position/m_rotation for suspension). make test green. Next: @debug-ui-engineer for gated sliders if needed, then @build-verify-engineer (crown-step + stability + window screenshots)."
    ;;
  traffic-engineer)
    msg="Handoff (traffic): verify render vs true Z across a treadmill rebase (~2 km drive). Cull bounds set (not -1). Shadows submitted per cascade. make test + build-verify-engineer. Skill: traffic-system."
    ;;
  lighting-materials-engineer|screen-space-post-engineer)
    msg="Handoff (realism): respect realism-pass-order; gate tunables (swish-debug-ui-gating); verify by looking. CHANGELOG with math where useful."
    ;;
  car-asset-engineer)
    msg="Handoff (car-asset): confirm wheel corner grouping / materials; visual spin/steer check; no Blender re-export unless loader grouping fails."
    ;;
  world-engineer)
    msg="Handoff (environment): preserve culling + origin rebase; prefer TOML config; visual-verification for visible world changes."
    ;;
  build-verify-engineer)
    msg="Handoff (build-verify): checklist — make test count recorded; make build (+ make debug if UI); window-only screenshots; rain 0/1.0 if wetness; CHANGELOG. Report failures to owning specialist; do not redesign."
    ;;
  gpu-pipeline-engineer)
    msg="Handoff (GPU): kill running app before rebuild; moltenvk-gotchas; descriptor sets 0–4; visual-verification for visible output."
    ;;
  debug-ui-engineer)
    msg="Handoff (debug-ui): both configs compile (make build + make debug); identity defaults = prior hardcoded constants; set-4 std140 sync with data-types.md."
    ;;
  product-orchestrator)
    msg="Handoff (product-orchestrator): ensure docs/user-goals/CURRENT.md matches the user's latest intent; return a dispatch brief (subagents cannot dispatch; depth <= 1) for the main session to run the named specialists. Do not implement engine code."
    ;;
  *)
    # Generic implementer reminder when unknown but was a project agent
    if [[ -n "$agent" ]]; then
      msg="Handoff (${agent}): run handoff-checklist — build/test, visual verify if user-visible, document-changes/CHANGELOG, no unprompted commit/push. Align with docs/user-goals/CURRENT.md. See .claude/README.md."
    fi
    ;;
esac

[[ -z "$msg" ]] && exit 0
swish_context "SubagentStop" "$msg"
exit 0
