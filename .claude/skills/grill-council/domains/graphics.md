# Graphics engineering

Scope: Vulkan, OpenGL, rendering pipelines, shaders, GPU compute for graphics, computational geometry, physics simulation, graphics mathematics.

Foundational questions:
- Physically accurate or visually convincing within selected physical laws? This precedes collision, solver and GPU architecture choices.
- What is the frame budget (ms per frame at which resolution and hardware), and what share does this feature get?
- What is the scene representation (plane, parametric surface, mesh, SDF), and does it change at runtime?
- What is the smallest milestone that validates the core math independently of rendering?

Typical contradictions:
- Physically exact simulation inside a fraction of a 16.6 ms frame on consumer GPUs.
- Per-pixel accuracy requirements with screen-space techniques that lack the data.
- GPU-driven pipelines with CPU-side per-object logic every frame.

Lenses: rendering, gpu, geometry, physics, numerical, performance, math, architecture.
