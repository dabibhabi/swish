# Lens: ML systems

Check: data pipeline throughput versus GPU consumption; model memory (weights, activations, KV cache) versus device memory; batching and latency; numerical precision (fp16, bf16, int8) and its accuracy cost; evaluation protocol and leakage; serving architecture; reproducibility.
Evidence: model size, batch size, measured throughput, the evaluation split.
Traps: optimising kernels before profiling; offline metrics on leaked splits; ignoring tail latency in serving.
