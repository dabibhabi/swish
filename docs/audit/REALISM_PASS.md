---
verified: 2026-11-26
owner: docs-scribe
tags: [audit, realism, story]
---

# The realism pass (2026-11-26): what was done, how, and why

[← Master audit index](README.md) · Per-fix detail: [fixes/README.md](fixes/README.md) (20 fixes, before/after shots) ·
Findings: [visual-realism](visual-realism/README.md) · Backlog: [Future visual issues](Future%20visual%20issues.md) ·
What next: [nice-to-have ideas](../nice-to-have/README.md)

This page is the story of one day's work: how three bug reports turned into a 20-fix realism pass that also changed what the release build is. Each part has three layers:
- **In plain words:** for anyone.
- **Deep dive:** the reasoning and maths, with links to the full write-ups.
- **Your choices:** decisions still open to you, with a recommendation.

---

## 1. The starting point

**In plain words.** You reported three visual bugs, with screenshots and Street View references:
- **B1:** grass inside the Midtown Tunnel.
- **B2:** lights that didn't move with the car, and choppy turning.
- **B3:** the LIE's shape through Long Island City was wrong.

I was asked to test everything on the Arch Linux box, find more problems, and make the game look more realistic. Twelve screenshots on Linux reproduced B1 and showed about ten more problems. The grilling sessions then turned all of that into four batches, worked in the order you chose:

```mermaid
graph LR
  B1[Batch 1: broken things] --> B2[Batch 2: world content] --> B3[Batch 3: the car] --> B4[Batch 4: release gets it all]
```

**Deep dive.** Your grilling answers set the rules for everything after:
- Promote debug features to release one at a time, each as an intended change.
- Quality over frame rate.
- Release starts on the procedural sky at golden hour.
- Physical fixes over fake ones (physical bounce light, not a shadow floor).
- 4000 K LED street lamps.
- Glossy showroom paint.
- Procedural city blocks, and real tree meshes with LOD.
- Facades get both a shader window grid and textures.

They are recorded in [tasks/todo.md](../../tasks/todo.md).

---

## 2. How the work was done (the method)

**In plain words.** Every change followed the same loop:
1. Take a screenshot of the problem at an exact spot and time of day.
2. Find the cause in the code.
3. Make the smallest fix.
4. Build and run all tests on the Linux machine.
5. Take the same screenshot again and compare.

Big pieces went to specialist agents one at a time: world, materials, shadows, debug UI. I checked each one's result myself before moving on.

**Deep dive.**
- **One test machine.** All builds, `ctest` runs and game runs happened on the Arch box (RTX 3060) through `scripts/arch/snap.sh`, never on the Mac. Release screenshots were added along the way (`BIN=build/swish`).
- **Repeatable shots.** Every comparison is at a fixed `SWISH_SPAWN=road,s,dir,lane`, `SWISH_CAMERA` and `SWISH_TOD`, so a "before" and an "after" differ only by the change.
- **Experiments for diagnosis.** When a fix didn't work, a separate agent experimented in an isolated copy (`~/swish-diag`), on its own headless display. It wrote individual terms (shadow visibility, cascade, material, normals, specular) to the screen as debug colours. Nothing was guessed twice.
- **Tests stayed green throughout.** Debug went from 565 to 571 tests and release from 539 to 545; the new tests are a no-buildings-on-roads check, a clear-sky illuminance check against the IES formula, and pass-order pins.

### The most important lesson: three wrong guesses

Three causes came from reading the code. When tested, all three were wrong.

| Symptom | First guess (from reading code) | Real cause (from experiment) |
|---|---|---|
| Hard black block on the road at dawn | The shadow map's near cascade shadows itself | The **contrast grade** set every pixel under 5.4 % brightness to black. Dark asphalt fell under that line and concrete didn't. |
| Navy bridge slopes | The lower half of the sky is blue | The **same contrast grade**: it removed the brightness and kept the colour tint, which was the blue of the sky. |
| Magenta dusk | Multiple scattering is missing from the sky model | **Ozone absorbed the wrong colour.** The coefficients were for 680/550/440 nm; the sRGB primaries sit near 612/549/465 nm. |

