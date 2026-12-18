# Lens: consistency and replication

Check: the consistency model required per operation; replication scheme (leader, multi-leader, leaderless, quorum sizes); conflict resolution; ordering and clocks; behaviour under partition and failover; read-your-writes and monotonic reads; idempotency and deduplication.
Evidence: the operation, the anomaly that would break it, and the mechanism that prevents it.
Traps: last-writer-wins with unsynchronised clocks; quorum maths that ignores sloppy quorums or failover.
