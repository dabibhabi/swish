# 10. Rain glow and headlight cones

> **Kind:** 🌧 rain (RN4) · **Effort:** 1-2 days (estimate) · **Needs:** 07 (lit streaks), 09 (images shared across frames) ·
> **Audit ids:** [VK-03](../../docs/audit/vulkan-and-gpu/README.md) (the pass you edit; fixed in task 09),
> [SH-12, SH-32](../../docs/audit/shaders-lighting-and-weather/README.md) (related: the god-rays pass)
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `BloomPyramidPass.cpp` at line 125 and find where the three wide levels are blended in, and with what alpha
> - [ ] **Measure:** midnight shots at rain 0 and 1.0, plus the same in the bloom-mask lab view (`labViewMode = 2`)
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** far lamps get a halo that grows with distance through rain, and the headlights show faint cones
> - [ ] **Done-check:** at midnight, rain 1.0, far lamps have halos while the nearest lamp stays as crisp as at rain 0
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

In clear air a far street lamp is a sharp dot. In rain it wears a soft halo, and the dot in the middle is
dimmer. The wet air knocks part of the light sideways on its way to you. The further the lamp, the more air
in between, the bigger the halo. A lamp right next to you has almost none.

It is like a candle seen through a steamed-up bathroom window, and then through a patch you wiped clear: same
candle, no halo. The second half of the task is the beam itself. Headlights in rain show as two pale cones,
because the air inside the beam is lit and the air outside is not.

## Why it matters

Task 05 made the night dark and task 07 lit the streaks near the car. Beyond about 30 m rain is no longer
streaks, it is a change in the air, and today that air does nothing to lights. Far lamps are as crisp in a
downpour as on a dry night, and the headlights light the road without lighting anything on the way there.
Halos and beams give a rainy night its depth. This is the air half of gap 2 in the rain guide.

## What exists today

| File | What is there now |
|---|---|
| [composite.frag:14-32, 103, 119](../../shaders/composite.frag) | One bloom tap, `hdr += bloom * params.bloom_intensity`. The composite sees **one** bloom image, already mixed. No depth input, and no near or far plane in its push block |
| [PassInputs.h:46-52, 62](../../src/renderer/Passes/PassInputs.h) | `kCompositeInputs`: HDR, bloom, AO, SSR, god-rays. No depth. Line 62: the lighting pass samples `Img::HdrDepth` in `DEPTH_STENCIL_READ_ONLY_OPTIMAL`; the forward passes keep it so ([ForwardPass.h:28-34](../../src/renderer/Passes/ForwardPass.h)) |
| [BloomPyramidPass.cpp:33-36](../../src/renderer/Passes/BloomPyramidPass.cpp) | Three wide levels (1/8, 1/16, 1/32) and their fixed blend weights `{0.5, 0.4, 0.3}` |
| [BloomPyramidPass.cpp:125-134](../../src/renderer/Passes/BloomPyramidPass.cpp) | **Where the wide levels are mixed in**: three alpha-blended draws over `Img::BloomBlurV` |
| [BloomPyramidPass.cpp:59-69](../../src/renderer/Passes/BloomPyramidPass.cpp) | One sampler, a one-sampler set layout, a pipeline layout with the `PostProcessParams` push range. The sets are not per frame |
| [bloom_combine.frag:11-24](../../shaders/bloom_combine.frag) | `outColor = vec4(texture(inputTex, fragUV).rgb, params.intensity)`: the level's weight is the output alpha |
| [Camera.cpp:152-157](../../src/scene/Camera/Camera.cpp), [Camera.h:58-59, 99-100](../../src/scene/Camera/Camera.h) | Reverse-Z (`glm::perspective` with far and near swapped). Near 10 WU, far 4 300 000 WU. `get_near()`, `get_far()` |
| [lighting.frag:756-763, 835-836](../../shaders/lighting.frag) | An existing "rainy glow": a halo term on **wet surfaces** near a lamp. It is tied to the road, not to the air |
| [godrays.frag:38-63](../../shaders/godrays.frag), [PassList.def:19-32](../../src/renderer/Passes/PassList.def) | God-rays march toward the **sun** only, 48 taps, no local lights. Frame order: GodRays, (DoF), SpraySim, Rain, SprayDraw, Glass, WindshieldRain, Taa, HdrFinalize, the bloom passes, Composite |
| [RainSystem.cpp:449-465](../../src/renderer/RainSystem/RainSystem.cpp) | The splash pipeline: a second additive draw inside the rain render pass, no vertex buffers, layout `{cameraSetLayout}` plus a push block. Debug only |
| [CarLights.h:50-56](../../src/scene/Entity/CarLights.h) | Headlight: about 382 cd, range 60 m, outer half-angle 28 degrees. `headCutoff` is **false** by default |
| Earlier tasks | `rainAirSigma` (task 05, per metre, in `DebugParams`); the `fwd` block and `scatter.glsl` (tasks 06, 07) |

