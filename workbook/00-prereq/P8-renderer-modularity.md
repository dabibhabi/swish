# P8. Renderer modularity review

> Read this after P1-P7 and before starting a renderer refactor. This is an analysis exercise: do not edit renderer code
> until you can explain the current ownership and frame order.

**Goal:** propose the smallest safe improvement to `Renderer` modularity, readability, ownership, or naming without
changing rendered output or runtime behavior.

## Read first

- [ ] [Renderer.h](../../src/renderer/Renderer/Renderer.h): public facade, members, and ownership comments.
- [ ] [Renderer.cpp](../../src/renderer/Renderer/Renderer.cpp): initialization, cleanup, swapchain recreation, and frame data.
- [ ] [Renderer_Frame.cpp](../../src/renderer/Renderer/Renderer_Frame.cpp): acquire, per-frame update, submit, and present.
- [ ] [Renderer_Record.cpp](../../src/renderer/Renderer/Renderer_Record.cpp): command-buffer recording boundary.
- [ ] [Renderer_State.cpp](../../src/renderer/Renderer/Renderer_State.cpp): setters and scene-geometry delegations.
- [ ] [PassList.def](../../src/renderer/Passes/PassList.def) and [PassRegistry](../../src/renderer/Passes/PassRegistry.h): pass ownership and recording order.
- [ ] [src/renderer/README.md](../../src/renderer/README.md): documented lifecycle and synchronization invariants.
- [ ] Top-level [CMakeLists.txt](../../CMakeLists.txt) and [tests/CMakeLists.txt](../../tests/CMakeLists.txt): source inclusion, build variants, and existing coverage.
- [ ] Search for callers of any function you propose to rename or move, including documentation.

## Your notes

Write down:

1. Which resources `Renderer` owns, which it borrows, and which resources passes own.
2. What each Renderer source file is responsible for.
3. The exact sequence from fence wait through image acquisition, CPU updates, recording, submit, present, and frame-slot advance.
4. One narrow responsibility or naming issue that could be addressed independently.
5. Every file and caller that the proposed change would touch, plus how you would verify it in debug and release builds.

## Invariants to protect

- Keep the deferred architecture and `Renderer` as the public facade.
- Keep `PassRegistry`, `IRenderPass`, `ImageRegistry`, and the exact order in `PassList.def`.
- Preserve fence and semaphore behavior, including `renderFinished` indexing by swapchain image and `inFlight` indexing by frame slot.
- Preserve resource lifetime and cleanup order, image barriers, and the existing frame-update order.
- Preserve shader bindings and behavior, plus debug and release functionality.
- Prefer existing composition and helpers; do not add an abstraction without a concrete ownership or responsibility boundary.

## Done when

- [ ] I can explain the resource ownership map and frame sequence without reading the notes.
- [ ] I have listed the call sites affected by the proposed change.
- [ ] I have chosen one small first change and named the invariants and checks that would prove it safe.
- [ ] I have not started a broad multi-phase refactor before verifying that first change.

## Explain it

1. Why does `Renderer_Record.cpp` not define the rendering order itself?
2. Why is `renderFinished` indexed by swapchain image while the fence is indexed by frame slot?
3. Which resources must outlive the passes that use them, and where is that lifetime enforced?
4. What is the smallest first change you recommend, and how would you prove it preserves behavior?

