# Lens: memory and resources

Check: owner and lifetime of every resource (memory, handles, GPU objects, sockets); RAII and exception safety; allocation on hot paths; copies versus moves; cache locality and false sharing; peak and steady-state memory; behaviour when allocation fails.
Evidence: the allocation or copy site (path:line) and how often it runs.
Traps: shared_ptr used to avoid deciding ownership; arenas without a reset rule; views or spans that outlive their buffer.
