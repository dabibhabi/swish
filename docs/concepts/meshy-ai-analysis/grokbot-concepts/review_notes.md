# swish review notes (read-only, in progress)
## Architecture (verified)
- C++23 (CMakeLists:4), CMake, Vulkan 1.3 via MoltenVK, GLFW, glm, VMA, tinygltf, toml++, stb, ImGui(debug only). ~46.5k lines in src/. GLSL shaders in shaders/ (+common/*.glsl) compiled w/ glslc.
- DEFERRED PBR pipeline (not forward), reverse-Z. G-buffer: albedo RGBA8_UNORM(alpha=flags), normal RGBA16F (a=emissive), material RGBA8 (metal,rough,wettable,roadtag), clearcoat/flake RGBA8. HDR RGBA16F, depth D32. (PostProcessManager_Images.cpp:44-51)
- Pass order = src/renderer/Passes/PassList.def: Geometry(CSM 3 cascades+Gbuffer) Ssao AoBlur Lighting Velocity Ssr GodRays Dof(dbg) SpraySim Rain SprayDraw Glass WindshieldRain Taa HdrFinalize Bloom(extract,H,V,pyramid) Composite HudOverlay(dbg)
- Swapchain prefers B8G8R8A8_SRGB (Swapchain.cpp:110); composite.frag does AgX then pow(2.2) -> HW sRGB encode. HDR target RGBA16F, pre-exposure, auto-exposure in release.
- Textures: albedo SRGB, normal/rough/metal/ao/height UNORM by NAME match (TextureManager.cpp:84-90,is_linear_data); CPU mip chain linear-light averaged, 16x aniso (TextureManager.cpp:142-215).
- Sky: procedural atmosphere (shaders/common/atmosphere.glsl, Rayleigh/Mie/ozone) + HDRI IBL (assets/Sky/*.hdr), split-sum IBL, BRDF LUT.
- Car: default assets/blend/porsche_rigged.glb = 993 Carrera RS (AppInit.cpp:432), NOT a Turbo. 19 mats, no TANGENT attr, normal maps only on mat01/mat03 (interior).
- HUD/minimap/ImGui are SWISH_DEBUG_UI only (HudOverlay PASS_DEBUG) -> screenshots come from `make debug`.
## Cockpit black (findings)
- Interior albedo atlases avg sRGB 34-37 (linear ~0.016-0.02): int1 (idx4), mat01, mat03 (porsche_rigged.glb). Ext atlas avg (165,162,162) neutral grey -> NOT blue in the asset.
- Cabin metalness from asset 0.35-0.63 (int1 .63, mat01 .51, mat03 .71) -> kD=(1-F)(1-metal) kills diffuse. Fix exists: car_material_fix() in src/scene/Entity/CarLooks.h (~115-131) sets cabin metal 0; applied only if CarEntity::m_material_fixes (CarEntity.cpp:849-853; set App.cpp:510 from DebugParams.materialFixes=true, DebugParams.h:417). CarEntity.h:440 default false. Mat idx15 "material" NOT matched by the fix list (keeps metal .57, rough .53).
- No cabin fill/ambient override in any shader: interior = albedo*ambient*irradiance*SP_IBL_DIFFUSE(1.3) only, AO'd, sun-shadowed by roof (lighting.frag:612-662). Changelog 2026-11 line ~622: "cabin reads near black" listed as NOT done.
- Interior normal maps (mat01/mat03) + GLB has no TANGENT -> ModelManager.cpp:508-512 constant (1,0,0,1) tangent for non-hellcat cars (generate_tangents only if hellcat, :491) -> blotchy interior.
## Other verified facts
- Release default car is porsche_rigged.glb (993 Carrera RS) AppInit.cpp:430-432; SWISH_CAR env overrides. Durango GLBs (v2..v7, 3.3GB assets/durango incl .blend, concept, fable shots) loadable via SWISH_CAR; Hellcat/Charger 589MB; assets/suburban 2253 GLBs exist too.
- GBuffer albedo RGBA8_UNORM (PostProcessManager_Images.cpp:44) stores LINEAR albedo -> dark interior (0.016-0.02 linear) = ~4-5 8-bit levels: crush/banding. Fix: R8G8B8A8_SRGB view for albedo RGB.
- gbuffer.frag:100-106 procedural 'weathering' fbm(uv*0.08), crack tint applied to EVERY material incl. car atlas (mild low-freq albedo +/-10%, warm tint) - road wear leaking onto car; gate by roadTag/paint.
- MAT_METAL default metalness 1.0 (SceneGeometry.cpp:142): guardrail/poles/steel pure metal, no diffuse -> black when sky-reflection dim (D4 ground bounce adds only diffuse (1-metal)).
- Bridges: CorridorBridges.cpp uses MAT_CONCRETE (textured) + MAT_METAL/ steel batch metal=0; D4 (2026-11-21) fixed shadow-from-below + ground bounce (ground_bounce .15, Tunables.def:45). Fix is debug-lit... 4A promoted lighting to release; world content D-series is debug-gated until 4B (4B promoted full world).
- Sky: atmosphere.glsl single-scatter, VR-07 ozone fix done, MS lift 2.4, NO cloud shapes (cloud = blend to grey overcast), below-horizon = dimmed horizon. Skyline = card (assets/dressing/skyline.png) D5.
- composite.frag: AgX with fixed matrix transposition (2026-11-20) + magenta shoulder fix; white balance, S-curve contrast (FV-31).
- Swapchain: B8G8R8A8_SRGB, FIFO (Swapchain.cpp:110,126); frame cap 60fps perf P2 noted in changelog 2026-11-21 (conflicts with user's 110-144 fps report - verify).
- Tests: Catch2 v3.5.4, 393 TEST_CASEs in tests/*.cpp + tests/utils; golden hashes tests/golden (release_spv.sha256), CI .github/workflows/ci.yml; make check/format; scripts/arch (remote shot), shader-playground/, tools/car_builder (python/Blender), tools/lie_corridor.py (OSM bake).
- Sibling folders: swish-bench-* = older checkouts at c843ebe (Sept) with windshield-rain issue.md; swish-merge-backup = bundles/patches.
- VulkanSDK 1.4.321.0 in ~/VulkanSDK.
## Backlog evidence
- docs/audit/Future visual issues.md: FV-01 night sky black (no urban glow), FV-03/04 flat green ground + floating bridge (=empty horizon), FV-17 no lit windows on houses, FV-18 curtain-wall reflections, FV-20/22 city blocks on lawn. Traffic: only research docs (docs/project-ambition/traffic), no NPC code. 60fps cap documented 2026-11-21 but sleep_until no longer in src (only minimized path App.cpp:96).
## Status: review complete; final report delivered to parent.
