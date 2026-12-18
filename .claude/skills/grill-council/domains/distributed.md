# Distributed systems

Scope: consensus, replication, partitioning, fault tolerance, message delivery, consistency models, coordination.

Foundational questions:
- What is the failure model: crash-stop, crash-recovery, network partitions, Byzantine?
- Which consistency model does each operation need (linearizable, sequential, causal, eventual)?
- What happens during a partition: refuse writes, or accept and reconcile?
- What are the scale and latency targets per region?

Typical contradictions:
- Always available and linearizable under partition (CAP).
- Exactly-once delivery over an unreliable network without idempotency or dedup state.
- Strong consistency across regions with single-digit-millisecond write latency (speed of light).

Lenses: consistency, reliability, networking, performance, algorithms, contradiction.
