---
name: car-surfacing
description: How to model a believable car body, glass, lamps and wheels in Blender over the Swish blockout, with triangle and material budgets and the pitfalls of AI-generated meshes. Use for stage 3 and 4 of a car build, or when a car looks blobby, faceted or wrongly lit in Swish.
---

# Car surfacing and materials

Start from the stage 2 `.blend`. Keep every pivot Empty and lamp where it is; model around them.

## Body
- Model **half the car** with a Mirror modifier on X, then a Subdivision modifier (level 2 in the viewport).
- Work from large to small: side profile, plan view, then wheel arches, then shut lines. Do not detail a
  panel until the silhouette matches the brief in side, front and top views.
- Arches are circles centred on the hubs, radius = tyre radius + 6 to 9 cm. Cut them, do not paint them.
- Panels: body, doors, bonnet, boot lid, bumpers as separate objects or loose parts with a 3-5 mm gap and a
  holding edge loop each side of every gap, so the gap stays sharp under subdivision.
- Keep quads. Poles (5-edge vertices) go on flat areas, never on a highlight line.
- Check highlights with a matcap or a striped environment: a wobbling stripe is a bump in the surface.

## Budgets (for the exported GLB)
| Part | Triangles |
|---|---|
| body and panels | 30,000-80,000 |
| each wheel (tyre, rim, rotor) | 3,000-8,000 |
| interior visible from the cockpit camera | 10,000-30,000 |
| whole car | 50,000-150,000 (the shipped 993 is about 40,000) |

Apply the Subdivision modifier at the level that meets the budget, not higher.

## Materials (at most 20)
Paint, glass, rubber, rim metal, caliper, black trim, chrome, lamp lens clear, lamp lens red, interior
plastic, leather, dial faces. One material per look, shared across parts.
- **Paint is its own material.** Swish adds clearcoat and flake to it; give it base colour, metallic and
  roughness only. Metallic 0.6-0.8 and roughness 0.25-0.35 read as car paint.
- **Glass:** alpha blend, dark tint, roughness under 0.1. The windshield object's name contains `GLASS_FRONT`.
- **No baked lighting in any albedo.** Swish draws its own shadows, ambient occlusion and reflections; a
  texture with a shadow painted in is darkened twice. Look at each albedo flat before export.

## Using an AI-generated shell
Allowed as a shape reference, not as the final mesh. Its topology is unusable for panel gaps, its interior is
guessed, and its albedo usually has baked light. Import it, lock it, and model over it. Uploading images to a
mesh service sends them to a third party: get the owner's go-ahead first, and check the licence of the output.

## Preview (one per stage)
Render headless at 960 px in Workbench with material colours, three-quarter view. Look once, fix, move on.
