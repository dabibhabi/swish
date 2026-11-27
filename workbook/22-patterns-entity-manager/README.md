# 22. An entity manager

> **Kind:** 🧩 patterns · **Effort:** 2-3 days (estimate) · **Needs:** none · **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/core/App/App.h` at line 70 and find every place that uses `m_car` in `src/core/App/*.cpp`
> - [ ] **Measure:** chase-camera snaps at rain 0 and 1.0, `make test` green, and the Geometry pass time from task 01
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** one owner for all cars that hands out safe ids; the player is entity 0, plus a second parked Porsche
> - [ ] **Done-check:** two differently painted Porsches on screen, and `tests/test_entity_manager.cpp` passes
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Today the game knows exactly one car, held in one variable. An **entity manager** is a coat check. You hand over
a car and get a numbered ticket. Later you show the ticket to get the car back. If the coat was collected and
the hook reused, an old ticket for that hook is refused, because each ticket also carries a visit number. Code
that wants "car 17" keeps the ticket, not a pointer to the coat.

## Why it matters

NPC traffic, replay cameras ("follow entity 17") and spray from other cars all need more than one car, and need
to name a car safely after it may have despawned. A raw pointer to a despawned car crashes, or worse, silently
points at a different car that reused the memory. This task puts a second Porsche on screen through one owner,
which is roadmap step A0's "many draw entries from the one Porsche mesh" and the replay design's "pose provider:
entity id to pose".

## What exists today

| File | What is there now |
|---|---|
| [src/core/App/App.h](../../src/core/App/App.h) line 70 | `std::unique_ptr<CarEntity> m_car;` the only car |
| [src/core/App/AppInit.cpp](../../src/core/App/AppInit.cpp) lines 419-502 | `App::load_car`: `m_modelManager->load_car(path)`, set-up, then `upload_dynamic_geometry(mesh, draws)` at line 502 |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 216-263 | per-frame input, `m_car->update(dt)`, wheel visuals, gauges |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 436-438 | the car's draw lists pushed to the renderer: dynamic, glass, windshield |
| [src/scene/Entity/CarEntity.h](../../src/scene/Entity/CarEntity.h) line 31, 49, 297 | `class CarEntity : public ModelEntity`, `update(float dt)`, `get_draw_calls()` |
| [src/scene/Entity/CarEntity.h](../../src/scene/Entity/CarEntity.h) lines 297-312 | `get_draw_calls`, the previous-frame model matrices for the velocity pass, `get_windshield_draw_calls` |
| [src/scene/SceneTypes.h](../../src/scene/SceneTypes.h) lines 290-320 | `struct DrawCall`: index range, `color`, `model`, `material`, `isPaint`, ... |
| [src/renderer/GeometryProducer/GeometryProducer.h](../../src/renderer/GeometryProducer/GeometryProducer.h) lines 60-72, 98 | one `SceneGeometry m_dynamic; // the car`, `upload_dynamic`, `update_dynamic_draw_calls`, `set_dynamic_prev_models` |
| [src/renderer/SceneGeometry/SceneGeometry.h](../../src/renderer/SceneGeometry/SceneGeometry.h) line 107 | `update_draw_calls` replaces the whole draw list each frame |
| [src/scene/ModelManager/ModelManager.h](../../src/scene/ModelManager/ModelManager.h) line 28 | `std::unique_ptr<CarEntity> load_car(const std::string& path);` |
| [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) section 3.4 | "A pool helps later for traffic cars: a fixed-capacity slot array ... with a free-list, added with the traffic work" |
| [docs/research/traffic-ai/roadmap/README.md](../../docs/research/traffic-ai/roadmap/README.md) section 3, row A0 | groundwork before traffic |
| [docs/research/traffic-ai/replay/README.md](../../docs/research/traffic-ai/replay/README.md) lines 259-268, 372 | pose provider by entity id; "player = 0" |

Important fact from the table: the renderer's dynamic slot holds **one mesh** but a **list** of draw calls. Two
cars that share the Porsche mesh can share the slot.

## Measure first

1. `scripts/arch/snap.sh ent-before-chase.png` with the chase camera, rain 0, and one at rain 1.0.
2. Run `make test` and note it is green. `tests/test_golden_car.cpp` is the safety net: the player's trajectory
   must not change.
3. Record the G-buffer / Geometry pass GPU time from task 01's table.
4. Count: `grep -c "m_car" src/core/App/*.cpp`. This is how many places know the single car.
5. Prediction: "A second car adds about N draw calls and X ms to Geometry. The golden car test stays green
   because ..."

## Your task

1. Write an `EntityManager` in `src/scene/` that owns cars and hands out generational handles.
2. The player is created first and is entity 0. `App` reaches the player through the manager.
3. Spawn a second car: the same Porsche, different paint colour, parked on the shoulder ahead of the start.
   Stretch: make it follow the player's lane at a fixed gap.
4. The manager updates every car and returns one combined draw list (and one combined previous-model list) for
   the renderer. The manager never includes a renderer or Vulkan header.
5. Despawn works: a handle to a despawned car is detectably dead, and its slot is reused by the next spawn.
6. Unit tests for the handle logic, with no window and no GPU.

## Done when

- [ ] Two Porsches on screen, different colours; the second one is lit, shadowed and wet like the first
- [ ] `tests/test_entity_manager.cpp` passes: spawn, get, despawn, stale handle returns null, slot reuse bumps the generation, iteration order is stable
- [ ] `make test` green, including `test_golden_car` (player physics untouched)
- [ ] `grep -rn "vulkan\|renderer/" src/scene/EntityManager` prints nothing
- [ ] Motion blur / TAA show no smear on the parked car (its previous-frame matrices are paired correctly)
- [ ] Rain 0 and 1.0 screenshots: the player car looks the same as before
- [ ] No shader changed, so `tests/golden/release_spv.sha256` is unchanged

## Think about it first

1. A `CarEntity*` held by a camera goes stale when the car despawns. What is the cheapest extra data that lets
   you *detect* that, instead of preventing it?
2. If cars live in a `std::vector<CarEntity>` and you erase from the middle, what happens to every index held
   elsewhere? What does a free list do instead?
3. Traffic code will later sort cars per lane. Should iteration order be slot order, spawn order, or
   unspecified? What breaks in a replay file if it is unspecified?
4. The renderer has one dynamic mesh. What must be true of two cars for them to share it? What changes when a
   truck model arrives?
5. The velocity pass pairs "draw i this frame" with "model i last frame". What happens to that pairing in the
   frame a car spawns or despawns?

> [!question] Interview nugget: MongoDB, Cockroach Labs
> "A stale pointer crashes or reads a different object. Why does a stale handle not, and what does each lookup cost?" You can price it in compares and cache lines only if you wrote the lookup yourself.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - Ownership today: `App.h` line 70, `AppInit.cpp` `load_car` (419-502), teardown order comment at `App.h` lines 61-64.
> - What the renderer accepts: `GeometryProducer.h` lines 60-72; `SceneGeometry::update_draw_calls` line 107.
> - What a car gives: `CarEntity::get_draw_calls`, `get_glass_draw_calls`, and the previous-model accessor near
>   `CarEntity.h` lines 297-305 (read the comment for the exact name).
> - Paint: `DrawCall::color` and `DrawCall::isPaint` in `SceneTypes.h`; `CarEntity::paint_materials()` line 72.
> - The pool advice: `docs/DESIGN_PATTERNS.md` section 3.4.
> - New class scaffold: `make new-class NAME=EntityManager DIR=scene`.

> [!hint]- Hint 2: the approach
>
> Split the work in two layers. First a tiny generic container, a **slot map**: an array of slots, each with a
> generation counter and an optional value, plus a list of free slot indices. A handle is `(index, generation)`.
> `get` checks the generation. It knows nothing about cars and is trivially testable.
>
> Then `EntityManager`: a slot map of `unique_ptr<CarEntity>` plus three loops (update all, gather draws, gather
> previous models). `App` keeps a handle for the player and asks for the pointer when it needs it, each frame,
> never storing it.
>
> For rendering, do not touch the renderer. Concatenate every car's draw calls into one vector and pass it to the
> existing `update_dynamic_draw_calls`. This works only while every car uses the uploaded Porsche mesh; say so in
> a comment and assert it.
>
> Order: slot map and tests, manager with only the player (screenshot must match), second car parked, repaint,
> previous-model pairing, despawn test.

> [!hint]- Hint 3: a snippet for the hard part
>
> The generation check is the whole trick. A slot's generation goes up every time it is freed, so old handles stop
> matching.
>
> ```cpp
> struct Handle {
>     uint32_t index      = 0;
>     uint32_t generation = 0;  // 0 = never valid; live slots start at 1
>     friend bool operator==(Handle, Handle) = default;
> };
>
> template <class T>
> T* SlotMap<T>::get(Handle h) {
>     if (h.index >= m_slots.size()) return nullptr;
>     Slot& s = m_slots[h.index];
>     return (s.generation == h.generation && s.value) ? &*s.value : nullptr;  // stale handle -> nullptr
> }
>
> template <class T>
> void SlotMap<T>::erase(Handle h) {
>     if (!get(h)) return;         // double free is a no-op, not a crash
>     Slot& s = m_slots[h.index];
>     s.value.reset();
>     ++s.generation;              // every outstanding handle to this slot is now dead
>     m_free.push_back(h.index);   // LIFO reuse keeps the array dense
> }
> ```

> [!question] Interview nugget: Bloomberg
> "Your generation is 32 bits. One slot is freed 2^32 times. What goes wrong, and how do you make it safe?" A pasted slot map never makes you ask this; writing `++s.generation` yourself does.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled. `CarEntity` member names come from `CarEntity.h`; check the exact name of the previous-model
> accessor there (the comment at lines 299-305 describes it).
>
> **`src/utils/containers/SlotMap.h`** (check `src/utils/README.md` for the right topic folder; std only):
>
> ```cpp
> #pragma once
> #include <cstdint>
> #include <optional>
> #include <vector>
>
> namespace swish::util {
>
> struct Handle {
>     uint32_t index = 0, generation = 0;  // generation 0 = null handle
>     friend bool operator==(Handle, Handle) = default;
> };
>
> template <class T>
> class SlotMap {
> public:
>     Handle insert(T value) {
>         uint32_t i;
>         if (!m_free.empty()) { i = m_free.back(); m_free.pop_back(); }
>         else { i = static_cast<uint32_t>(m_slots.size()); m_slots.emplace_back(); }
>         m_slots[i].value = std::move(value);
>         return {i, m_slots[i].generation};
>     }
>     T*   get(Handle h);    // Hint 3
>     void erase(Handle h);  // Hint 3
>     // Slot order: deterministic, independent of spawn history within a slot. Replay files rely on it.
>     template <class F> void for_each(F&& f) {
>         for (uint32_t i = 0; i < m_slots.size(); ++i)
>             if (m_slots[i].value) f(Handle{i, m_slots[i].generation}, *m_slots[i].value);
>     }
> private:
>     struct Slot { uint32_t generation = 1; std::optional<T> value; };
>     std::vector<Slot>     m_slots;
>     std::vector<uint32_t> m_free;
> };
>
> }  // namespace swish::util
> ```
>
> Why a slot array and not `std::unordered_map<id, T>`: iteration is in a fixed order, lookups are one index, and
> an id never needs hashing. Why `optional` and not placement new: simpler, and cars are few.
>
> **`src/scene/EntityManager/EntityManager.h`:**
>
> ```cpp
> #pragma once
> #include "scene/Entity/CarEntity.h"
> #include "scene/SceneTypes.h"
> #include "utils/containers/SlotMap.h"
>
> #include <memory>
> #include <vector>
>
> namespace swish {
>
> using EntityId = util::Handle;
>
> // Owns every car. The first spawn is the player (slot 0). Scene layer: no renderer, no Vulkan.
> class EntityManager {
> public:
>     EntityId   spawn(std::unique_ptr<CarEntity> car) { return m_cars.insert(std::move(car)); }
>     void       despawn(EntityId id) { m_cars.erase(id); }
>     CarEntity* get(EntityId id) { auto* p = m_cars.get(id); return p ? p->get() : nullptr; }
>
>     // Everything except the player: the player's update stays in App (input, corridor, physics model).
>     void update_npcs(EntityId player, float dt) {
>         m_cars.for_each([&](EntityId id, std::unique_ptr<CarEntity>& c) { if (id != player) c->update(dt); });
>     }
>
>     // One list for the renderer's single dynamic slot. Valid only while every car uses the same uploaded mesh.
>     void gather_draws(std::vector<DrawCall>& draws, std::vector<Mat4>& prevModels) {
>         draws.clear(); prevModels.clear();
>         m_cars.for_each([&](EntityId, std::unique_ptr<CarEntity>& c) {
>             const auto d = c->get_draw_calls();  // also refreshes the car's previous-model cache
>             draws.insert(draws.end(), d.begin(), d.end());
>             const auto& p = c->get_prev_draw_models();  // check the name in CarEntity.h
>             prevModels.insert(prevModels.end(), p.begin(), p.end());
>         });
>     }
>
> private:
>     util::SlotMap<std::unique_ptr<CarEntity>> m_cars;  // unique_ptr: CarEntity is large and not movable-cheap
> };
>
> }  // namespace swish
> ```
>
> **In `App`:** replace `std::unique_ptr<CarEntity> m_car;` with `EntityManager m_entities; EntityId m_player;`
> and, to keep the diff small, one private accessor `CarEntity* car() { return m_entities.get(m_player); }`.
> Rename `m_car->` to `car()->` mechanically. Declare `m_entities` where `m_car` was, so teardown order is
> unchanged (the comment at `App.h` 61-64 explains why order matters).
>
> **Second car** at the end of `load_car`:
>
> ```cpp
> auto npc = m_modelManager->load_car(car_path);  // loads the GLB again: fine for one car, see Pitfalls
> npc->set_position(car()->get_position() + car()->get_forward() * util::units::m(30.0f) + right * util::units::m(5.5f));
> npc->halt();
> m_npc = m_entities.spawn(std::move(npc));
> ```
>
> `right` is the player's right vector; check which accessor `CarEntity` offers. The offset uses `units::m`, never
> a typed `1000`.
>
> **Repaint:** after `gather_draws`, or better inside `CarEntity` behind a `set_paint_tint(Vec3)`, set
> `d.color.rgb` on draws where `d.isPaint`. Check how `gbuffer.frag` uses `color.a` first: the comment at
> `CarEntity.h` line 117 says alpha is a sentinel, so write only rgb.
>
> **Per frame**, replacing `App.cpp` line 436:
>
> ```cpp
> m_entities.update_npcs(m_player, dt);
> m_entities.gather_draws(m_drawScratch, m_prevScratch);
> m_renderer->update_dynamic_draw_calls(m_drawScratch);
> // and pass m_prevScratch wherever the single car's previous models are passed today
> ```
>
> Glass and windshield lists: glass may be concatenated the same way; the windshield list stays player-only
> because that pass draws the cockpit view.
>
> **Why not an ECS.** An ECS pays off with thousands of entities and many independent component types processed
> in bulk. Here there are tens of cars, all `CarEntity`, with one update function. A slot map gives stable ids,
> which is the only ECS feature the roadmap needs. Revisit when a second entity kind (pedestrian, cone, debris)
> shares systems with cars.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Keep `m_car`, add `std::vector<unique_ptr<CarEntity>> m_npcs` | ten minutes of work | ids are vector indices: erase shifts them; nothing detects a stale reference | a one-off demo you will delete |
| `std::shared_ptr` / `weak_ptr` to cars | standard; `weak_ptr::lock` detects death | ownership becomes unclear; a handle cannot be written to a replay file; refcount traffic | when lifetimes are truly shared (they are not: the manager owns) |
| Slot map with generational handles (Solution) | stable 8-byte ids; stale handles detected; serialisable; deterministic iteration | handle must be resolved each use; one more small container to test | default for "many things that spawn and despawn" |
| Slot map of full `CarEntity` values | no heap per car; better cache use | `CarEntity` is large and may not be cheaply movable; vector growth moves them | after the car is split into physics state and visuals (A0/T1) |
| Full ECS (EnTT or hand-written) | scales to many entity kinds and systems | a dependency or a week of work; rewrites `CarEntity` | several entity kinds with shared components |
| Second dynamic slot in `GeometryProducer` per car | supports different meshes | renderer change, more buffers, more passes to teach | when the first non-Porsche model arrives (roadmap A4) |

The Solution uses the slot map with `unique_ptr<CarEntity>` and reuses the single dynamic slot by concatenating
draw lists. It unblocks A0, replay targeting and task 29 without touching the renderer. It blocks nothing: a
later move to value storage or instanced drawing changes the inside of the manager only.

## Pattern in play

**Handle instead of pointer** (also called a generational index or slot map) plus an **object pool** with a free
list. The engineering idea underneath is **single owner**: one object owns the cars, everyone else holds a
ticket. Swish already does this with `MaterialId` (an index into `MaterialDescriptors`, not a pointer) and with
`Img::` names into the `ImageRegistry`. `App`'s `unique_ptr` members are the RAII half of the same idea.

## Pitfalls

- Storing the `CarEntity*` from `get()` across frames. Resolve the handle every time; that is the point.
- Spawning or despawning inside `for_each`. Collect ids first, apply after the loop.
- The previous-model list out of step with the draw list: the velocity pass then smears a car across the screen
  for one frame. On the spawn frame, previous equals current.
- `load_car` a second time parses the GLB and registers textures again. Fine for one extra car; for 30, share
  the mesh and material ids (that is A0's job, not this task's).
- Passing a `VkDevice` or `RendererServices` into the manager "just for upload". Scene code never calls Vulkan;
  `App` does the upload through the renderer.
- Handle `{0, 0}` must never be valid, or a default-constructed handle silently means "the player".

> [!question] Interview nugget: Google
> "You spawn a car inside `for_each` and the slot vector grows. What happens to the reference you are iterating?" You know the answer cold once you have seen it fail under AddressSanitizer.

## Resources

- **Fundamentals (read before any summary):** [RAII](https://en.cppreference.com/w/cpp/language/raii), [std::unique_ptr](https://en.cppreference.com/w/cpp/memory/unique_ptr), [std::vector (iterator invalidation)](https://en.cppreference.com/w/cpp/container/vector), [Data-Oriented Design and C++ (Acton)](https://www.youtube.com/watch?v=rX0ItVEVjHc)
- [docs/research/traffic-ai/roadmap/README.md](../../docs/research/traffic-ai/roadmap/README.md): A0 groundwork, A1 first traffic
- [docs/research/traffic-ai/replay/README.md](../../docs/research/traffic-ai/replay/README.md): pose provider, entity ids in the file format
- [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) sections 1 (class versus struct), 3.4 (object pool)
- [tasks/todo.md](../../tasks/todo.md): items A0 and T1
- [docs/tutorials/typed-cpp/00-index.md](../../docs/tutorials/typed-cpp/00-index.md): chapters 03 (strong types, for `EntityId`) and 11 (RAII ownership)
- [docs/architecture.md](../../docs/architecture.md) (listed in the docs index): layering rules
- cppreference, `std::optional` and `std::unique_ptr`: <https://en.cppreference.com/w/cpp/utility/optional>, <https://en.cppreference.com/w/cpp/memory/unique_ptr>
- Robert Nystrom, *Game Programming Patterns*, chapters "Object Pool" and "Component" (book; no link)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)
