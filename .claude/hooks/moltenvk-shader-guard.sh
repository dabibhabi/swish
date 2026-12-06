#!/usr/bin/env bash
# PreToolUse (Edit|Write): block MoltenVK-incompatible shadow sampler usage in shaders.
set -euo pipefail
HOOK_DIR="$(cd "$(dirname "$0")" && pwd)"
# shellcheck source=/dev/null
source "${HOOK_DIR}/_lib.sh"
swish_read_stdin

path="$(swish_file_path)"
[[ -z "$path" ]] && exit 0

case "$path" in
  *.vert|*.frag|*.comp|*.glsl) ;;
  *) exit 0 ;;
esac

# Inspect new content / replacement text for forbidden sampler.
blob=$(jq -r '
  [
    (.tool_input.content // ""),
    (.tool_input.new_string // ""),
    (.tool_input.old_string // "")
  ] | join("\n")
' <<<"$SWISH_HOOK_INPUT")

if echo "$blob" | grep -qE 'sampler2DShadow|samplerCubeShadow'; then
  swish_deny \
    "Blocked by Swish hook (MoltenVK): sampler2DShadow / compare samplers are unavailable. Use plain sampler2D + manual PCF (see moltenvk-gotchas skill)."
  exit 0
fi

exit 0
