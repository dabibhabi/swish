---
name: car-design-reference
description: Turn reference images of a car or of a designer's concept (for example a DDiaz Designs render) into a measured spec.json and a short design brief the modeller can follow. Use at the start of a car build, or when the owner names a car, a designer or a style to follow.
---

# Car design reference

Goal: numbers and a short list of style cues. Not a copy of someone's artwork.

## Steps
1. **Collect.** Ask the owner for 3-6 images: side, front, rear, three-quarter, and one detail. Save them in
   `assets/cars/<name>/reference/` with the source link and author in `assets/cars/<name>/reference/SOURCES.md`.
2. **Pick a base car** with published dimensions (the car the concept is built on, or the closest production car).
   Take wheelbase, length, width, height, track and tyre size from the maker's data. Cite the page.
3. **Measure ratios from the side view,** in wheel diameters (a designer's unit that survives any image scale):

   | Ratio | How | Typical |
   |---|---|---|
   | wheelbase / wheel diameter | hub to hub | 3.4-4.2 |
   | height / wheel diameter | ground to roof | 1.8-2.2 |
   | front overhang / wheel diameter | hub to nose | 1.2-1.6 |
   | rear overhang / wheel diameter | hub to tail | 1.1-1.6 |
   | belt line height / height | ground to window sill | 0.60-0.68 |

4. **Write `spec.json`** for `tools/car_builder/build_car.py`: `wheelbase`, `track_front`, `track_rear`,
   `wheel_radius`, `tyre_width`, `length`, `width`, `height`, `front_overhang`, `ground_clearance`, `paint`, and
   optionally `sections` (rows of station, half-width, belt, roof fractions) to shape the silhouette.
5. **Write `brief.md`,** one page: the base car, the 5-8 cues that make this design itself (stance, arch shape,
   lamp graphic, intake shape, roof line, wheel design, ride height, colour), and what to leave out.
6. **Check the spec** against `car-build-spec` limits before handing over (half track 0.4-1.2 m, axle to origin
   0.8-1.8 m, radius 0.25-0.45 m).

## Following a designer's style (DDiaz Designs or anyone else)
- Work from images the owner supplies or links. If the portfolio cannot be found, ask for the link; do not guess.
- Describe the style in words and ratios: how wide the arches are over the base car, ride height drop, wheel
  size up, aero parts added. Build from those.
- Credit the designer in `SOURCES.md` and in `assets/CREDITS.md` if the car ships in the repo.
- A personal study is fine. Do not trace logos or badges, and do not present the result as the designer's work.
  Public release of a close copy needs the designer's permission.

## Output
`assets/cars/<name>/spec.json`, `assets/cars/<name>/brief.md`, `assets/cars/<name>/reference/SOURCES.md`. Report the base car, the
five ratios and the cue list in under ten lines.
