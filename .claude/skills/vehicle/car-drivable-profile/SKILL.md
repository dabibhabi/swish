---
name: car-drivable-profile
description: Give a new car its physics in Swish by filling a CarProfile from published specs and wiring it to the loaded GLB, so it drives like the real car. Use for stage 6 of a car build, or when a new car loads but drives like the default Porsche.
---

# Make it drive: the car profile

A GLB that passes `validate_glb.py` loads with a named rig and uses its measured wheelbase and wheel radius.
Everything else that makes it feel like *this* car is a `CarProfile` (`src/scene/Entity/CarProfile.h`).

## Collect these numbers (cite a source for each, in `assets/cars/<name>/brief.md`)
| Field | From |
|---|---|
| mass (kerb, kg) | maker's data |
| drive layout and front torque share | RWD 0, AWD about 0.3-0.4, FWD 1 |
| gear ratios, final drive, gear count | maker's data or a workshop manual |
| torque curve, up to 12 (rpm, N.m) points, and redline | dyno chart or maker's figures |
| drag coefficient and frontal area | maker's data; else Cd 0.30-0.36, area = 0.85 x width x height |
| weight split front/rear | gives the axle distances a and b, with a + b = wheelbase |
| steering lock (road wheel, degrees) and ratio | maker's data; else 32 degrees and 15:1 |
| tyre size | gives the rolling radius; must agree with the GLB hub height |

## Rules
- Follow the two shipped profiles as the pattern: `turbo_s_992()` and `rs_993(measured)`.
- `car_profile_valid` must pass (a `static_assert`): gearbox ratios descending, upshift below redline,
  a + b = wheelbase, understeer condition, positive sizes.
- Selection is in `App::load_car` (`src/core/App/AppInit.cpp`). Add the new profile there without changing
  what the default car gets: the golden tests pin the default behaviour.
- Add a test next to `tests/test_car_rig.cpp` for the new GLB and one for the profile.
- Units: SI in the profile; `src/utils/units/Units.h` at the world-unit boundary. Never type 1000 or 0.3048.

## Done when
`make test` is green, the owner drives the car, and top speed and 0-100 km/h are within about 10 % of the
published figures. Report the two measured numbers next to the published ones.
