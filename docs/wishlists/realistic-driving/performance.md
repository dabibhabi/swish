# How much does rain cost on the Mac?

The first benchmark should answer a question about a picture. If a puddle stays stable while the cockpit camera moves, what did that improvement cost in GPU time, CPU time and memory? Start on one daylight highway segment. Keep the car, route, camera, render extent, SSAA scale and build fixed. Run dry, damp and heavy rain at the same starting position. Repeat after the night pass with a separate baseline. [Implementation sequence](implementation-plan.md) · [GPU workbook](../../../workbook/01-gpu-baseline/README.md)

## What Swish can measure today

The debug profiler writes timestamps at the boundaries of the registered render passes and reads results for the corresponding frame slot. It exposes raw and smoothed pass times. Its capture code can already print median and p95 for each pass and the full GPU interval. The workbook predates some of this code. Check how the build invokes `start_capture` before adding a UI action. Check the startup log for timestamp support. CPU frame time includes other work and waiting, so capture it alongside GPU time. A slow frame with an ordinary GPU interval is a reason to inspect CPU updates, streaming and waits. [Profiler](../../../src/renderer/GpuProfiler/GpuProfiler.cpp) · [Timestamp arithmetic](../../../src/renderer/GpuProfiler/TimestampMath.h)

```mermaid
graph LR
    A[Fixed cockpit route] --> B[Dry reference]
    A --> C[Wet reference]
    B --> D[Compare matching runs]
    C --> D
    D --> E[Inspect the image in motion]
    D --> F[Identify the costly pass or CPU step]
```

## Work the numbers

For two GPU boundary timestamps with elapsed tick count $n$ after wrap handling, and timestamp period $P$ in nanoseconds per tick, the measured interval in milliseconds is

$$
t_{\rm ms}=nP\,10^{-6}.
$$

For example, 800,000 ticks at 2.5 ns/tick gives 2.0 ms. For a 16-bit teaching example, the diagram shows why plain subtraction fails across a wrap. Swish reads the actual bit width from the selected queue family.

```tikz
\begin{document}
\begin{tikzpicture}[x=1cm,y=1cm]
\draw[->] (0,0) -- (8,0) node[right]{time};
\foreach \x/\v in {1/65534,3/65535,5/0,7/1}
  {\draw (\x,-.1)--(\x,.1) node[above]{\v};}
\draw[<->] (1,-.5)--(7,-.5) node[midway,below]{3 elapsed ticks};
\end{tikzpicture}
\end{document}
```

For $N$ sorted samples with zero-based indices, the current profiler chooses index $\min(N-1,\lfloor qN\rfloor)$. In the illustrative sample $[8,9,10,11,18]$ ms the median is 10 ms and p95 is 18 ms. A five-frame run has far too little data to characterize a tail. Collect repeated runs, report frame count and retain the individual run summaries. Calculate total p95 from whole-frame samples because the slowest frames for two passes can occur at different times.

## Decide which implementation to try

| Symptom during the drive | Smallest experiment | Evidence to keep |
|---|---|---|
| Reflections cost more as resolution rises | Compare full and reduced reflection resolution, holding shading fixed | GPU interval, glancing-angle shimmer and puddle edges in motion |
| Spray scales with nearby cars | Vary visible emitter count on a seeded route and record the first count where cost rises | GPU pass time, plume visibility and CPU update cost |
| A water grid costs memory | Compare the analytic patch with a bounded tile of the same visible extent | Bytes per tile including auxiliary copies, edge continuity and CPU/GPU sample agreement |
| Frame time spikes at a merge | Replay identical spawns, increasing active cars while measuring neighbor search and total AI tick separately | Distribution of tick times, cars updated and queue behavior |

For one scalar field with $N_xN_y$ cells and $b$ bytes per cell, one buffer occupies $M=N_xN_y b$. A $256\times256$ field at two bytes per cell uses 128 KiB before padding, mipmaps or extra copies. Doubling both dimensions quadruples its base memory. Choose the coarsest sampling that preserves the patch seen by the tires and cockpit. A measured miss at a rut boundary is a reason to change resolution.

> [!question] Workbook experiment
> Predict which pass gets slower in heavy rain. Capture a warmed run for each preset and repeat in reversed order. Pair the worst regression with a short matching image sequence. If the improvement disappears when viewed in motion or its cost is within the spread of unchanged runs, record that result before tuning again.

Mac acceptance requires comparable repeated runs and a visible benefit at the chosen quality level. Record a frame-time target once the owner has seen the baseline and the trade-off. Keep the hardware, build and scene with each measurement so the later Arch comparison has a traceable starting point.
