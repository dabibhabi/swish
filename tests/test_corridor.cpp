#include "scene/Corridor/CorridorAlignment.h"
#include "scene/Corridor/CorridorBridges.h"
#include "scene/Corridor/CorridorDressing.h"
#include "scene/Corridor/CorridorDriver.h"
#include "scene/Corridor/CorridorEdges.h"
#include "scene/Corridor/CorridorEnds.h"
#include "scene/Corridor/CorridorLandmarks.h"
#include "scene/Corridor/CorridorRamps.h"
#include "scene/Corridor/CorridorSigns.h"
#include "scene/Corridor/CorridorSurface.h"
#include "scene/RoadGeometry/RoadGeometry.h"
#include "scene/RoadScene/MeshBuilder.h"
#include "utils/units/Units.h"

#include <algorithm>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace swish;
using Catch::Approx;

// ══════════════════════════════════════════════════════════════════════
// Phase 3a — real LIE corridor.
//
// Two things get tested here, both flagged by the phase doc as the parts that
// had to be got right before anything is built on top of them:
//
//   1. the coordinate transform (§4.1) — reimplemented independently and
//      checked against known real-world distances;
//   2. the compaction heuristic (§4.2) — its invariants, including the
//      curvature floor that stage 3a added after measuring what uniform
//      compression did to real curves.
//
// Plus the corridor-frame alignment queries and drivable bounds, which are
// what replaced the retired treadmill's world-X clamp.
// ══════════════════════════════════════════════════════════════════════

namespace {

constexpr double kWorldScale = swish::util::units::kWuPerMetre;  // 1 m = 1000 WU (Units.h)
constexpr double kEarthR     = 6378137.0;
constexpr double kMile       = 1609.344;

// ── 1. The coordinate transform, reimplemented from the spec ─────────
// Independent restatement of tools/lie_corridor.py::TangentPlane, so a change
// to one and not the other is caught rather than silently agreed with.
struct Plane {
    double lat0, lon0, psi;

    void to_plane(double lon, double lat, double& e, double& n) const {
        e = (lon - lon0) * kEarthR * std::cos(lat0 * M_PI / 180.0) * M_PI / 180.0;
        n = (lat - lat0) * kEarthR * M_PI / 180.0;
    }
    // -> engine (x, z) in metres. x = -n', z = -e' after rotating by -psi:
    // travel east maps to -Z and geographic south (right of eastbound travel)
    // maps to +X, matching cross((0,0,-1),(0,1,0)) = (1,0,0).
    void to_engine(double lon, double lat, double& x, double& z) const {
        double e, n;
        to_plane(lon, lat, e, n);
        const double c = std::cos(psi), s = std::sin(psi);
        x = -(-e * s + n * c);
        z = -(e * c + n * s);
    }
};

// The corridor's own tangent-plane origin, from the baked asset's provenance
// fields (route midpoint of the real I-495 chain).
Plane lie_plane(double psi = 0.0) { return Plane{40.762599, -73.721674, psi}; }

// Build a synthetic corridor asset on disk: a straight run along -Z with a
// lane-count taper in the middle. Lets the alignment/driver tests exercise the
// real loader and real header without depending on the baked 18 mi asset.
std::string write_synthetic(const char* name, int nStations, float spacing, float lanesA, float lanesB) {
    CorridorHeader h{};
    h.magic            = CorridorHeader::MAGIC;
    h.version          = CorridorHeader::VERSION;
    h.stationCount     = static_cast<uint32_t>(nStations);
    h.landmarkCount    = 1;
    h.stationSpacing   = spacing;
    h.segmentLength    = 1200000.0f;
    h.tileLength       = 300000.0f;
    h.laneWidth        = 3657.6f;
    h.medianHalfWidth  = 381.0f;
    h.innerShoulder    = 1219.2f;
    h.outerShoulder    = 3048.0f;
    h.barrierWidth     = 762.0f;
    h.barrierHeight    = 862.584f;
    h.grassExtent      = 36576.0f;
    h.edgeLine         = 152.4f;
    h.dashLength       = 3048.0f;
    h.dashGap          = 9144.0f;
    h.roadY            = 6.0f;
    h.grassY           = 0.0f;
    h.markingLift      = 5.0f;
    h.turnaroundLength = 220000.0f;
    h.startStation     = 340000.0f;
    h.compactionRadius = 900000.0f;
    h.compactionBlend  = 250000.0f;
    h.compactionFactor = 0.1854f;
    h.chordBearingDeg  = 5.282f;
    h.totalLength      = static_cast<double>(nStations - 1) * spacing;
    h.realLength       = h.totalLength * 1.734;
    h.originLat        = 40.762599;
    h.originLon        = -73.721674;

    std::vector<CorridorStation> st(nStations);
    for (int i = 0; i < nStations; ++i) {
        const float u = (nStations > 1) ? static_cast<float>(i) / static_cast<float>(nStations - 1) : 0.0f;
        st[i].x       = 0.0;
        st[i].z       = -static_cast<double>(i) * spacing;
        st[i].tx      = 0.0f;
        st[i].tz      = -1.0f;
        st[i].lanes   = lanesA + (lanesB - lanesA) * u;
        st[i].y       = 2000.0f * u;  // a steady climb, so interpolation is checkable
        st[i].bank    = 0.04f * u;
    }
    CorridorLandmark lm{};
    lm.station = 0.5 * h.totalLength;
    std::snprintf(lm.ref, sizeof(lm.ref), "38");

    const std::string path = std::string("./") + name;
    FILE*             f    = std::fopen(path.c_str(), "wb");
    REQUIRE(f != nullptr);
    std::fwrite(&h, sizeof(h), 1, f);
    std::fwrite(st.data(), sizeof(CorridorStation), st.size(), f);
    std::fwrite(&lm, sizeof(lm), 1, f);
    std::fclose(f);
    return path;
}

// ── 2. The compaction heuristic, reimplemented from the spec ─────────
double smoothstep(double t) {
    t = std::max(0.0, std::min(1.0, t));
    return t * t * (3.0 - 2.0 * t);
}

double landmark_weight(double s, const std::vector<double>& marks, double N, double W) {
    double d = 1e300;
    for (double m : marks) d = std::min(d, std::abs(s - m));
    if (d <= N) return 1.0;
    if (d >= N + W) return 0.0;
    return smoothstep(1.0 - (d - N) / W);
}

// f_i = max(w_i + c(1-w_i), min(1, R_floor/R_i))
double scale_at(double w, double radius, double c, double floorR) {
    const double g = (radius > 1e-9) ? std::min(1.0, floorR / radius) : 1.0;
    return std::max(w + c * (1.0 - w), g);
}

double total_length(const std::vector<double>& w, const std::vector<double>& radius, double step, double c,
                    double floorR) {
    double t = 0.0;
    for (size_t i = 0; i < w.size(); ++i) t += step * scale_at(w[i], radius[i], c, floorR);
    return t;
}

double solve_c(const std::vector<double>& w, const std::vector<double>& radius, double step, double target,
               double floorR) {
    double lo = 0.0, hi = 1.0;
    if (total_length(w, radius, step, hi, floorR) <= target) return 1.0;
    if (total_length(w, radius, step, lo, floorR) >= target) return 0.0;
    for (int i = 0; i < 80; ++i) {
        const double mid = 0.5 * (lo + hi);
        if (total_length(w, radius, step, mid, floorR) < target)
            lo = mid;
        else
            hi = mid;
    }
    return 0.5 * (lo + hi);
}

}  // namespace

// ══════════════════════════════════════════════════════════════════════
// Coordinate transform (spec §4.1)
// ══════════════════════════════════════════════════════════════════════

TEST_CASE("tangent plane: the origin maps to the engine origin", "[corridor][transform]") {
    const Plane p = lie_plane();
    double      x = 1.0, z = 1.0;
    p.to_engine(p.lon0, p.lat0, x, z);
    CHECK(x == Approx(0.0).margin(1e-9));
    CHECK(z == Approx(0.0).margin(1e-9));
}

TEST_CASE("tangent plane: one degree of latitude is ~111.2 km", "[corridor][transform]") {
    // Ground truth: a degree of latitude on the WGS84 sphere used here is
    // pi*R/180 = 111.320 km. This pins the north scale factor.
    const Plane p = lie_plane();
    double      e = 0.0, n = 0.0;
    p.to_plane(p.lon0, p.lat0 + 1.0, e, n);
    CHECK(e == Approx(0.0).margin(1e-6));
    CHECK(n / 1000.0 == Approx(111.320).epsilon(0.001));
}

TEST_CASE("tangent plane: longitude scale shrinks by cos(latitude)", "[corridor][transform]") {
    // At 40.76 N a degree of longitude is 111.320 * cos(40.7626) = 84.4 km.
    const Plane p = lie_plane();
    double      e = 0.0, n = 0.0;
    p.to_plane(p.lon0 + 1.0, p.lat0, e, n);
    CHECK(n == Approx(0.0).margin(1e-6));
    CHECK(e / 1000.0 == Approx(111.320 * std::cos(40.762599 * M_PI / 180.0)).epsilon(0.001));
}

TEST_CASE("tangent plane: real LIE end-to-end distance is right", "[corridor][transform]") {
    // Manhattan portal (-73.9747, 40.7460) to just past exit 49 (-73.4180,
    // 40.7878) — both taken from the checked-in OSM extract. Great-circle
    // distance between them is ~47.3 km; the corridor's ARC length is longer
    // (31.20 mi = 50.2 km) because the road is not a straight line. The chord
    // is what this transform must reproduce.
    const Plane p = lie_plane();
    double      x0, z0, x1, z1;
    p.to_engine(-73.9747, 40.7460, x0, z0);
    p.to_engine(-73.4180, 40.7878, x1, z1);
    const double chord = std::hypot(x1 - x0, z1 - z0);
    CHECK(chord / 1000.0 == Approx(47.3).epsilon(0.02));
    CHECK(chord < 31.20 * kMile);  // chord must be shorter than the arc
}

TEST_CASE("tangent plane: east maps to -Z and south maps to +X", "[corridor][transform]") {
    // The engine drives along -Z with +X to the driver's right
    // (cross((0,0,-1),(0,1,0)) = (1,0,0)); driving east, the right-hand side is
    // south. With psi = 0 (chord already due east) that fixes the whole map.
    const Plane p = lie_plane(0.0);
    double      x, z;
    p.to_engine(p.lon0 + 0.01, p.lat0, x, z);  // due EAST
    CHECK(z < 0.0);
    CHECK(x == Approx(0.0).margin(1e-6));

    p.to_engine(p.lon0, p.lat0 - 0.01, x, z);  // due SOUTH
    CHECK(x > 0.0);
    CHECK(z == Approx(0.0).margin(1e-6));
}

