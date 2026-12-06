---
name: swish-debug-ui-gating
description: Apply the SWISH_DEBUG_UI compile-time gating so the Swish release build stays byte-identical. Use whenever you add a live-tunable, touch src/debug/, wire the set-4 scene-params UBO, or add any debug-only code path. Ensures identity defaults reproduce prior behaviour exactly.
---

# SWISH_DEBUG_UI gating

All debug-UI / live-tuning code must be gated so the **release build (`SWISH_DEBUG_UI=OFF`) output is
byte-identical** to before — or an intentional, verified change.

## Rules
1. Wrap every debug-only include, member, UI panel, and UBO write in `#ifdef SWISH_DEBUG_UI` /
   `#endif`.
2. Every live-tunable's **default must equal the previously hardcoded constant** so that with the UI
   off, the shader/host sees the same value. Identity defaults: identity correction matrix, no override
   table, fixed exposure, etc.
3. The set-4 scene-params UBO carries tunables to shaders. In release, the shader must fall back to the
   baked constant, not read an uninitialized/absent value. Keep its std140 layout in sync with the GLSL
   block and `docs/data-types.md`. Push-constant blocks stay 16-byte (`vec4`) multiples.

## Pattern
```cpp
#ifdef SWISH_DEBUG_UI
    params.exposure = m_debug.exposure;      // live-tunable
#else
    params.exposure = kDefaultExposure;      // identity default == old hardcoded constant
#endif
```

## Verify
- Both configs must compile: `make debug` (UI on) and `make build` (UI off).
- If the change is meant to be release-neutral, confirm identity defaults reproduce prior output
  (see the `visual-verification` skill). If it intentionally changes release output, say so in the
  CHANGELOG and verify by looking.
