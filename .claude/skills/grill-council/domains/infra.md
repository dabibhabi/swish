# Infrastructure and DevOps

Scope: cloud, infrastructure as code, CI/CD, networking, security, observability, reliability, operating cost.

Foundational questions:
- What are the availability and recovery targets (SLO, RPO, RTO), and who is paged?
- What are the trust boundaries, identities and secrets paths?
- What is the deployment unit and the rollback path?
- What is the cost ceiling, and which component dominates cost?

Typical contradictions:
- Multi-region high availability with a single-region database.
- "Zero downtime" deploys with schema migrations that are not backward compatible.
- Security guarantees with no defined trust boundary.

Lenses: infra, security, reliability, networking, cost, architecture.