TEST_CASE("tangent plane: the rotation is a rigid motion (lengths preserved)", "[corridor][transform]") {
    // Whatever chord bearing is baked in, the map must not scale or shear —
    // only rotate and flip handedness. Distance between two fixed points is
    // therefore independent of psi.
    const double a[2] = {-73.90, 40.74};
    const double b[2] = {-73.50, 40.79};
    double       ref  = 0.0;
    for (double psiDeg : {0.0, 5.282, 37.0, -90.0, 180.0}) {
        const Plane p = lie_plane(psiDeg * M_PI / 180.0);
        double      x0, z0, x1, z1;
        p.to_engine(a[0], a[1], x0, z0);
        p.to_engine(b[0], b[1], x1, z1);
        const double d = std::hypot(x1 - x0, z1 - z0);
        if (ref == 0.0) ref = d;
        CHECK(d == Approx(ref).epsilon(1e-9));
    }
}

// ══════════════════════════════════════════════════════════════════════
// Compaction heuristic (spec §4.2)
// ══════════════════════════════════════════════════════════════════════

TEST_CASE("compaction: landmark windows are kept at real scale", "[corridor][compaction]") {
    const double              N = 900.0, W = 250.0;
    const std::vector<double> marks{5000.0, 20000.0};
    CHECK(landmark_weight(5000.0, marks, N, W) == Approx(1.0));
    CHECK(landmark_weight(5000.0 + N, marks, N, W) == Approx(1.0));
    CHECK(landmark_weight(5000.0 + N + W, marks, N, W) == Approx(0.0));
    // Monotonic decay across the blend, and continuous at both ends.
    double prev = 1.0;
    for (double d = N; d <= N + W; d += 10.0) {
        const double w = landmark_weight(5000.0 + d, marks, N, W);
        CHECK(w <= prev + 1e-12);
        prev = w;
    }
}

TEST_CASE("compaction: solved c hits the target length", "[corridor][compaction]") {
    // The whole point of solving rather than authoring c: the corridor lands on
    // the target instead of being hand-walked into the 16-20 mi band.
    const double              step = 10.0;
    const int                 n    = 5000;  // 50 km of route
    std::vector<double>       w(n), radius(n, 1e18);
    const std::vector<double> marks{8000.0, 25000.0, 41000.0};
    for (int i = 0; i < n; ++i) w[i] = landmark_weight(i * step, marks, 900.0, 250.0);

    for (double targetMi : {16.0, 18.0, 20.0}) {
        const double target = targetMi * kMile;
        const double c      = solve_c(w, radius, step, target, 500.0);
        CHECK(c > 0.0);
        CHECK(c < 1.0);
        CHECK(total_length(w, radius, step, c, 500.0) == Approx(target).epsilon(1e-6));
    }
}

TEST_CASE("compaction: total length is monotonic in c", "[corridor][compaction]") {
    // What makes the bisection in solve_compaction valid once the curvature
    // floor turns the closed form into a piecewise-linear one.
    const double        step = 10.0;
    const int           n    = 2000;
    std::vector<double> w(n), radius(n);
    for (int i = 0; i < n; ++i) {
        w[i]      = landmark_weight(i * step, {6000.0}, 900.0, 250.0);
        radius[i] = 400.0 + 3000.0 * std::abs(std::sin(i * 0.01));  // a mix of tight and straight
    }
    double prev = -1.0;
    for (double c = 0.0; c <= 1.0; c += 0.02) {
        const double L = total_length(w, radius, step, c, 500.0);
        CHECK(L >= prev - 1e-9);
        prev = L;
    }
}

TEST_CASE("compaction: the curvature floor never tightens a real curve past the floor", "[corridor][compaction]") {
    // The bug stage 3a found: compaction preserves heading and scales arc
    // length, so R' = R*f — compressing a curve makes it TIGHTER by 1/f. At
    // c = 0.455 with no floor, this corridor's minimum radius fell from a real
    // 99 m to 46 m and sub-500 m mileage went 1.05 km -> 6.05 km, i.e. it
    // invented corners. The floor bounds exactly that.
    constexpr double floorR = 500.0;
    for (double c : {0.05, 0.1854, 0.5, 0.9}) {
        for (double R : {80.0, 99.0, 250.0, 499.0, 500.0, 501.0, 1200.0, 5000.0, 1e18}) {
            const double f  = scale_at(0.0, R, c, floorR);
            const double Rp = R * f;
            // Either the compacted radius clears the floor, or the REAL radius
            // was already below it and was left untouched (f == 1).
            CHECK((Rp >= floorR - 1e-6 || f == Approx(1.0)));
            CHECK(f <= 1.0 + 1e-12);
            CHECK(f >= c - 1e-12);
        }
    }
}

TEST_CASE("compaction: a curve tighter than the floor is left at real scale", "[corridor][compaction]") {
    // The real 99 m tunnel-portal ramp must survive verbatim — it is real, and
    // no amount of compaction should be allowed to make it worse.
    CHECK(scale_at(0.0, 99.0, 0.1854, 500.0) == Approx(1.0));
    CHECK(scale_at(0.0, 99.0, 0.1854, 500.0) * 99.0 == Approx(99.0));
}

TEST_CASE("compaction: straight road takes the full compression", "[corridor][compaction]") {
    // Where there is no landmark and no curvature, f == c: straightaways are
    // where the length budget is spent, which is the heuristic's whole intent.
    CHECK(scale_at(0.0, 1e18, 0.1854, 500.0) == Approx(0.1854));
    CHECK(scale_at(1.0, 1e18, 0.1854, 500.0) == Approx(1.0));  // inside a landmark window
}

// ══════════════════════════════════════════════════════════════════════
// Alignment queries
// ══════════════════════════════════════════════════════════════════════

TEST_CASE("alignment: loads a baked asset and reports its header", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_a.bin", 101, 10000.0f, 3.0f, 4.0f);
    CorridorAlignment al;
    al.load(path);
    REQUIRE(al.valid());
    CHECK(al.header().stationCount == 101u);
    CHECK(al.total_length() == Approx(1000000.0));
    CHECK(al.landmarks().size() == 1u);
    CHECK(std::string(al.landmarks()[0].ref) == "38");
}

TEST_CASE("alignment: a bad magic or version is a hard error, not a silent fallback", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_bad.bin", 10, 10000.0f, 3.0f, 3.0f);
    // Corrupt the magic in place.
    FILE* f = std::fopen(path.c_str(), "r+b");
    REQUIRE(f != nullptr);
    uint32_t bad = 0xDEADBEEF;
    std::fwrite(&bad, sizeof(bad), 1, f);
    std::fclose(f);

    CorridorAlignment al;
    CHECK_THROWS(al.load(path));
    CHECK_THROWS(al.load("./definitely_not_a_corridor.bin"));
}

TEST_CASE("alignment: a v1 (flat) asset loads with zero height and bank", "[corridor][alignment]") {
    // Rewrite a synthetic v2 asset as v1: version 1, 28-byte station records.
    const std::string src  = write_synthetic("test_corridor_v2src.bin", 11, 10000.0f, 3.0f, 4.0f);
    CorridorAsset     a    = load_corridor_asset(src);
    a.header.version       = CorridorHeader::VERSION_FLAT;
    const std::string path = "./test_corridor_v1.bin";
    FILE*             f    = std::fopen(path.c_str(), "wb");
    REQUIRE(f != nullptr);
    std::fwrite(&a.header, sizeof(a.header), 1, f);
    for (const CorridorStation& st : a.stations) std::fwrite(&st, 28, 1, f);
    std::fwrite(a.landmarks.data(), sizeof(CorridorLandmark), a.landmarks.size(), f);
    std::fclose(f);

    CorridorAlignment al;
    al.load(path);
    CHECK(al.sample(50000.0).lanes == Approx(3.5f));
    CHECK(al.sample(50000.0).y == 0.0f);
    CHECK(al.sample(50000.0).bank == 0.0f);
    CHECK(al.landmarks().size() == 1);
}

TEST_CASE("alignment: exit and district blocks load, and lookups respect direction", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_exits.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment plain;
    plain.load(path);
    CHECK(plain.exits().empty());  // no trailing blocks is valid
    CHECK(plain.next_exit(0.0, false) == nullptr);
    CHECK(plain.district_at(0.0) == nullptr);

    auto mk = [](double s, const char* ref, bool wb, uint8_t district, const char* dest) {
        CorridorExit e{};
        e.station   = s;
        e.westbound = wb ? 1 : 0;
        e.district  = district;
        std::snprintf(e.ref, sizeof(e.ref), "%s", ref);
        std::snprintf(e.dest, sizeof(e.dest), "%s", dest);
        return e;
    };
    const CorridorExit ex[3] = {mk(200000.0, "31", false, 0, "Cross Island Parkway"),
                                mk(300000.0, "32", true, 0, "Little Neck Parkway"),
                                mk(700000.0, "49N", false, 1, "Huntington")};
    CorridorDistrict   di[2] = {};
    di[1].start              = 500000.0;
    std::snprintf(di[0].name, sizeof(di[0].name), "Queens");
    std::snprintf(di[1].name, sizeof(di[1].name), "Suffolk");
    const uint32_t exitHead[2] = {kCorridorExitTag, 3};
    const uint32_t distHead[2] = {kCorridorDistrictTag, 2};
    FILE*          f           = std::fopen(path.c_str(), "ab");
    REQUIRE(f != nullptr);
    std::fwrite(exitHead, sizeof(exitHead), 1, f);
    std::fwrite(ex, sizeof(CorridorExit), 3, f);
    std::fwrite(distHead, sizeof(distHead), 1, f);
    std::fwrite(di, sizeof(CorridorDistrict), 2, f);
    std::fclose(f);

    CorridorAlignment al;
    al.load(path);
    REQUIRE(al.exits().size() == 3);
    REQUIRE(al.districts().size() == 2);
    // Eastbound skips the westbound exit 32 between 31 and 49N.
    CHECK(std::string(al.next_exit(0.0, false)->ref) == "31");
    CHECK(std::string(al.next_exit(250000.0, false)->ref) == "49N");
    CHECK(al.next_exit(800000.0, false) == nullptr);
    // Westbound looks toward falling stations.
    CHECK(std::string(al.next_exit(900000.0, true)->ref) == "32");
    CHECK(al.next_exit(100000.0, true) == nullptr);
    CHECK(std::string(al.district_at(100000.0)->name) == "Queens");
    CHECK(std::string(al.district_at(500000.0)->name) == "Suffolk");

    // A truncated block is a hard error.
    f = std::fopen(path.c_str(), "ab");
    REQUIRE(f != nullptr);
    std::fwrite(exitHead, sizeof(exitHead), 1, f);
    std::fclose(f);
    CHECK_THROWS(al.load(path));
}

