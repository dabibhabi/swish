# 19. Windshield: gating, ping-pong, blur, wiper film

> **Kind:** 🌧 rain (RN8) · **Effort:** 3-4 days (estimate) · **Needs:** 13 (roof map), 18 (depth and layouts) ·
> **Audit ids:** SH-09, SH-19, SH-26
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `WindshieldRainPass.cpp` at line 140 (`record`) and find the only early return
> - [ ] **Measure:** `WindshieldRain` GPU time at rain 0 and 1.0 from the cockpit camera; noon and midnight shots
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** gate the pass, true ping-pong, blur behind the film, wiper film, and the three audit fixes
> - [ ] **Done-check:** rain 0 with dry glass costs near zero, and beads still fade out when rain stops
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Water on the windshield does two things to the view. Each bead is a tiny magnifying glass that bends the street
behind it. The thin film between the beads is like a greasy thumbprint on a pair of glasses: it does not bend the
picture, it smears it, so every lamp grows a soft bloom. Swish draws the beads well. It does not draw the smear,
its wiper leaves the glass perfectly dry (no real blade does), and it pays the full price of the effect on a
sunny day when there is no water at all. This task fixes those three things and tidies how the "how wet is the
glass" picture is stored.

## Why it matters

In the cockpit the windshield covers the whole frame. Today the pass copies the whole HDR frame and redraws a
full-screen wetness picture **every frame at rain 0** (audit SH-09, perf item P3), then copies that picture again,
because the "ping-pong" in the comments is really update-then-copy. The wet view is sharp where it should bloom,
and the half second of smeared lamp light behind the blade is missing. Two shader bugs sit in the same files: an
off-screen wiper wipes the whole glass dry (SH-19), and seven `smoothstep` calls with reversed edges can give NaN
(SH-26).

**Background: why beads stick, then run.** A bead on glass tilted by $\alpha$ stays pinned while gravity along
the glass is smaller than the grip of its contact line (the Furmidge relation):

$$m g \sin\alpha \;\le\; k\,w\,\gamma\,(\cos\theta_R - \cos\theta_A)$$

with bead width $w$, surface tension $\gamma$, and contact angles $\theta_A$, $\theta_R$ at the downhill and
uphill edges. Mass grows as $w^3$ and grip only as $w$, so above about 5 mm across every bead runs (guide
chapter 7). Hence a static layer of small beads and sliding layers of large ones. Task 23 turns this into a rule.

**Licence note.** The drop pattern is adapted from the "Heartfelt" shader (the file header says so). Its licence
is reported as non-commercial share-alike; the page could not be opened to confirm
([research notes](../../docs/rain/research-notes.md)). Keep it while the project is private; rewrite it before
any commercial use.

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/WindshieldRainPass/WindshieldRainPass.cpp](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp) lines 140-154 | `record`: returns only if there are no windshield draws. Otherwise always runs the wetness update, the snapshot and the draw |
| same file, lines 177-208 | `step`: flow direction, `m_curIntensity`, `m_dt`, `m_advect`, the UBO. `screenAndRefr.z` is written as `0.0f` |
| same file, lines 210-267 | `record_wetness_update`: full-screen pass into `m_wetImages[1]` (214-246), then barriers and `vkCmdCopyImage` B to A (248-266, the copy is at 259) |
| same file, lines 269-289 | `record_scene_snapshot`: full copy of the HDR image into `m_refrImages[frame]` (the copy is at 282) |
| same file, lines 460-475 | Refraction images: one mip level, usage sampled + transfer-dst. The sampler asks for linear mip filtering but `maxLod` keeps its default 0 |
| same file, lines 487-527 | Wetness images (R16F, two of them), **one** framebuffer on image 1, a render pass that ends in `SHADER_READ_ONLY` |
| same file, lines 577-659 | Descriptors: the rain sets sample image 1 (624), the update set reads image 0 (650). Pool sized for `MAX_FRAMES_IN_FLIGHT + 1` sets |
| same file, lines 57, 112-113 | `kOffscreenSeg = Vec4(-10.f)` is written into both segments when a blade projects behind the camera (SH-19) |
| [WindshieldRainPass.h](../../src/renderer/WindshieldRainPass/WindshieldRainPass.h) lines 26-27, 120-128 | "z = max blur LOD (reserved)". The members comment says "ping-pong" |
| [shaders/windshield_wetness.frag](../../shaders/windshield_wetness.frag) lines 46-53, 61-75, 77-90 | `inTri` with no zero-area guard. `wiperClear`. `main`: gain `0.7`, evaporation `0.04`, then `w *= 1 - wiperClear` (clears to zero) |
| [shaders/windshield_rain.frag](../../shaders/windshield_rain.frag) lines 46-53, 113-126, 164 | `S` wraps `smoothstep` and is called with reversed edges; line 123 is overwritten at 126; trail weights applied twice at 164 (SH-26) |
| same file, lines 176-191, 196, 258-259, 299-300 | 9-tap `blurScene` ("no mips on sceneRefr"); the dry `discard`; the wetness gate; blur radius `0.0025` |
| [src/renderer/Passes/IRenderPass.h](../../src/renderer/Passes/IRenderPass.h) lines 49-51 | `FrameState::wetness` is the **road** wetness, not the glass |
| [src/utils/vulkan/Barrier.h](../../src/utils/vulkan/Barrier.h) lines 85-88, 154-155 | `SubresourceSpan` selects one mip; a transfer-to-transfer pair exists for blit chains |
| [tasks/perf-todo.md](../../tasks/perf-todo.md) line 143 | P3: the cost estimate and a sketch |

