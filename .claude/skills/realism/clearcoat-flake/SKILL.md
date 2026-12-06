---
name: clearcoat-flake
description: Clearcoat + flake car paint in Swish (built 2026-08-23) — second specular lobe over the GGX base with stochastic normal perturbation. Use when tuning or extending hero-car paint realism.
---

# Clearcoat + flake car paint

## Status
Built 2026-08-23 (changelog `docs/changelog/2026-08.md`, "Clearcoat + flake car paint BRDF"). `gbuffer.frag` writes
the `gbClearcoatFlake` target (flake normal RG, clearcoat strength B, flake mask A); `lighting.frag` adds the clearcoat
lobe (sun + IBL) and the flake lobe. Ships in release; tuned in the debug "Clearcoat / Flake" and "Materials" panels.
Remaining work is tuning and per-material authoring, not the BRDF itself.

## Intent
- Second specular lobe over the existing GGX base coat.
- Stochastic normal perturbation for metallic flake sparkle.
- Coordinate host material packing + `lighting.frag` / G-buffer material channels.

## Constraints
- MoltenVK — no RT; stay in deferred PBR + IBL/SSR.
- Gate live tunables with `swish-debug-ui-gating`; identity defaults for release.
- Verify by looking (`visual-verification`) on the hero Porsche under sun + wet.

## Related
`docs/realism-features.md`, `tasks/todo.md`, agents `lighting-materials-engineer` / `screen-space-post-engineer`.
