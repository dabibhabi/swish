---
name: handoff-checklist
description: End-of-change checklist for Swish — build, test, visual verify, CHANGELOG, docs. Use before declaring a non-trivial change done or when verifying another agent's work.
---

# Handoff checklist

Copy and tick:

```
- [ ] make build (and make debug if DebugParams / UI touched)
- [ ] make test green (record count; was 56/56)
- [ ] Kill running app before rebuild if shaders changed
- [ ] Visual features: visual-verification (extremes; rain 0 and 1.0)
- [ ] Release identity: SWISH_DEBUG_UI gating / identity defaults if applicable
- [ ] changelog-entry skill applied
- [ ] Docs/GLOSSARY/data-types updated if contracts changed
- [ ] No commit/push unless user asked
```