Audit status, checked against the shaders on 2026-11-26: SH-09, SH-19 and SH-26 are all still open.

## Measure first

1. Task 01's table: GPU time of the `WindshieldRain` pass at rain 0 and rain 1.0, cockpit camera.
2. `scripts/arch/snap.sh` from the cockpit camera: rain 0 and rain 1.0, noon and midnight, wipers off. Then
   rain 1.0 at midnight with wipers on Low, three shots a few frames apart.
3. The validation build of task 02, one minute at rain 1.0 with wipers on. Save the log.
4. By eye. SH-19: rain 1.0, wipers on, exterior camera for five seconds, then back: is the glass dry? SH-26: zoom
   into the midnight rain 1.0 shot and look for single black or white pixels along the trails.

Prediction: "At rain 0 the pass costs X ms and will cost about 0. At rain 1.0 the cost changes by Y because one
copy goes and a blit chain arrives."

## Your task

1. **Gate.** Skip the wetness update, the snapshot and the draw when it is not raining and the glass is dry.
   The drying-off animation must still play.
2. **True ping-pong.** Two wetness images that swap roles each frame. No `vkCmdCopyImage` between them.
3. **Blur behind the water.** Give the snapshot a mip chain. Sample a blurrier level where the film is thick,
   level 0 inside beads and trails.
4. **Wiper film and arc streaks.** The blade leaves a thin film that fades in about half a second, with faint
   streaks that follow the arc of the sweep. It must not clear to zero.
5. **Audit.** Fix SH-19. Fix the undefined behaviour and the NaN in SH-26; decide about its three look changes.
6. Rain must reach the glass only under open sky: multiply the gain by task 13's sky-open value at the car.

## Done when

- [ ] **Gate:** rain 0, dry glass: `WindshieldRain` GPU time is near zero and rain 0 looks the same as before.
      Going from rain 1.0 to 0, beads still fade over the same time, then the pass stops
- [ ] **Ping-pong:** `grep -n vkCmdCopyImage src/renderer/WindshieldRainPass/WindshieldRainPass.cpp` shows one
      hit (the HDR snapshot), and the wet picture does not flicker or lag by a frame
- [ ] **Blur:** midnight, rain 1.0, wipers off: lamps bloom softly through the film; inside a bead the view is sharp
- [ ] **Film:** wipers on Low at midnight: a smear with arc-shaped streaks follows the blade and is gone in
      about half a second. Wiping at rain 0 on dry glass leaves nothing