## Measure first

1. Midnight, rain 1.0 and rain 0, chase camera, on a straight with lamps both near and far in frame.
2. The same shots in the lab view "bloom mask" (`labViewMode = 2`, `composite.frag:126-130`): only what bloom adds.
3. From task 01: BloomPyramid and Rain pass times at rain 1.0. A validation log from the task 02 build.

Prediction to write down: "A lamp 200 m away will get a halo several times wider than a lamp 10 m away. The
near lamp will look the same as at rain 0. Two pale cones will leave the headlights and fade within 20 m."

## Your task

Part (a), glow:

1. Find where the wide bloom levels are really mixed. It is not `composite.frag`.
2. Make each wide level's weight depend on $1 - e^{-\sigma_e d}$, where $d$ is the view distance of the pixel
   and $\sigma_e$ the rain extinction from task 05. At $\sigma_e = 0$ the weights must be exactly today's.
3. Get scene depth to that shader and turn it into a distance. Add one tunable for the strength.

Part (b), beams:

4. Draw one additive cone per narrow spot light in the forward light list, with a falloff shader. No march.
5. Its brightness must come from the light's candela, the air's $\sigma$, the phase function of task 07 and
   the pre-exposure, with one gain on top. Debug build first, behind `SWISH_DEBUG_UI`, with a switch.

## Done when

- [ ] Midnight, rain 1.0: far lamps have clear halos, the nearest lamp is as crisp as at rain 0, even with the
      glow strength forced to its maximum (then revert). Screenshot and bloom-mask screenshot saved.
- [ ] Midnight, rain 1.0, chase camera: two faint cones in front of the car. They vanish at rain 0.
- [ ] Noon, rain 1.0: no visible change. Rain 0 at noon and midnight looks the same as before.
- [ ] BloomPyramid GPU time within 0.1 ms of the baseline; Rain pass within noise. Validation build: no new
      messages, in particular none about the layout of the depth image.
- [ ] `release_spv.sha256` fails for `bloom_combine.frag.spv` only (intended; say so in the changelog). The
      cone shaders are new debug-only files: check [tests/golden/README.md](../../tests/golden/README.md)
      for whether the list needs new lines. Do not regenerate goldens for any other reason. `make test` passes.

## Think about it first

1. The composite adds one bloom image. Where do the 1/8, 1/16 and 1/32 levels join it, and with what kind of
   blend? What does that blend do to the total bloom energy when you raise one weight?
2. Whose distance should decide the halo: the lamp's, or that of the pixel the halo falls on? Which of the two
   can a full-screen shader look up?
3. A cone mesh is a surface, a beam is a volume. What must the brightness of one surface pixel stand for? Why
   should it fade to zero at the cone's outline?
4. From the chase camera, what is the angle between the beam's travel direction and your view ray? Which
   phase value from task 07 applies, and how bright should your own beams be?

