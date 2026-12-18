# AI and ML systems

Scope: ML infrastructure, CUDA, training and inference, GPU utilisation, embeddings, recommendation systems, performance.

Foundational questions:
- Training, inference, or both? Latency or throughput bound? Batch sizes and hardware?
- What is the evaluation metric, the baseline, and the data split that prevents leakage?
- Where is the bottleneck today: data loading, compute, memory bandwidth, communication?
- What is the cost per training run and per thousand inferences?

Typical contradictions:
- Real-time inference latency with a model that does not fit the GPU's memory.
- Offline metric gains claimed without the same split or baseline.
- Custom CUDA kernels before profiling shows the framework kernel is the bottleneck.

Lenses: ml-systems, gpu, performance, math, cost, memory.
