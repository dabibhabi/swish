# Changelog

All notable changes to Swish are documented here.

### 2026-12-06 — Planned rain, traffic and pursuit research

Expanded the realistic driving wishlist with a phased research and implementation plan shaped by the owner's choices.

<details><summary>Technical summary</summary>

The earlier wishlist needed actionable experiments and an explicit day-first order. Added source-linked math, current code seams, workbook learning prompts, Mac-first measurement gates, highway traffic behavior, and a cinematic warning-to-pursuit loop. These are proposals and do not claim runtime validation.

| File | Change |
| --- | --- |
| [docs/wishlists/realistic-driving/implementation-plan.md](docs/wishlists/realistic-driving/implementation-plan.md) | Added research, phased implementation guidance, dependencies, exercises and tests. |
| [docs/wishlists/realistic-driving/wishlist.md](docs/wishlists/realistic-driving/wishlist.md) | Linked the agreed plan and clarified its priorities. |
| [tasks/todo.md](tasks/todo.md) | Tracked and reviewed the planning work. |
| [tasks/lessons.md](tasks/lessons.md) | Recorded selectable questions and daylight-first ordering. |
| [tasks/code_snippets.md](tasks/code_snippets.md) | Documented the water sampling pseudocode and its limits. |
| [CHANGELOG.md](CHANGELOG.md) | Recorded the research and planning update. |

</details>

### 2026-12-06 — Added realistic driving research wishlist

Added a sourced wishlist for rain, wet materials, driving consequences, traffic and police pursuits.

<details><summary>Technical summary</summary>

The owner wanted research directions connected to Swish's existing rain-first workbook. Added a prioritized set of experiments, player feedback, engineering references, performance questions and links to existing work; these remain proposals, not implementation claims.

| File | Change |
| --- | --- |
| [docs/wishlists/realistic-driving/wishlist.md](docs/wishlists/realistic-driving/wishlist.md) | Added research, ideas, validation scenarios and source links. |
| [docs/wishlists/README.md](docs/wishlists/README.md) | Indexed the wishlist. |
| [tasks/todo.md](tasks/todo.md) | Tracked the research plan and review. |
| [tasks/code_snippets.md](tasks/code_snippets.md) | Recorded why this research adds no code snippet. |
| [CHANGELOG.md](CHANGELOG.md) | Recorded this documentation change. |

</details>

### 2026-10-25 — Added live HDRI selection to the debug Sky panel

Added a debug selector for the installed environment maps, including Sunflowers, so sky lighting and reflections can be compared while Swish is running.

<details><summary>Technical summary</summary>

The debug Sky panel exposed procedural gradient controls but could not switch the HDRI cubemap used for the visible environment and image based lighting. Added one shared catalog and made selection trigger an HDRI load/rebake through `WeatherController`. Weather preset changes keep the selection synchronized, and saved debug looks retain it.

| File | Change |
| --- | --- |
| [CHANGELOG.md](CHANGELOG.md) | Recorded the debug HDRI selector and its implementation details. |
| [src/renderer/IBLManager/HdriCatalog.h](src/renderer/IBLManager/HdriCatalog.h) | Added the shared HDRI labels, asset paths, exposure and yaw options. |
| [src/debug/DebugParams.h](src/debug/DebugParams.h) | Added the debug-only selected HDRI index. |
| [src/debug/DebugParamsIO.cpp](src/debug/DebugParamsIO.cpp) | Persisted HDRI selection in look presets. |
| [src/debug/DebugUI.cpp](src/debug/DebugUI.cpp) | Added the Environment HDRI combo to the Sky panel. |
| [src/renderer/WeatherController/WeatherController.h](src/renderer/WeatherController/WeatherController.h) | Added debug-only tracking for the active HDRI selection. |
| [src/renderer/WeatherController/WeatherController.cpp](src/renderer/WeatherController/WeatherController.cpp) | Load selected HDRIs and synchronize choices with weather presets. |
| [tasks/todo.md](tasks/todo.md) | Recorded implementation and verification status. |
| [tasks/code_snippets.md](tasks/code_snippets.md) | Documented the shared catalog pattern. |

</details>

### 2026-10-25 — Set up stage-aware GLSL tooling and shader preview

Fixed the shader workflow gap by adding OpenGL GLSL validation, Vulkan SPIR-V build and validation tasks, and a standalone preview example.

<details><summary>Technical summary</summary>

The repository contains Vulkan-oriented GLSL, while editor previews execute a browser-based WebGL shader path. Kept those workflows distinct, recognized stages from stage suffixes or explicit `#pragma shader_stage(...)`, and skipped ambiguous shared snippets and preview-only `mainImage` sources in standalone compiler tasks.

Added [tools/shader-tools.sh](tools/shader-tools.sh), VS Code tasks, file associations, and the [shader playground](shader-playground/README.md). SPIR-V outputs are placed under `build/spirv/`, preserving the source directory structure. Shader Studio provides the live animated preview; Nifty Shaders is recommended for diagnostics that infer the stage from the pragma.

| File | Change |
| --- | --- |
| [`.gitignore`](.gitignore) | Allowed the requested workspace task/settings and sample extension/task files to be versioned while keeping other build output ignored. |
| [`CHANGELOG.md`](CHANGELOG.md) | Recorded this environment setup and its verification. |
| [`.vscode/settings.json`](.vscode/settings.json) | Preserved existing settings and added GLSL file associations. |
| [`.vscode/tasks.json`](.vscode/tasks.json) | Added current-file and project-wide validation/build tasks. |
| [`.vscode/extensions.json`](.vscode/extensions.json) | Recommended Shader Studio and Nifty Shaders in the repository workspace. |
| [`tools/shader-tools.sh`](tools/shader-tools.sh) | Added stage-aware validation, compilation, and SPIR-V checks. |
| [`shader-playground/README.md`](shader-playground/README.md) | Documented stages, inputs, validation, preview use, and platform limits. |
| [`shader-playground/shaders/basic.vert`](shader-playground/shaders/basic.vert) | Added GLSL 3.30 OpenGL vertex stage. |
| [`shader-playground/shaders/basic.frag`](shader-playground/shaders/basic.frag) | Added GLSL 3.30 lit fragment stage. |
| [`shader-playground/shaders/effects/animated.glsl`](shader-playground/shaders/effects/animated.glsl) | Added animated Shader Studio preview source. |
| [`shader-playground/.vscode/tasks.json`](shader-playground/.vscode/tasks.json) | Added sample-local task shortcuts. |
| [`shader-playground/.vscode/extensions.json`](shader-playground/.vscode/extensions.json) | Recommended Shader Studio and Nifty Shaders. |
| [`tasks/todo.md`](tasks/todo.md) | Recorded the plan and verification results. |

Verification: both OpenGL pair shaders passed; the live Shader Studio animation rendered; 33 Vulkan SPIR-V modules compiled and validated. No Homebrew packages were installed because all requested tools were already present.

</details>

### 2026-10-25 — Added a detached live lighting workbench

Added a focused car look-dev launch and moved live ImGui tuning into its own Vulkan window so the driving view remains clear and simulation can continue while settings change.

<details><summary>Technical summary</summary>

The debug UI previously rendered as an overlay in the game swapchain, obstructing the vehicle during driving. The workbench creates a separate GLFW Vulkan surface/swapchain for ImGui, and a `make lookdev` launch uses the same car and renderer on a studio pad without loading/updating the long corridor.

| File | Change |
| --- | --- |
| [Makefile](Makefile) | Added `make lookdev`. |
| [src/debug/DebugUI.cpp](src/debug/DebugUI.cpp) | Added independent controls-window surface, swapchain, synchronization, presentation, and input forwarding. |
| [src/renderer/Renderer_Frame.cpp](src/renderer/Renderer_Frame.cpp) | Presents controls separately after the game render. |
| [src/core/App/AppInit.cpp](src/core/App/AppInit.cpp) | Added focused studio-pad scene and look-dev startup path. |
| [src/core/App/AppInput.cpp](src/core/App/AppInput.cpp) | Added F2 visibility toggle and controls-window driving keys. |
| [docs/lighting-workbench.md](docs/lighting-workbench.md) | Documented launch, controls, renderer reuse, and limitations. |
| [tasks/todo.md](tasks/todo.md) | Recorded implementation and verification. |
| [tasks/code_snippets.md](tasks/code_snippets.md) | Linked the detached presentation and launch patterns. |

Verification: debug and release executables built; CTest passed 415/415 tests; startup logs showed both game and controls swapchains on Apple M3 Max. Screenshot-based layout verification was unavailable in this desktop session.

</details>

### 2026-10-25 — Extended the look-dev road beyond the visible horizon

Extended the studio road to five times its original driving length and clamped the car before the endpoint enters view.

<details><summary>Technical summary</summary>

The original 500 m look-dev pad ended at the same X bound used to clamp the car, allowing it to drive up to the edge. The road now spans 2.5 km along the car's forward axis; the car is bounded to ±600 m while the endpoints are ±1.25 km. At the bound the endpoint is 650 m away, beyond the 600 m camera far plane. Compile-time checks keep that margin tied to the camera and road dimensions while preserving the first-launch width, material, and camera.

| File | Change |
| --- | --- |
| [src/core/App/AppInit.cpp](src/core/App/AppInit.cpp) | Added shared road length, drive bounds, end margin, and far-plane constants with compile-time assertions. |
| [docs/lighting-workbench.md](docs/lighting-workbench.md) | Documented the 2.5 km road and horizon safety margin. |
| [tasks/lessons.md](tasks/lessons.md) | Recorded the rule for future finite look-dev roads. |
| [tasks/todo.md](tasks/todo.md) | Recorded implementation and verification. |
| [tasks/code_snippets.md](tasks/code_snippets.md) | Documented the derived endpoint-clamp relation. |

