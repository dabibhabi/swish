# 00. Prereq: understand the renderer before you change it

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. File and line
> numbers were checked that day and will drift; search for the function name if a line is off.
> Back to the [workbook index](../README.md).

**Do these before any numbered task (01-29).** The numbered tasks ask you to change a renderer. These pages ask you
to *understand* it first. There is nothing to build here except your own notes and drawings.

## How each page is laid out

Every page has the same parts. Read them in this order; Part C can wait for a second pass.

| Part | What it is | When to read it |
|---|---|---|
| **A. In plain words** | The idea as an everyday story, with a diagram. No jargon. | First. Do not move on until the story makes sense. |
| **Words you need** | Each term twice: a plain meaning and a precise one. | Keep it open while reading B. |
| **B. Guided code walk** | Real Swish code, copied exactly, explained line by line. | With the files open next to it. |
| **C. Rigor** | Precise definitions and the maths, derived step by step. Each derivation ends with what it means in plain words. | Second pass, with paper. Re-derive it yourself. |
| **D. Intuition, derived** | "If we did not have X, Y would break, so we need X." The design rebuilt from the problem. | After C. This is what interviewers probe. |
| **Check yourself** | Questions with collapsed answers. | Write your answer first, then open the answer. |
| **Guided references** | Which chapter of which source answers which question, in order. | When a part did not click. |

Diagrams are mermaid (they render on GitHub and in Obsidian). Maths is LaTeX (`$$ ... $$`); in Obsidian it renders
as is.

## The rules

1. **Read code, not summaries.** Each page names the files. Open them. An AI summary (including this page) is not
   the same as knowing.
2. **Write before you look up.** For every question, write your best guess first, even if it is "no idea". Then
   open the collapsed answer. Then correct your guess in a different colour. Opening an answer before writing a
   guess wastes the question.
3. **Draw it.** Every page ends with a drawing. If you cannot draw it, you do not understand it yet.
4. **The check is explaining.** A page is done when you can answer its "Explain it" questions out loud, with the
   code closed. Bring your answers to Claude to be quizzed, not to be told.
5. **One page per week is fine.** Slow is the point.

## The pages, in order

| # | Page | You will understand | Main files |
|---|---|---|---|
| P1 | [The big picture](P1-big-picture.md) | what a GPU is doing, and what "deferred" means | none yet: reading only |
| P2 | [Vulkan objects at startup](P2-vulkan-objects.md) | instance, device, queue, swapchain, command pool | `Renderer.cpp`, `VulkanContext.cpp`, `Device.cpp` |
| P3 | [The frame loop](P3-frame-loop.md) | fences, semaphores, frames in flight | `Renderer_Frame.cpp`, `SyncObjects.cpp` |
| P4 | [Command buffer and the pass list](P4-passes.md) | how one frame is a list of passes | `Renderer_Record.cpp`, `PassList.def`, `IRenderPass.h` |
| P5 | [Geometry and the G-buffer](P5-gbuffer.md) | vertices to pixels, what the G-buffer stores | `GeometryProducer.cpp`, `basic.vert`, `gbuffer.frag` |
| P6 | [Lighting](P6-lighting.md) | how a G-buffer pixel becomes a lit colour | `LightingPass.cpp`, `lighting.frag` |
| P7 | [Memory and descriptors](P7-memory-and-descriptors.md) | how C++ data reaches a shader | `GpuResource.h`, `CameraUniforms.cpp`, `bindings.glsl` |
| P8 | [Renderer modularity review](P8-renderer-modularity.md) | map Renderer responsibilities, call sites, and ownership; propose a first behavior-preserving change | `Renderer.h`, `Renderer.cpp`, `Renderer_Frame.cpp`, `Renderer_Record.cpp`, `Renderer_State.cpp` |

Reading list for all of them: [RESOURCES.md](RESOURCES.md).

## Progress (tick when "Explain it" passes)

- [ ] P1 The big picture
- [ ] P2 Vulkan objects at startup
- [ ] P3 The frame loop
- [ ] P4 Command buffer and the pass list
- [ ] P5 Geometry and the G-buffer
- [ ] P6 Lighting
- [ ] P7 Memory and descriptors
- [ ] [P8 Renderer modularity review](P8-renderer-modularity.md)

When all eight are ticked, start [task 01](../01-gpu-baseline/README.md). The car physics and the rain maths come
after this; they will make more sense once you know where their numbers end up.

## Optional, but the strongest exercise

After P3, build the classic **one-triangle Vulkan program** in an empty folder, outside Swish, from the
[Khronos tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html) or [vkguide.dev](https://vkguide.dev/).
Type it, do not paste it. It is about 1000 lines and every one of them exists, in a bigger form, in Swish. After
that, Swish stops looking like magic.

## My notes

Write one line per session: date, page, what clicked, what did not.
