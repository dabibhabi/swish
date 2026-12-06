# Prereq resources

> **Largely AI-generated (Claude), 2026-12-05.** Links were not re-opened on this date; if one is dead, search
> its title. Back to [00 prereq](README.md). The wider study list is [FUNDAMENTALS.md](../FUNDAMENTALS.md).

Pick **one main course** and keep it open next to Swish. Use the rest as references when a page sends you.

## Main course (pick one)

| Resource | Why |
|---|---|
| [Khronos Vulkan tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html) | The official one-triangle tutorial. Slow, complete, closest to how Swish was first written. |
| [vkguide.dev](https://vkguide.dev/) | A modern engine tutorial (dynamic rendering, VMA, descriptors). Closer to Swish's current shape. |

## Graphics concepts (API-independent)

| Resource | Use it for |
|---|---|
| Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/) | What the hardware does (P1) |
| NVIDIA, [Life of a triangle](https://developer.nvidia.com/content/life-triangle-nvidias-logical-pipeline) | The same, shorter (P1) |
| [LearnOpenGL](https://learnopengl.com/) | Coordinate systems, normal mapping, deferred shading, shadows, PBR, IBL (P1, P5, P6). The maths carries over to Vulkan unchanged. |
| [Scratchapixel](https://www.scratchapixel.com/) | The maths behind rasterisation and projection, from first principles |
| Google, [Filament PBR document](https://google.github.io/filament/Filament.html) | The PBR reference (P6) |
| Akenine-Möller et al., *Real-Time Rendering*, 4th ed. ([site](https://www.realtimerendering.com/)) | The textbook. Chapters 2, 5, 9, 20 match P1, P6, P6, P5. Ask the library for it. |

## Vulkan specifics

| Resource | Use it for |
|---|---|
| [Vulkan guide](https://docs.vulkan.org/guide/latest/index.html) | The readable companion to the spec. Synchronization, mapping data to shaders, push constants, WSI. |
| [Vulkan spec](https://docs.vulkan.org/spec/latest/index.html) | The final word. Look up one thing at a time. |
| One function or struct | `https://docs.vulkan.org/refpages/latest/refpages/source/<Name>.html` |
| Arntzen, [Yet another blog explaining Vulkan synchronization](https://themaister.net/blog/2019/08/14/yet-another-blog-explaining-vulkan-synchronization/) | P3 and P4. Read twice. |
| [Khronos synchronization examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples) | Copy-able barrier recipes, once you know what a barrier is |
| GPUOpen, [Vulkan barriers explained](https://gpuopen.com/learn/vulkan-barriers-explained/) | P4 |
| [VMA documentation](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/) | P7 |
| [Sascha Willems' examples](https://github.com/SaschaWillems/Vulkan) | Small, focused programs for one feature each (deferred, shadow mapping, PBR IBL) |

## Tools

| Tool | Use it for |
|---|---|
| [RenderDoc](https://renderdoc.org/docs/index.html) | Capture one frame and click through every pass, image and draw. Works on the Arch machine. The best way to *see* P4-P6. |
| Swish's own debug UI (`make debug`) | The pass list and GPU times live; toggle passes and see what changes |
| [Compiler Explorer](https://godbolt.org/) | See what GLSL or C++ compiles to |

## Swish's own docs (read after the outside sources, not before)

| Doc | Matches |
|---|---|
| [docs/render-pipeline.md](../../docs/render-pipeline.md) | P1, P4 |
| [docs/architecture.md](../../docs/architecture.md) | P2, P4 |
| [docs/vma-memory.md](../../docs/vma-memory.md) | P7 |
| [docs/data-types.md](../../docs/data-types.md) | P7 |
| [docs/GLOSSARY.md](../../docs/GLOSSARY.md) | every page: look up a Swish word here |
| [docs/learning-path.md](../../docs/learning-path.md) | after the prereq: where each topic goes deeper |

These are AI-written too. If a Swish doc and the code disagree, the code is right; write the mismatch down.
