# Lens: architecture

Check: subsystem boundaries and ownership; dependency direction and cycles; coupling through shared data; which abstractions enforce a real boundary (keep) versus speculative ones (question); reversibility of each structural choice; fit with existing conventions.
Evidence: the modules and imports involved (path:line), and the second use case that justifies an abstraction.
Traps: interfaces with one implementation and no test seam need; rewrites proposed where an extension fits.