- [ ] **SH-19:** exterior camera with wipers on, then back to the cockpit: the glass is still wet
- [ ] **SH-26:** no speckle pixels; the rain 1.0 look is unchanged unless you chose to fix the trail weights
- [ ] In the tunnel the glass stops collecting drops (task 13). Validation log: nothing new, also after a resize
- [ ] `tests/golden/release_spv.sha256` changes for `windshield_rain.frag.spv` and `windshield_wetness.frag.spv`.
      Intended: record it in the changelog. Do not regenerate goldens just to pass

## Think about it first

1. The wetness map lives on the GPU. How can the CPU know it is all zero without reading it back? Hint: what is
   the largest value any texel can have after one update, given the largest value before it?
2. The update reads last frame's picture and writes this frame's. With two images and no copy, how many
   framebuffers and how many descriptor sets do you need? Which of them depend on the frame-in-flight index?
3. A blurred copy of the scene is drawn over the sharp scene with alpha 0.03. How much blur do you see?
4. A streak left by a blade is an arc. Which single number, known at the moment the blade passes over a pixel,
   is constant along that arc?
5. `smoothstep(1.0, b, t)` with `b < 1`: what does the GLSL specification promise? What do most drivers return?

> [!question] Interview nugget: Google
> "You skip GPU work when a texture is all zero, without reading it back. Prove your CPU bound can over-estimate but never under-estimate." You can defend that invariant only if you derived it from the shader's own update rule.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> #### 1. Gate
>
> `record` 140-154. The map's rates: `windshield_wetness.frag` 83-84. The blade this pass also draws: `.cpp` line 133.
>
> #### 2. Ping-pong
>
> `record_wetness_update` 210-267, `createWetnessResources` 487-527, the descriptors 577-659, `recreate` 332-343.
>
> #### 3. Blur
>
> `createRefractionResources` 460-475, `record_scene_snapshot` 269-289. `gpu::deviceLocalImage` (last parameter,
> `GpuResource.h` line 141), `image_view2d_info` (`ImageView.h` line 31), `SamplerDesc::maxLod` (`Samplers.h`
> line 38), `SubresourceSpan` (`Barrier.h` line 85). Shader: `blurScene` 176-191, its call at 300, the alpha at 282.
>
> #### 4. Wiper film
>
> `windshield_wetness.frag` 61-75 and 86-87. The spare `band.zw` in `WetnessPush` (`.cpp` line 44). Audit text:
> [SH-19, SH-26, SH-09](../../docs/audit/shaders-lighting-and-weather/README.md). Guide chapter 7.

> [!hint]- Hint 2: the approach
>
> Audit fixes first, so old bugs do not confuse later screenshots. Then one sub-task at a time, in this order.
>
> #### 1. Gate
>
> Keep one float on the CPU: an upper bound on the wettest texel. Each recorded update, apply the shader's own
> gain and evaporation to it. Advection blends old texels and the wiper only removes water, so neither can lift a
> texel above the bound. Bound 0 and rain 0: return early. Do not skip while the screen-space blade is drawn.
>
> #### 2. Ping-pong
>
> Keep an index. Each update reads that image, writes the other, then flips the index. One framebuffer and one
> update set per image; rain sets for both images. The picture must match the one before this change.
>
> #### 3. Blur
>
> Give the snapshot mip levels and a view that covers them. After the level 0 copy, blit each level into the next.
> In the shader pick the level from the film thickness, and raise the alpha there.
>
> #### 4. Wiper film
>
> Add a second channel to the wetness map. The blade clears the bead channel as before, and sets the film channel
> to a small value where it passed over water, scaled by a streak pattern that depends only on the position along
> the blade. The film decays by a factor per frame.