> [!question] Interview nugget: Two Sigma, D. E. Shaw
> "Derive the fraction of light lost over distance $d$ from $dI/dx = -\sigma I$. Which assumption breaks first in heavy rain?" A whiteboard derivation needs you to have done it once by hand, not read it.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `BloomPyramidPass.cpp`: `kWeights` (36), `init` (59-69), `record` (125-134), `build` (the `write` lambda);
>   `bloom_combine.frag`. `Img::HdrDepth` in `kGBufferInputs`. `Camera::get_near()`, `get_far()`, `Camera.cpp:152`.
> - `vkx::make_sampler` and `SamplerDesc::filter` in [Samplers.h](../../src/utils/vulkan/Samplers.h);
>   `vkx::write_sampler` in [Descriptors.h:148](../../src/utils/vulkan/Descriptors.h).
> - For the cones: `createSplashPipeline` and the splash draw in `RainSystem.cpp`; `rain_splash.vert` for a
>   shader that builds its geometry from `gl_VertexIndex`.
> - Rain guide chapter 4: "Glow around lights" and "Beams you can see".

> [!hint]- Hint 2: the approach
>
> Glow. The pyramid pass blends each wide level over the bloom image with alpha = weight. That is a normalised
> mix: more weight on a wide level means less of the tight core, and the total stays the same. This is the
> physics you want: the direct image dims and the lost share comes back as a wide blur. So leave the composite
> alone. In the combine shader, read the scene depth at this pixel, turn it into a distance, compute
> `lost = 1 - exp(-sigma * d)`, and raise the level's alpha with it. With sigma zero, skip the lookup.
>
> Depth reaches the combine through a second descriptor set, one per frame in flight, because the depth image is
> per frame and the bloom sets are not. Use a nearest-filter sampler for depth.
>
> Beams. Do not build a mesh on the CPU. Draw `3 * segments` vertices times 8 instances, and let the vertex
> shader place a triangle fan from the lamp along its axis, reading lamp `gl_InstanceIndex` from the forward
> light block. Collapse any slot that is empty or wider than a tunable angle. In the fragment shader, one face
> of the shell stands for half of the path through the cone. The light scattered along that path is about
> $\sigma_s\,p(\theta)\,I\,\tan\alpha\,|N \cdot V| / r$. The $|N \cdot V|$ term is the path getting short at the
> outline, which also gives the soft edge.

> [!hint]- Hint 3: a snippet for the hard part
>
> Reverse-Z depth to distance. With near $n$, far $f$ and stored depth $z$ (1 at the near plane, 0 at the far
> plane and for the sky):
>
> $$d = \frac{n\,f}{z\,(f - n) + n}$$
>
> Check: $z = 1$ gives $n$; $z = 0$ (the sky) gives $f$; $z = 10^{-4}$ gives about 98 m with Swish's planes.
>
> ```glsl
> // bloom_combine.frag (not compiled)
> float alpha = params.intensity;                        // today's weight for this level
> if (params.rainSigma > 0.0) {                          // dry: no lookup, identical output
>     float z    = texture(sceneDepth, fragUV).r;        // reverse-Z: 1 near, 0 far and sky
>     float dWu  = params.zNear * params.zFar / (z * (params.zFar - params.zNear) + params.zNear);
>     float lost = 1.0 - exp(-params.rainSigma * dWu);   // sigma is per WU here
>     alpha      = min(alpha * (1.0 + params.rainGlow * lost), 0.95);
> }
> outColor = vec4(texture(inputTex, fragUV).rgb, alpha);
> ```

