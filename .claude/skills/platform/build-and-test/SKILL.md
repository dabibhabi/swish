---
name: build-and-test
description: Build, run, and test Swish. Use to compile after changes, run the app in release or debug-UI mode, and run the ctest suite (keep 56/56 green). Covers the kill-before-rebuild rule and the SWISH_DEBUG_UI configs.
---

# Build & test

Swish is C++20 / CMake on macOS + MoltenVK. `glslc` (Vulkan SDK) must be on PATH.

## Commands
| Command | Does |
|---------|------|
| `make build` | Configure + build only (`-DSWISH_DEBUG_UI=OFF`). |
| `make run`   | Release-style run — builds UI-off, then runs `build/swish`. |
| `make debug` | Builds `-DSWISH_DEBUG_UI=ON` (Dear ImGui live-tuning) and runs. Backtick toggles edit/drive. |
| `make test`  | Builds, then `ctest --test-dir build --output-on-failure`. **Keep 56/56 passing.** |
| `make format`| `scripts/format.sh` (clang-format) — run after editing C++. |

## Rules
1. The app loads `.spv` shaders at startup — **kill the running app before rebuilding** when iterating.
2. Run `make test` after changes to `src/utils/` or shared logic; report the exact failing case before
   patching if red.
3. Both configs should compile when touching debug-UI code: `make build` (off) and `make debug` (on).
4. Never commit build artifacts (`build/`, `build-xcode/`). Do not modify vendored headers.
5. For visual features, building is not enough — follow the `visual-verification` skill.
