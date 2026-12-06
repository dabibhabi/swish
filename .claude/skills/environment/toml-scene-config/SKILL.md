---
name: toml-scene-config
description: Scene and vehicle configuration via TOML under config/, baked to binary at build time. Use when adding scene parameters, presets, or baker inputs instead of hardcoding C++ constants.
---

# TOML scene config

## Rules
1. Scene configuration belongs in **`config/` TOML**, baked at build time (`toml_baker` / related tools).
2. Do not hardcode scene parameters in C++ when a TOML field already exists — extend TOML + baker.
3. Debug live-tunables are separate (`DebugParams` + set-4 UBO) and must be `#ifdef SWISH_DEBUG_UI` gated with identity defaults.
4. Document new fields in `docs/data-types.md` / relevant scene docs when they affect layouts.

## Tools
- `tools/toml_baker.cpp`
- `tools/README.md`
