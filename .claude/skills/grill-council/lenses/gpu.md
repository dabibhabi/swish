# Lens: GPU engineering

Check: work distribution (dispatch sizes, occupancy); memory traffic and bandwidth bound vs compute bound; synchronisation (barriers, semaphores, fences) and its correctness; resource lifetimes across frames in flight; CPU-GPU transfers; divergence; queue usage.
Evidence: buffer sizes, dispatch counts, frames in flight, the barrier or fence in question (path:line).
Traps: missing or over-broad barriers; reading results the same frame; per-object dispatches.
