#!/usr/bin/env bash
# Shared helpers for Swish Claude Code hooks.
# Sourced by other hooks — do not register this file as a hook itself.

set -euo pipefail

swish_read_stdin() {
  SWISH_HOOK_INPUT=$(cat)
  export SWISH_HOOK_INPUT
}

swish_tool_cmd() {
  jq -r '.tool_input.command // empty' <<<"$SWISH_HOOK_INPUT"
}

swish_file_path() {
  jq -r '.tool_input.file_path // empty' <<<"$SWISH_HOOK_INPUT"
}

swish_agent_type() {
  jq -r '.agent_type // empty' <<<"$SWISH_HOOK_INPUT"
}

# True when this Stop/SubagentStop invocation is itself the result of a previous
# stop hook continuing the turn. Emitting additionalContext on a stop event
# RE-INVOKES the model, so a hook that injects unconditionally re-triggers itself
# forever. Every Stop/SubagentStop hook must bail out early while this is true.
swish_stop_hook_active() {
  jq -r '.stop_hook_active // false' <<<"$SWISH_HOOK_INPUT"
}

# Deny a PreToolUse tool call (exit 0 + JSON).
swish_deny() {
  local reason="$1"
  jq -n \
    --arg reason "$reason" \
    '{
      hookSpecificOutput: {
        hookEventName: "PreToolUse",
        permissionDecision: "deny",
        permissionDecisionReason: $reason
      }
    }'
}

# Allow with extra context for Claude (PreToolUse / PostToolUse / SessionStart / Stop / SubagentStop).
swish_context() {
  local event="$1"
  local ctx="$2"
  jq -n \
    --arg event "$event" \
    --arg ctx "$ctx" \
    '{
      hookSpecificOutput: {
        hookEventName: $event,
        additionalContext: $ctx
      }
    }'
}

swish_system_message() {
  local msg="$1"
  jq -n --arg msg "$msg" '{ systemMessage: $msg }'
}
