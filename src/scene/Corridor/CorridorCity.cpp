#include "CorridorCity.h"

#include "CorridorDiamonds.h"
#include "CorridorDressing.h"
#include "CorridorEdges.h"
#include "CorridorNetwork.h"
#include "scene/RoadScene/MeshBuilder.h"
#include "utils/units/Units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <toml++/toml.hpp>

namespace swish {

namespace {
namespace dr = road::dressing;
using util::units::m;

template <class T>
void read(const toml::table& t, const char* k, T& out) {
    if (const auto v = t[k].value<T>()) out = *v;
}
template <class T, size_t N>
void read(const toml::table& t, const char* k, T (&out)[N]) {
    if (const toml::array* a = t[k].as_array())
        for (size_t i = 0; i < N && i < a->size(); ++i)
            if (const auto v = (*a)[i].value<T>()) out[i] = *v;
}
}  // namespace

CityParams city_params(const std::string& path) {
    CityParams  p;
    toml::table tbl;
    try {
        tbl = toml::parse_file(path);
    } catch (const toml::parse_error&) {
        return p;  // no file: no city
    }
    const toml::table* c = tbl["city"].as_table();
    if (!c) return p;
    read(*c, "reach", p.reach), read(*c, "max_lie", p.maxLie), read(*c, "setback", p.setback);
    read(*c, "street", p.street), read(*c, "yard", p.yard), read(*c, "tile", p.tile);
    read(*c, "grave_clear", p.graveClear), read(*c, "block", p.block);
    if (const toml::array* ds = (*c)["district"].as_array())
        for (const toml::node& n : *ds)
            if (const toml::table* d = n.as_table()) {
                CityDistrict x;
                read(*d, "exit", x.exit), read(*d, "fill", x.fill), read(*d, "mix", x.mix);
                read(*d, "floors", x.floors), read(*d, "tower", x.tower), read(*d, "lot", x.lot);
                p.districts.push_back(x);
            }
    return p;
}

float CityLot::radius() const { return 0.5f * m(std::hypot(len, dep)); }

std::vector<CityLot> city_lots(const CorridorNetwork& net, const CityParams& p, float density, float graves) {
    std::vector<CityLot>     out;
    const CorridorAlignment& lie = net.road(0);
    const CorridorGround&    g   = net.ground();
    if (!g.valid() || p.districts.size() < 2 || density <= 0.0f || p.block[0] <= 0.0f || p.block[1] <= 0.0f) return out;
    std::vector<double> ds;  // district start stations (-1 = exit not on the asset)
    for (const CityDistrict& d : p.districts) ds.push_back(exit_s(lie, d.exit));
    const double s0 = ds.front(), s1 = ds.back();
    if (s0 < 0.0 || s1 <= s0) return out;

    // Grid axis u along the LIE chord over the districts, v across; extent = that stretch of LIE + max_lie.
    const auto   a = lie.sample(s0), e = lie.sample(s1);
    const double L = std::hypot(e.x - a.x, e.z - a.z), ux = (e.x - a.x) / L, uz = (e.z - a.z) / L;
    double       u0 = 1e300, u1 = -1e300, v0 = 1e300, v1 = -1e300;
    for (double s = s0; s <= s1; s += m(50.0)) {
        const auto   sm = lie.sample(s);
        const double du = (sm.x - a.x) * ux + (sm.z - a.z) * uz, dv = -(sm.x - a.x) * uz + (sm.z - a.z) * ux;
        u0 = std::min(u0, du), u1 = std::max(u1, du), v0 = std::min(v0, dv), v1 = std::max(v1, dv);
    }
    const double ML = m(p.maxLie), BL = m(p.block[0]), BW = m(p.block[1]);
    const double pu = BL + m(p.street), pv = BW + m(p.street);
    const float  blockR = 0.5f * static_cast<float>(std::hypot(BL, BW)), reach = m(p.reach);

    // Cemetery stretches (D6 headstone fields, any road): no block within grave_clear past their edges.
    std::vector<std::array<double, 2>> tomb;
    for (int r = 0; graves > 0.0f && r < static_cast<int>(net.road_count()); ++r) {
        const CorridorAlignment& al = net.road(r);
        for (double s = 0.0; s < al.total_length(); s += m(25.0))
            if (dress_kit(al, s).graves > 0.0f) {
                const auto sm = al.sample(s);
                for (float t = al.outer_edge(sm); t <= al.outer_edge(sm) + m(p.graveClear); t += m(25.0f))
                    for (const float sg : {-1.0f, 1.0f}) tomb.push_back({sm.x - sm.tz * sg * t, sm.z + sm.tx * sg * t});
            }
    }

    // Ground that shows at (x, z): the LIE's own verge and D5 far strip near it (level, over the network field where
    // the LIE runs dipped), else the network field. `h` = a projection hint near (x, z).
    const float dg       = lie.header().grassY - lie.header().roadY;
    const auto  in_holes = [](const CorridorEdges::Spans& v, double s) {
        return std::any_of(v.begin(), v.end(), [&](const auto& k) { return s >= k.first && s <= k.second; });
    };
    const auto shown = [&](double x, double z, size_t& h) {
        const float y = g.height(x, z);
        double      s = 0.0;
        float       t = 0.0f;
        lie.project(x, z, h, s, t);
        const int   side = t >= 0.0f ? 1 : -1;
        const auto  sm   = lie.sample(s);
        const float E = lie.outer_edge(sm), lat = std::abs(t), ge = lie.header().grassExtent;
        if (s <= 0.0 || s >= lie.total_length() || in_holes(lie.verge_holes(), s) || in_holes(lie.side_holes(side), s))
            return y;
        if (lat < E + ge) return std::max(y, corridor_verge_y(lie, {}, side, s, lat));
        if (!lie.has_terrain() && lie.edges().far > 0.0f && lat < E + ge + corridor_far_ground(lie, side, s))
            return std::max(y, lie.ground_y(s) + dg - m(dr::kFarSink));
        return y;
    };

    for (int j = static_cast<int>(std::floor((v0 - ML) / pv)); j * pv < v1 + ML; ++j)
        for (int i = static_cast<int>(std::floor((u0 - ML) / pu)); i * pu < u1 + ML; ++i) {
            const double cu = (i + 0.5) * pu, cv = (j + 0.5) * pv;
            const double cx = a.x + ux * cu - uz * cv, cz = a.z + uz * cu + ux * cv;
            if (g.clearance(cx, cz, -1, reach + blockR) > reach) continue;  // no road near
            size_t h = 0;
            double s = 0.0;
            float  t = 0.0f;
            lie.project_global(cx, cz, h, s, t);
            if (std::abs(t) > ML || s < s0 || s >= s1) continue;
            size_t k = 0;
            for (size_t q = 0; q < ds.size(); ++q)
                if (ds[q] >= 0.0 && ds[q] <= s) k = q;
            const CityDistrict& d = p.districts[k];
            if (d.fill <= 0.0f || std::any_of(tomb.begin(), tomb.end(), [&](const auto& w) {
                    return std::hypot(w[0] - cx, w[1] - cz) < blockR + m(25.0f);
                }))
                continue;
            for (int row = 0; row < 2; ++row) {  // two lot rows back to back, fronts on the long streets
                const float sg = row ? 1.0f : -1.0f;
                const int   bi = 2 * i + row;
                float       x  = -0.5f * p.block[0];  // metres along the block
                for (int n = 0; n < 64; ++n) {
                    const float f = d.lot[0] + (d.lot[1] - d.lot[0]) * dress_rnd(bi, j * 64 + n, 401);
                    if (x + f > 0.5f * p.block[0]) break;
                    const float along = x + 0.5f * f;
                    x += f;
                    if (dress_rnd(bi, j * 64 + n, 403) >= d.fill * density) continue;  // a vacant lot
                    float pick = dress_rnd(bi, j * 64 + n, 405) * (d.mix[0] + d.mix[1] + d.mix[2] + d.mix[3]);
                    int   ty   = 0;
                    while (ty < 3 && pick >= d.mix[ty]) pick -= d.mix[ty++];
                    const dr::Bldg types[4] = {dr::Bldg::Tower, dr::Bldg::Office, dr::Bldg::Apartment,
                                               dr::Bldg::Warehouse};
                    CityLot        l;
                    l.type = types[ty];
                    // rowhouses touch (1 m gap); towers, offices and warehouses stand apart
                    l.len              = f - (l.type == dr::Bldg::Apartment ? 1.0f : 4.0f);
                    l.dep              = 0.5f * p.block[1] - 1.0f - p.yard * dress_rnd(bi, j * 64 + n, 407);
                    const float across = sg * (0.5f * p.block[1] - 1.0f - 0.5f * l.dep);  // 1 m off the sidewalk
                    const int*  fl     = l.type == dr::Bldg::Tower ? d.tower : d.floors;
                    const float fr     = dress_rnd(bi, j * 64 + n, 409);
                    l.floors           = l.type == dr::Bldg::Warehouse
                                             ? 1
                                             : fl[0] + static_cast<int>(fr * static_cast<float>(fl[1] - fl[0] + 1));
                    l.pick             = dress_rnd(bi, j * 64 + n, 411);
                    l.ux = static_cast<float>(ux), l.uz = static_cast<float>(uz);
                    l.x = cx + ux * m(along) - uz * m(across), l.z = cz + uz * m(along) + ux * m(across);
                    if (g.clearance(l.x, l.z, -1) - l.radius() < m(p.setback)) continue;
                    float y = shown(l.x, l.z, h);  // lowest corner: no wall foot shows on a slope
                    for (const float cs : {-0.5f, 0.5f})
                        for (const float cd : {-0.5f, 0.5f}) {
                            const double ox = m(cs * l.len), oz = m(cd * l.dep);
                            y = std::min(y, shown(l.x + ux * ox - uz * oz, l.z + uz * ox + ux * oz, h));
                        }
                    l.y = y - m(dr::kSink);
                    out.push_back(l);
                }
            }
        }
    return out;
}

std::vector<CorridorSegment> city_segments(const std::vector<CityLot>& lots, float tile) {
    std::vector<CorridorSegment>                                          out;
    const double                                                          T = m(std::max(tile, 100.0f));
    std::map<std::pair<long long, long long>, std::vector<DressBuilding>> tiles;
    for (const CityLot& l : lots) {
        const long long ti = static_cast<long long>(std::floor(l.x / T)),
                        tj = static_cast<long long>(std::floor(l.z / T));
        tiles[{ti, tj}].push_back({l.type,
                                   Vec3(static_cast<float>(l.x - static_cast<double>(ti) * T), l.y,
                                        static_cast<float>(l.z - static_cast<double>(tj) * T)),
                                   Vec3(l.ux, 0.0f, l.uz), Vec3(-l.uz, 0.0f, l.ux), l.floors, l.pick, l.len, l.dep});
    }
    for (const auto& [k, v] : tiles) {
        CorridorSegment seg;
        seg.originX = static_cast<double>(k.first) * T, seg.originZ = static_cast<double>(k.second) * T;
        MeshBuilder b(seg.mesh, seg.draws);
        emit_buildings(b, seg.draws, v);
        if (!seg.mesh.empty()) out.push_back(std::move(seg));
    }
    return out;
}

}  // namespace swish
