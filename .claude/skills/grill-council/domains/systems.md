# Systems engineering

Scope: C/C++, operating systems, kernels, memory management, low-level networking, concurrency, computer architecture, CPU performance.

Foundational questions (usually first):
- What are the workload and the hardware: rates, sizes, core count, latency targets, and at which percentile?
- What are the failure and overload semantics: block, drop, back-pressure, or crash?
- Who owns each resource, and what is its lifetime (RAII, arenas, reference counting, kernel objects)?
- Which guarantees are hard (safety, ordering, no data loss) and which are goals (throughput)?

Typical contradictions:
- Never block, never drop, bounded memory, with producers faster than consumers indefinitely. Little's law: sustained arrival rate above service rate grows the queue without bound, so one of the three must go.
- Lock-free "for speed" with no measured contention.
- Zero-copy across an ownership boundary with no lifetime rule.

Lenses: concurrency, memory, performance, algorithms, networking, security, architecture.