Verification: debug target built, all 415 CTest cases passed, and the updated look-dev process initialized both windows on Apple M3 Max. The visual road horizon could not be screenshot-inspected in this desktop session.

</details>

---

<!-- INDEX:START (generated by scripts/changelog_index.py) -->

Entries are stored per month in [`docs/changelog/`](docs/changelog/). Newest month first.

### 2026-12 (22 entries)

- 2026-12-05 — [Added the workbook 00 prereq: seven reading pages that walk the renderer before any task](docs/changelog/2026-12.md#2026-12-05--added-the-workbook-00-prereq-seven-reading-pages-that-walk-the-renderer-before-any-task)
- 2026-12-05 — [Rewrote the prereq pages as layman story, guided code walk, rigor and derived intuition](docs/changelog/2026-12.md#2026-12-05--rewrote-the-prereq-pages-as-layman-story-guided-code-walk-rigor-and-derived-intuition)
- 2026-12-05 — [Fixed stale G-buffer, shadow-floor and camera-far comments, and two wrong doc tables](docs/changelog/2026-12.md#2026-12-05--fixed-stale-g-buffer-shadow-floor-and-camera-far-comments-and-two-wrong-doc-tables)
- 2026-12-05 — [HdrFinalize now declares its HDR layout change as a write](docs/changelog/2026-12.md#2026-12-05--hdrfinalize-now-declares-its-hdr-layout-change-as-a-write)
- 2026-12-12 — [Added the Rain lab workbook track: chapter 1 (a raindrop is a vector) in Obsidian and as a dark PDF](docs/changelog/2026-12.md#2026-12-12--added-the-rain-lab-workbook-track-chapter-1-a-raindrop-is-a-vector-in-obsidian-and-as-a-dark-pdf)
- 2026-12-12 — [Added Rain lab chapter 2 (gravity, drag and terminal speed) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-2-gravity-drag-and-terminal-speed-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 3 (hitting the ground) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-3-hitting-the-ground-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 4 (a moving windshield) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-4-a-moving-windshield-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 5 (Poisson rain) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-5-poisson-rain-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 6 (sliding on glass) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-6-sliding-on-glass-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 7 (an SPH introduction) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-7-an-sph-introduction-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 8 (porting to C++) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-8-porting-to-c-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Added Rain lab chapter 9 (Vulkan compute: a million drops) to the workbook and the PDF](docs/changelog/2026-12.md#2026-12-12--added-rain-lab-chapter-9-vulkan-compute-a-million-drops-to-the-workbook-and-the-pdf)
- 2026-12-12 — [Synced the Rain lab track to Arch and fixed its Vulkan buffer for discrete GPUs](docs/changelog/2026-12.md#2026-12-12--synced-the-rain-lab-track-to-arch-and-fixed-its-vulkan-buffer-for-discrete-gpus)
- 2026-12-12 — [Added the Renderer tour: nine hands-on stops through one Swish frame](docs/changelog/2026-12.md#2026-12-12--added-the-renderer-tour-nine-hands-on-stops-through-one-swish-frame)
- 2026-12-13 — [Added the Renderer build track: read how a Vulkan renderer is built, then retype a small one](docs/changelog/2026-12.md#2026-12-13--added-the-renderer-build-track-read-how-a-vulkan-renderer-is-built-then-retype-a-small-one)
- 2026-12-13 — [Made the workbook sync send the Renderer build code, web pages and images to Arch](docs/changelog/2026-12.md#2026-12-13--made-the-workbook-sync-send-the-renderer-build-code-web-pages-and-images-to-arch)
- 2026-12-13 — [Added b7 to b9 to the Renderer build side renderer: shadow map, cascades, soft shadows](docs/changelog/2026-12.md#2026-12-13--added-b7-to-b9-to-the-renderer-build-side-renderer-shadow-map-cascades-soft-shadows)
- 2026-12-13 — [Added the shadow pages (R10, B7 to B9, web/shadows.html) and checked b1 to b9 on the Mac and on Arch](docs/changelog/2026-12.md#2026-12-13--added-the-shadow-pages-r10-b7-to-b9-webshadowshtml-and-checked-b1-to-b9-on-the-mac-and-on-arch)
- 2026-12-13 — [Added the Swish renderer track: explore, rank 28 ideas, build and measure the top 5](docs/changelog/2026-12.md#2026-12-13--added-the-swish-renderer-track-explore-rank-28-ideas-build-and-measure-the-top-5)
- 2026-12-13 — [Wrote the handoff and tools for tiny-step course companions](docs/changelog/2026-12.md#2026-12-13--wrote-the-handoff-and-tools-for-tiny-step-course-companions)
- 2026-12-13 — [Added tiny-steps companions for all 23 course pages, with three dark PDFs and a voice checker](docs/changelog/2026-12.md#2026-12-13--added-tiny-steps-companions-for-all-23-course-pages-with-three-dark-pdfs-and-a-voice-checker)

### 2026-11 (114 entries)

- 2026-11-14 — [Added the lighting plan, stub headers, hidden tests and a chapter per phase](docs/changelog/2026-11.md#2026-11-14--added-the-lighting-plan-stub-headers-hidden-tests-and-a-chapter-per-phase)
- 2026-11-15 — [Clearcoat energy, one BRDF LUT, and wetness intent (L0.3–L0.5)](docs/changelog/2026-11.md#2026-11-15--clearcoat-energy-one-brdf-lut-and-wetness-intent-l03l05)
- 2026-11-15 — [Sun intensity, sun sliders, asset metalness, dead sky code (L0.6–L0.10)](docs/changelog/2026-11.md#2026-11-15--sun-intensity-sun-sliders-asset-metalness-dead-sky-code-l06l010)
- 2026-11-15 — [Padded the composite push-constant block to 64 bytes (L0.11)](docs/changelog/2026-11.md#2026-11-15--padded-the-composite-push-constant-block-to-64-bytes-l011)
- 2026-11-15 — [Re-recorded the release shader hashes for L0.3 to L0.11](docs/changelog/2026-11.md#2026-11-15--re-recorded-the-release-shader-hashes-for-l03-to-l011)
- 2026-11-15 — [Physical sun and sky with a fixed pre-exposure (L1.1 to L1.3)](docs/changelog/2026-11.md#2026-11-15--physical-sun-and-sky-with-a-fixed-pre-exposure-l11-to-l13)
- 2026-11-15 — [Auto-exposure in release, lumens and metres for local lights, bloom in exposed space (L1.2, L1.4 to L1.6)](docs/changelog/2026-11.md#2026-11-15--auto-exposure-in-release-lumens-and-metres-for-local-lights-bloom-in-exposed-space-l12-l14-to-l16)
- 2026-11-15 — [Lighting lab: a debug test world with tunnels, overpasses, lamps and a calibration lot](docs/changelog/2026-11.md#2026-11-15--lighting-lab-a-debug-test-world-with-tunnels-overpasses-lamps-and-a-calibration-lot)
- 2026-11-15 — [Lighting L2 to L10, debug first: procedural sky, time of day, shadows, emissive, corridor lamps, retroreflection](docs/changelog/2026-11.md#2026-11-15--lighting-l2-to-l10-debug-first-procedural-sky-time-of-day-shadows-emissive-corridor-lamps-retroreflection)
- 2026-11-15 — [Car showcase: four lab places, rectangle area lights, paint looks, grounding shadow, wet car, bloom pyramid](docs/changelog/2026-11.md#2026-11-15--car-showcase-four-lab-places-rectangle-area-lights-paint-looks-grounding-shadow-wet-car-bloom-pyramid)
- 2026-11-20 — [Rain impact splashes (debug only): crown rings and droplets on the road](docs/changelog/2026-11.md#2026-11-20--rain-impact-splashes-debug-only-crown-rings-and-droplets-on-the-road)
- 2026-11-20 — [Rain look pass: AgX pink-cast fix, time-of-day config copy, overcast rain sky, fog, wet gloss, windshield beads](docs/changelog/2026-11.md#2026-11-20--rain-look-pass-agx-pink-cast-fix-time-of-day-config-copy-overcast-rain-sky-fog-wet-gloss-windshield-beads)
- 2026-11-20 — [Rain P1: any rain swaps the sky to a rain-coupled overcast HDRI (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p1-any-rain-swaps-the-sky-to-a-rain-coupled-overcast-hdri-debug)
- 2026-11-20 — [Rain P1b: rain-sky wetness latch, sky fade-in, two more rain skies (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p1b-rain-sky-wetness-latch-sky-fade-in-two-more-rain-skies-debug)
- 2026-11-20 — [Debug panel readable: Roboto 17 px at HiDPI, high-contrast style, sRGB-correct colours, full-window panel](docs/changelog/2026-11.md#2026-11-20--debug-panel-readable-roboto-17-px-at-hidpi-high-contrast-style-srgb-correct-colours-full-window-panel)
- 2026-11-20 — [Rain P2: fixed SSAO normal sign (black wet road), Lekner–Dorf wet darkening, water F0 (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p2-fixed-ssao-normal-sign-black-wet-road-leknerdorf-wet-darkening-water-f0-debug)
- 2026-11-20 — [Rain P2b: SSR catches near reflections (0.4 m first step, normal fix), larger AO radius, dimmer splashes (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p2b-ssr-catches-near-reflections-04-m-first-step-normal-fix-larger-ao-radius-dimmer-splashes-debug)
- 2026-11-20 — [Rain P2c: analytic car-underbody sky visibility (contact shadow + no sky mirrored under the car, debug)](docs/changelog/2026-11.md#2026-11-20--rain-p2c-analytic-car-underbody-sky-visibility-contact-shadow--no-sky-mirrored-under-the-car-debug)
- 2026-11-20 — [Rain P2d: SSR swaps out the env reflection at hits; car-occluded reflections mirror the car body (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p2d-ssr-swaps-out-the-env-reflection-at-hits-car-occluded-reflections-mirror-the-car-body-debug)
- 2026-11-20 — [Rain P3: wheel-track ruts hold standing water on the corridor lanes (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p3-wheel-track-ruts-hold-standing-water-on-the-corridor-lanes-debug)
- 2026-11-20 — [Rain P4: procedural rain ripples on standing water (debug)](docs/changelog/2026-11.md#2026-11-20--rain-p4-procedural-rain-ripples-on-standing-water-debug)
- 2026-11-20 — [Renderer R8/R10/E3/E4/E5 finished, car-light docs, task pruning](docs/changelog/2026-11.md#2026-11-20--renderer-r8r10e3e4e5-finished-car-light-docs-task-pruning)
- 2026-11-20 — [E1: HDRI swap hitch measured (bake dominates); prefilter roughness-0 early-out](docs/changelog/2026-11.md#2026-11-20--e1-hdri-swap-hitch-measured-bake-dominates-prefilter-roughness-0-early-out)
- 2026-11-20 — [L2.4: rain-onset sky swap ~165 ms → ~22 ms (filtered-sampling IBL bake, background HDRI decode + upload)](docs/changelog/2026-11.md#2026-11-20--l24-rain-onset-sky-swap-165-ms--22-ms-filtered-sampling-ibl-bake-background-hdri-decode--upload)
- 2026-11-20 — [Spray v2: tyre spray reads as water (droplet streaks + faint mist from all four wheels, debug)](docs/changelog/2026-11.md#2026-11-20--spray-v2-tyre-spray-reads-as-water-droplet-streaks--faint-mist-from-all-four-wheels-debug)
- 2026-11-20 — [L10.2: lamp and car-light reflections streak on the wet road; rain wets and beads the car (lens rain) (debug)](docs/changelog/2026-11.md#2026-11-20--l102-lamp-and-car-light-reflections-streak-on-the-wet-road-rain-wets-and-beads-the-car-lens-rain-debug)
- 2026-11-20 — [Small items: `VK_CHECK_LOG` on teardown, F3 render-scale key (debug), first-order lag on the hydroplane water film](docs/changelog/2026-11.md#2026-11-20--small-items-vk_check_log-on-teardown-f3-render-scale-key-debug-first-order-lag-on-the-hydroplane-water-film)
- 2026-11-20 — [Wheel Phase C (wheelspin and lockup visuals) and Phase B2 weight transfer (squat, dive, roll)](docs/changelog/2026-11.md#2026-11-20--wheel-phase-c-wheelspin-and-lockup-visuals-and-phase-b2-weight-transfer-squat-dive-roll)
- 2026-11-20 — [Extended the LIE corridor to Riverhead (A1, A2)](docs/changelog/2026-11.md#2026-11-20--extended-the-lie-corridor-to-riverhead-a1-a2)
- 2026-11-20 — [Added real elevation and banking to the corridor asset (A3)](docs/changelog/2026-11.md#2026-11-20--added-real-elevation-and-banking-to-the-corridor-asset-a3)
- 2026-11-20 — [Added the exit table and districts to the corridor asset (A4)](docs/changelog/2026-11.md#2026-11-20--added-the-exit-table-and-districts-to-the-corridor-asset-a4)
- 2026-11-20 — [Made the debug corridor mesh and the car follow hills and banking (A5)](docs/changelog/2026-11.md#2026-11-20--made-the-debug-corridor-mesh-and-the-car-follow-hills-and-banking-a5)
- 2026-11-20 — [Added a fixed-rate physics substep to the debug build (B1)](docs/changelog/2026-11.md#2026-11-20--added-a-fixed-rate-physics-substep-to-the-debug-build-b1)
- 2026-11-20 — [Gave the 6-DOF chassis spinning wheels, a real tyre curve, ABS, traction control, anti-roll bars, downforce and wall contact (B2-B5a, B5c)](docs/changelog/2026-11.md#2026-11-20--gave-the-6-dof-chassis-spinning-wheels-a-real-tyre-curve-abs-traction-control-anti-roll-bars-downforce-and-wall-contact-b2-b5a-b5c)
- 2026-11-20 — [Ported the exit ramp, service road and crossover generators to corridor frames (C1)](docs/changelog/2026-11.md#2026-11-20--ported-the-exit-ramp-service-road-and-crossover-generators-to-corridor-frames-c1)
- 2026-11-20 — [Baked real LIE service-road extents into the corridor asset (C2a)](docs/changelog/2026-11.md#2026-11-20--baked-real-lie-service-road-extents-into-the-corridor-asset-c2a)
- 2026-11-21 — [Built diamond interchanges, service roads and crossroad cuts on the LIE corridor (C2b)](docs/changelog/2026-11.md#2026-11-21--built-diamond-interchanges-service-roads-and-crossroad-cuts-on-the-lie-corridor-c2b)
- 2026-11-21 — [Made the LIE ramps, service roads and crossroad run drivable (C3)](docs/changelog/2026-11.md#2026-11-21--made-the-lie-ramps-service-roads-and-crossroad-run-drivable-c3)
- 2026-11-21 — [Added cross-street stubs, span-wire traffic signals and the HOV lane to the LIE corridor (C3a)](docs/changelog/2026-11.md#2026-11-21--added-cross-street-stubs-span-wire-traffic-signals-and-the-hov-lane-to-the-lie-corridor-c3a)
- 2026-11-21 — [Added an in-game HUD strip and route minimap to the debug build (C3b)](docs/changelog/2026-11.md#2026-11-21--added-an-in-game-hud-strip-and-route-minimap-to-the-debug-build-c3b)
- 2026-11-21 — [Built the Queens-Midtown Tunnel, its Queens portal and plaza, and a Riverhead roundabout at the route ends (C4)](docs/changelog/2026-11.md#2026-11-21--built-the-queens-midtown-tunnel-its-queens-portal-and-plaza-and-a-riverhead-roundabout-at-the-route-ends-c4)
- 2026-11-21 — [Sky test reads only the clear depth (debug)](docs/changelog/2026-11.md#2026-11-21--sky-test-reads-only-the-clear-depth-debug)
- 2026-11-21 — [Road surface per stretch: concrete joints, patches, worn paint, markers, rumble strips (D1, debug)](docs/changelog/2026-11.md#2026-11-21--road-surface-per-stretch-concrete-joints-patches-worn-paint-markers-rumble-strips-d1-debug)
- 2026-11-21 — [LIE landmark reference notes (D0)](docs/changelog/2026-11.md#2026-11-21--lie-landmark-reference-notes-d0)
- 2026-11-21 — [Corridor edges: NJ median barrier, wide grass median east of exit 64, W-beam, sound walls, ditches (D2, debug)](docs/changelog/2026-11.md#2026-11-21--corridor-edges-nj-median-barrier-wide-grass-median-east-of-exit-64-w-beam-sound-walls-ditches-d2-debug)
- 2026-11-21 — [Guide signs: exit gantries at 1 mile and 1/2 mile, gore signs, mile markers, exit 73 boards (D3, debug)](docs/changelog/2026-11.md#2026-11-21--guide-signs-exit-gantries-at-1-mile-and-12-mile-gore-signs-mile-markers-exit-73-boards-d3-debug)
- 2026-11-21 — [Overpasses at OSM crossings: steel, concrete, stone-arch and LIRR bridges, LIE bridges over roads, restyled crossroad decks (D4, debug)](docs/changelog/2026-11.md#2026-11-21--overpasses-at-osm-crossings-steel-concrete-stone-arch-and-lirr-bridges-lie-bridges-over-roads-restyled-crossroad-decks-d4-debug)
- 2026-11-21 — [District kits: street lamps per district, trees and buildings past the edges, a Manhattan skyline card (D5, debug)](docs/changelog/2026-11.md#2026-11-21--district-kits-street-lamps-per-district-trees-and-buildings-past-the-edges-a-manhattan-skyline-card-d5-debug)
- 2026-11-21 — [Landmarks: Unisphere and NYS Pavilion, Queens vent building, Calvary headstones, landmark boards, stone Cross Island deck, landmark diamonds (D6, debug)](docs/changelog/2026-11.md#2026-11-21--landmarks-unisphere-and-nys-pavilion-queens-vent-building-calvary-headstones-landmark-boards-stone-cross-island-deck-landmark-diamonds-d6-debug)
- 2026-11-21 — [60 fps frame cap and idle while minimized (perf P2)](docs/changelog/2026-11.md#2026-11-21--60-fps-frame-cap-and-idle-while-minimized-perf-p2)
- 2026-11-21 — [Queens network bake: BQE, GCP, Van Wyck, Clearview and Cross Island as their own alignments, plus a junction table (N1, debug)](docs/changelog/2026-11.md#2026-11-21--queens-network-bake-bqe-gcp-van-wyck-clearview-and-cross-island-as-their-own-alignments-plus-a-junction-table-n1-debug)
- 2026-11-21 — [Keyboard counter-steer assist, ramped pedals, 6-DOF chassis compiled in release (realism A0-A2)](docs/changelog/2026-11.md#2026-11-21--keyboard-counter-steer-assist-ramped-pedals-6-dof-chassis-compiled-in-release-realism-a0-a2)
- 2026-11-21 — [Made the Queens network drivable: five new roads, 293 junction ramps, road-id handoff (N2a)](docs/changelog/2026-11.md#2026-11-21--made-the-queens-network-drivable-five-new-roads-293-junction-ramps-road-id-handoff-n2a)
- 2026-11-22 — [Closed every Queens network end with a MUTCD freeway work zone and a horizon tail (N2b)](docs/changelog/2026-11.md#2026-11-22--closed-every-queens-network-end-with-a-mutcd-freeway-work-zone-and-a-horizon-tail-n2b)
- 2026-11-22 — [Made the BQE a real road with the real LIE x BQE interchange, the Astoria Y and its own guide signs (N3)](docs/changelog/2026-11.md#2026-11-22--made-the-bqe-a-real-road-with-the-real-lie-x-bqe-interchange-the-astoria-y-and-its-own-guide-signs-n3)
- 2026-11-22 — [Made the GCP a parkway with the real exit 22 cloverleaf and closed the LIE-BQE-GCP loop (N4)](docs/changelog/2026-11.md#2026-11-22--made-the-gcp-a-parkway-with-the-real-exit-22-cloverleaf-and-closed-the-lie-bqe-gcp-loop-n4)
- 2026-11-22 — [Built the Van Wyck, Clearview and Cross Island rungs with their real LIE and GCP junctions (N5)](docs/changelog/2026-11.md#2026-11-22--built-the-van-wyck-clearview-and-cross-island-rungs-with-their-real-lie-and-gcp-junctions-n5)
- 2026-11-22 — [Solved the network ramp grades and closed and signed every local exit on the new roads (N6)](docs/changelog/2026-11.md#2026-11-22--solved-the-network-ramp-grades-and-closed-and-signed-every-local-exit-on-the-new-roads-n6)
- 2026-11-22 — [Gave each Queens network road its own roadside look and laid one continuous ground under the network (N7)](docs/changelog/2026-11.md#2026-11-22--gave-each-queens-network-road-its-own-roadside-look-and-laid-one-continuous-ground-under-the-network-n7)
- 2026-11-22 — [Built the Queens network landmarks: gas station, CIP stone arch, Astoria and Jamaica underpasses, LaGuardia, Citi Field, Kew Gardens steel and the Throgs Neck (N8)](docs/changelog/2026-11.md#2026-11-22--built-the-queens-network-landmarks-gas-station-cip-stone-arch-astoria-and-jamaica-underpasses-laguardia-citi-field-kew-gardens-steel-and-the-throgs-neck-n8)
- 2026-11-22 — [Made the HUD and minimap follow the car onto every Queens network road (N9)](docs/changelog/2026-11.md#2026-11-22--made-the-hud-and-minimap-follow-the-car-onto-every-queens-network-road-n9)
- 2026-11-25 — [Made the test suite pass on Linux x86_64 and pointed CI at an Ubuntu release LunarG supports (BP-20)](docs/changelog/2026-11.md#2026-11-25--made-the-test-suite-pass-on-linux-x86_64-and-pointed-ci-at-an-ubuntu-release-lunarg-supports-bp-20)
- 2026-11-25 — [Pinned ImGuizmo to a commit that exists, fixing the debug-UI CMake build on Linux (BP-04)](docs/changelog/2026-11.md#2026-11-25--pinned-imguizmo-to-a-commit-that-exists-fixing-the-debug-ui-cmake-build-on-linux-bp-04)
- 2026-11-26 — [BP-06: double frame clock, clamped SWISH_TOD/SWISH_HELI, non-negative time-of-day wrap](docs/changelog/2026-11.md#2026-11-26--bp-06-double-frame-clock-clamped-swish_todswish_heli-non-negative-time-of-day-wrap)
- 2026-11-26 — [BP-07/BP-08: script hardening (glslc order, spirv-val exit, quoting) and one compile of the scene sources](docs/changelog/2026-11.md#2026-11-26--bp-07bp-08-script-hardening-glslc-order-spirv-val-exit-quoting-and-one-compile-of-the-scene-sources)
- 2026-11-26 — [BP-09 (part): halton/polyline guards, strict road baker with atomic write, texture loader skips unreferenced files](docs/changelog/2026-11.md#2026-11-26--bp-09-part-haltonpolyline-guards-strict-road-baker-with-atomic-write-texture-loader-skips-unreferenced-files)
- 2026-11-26 — [CA-03: keyboard counter-steer assist now inverts the bicycle model's own slip](docs/changelog/2026-11.md#2026-11-26--ca-03-keyboard-counter-steer-assist-now-inverts-the-bicycle-models-own-slip)
- 2026-11-26 — [QN-05: LIE rises onto the Long Island City viaduct and holds a level cut to the BQE](docs/changelog/2026-11.md#2026-11-26--qn-05-lie-rises-onto-the-long-island-city-viaduct-and-holds-a-level-cut-to-the-bqe)
- 2026-11-26 — [Visual bug batch 1: lamps, tunnel grass, contrast crush, bloom, mipmaps, ozone, pacing, LIE viaduct](docs/changelog/2026-11.md#2026-11-26--visual-bug-batch-1-lamps-tunnel-grass-contrast-crush-bloom-mipmaps-ozone-pacing-lie-viaduct)
- 2026-11-26 — [LIE viaduct piers and cut walls (FV-12, FV-13)](docs/changelog/2026-11.md#2026-11-26--lie-viaduct-piers-and-cut-walls-fv-12-fv-13)
- 2026-11-26 — [Building facades: window grid and textured brick/concrete (VR-12)](docs/changelog/2026-11.md#2026-11-26--building-facades-window-grid-and-textured-brickconcrete-vr-12)
- 2026-11-26 — [City blocks in western Queens (VR-10)](docs/changelog/2026-11.md#2026-11-26--city-blocks-in-western-queens-vr-10)
- 2026-11-26 — [Real roadside trees with a card far LOD (VR-11)](docs/changelog/2026-11.md#2026-11-26--real-roadside-trees-with-a-card-far-lod-vr-11)
- 2026-11-26 — [Glossy car paint: Metallic finish and a full clear coat (VR-13)](docs/changelog/2026-11.md#2026-11-26--glossy-car-paint-metallic-finish-and-a-full-clear-coat-vr-13)
- 2026-11-26 — [Car contact shadow and clean shadow edge (FV-08, VR-14)](docs/changelog/2026-11.md#2026-11-26--car-contact-shadow-and-clean-shadow-edge-fv-08-vr-14)
- 2026-11-26 — [Noon shadow fill and brake-lamp road glow (FV-31, FV-19)](docs/changelog/2026-11.md#2026-11-26--noon-shadow-fill-and-brake-lamp-road-glow-fv-31-fv-19)
- 2026-11-26 — [Release build gets the realism look (batch 4A, VR-09 part)](docs/changelog/2026-11.md#2026-11-26--release-build-gets-the-realism-look-batch-4a-vr-09-part)
- 2026-11-26 — [Release build gets SSAO, TAA and the full world (batch 4B, VR-09)](docs/changelog/2026-11.md#2026-11-26--release-build-gets-ssao-taa-and-the-full-world-batch-4b-vr-09)
- 2026-11-26 — [Realism pass write-up and nice-to-have ideas folder](docs/changelog/2026-11.md#2026-11-26--realism-pass-write-up-and-nice-to-have-ideas-folder)
- 2026-11-26 — [Research folder for NPC traffic and police pursuit AI](docs/changelog/2026-11.md#2026-11-26--research-folder-for-npc-traffic-and-police-pursuit-ai)
- 2026-11-26 — [Traffic research round 2: player evidence, Tesla/Waymo, ranked ideas, roadmap, cinematic guide](docs/changelog/2026-11.md#2026-11-26--traffic-research-round-2-player-evidence-teslawaymo-ranked-ideas-roadmap-cinematic-guide)
- 2026-11-26 — [Rain guide: 36-page PDF with maths, diagrams and example code, plus twelve build steps](docs/changelog/2026-11.md#2026-11-26--rain-guide-36-page-pdf-with-maths-diagrams-and-example-code-plus-twelve-build-steps)
- 2026-11-26 — [Replay research: multi-camera replays, drone mode and a follow-me camera](docs/changelog/2026-11.md#2026-11-26--replay-research-multi-camera-replays-drone-mode-and-a-follow-me-camera)
- 2026-11-27 — [Workbook: 29 hand-work tasks for rain and a renderer redo](docs/changelog/2026-11.md#2026-11-27--workbook-29-hand-work-tasks-for-rain-and-a-renderer-redo)
- 2026-11-27 — [Workbook: Obsidian callouts, tick boxes, interview nuggets, fundamentals links, Arch sync](docs/changelog/2026-11.md#2026-11-27--workbook-obsidian-callouts-tick-boxes-interview-nuggets-fundamentals-links-arch-sync)
- 2026-11-27 — [Arch screenshot script for the owner (`scripts/arch/shot.sh`)](docs/changelog/2026-11.md#2026-11-27--arch-screenshot-script-for-the-owner-scriptsarchshotsh)
- 2026-11-27 — [Project ambition: papers library, Reddit to-do and the GTA-style traffic page](docs/changelog/2026-11.md#2026-11-27--project-ambition-papers-library-reddit-to-do-and-the-gta-style-traffic-page)
- 2026-11-27 — [Project ambition 2: police that hunt like GTA VI](docs/changelog/2026-11.md#2026-11-27--project-ambition-2-police-that-hunt-like-gta-vi)
- 2026-11-27 — [Project ambition 3: chases that look like Need for Speed Hot Pursuit](docs/changelog/2026-11.md#2026-11-27--project-ambition-3-chases-that-look-like-need-for-speed-hot-pursuit)
- 2026-11-27 — [Project ambition 4: rain like Project Cars, and a context to-do for the owner](docs/changelog/2026-11.md#2026-11-27--project-ambition-4-rain-like-project-cars-and-a-context-to-do-for-the-owner)
- 2026-11-27 — [Project ambition 5: how GTA VI holds 30 fps, and what that means for Swish](docs/changelog/2026-11.md#2026-11-27--project-ambition-5-how-gta-vi-holds-30-fps-and-what-that-means-for-swish)
- 2026-11-27 — [Project ambition 6: what players and reviewers say](docs/changelog/2026-11.md#2026-11-27--project-ambition-6-what-players-and-reviewers-say)
- 2026-11-27 — [Project ambition: the 27-page deep-dive PDF](docs/changelog/2026-11.md#2026-11-27--project-ambition-the-27-page-deep-dive-pdf)
- 2026-11-27 — [Project ambition: the interactive hub artifact](docs/changelog/2026-11.md#2026-11-27--project-ambition-the-interactive-hub-artifact)
- 2026-11-27 — [Audit round 5: six findings in the code changed since 94b9a8b](docs/changelog/2026-11.md#2026-11-27--audit-round-5-six-findings-in-the-code-changed-since-94b9a8b)
- 2026-11-27 — [Fixed facade windows sliding at an origin rebase (VR-15) and `snap.sh` with no settings (BP-21)](docs/changelog/2026-11.md#2026-11-27--fixed-facade-windows-sliding-at-an-origin-rebase-vr-15-and-snapsh-with-no-settings-bp-21)
- 2026-11-27 — [Added colored logs: LogManager, abstract-factory outputs, five channels, and globbed utils tests](docs/changelog/2026-11.md#2026-11-27--added-colored-logs-logmanager-abstract-factory-outputs-five-channels-and-globbed-utils-tests)
- 2026-11-27 — [Sync script covers `docs/project-ambition`, and `both` no longer drops the Mac file list](docs/changelog/2026-11.md#2026-11-27--sync-script-covers-docsproject-ambition-and-both-no-longer-drops-the-mac-file-list)
- 2026-11-27 — [Car build kit: a blockout builder, a GLB validator, six skills and four car agents](docs/changelog/2026-11.md#2026-11-27--car-build-kit-a-blockout-builder-a-glb-validator-six-skills-and-four-car-agents)
- 2026-11-27 — [Car build kit: a re-rig script for downloaded cars, first run on the Civic Type R EK9](docs/changelog/2026-11.md#2026-11-27--car-build-kit-a-re-rig-script-for-downloaded-cars-first-run-on-the-civic-type-r-ek9)
- 2026-11-27 — [Civic Type R EK9: its own front-wheel-drive physics profile and a turning steering wheel](docs/changelog/2026-11.md#2026-11-27--civic-type-r-ek9-its-own-front-wheel-drive-physics-profile-and-a-turning-steering-wheel)
- 2026-11-27 — [Car build kit: a body repair script for torn AI-generated cars, first pass on the police Durango](docs/changelog/2026-11.md#2026-11-27--car-build-kit-a-body-repair-script-for-torn-ai-generated-cars-first-pass-on-the-police-durango)
- 2026-11-27 — [Car build kit: a wheel builder, used on the police Durango](docs/changelog/2026-11.md#2026-11-27--car-build-kit-a-wheel-builder-used-on-the-police-durango)
- 2026-11-27 — [Fixed untextured car materials drawing white; police Durango loads in Swish](docs/changelog/2026-11.md#2026-11-27--fixed-untextured-car-materials-drawing-white-police-durango-loads-in-swish)
- 2026-11-27 — [Police Durango cabin: a lining made from the body, two-sided window seals, a one-command rebuild](docs/changelog/2026-11.md#2026-11-27--police-durango-cabin-a-lining-made-from-the-body-two-sided-window-seals-a-one-command-rebuild)
- 2026-11-27 — [Police Durango light kit, and a workspace setting for Arch screenshots](docs/changelog/2026-11.md#2026-11-27--police-durango-light-kit-and-a-workspace-setting-for-arch-screenshots)
- 2026-11-27 — [Car build kit: a `car-repair` skill](docs/changelog/2026-11.md#2026-11-27--car-build-kit-a-car-repair-skill)
- 2026-11-27 — [Police Durango: dashboard and steering wheel no longer drawn as solid metal](docs/changelog/2026-11.md#2026-11-27--police-durango-dashboard-and-steering-wheel-no-longer-drawn-as-solid-metal)
- 2026-11-27 — [Police Durango cockpit: the shell's hidden interior removed, the owner's steering wheel fitted](docs/changelog/2026-11.md#2026-11-27--police-durango-cockpit-the-shells-hidden-interior-removed-the-owners-steering-wheel-fitted)
- 2026-11-27 — [Durango SRT Hellcat: its own physics profile and dial calibration; new dashboard and a larger wheel](docs/changelog/2026-11.md#2026-11-27--durango-srt-hellcat-its-own-physics-profile-and-dial-calibration-new-dashboard-and-a-larger-wheel)
- 2026-11-27 — [Drive log into SQLite; Durango steering wheel matched to reference photos](docs/changelog/2026-11.md#2026-11-27--drive-log-into-sqlite-durango-steering-wheel-matched-to-reference-photos)
- 2026-11-28 — [Claude Code cloud sessions: shared .claude tracked, caveman/ponytail/grilling plugins enabled](docs/changelog/2026-11.md#2026-11-28--claude-code-cloud-sessions-shared-claude-tracked-cavemanponytailgrilling-plugins-enabled)
- 2026-11-28 — [Mapped the Meshy concept shots onto the Vulkan passes that can reach them](docs/changelog/2026-11.md#2026-11-28--mapped-the-meshy-concept-shots-onto-the-vulkan-passes-that-can-reach-them)
- 2026-11-28 — [Split open work into the owner's workbook and Claude's queue; ticked stale boxes](docs/changelog/2026-11.md#2026-11-28--split-open-work-into-the-owners-workbook-and-claudes-queue-ticked-stale-boxes)

### 2026-10 (21 entries)

- 2026-10-19 — [Made asset paths relocatable and added a macOS test-bundle script for friends](docs/changelog/2026-10.md#2026-10-19--made-asset-paths-relocatable-and-added-a-macos-test-bundle-script-for-friends)
- 2026-10-25 — [Extended the look-dev road beyond the visible horizon](docs/changelog/2026-10.md#2026-10-25--extended-the-look-dev-road-beyond-the-visible-horizon)
- 2026-10-17 — [Added the typed-C++ utils: Concepts, Quantity, Fsm, Angle](docs/changelog/2026-10.md#2026-10-17--added-the-typed-c-utils-concepts-quantity-fsm-angle)
- 2026-10-17 — [Rigged 993 Carrera RS is now the default car](docs/changelog/2026-10.md#2026-10-17--rigged-993-carrera-rs-is-now-the-default-car)
- 2026-10-16 — [Realism learning plan: course doc, stub headers, hidden learning tests; clearcoat docs corrected](docs/changelog/2026-10.md#2026-10-16--realism-learning-plan-course-doc-stub-headers-hidden-learning-tests-clearcoat-docs-corrected)
- 2026-10-12 — [Rigged 993 Carrera RS: named-rig loader, per-car physics, wheels, wipers, needles](docs/changelog/2026-10.md#2026-10-12--rigged-993-carrera-rs-named-rig-loader-per-car-physics-wheels-wipers-needles)
- 2026-10-11 — [Merged everything into `debug-ui`: upstream fixes, Ch01 work, rigged Porsche asset](docs/changelog/2026-10.md#2026-10-11--merged-everything-into-debug-ui-upstream-fixes-ch01-work-rigged-porsche-asset)
- 2026-10-11 — [Replaced `#define private public` in the golden car test with a friend test accessor](docs/changelog/2026-10.md#2026-10-11--replaced-define-private-public-in-the-golden-car-test-with-a-friend-test-accessor)
- 2026-10-11 — [P0.3 Build: scene_core / utils targets, shared warnings, CI hygiene](docs/changelog/2026-10.md#2026-10-11--p03-build-scene_core--utils-targets-shared-warnings-ci-hygiene)
- 2026-10-11 — [P0.5 doc drift: Units.h test path, golden README, rule 9, `rel`/`NOREL`, symbol refs, utils plan restored](docs/changelog/2026-10.md#2026-10-11--p05-doc-drift-unitsh-test-path-golden-readme-rule-9-relnorel-symbol-refs-utils-plan-restored)
- 2026-10-10 — [Car lights S1–S3: headlight / tail / brake spot lights (debug-only)](docs/changelog/2026-10.md#2026-10-10--car-lights-s1s3-headlight--tail--brake-spot-lights-debug-only)
- 2026-10-10 — [Stub 6-DOF rigid-body chassis on four spring-damper wheel contacts (debug-only, bicycle stays default)](docs/changelog/2026-10.md#2026-10-10--stub-6-dof-rigid-body-chassis-on-four-spring-damper-wheel-contacts-debug-only-bicycle-stays-default)
- 2026-10-10 — [Driving realism tools (input seam, telemetry/replay, physics bench)](docs/changelog/2026-10.md#2026-10-10--driving-realism-tools-input-seam-telemetryreplay-physics-bench)
- 2026-10-10 — [Car rain interactions stub: per-wheel spray, wet-lens model, slip visual hooks (debug-only)](docs/changelog/2026-10.md#2026-10-10--car-rain-interactions-stub-per-wheel-spray-wet-lens-model-slip-visual-hooks-debug-only)
- 2026-10-10 — [Stub Vulkan render tools: GPU profiler, frame capture, shader hot-reload, pass declarations](docs/changelog/2026-10.md#2026-10-10--stub-vulkan-render-tools-gpu-profiler-frame-capture-shader-hot-reload-pass-declarations)
- 2026-10-10 — [Pass resource declarations and shader hot-reload stub](docs/changelog/2026-10.md#2026-10-10--pass-resource-declarations-and-shader-hot-reload-stub)
- 2026-10-03 — [Hellcat car profile: `load_car` now loads and renders `assets/Charger/hellcat_car.glb`](docs/changelog/2026-10.md#2026-10-03--hellcat-car-profile-load_car-now-loads-and-renders-assetschargerhellcat_carglb)
- 2026-10-01 — [Quick fixes before the typed-C++ refactor: input/edit-mode, weather, resize, GLFW teardown](docs/changelog/2026-10.md#2026-10-01--quick-fixes-before-the-typed-c-refactor-inputedit-mode-weather-resize-glfw-teardown)
- 2026-10-01 — [C++23: language standard bumped from C++20, nothing else changed](docs/changelog/2026-10.md#2026-10-01--c23-language-standard-bumped-from-c20-nothing-else-changed)
- 2026-10-01 — [Typed-C++ tutorial: index and M1 chapters 01-12, plus doc drift fixes](docs/changelog/2026-10.md#2026-10-01--typed-c-tutorial-index-and-m1-chapters-01-12-plus-doc-drift-fixes)
- 2026-10-25 — [Added a detached live lighting workbench](docs/changelog/2026-10.md#2026-10-25--added-a-detached-live-lighting-workbench)

### 2026-09 (7 entries)

- 2026-09-29 — [Archive reorganisation: stale docs and local-only bulk moved to archive/](docs/changelog/2026-09.md#2026-09-29--archive-reorganisation-stale-docs-and-local-only-bulk-moved-to-archive)
- 2026-09-29 — [Coding and feature rulesets, clangd fix](docs/changelog/2026-09.md#2026-09-29--coding-and-feature-rulesets-clangd-fix)
- 2026-09-29 — [Follow-ups: pass registry, dynamic rendering, validation clean, puddle fix, patterns](docs/changelog/2026-09.md#2026-09-29--follow-ups-pass-registry-dynamic-rendering-validation-clean-puddle-fix-patterns)
- 2026-09-29 — [Deep clean: split god files, topic-organised utils, rooted includes, vkx barriers, repo guardrails](docs/changelog/2026-09.md#2026-09-29--deep-clean-split-god-files-topic-organised-utils-rooted-includes-vkx-barriers-repo-guardrails)
- 2026-09-29 — [Cleanup Phase 0 and 1: safety-net tests, glob-based build, split changelog, agent roster](docs/changelog/2026-09.md#2026-09-29--cleanup-phase-0-and-1-safety-net-tests-glob-based-build-split-changelog-agent-roster)
- 2026-09-29 — [Repo docs cleanup: slim CLAUDE.md, repo map, recipes, split changelog](docs/changelog/2026-09.md#2026-09-29--repo-docs-cleanup-slim-claudemd-repo-map-recipes-split-changelog)
- 2026-09-29 — [Flipped project to C++20](docs/changelog/2026-09.md#2026-09-29--flipped-project-to-c20)

### 2026-08 (22 entries)

- 2026-08-23 — [Phase 2: the car now genuinely loses control on standing water (hydroplane spin-out)](docs/changelog/2026-08.md#2026-08-23--phase-2-the-car-now-genuinely-loses-control-on-standing-water-hydroplane-spin-out)
- 2026-08-23 — [Phase 3a: replaced the endless fictional treadmill with the real, compacted Long Island Expressway](docs/changelog/2026-08.md#2026-08-23--phase-3a-replaced-the-endless-fictional-treadmill-with-the-real-compacted-long-island-expressway)
- 2026-08-23 — [Phase 1: retargeted the car to a 911 Turbo S (AWD) — 0-60 in 2.758 s, emergently](docs/changelog/2026-08.md#2026-08-23--phase-1-retargeted-the-car-to-a-911-turbo-s-awd--0-60-in-2758-s-emergently)
- 2026-08-23 — [Per-object velocity buffer for TAA/motion blur](docs/changelog/2026-08.md#2026-08-23--per-object-velocity-buffer-for-taamotion-blur)
- 2026-08-23 — [Clearcoat + flake car paint BRDF](docs/changelog/2026-08.md#2026-08-23--clearcoat--flake-car-paint-brdf)
- 2026-08-23 — [AI-generated modular car asset pipeline plan (docs only)](docs/changelog/2026-08.md#2026-08-23--ai-generated-modular-car-asset-pipeline-plan-docs-only)
- 2026-08-21 — [Open EB wall at intro exit; lift ramp asphalt](docs/changelog/2026-08.md#2026-08-21--open-eb-wall-at-intro-exit-lift-ramp-asphalt)
- 2026-08-21 — [Chase closer + helicopter follow-orbit; exit earlier](docs/changelog/2026-08.md#2026-08-21--chase-closer--helicopter-follow-orbit-exit-earlier)
- 2026-08-21 — [Intro exit Street View polish (gore, gantry, trees, drivability)](docs/changelog/2026-08.md#2026-08-21--intro-exit-street-view-polish-gore-gantry-trees-drivability)
- 2026-08-21 — [Camera presets (chase, helicopter, roof, …)](docs/changelog/2026-08.md#2026-08-21--camera-presets-chase-helicopter-roof-)
- 2026-08-21 — [Weather presets from HDRI skies (G to cycle)](docs/changelog/2026-08.md#2026-08-21--weather-presets-from-hdri-skies-g-to-cycle)
- 2026-08-21 — [Fix car leather IBL faceting (wrong roughness channel + sRGB ORM)](docs/changelog/2026-08.md#2026-08-21--fix-car-leather-ibl-faceting-wrong-roughness-channel--srgb-orm)
- 2026-08-21 — [Real HDRI IBL for sky, car, and asphalt reflections](docs/changelog/2026-08.md#2026-08-21--real-hdri-ibl-for-sky-car-and-asphalt-reflections)
- 2026-08-15 — [Cockpit camera now has FOV kick, camera shake, and inertial follow (issue 5's motion half) — **release-visible**](docs/changelog/2026-08.md#2026-08-15--cockpit-camera-now-has-fov-kick-camera-shake-and-inertial-follow-issue-5s-motion-half--release-visible)
- 2026-08-15 — [Added a debug-gated speed/telemetry HUD (issue 5's readout half)](docs/changelog/2026-08.md#2026-08-15--added-a-debug-gated-speedtelemetry-hud-issue-5s-readout-half)
- 2026-08-15 — [Wet roads now cost grip, and the car can hydroplane on standing water](docs/changelog/2026-08.md#2026-08-15--wet-roads-now-cost-grip-and-the-car-can-hydroplane-on-standing-water)
- 2026-08-15 — [Replaced the flat power curve with a real engine torque curve + 7-speed PDK-style automatic gearbox](docs/changelog/2026-08.md#2026-08-15--replaced-the-flat-power-curve-with-a-real-engine-torque-curve--7-speed-pdk-style-automatic-gearbox)
- 2026-08-15 — [Retargeted vehicle physics from 992 Turbo S to 992 GT3 Touring; traction model AWD → RWD with longitudinal load transfer](docs/changelog/2026-08.md#2026-08-15--retargeted-vehicle-physics-from-992-turbo-s-to-992-gt3-touring-traction-model-awd--rwd-with-longitudinal-load-transfer)
- 2026-08-15 — [Wheel Phase B: four-corner quarter-car suspension (visual-only), retuned to GT3 ride rates](docs/changelog/2026-08.md#2026-08-15--wheel-phase-b-four-corner-quarter-car-suspension-visual-only-retuned-to-gt3-ride-rates)
- 2026-08-15 — [Fixed exterior over-exposure and magenta highlight cast; windshield now transmits sky and sun; tire spray reads as droplets rather than fog](docs/changelog/2026-08.md#2026-08-15--fixed-exterior-over-exposure-and-magenta-highlight-cast-windshield-now-transmits-sky-and-sun-tire-spray-reads-as-droplets-rather-than-fog)
- 2026-08-05 — [Added docs/lessons-from-chrono/: 10-part deep dive mapping Project Chrono's vehicle dynamics onto swish](docs/changelog/2026-08.md#2026-08-05--added-docslessons-from-chrono-10-part-deep-dive-mapping-project-chronos-vehicle-dynamics-onto-swish)
- 2026-08-02 — [Split Types.h into per-library type headers under utils/types/](docs/changelog/2026-08.md#2026-08-02--split-typesh-into-per-library-type-headers-under-utilstypes)

### 2026-07 (56 entries)

- 2026-07-28 — [Documentation audit: corrected the stale "four paused GPU features" brief and documented the endless-road subsystem](docs/changelog/2026-07.md#2026-07-28--documentation-audit-corrected-the-stale-four-paused-gpu-features-brief-and-documented-the-endless-road-subsystem)
- 2026-07-24 — [Wheel articulation Phase A: all four road wheels spin with speed, fronts steer with input](docs/changelog/2026-07.md#2026-07-24--wheel-articulation-phase-a-all-four-road-wheels-spin-with-speed-fronts-steer-with-input)
- 2026-07-24 — [Wheel & tire articulation: four-agent planning pass (docs only)](docs/changelog/2026-07.md#2026-07-24--wheel--tire-articulation-four-agent-planning-pass-docs-only)
- 2026-07-18 — [Source-registry CI self-test; scaffolded RoadGeometry + Treadmill modules](docs/changelog/2026-07.md#2026-07-18--source-registry-ci-self-test-scaffolded-roadgeometry--treadmill-modules)
- 2026-07-18 — [Module scaffolding auto-registers in CMake; `make prune` removes dead sources](docs/changelog/2026-07.md#2026-07-18--module-scaffolding-auto-registers-in-cmake-make-prune-removes-dead-sources)
- 2026-07-18 — [clangd IDE tooling: root `.clangd` config pointing at build/ compile DB](docs/changelog/2026-07.md#2026-07-18--clangd-ide-tooling-root-clangd-config-pointing-at-build-compile-db)
- 2026-07-05 — [Baked the debug-tuned `lie` preset into the release (`make run`) build](docs/changelog/2026-07.md#2026-07-05--baked-the-debug-tuned-lie-preset-into-the-release-make-run-build)
- 2026-07-05 — [Drivable interchanges: ribbon-follower + ramp to the frontage road (Layer 4)](docs/changelog/2026-07.md#2026-07-05--drivable-interchanges-ribbon-follower--ramp-to-the-frontage-road-layer-4)
- 2026-07-05 — [Elevated diamond interchanges (endless-road Layer 4, geometry)](docs/changelog/2026-07.md#2026-07-05--elevated-diamond-interchanges-endless-road-layer-4-geometry)
- 2026-07-05 — [Ribbon primitive + guided EB↔WB crossover (endless-road Layer 3)](docs/changelog/2026-07.md#2026-07-05--ribbon-primitive--guided-ebwb-crossover-endless-road-layer-3)
- 2026-07-05 — [Continuous service roads, both sides (endless-road Layer 2)](docs/changelog/2026-07.md#2026-07-05--continuous-service-roads-both-sides-endless-road-layer-2)
- 2026-07-05 — [Endless road: streaming chunks + origin-rebase treadmill (Layer 1)](docs/changelog/2026-07.md#2026-07-05--endless-road-streaming-chunks--origin-rebase-treadmill-layer-1)
- 2026-07-05 — [Per-draw distance + frustum culling (endless-road Layer 0)](docs/changelog/2026-07.md#2026-07-05--per-draw-distance--frustum-culling-endless-road-layer-0)
- 2026-07-04 — [Depth-of-field post-process pass (debug-only)](docs/changelog/2026-07.md#2026-07-04--depth-of-field-post-process-pass-debug-only)
- 2026-07-04 — [Davit lamps + real overpasses (Phase 2c): curved mast arms, bridge piers + fascia](docs/changelog/2026-07.md#2026-07-04--davit-lamps--real-overpasses-phase-2c-curved-mast-arms-bridge-piers--fascia)
- 2026-07-04 — [W-beam guardrail (Phase 2b): posts + corrugated rail on the WB shoulder](docs/changelog/2026-07.md#2026-07-04--w-beam-guardrail-phase-2b-posts--corrugated-rail-on-the-wb-shoulder)
- 2026-07-04 — [Richer clear-blue sky (Phase 3): kill the lilac cast, deepen the azure](docs/changelog/2026-07.md#2026-07-04--richer-clear-blue-sky-phase-3-kill-the-lilac-cast-deepen-the-azure)
- 2026-07-04 — [Glen Cove-area LIE signage: FHWA guide signs, exit tabs, I-495 shield, pull-through gantry](docs/changelog/2026-07.md#2026-07-04--glen-cove-area-lie-signage-fhwa-guide-signs-exit-tabs-i-495-shield-pull-through-gantry)
- 2026-07-04 — [See down the whole road: extended draw distance + always-on aerial haze](docs/changelog/2026-07.md#2026-07-04--see-down-the-whole-road-extended-draw-distance--always-on-aerial-haze)
- 2026-07-03 — [Sky reworked to match the LIE references; cabin lifted so it isn't crushed vs the sky](docs/changelog/2026-07.md#2026-07-03--sky-reworked-to-match-the-lie-references-cabin-lifted-so-it-isnt-crushed-vs-the-sky)
- 2026-07-03 — [Reverse-Z depth: kills distant z-fighting flicker on the barriers](docs/changelog/2026-07.md#2026-07-03--reverse-z-depth-kills-distant-z-fighting-flicker-on-the-barriers)
- 2026-07-03 — [Road spray reads as turbulent mist, not a solid fog blob](docs/changelog/2026-07.md#2026-07-03--road-spray-reads-as-turbulent-mist-not-a-solid-fog-blob)
- 2026-07-03 — [Fixed the car/steering-wheel-crest distortion far down the road (camera-relative rendering)](docs/changelog/2026-07.md#2026-07-03--fixed-the-carsteering-wheel-crest-distortion-far-down-the-road-camera-relative-rendering)
- 2026-07-03 — [Fixed the washed-out "1995-game" look: AgX was double-gamma-encoded](docs/changelog/2026-07.md#2026-07-03--fixed-the-washed-out-1995-game-look-agx-was-double-gamma-encoded)
- 2026-07-03 — [Realism: SSR now ships on the wet road](docs/changelog/2026-07.md#2026-07-03--realism-ssr-now-ships-on-the-wet-road)
- 2026-07-03 — [Realism: sharper IBL reflections (quality crank #1)](docs/changelog/2026-07.md#2026-07-03--realism-sharper-ibl-reflections-quality-crank-1)
- 2026-07-03 — [4× framerate from an optimized build + TAA quality fix](docs/changelog/2026-07.md#2026-07-03--4-framerate-from-an-optimized-build--taa-quality-fix)
- 2026-07-03 — [TAA + per-pixel motion blur (deferred GPU feature 4 of 4, debug-gated)](docs/changelog/2026-07.md#2026-07-03--taa--per-pixel-motion-blur-deferred-gpu-feature-4-of-4-debug-gated)
- 2026-07-03 — [Road puddles + GPU compute road-spray (deferred GPU feature 3 of 4)](docs/changelog/2026-07.md#2026-07-03--road-puddles--gpu-compute-road-spray-deferred-gpu-feature-3-of-4)
- 2026-07-03 — [Real prefiltered-cubemap IBL, baked from the procedural sky (deferred GPU feature 2 of 4)](docs/changelog/2026-07.md#2026-07-03--real-prefiltered-cubemap-ibl-baked-from-the-procedural-sky-deferred-gpu-feature-2-of-4)
- 2026-07-03 — [God-rays / volumetric light shafts (deferred GPU feature 1 of 4)](docs/changelog/2026-07.md#2026-07-03--god-rays--volumetric-light-shafts-deferred-gpu-feature-1-of-4)
- 2026-07-03 — [Glossary realism-pass sync + SSAA checkbox reconciled + stale CSM comment fixed](docs/changelog/2026-07.md#2026-07-03--glossary-realism-pass-sync--ssaa-checkbox-reconciled--stale-csm-comment-fixed)
- 2026-07-02 — [Documentation pass: debug-UI + realism docs, 9 diagrams, project CLAUDE.md, wow-factor roadmap](docs/changelog/2026-07.md#2026-07-02--documentation-pass-debug-ui--realism-docs-9-diagrams-project-claudemd-wow-factor-roadmap)
- 2026-07-02 — [Fixed steering axis-correction to reorient the whole wheel (not just the spin axis)](docs/changelog/2026-07.md#2026-07-02--fixed-steering-axis-correction-to-reorient-the-whole-wheel-not-just-the-spin-axis)
- 2026-07-02 — [Steering gizmo: pitch/roll/quaternion spin-axis calibration](docs/changelog/2026-07.md#2026-07-02--steering-gizmo-pitchrollquaternion-spin-axis-calibration)
- 2026-07-02 — [Added auto-exposure (eye adaptation) driving the composite exposure](docs/changelog/2026-07.md#2026-07-02--added-auto-exposure-eye-adaptation-driving-the-composite-exposure)
- 2026-07-02 — [Added a steering-wheel gizmo + angle override to pose/fix the wheel](docs/changelog/2026-07.md#2026-07-02--added-a-steering-wheel-gizmo--angle-override-to-posefix-the-wheel)
- 2026-07-02 — [Added a transform gizmo (ImGuizmo) to orient the sun by dragging](docs/changelog/2026-07.md#2026-07-02--added-a-transform-gizmo-imguizmo-to-orient-the-sun-by-dragging)
- 2026-07-02 — [Added a per-material debug editor (live metalness / roughness / colour per slot)](docs/changelog/2026-07.md#2026-07-02--added-a-per-material-debug-editor-live-metalness--roughness--colour-per-slot)
- 2026-07-02 — [Added SSR (screen-space reflections), tunable in the debug UI](docs/changelog/2026-07.md#2026-07-02--added-ssr-screen-space-reflections-tunable-in-the-debug-ui)
- 2026-07-01 — [Split-sum IBL: real environment lighting from the procedural sky](docs/changelog/2026-07.md#2026-07-01--split-sum-ibl-real-environment-lighting-from-the-procedural-sky)
- 2026-07-01 — [Replaced the single sun shadow map with 3-cascade shadow maps (CSM)](docs/changelog/2026-07.md#2026-07-01--replaced-the-single-sun-shadow-map-with-3-cascade-shadow-maps-csm)
- 2026-07-01 — [Enabled SSAO (screen-space ambient occlusion), tunable in the debug UI](docs/changelog/2026-07.md#2026-07-01--enabled-ssao-screen-space-ambient-occlusion-tunable-in-the-debug-ui)
- 2026-07-01 — [Made the last debug knobs live: dynamic shadow depth-bias, rain streak length, and SSAA rescale](docs/changelog/2026-07.md#2026-07-01--made-the-last-debug-knobs-live-dynamic-shadow-depth-bias-rain-streak-length-and-ssaa-rescale)
- 2026-07-01 — [Added named TOML preset save/load to the debug UI (persist a tuned look)](docs/changelog/2026-07.md#2026-07-01--added-named-toml-preset-saveload-to-the-debug-ui-persist-a-tuned-look)
- 2026-07-01 — [Made the Sky/Fog/Reflection/Shadow/Wet debug sliders live via a scene-params UBO (set 3)](docs/changelog/2026-07.md#2026-07-01--made-the-skyfogreflectionshadowwet-debug-sliders-live-via-a-scene-params-ubo-set-3)
- 2026-07-01 — [Added SSAA (internal supersampling) by splitting render vs swap extents](docs/changelog/2026-07.md#2026-07-01--added-ssaa-internal-supersampling-by-splitting-render-vs-swap-extents)
- 2026-07-01 — [Wired single (non-cascaded) sun shadow mapping into the deferred pipeline](docs/changelog/2026-07.md#2026-07-01--wired-single-non-cascaded-sun-shadow-mapping-into-the-deferred-pipeline)
- 2026-07-01 — [Clear-day weather preset + sky reflections (Blender-look realism, part 1)](docs/changelog/2026-07.md#2026-07-01--clear-day-weather-preset--sky-reflections-blender-look-realism-part-1)
- 2026-07-01 — [Interior over-exposure, take 2: exclude the whole car + depth-resolved fog + inverse-square lights](docs/changelog/2026-07.md#2026-07-01--interior-over-exposure-take-2-exclude-the-whole-car--depth-resolved-fog--inverse-square-lights)
- 2026-07-01 — [Persistent `VkPipelineCache` (Room-for-Improvement G-P2-1)](docs/changelog/2026-07.md#2026-07-01--persistent-vkpipelinecache-room-for-improvement-g-p2-1)
- 2026-07-01 — [Removed dead code: unused `RenderPass` class + GLAD (Room-for-Improvement S-P1-1)](docs/changelog/2026-07.md#2026-07-01--removed-dead-code-unused-renderpass-class--glad-room-for-improvement-s-p1-1)
- 2026-07-01 — [Fixed rain-on interior over-exposure (wettable mask, cabin excluded from wet effects)](docs/changelog/2026-07.md#2026-07-01--fixed-rain-on-interior-over-exposure-wettable-mask-cabin-excluded-from-wet-effects)
- 2026-07-01 — [VMA sub-allocator + move-only RAII GPU handles (P0 #10)](docs/changelog/2026-07.md#2026-07-01--vma-sub-allocator--move-only-raii-gpu-handles-p0-10)
- 2026-07-01 — [App owns subsystems via unique_ptr (deterministic, exception-safe teardown) (P0 #11, part 1)](docs/changelog/2026-07.md#2026-07-01--app-owns-subsystems-via-unique_ptr-deterministic-exception-safe-teardown-p0-11-part-1)
- 2026-07-01 — [Dynamic bicycle + saturating tire model with a real grip limit (P0 #4)](docs/changelog/2026-07.md#2026-07-01--dynamic-bicycle--saturating-tire-model-with-a-real-grip-limit-p0-4)

### 2026-06 (23 entries)

- 2026-06-30 — [Removed the dead raw `ResourceManager` allocation path (P0 #11, part 2)](docs/changelog/2026-06.md#2026-06-30--removed-the-dead-raw-resourcemanager-allocation-path-p0-11-part-2)
- 2026-06-30 — [Migrated WindshieldRainPass buffers + images to VMA-backed RAII (P0 #10, last consumer)](docs/changelog/2026-06.md#2026-06-30--migrated-windshieldrainpass-buffers--images-to-vma-backed-raii-p0-10-last-consumer)
- 2026-06-30 — [Migrated PostProcessManager images to VMA-backed `GpuImage` (P0 #10, finishing consumer)](docs/changelog/2026-06.md#2026-06-30--migrated-postprocessmanager-images-to-vma-backed-gpuimage-p0-10-finishing-consumer)
- 2026-06-30 — [Wet-road BRDF: porosity diffuse, normal flatten, grazing Fresnel surge (P0 #9)](docs/changelog/2026-06.md#2026-06-30--wet-road-brdf-porosity-diffuse-normal-flatten-grazing-fresnel-surge-p0-9)
- 2026-06-30 — [Physical rain: per-drop terminal velocity + Marshall–Palmer drop-size distribution (P0 #7, #8)](docs/changelog/2026-06.md#2026-06-30--physical-rain-per-drop-terminal-velocity--marshallpalmer-drop-size-distribution-p0-7-8)
- 2026-06-30 — [Physical longitudinal model: power-limited, traction-capped, emergent top speed (P0 #5)](docs/changelog/2026-06.md#2026-06-30--physical-longitudinal-model-power-limited-traction-capped-emergent-top-speed-p0-5)
- 2026-06-30 — [Tire-limited braking + correct wheelbase (P0 #6)](docs/changelog/2026-06.md#2026-06-30--tire-limited-braking--correct-wheelbase-p0-6)
- 2026-06-30 — [Real per-material metalness (fix F0/metalness conflation) + hemispheric ambient (P0 #2, #3)](docs/changelog/2026-06.md#2026-06-30--real-per-material-metalness-fix-f0metalness-conflation--hemispheric-ambient-p0-2-3)
- 2026-06-30 — [Fixed depth→world reconstruction: enforce Vulkan [0,1] clip-Z (P0 #1)](docs/changelog/2026-06.md#2026-06-30--fixed-depthworld-reconstruction-enforce-vulkan-01-clip-z-p0-1)
- 2026-06-30 — [Added GitHub Actions CI (build tests + shaders, run ctest) as the P0 regression gate](docs/changelog/2026-06.md#2026-06-30--added-github-actions-ci-build-tests--shaders-run-ctest-as-the-p0-regression-gate)
- 2026-06-30 — [Fixed RoadScene emitting geometry for degenerate (zero-lane / zero-length) configs](docs/changelog/2026-06.md#2026-06-30--fixed-roadscene-emitting-geometry-for-degenerate-zero-lane--zero-length-configs)
- 2026-06-30 — [Research briefs + visual-realism roadmap (rain · LIE · night scene)](docs/changelog/2026-06.md#2026-06-30--research-briefs--visual-realism-roadmap-rain--lie--night-scene)
- 2026-06-30 — [Windshield drops: smaller beads, dense "hard rain" spray](docs/changelog/2026-06.md#2026-06-30--windshield-drops-smaller-beads-dense-hard-rain-spray)
- 2026-06-29 — [Three-task pass: rain bugs + realism, 911 Turbo performance, +2 mi road](docs/changelog/2026-06.md#2026-06-29--three-task-pass-rain-bugs--realism-911-turbo-performance-2-mi-road)
- 2026-06-29 — [Rain realism: thin, translucent, delicate (grounded in the references)](docs/changelog/2026-06.md#2026-06-29--rain-realism-thin-translucent-delicate-grounded-in-the-references)
- 2026-06-29 — [Rain realism tuning (in-app visual pass): windshield drops read as water, not rings](docs/changelog/2026-06.md#2026-06-29--rain-realism-tuning-in-app-visual-pass-windshield-drops-read-as-water-not-rings)
- 2026-06-29 — [Rain overhaul: parallax world layer, retinal-persistence streaks, light/medium windshield trails, wet streetlight halos](docs/changelog/2026-06.md#2026-06-29--rain-overhaul-parallax-world-layer-retinal-persistence-streaks-lightmedium-windshield-trails-wet-streetlight-halos)
- 2026-06-28 — [Windshield rain: persistent wetness map (real wipe-off + speed-driven flow)](docs/changelog/2026-06.md#2026-06-28--windshield-rain-persistent-wetness-map-real-wipe-off--speed-driven-flow)
- 2026-06-28 — [docs: rain system architecture (README + Excalidraw diagram)](docs/changelog/2026-06.md#2026-06-28--docs-rain-system-architecture-readme--excalidraw-diagram)
- 2026-06-28 — [Windshield rain: scene-refraction rewrite + wiper](docs/changelog/2026-06.md#2026-06-28--windshield-rain-scene-refraction-rewrite--wiper)
- 2026-06-28 — [Phase 5: forward transparent glass, windshield rain trails](docs/changelog/2026-06.md#2026-06-28--phase-5-forward-transparent-glass-windshield-rain-trails)
- 2026-06-28 — [Rain system: depth occlusion fix, fog tuning, and visibility improvements](docs/changelog/2026-06.md#2026-06-28--rain-system-depth-occlusion-fix-fog-tuning-and-visibility-improvements)
- 2026-06-27 — [GPU rain system, speed-based streaks, AgX tonemapper, 16-bit swapchain](docs/changelog/2026-06.md#2026-06-27--gpu-rain-system-speed-based-streaks-agx-tonemapper-16-bit-swapchain)

<!-- INDEX:END -->
