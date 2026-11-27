# Fundamentals: the study list behind the workbook

> **Largely AI-generated (Claude), 2026-11-27.** Every link was opened and loaded on that date.
> Back to the [workbook index](README.md) · Why this matters for interviews: [INTERVIEWS.md](INTERVIEWS.md).

The workbook teaches by building. This page is the reading that makes the building stick. The rule of thumb:
**read the primary source (the spec, cppreference) before any summary**, including an AI one. An interviewer asks
about the thing itself, not about a summary of it.

Do not read this page top to bottom. Each task page links the 2-4 items it needs under **Resources → Fundamentals**.
Come here when a task sends you, or when an interview topic below feels weak.

## Quick tick list (one per area, the minimum)

- [ ] C++: read [RAII](https://en.cppreference.com/w/cpp/language/raii) and [the rule of three/five/zero](https://en.cppreference.com/w/cpp/language/rule_of_three)
- [ ] Memory: read sections 2-3 of Drepper, [What every programmer should know about memory](https://people.freebsd.org/~lstewart/articles/cpumemory.pdf)
- [ ] Concurrency: read Preshing, [Acquire and release semantics](https://preshing.com/20120913/acquire-and-release-semantics/)
- [ ] Vulkan sync: read the [synchronization guide](https://docs.vulkan.org/guide/latest/synchronization.html) and work one [Synchronization Example](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples)
- [ ] GPU: read parts 1-3 of Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/)
- [ ] Maths: watch the 3Blue1Brown [differential equations](https://www.3blue1brown.com/topics/differential-equations) series
- [ ] Debugging: build once with [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html) and read what it says

## Fast lookup (keep these open)

| Need | Link |
|---|---|
| C++ standard library and language, offline-capable | [DevDocs C++](https://devdocs.io/cpp/) · [DevDocs C](https://devdocs.io/c/) · [DevDocs CMake](https://devdocs.io/cmake/) |
| C++ reference | [cppreference](https://en.cppreference.com/w/cpp) |
| One Vulkan function or struct | `https://docs.vulkan.org/refpages/latest/refpages/source/<Name>.html`, for example [vkCmdPipelineBarrier2](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdPipelineBarrier2.html) |
| Vulkan specification | [docs.vulkan.org/spec](https://docs.vulkan.org/spec/latest/index.html) |
| Vulkan guide (the readable companion) | [docs.vulkan.org/guide](https://docs.vulkan.org/guide/latest/index.html) |
| GLSL specification (4.60) | [GLSLangSpec.4.60.pdf](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf) |
| SPIR-V specification | [SPIRV.html](https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html) |
| See what the compiler made of your code | [Compiler Explorer](https://godbolt.org/) |

## 1. C++ that interviewers poke at

| Topic | Read | Why in Swish |
|---|---|---|
| Object lifetime, RAII | [lifetime](https://en.cppreference.com/w/cpp/language/lifetime), [RAII](https://en.cppreference.com/w/cpp/language/raii), [destructor](https://en.cppreference.com/w/cpp/language/destructor) | Every Vulkan handle is owned by an RAII wrapper (tasks 11, 12, 22, 25) |
| Moves and ownership | [std::move](https://en.cppreference.com/w/cpp/utility/move), [move constructor](https://en.cppreference.com/w/cpp/language/move_constructor), [value categories](https://en.cppreference.com/w/cpp/language/value_category), [unique_ptr](https://en.cppreference.com/w/cpp/memory/unique_ptr), [shared_ptr](https://en.cppreference.com/w/cpp/memory/shared_ptr) | Who owns a GPU buffer, and when it dies |
| Undefined behaviour | [undefined behavior](https://en.cppreference.com/w/cpp/language/ub) | The bug that "works on my machine" |
| Layout and alignment | [alignas](https://en.cppreference.com/w/cpp/language/alignas), [alignof](https://en.cppreference.com/w/cpp/language/alignof), [bit_cast](https://en.cppreference.com/w/cpp/numeric/bit_cast) | UBO and push-constant structs must match GLSL byte for byte (tasks 04, 06) |
| Virtual dispatch | [virtual functions](https://en.cppreference.com/w/cpp/language/virtual) | `IRenderPass`; HRT says it asks how compilers implement virtual classes |
| Error handling without exceptions | [std::expected](https://en.cppreference.com/w/cpp/utility/expected), [std::optional](https://en.cppreference.com/w/cpp/utility/optional) | Every `VkResult` you ignore is a silent failure (task 11) |
| Views and containers | [std::span](https://en.cppreference.com/w/cpp/container/span), [std::vector](https://en.cppreference.com/w/cpp/container/vector), [unordered_map](https://en.cppreference.com/w/cpp/container/unordered_map) | Passing arrays of lights and draws without copies |
| Compile time | [constexpr](https://en.cppreference.com/w/cpp/language/constexpr), [templates](https://en.cppreference.com/w/cpp/language/templates) | Shared constants and builders (tasks 04, 20) |
| Style guide | [C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines) | The reasoning behind the house rules |
| A full course, if a basic feels shaky | [learncpp.com](https://www.learncpp.com/) | |

## 2. Memory, caches and performance

- Drepper, [What every programmer should know about memory](https://people.freebsd.org/~lstewart/articles/cpumemory.pdf) ([LWN series](https://lwn.net/Articles/250967/)). Caches, TLBs, NUMA. Trading firms and databases care about this most.
- Mike Acton, [Data-Oriented Design and C++](https://www.youtube.com/watch?v=rX0ItVEVjHc) (CppCon 2014). Why the data layout decides the speed.
- Agner Fog, [optimization manuals](https://www.agner.org/optimize/). Instruction latencies, how the CPU really runs your loop.
- MIT 6.172, [Performance Engineering of Software Systems](https://ocw.mit.edu/courses/6-172-performance-engineering-of-software-systems-fall-2018/). The whole course is free.
- Measuring: [Google Benchmark](https://github.com/google/benchmark), [perf wiki](https://perfwiki.github.io/main/), Brendan Gregg's [perf examples](https://www.brendangregg.com/perf.html).

## 3. Concurrency and the memory model

- [std::memory_order](https://en.cppreference.com/w/cpp/atomic/memory_order), [std::atomic](https://en.cppreference.com/w/cpp/atomic/atomic), [std::mutex](https://en.cppreference.com/w/cpp/thread/mutex), [condition_variable](https://en.cppreference.com/w/cpp/thread/condition_variable).
- Preshing, [An introduction to lock-free programming](https://preshing.com/20120612/an-introduction-to-lock-free-programming/) and [Acquire and release semantics](https://preshing.com/20120913/acquire-and-release-semantics/).
- Vulkan's own [memory model appendix](https://docs.vulkan.org/spec/latest/appendices/memorymodel.html): the same ideas, between the CPU and the GPU. Task 28 (rain sound) needs this on the audio thread.
- [ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html) finds the races you cannot see.

## 4. Vulkan and the GPU

| Topic | Read |
|---|---|
| How a GPU runs a frame | Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/) |
| Synchronisation (the interview topic for GPU driver teams) | [guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), [spec: synchronization](https://docs.vulkan.org/spec/latest/chapters/synchronization.html), [Synchronization Examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples) |
| Memory and resources | [spec: memory](https://docs.vulkan.org/spec/latest/chapters/memory.html), [spec: resources](https://docs.vulkan.org/spec/latest/chapters/resources.html), [VMA docs](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/) |
| Descriptors and shader interfaces | [spec: descriptor sets](https://docs.vulkan.org/spec/latest/chapters/descriptorsets.html), [spec: shader interfaces](https://docs.vulkan.org/spec/latest/chapters/interfaces.html), [guide: mapping data to shaders](https://docs.vulkan.org/guide/latest/mapping_data_to_shaders.html), [guide: push constants](https://docs.vulkan.org/guide/latest/push_constants.html) |
| Pipelines and render passes | [spec: pipelines](https://docs.vulkan.org/spec/latest/chapters/pipelines.html), [spec: render pass](https://docs.vulkan.org/spec/latest/chapters/renderpass.html), [dynamic rendering proposal](https://docs.vulkan.org/features/latest/features/proposals/VK_KHR_dynamic_rendering.html) |
| Command buffers, queues, timing | [spec: command buffers](https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html), [spec: queries](https://docs.vulkan.org/spec/latest/chapters/queries.html), [guide: queues](https://docs.vulkan.org/guide/latest/queues.html) |
| Swapchain | [guide: WSI](https://docs.vulkan.org/guide/latest/wsi.html), [guide: swapchain semaphore reuse](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html) |
| Validation | [guide: validation overview](https://docs.vulkan.org/guide/latest/validation_overview.html), [guide: common pitfalls](https://docs.vulkan.org/guide/latest/common_pitfalls.html) |
| Worked code | [Khronos Vulkan-Samples](https://github.com/KhronosGroup/Vulkan-Samples), [Sascha Willems' examples](https://github.com/SaschaWillems/Vulkan), [vkguide.dev](https://vkguide.dev/), [Khronos tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html) |
| Frame debugging | [RenderDoc docs](https://renderdoc.org/docs/index.html) |
| GPU compute outside graphics | [CUDA C programming guide](https://docs.nvidia.com/cuda/cuda-c-programming-guide/index.html), [An even easier introduction to CUDA](https://developer.nvidia.com/blog/even-easier-introduction-cuda/), [AMD RDNA performance guide](https://gpuopen.com/learn/rdna-performance-guide/) |
| Parallel computing course | CMU 15-418, [Parallel Computer Architecture and Programming](https://www.cs.cmu.edu/afs/cs/academic/class/15418-s24/www/), Stanford [CS149](https://gfxcourses.stanford.edu/cs149/fall24) |

## 5. Rendering and light

- [Real-Time Rendering resources](https://www.realtimerendering.com/) and [PBR Book, 4th edition](https://pbr-book.org/4ed/contents) (free online).
- [LearnOpenGL: PBR theory](https://learnopengl.com/PBR/Theory) for the plain version; [Scratchapixel](https://www.scratchapixel.com/) for the maths from the ground up.
- [GPU Gems 3, ch. 13: volumetric light scattering](https://developer.nvidia.com/gpugems/gpugems3/part-ii-light-and-shadows/chapter-13-volumetric-light-scattering-post-process) (task 10).
- The rain maths with derivations: [swish-rain-guide.pdf](../docs/rain/guide/swish-rain-guide.pdf).

## 6. Maths: differential equations and probability (the quant link)

Swish already uses both. Car physics and puddle drying are differential equations stepped in time; rain drop sizes,
spray and weather over time are probability. Quant firms test exactly these, usually on a whiteboard.

- Differential equations: 3Blue1Brown [series](https://www.3blue1brown.com/topics/differential-equations); MIT [18.03](https://ocw.mit.edu/courses/18-03-differential-equations-spring-2010/).
- Stepping them in a program: Gaffer on Games, [Integration basics](https://gafferongames.com/post/integration_basics/) and [Fix your timestep](https://gafferongames.com/post/fix_your_timestep/).
- Probability: 3Blue1Brown [probability](https://www.3blue1brown.com/topics/probability); Pishro-Nik, [Probability, Statistics and Random Processes](https://www.probabilitycourse.com/) (free textbook, has stochastic processes).
- Random numbers in C++: [&lt;random&gt;](https://en.cppreference.com/w/cpp/numeric/random), [normal_distribution](https://en.cppreference.com/w/cpp/numeric/random/normal_distribution).
- Floating point: [numeric_limits](https://en.cppreference.com/w/cpp/types/numeric_limits), [std::fma](https://en.cppreference.com/w/cpp/numeric/math/fma).
- Linear algebra: Boyd and Vandenberghe, [VMLS](https://web.stanford.edu/~boyd/vmls/) (free book).

## 7. Systems and databases

- [OSTEP](https://pages.cs.wisc.edu/~remzi/OSTEP/) (free): processes, virtual memory, concurrency, file systems.
- CMU [15-213](https://www.cs.cmu.edu/~213/): the "computer systems from a programmer's view" course.
- CMU [15-445 Database Systems](https://15445.courses.cs.cmu.edu/fall2024/): buffer pools, B+trees, concurrency control. Lectures are free.
- MongoDB's storage engine: [WiredTiger docs](https://www.mongodb.com/docs/manual/core/wiredtiger/) and [architecture guide](https://source.wiredtiger.com/develop/arch-index.html).
- An index structure worth knowing: Leis et al., [The Adaptive Radix Tree](https://db.in.tum.de/~leis/papers/ART.pdf).

## 8. Debugging tools

- [LLDB tutorial](https://lldb.llvm.org/use/tutorial.html) (macOS); GDB works the same way on Arch.
- [AddressSanitizer](https://clang.llvm.org/docs/AddressSanitizer.html), [ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html), [UndefinedBehaviorSanitizer](https://clang.llvm.org/docs/UndefinedBehaviorSanitizer.html).
- [RenderDoc](https://renderdoc.org/docs/index.html) for the GPU side.
