# Lens: numerical analysis

Check: conditioning of the problem; stability of the method (explicit vs implicit, step size limits such as CFL); floating-point precision and cancellation; accumulation error over long runs; convergence order and how it will be verified; determinism across hardware.
Evidence: the step size or precision limit computed from stated parameters.
Traps: float32 accumulation over millions of steps; explicit integrators on stiff systems; comparing floats for equality.
