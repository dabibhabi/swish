# Data engineering

Scope: SQL, databases, ETL/ELT, streaming, data modelling, data quality, statistical analysis, distributed data processing.

Foundational questions:
- What are the sources, volumes, arrival patterns and freshness requirement (batch, micro-batch, streaming)?
- What is the grain of each table and the business key? Which questions must the model answer?
- What happens to late, duplicate or malformed records?
- Who consumes the output, and what is the correctness contract (exactly-once, idempotent re-runs, audit)?

Typical contradictions:
- Exactly-once end to end across systems that only offer at-least-once without idempotent sinks.
- Real-time dashboards over data that arrives in daily batches.
- Statistical conclusions with no sampling or bias assumption stated.

Lenses: data-modeling, consistency, reliability, performance, math, cost.