> [!hint]- Hint 3: a snippet for the hard part
>
> One short piece per sub-task. The bound in part 1 is where most people get stuck.
>
> #### 1. Gate
>
> ```cpp
> // record(), after the "no windshield draws" return (audit SH-09, perf P3).
> if (m_curIntensity <= 0.0f && m_wetBound <= 0.0f && m_filmBound < kFilmEps && !m_sdfBlade) return;
>
> // End of record_wetness_update(): upper bound on the wettest texel, the same two terms as the shader's main().
> // Advanced only when the update is recorded, so bound and map cannot drift apart.
> m_wetBound  = std::clamp(m_wetBound + (m_curIntensity * kWetGain - kWetEvap) * m_dt, 0.0f, 1.0f);
> m_filmBound = m_wiperOn ? m_film : m_filmBound * m_filmDecay;
> ```
>
> #### 2. Ping-pong
>
> ```cpp
> const uint32_t src = m_wetCur, dst = m_wetCur ^ 1u;   // read src, write dst, no copy
> bi.framebuffer = m_wetFramebuffers[dst];
> vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_wetPipeLayout, 0, 1, &m_wetDescSets[src], 0, nullptr);
> // ... draw and end the pass as today; delete lines 248-266 ...
> m_wetCur = dst;  // the drop draw later this frame binds m_descSets[m_wetCur][frameIndex]
> ```
>
> #### 3. Blur
>
> ```glsl
> float thick     = clamp(smoothstep(0.12, 0.60, wmap) * (1.0 - clarity) * 0.5 + film * 8.0, 0.0, 1.0);
> vec3  refracted = textureLod(sceneRefr, baseUV, rain.screenAndRefr.z * thick).rgb;   // z = max LOD
> alpha           = max(alpha, thick * 0.6);              // a blur drawn at alpha 0.03 cannot be seen
> ```
>
> #### 4. Wiper film
>
> ```glsl
> // t = position along the blade as it passes over this pixel: constant along the wiped arc.
> float streak = mix(0.35, 1.0, hash1(floor(t * 90.0)));
> film = max(film * decay, clear * filmAmount * streak * smoothstep(0.0, 0.1, w));   // only where there was water
> ```

