---
name: feature-pipeline
description: Planner → implementer → debug-UI → verifier → docs pipeline for multi-step Swish features (e.g. Wheel Phase B, traffic v1). Use when orchestrating a large feature across specialists.
---

# Feature pipeline

1. **Planner** (read-only) — equations, constants, test contracts; no production edits.
2. **Implementer** — pure headers + entity/App wiring; follow planner verbatim; stop if ambiguous.
3. **Debug-UI** — gated sliders with identity defaults (`swish-debug-ui-gating`).
4. **Verifier** — Catch2 cases, both build configs, window-only screenshots at extremes, CHANGELOG.
5. **Docs-scribe** — docs index / diagrams if contracts changed.

## When to use
Wheel Phase B/C, traffic v1, clearcoat, HDRI IBL, velocity buffer — any change that needs math isolation before code.

## Dispatch
Prefer explicit agent names: `vehicle-dynamics-engineer` (spec, then implement) → `debug-ui-engineer` → `build-verify-engineer` → `docs-scribe`.
