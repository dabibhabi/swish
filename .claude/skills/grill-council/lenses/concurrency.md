# Lens: concurrency

Check: shared state and who mutates it; data races; lock ordering and deadlock; memory ordering of every atomic (acquire/release vs seq_cst, and why); progress guarantee claimed (blocking, lock-free, wait-free) versus what the code provides; shutdown and cancellation; ABA and reclamation for lock-free structures.
Evidence: the exact variable, the operations on it, and the interleaving that breaks it. A race claim needs a concrete interleaving.
Traps: lock-free proposed without measured contention; relaxed atomics without an ordering argument; condition variables without a predicate loop.