TEST_CASE("alignment: service-road block round-trips; absent block is empty", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_srvr.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment plain;
    plain.load(path);
    CHECK(plain.service_roads().empty());

    const CorridorServiceRoad sr[2]   = {{100000.0, 400000.0, 0, 3, 0, {}}, {150000.0, 900000.0, 1, 2, 1, {}}};
    const uint32_t            head[2] = {kCorridorSrvrTag, 2};
    FILE*                     f       = std::fopen(path.c_str(), "ab");
    REQUIRE(f != nullptr);
    std::fwrite(head, sizeof(head), 1, f);
    std::fwrite(sr, sizeof(CorridorServiceRoad), 2, f);
    std::fclose(f);

    CorridorAlignment al;
    al.load(path);
    REQUIRE(al.service_roads().size() == 2);
    CHECK(al.service_roads()[0].s1 == 400000.0);
    CHECK(al.service_roads()[0].lanes == 3);
    CHECK(al.service_roads()[1].westbound == 1);
    CHECK(al.service_roads()[1].source == 1);
    CHECK(al.exits().empty());  // other blocks stay optional
}

TEST_CASE("alignment: pavement block round-trips; surface_at picks the stretch", "[corridor][alignment][surface]") {
    const std::string path = write_synthetic("test_corridor_surf.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment plain;
    plain.load(path);
    CHECK(plain.surface_at(500000.0) == Pavement::Legacy);  // old assets still load, no block = legacy look

    const CorridorPavement pv[2]   = {{0.0, 3, {}}, {400000.0, 1, {}}};
    const uint32_t         head[2] = {kCorridorSurfTag, 2};
    FILE*                  f       = std::fopen(path.c_str(), "ab");
    REQUIRE(f != nullptr);
    std::fwrite(head, sizeof(head), 1, f);
    std::fwrite(pv, sizeof(CorridorPavement), 2, f);
    std::fclose(f);

    CorridorAlignment al;
    al.load(path);
    CHECK(al.surface_at(0.0) == Pavement::Worn);
    CHECK(al.surface_at(399999.0) == Pavement::Worn);
    CHECK(al.surface_at(400000.0) == Pavement::Concrete);
    CHECK(al.surface_at(1e9) == Pavement::Concrete);
}

TEST_CASE("alignment: full asset is concrete east of exit 64, asphalt west", "[corridor][alignment][surface]") {
    CorridorAlignment al;
    al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    const CorridorExit* e64 = nullptr;
    for (const CorridorExit& e : al.exits())
        if (!e.westbound && std::string(e.ref) == "64") e64 = &e;
    REQUIRE(e64 != nullptr);
    CHECK(al.surface_at(e64->station + 1000.0) == Pavement::Concrete);
    CHECK(al.surface_at(al.total_length()) == Pavement::Concrete);
    CHECK(al.surface_at(e64->station - 1000.0) != Pavement::Concrete);
    CHECK(al.surface_at(0.0) == Pavement::Worn);
}

TEST_CASE("alignment: sample interpolates position, tangent and lane taper", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_b.bin", 101, 10000.0f, 3.0f, 4.0f);
    CorridorAlignment al;
    al.load(path);

    auto a = al.sample(0.0);
    CHECK(a.z == Approx(0.0));
    CHECK(a.lanes == Approx(3.0f));
    CHECK(a.tz == Approx(-1.0f));

    auto mid = al.sample(500000.0);
    CHECK(mid.z == Approx(-500000.0));
    CHECK(mid.lanes == Approx(3.5f));
    CHECK(mid.y == Approx(1000.0f));
    CHECK(mid.bank == Approx(0.02f));
    CHECK(a.y == Approx(0.0f));
    CHECK(al.sample(1e9).y == Approx(2000.0f));

    // Halfway between two stations.
    auto q = al.sample(15000.0);
    CHECK(q.z == Approx(-15000.0));

    // Clamped, never extrapolated, at both ends.
    CHECK(al.sample(-1e6).z == Approx(0.0));
    CHECK(al.sample(1e9).z == Approx(-1000000.0));
    CHECK(al.sample(1e9).lanes == Approx(4.0f));

    // Tangents stay unit length after interpolation.
    for (double s = 0.0; s <= 1000000.0; s += 7333.0) {
        auto sm = al.sample(s);
        CHECK(std::hypot(sm.tx, sm.tz) == Approx(1.0f).epsilon(1e-5));
    }
}

TEST_CASE("alignment: project recovers station and signed lateral", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_c.bin", 101, 10000.0f, 4.0f, 4.0f);
    CorridorAlignment al;
    al.load(path);

    // Travel is -Z, so right-of-travel is +X. A point +5000 WU in X off the
    // centreline at z = -300000 must read as lateral +5000 (eastbound side).
    size_t hint = 0;
    double s    = 0.0;
    float  lat  = 0.0f;
    al.project_global(5000.0, -300000.0, hint, s, lat);
    CHECK(s == Approx(300000.0).margin(1.0));
    CHECK(lat == Approx(5000.0f).margin(1.0f));

    // Mirror: -X is the westbound side.
    al.project_global(-5000.0, -300000.0, hint, s, lat);
    CHECK(s == Approx(300000.0).margin(1.0));
    CHECK(lat == Approx(-5000.0f).margin(1.0f));

    // The incremental (hinted) path must agree with the global one — this is
    // what the per-frame car tracking relies on.
    size_t h2 = al.index_at(295000.0);
    double s2 = 0.0;
    float  l2 = 0.0f;
    al.project(5000.0, -300000.0, h2, s2, l2);
    CHECK(s2 == Approx(300000.0).margin(1.0));
    CHECK(l2 == Approx(5000.0f).margin(1.0f));
}

TEST_CASE("alignment: surface height adds the profile and the cross slope", "[corridor][alignment]") {
    // Synthetic asset: y climbs 0 -> 2000 WU and bank 0 -> 0.04 over 1,000,000 WU.
    const std::string path = write_synthetic("test_corridor_surf.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    CHECK(al.surface_y(0.0, 5000.0f) == Approx(al.road_y()));
    // Halfway: y = 1000, bank = 0.02. Right of centre is lower, left is higher.
    CHECK(al.surface_y(500000.0, 0.0f) == Approx(al.road_y() + 1000.0f));
    CHECK(al.surface_y(500000.0, 10000.0f) == Approx(al.road_y() + 1000.0f - 200.0f));
    CHECK(al.surface_y(500000.0, -10000.0f) == Approx(al.road_y() + 1000.0f + 200.0f));
}

TEST_CASE("alignment: cross-section offsets grow with lane count", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_d.bin", 11, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    const CorridorHeader& h = al.header();

    // paint_outer = median + inner shoulder + lanes*laneWidth
    CHECK(al.paint_inner(3.0f) == Approx(h.medianHalfWidth + h.innerShoulder));
    CHECK(al.paint_outer(3.0f) == Approx(h.medianHalfWidth + h.innerShoulder + 3.0f * h.laneWidth));
    CHECK(al.paint_outer(4.0f) - al.paint_outer(3.0f) == Approx(h.laneWidth));
    // The travelled way always sits inside the outer edge (shoulder beyond it).
    CHECK(al.outer_edge(3.0f) > al.paint_outer(3.0f));
    CHECK(al.inner_edge(3.0f) < al.paint_inner(3.0f));
}

TEST_CASE("alignment: turn-around pads exist only at the two ends", "[corridor][alignment]") {
    const std::string path = write_synthetic("test_corridor_e.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    const double pad = al.header().turnaroundLength;
    CHECK(al.in_turnaround(0.0));
    CHECK(al.in_turnaround(pad * 0.5));
    CHECK_FALSE(al.in_turnaround(pad * 2.0));
    CHECK_FALSE(al.in_turnaround(al.total_length() * 0.5));
    CHECK(al.in_turnaround(al.total_length()));
}

// ══════════════════════════════════════════════════════════════════════
// Drivable bounds — what replaced the treadmill's world-X clamp
// ══════════════════════════════════════════════════════════════════════

TEST_CASE("driver: bounds confine the car to its own carriageway", "[corridor][driver]") {
    const std::string path = write_synthetic("test_corridor_f.bin", 401, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    CorridorDriver d;
    d.set_alignment(&al);

    const double s = 2000000.0;  // well clear of both turn-around pads
    REQUIRE_FALSE(al.in_turnaround(s));

    float lo = 0.0f, hi = 0.0f;
    d.carriageway_bounds(s, +1, lo, hi);  // committed eastbound
    CHECK(lo > 0.0f);                     // never crosses the median
    CHECK(hi > lo);
    CHECK(hi < al.outer_edge(3.0f));   // stays inside the shoulder
    CHECK(hi > al.paint_outer(3.0f));  // but the shoulder IS run-off room

    float lo2 = 0.0f, hi2 = 0.0f;
    d.carriageway_bounds(s, -1, lo2, hi2);  // westbound mirrors it
    CHECK(hi2 < 0.0f);
    CHECK(lo2 == Approx(-hi));
    CHECK(hi2 == Approx(-lo));

    RoadGeometry::clear_flat_surface();
}

TEST_CASE("driver: bounds open across the median inside a turn-around pad", "[corridor][driver]") {
    const std::string path = write_synthetic("test_corridor_g.bin", 401, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    CorridorDriver d;
    d.set_alignment(&al);

    float lo = 0.0f, hi = 0.0f;
    d.carriageway_bounds(0.0, +1, lo, hi);
    CHECK(lo < 0.0f);  // the U-turn needs the other side reachable
    CHECK(hi > 0.0f);
    CHECK(lo == Approx(-hi));

    RoadGeometry::clear_flat_surface();
}

TEST_CASE("driver: attaching an alignment redirects the surface-height query", "[corridor][driver]") {
    // A curving alignment makes world X meaningless as a lateral offset, so the
    // crown formula cannot be used; the corridor is flat instead, and geometry
    // and physics must read the SAME height.
    const std::string path = write_synthetic("test_corridor_h.bin", 11, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);

    RoadGeometry::clear_flat_surface();
    const float crowned = RoadGeometry::road_surface_y(6501.0f);

    CorridorDriver d;
    d.set_alignment(&al);
    CHECK(RoadGeometry::flat_surface());
    // Same height everywhere, and it is the asset's roadY.
    CHECK(RoadGeometry::road_surface_y(6501.0f) == Approx(al.road_y()));
    CHECK(RoadGeometry::road_surface_y(-250000.0f) == Approx(al.road_y()));
    CHECK(RoadGeometry::road_surface_y(0.0f) == Approx(al.road_y()));

    // ...and the legacy crown path is restored exactly when it is turned off,
    // so nothing on the retired authored road changed.
    RoadGeometry::clear_flat_surface();
    CHECK_FALSE(RoadGeometry::flat_surface());
    CHECK(RoadGeometry::road_surface_y(6501.0f) == Approx(crowned));
}

// ══════════════════════════════════════════════════════════════════════
// Float32 safety — the spec §7 risk this stage had to confirm
// ══════════════════════════════════════════════════════════════════════

// Exact float32 ULP at v (one step of the bit pattern).
static double f32_ulp(double v) {
    const float f = static_cast<float>(v);
    return static_cast<double>(std::nextafter(f, std::numeric_limits<float>::infinity())) - static_cast<double>(f);
}

TEST_CASE("precision: the corridor's real scale is 2.9e7 WU, not 3e10", "[corridor][precision]") {
    // Correcting the record. The phase doc's §7 risk note put an 18-20 mi
    // corridor at ~3e10 WU "far beyond float32's exact-integer range". That
    // applied WORLD_SCALE twice: one mile is 1609.344 m x 1000 WU/m =
    // 1.609e6 WU, so 18 mi is 2.897e7 WU — a thousand times smaller.
    const double mileWU = kMile * kWorldScale;
    CHECK(mileWU == Approx(1609344.0));

    const double farEnd = 18.0 * mileWU;
    CHECK(farEnd == Approx(2.8968192e7));
    CHECK(farEnd < 1.0e8);  // NOT 3e10

    // At that magnitude float32's ULP is 2 WU = 2 mm, so absolute coordinates
    // are in fact usable — the 2048 WU (2 m) quantisation the note feared only
    // appears at the 3e10 it assumed.
    CHECK(f32_ulp(farEnd) == Approx(2.0));
    CHECK(f32_ulp(3.0e10) == Approx(2048.0));
}

TEST_CASE("precision: segment-local coordinates and the rebase are still worth it", "[corridor][precision]") {
    // 2 mm is survivable but marginal; the segment scheme costs nothing and
    // buys two orders of magnitude.
    CHECK(f32_ulp(6.0e5) < 0.07);  // segment-local vertex (~600 m from origin)
    CHECK(f32_ulp(1.2e6) < 0.13);  // car/camera under the rebase threshold
    CHECK(f32_ulp(2.4e6) < 0.26);  // a segment offset out at the far plane

    // The round trip the mesh generator + driver actually perform:
    //   vertex = float(worldPos - segmentOrigin)   [small, precise]
    //   offset = float(segmentOrigin + shift)      [computed in double]
    // must reconstruct the world position to well under a world unit even at
    // the corridor's east end.
    const double origin = -2.65e7;
    double       worst  = 0.0;
    for (double d = -600000.0; d <= 600000.0; d += 7333.0) {
        const double world  = origin + d;
        const float  vLocal = static_cast<float>(world - origin);
        const double back   = static_cast<double>(vLocal) + origin;
        worst               = std::max(worst, std::abs(back - world));
    }
    CHECK(worst < 0.1);

    // For contrast: the same sweep stored as ABSOLUTE float32 loses about a
    // world unit — the 2 WU ULP, halved by round-to-nearest. (Any individual
    // sample can land exactly on a representable value, so this has to be
    // measured over the sweep, not at one point.)
    double worstAbs = 0.0;
    for (double d = -600000.0; d <= 600000.0; d += 7333.0) {
        const double world = origin + d;
        worstAbs           = std::max(worstAbs, std::abs(static_cast<double>(static_cast<float>(world)) - world));
    }
    CHECK(worstAbs >= 0.5);
    CHECK(worstAbs > 10.0 * worst);
    CHECK(f32_ulp(origin) == Approx(2.0));
}

TEST_CASE("driver: a committed westbound car cannot be handed eastbound bounds", "[corridor][driver]") {
    // The bug this guards: bounds derived from the INSTANTANEOUS lateral sign
    // let one long frame (dt capped at 1/15 s, top speed 92,000 WU/s => 6.1 m
    // of lateral travel) cross the ~3.8 m median and then be told "you are
    // westbound now, carry on". The side is committed state, so the same
    // position on the wrong side of the median still gets its own side's band.
    const std::string path = write_synthetic("test_corridor_i.bin", 401, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    CorridorDriver d;
    d.set_alignment(&al);

    const double s = 2000000.0;
    REQUIRE_FALSE(al.in_turnaround(s));

    float ebLo = 0.0f, ebHi = 0.0f, wbLo = 0.0f, wbHi = 0.0f;
    d.carriageway_bounds(s, +1, ebLo, ebHi);
    d.carriageway_bounds(s, -1, wbLo, wbHi);

    // The two bands are disjoint and the median sits between them, so a clamp
    // can never place a car on the far side of the barrier.
    CHECK(ebLo > 0.0f);
    CHECK(wbHi < 0.0f);
    CHECK(wbHi < ebLo);
    // A westbound-committed car sitting at an eastbound lateral is pulled BACK
    // across, not accepted where it is.
    const float strayed = +5000.0f;
    CHECK(std::clamp(strayed, wbLo, wbHi) == Approx(wbHi));
    CHECK(std::clamp(strayed, wbLo, wbHi) < 0.0f);

    RoadGeometry::clear_flat_surface();
}

// ── C1: ramps and service roads in corridor frames ───────────────────
// Synthetic road runs down -Z, so right of travel is +X: a frame's x is its lateral offset.
// Bands are level on the plane's high edge: surface_y(s, lat) + |bank| * halfWidth.
namespace {
float band_y(const CorridorAlignment& al, const CorridorPath& p, double s, float lat) {
    return al.surface_y(s, lat) + std::abs(al.sample(s).bank) * p.halfWidth;
}
}  // namespace

TEST_CASE("ramps: service road sits at surface_y + dy at its offset", "[corridor][ramps]") {
    const std::string path = write_synthetic("test_corridor_ramps_a.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    const CorridorPath p = corridor_service_road(al, 200000.0, 400000.0, 1500.0f);
    const auto         f = corridor_path_frames(al, p, 0.0, 1e9, 0.0, 100000.0);
    REQUIRE(f.size() == 21u);
    for (const SweepFrame& fr : f) {
        const double s = -(static_cast<double>(fr.center.z) + 100000.0);
        CHECK(fr.center.x == Approx(p.lat0));
        CHECK(fr.center.y == Approx(band_y(al, p, s, p.lat0) + 1500.0f));
    }
    // Emitted asphalt vertex carries the same height (bank 0: the band is level across).
    MeshData              mesh;
    std::vector<DrawCall> draws;
    MeshBuilder           b(mesh, draws);
    emit_corridor_path(b, f, p, Vec4(1.0f), Vec4(1.0f), Vec4(1.0f), 1000.0f);
    REQUIRE(!mesh.getVertices().empty());
    CHECK(mesh.getVertices()[0].position.y == Approx(band_y(al, p, 200000.0, p.lat0) + 1500.0f));
    CHECK(mesh.getVertices()[0].position.x == Approx(p.lat0 - p.halfWidth));
    CHECK(draws.size() == 5u);  // asphalt, two white edges, double yellow
}

TEST_CASE("ramps: exit ramp leaves the shoulder at mainline height and lands on the service road",
          "[corridor][ramps]") {
    const std::string path = write_synthetic("test_corridor_ramps_b.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    const CorridorPath r = corridor_exit_ramp(al, 300000.0, 2000.0f);
    const CorridorPath v = corridor_service_road(al, r.s1, r.s1 + 100000.0, 2000.0f);
    CHECK(r.lat0 == Approx(al.outer_edge(3.0f) + r.halfWidth));
    CHECK(r.lat1 == Approx(v.lat0 - 0.5f * v.halfWidth));  // near-lane centre
    const auto f = corridor_path_frames(al, r, 0.0, 1e9, 0.0, 0.0);
    REQUIRE(f.size() >= 2u);
    CHECK(f.front().center.x == Approx(r.lat0));
    CHECK(f.front().center.y == Approx(band_y(al, r, r.s0, r.lat0)));
    CHECK(f.back().center.x == Approx(r.lat1));
    CHECK(f.back().center.y == Approx(band_y(al, r, r.s1, r.lat1) + 2000.0f));
    // Smoothstep: halfway along, halfway across.
    const auto h = corridor_path_frames(al, r, 0.0, 0.5 * (r.s0 + r.s1), 0.0, 0.0);
    CHECK(h.back().center.x == Approx(0.5f * (r.lat0 + r.lat1)));
}

TEST_CASE("ramps: a ramp split at a segment edge meets itself", "[corridor][ramps]") {
    const std::string path = write_synthetic("test_corridor_ramps_c.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    const CorridorPath r    = corridor_exit_ramp(al, 300000.0, 2000.0f);
    const double       edge = r.s0 + 123456.0;
    const auto         a    = corridor_path_frames(al, r, 0.0, edge, 0.0, 0.0);
    const auto         b    = corridor_path_frames(al, r, edge, 1e9, 0.0, 0.0);
    REQUIRE(a.size() >= 2u);
    REQUIRE(b.size() >= 2u);
    CHECK(a.back().center.x == Approx(b.front().center.x));
    CHECK(a.back().center.y == Approx(b.front().center.y));
    CHECK(a.back().center.z == Approx(b.front().center.z));
    CHECK(corridor_path_frames(al, r, 0.0, r.s0, 0.0, 0.0).empty());  // no overlap, nothing emitted
}

TEST_CASE("ramps: crossover runs EB inner lane to WB inner lane on the mainline surface", "[corridor][ramps]") {
    const std::string path = write_synthetic("test_corridor_ramps_d.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    const CorridorPath c = corridor_crossover(al, 500000.0, 50000.0);
    const auto         f = corridor_path_frames(al, c, 0.0, 1e9, 0.0, 0.0);
    REQUIRE(f.size() >= 2u);
    CHECK(f.front().center.x > 0.0f);
    CHECK(f.back().center.x == Approx(-f.front().center.x));
    CHECK(f.back().center.y == Approx(band_y(al, c, c.s1, c.lat1)));
}

// ── C2b: diamonds ────────────────────────────────────────────────────
namespace {
const CorridorPath* find_path(const std::vector<CorridorPath>& v, CorridorPath::Kind k, int side, double s) {
    for (const CorridorPath& p : v)
        if (p.kind == k && p.side == side && p.s0 <= s && p.s1 >= s) return &p;
    return nullptr;
}
}  // namespace

TEST_CASE("diamonds: mainline dip is 0 far from a crossroad and full depth at it", "[corridor][diamonds]") {
    const std::string path = write_synthetic("test_corridor_dia_a.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    CHECK(al.dip(500000.0) == 0.0f);  // no grading, no dip (release)
    al.set_grading({{500000.0, 6500.0f, 300000.0f, 300000.0f}}, 350000.0f, 10000.0f);
    CHECK(al.dip(500000.0) == Approx(6500.0f));
    CHECK(al.dip(149000.0) == 0.0f);
    CHECK(al.dip(851000.0) == 0.0f);
    CHECK(al.dip(675000.0) == Approx(3250.0f));  // smoothstep midpoint
    CHECK(al.surface_y(500000.0, 0.0f) == Approx(al.ground_y(500000.0) - 6500.0f));
}

TEST_CASE("diamonds: service road on level ground; ramps meet mainline and service road", "[corridor][diamonds]") {
    const std::string path = write_synthetic("test_corridor_dia_b.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    al.set_grading({{500000.0, 6500.0f, 300000.0f, 300000.0f}}, 350000.0f, 10000.0f);
    const auto paths = corridor_diamond_paths(al);
    CHECK(paths.size() == 8u);  // per side: service road split at the crossroad (stub here) + two ramps
    for (const int side : {+1, -1}) {
        const CorridorPath* sr = find_path(paths, CorridorPath::Kind::Service, side, 420000.0);
        REQUIRE(sr != nullptr);
        const PathPoint q = corridor_path_at(al, *sr, 420000.0);
        CHECK(q.y == Approx(al.ground_y(420000.0)));
        CHECK(std::abs(q.lat) == Approx(al.outer_edge(3.0f) + al.sr_strip() + 150.0f + sr->halfWidth));
        CHECK(q.lat * static_cast<float>(side) > 0.0f);
        // Ramp before the crossroad: mainline end at s0, service-road end at s1 (both lifted kLiftWu).
        const CorridorPath* r = find_path(paths, CorridorPath::Kind::Ramp, side, 300000.0);
        REQUIRE(r != nullptr);
        CHECK(r->s1 == Approx(440000.0));
        const PathPoint a = corridor_path_at(al, *r, r->s0), b = corridor_path_at(al, *r, r->s1);
        CHECK(a.y == Approx(band_y(al, *r, r->s0, a.lat) + diamond::kLiftWu));
        CHECK(b.y == Approx(corridor_path_at(al, *sr, r->s1).y + diamond::kLiftWu));
        CHECK(std::abs(b.lat) - r->halfWidth == Approx(std::abs(q.lat) - sr->halfWidth + 300.0f));  // inner edge line
    }
}

TEST_CASE("diamonds: EB/WB exits pair into crossroads on the real full asset", "[corridor][diamonds]") {
    CorridorAlignment al;
    al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    const auto cr = corridor_crossroads(al, 6500.0f);
    CHECK(cr.size() == 26u);  // 2026-11-20 bake: 58 exit numbers, minus close neighbours and the end pads; N3/N4:
                              // the real junctions own exits 16, 17 and 22; N5: 26-28 and 31 (the Clearview, the CIP)
    for (size_t i = 0; i < cr.size(); ++i) {
        CHECK(cr[i].depth >= 6500.0f);
        CHECK(cr[i].lenBefore >= 300000.0f);
        CHECK(cr[i].lenAfter <= 500000.0f);
        if (i) CHECK(cr[i].s - cr[i - 1].s >= 900000.0);
    }
}

// ── C3: drivable surface over the diamond ────────────────────────────
namespace {
bool covers(const std::vector<DriveSpan>& v, float lat) {
    for (const DriveSpan& sp : v)
        if (lat >= sp.lo && lat <= sp.hi) return true;
    return false;
}
}  // namespace

TEST_CASE("drive: ramp mid-length has ramp height, grass strip is off-surface", "[corridor][drive]") {
    const std::string path = write_synthetic("test_corridor_drv_a.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    al.set_grading({{500000.0, 6500.0f, 300000.0f, 300000.0f}}, 350000.0f, 10000.0f);
    const auto          paths = corridor_diamond_paths(al);
    const CorridorPath* r     = find_path(paths, CorridorPath::Kind::Ramp, +1, 300000.0);
    REQUIRE(r != nullptr);
    const double       sm = 0.5 * (r->s0 + r->s1);
    const PathPoint    pt = corridor_path_at(al, *r, sm);
    const DriveSurface d  = drive_surface(al, paths, sm, pt.lat);
    CHECK(d.piece == DrivePiece::Ramp);
    CHECK(d.y == Approx(pt.y));
    CHECK(d.y > al.surface_y(sm, pt.lat) + 1000.0f);  // climbing out of the cut, well above the mainline plane

    // Between the crossroad and the after-ramp: grass between mainline and service road.
    const float grass = al.outer_edge(3.0f) + 0.5f * al.sr_strip();
    CHECK(drive_surface(al, paths, 550000.0, grass).piece == DrivePiece::None);
    CHECK(drive_surface(al, paths, 550000.0, -grass).piece == DrivePiece::None);
    CHECK_FALSE(covers(drive_spans(al, paths, 550000.0, +1, CorridorDriver::kLaneInset), grass));
}

TEST_CASE("drive: spans join mainline and ramp at the gore, and mainline-only matches the old clamp",
          "[corridor][drive]") {
    const std::string path = write_synthetic("test_corridor_drv_b.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    CorridorDriver dr;
    dr.set_alignment(&al);
    float lo = 0.0f, hi = 0.0f;
    dr.carriageway_bounds(200000.0, -1, lo, hi);
    const auto plain = drive_spans(al, {}, 200000.0, -1, CorridorDriver::kLaneInset);
    REQUIRE(plain.size() == 1u);
    CHECK(plain[0].lo == lo);
    CHECK(plain[0].hi == hi);

    al.set_grading({{500000.0, 6500.0f, 300000.0f, 300000.0f}}, 350000.0f, 10000.0f);
    const auto          paths = corridor_diamond_paths(al);
    const CorridorPath* r     = find_path(paths, CorridorPath::Kind::Ramp, +1, 300000.0);
    REQUIRE(r != nullptr);
    const double s    = r->s0 + 10000.0;  // 10 m into the diverge
    const auto   gore = drive_spans(al, paths, s, +1, CorridorDriver::kLaneInset);
    REQUIRE(gore.size() == 1u);  // one window: the car can drift from the lane onto the ramp
    CHECK(covers(gore, al.paint_outer(3.0f) - 0.5f * al.header().laneWidth));
    CHECK(covers(gore, corridor_path_at(al, *r, s).lat + 1000.0f));
    // Near the landing the ramp has joined the service road and grass separates both from the mainline.
    CHECK(drive_spans(al, paths, 430000.0, +1, CorridorDriver::kLaneInset).size() == 2u);
    RoadGeometry::clear_flat_surface();
}

TEST_CASE("drive: service road is continuous across the crossroad", "[corridor][drive]") {
    const std::string path = write_synthetic("test_corridor_drv_c.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    al.set_grading({{500000.0, 6500.0f, 300000.0f, 300000.0f}}, 350000.0f, 10000.0f);
    const auto paths = corridor_diamond_paths(al);
    for (const int side : {+1, -1}) {
        const CorridorPath* sr = find_path(paths, CorridorPath::Kind::Service, side, 480000.0);
        REQUIRE(sr != nullptr);
        const float lat   = corridor_path_at(al, *sr, 480000.0).lat;
        float       prevY = drive_surface(al, paths, 480000.0, lat).y;
        bool        cross = false;
        for (double s = 480000.0; s <= 520000.0; s += 250.0) {
            INFO("s = " << s);
            CHECK(covers(drive_spans(al, paths, s, side, CorridorDriver::kLaneInset), lat));
            const DriveSurface d = drive_surface(al, paths, s, lat);
            CHECK((d.piece == DrivePiece::Service || d.piece == DrivePiece::Crossroad));
            cross = cross || d.piece == DrivePiece::Crossroad;
            CHECK(std::abs(d.y - prevY) < 20.0f);  // no step at the deck edge
            prevY = d.y;
        }
        CHECK(cross);
    }
}

// ── C3a: cross-street stubs, signals, HOV lane ───────────────────────
TEST_CASE("c3a: one stub per crossroad side, from the service road's outer edge", "[corridor][c3a]") {
    const std::string path = write_synthetic("test_corridor_c3a.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment al;
    al.load(path);
    al.set_grading({{300000.0, 6500.0f, 200000.0f, 200000.0f}, {700000.0, 6500.0f, 200000.0f, 200000.0f}}, 350000.0f,
                   10000.0f);
    const auto paths = corridor_diamond_paths(al);
    CHECK(corridor_cross_stubs(al, paths).empty());  // stub 0 = C2b crossroad
    al.set_cross_stub(90000.0f);
    const auto st = corridor_cross_stubs(al, paths);
    CHECK(st.size() == al.crossroads().size() * 2u);
    for (const CrossStub& k : st) {
        CHECK(k.t1 - k.t0 == Approx(90000.0f));
        CHECK(k.t0 > al.outer_edge(3.0f) + al.sr_strip());  // past the service road
    }
}

TEST_CASE("c3a: HOV lane runs exit 32 to 64 with diamonds every 1000 ft", "[corridor][c3a]") {
    CorridorAlignment al;
    al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    const CorridorHov hov = corridor_hov(al);
    REQUIRE(hov.s1 > hov.s0);
    double a = 1e30, b = -1.0;
    for (const CorridorExit& e : al.exits()) {
        if (std::atoi(e.ref) == 32) a = std::min(a, e.station);
        if (std::atoi(e.ref) == 64) b = std::max(b, e.station);
    }
    CHECK(hov.s0 == a);
    CHECK(hov.s1 == b);
    const double sp = static_cast<double>(util::units::ft(diamond::kDiamondSpacingFt));
    for (const auto& d : hov.diamonds) {
        REQUIRE(d.size() > 2u);
        for (size_t i = 1; i < d.size(); ++i) CHECK(std::abs(d[i] - d[i - 1]) == Approx(sp));
        for (const double s : d) CHECK((s > hov.s0 && s < hov.s1));
    }
    for (const auto& z : hov.zones) {
        REQUIRE_FALSE(z.empty());
        for (size_t i = 0; i < z.size(); ++i) {
            CHECK((z[i].first >= hov.s0 && z[i].second <= hov.s1 && z[i].first < z[i].second));
            if (i) CHECK(z[i].first > z[i - 1].second);  // merged, sorted
        }
    }
}

TEST_CASE("c3a: signal phases never show green both ways, one lens lit per group", "[corridor][c3a]") {
    for (double t = 0.0; t < 120.0; t += 0.25)
        for (const int g : {0, 1}) {
            INFO("t = " << t << " group " << g);
            int lit = 0;
            for (int c = 0; c < 3; ++c) lit += signal_lit(g, c, t, 60.0f) ? 1 : 0;
            CHECK(lit == 1);
            CHECK_FALSE((signal_lit(0, 2, t, 60.0f) && signal_lit(1, 2, t, 60.0f)));
        }
}

// ── C4: route ends (tunnel + plaza west, roundabout east) on the real full asset ──
namespace {
CorridorAlignment full_with_ends() {
    CorridorAlignment al;
    al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    al.set_ends(corridor_ends(al));
    return al;
}
}  // namespace

TEST_CASE("c4: without ends nothing changes (release path)", "[corridor][c4]") {
    CorridorAlignment al;
    al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    CHECK_FALSE(al.has_ends());
    CHECK_FALSE(al.in_tunnel(100000.0));
    CHECK(al.main_end() == al.total_length());
    CHECK(ring_spans(al, al.total_length() - 30000.0).empty());
}

TEST_CASE("c4: the tunnel is drivable between its walk curbs, start to portal", "[corridor][c4]") {
    const CorridorAlignment al = full_with_ends();
    const double            P  = al.ends().portal;
    REQUIRE(P > 1000000.0);               // Queens portal about 1.4 km in (2026-11-20 bake)
    CHECK(al.header().startStation < P);  // the drive starts inside the tube
    for (double s = 8000.0; s < P; s += 25000.0) {
        INFO("s = " << s);
        const float lanes = al.sample(s).lanes, lane = al.paint_inner(lanes) + 0.5f * al.header().laneWidth;
        for (const int side : {+1, -1}) {
            const auto sp = drive_spans(al, {}, s, side, CorridorDriver::kLaneInset);
            REQUIRE(sp.size() == 1u);
            CHECK(std::abs(sp[0].lo) >= al.paint_inner(lanes));
            CHECK(std::abs(sp[0].hi) <= al.paint_outer(lanes));
            CHECK(covers(sp, static_cast<float>(side) * lane));
            CHECK_FALSE(
                covers(sp, static_cast<float>(side) * al.outer_edge(lanes)));  // old shoulder is behind the wall
            CHECK(drive_surface(al, {}, s, static_cast<float>(side) * lane).piece == DrivePiece::Mainline);
        }
    }
}

TEST_CASE("c4: the roundabout connects the eastbound lane to the westbound lane", "[corridor][c4]") {
    const CorridorAlignment al = full_with_ends();
    const CorridorEnds&     e  = al.ends();
    REQUIRE(al.has_ends());
    REQUIRE(e.ringC + e.ringRo < al.total_length());
    const float  lane = al.paint_inner(al.sample(e.mainEnd).lanes) + 0.5f * al.header().laneWidth;
    const float  rc   = 0.5f * (e.ringRi + e.ringRo);
    const double sa = e.barrierEnd - 50000.0, sb = e.ringC - std::sqrt(static_cast<double>(rc * rc - lane * lane));
    std::vector<std::pair<double, float>> path;  // (s, lat): EB lane in, round the far side, WB lane out
    for (double s = sa; s < sb; s += 1000.0) path.push_back({s, lane});
    const float a0 = std::atan2(lane, static_cast<float>(sb - e.ringC));
    for (int k = 0; k <= 200; ++k) {
        const float a = a0 - 2.0f * a0 * static_cast<float>(k) / 200.0f;
        path.push_back({e.ringC + static_cast<double>(rc * std::cos(a)), rc * std::sin(a)});
    }
    for (double s = sb; s > sa; s -= 1000.0) path.push_back({s, -lane});
    for (const auto& [s, lat] : path) {
        INFO("s = " << s << " lat = " << lat);
        const int side = lat >= 0.0f ? +1 : -1;  // the driver re-commits by sign only inside the ring zone
        CHECK(covers(drive_spans(al, {}, s, side, CorridorDriver::kLaneInset), lat));
    }
    CHECK(al.in_turnaround(e.ringC));                                   // side may change on the ring
    CHECK_FALSE(al.in_turnaround(e.barrierEnd));                        // but not at the splitter
    CHECK_FALSE(covers(drive_spans(al, {}, e.ringC, +1, 0.0f), 0.0f));  // central island is not road
}

TEST_CASE("c4: tunnel lights exist under the ceiling, brighter at the WB threshold", "[corridor][c4]") {
    const CorridorAlignment al = full_with_ends();
    const double            P  = al.ends().portal;
    for (const int side : {+1, -1}) {
        const auto lights = corridor_tunnel_lights(al, side, 0.0, P, 120.0f);
        REQUIRE(lights.size() > 100u);
        for (const SpotLightDesc& l : lights) {
            CHECK(l.intensity > 0.0f);
            CHECK(l.direction.y == -1.0f);
        }
    }
    const auto in  = corridor_tunnel_lights(al, -1, P - 300000.0, P - 290000.0, 120.0f);
    const auto thr = corridor_tunnel_lights(al, -1, P - 20000.0, P, 120.0f);
    REQUIRE((!in.empty() && !thr.empty()));
    CHECK(thr.front().intensity > 5.0f * in.front().intensity);
    CHECK(corridor_tunnel_lights(al, +1, P, P + 100000.0, 120.0f).empty());  // none outside
    CHECK_FALSE(corridor_tunnel_roofs(al, 500000.0, 0.0).empty());
    CHECK(corridor_tunnel_roofs(al, P + 1000000.0, 0.0).empty());
}

// ── D2: edges (NJ barrier, wide median, sound walls, W-beam, ditch) on the real full asset ──
namespace {
struct D2Route {
    CorridorAlignment         al;
    std::vector<CorridorPath> paths;
};
D2Route d2_route() {
    using util::units::m;
    D2Route r;
    r.al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    r.al.set_ends(corridor_ends(r.al));
    const float wide = m(10.0f) - r.al.header().medianHalfWidth;
    r.al.set_edges(corridor_edges(r.al, {}, wide));
    r.al.set_grading(corridor_crossroads(r.al, m(6.5f)), m(350.0f), m(10.0f));
    r.al.set_cross_stub(m(90.0f));
    r.paths         = corridor_diamond_paths(r.al);
    CorridorEdges e = corridor_edges(r.al, r.paths, wide);
    e.ditch         = m(road::edges::kDitch);
    e.wallH         = m(4.5f);
    r.al.set_edges(e);
    return r;
}
}  // namespace

TEST_CASE("d2: NJ barrier profile is 32 in tall on a 24 in base, 3 in reveal, 55 and 84 degree faces",
          "[corridor][d2]") {
    const auto  p    = nj_profile();
    const float inch = util::units::ft(1.0f / 12.0f);
    CHECK(p[0].x - p[7].x == Approx(24.0f * inch));
    CHECK(p[3].y == Approx(32.0f * inch));
    CHECK(p[3].x - p[4].x == Approx(6.0f * inch).margin(1.0));  // 6 in top
    CHECK(p[1].y - p[0].y == Approx(3.0f * inch));
    const auto deg = [](Vec2 a, Vec2 b) { return std::atan2(b.y - a.y, std::abs(b.x - a.x)) * 57.29578f; };
    CHECK(deg(p[1], p[2]) == Approx(55.0f).margin(0.2));
    CHECK(deg(p[2], p[3]) == Approx(84.0f).margin(0.3));
    for (size_t k = 0; k < 4; ++k) CHECK(p[k].x == Approx(-p[7 - k].x));  // symmetric
}

TEST_CASE("d2: sound walls and W-beam runs sit inside the route, clear of ramps and decks", "[corridor][d2]") {
    const D2Route        r     = d2_route();
    const CorridorEdges& e     = r.al.edges();
    const double         hc    = static_cast<double>(corridor_cross_half(r.al));
    size_t               walls = 0;
    for (const int w : {0, 1}) {
        for (const auto& [a, b] : e.wall[w]) {
            INFO("wall " << a << " .. " << b);
            ++walls;
            CHECK((a >= 0.0 && b <= r.al.total_length() && b - a >= util::units::m(road::edges::kWallGapMin)));
            for (const CorridorPath& p : r.paths)
                if (p.kind == CorridorPath::Kind::Ramp && (p.side > 0) == (w == 1)) CHECK((b <= p.s0 || a >= p.s1));
            for (const CorridorCrossroad& c : r.al.crossroads()) CHECK((b <= c.s - hc || a >= c.s + hc));
        }
        REQUIRE_FALSE(e.rail[w].empty());
        for (const auto& [a, b] : e.rail[w]) {
            INFO("rail " << a << " .. " << b);
            CHECK((a >= 0.0 && b <= r.al.total_length() && b > a));
            CHECK(std::any_of(r.al.crossroads().begin(), r.al.crossroads().end(),
                              [&](const CorridorCrossroad& c) { return a <= c.s + hc && b >= c.s - hc; }));
        }
    }
    CHECK(walls >= 6u);
}

TEST_CASE("d2: verge height is continuous across segment edges and meets pavement and ground", "[corridor][d2]") {
    const D2Route r   = d2_route();
    const double  seg = static_cast<double>(r.al.header().segmentLength);
    const float   dg  = r.al.header().grassY - r.al.header().roadY;
    for (double s = seg; s < r.al.total_length() - seg; s += seg)
        for (const int side : {-1, +1}) {
            INFO("s = " << s << " side " << side);
            const float E = r.al.outer_edge(r.al.sample(s)), top = E + r.al.sr_strip();
            for (const float lat : {E, E + 1500.0f, E + 3500.0f, E + 7000.0f, top}) {
                const float y0 = corridor_verge_y(r.al, r.paths, side, s - 1.0, lat);
                const float y1 = corridor_verge_y(r.al, r.paths, side, s + 1.0, lat);
                CHECK(std::abs(y1 - y0) < 20.0f);  // 2 WU apart along s: no step at the seam
            }
            if (corridor_verge_y(r.al, r.paths, side, s, E) == Approx(r.al.surface_y(s, side * E) + dg).margin(1.0))
                CHECK(corridor_verge_y(r.al, r.paths, side, s, top + 1.0f) == Approx(r.al.ground_y(s) + dg));
        }
}

TEST_CASE("d2: the median widens east of exit 64; the clamp is the NJ toe west of it", "[corridor][d2]") {
    using util::units::m;
    const D2Route        r = d2_route();
    const CorridorEdges& e = r.al.edges();
    REQUIRE(e.wideExtra > 0.0f);
    CHECK(r.al.median_extra(e.wide0 - e.ease - 1.0) == 0.0f);
    CHECK(r.al.sample(0.5 * (e.wide0 + e.wide1)).med == Approx(m(10.0f)));
    CHECK(e.wide1 + e.ease < r.al.ends().taper0);
    CHECK(corridor_hov(r.al).s1 < e.wide0 - e.ease);  // HOV paint sweeps unshifted frames: it must end first
    // NJ zone: the car's centre stops one clearance off the toe; wide zone: at the inner edge line
    const double sj  = e.wide0 - e.ease - m(2000.0f);
    const float  toe = util::units::ft(1.0f), clr = m(road::ends::kCurbClear) + CorridorDriver::kLaneInset;
    const auto   spJ = drive_spans(r.al, {}, sj, +1, CorridorDriver::kLaneInset);
    CHECK(spJ.front().lo == Approx(toe + clr));
    const double sw  = 0.5 * (e.wide0 + e.wide1);
    const auto   spW = drive_spans(r.al, {}, sw, -1, CorridorDriver::kLaneInset);
    CHECK(spW.back().hi == Approx(-(r.al.paint_inner(r.al.sample(sw)) + CorridorDriver::kLaneInset)));
}

// ── D3: signs (collapse rule, gantries before every exit, atlas text fits) ──
TEST_CASE("d3: advance gantries collapse on a compacted route and always show their own distance", "[corridor][d3]") {
    const double mi = 1000.0;  // any WU per real mile
    auto         v  = advance_gantries(1.2 * mi, mi);
    REQUIRE(v.size() == 2);
    CHECK((v[0].dist == 1.0 * mi && v[0].label == SignDist::OneMile));
    CHECK((v[1].dist == 0.5 * mi && v[1].label == SignDist::Half));
    v = advance_gantries(0.8 * mi, mi);  // 1 mile lands before the previous exit: collapse to the 1/2 mile one
    REQUIRE(v.size() == 1);
    CHECK((v[0].dist == 0.5 * mi && v[0].label == SignDist::Half));
    v = advance_gantries(0.3 * mi, mi);
    REQUIRE(v.size() == 1);
    CHECK((v[0].dist == 0.25 * mi && v[0].label == SignDist::Quarter));
    CHECK(advance_gantries(0.2 * mi, mi).empty());
}

TEST_CASE("d3: every diamond exit gets a gore sign and gantries between the previous gore and its own",
          "[corridor][d3]") {
    using util::units::m;
    const D2Route       r = d2_route();
    const CorridorSigns s = corridor_signs(r.al, r.paths);
    // one exit ramp per crossroad and direction, plus N3's exit 17, N4's exit 22 and N5's exits 27 and 31 both ways
    // (their diamonds are the BQE, GCP, Clearview and CIP junctions now)
    REQUIRE(s.gores.size() == 2 * r.al.crossroads().size() + 8);
    const double wpm = sign_wu_per_mile(r.al), deck = corridor_cross_half(r.al) + m(road::signs::kDeckClear);
    for (const int side : {+1, -1}) {
        std::vector<double> gu;  // gores in travel order
        for (const SignGore& g : s.gores)
            if (g.side == side) gu.push_back(side * g.s);
        std::sort(gu.begin(), gu.end());
        size_t withGantry = 0;
        for (size_t i = 0; i < gu.size(); ++i) {
            const double lo = i ? gu[i - 1] : -1e18;
            int          n  = 0;
            for (const SignGantry& g : s.gantries) {
                const double u = side * g.s;
                if (g.side != side || u <= lo || u >= gu[i]) continue;
                ++n;
                INFO("side " << side << " gantry at " << g.s);
                CHECK(gu[i] - u >= m(50.0f));
                CHECK(gu[i] - u <= 1.0 * wpm + deck + m(road::signs::kDeckHide) + m(10.0f));  // or stepped off a deck
                for (const CorridorCrossroad& c : r.al.crossroads()) CHECK(std::abs(g.s - c.s) >= deck - 1.0);
            }
            CHECK(n <= 2);
            withGantry += n > 0;
        }
        CHECK(withGantry >= gu.size() - 1);  // every exit but possibly the first one off the plaza
    }
    for (const SignMarker& k : s.markers) CHECK((k.tenth % 2 == 0 && k.tenth < 10 && k.mile < 80));
    CHECK(s.markers.size() > 200);
}

TEST_CASE("d3: atlas legends fit their panels and every crossroad exit has text", "[corridor][d3]") {
    for (const sign_atlas::Panel& p : sign_atlas::kPanels) {
        INFO("exit " << p.exitNo << (p.westbound ? " WB" : " EB"));
        CHECK(p.minCap >= sign_atlas::kMinCap);
        CHECK(p.maxTextW <= sign_atlas::kInnerW);
        CHECK(p.tab.w <= sign_atlas::kCellW - 40);
        CHECK(p.main.x + p.main.w <= sign_atlas::kPanelsW);
        CHECK(p.main.y + p.main.h <= sign_atlas::kPanelsH);
    }
    const D2Route r = d2_route();
    for (const CorridorCrossroad& c : r.al.crossroads())
        for (const bool wb : {false, true}) CHECK(sign_panel(c.exitNo, wb) >= 0);
}

// ── D4: overpasses from the XING block ──
TEST_CASE("d4: crossing block round-trips; absent block is empty", "[corridor][d4]") {
    const std::string path = write_synthetic("test_corridor_xing.bin", 101, 10000.0f, 3.0f, 3.0f);
    CorridorAlignment plain;
    plain.load(path);
    CHECK(plain.crossings().empty());  // old assets still load

    CorridorCrossing x[2]{};
    x[0] = {200000.0, 0.3f, 12000.0f, 0, 1, 2, 0, {}};
    x[1] = {600000.0, -0.1f, 5500.0f, 2, 0, 0, 1, {}};
    std::snprintf(x[0].name, sizeof(x[0].name), "Glen Cove Road");
    const uint32_t head[2] = {kCorridorXingTag, 2};
    FILE*          f       = std::fopen(path.c_str(), "ab");
    REQUIRE(f != nullptr);
    std::fwrite(head, sizeof(head), 1, f);
    std::fwrite(x, sizeof(CorridorCrossing), 2, f);
    std::fclose(f);

    CorridorAlignment al;
    al.load(path);
    REQUIRE(al.crossings().size() == 2);
    CHECK(al.crossings()[0].skew == 0.3f);
    CHECK(al.crossings()[0].width == 12000.0f);
    CHECK(static_cast<BridgeStyle>(al.crossings()[0].style) == BridgeStyle::Concrete);
    CHECK(std::string(al.crossings()[0].name) == "Glen Cove Road");
    CHECK(static_cast<CrossingKind>(al.crossings()[1].kind) == CrossingKind::LieOver);
    CHECK(al.crossings()[1].railUnder == 1);
}

TEST_CASE("d4: crossing counts on the full asset", "[corridor][d4]") {
    CorridorAlignment al;
    al.load(ASSET_DIR "corridor/lie_corridor_full.bin");
    int kind[3] = {0, 0, 0}, stone = 0;
    for (const CorridorCrossing& x : al.crossings()) {
        REQUIRE(x.kind < 3);
        ++kind[x.kind];
        stone += x.style == static_cast<uint8_t>(BridgeStyle::Stone);
        CHECK(std::abs(x.skew) <= 0.7f);  // max_skew_deg 40
        CHECK(x.width > 0.0f);
        CHECK(x.station >= 0.0);
        CHECK(x.station <= al.total_length());
    }
    CHECK(al.crossings().size() == 145u);  // 2026-11-21 fetch_xing + bake
    CHECK(kind[0] == 78);
    CHECK(kind[1] == 2);  // LIRR Main Line and Oyster Bay Branch over the LIE
    CHECK(kind[2] == 65);
    CHECK(stone == 4);  // Cross Island, Grand Central, Northern State, Sagtikos
}

TEST_CASE("d4: no bridge duplicates a crossroad; bridges never overlap", "[corridor][d4]") {
    using util::units::m;
    D2Route                        r  = d2_route();
    std::vector<CorridorCrossroad> cr = r.al.crossroads();
    const auto                     br = corridor_bridges(r.al, r.paths, cr, 16.5f);
    REQUIRE(br.size() > 20u);
    const double join = m(diamond::kJoin);
    for (const CorridorBridge& b : br) {
        for (const CorridorCrossroad& c : cr) {
            INFO("bridge at " << b.s << ", crossroad at " << c.s);
            CHECK((b.s + b.half < c.s - c.lenBefore - join || b.s - b.half > c.s + c.lenAfter + join));
        }
        CHECK(b.halfA > 0.0f);
        if (b.kind != CrossingKind::LieOver) CHECK(b.yLow - r.al.surface_y(b.s, 0.0f) >= util::units::ft(16.0f));
    }
    for (size_t i = 1; i < br.size(); ++i) CHECK(br[i].s - br[i - 1].s >= br[i].half + br[i - 1].half);
    // a crossroad in Suffolk without a crossing keeps the district style; some take a crossing's style
    CHECK(
        std::any_of(cr.begin(), cr.end(), [](const CorridorCrossroad& c) { return c.style == BridgeStyle::Concrete; }));
    CHECK(std::any_of(cr.begin(), cr.end(), [](const CorridorCrossroad& c) { return c.style == BridgeStyle::Steel; }));
}

// ── D5: district lamps, dressing, skyline ──
TEST_CASE("d5: lamps follow the district kit; none east of exit 64", "[corridor][d5]") {
    using util::units::m;
    D2Route    r          = d2_route();
    const auto lamps_over = [&](double a, double z) {
        MeshData                   mesh;
        std::vector<DrawCall>      draws;
        std::vector<SpotLightDesc> lamps;
        MeshBuilder                b(mesh, draws);
        emit_lamps(b, draws, lamps, r.al, r.paths, nullptr, a, z, 0.0, 0.0, CorridorLook{});
        CHECK(draws.size() <= 4u);  // steel, heads, lenses, pedestals: batched, not per pole
        return lamps;
    };
    const double s65 = exit_s(r.al, 65), s64 = exit_s(r.al, 64, true);
    REQUIRE(s64 < s65);
    CHECK(dress_kit(r.al, s65 + 1.0).lamp == road::dressing::Lamp::None);
    CHECK(dress_kit(r.al, s64).lamp == road::dressing::Lamp::Cobra);
    CHECK(lamps_over(s65, s65 + m(3000.0f)).empty());
    // Queens: a median row (lamp on the centreline) plus outer singles; Nassau: shoulder singles only
    const auto onCl = [&](const SpotLightDesc& l) {
        size_t hint = 0;
        double s    = 0.0;
        float  lat  = 0.0f;
        r.al.project_global(l.position.x, l.position.z, hint, s, lat);
        return std::abs(lat) < m(1.0f);
    };
    const auto q = lamps_over(m(7000.0f), m(8200.0f));
    REQUIRE(q.size() > 10u);
    CHECK(std::any_of(q.begin(), q.end(), onCl));
    CHECK_FALSE(std::all_of(q.begin(), q.end(), onCl));
    const auto n = lamps_over(m(20000.0f), m(21200.0f));
    REQUIRE(n.size() > 10u);
    CHECK(std::none_of(n.begin(), n.end(), onCl));
}

TEST_CASE("vr12: towers, brick slabs and offices get a world window grid; roofs stay on the atlas", "[corridor][d5]") {
    using util::units::m;
    namespace dr    = road::dressing;
    D2Route       r = d2_route();
    CorridorEdges e = r.al.edges();
    e.dress         = 1.0f;
    e.far           = m(250.0f);  // the app default far ground: lots need room past the grass
    r.al.set_edges(e);
    MeshData              mesh;
    std::vector<DrawCall> draws;
    MeshBuilder           b(mesh, draws);
    const double          s = exit_s(r.al, 14);  // LIC: glass towers and brick slabs (kit from exit 13)
    emit_dressing(b, draws, r.al, r.paths, s - m(1500.0f), s + m(1500.0f), 0.0, 0.0);
    const auto has = [&](MaterialId mat, const dr::FacadeGrid& g) {
        return std::any_of(draws.begin(), draws.end(), [&](const DrawCall& d) {
            return d.material == mat && d.facade.x == m(g.bay) && d.facadeTile == m(g.tile) && d.emissiveNits > 0.0f;
        });
    };
    CHECK(has(MAT_DEFAULT, dr::kCurtain));
    CHECK(has(MAT_FACADE_BRICK, dr::kBrickPunched));
    for (const DrawCall& d : draws)
        if (d.material == MAT_DRESSING) CHECK(d.facade.x == 0.0f);  // atlas walls and roofs: no grid
}

TEST_CASE("vr11: near trees become mesh instances with a card far LOD; the card set is unchanged", "[corridor][d5]") {
    using util::units::m;
    D2Route       r = d2_route();
    CorridorEdges e = r.al.edges();
    e.dress         = 1.0f;
    e.far           = m(250.0f);
    r.al.set_edges(e);
    TreeModels tm;  // one 10 m triangle per part stands in for trees.glb
    for (int sp = 0; sp < 4; ++sp)
        for (TreeModels::Part* p : {&tm.bark[sp], &tm.leaf[sp]}) {
            p->v             = {Vertex{}, Vertex{}, Vertex{}};
            p->v[1].position = Vec3(1.0f, 0.0f, 0.0f), p->v[2].position = Vec3(0.0f, 10.0f, 0.0f);
            p->i = {0, 1, 2};
        }
    for (float& h : tm.height) h = 10.0f;
    const double s     = exit_s(r.al, 30);  // Alley Pond woods kit: dense trees
    const auto   build = [&](const TreeModels* t, std::vector<DrawCall>& draws) {
        MeshData    mesh;
        MeshBuilder b(mesh, draws);
        emit_dressing(b, draws, r.al, r.paths, s - m(150.0f), s + m(150.0f), 0.0, 0.0, t);
    };
    std::vector<DrawCall> cards, lod;
    build(nullptr, cards);
    build(&tm, lod);
    const auto sum = [](const std::vector<DrawCall>& v) {
        uint32_t n = 0;
        for (const DrawCall& d : v)
            if (d.material == MAT_DRESSING) n += d.indexCount;
        return n;
    };
    CHECK(sum(cards) == sum(lod));  // same cards, split into LOD / no-LOD draws
    size_t bark = 0;
    for (const DrawCall& d : lod) {
        if (d.material == MAT_DRESSING && d.treeLod.x != 0.0f) CHECK(d.treeLod.x == -m(tm.range));
        if (d.material != MAT_TREE_BARK) continue;
        ++bark;
        CHECK(d.treeLod == Vec3(m(tm.range), m(tm.fade), -1.0f));
        const float H = 10.0f * glm::length(Vec3(d.model[1])) / m(1.0f);  // tree height (m) from the instance scale
        CHECK(H >= 3.0f);
        CHECK(H <= 22.0f);
    }
    // every meshed tree keeps its 2 crossed double-sided cards (4 quads, 24 indices) as the far LOD
    CHECK(bark > 10u);
    uint32_t lodCards = 0;
    for (const DrawCall& d : lod)
        if (d.material == MAT_DRESSING && d.treeLod.x < 0.0f) lodCards += d.indexCount;
    CHECK(bark * 24u == lodCards);
}

TEST_CASE("d5: skyline card keeps its bearing and angular size at any range", "[corridor][d5]") {
    using util::units::m;
    const Vec3 anchor(m(1000.0f), 0.0f, m(-9000.0f)), cam(0.0f, m(1.2f), 0.0f);
    Mat4       model;
    REQUIRE(skyline_model(cam, anchor, model));
    const float R  = glm::length(Vec3(anchor.x - cam.x, 0.0f, anchor.z - cam.z));
    const Vec3  vt = Vec3(0.0f, m(400.0f), 0.0f);  // card centre column, 400 m up
    const Vec3  p  = anchor + Vec3(model * Vec4(vt, 1.0f));
    const Vec3  d  = p - cam;
    CHECK(glm::length(Vec3(d.x, 0.0f, d.z)) == Approx(m(road::dressing::kSkyDist)).epsilon(1e-3));  // drawn at 2 km
    CHECK(std::atan2(d.y, glm::length(Vec3(d.x, 0.0f, d.z))) ==
          Approx(std::atan2(m(400.0f) - cam.y, R)).epsilon(1e-3));  // same elevation angle as at range R
    CHECK(glm::normalize(Vec3(d.x, 0.0f, d.z)).x == Approx((anchor - cam).x / R).epsilon(1e-3));
    CHECK_FALSE(skyline_model(cam, Vec3(m(20000.0f), 0.0f, 0.0f), model));  // hidden beyond kSkyMaxR
}

TEST_CASE("d5: far ground shrinks on the inside of a curve and near LIE-over trenches", "[corridor][d5]") {
    using util::units::m;
    D2Route       r = d2_route();
    CorridorEdges e = r.al.edges();
    e.far           = m(250.0f);
    r.al.set_edges(e);
    int inside = 0;
    for (double s = m(3000.0f); s < m(40000.0f); s += m(100.0f))
        for (const int side : {+1, -1}) {
            const float f = corridor_far_ground(r.al, side, s);
            CHECK(f >= 0.0f);
            CHECK(f <= e.far);
            inside += f < e.far;
        }
    CHECK(inside > 0);
}

// ── D6: landmarks ──
TEST_CASE("d6: landmark spots, boards and deck styles resolve on the full route", "[corridor][d6]") {
    using util::units::m;
    namespace lm    = road::landmarks;
    const D2Route r = d2_route();
    for (const lm::Spot& sp : lm::kSpots) {
        const double s = landmark_s(r.al, sp);
        REQUIRE(s > 0.0);
        CHECK(s < r.al.total_length());
    }
    CHECK(landmark_s(r.al, {999, 0.0f, 0.0f, lm::Prop::Unisphere}) < 0.0);  // missing exit: no spot
    // boards: one per table row, off the pavement and any ramp, atlas cell present
    const CorridorSigns sg = corridor_signs(r.al, r.paths);
    REQUIRE(sg.boards.size() == std::size(lm::kBoards));
    for (const SignBoard& b : sg.boards) {
        CHECK(b.lat > r.al.outer_edge(r.al.sample(b.s)));
        CHECK(b.cell < static_cast<int>(std::size(sign_atlas::kLandmarkBoards)));
    }
    std::vector<CorridorCrossroad> cr = r.al.crossroads();
    landmark_styles(cr);
    for (const CorridorCrossroad& c : cr)
        if (c.exitNo == 31) CHECK(c.style == BridgeStyle::Stone);
    // kits: Calvary headstones from exit 17, Melville street trees from 48, pine-oak mix from 62
    CHECK(dress_kit(r.al, exit_s(r.al, 17) + m(100.0f)).graves > 0.0f);
    CHECK(dress_kit(r.al, exit_s(r.al, 48) + m(100.0f)).srTrees > 0.0f);
    CHECK(dress_kit(r.al, exit_s(r.al, 62) + m(100.0f)).species[2] > 0.4f);
}
