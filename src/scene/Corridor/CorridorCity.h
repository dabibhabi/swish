#pragma once

#include "CorridorScene.h"
#include "scene/RoadScene/RoadParams.h"

#include <string>
#include <vector>

namespace swish {

class CorridorNetwork;

// ══════════════════════════════════════════════════════════════════════
// VR-10 city blocks (debug only; config/city.toml, docs/audit/fixes/README.md section 14).
//
// Western Queens was flat grass past the roadside rows. A block grid on one axis (the LIE chord over the city
// districts) fills the land within `reach` of any LIE / network pavement and `max_lie` of the LIE: two lot rows
// back to back per block, a building per lot by the district's mix (glass tower, concrete office, brick apartment,
// warehouse). Every lot keeps `setback` past any pavement edge, ramp, structure or landmark keep-out
// (CorridorGround::clearance), blocks keep off cemeteries, and each lot becomes a keep-out the roadside trees and
// buildings then clear. Deterministic (hashed grid indices); drawn as world tiles, one draw per material.
// ══════════════════════════════════════════════════════════════════════

// One district row, metres; from the LIE station of `exit` to the next row.
struct CityDistrict {
    int   exit      = 0;
    float fill      = 0.0f;                       // chance a lot is built (x the dressing density)
    float mix[4]    = {0.0f, 0.0f, 0.0f, 0.0f};   // tower, office, apartment, warehouse shares
    int   floors[2] = {0, 0}, tower[2] = {0, 0};  // office / apartment storeys, glass tower storeys
    float lot[2] = {0.0f, 0.0f};                  // frontage range
};
struct CityParams {
    float                     reach = 0.0f, maxLie = 0.0f, setback = 0.0f, street = 0.0f, yard = 0.0f;
    float                     tile = 800.0f, graveClear = 0.0f;
    float                     block[2] = {0.0f, 0.0f};  // along the grid axis, across
    std::vector<CityDistrict> districts;                // by exit, ascending
};
// config/city.toml; no file or no [city] table = no districts (no city).
CityParams city_params(const std::string& path);

// One placed building, world xz (double), WU.
struct CityLot {
    double               x = 0.0, z = 0.0;
    float                y  = 0.0f;               // base (ground minus the sink)
    float                ux = 1.0f, uz = 0.0f;    // long axis
    float                len = 0.0f, dep = 0.0f;  // metres
    road::dressing::Bldg type   = road::dressing::Bldg::None;
    int                  floors = 0;
    float                pick   = 0.0f;
    float                radius() const;  // footprint half diagonal, WU
};
// Lots for the network's LIE (its ground built). `graves` = the D6 headstone density in force (0 = no cemeteries).
std::vector<CityLot> city_lots(const CorridorNetwork& net, const CityParams& p, float density, float graves);

// One segment per p.tile world square holding lots.
std::vector<CorridorSegment> city_segments(const std::vector<CityLot>& lots, float tile);

}  // namespace swish
