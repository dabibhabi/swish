# Lens: computational geometry

Check: representation (plane, parametric surface, mesh, SDF, voxels) and why; intersection and distance algorithms and their robustness; degenerate cases (parallel, coincident, grazing); acceleration structures (BVH, grids) and rebuild cost for moving objects; coordinate spaces and transforms.
Evidence: the representation in the code (path:line), object counts, update frequency.
Traps: exact predicates assumed in floating point; per-frame rebuilds of static structures.
