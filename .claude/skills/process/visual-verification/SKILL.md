---
name: visual-verification
description: Verify a Swish visual feature by looking, not just building. Use for any change a human sees (shaders, lighting, rain, road, car pose). Runs a force-default → build → window-only screenshot → judge → revert loop, and tests effects at both extremes.
---

# Visual verification

Definition of done for anything a human *sees* = run it and view the output. Building successfully is
**not** sufficient.

## Loop
1. **Temp-force** the value under test to an extreme (e.g. set an effect's intensity/strength default to
   its max, or a term to 1.0). Mark the edit so you remember to revert it.
2. **Build & run** — `make build` then run `build/swish` (or `make run`). Kill any running app first;
   it loads `.spv` at startup.
3. **Screenshot the window only** — never the full display. Use:
   ```bash
   screencapture -R <x,y,w,h> out.png   # window bounds only
   ```
4. **Judge** the image. Does the feature actually change what it should? Attach/inspect the PNG.
5. **Revert the temp force** back to the real default.
6. Repeat for the other extreme.

## Required extremes
- **Rain must be tested at both 0 and 1.0.** An effect that only reads correctly at one intensity is a
  bug, not a tuning issue.

## Debugging mindset
- Suspect **structural** bugs first — a computed-but-unused term, a constant normal, a mismatched
  binding — before retuning constants (see `tasks/lessons.md`).
