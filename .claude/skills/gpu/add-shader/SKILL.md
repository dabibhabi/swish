---
name: add-shader
description: Add a new GLSL shader to Swish end-to-end. Use when introducing a new .vert/.frag/.comp — creates the source under shaders/ (globbed, no CMake edit), reuses shaders/common/*.glsl, and ensures the compiled .spv loads via SHADER_DIR.
---

# Add a shader

## Steps
1. **Create** the shader file(s) under `shaders/` (e.g. `myeffect.vert`, `myeffect.frag`, or
   `myeffect.comp`). Follow existing style; GLSL 450.
2. **Registration is automatic:** `CMakeLists.txt` globs `shaders/*.{vert,frag,comp}` (`SHADER_SOURCES`,
   `CONFIGURE_DEPENDS`), so the `shaders` target compiles it with `glslc -I shaders/common` to `.spv`. **Shared code goes
   in `shaders/common/*.glsl`** (`#include "camera.glsl"`, `math.glsl`, `hash.glsl`, `oct.glsl`, `color.glsl`, ...);
   never paste a `CameraUBO` or hash function into a shader. Keep files under 400 lines (`make check` reports it).
3. **Load** the compiled `.spv` on the host via `SHADER_DIR` using the existing loader pattern: set
   `cfg.vertShaderPath` / `cfg.fragShaderPath` on the pass's `PipelineConfig` (see `DofPass.cpp`); `Pipeline` reads the
   bytes with `util::io::read_binary` and wraps them in `vkx::make_shader_module`.
4. **Match descriptor bindings** to the host pipeline. Canonical set indices (numbers live in
   `shaders/common/bindings.glsl`): 0 camera/lights · 1 G-buffer · 2 shadow · 3 IBL · 4 scene-params
   (see `moltenvk-gotchas`).
5. **Apply MoltenVK constraints** (see `moltenvk-gotchas`): manual PCF (no compare samplers), 16-byte
   push-constant blocks, std140 UBO layout per `docs/data-types.md`.

## Build & verify
- `make build` — the `shaders` target compiles automatically (Vulkan SDK / `glslc` required).
- **Kill the running app before rebuilding** (it loads `.spv` at startup).
- Visual output must be verified by looking — use the `visual-verification` skill.
- Register the change with the `changelog-entry` skill.
