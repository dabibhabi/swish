# General software engineering

Scope: application architecture, API design, application development, testing, maintainability, domain modelling.

Foundational questions:
- Who are the users and the callers, and which workflows must work on day one?
- What are the domain's core terms and invariants? (Write unclear ones down.)
- What are the API's compatibility promises, and who can break if it changes?
- What is the test strategy for the riskiest behaviour?

Typical contradictions:
- "Flexible and extensible" with no second use case.
- Backward compatibility with a required breaking change in the data model.

Lenses: architecture, security, reliability, algorithms, cost.
