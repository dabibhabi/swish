# Lessons

## Expanding a finite look-dev road (2026-10-25)

Keep the approved studio look and expand the road along its travel axis only. The drivable clamp must end before the visible road terminus; keep the terminus beyond the active camera far plane so the car cannot expose the skybox boundary while driving. Express this as shared dimensions/margins instead of separately guessed mesh and clamp constants.

## Visual/rendering features: a clean build is NOT "done" — run it and look (2026-06-29)

**Mistake:** Implemented the rain overhaul (4 shader/C++ workstreams), verified `make build`
clean + logic review, and reported done — deferring the visual check to the user. The user ran it
and said "doesn't look like anything changed and the water beads still look unrealistic."

**Why it happened:** I treated compile-correctness + per-function logic review as sufficient. For a
*visual* feature that's a category error — the windshield drops were rendering as faint **ring
outlines** with no rivulets, and tuning constants alone couldn't fix it. The real causes were
structural and only visible by looking:
- the drop **trail was computed but never entered coverage/normal** (rivulets drew nothing);
- the specular glint used the **macro surface normal**, not the per-drop normal, so no bead caught a
  highlight → only the Fresnel rim showed → rings.

**Rule for myself:**
1. If the deliverable is something a human *sees* (shader, UI, layout, animation), the definition of
   done includes **running it and viewing the output** — screenshot via the documented workflow
   ([[swish-visual-verification]]: force the flag on in code, rebuild, `screencapture -R` the window
   bounds). Don't outsource the first look to the user.