> [!question] Interview nugget: AMD
> "You build a mip chain with blits. Which layout does each level pass through, and why is there a barrier between every pair of levels?" Writing the loop yourself is what shows that each blit reads the previous one's output.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. The Hint 3 snippets are part of this solution; below is the rest. New names (`m_wetBound`,
> `m_wetCur`, ...) are mine. Check `SubresourceSpan`'s field order in `Barrier.h` before using designated initialisers.
>
> #### 1. Gate
>
> - `kWetGain = 0.7` and `kWetEvap = 0.04` are literals in the shader. Move them to task 04's shared header.
> - The bound ignores the wiper, so the pass may run a little too long, never too short. Drying still takes
>   $1/0.04 = 25$ s. `FrameState::wetness` is the road, which stays wet for minutes: the wrong gate.
> - The default car's blade is drawn by this pass, hence `!m_sdfBlade`. `recreate` clears both images, so reset
>   `m_wetBound`, `m_filmBound` and `m_wetCur` there.
>
> #### 2. Ping-pong
>
> - Members: `std::array<VkFramebuffer, 2> m_wetFramebuffers`, `std::array<VkDescriptorSet, 2> m_wetDescSets`,
>   `std::array<std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT>, 2> m_descSets`, `uint32_t m_wetCur = 0`.
> - Pool: `vkx::make_pool(device, {.maxSets = 2 * MAX_FRAMES_IN_FLIGHT + 2, .combinedImageSamplers =
>   4 * MAX_FRAMES_IN_FLIGHT + 2, .uniformBuffers = 2 * MAX_FRAMES_IN_FLIGHT})`.
> - `m_wetDescSets[i]` reads `m_wetViews[i]`. `m_descSets[i][f]` is today's rain set with binding 2 = `m_wetViews[i]`.
> - Why not "frame parity": the gate skips frames, so image index and frame index drift apart.
> - The render pass needs no change: it loads with `DONT_CARE` and already orders a shader read before the colour
>   write. One pair for all frames in flight is safe because the queue runs in submission order (task 09).
>
> #### 3. Blur
>
> ```cpp
> // createRefractionResources: 6 levels = down to 1/32 of the render size.
> static constexpr uint32_t kRefrMips = 6;
> m_refrImages[i] = gpu::deviceLocalImage(m_allocator, extent.width, extent.height, m_refrFormat, VK_IMAGE_TILING_OPTIMAL,
>     VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, kRefrMips);
> auto vi = vkx::image_view2d_info(m_refrImages[i].handle(), m_refrFormat);
> vi.subresourceRange.levelCount = kRefrMips;            // make_image_view2d makes a one-mip view
> VK_CHECK(vkCreateImageView(device, &vi, nullptr, &m_refrViews[i]));
> m_refrSampler = vkx::make_sampler(device, {.mipmap = VK_SAMPLER_MIPMAP_MODE_LINEAR, .maxLod = float(kRefrMips - 1)});
>
> // record_scene_snapshot: after the level 0 copy, in place of the DST -> SHADER_READ barrier at line 285.
> const VkImage img = m_refrImages[frameIndex].handle();
> int32_t w = int32_t(extent.width), h = int32_t(extent.height);
> for (uint32_t i = 1; i < kRefrMips; ++i) {
>     vkx::image_barrier<VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL>(
>         cmd, img, VK_IMAGE_ASPECT_COLOR_BIT, {.baseMip = i - 1});
>     vkx::image_barrier<VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL>(
>         cmd, img, VK_IMAGE_ASPECT_COLOR_BIT, {.baseMip = i});
>     VkImageBlit b{};
>     b.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, i - 1, 0, 1};
>     b.srcOffsets[1]  = {w, h, 1};
>     w = std::max(w / 2, 1); h = std::max(h / 2, 1);
>     b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, i, 0, 1};
>     b.dstOffsets[1]  = {w, h, 1};
>     vkCmdBlitImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b,
>                    VK_FILTER_LINEAR);
> }
> // Then to SHADER_READ_ONLY: levels 0..kRefrMips-2 from TRANSFER_SRC ({.baseMip = 0, .levelCount = kRefrMips - 1}),
> // the last level from TRANSFER_DST ({.baseMip = kRefrMips - 1}).
> ```
>
> The existing `UNDEFINED -> TRANSFER_DST` barrier at line 275 covers level 0 only, as the loop expects. If a
> layout pair is missing, `image_barrier` refuses to compile: add the pair in `Barrier.h`, not a raw barrier here.
> In `step`, write the tunable into the reserved slot `ubo.screenAndRefr.z`. In the shader read
> `texture(wetMap, screenUV).rg` (r = beads, g = film), delete `blurScene`, and use the Hint 3 lines. Why mips: a
> 9-tap blur of radius 0.0025 spans about 5 pixels; a lamp bloom needs tens, which is level 3 or 4 for one read.
> Why higher alpha does not bring back the "milky veil": the colour drawn is the scene itself, blurred in HDR.
>
> #### 4. Wiper film
>
> `m_wetFormat` becomes `VK_FORMAT_R16G16_SFLOAT` (the BRDF LUT in `IBLManager.h` already uses it). Push
> `pc.band.z = tune.wsFilm` and `pc.band.w = std::exp(-m_dt / tune.wsFilmTau)`; the block stays 112 bytes.
>
> ```glsl
> layout(location = 0) out vec2 outWet;                       // r = bead wetness, g = wiper film
> float hash1(float x) { return fract(sin(x * 127.1) * 43758.5453); }
>
> // wiperClear now returns vec2(clear, t): inside the loop compute
> //   t = clamp(dot(q - a1, b1 - a1) / max(dot(b1 - a1, b1 - a1), 1e-8), 0.0, 1.0)   (position along the blade)
> // and keep the pair with the largest clear.
>
> void main() {
>     vec2  prev = texture(prevWet, fragUV - p.flow * p.advect).rg;
>     float w    = prev.r + p.intensity * p.dt * WS_WET_GAIN - p.dt * WS_WET_EVAP;   // task 04's shared constants
>     float film = prev.g * p.band.w;
>     if (p.wiperOn > 0.5) {
>         vec2 c = wiperClear(fragUV);
>         film   = max(film, c.x * p.band.z * mix(0.35, 1.0, hash1(floor(c.y * 90.0))) * smoothstep(0.0, 0.1, w));
>         w     *= 1.0 - c.x;
>     }
>     outWet = vec2(clamp(w, 0.0, 1.0), clamp(film, 0.0, 1.0));
> }
> ```
>
> Why a second channel: beads are gated on the wet channel and rain refills it at 0.7 per second, so a small
> leftover there is gone in a tenth of a second and never reads as a smear. Task item 6: multiply the gain by
> task 13's sky-open value; that needs one more float, so grow the block by a `vec4` (128 bytes) and update the
> `static_assert`. New lines in `src/debug/Tunables.def`, then `docs/rain/tuning-notes.md`: `wsBlurMaxLod` (4, 0-5),
> `wsFilm` (0.08, 0-0.3), `wsFilmTau` (0.6 s, 0.1-2).
>
> #### Audit
>
> - **SH-19.** First line of `inTri`: `if (abs(cross2(b - a, c - a)) < 1.0e-10) return 0.0;`. On the CPU, do not
>   count a blade whose projection failed.
> - **SH-26, safe part.** Replace `S` with the audit's clamped Hermite step that accepts edges in either order.
>   Most drivers already treat reversed edges this way, so the picture should not change. That is your check.
> - **SH-26, look changes.** Line 126 overwrites 123, line 164 squares the trail weights, and the sun glint dots
>   a UV-space normal with a world vector. Fix one at a time with a screenshot each, or leave them and say why.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Gate on a CPU upper bound (Solution) | No readback, a few lines | Two constants must match the shader | Now |
| Ping-pong with two set variants (Solution) | No copy; shader unchanged | Twice the descriptor sets | Now |
| Mip chain by blit, full size (Solution) | Sharp inside beads, wide blur for one read | About a third more texels per wet frame | Now; measure it |
| Snapshot by blit at half size, then mips | Cheaper than today's copy at 2x SSAA | Softer view inside beads | If rain 1.0 is over budget |
| Film in a second channel (Solution) | Own decay; does not spawn beads | Format change, two more bytes per texel | Now |

