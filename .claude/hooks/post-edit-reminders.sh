#!/usr/bin/env bash
# PostToolUse (Edit|Write): path-based reminders (debug gating, shaders, UBO sync).
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

path="$(swish_file_path)"
[[ -z "$path" ]] && exit 0

notes=()

case "$path" in
  */src/debug/*|*/DebugParams*|*/DebugUI*|*/SceneParamsUniform*)
    notes+=("SWISH_DEBUG_UI: wrap new debug-only code in #ifdef SWISH_DEBUG_UI; identity defaults must keep release byte-identical (skill: swish-debug-ui-gating). Build both make build and make debug.")
    ;;
esac

case "$path" in
  *.vert|*.frag|*.comp|*/shaders/*)
    notes+=("Shader change: kill any running swish, then make build (app loads .spv at startup). Verify visually (skill: visual-verification). Push-constant blocks must be 16-byte multiples (moltenvk-gotchas).")
    ;;
esac

case "$path" in
  *Uniform*|*/data-types.md|*UBO*|*/CameraUniforms*|*SceneParams*)
    notes+=("UBO/layout change: keep C++ struct, GLSL block, and docs/data-types.md in sync under std140 (skill: std140-data-types). Append new fields at the end when shaders declare prefixes.")
    ;;
esac

case "$path" in
  */src/scene/Entity/CarPhysics.h|*/WheelKinematics.h|*/CarEntity.*)
    notes+=("Physics change: keep SI math in pure headers + Catch2 coverage; convert units only at CarEntity boundary (skill: car-physics, world-units-and-rebase). Never write m_position from suspension visuals.")
    ;;
esac

case "$path" in
  */RainSystem/*|*/SpraySystem/*|*/WindshieldRain*|*/shaders/rain*|*/shaders/spray*|*/shaders/windshield*)
    notes+=("Rain/wetness change: test intensity at BOTH 0 and 1.0 (skill: rain-extremes).")
    ;;
esac

if [[ ${#notes[@]} -eq 0 ]]; then
  exit 0
fi

ctx=$(printf '%s\n' "${notes[@]}" | sed 's/^/- /')
swish_context "PostToolUse" "Swish post-edit reminders for ${path}:
${ctx}"
exit 0