> [!question] Interview nugget: Citadel Securities, NVIDIA
> "Why does reverse-Z store depth more precisely at a distance than standard Z, and what does float spacing near 0 have to do with it?" Check the 98 m figure yourself; a number you computed is one you can defend.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> **Part (a), shader.** `bloom_combine.frag`: add the sampler and name the lanes. The block stays a prefix of
> `PostProcessParams`. `main` is the snippet from Hint 3.
>
> ```glsl
> layout(set = 1, binding = 0) uniform sampler2D sceneDepth;  // Img::HdrDepth, this frame's
> layout(push_constant) uniform Params {
>     float threshold;
>     float intensity;  // this level's dry blend weight
>     float exposure;
>     float rainSigma;  // rain extinction per WU, 0 when dry          (PostProcessParams::rain_intensity)
>     float zNear;      // WU                                           (texel_x)
>     float zFar;       // WU                                           (texel_y)
>     float rainGlow;   // extra wide weight where all light is lost    (fog_density)
>     float _pad1;
> } params;
> ```
>
> **Part (a), pass.** `BloomPyramidPass.cpp`:
>
> ```cpp
> // init(): a nearest sampler (linear filtering of a depth format is not guaranteed) and one depth set per frame.
> m_depthSampler = vkx::make_sampler(device, {.filter = VK_FILTER_NEAREST});
> m_pool = vkx::make_pool(device, {.maxSets               = 3 * kLevels + MAX_FRAMES_IN_FLIGHT,
>                                  .combinedImageSamplers = 3 * kLevels + MAX_FRAMES_IN_FLIGHT});
> for (VkDescriptorSet& s : m_depthSets) s = vkx::allocate_set(device, m_pool, m_setLayout);  // same 1-sampler layout
> m_layout = pipeline::create_layout(device, {m_setLayout, m_setLayout}, {pc});               // set 1 = depth
> // build(): it also runs after a resize, when the depth views are new.
> for (uint32_t f = 0; f < MAX_FRAMES_IN_FLIGHT; ++f)
>     vkx::write_sampler(device, m_depthSets[f], 0, m_depthSampler, ctx.images.view(Img::HdrDepth, f),
>                        VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
> // record(), inside the combine RenderScope, before the three draws:
> vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 1, 1, &m_depthSets[c.frameIndex], 0, nullptr);
> // and per level, next to pp.bloom_intensity = kWeights[k]:
> pp.rain_intensity = c.tune.rainAirSigma / util::units::kWuPerMetre;  // per WU; 0 when dry
> pp.texel_x        = c.camera->get_near();
> pp.texel_y        = c.camera->get_far();
> pp.fog_density    = c.tune.rainGlow;
> ```
>
> New members `m_depthSampler` and `std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_depthSets{}`; destroy
> the sampler in `cleanup`; add `Img::HdrDepth` to `declare`; include `renderer/RendererConfig.h` and
> `utils/units/Units.h`. Tunable:
> `TUNE_F(rainGlow, "wet", "rain_glow", 0.8f, 0.0f, 2.0f, "Rain: lamp halo strength", "%.2f", 2, NOPUSH, NOREL)`.
> With 0.8 the alphas go from 0.5, 0.4, 0.3 to 0.9, 0.72, 0.54 where all light is lost: mostly wide blur.
>
> Why here: it is the only place that still has the levels apart. The borrowed push lanes are a shortcut (the
> blur and combine pipelines share one layout); for more values use an own struct and `vkx::push_range<T>`.
> Unsure: that depth is still read-only at this point (I did not open the TAA and HdrFinalize passes; the
> validation build will say), and that the blur pipeline is quiet with a two-set layout and only set 0 bound.
>
> **Part (b), vertex shader**, new file `shaders/beam_cone.vert`:
>
> ```glsl
> #version 450
> #define CAMERA_UBO_WEATHER
> #include "camera.glsl"
> #include "forward_lights.glsl"
> #include "math.glsl"   // PI
> layout(push_constant) uniform BeamPush { vec4 a; } pc;  // x = sigma per m, y = gain, z = length / range, w = min cosOuter
> layout(location = 0) out vec3 vPos;
> layout(location = 1) out vec3 vNormal;      // outward normal of the shell
> layout(location = 2) flat out int vLight;
> layout(location = 3) out float vT;          // 0 at the lamp, 1 at the rim
> const int kSeg = 24;  // the host draws 3 * kSeg vertices per instance
>
> void main() {
>     int   i    = gl_InstanceIndex;
>     vec3  axis = fwd.lights[i].directionCosOuter.xyz;
>     float cosO = fwd.lights[i].directionCosOuter.w;
>     if (i >= int(fwd.count.x) || cosO < pc.a.w) { gl_Position = vec4(0.0); return; }  // empty, point or wide: collapse
>     int   corner = gl_VertexIndex % 3;                         // 0 = apex, 1 and 2 = two rim points
>     float ang    = 2.0 * PI * float(gl_VertexIndex / 3 + (corner == 2 ? 1 : 0)) / float(kSeg);
>     vec3  bx     = normalize(cross(axis, abs(axis.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0)));
>     vec3  radial = bx * cos(ang) + cross(axis, bx) * sin(ang);
>     float sinO   = sqrt(1.0 - cosO * cosO);
>     float len    = fwd.lights[i].positionRange.w * pc.a.z;     // WU along the axis
>     vT      = corner == 0 ? 0.0 : 1.0;
>     vPos    = fwd.lights[i].positionRange.xyz + (axis * len + radial * (len * sinO / cosO)) * vT;
>     vNormal = radial * cosO - axis * sinO;
>     vLight  = i;
>     gl_Position = camera.proj * camera.view * vec4(vPos, 1.0);
> }
> ```
>
> **Fragment shader**, `shaders/beam_cone.frag` (same push block and includes, plus `scatter.glsl`):
>
> ```glsl
> void main() {
>     vec3  travel = vPos - fwd.lights[vLight].positionRange.xyz;
>     float rM     = max(length(travel) * camera.weather.w, 0.5);          // metres from the lamp, floored
>     vec3  V      = normalize(camera.camPos.xyz - vPos);
>     float cosO   = fwd.lights[vLight].directionCosOuter.w;
>     float tanO   = sqrt(1.0 - cosO * cosO) / cosO;
>     float edge   = abs(dot(normalize(vNormal), V));                      // path through the cone: 0 at the outline
>     // One face = half the chord. In-scatter along it: sigma * p * (I / r^2) * (r * tanO * edge).
>     float nits   = pc.a.x * phaseRain(dot(normalize(travel), V), 0.8, 0.1)
>                  * fwd.lights[vLight].colorIntensity.a * tanO * edge / rM;
>     float fade   = 1.0 - smoothstep(0.6, 1.0, vT);                       // no hard rim at the open end
>     outColor = vec4(fwd.lights[vLight].colorIntensity.rgb * (nits * fade * pc.a.y * camera.weather.z), 1.0);
> }
> ```
>
> **Host**, in `RainSystem`, next to the splash code and inside the same `#ifdef SWISH_DEBUG_UI`:
> `struct BeamPush { Vec4 a; };` (16 bytes). `createBeamPipeline` is a copy of `createSplashPipeline` with the
> two shader names and `vkx::push_range<BeamPush>(VERTEX | FRAGMENT)`. In `beginFrame` fill
> `m_beamPush.a = Vec4(u.tune.rainAirSigma, u.tune.beamGain, u.tune.beamLength, cos(maxHalfAngle))` using
> `util::units::kRadPerDeg`. In `record_draws`, after the splash block and under `if (m_beamOn)`: bind the pipeline, bind `camSet` with
> `m_beamLayout`, push the block, then `vkCmdDraw(cmd, 3 * kBeamSegments, MAX_FORWARD_LIGHTS, 0, 0);`. Leave a
> comment: `// shortcut: lives in the rain pass, so cones exist only while it rains; own pass when fog or traffic need them`.
>
> Tunables: `beamConesEnabled` (true), `beamGain` (1, range 0 to 50), `beamLength` (0.5 of the range),
> `beamMaxHalfAngleDeg` (45). Why this place: `record_draws` already returns when dry, and the render pass,
> framebuffer, blend and depth state are the streaks'. A new pass adds about 80 lines for no visible gain today.
>
> **A sanity number.** $\sigma = 0.0067$ per metre (25 mm/h with task 05's mist factor), $p = 0.0255$ from behind,
> $I = 382$ cd, $\tan 28° = 0.53$, $r = 5$ m: about 0.007 cd/m² per face, against 0.02 for the lit road 25 m ahead.
> At gain 1 your own cones are barely visible; expect 3 to 10. An oncoming cone ($p$ near 3) is 100 times brighter.
>
> Unsure: that `kRadPerDeg` lives in `Units.h`. The cones pick lights by angle because the cutoff flag
> `params.y` is off by default and cannot mark a headlight.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Glow: scale the level weights by rain rate only, on the CPU | Five lines in `record`. No depth, no new set | A lamp 5 m away blooms as wide as one 500 m away | First, to see whether you like halos at all |
| Glow: depth in the pyramid combine (Solution) | The levels are still apart here; energy stays normalised; near lamps stay crisp | Uses the depth of the pixel under the halo, not of the lamp; one more set | The default |
| Glow: weight by depth at bloom extract | Uses the **lamp's** own depth, the physical one | The extract feeds the tight core too, so the core brightens unless you add a wide-only target | If halos over near objects look wrong |
| Glow: depth and a separate wide image into the composite | Most control, all mixing in one place | A new `Img`, a new binding in `bindings.glsl` and `kCompositeInputs`, a depth input | When the composite needs depth for something else too |
| Beams: cone shell in the rain pass (Solution) | An afternoon. No march, no new pass | Wrong when the camera is inside a cone or a car crosses the beam; only while it rains | Now, for the player's car. Give it its own pass when a second user appears |
| Beams: ray-march in the god-rays pass | Correct shadows in the beam, any number of lights | 8 to 16 taps per pixel per light on a pass that already costs 48 (SH-12) | When NPC traffic has headlights (task 29) |

The Solution takes rows two and five. Both are the cheapest version that gets the distance behaviour right,
and both name their limit, so the upgrade is a decision and not a surprise.

## Pattern in play

**Put the change where the information still exists.** The plan for this task pointed at the composite, but
by then tight and wide bloom are one image. The pyramid combine is the last point where "wide" is a separate
thing. The same reasoning put SSAO inside the lighting pass (`composite.frag:104`). The second idea is a
**procedural mesh from the vertex index**: no buffer, no upload, no lifetime. Swish uses it for the fullscreen
triangle and the splash sprites. See [DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md), section 3.

## Pitfalls

- A linear sampler on the depth image. Some depth formats do not support it; the validation layer says so.
- Sigma per metre against a distance in world units. The glow then needs 1000 km of rain to appear.
- Sky pixels have depth 0, so `lost` is 1. That also widens the bloom of the moon and bright cloud. Check noon.
- Cones seen from inside (hood camera, a lamp overhead). A shell cannot show a volume you are in. Note it.
- The cones are added after the SSR and god-rays images were made (SH-32). Their reflection in the wet road
  will be missing. That is expected.

## Resources

- **Fundamentals (read before any summary):** [GPU Gems 3, ch. 13: volumetric light scattering](https://developer.nvidia.com/gpugems/gpugems3/part-ii-light-and-shadows/chapter-13-volumetric-light-scattering-post-process), [PBR Book, 4th edition](https://pbr-book.org/4ed/contents), [3Blue1Brown: differential equations](https://www.3blue1brown.com/topics/differential-equations), [spec: descriptor sets](https://docs.vulkan.org/spec/latest/chapters/descriptorsets.html)
- Rain guide, chapter 4 "The air" (the point spread idea, the glow listing, the beam integral and the decision
  box): [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), source
  [tex/s4.tex](../../docs/rain/guide/tex/s4.tex). Decision table: [guide README](../../docs/rain/guide/README.md), section 6.
- Narasimhan and Nayar, "Shedding light on the weather" (CVPR 2003), the glow round light sources:
  <https://cave.cs.columbia.edu/old/publications/pdfs/Narasimhan_CVPR03.pdf>
- Vulkan specification, "Resource Descriptors" and "Image Layouts": <https://docs.vulkan.org/spec/latest/index.html>
- Project: [RECIPES.md](../../docs/RECIPES.md) "add-a-render-pass" (for the own-pass option),
  [render-pipeline.md](../../docs/render-pipeline.md), [tests/golden/README.md](../../tests/golden/README.md).
- Audit: [VK-03](../../docs/audit/vulkan-and-gpu/README.md), [SH-12, SH-32](../../docs/audit/shaders-lighting-and-weather/README.md).
- Sources and what was checked: [research-notes.md](../../docs/rain/research-notes.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)