**Why this matters to you:**
- The first guesses were plausible and well argued. They were reverted the moment the screenshot didn't change.
- The contrast bug sat in the final step of every frame since the grade was written. It hid behind other features, because it only bites below 5 % brightness, exactly where shadows, dawn and dusk live.
- One line of maths explains both artifacts:
  $$Y' = (Y - 0.5)\,c + 0.5 = 0 \quad\text{for}\quad Y < 0.5 - \frac{0.5}{c} = 0.054 \;(c = 1.12)$$
- Rule kept for later work (also in `tasks/lessons.md` style): **if a fix doesn't change the screenshot, the cause is wrong, so revert it**. Don't stack a second guess on top.

---

## 3. What changed, by batch

### Batch 1: things that looked broken (fixes 1-11)

**In plain words.**
- The tunnel lost its grass slab.
- Lamps now glow and lean with the car.
- Night lamps are small white points instead of orange balls.
- The road stays sharp toward the horizon.
- Dusk is blue, not purple.
- Shadows have detail, and turning is smooth.
- The LIE climbs onto a viaduct through Long Island City.

**Deep dive.** One cause per symptom, each fixed where it starts:

| Fix | Cause | Change |
|---|---|---|
| 1 | Frame pacing: a 60 fps sleep against a 144 Hz monitor | Vsync paces the loop |
| 2 | The body lean matrix was missing on glass, lamps, beams and wipers | One virtual `get_body_model_matrix()` |
| 3 | Lamps were drawn as glass, which has no glow input | Lamp parts go to the G-buffer, tinted red |
| 4 | Tunnel stations were skipped when building the ground | The tunnel pins the ground above its roof |
| 5 | The bloom extract had no brightness cap | Per-pixel cap, with a slider |
| 6 | Release had no mipmaps; no build had anisotropic filtering | Linear-light mips, 16× anisotropic |
| 7 | 2100 K sodium lamps | 4000 K LED |
| 8 | Screen-space reflections ran on the car paint in debug | Gated to wet surfaces |
| 9 | Ozone coefficients for the wrong wavelengths | Chappuis band at the sRGB primaries |
| 10 | Contrast grade in linear light | Pivot in display space; colour scaled with brightness |
| 11 | The LIE height came only from ground data | Viaduct and level-cut profile rows |

### Batch 2: an empty world becomes a city (fixes 12-15)

**In plain words.**
- **The viaduct and the cut:** the LIE viaduct got piers and parapets, and the cut got its concrete walls. The cut now matches your Street View photo.
- **Facades:** glass towers got window grids that light up at night, and brick and concrete buildings got photo textures.
- **City blocks:** Long Island City, Sunnyside, Woodside and Maspeth are filled with generated city blocks.
- **Trees:** flat cardboard trees became 3D trees up close.

**Deep dive.**
- **Window grid.** It lives in world space, so floors line up around corners. It is filtered over each pixel's footprint, so it never shimmers at a distance:
  $$B = \frac{F(x+\Delta/2) - F(x-\Delta/2)}{\Delta}$$
  This is the integral of the frame pattern over the pixel, and it settles to the frame's share of the wall once a window is smaller than a pixel.
- **City blocks.** They are seeded by position, chunked and culled like the rest of the corridor, kept off roads by the existing keep-out bands, and set by `config/city.toml`. A unit test checks that no building overlaps a road.
- **Trees.** CC0 Quaternius models, decimated in Blender on the Arch box. Real meshes are used within a set range and cards beyond, set by `config/trees.toml`.

### Batch 3: the car (fixes 16-18)

**In plain words.**
- The car stopped looking like grey clay. It now has metallic paint under a full clear coat.
- Its shadow has a smooth edge, and it looks parked on the road, not floating.
- Noon shadows show the asphalt instead of pure black.
- Brake lights no longer paint the road red.