The Solution takes the cheapest option that gives each visible result and keeps the four sub-tasks independent,
so you can stop after any of them. It unblocks task 23 (side glass reuses the pass) and task 29 (a `sprayHit`
term next to the rain gain).

## Pattern in play

**Ping-pong buffers**: two images that swap the roles "last frame" and "this frame". The TAA history already
works this way (`TaaPass.h` line 107). **Conservative bound**: decide on the CPU from a number that can only
over-estimate, instead of asking the GPU; culling by `DrawCall::boundsRadius` is the same idea. And
**measure, then change**: the gate is worth nothing unless the task 01 table shows it.

## Pitfalls

- Advancing the bound in `update`, not where the pass is recorded: an exterior camera then dries the bound
  while the map stays wet.
- A view with `levelCount = 1`, or a sampler with `maxLod = 0`: `textureLod` clamps to level 0, with no error.
- Blurring without raising alpha: correct and invisible.
- Depositing film wherever the blade passes: wiping a dry windshield at rain 0 then smears it.
- Writing `smoothstep(hi, lo, x)` in new code. Write `1.0 - smoothstep(lo, hi, x)`.

## Resources

- **Fundamentals (read before any summary):** [vkCmdBlitImage](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBlitImage.html), [Synchronization Examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples), [GLSL 4.60 specification](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf) (`smoothstep`)
- Rain guide, chapter 7 "Water on glass": [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf);
  source [tex/s7.tex](../../docs/rain/guide/tex/s7.tex). Also [guide README](../../docs/rain/guide/README.md), sections 5-6.
- Audit [SH-09, SH-19, SH-26](../../docs/audit/shaders-lighting-and-weather/README.md); perf item P3 in
  [tasks/perf-todo.md](../../tasks/perf-todo.md).
- Stern, Tadmor, Miron, Vinod, [Furmidge Equation Revisited](https://pmc.ncbi.nlm.nih.gov/articles/PMC12080332/), Langmuir 2025.
- greentec, [Shadertoy - Rain drops](https://greentec.github.io/rain-drops-en) (mip bias for fogged glass).
- Vulkan specification, `vkCmdBlitImage` and image layouts: <https://docs.vulkan.org/spec/latest/index.html>.
  Khronos Vulkan-Docs wiki, "Synchronization Examples".
- Today's wiring: [docs/rain/README.md](../../docs/rain/README.md). Goldens: [tests/golden/README.md](../../tests/golden/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)