2. When a visual result looks wrong, suspect **structural** bugs (a term that's computed but unused,
   a normal that's constant where it should vary) before retuning constants.
3. Tuning loop: change → rebuild (kill the running app first; it loads `.spv` at startup) → focus the
   window (`set frontmost ... "swish"`, verify) → screenshot → judge → repeat. Revert any temp
   force-on flag before finishing.

## `make format` reorders ImGuizmo.h before imgui.h → debug build breaks (2026-07-05)

`.clang-format` has `IncludeBlocks: Regroup` + `SortIncludes: true`, which merges all include groups and
alphabetizes. In `src/debug/DebugUI.cpp`, "ImGuizmo" < "imgui" (ASCII: uppercase before lowercase), so
`make format` sorts `ImGuizmo.h` *before* `imgui.h` — but ImGuizmo needs `ImVec4`/`ImGuiID` from imgui
first, so the (debug-only) build fails with "unknown type name 'ImGuiID'". The committed file relied on
blank-line grouping, which Regroup ignores.

- **Fix:** wrap the imgui + ImGuizmo includes in a `// clang-format off` / `// clang-format on` island
  with imgui.h first. This survives future `make format` runs.
- **Gotcha that bit me first:** the directive is honored ONLY when the line is *exactly* `// clang-format
  off` (and `// clang-format on`). Appending explanatory text to the directive line (`// clang-format off
  — because…`) makes clang-format ignore it and re-sort anyway. Put the explanation on separate lines above.
- **General:** `make format` is not always safe — after running it, rebuild BOTH configs (a release-only
  build won't compile the debug-only TUs where this bites) before declaring done.

## A silent-zero grep is not evidence of absence (2026-07-28)

**Mistake:** During a docs audit I ran `grep -rilE "god-ray\|godray" docs/*.md`, got nothing, and
reported that god-rays / TAA / spray / DOF were **undocumented**. They are all documented, in
`docs/realism-features.md`, with their own sections. I'd told the user the docs had a large hole that
didn't exist.

**Why it happened:** in an ERE (`-E`), `\|` is an *escaped* pipe — it matches a literal `|` character,
not alternation. Every one of my multi-alternative patterns was silently searching for a string
containing a pipe, and every one returned zero matches. Zero matches looked like a finding.

**Rule for myself:**
1. Before concluding something is **absent**, prove the pattern can find something **present** —
   re-run it against a term you know exists. A negative grep is only as trustworthy as its regex.
2. Watch the escaping dialect: `grep -E "a|b"` (alternation) vs `grep "a\|b"` (BRE alternation) vs
   `grep -E "a\|b"` (literal pipe — almost never what I want). When in doubt, use `-e a -e b`.
3. A result that is *uniformly* empty across many patterns is a smell — real codebases are patchy.
   Uniform zero usually means the tool is broken, not the codebase.
4. Correct the record explicitly when this happens. Related: [[swish-visual-verification]] — same
   family of error, trusting an indirect signal instead of looking at the thing itself.

## 2026-10-01 — `make format` is repo-wide; never run it inside a scoped phase

**What happened:** after editing 15 files in the quick-fix phase I ran `make format`, which reformatted
the 20 already-unformatted files across the repo too (Units.h, toml_baker, tests…), mixing unrelated
churn into a one-cause-per-diff branch. Caught it from `git diff --stat` and restored the untouched files.

**Rule for myself:**
1. Format only what I touched: `clang-format -i $(git diff --name-only | grep -E '\.(h|cpp)$')`.
2. If a touched file was already unformatted at baseline, do not reformat it in a refactor phase. Formatting
   the backlog is its own M2 cleanup commit.
3. Always read `git diff --stat` before reporting a phase done.

## 2026-10-01 — Ask decisions as selectable prompts, not a text wall

**What happened:** during the grilling skill I printed 10 numbered questions as markdown. The owner
replied "ask the questions one by one so i can select".

**Rule for myself:** for owner decisions use `AskUserQuestion` (at most 4 per call, options + recommended
first), even when a skill's template shows a text format. Text only for explanations.

## 2026-10-12 — Repeated the text-wall grill (I hadn't read this file first)

**What happened:** the 2026-10-01 lesson above already said "ask decisions as selectable prompts". I still printed
the grill round as a markdown wall, then as a `GRILL_ANSWERS.md` file to fill in. The owner said again: "ask one by one".

**Rule for myself:** read `tasks/lessons.md` at session start, before the first decision prompt. The grilling skill now
defaults to one `AskUserQuestion` per question (`~/.claude/skills/grilling/SKILL.md`).

## 2026-10-12 — Agent worktrees are cut from `master`, not from the current branch

**What happened:** three Stage-0 agents launched with `isolation: worktree` all started on `master`
(a42f14b "hello"), not on `feature/rigged-porsche`. Each noticed it and branched off the feature branch (hooks block
`reset --hard`), but it cost time and left stray `worktree-agent-*` branches.

**Rule for myself:** every worktree-agent prompt starts with "FIRST run `git checkout -b <name> <base-branch>` and
verify HEAD", and names the branch to merge in the report.

## 2026-11-26 — If a fix doesn't change the screenshot, the cause was wrong: revert it
Three code-read causes in the realism pass were wrong (dawn block "shadow acne", navy slopes "blue lower sky", magenta dusk "missing multi-scatter"). The real causes (composite contrast crushing linear luma < 5.4 %, ozone coefficients at the wrong wavelengths) were found only by writing single terms to the screen as debug colours in an isolated copy. Rule: after a visual fix, compare the same SWISH_SPAWN/TOD shot; unchanged = revert and diagnose by experiment, never stack a second guess. Suspect the LAST stage of the frame (grade/tonemap) when several unrelated surfaces fail the same way.

## 2026-11-27 — A validator pass is not a load: check alpha modes and the driver side on a downloaded car
The re-rigged EK9 passed `validate_glb.py` but loaded with a see-through cabin and the camera in the wrong seat. Swish draws every `alphaMode: BLEND` material as glass, and game-extracted models mark opaque interiors BLEND (the alpha channel holds something else). The cockpit eye is per file name in `AppInit.cpp` and defaults to the left seat.

**Rule for myself:** before handing over a downloaded car, list its BLEND materials and make every non-glass one opaque (`opaque` in `rig.json`), and compare the steering wheel's side with the cockpit eye.

## 2026-11-27 — A crash right after `snap.sh` synced new code is a stale Arch build first, a bug second
`scripts/arch/snap.sh` copies the checkout with `rsync -a`, which keeps file times. A header edited on the Mac before the last Arch build arrives looking older than the objects built from the previous copy, so ninja does not rebuild them and the binary mixes two struct layouts. It crashed in `App::sync_hud` on a `std::string` assignment, nowhere near the change being tested.

**Rule for myself:** when Swish on Arch crashes after a sync, run `cmake --build build-debug --clean-first` in `~/swish-agent` (43 s) before reading the backtrace as a real bug.

## 2026-11-27 — When a part looks wrong, render each object alone before fixing the part
The Durango's steering wheel and dashboard looked like lumps. I fixed the materials, then built a new wheel, then fitted the owner's wheel, and a lump was still in front of it. Only then did I render `Body` by itself from inside the cabin: the generated shell had a complete second interior welded into it. Three fixes went into parts that were not the problem.

**Rule for myself:** when something in a car looks wrong, first list which objects have geometry in that spot and render the suspects one at a time (`render_view.py ... <name prefix>`). Fix a part only after it is shown to be the thing on screen.

## 2026-11-28 — "Math" features are the owner's, even when they look like gameplay plumbing
I put NPC traffic and police AI under Claude because they are not rendering. The owner corrected me: they are mostly math (car-following, lane-change decisions, pursuit steering, intercept prediction), and math is a learning goal.

**Rule for myself:** when splitting work, split by *what kind of thinking* the core needs, not by subsystem. Equations, controllers, solvers and sync go to the owner's workbook; spawn/despawn, assets, props, cameras, UI and docs go to `tasks/claude-todo.md`.


## 2026-12-06 — Make grilling choices selectable

The owner reiterated that grilling questions must be selectable and asked one at a time, without copying and pasting. Use the interactive question tool for each decision and avoid substituting a text-only list.


## 2026-12-06 — Daylight before night rain

The owner clarified that rainy daylight comes before rainy night, even though both are goals. Do not infer night-first scheduling from an interest in dramatic night rain; establish and verify daylight first.

## 2026-12-06 — Write the research for its reader

When the owner requests an Obsidian deep dive, give each idea a worked example and a build experiment. Use executable TikZJax and Mermaid blocks plus MathJax equations the vault can typeset.

- **Geometry Nodes fields are evaluated where they are used (2026-12-12, Rain lab ch 3).** A field wired into the
  Simulation Output after Set Position reads the *moved* Position, so a contact test ran one step ahead and froze the
  drop a frame early. Capture Attribute before Set Position. Test GN sims by stepping every frame in order
  (`frame_set` 1, 2, 3...), never by jumping, or the zone shows stale cache.

## 2026-12-12 — Blender's Distribute Points on Faces is not a Poisson process
- **Pattern:** a node that gives "random points at a density" was assumed to give Poisson counts. Measured over 2000 seeds: mean right, variance 0.5 instead of 11 (count only rounds per triangle).
- **Rule:** before teaching or relying on a random generator's distribution, measure mean *and* variance headless. For Poisson in GN, thin a dense layer with p = λΔt/N.

## 2026-12-12 — GN Random Value after Delete Geometry belongs to a different point
- **Pattern:** Set Point Radius placed after Delete Geometry read a Random Value field; deletion renumbered points, so radii were shuffled (slides off by 126 mm).
- **Rule:** use every index-keyed field (Random Value, Index) before any node that removes or reorders elements, or store it as a named attribute first. Test by following a stored ID across frames.

## 2026-12-12 — An exploding simulation: find the structural bug before shrinking the step
- **Pattern:** the SPH prototype gained energy even in a still pool, and smaller time steps did not help. The cause was viscosity divided by an extra density (1000× too weak), not the step size.
- **Rule:** if a smaller step does not cure an explosion, stop tuning. Cross-check with an independent implementation (here a numpy O(n²) version) and a still-pool test, then compare term by term.

## A layout benchmark that contradicts the theory: print the addresses first (2026-12-12)

- **What happened:** Rain lab chapter 8's SoA benchmark with six `std::vector`s ran twice as slowly as AoS. `restrict` did not help. I nearly wrote it up as "not pinned down".
- **Cause:** each 4 MB vector started on a fresh 16 KiB page, the same `0x404000` bytes apart, so all six streams hit the same cache sets. Resizing the vectors does not change that. Offsetting each start by 128 B does: 1.6 ms dropped to 0.34 ms.
- **Rule:** when a memory-layout result surprises you, print the start addresses and check their differences modulo the page size and the cache-set span before you blame the compiler. Test the fix by moving the start pointers, not by changing the sizes.

## Silent sync validation and passing tests do not prove a barrier is unneeded (2026-12-12)

- **What happened:** for Rain lab chapter 9, I removed the compute→compute barrier between dispatch steps. Sync validation (confirmed enabled) reported nothing and every GPU test still passed on the M3 Max.
- **Cause:** sync validation does not flag every hazard between dispatches that touch the same buffer, and Apple GPUs run back-to-back dispatches in a way that happens to hide the race. The spec still allows the steps to overlap.
- **Rule:** keep a barrier wherever the spec requires one, even when no tool shows a failure. Say on the page that "it worked" here is not proof. A real test of a missing barrier needs a GPU or driver that overlaps work.
