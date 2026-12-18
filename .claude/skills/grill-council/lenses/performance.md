# Lens: performance

Check: the stated target (latency at which percentile, throughput, frame time) and the workload it assumes; where time actually goes (profile, counters, benchmark); complexity of the hot path; scalability limits; benchmark methodology (warm-up, variance, realistic data).
Evidence: a measurement, or a calculation from stated sizes and rates. Without either, a claim is a hypothesis.
Traps: speculative optimisation; micro-benchmarks that hide cache or contention effects; averages where tails matter.
