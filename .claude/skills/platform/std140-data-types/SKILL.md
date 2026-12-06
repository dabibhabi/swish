---
name: std140-data-types
description: Keep C++ UBO structs, GLSL blocks, and docs/data-types.md in sync under std140 rules. Use when adding or reordering UBO/push-constant fields.
---

# std140 / data-types sync

## Rules
1. Update **three places together**: C++ struct, GLSL uniform block, `docs/data-types.md`.
2. std140: `vec3` + float padding traps; prefer `vec4` / `mat4`.
3. Push-constant blocks must be **16-byte multiples** (MoltenVK).
4. Append new UBO fields at the **end** when shaders declare prefixes (e.g. `CameraUBO`).
5. Set-4 scene-params must stay aligned with debug gating identity defaults.

## Related
`moltenvk-gotchas`, `vulkan-gpu`, `swish-debug-ui-gating`.
