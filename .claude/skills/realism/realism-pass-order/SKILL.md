---
name: realism-pass-order
description: Canonical Swish deferred + realism frame-graph order and why depth-reading passes sit where they do. Use when adding, moving, or debugging interleaved realism/post passes.
---

# Realism pass order

Order in `Renderer::recordCommandBuffer` (simplified):

1. Shadow (CSM atlas, 3 cascades)
2. G-buffer
3. Transition G-buffer for lighting
4. Deferred PBR lighting → HDR
5. **SSAO → SSR → god-rays → DoF** — while scene depth is still readable (before forward reclaim)
6. Spray compute (**outside** any render pass)
7. Forward: rain → spray → glass → wetness/windshield
8. TAA (debug-gated) / exposure path
9. Bloom
10. Composite (AgX, SSAA resolve to swap extent)
11. Debug UI overlay (debug-gated)

## Rules
- Depth-reading screen-space effects **must** run before forward passes reclaim depth.
- Spray `record_compute` must be outside render passes.
- No ray tracing on MoltenVK — reflections are IBL + SSR only.
- SSAA = release default; TAA currently debug-gated.

## Docs
`docs/realism-features.md`, `docs/render-pipeline.md`, skill `vulkan-gpu`.
