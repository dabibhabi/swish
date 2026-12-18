# Lens: reliability

Check: failure modes of each dependency; detection (health checks, alerts); recovery (retries with backoff and jitter, idempotency, replay); back-pressure and load shedding; data durability; observability (logs, metrics, traces) for the new path.
Evidence: the failure scenario, its likelihood, and what the system does today (path:line).
Traps: infinite retries; recovery paths that are never tested; metrics with no alert or owner.
