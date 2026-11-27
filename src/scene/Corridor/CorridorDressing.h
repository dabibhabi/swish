#pragma once

#include "CorridorDiamonds.h"
#include "CorridorScene.h"
#include "scene/RoadScene/RoadParams.h"
#include "utils/units/Units.h"

#include <vector>

namespace swish {

// ══════════════════════════════════════════════════════════════════════
// D5 roadside dressing (debug only; docs/endless-road.md D5). District kits
// (road::dressing::kKits, by exit number) pick the street lamps, the trees
// and the buildings beyond the edges; a skyline card stands in for Midtown.
// The release asset has no exit table, so none of this runs there.
// ══════════════════════════════════════════════════════════════════════

// Kit at station s: the last kit whose exit lies at or before s (the first kit before its exit).
const road::dressing::Kit& dress_kit(const CorridorAlignment& al, double s);

// Street lamps over [s0, s1) per kit: Queens median twin arms (60 m) + outer singles, Nassau / west Suffolk shoulder
// singles with shoebox or cobra heads, none east of exit 64. Steel, heads, lenses and pedestals are one draw each;
// one spot light per pole into `lamps`. `signs` (may be null): poles keep clear of gantry columns and roadside signs.
void emit_lamps(MeshBuilder& b, std::vector<DrawCall>& draws, std::vector<SpotLightDesc>& lamps,
                const CorridorAlignment& al, const std::vector<CorridorPath>& paths, const CorridorSigns* signs,
                double s0, double s1, double ox, double oz, const CorridorLook& look);

// VR-11 (debug): low-poly tree meshes (assets/trees/trees.glb, Quaternius CC0) and their LOD (config/trees.toml).
struct TreeModels {
    struct Part {
        std::vector<Vertex>   v;  // metres, trunk base at the origin, +y up
        std::vector<uint32_t> i;
    };
    Part  bark[4], leaf[4];                      // species in Kit::species order: oak, maple, pitch pine, scrub oak
    float height[4] = {1.0f, 1.0f, 1.0f, 1.0f};  // model height (m): a tree of height H scales by H / height
    float range     = 250.0f;                    // m: meshes inside, cards beyond
    float fade      = 20.0f;                     // m: dithered crossfade, +- this about `range`
    float lateral   = 100.0f;                    // m: only trees this near the centreline get a mesh
    float radius[4] = {};                        // model bounding radius about (0, height / 2, 0) (m)
    float transmit  = 0.5f;                      // leaf transmission [0, 1] (lighting.frag)
    Vec4  barkTint = Vec4(1.0f), leafTint = Vec4(1.0f), pineTint = Vec4(1.0f);
};
// Loaded once from the asset + config; null in release or when either is missing (cards only).
const TreeModels* tree_models();

// Trees (crossed cards, no sun shadow; with `trees`, meshes near the road that cast shadows, cards beyond) and
// buildings past the edges over tile [ts, te), kit at the tile middle. Per side: one atlas building draw (walls +
// roofs), one per VR-12 facade kind (walls), trees. Density al.edges().dress; out to the far ground.
void emit_dressing(MeshBuilder& b, std::vector<DrawCall>& draws, const CorridorAlignment& al,
                   const std::vector<CorridorPath>& paths, double ts, double te, double ox, double oz,
                   const TreeModels* trees = nullptr);

// One building: ground centre `base` (segment-local), long axis `ax`, `cx` across; len / dep in metres (0 = the
// type's kBldg footprint).
struct DressBuilding {
    road::dressing::Bldg type;
    Vec3                 base, ax, cx;
    int                  floors;
    float                pick;
    float                len = 0.0f, dep = 0.0f;
};
// Atlas walls + every roof in one draw, then one draw per VR-12 facade kind.
void emit_buildings(MeshBuilder& b, std::vector<DrawCall>& draws, const std::vector<DressBuilding>& placed);
// The dressing's stateless hash to [0, 1).
float dress_rnd(int a, int b, int c);

// VR-12 (debug): give a draw the world-space window grid of `g` (shaders/common/facade.glsl), lit at night.
inline void set_facade(DrawCall& d, const road::dressing::FacadeGrid& g) {
    d.facade       = Vec4(util::units::m(g.bay), util::units::m(g.storey), g.winW, g.winH);
    d.facadeTile   = util::units::m(g.tile);
    d.emissiveNits = road::dressing::kWindowNits;
}

// Skyline: one camera-facing card (draw 0) around a local origin at Midtown (originX/Z = its world position).
CorridorSegment skyline_segment(const CorridorAlignment& al);

// Per-frame card model for a camera at `cam` and the card origin at `anchor` (both render frame): scaled about the
// camera by k = kSkyDist / R and turned to face it, so bearing and angular size match a card at range R. False
// beyond kSkyMaxR (hide it). N8: face = false keeps a 3D far landmark's own heading (scale only), drawn at `dist`
// (WU; 0 = kSkyDist).
bool skyline_model(const Vec3& cam, const Vec3& anchor, Mat4& model, bool face = true, float dist = 0.0f);

}  // namespace swish