**Deep dive.** All three were measured on screen before anything changed:
- **The paint was mostly matte.** It was 31 % metal over mid-grey, so about two thirds of the light was diffuse, and the clear coat was set to 0.35.
- **The shadow edge drew the shadow map's pixel grid.** Each of the 16 samples was a plain yes/no; each now blends its 4 nearest shadow pixels. The darkening under the car is now an exact calculation from the car's box shape instead of 8 fixed test rays.
- **The sky gave half the light a real clear sky gives.** A new test checks it against the IES clear-sky formula:
  $$E_{kh} = 0.8 + 15.5\sqrt{\sin\theta_s}\ \text{klx}$$
- **The brake lamp cone was too wide.** It is now 15° instead of 70°, per the lamp regulations. The lamp brightness itself was already within them.

### Batch 4: release becomes the real game (fixes 19-20)

**In plain words.** `make run` used to show a cheaper version of the game: a photo sky whose sun didn't match the shadows, dark lamps, and a bare road. Now it shows everything debug shows, except the tuning panels and the HUD. It starts in the Midtown Tunnel, like debug.

**Deep dive.**
- **One code path, not two.** Gates were removed rather than features duplicated.
- **Release passes.** It runs 19 passes now: SSAO, Velocity, TAA and the bloom pyramid were added.
- **TAA.** It is on by default in both builds. It was checked by driving at about 115 km/h and comparing stills, with no ghosting found.
- **Cost:** release went from 49 % to 92–100 % GPU on an RTX 3060. That is your "quality over fps" choice made visible.

---

## 4. Your choices (open decisions)

| # | Decision | Options | My recommendation |
|---|---|---|---|
| 1 | Frame rate vs fan noise | (a) vsync, as now: smooth, but the GPU runs 2.4× the frames on 144 Hz; (b) cap at a whole fraction of the refresh rate (72 on 144 Hz, 60 on 120 Hz) | **(b)**: as smooth as (a), but the GPU renders half the frames |
| 2 | HUD and minimap in release | (a) keep them debug-only; (b) ship them; (c) ship a minimal speed + exit HUD | **(c)**: a release with no speedometer feels unfinished |
| 3 | Tree style | (a) keep the stylized CC0 trees; (b) photoscanned CC0 trees (Poly Haven), same pipeline | **(b)**: the car and road are photoreal now, so the trees stand out |
| 4 | Golden-hour glare in the cockpit (`FV-35`) | (a) leave it, since it is real-ish; (b) tame the windshield sun reflection, god-rays and bloom stacking | **(b)**: keep the veil but restore dash contrast |
| 5 | Brake-light core clipping to white at night | (a) leave it; (b) tone-map emissives separately | **(a)** for now: real cameras clip too |
| 6 | Mac goldens | Refresh on the Mac (`SWISH_UPDATE_GOLDENS=1` + the `shasum` line) as an intended change | Do it before the next release-sensitive refactor |
| 7 | The 38 `FV-*` backlog items | Fix them by theme: tooling (`FV-10`, `-11`, `-15`), night (`FV-01`, `-17`), ground (`FV-04`, `-16`), presentation | Start with tooling: repeatable shots make every later fix cheaper |

And beyond fixes, the [nice-to-have ideas](../nice-to-have/README.md) folder covers what Swish could become: NPC traffic with personalities, NFS-style police pursuits, a GTA-style open world, damage, and presentation.

---

## 5. How to check it yourself

```bash
make run
```

Release starts in the Midtown Tunnel at golden hour. Press `T` to cycle the time of day.

```bash
scripts/arch/snap.sh /tmp/shot.png MON=SWISHSHOT SWISH_SPAWN=lie,12000,1,1.5 SWISH_CAMERA=chase SWISH_TOD=5
```

The second command takes any screenshot on Arch. Add `BIN=build/swish` for the release build.
