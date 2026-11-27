// ═══════════════════════════════════════════════════════════════════════
// toml_baker — Converts road.toml → road.bin (packed RoadConfig struct)
//
// Usage: toml_baker <input.toml> <output.bin>
//
// Unit conversion:
//   kFt = 0.3048f * 1000.0f = 304.8  (feet → world units; from utils/units/Units.h)
//   WORLD_SCALE = 1000.0             (meters → world units; kWuPerMetre)
// ═══════════════════════════════════════════════════════════════════════

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <toml++/toml.hpp>

// RoadConfig (packed layout, MAGIC, VERSION) and the unit constants come from the SAME headers the
// game reads, so the baked layout cannot drift; RoadConfig.h static_asserts sizeof(RoadConfig).
#include "scene/RoadScene/RoadConfig.h"
#include "utils/units/Units.h"

using swish::RoadConfig;

static constexpr float    WORLD_SCALE = swish::util::units::kWuPerMetre;
static constexpr float    kFt         = swish::util::units::kWuPerFt;
static constexpr uint32_t MAGIC       = RoadConfig::MAGIC;
static constexpr uint32_t VERSION     = RoadConfig::VERSION;

static bool read_color(const toml::array* arr, float out[4]) {
    if (!arr || arr->size() != 4) {
        std::cerr << "Error: color array must have exactly 4 elements\n";
        return false;
    }
    for (int i = 0; i < 4; i++) {
        const auto c = arr->get(i)->value<double>();
        if (!c || !std::isfinite(*c)) {
            std::cerr << "Error: color components must be finite numbers\n";
            return false;
        }
        out[i] = static_cast<float>(*c);
    }
    return true;
}

// A required number in [lo, hi]. A missing key, a non-number or an out-of-range value (NaN too) prints the
// problem, clears `ok` and returns 0, so one run reports every bad key. No silent defaults: a typo in road.toml
// must fail the bake, not produce a plausible-looking default road.
static double need(const toml::table& tbl, const char* section, const char* key, double lo, double hi, bool& ok) {
    const auto v = tbl[section][key].value<double>();  // accepts integer or float
    if (!v) {
        std::cerr << "Error: missing or non-numeric " << section << "." << key << "\n";
        ok = false;
        return 0.0;
    }
    if (!(*v >= lo && *v <= hi)) {
        std::cerr << "Error: " << section << "." << key << " = " << *v << " is outside [" << lo << ", " << hi << "]\n";
        ok = false;
        return 0.0;
    }
    return *v;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: toml_baker <input.toml> <output.bin>\n";
        return 1;
    }

    const char* input_path  = argv[1];
    const char* output_path = argv[2];

    toml::table tbl;
    try {
        tbl = toml::parse_file(input_path);
    } catch (const toml::parse_error& err) {
        std::cerr << "TOML parse error: " << err << "\n";
        return 1;
    }

    RoadConfig cfg{};
    cfg.magic   = MAGIC;
    cfg.version = VERSION;

    bool ok = true;

    // ── Road geometry ─────────────────────────────────────────────────
    cfg.road_length  = need(tbl, "road", "length_m", 1, 1e+06, ok) * WORLD_SCALE;
    cfg.lane_width   = need(tbl, "road", "lane_width_ft", 1, 30, ok) * kFt;
    const auto lanes = tbl["road"]["lane_count"].value<int64_t>();  // range-checked before the narrowing cast
    if (!lanes || *lanes < 1 || *lanes > 16) {
        std::cerr << "Error: road.lane_count must be an integer in [1, 16]\n";
        ok = false;
    }
    cfg.lane_count        = ok && lanes ? static_cast<int32_t>(*lanes) : 0;
    cfg.shoulder_width_wb = need(tbl, "road", "shoulder_width_wb_ft", 0, 50, ok) * kFt;
    cfg.shoulder_width_eb = need(tbl, "road", "shoulder_width_eb_ft", 0, 50, ok) * kFt;
    cfg.grass_extent      = need(tbl, "road", "grass_extent_ft", 0, 10000, ok) * kFt;

    // ── Barrier ───────────────────────────────────────────────────────
    cfg.barrier_width  = need(tbl, "barrier", "width_ft", 0, 50, ok) * kFt;
    cfg.barrier_height = need(tbl, "barrier", "height_ft", 0, 50, ok) * kFt;

    // ── Guardrail ─────────────────────────────────────────────────────
    cfg.rail_width  = need(tbl, "guardrail", "width_ft", 0, 50, ok) * kFt;
    cfg.rail_height = need(tbl, "guardrail", "height_ft", 0, 50, ok) * kFt;

    // ── Curb ──────────────────────────────────────────────────────────
    cfg.curb_height = need(tbl, "curb", "height_ft", 0, 50, ok) * kFt;
    cfg.curb_width  = need(tbl, "curb", "width_ft", 0, 50, ok) * kFt;

    // ── Tiling (already in world units) ───────────────────────────────
    cfg.asphalt_tile  = need(tbl, "tiling", "asphalt", 1, 1e+06, ok);
    cfg.grass_tile    = need(tbl, "tiling", "grass", 1, 1e+06, ok);
    cfg.concrete_tile = need(tbl, "tiling", "concrete", 1, 1e+06, ok);
    cfg.metal_tile    = need(tbl, "tiling", "metal", 1, 1e+06, ok);

    // ── Markings ──────────────────────────────────────────────────────
    cfg.marking_y_offset = need(tbl, "markings", "y_offset", 0, 1000, ok);
    cfg.dash_length      = need(tbl, "markings", "dash_length_ft", 0.1, 200, ok) * kFt;
    cfg.dash_gap         = need(tbl, "markings", "dash_gap_ft", 0, 200, ok) * kFt;

    if (!ok) return 1;  // every bad scalar key has been reported above

    // ── Colors ────────────────────────────────────────────────────────
    if (!read_color(tbl["colors"]["shoulder_tint"].as_array(), cfg.shoulder_tint)) {
        std::cerr << "Error: invalid colors.shoulder_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["barrier_tint"].as_array(), cfg.barrier_tint)) {
        std::cerr << "Error: invalid colors.barrier_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["rail_tint"].as_array(), cfg.rail_tint)) {
        std::cerr << "Error: invalid colors.rail_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["white_marking"].as_array(), cfg.white_marking)) {
        std::cerr << "Error: invalid colors.white_marking\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["yellow_marking"].as_array(), cfg.yellow_marking)) {
        std::cerr << "Error: invalid colors.yellow_marking\n";
        return 1;
    }

    // ── Material texture tints ────────────────────────────────────────
    if (!read_color(tbl["colors"]["ground_tint"].as_array(), cfg.ground_tint)) {
        std::cerr << "Error: invalid colors.ground_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["grass_tint"].as_array(), cfg.grass_tint)) {
        std::cerr << "Error: invalid colors.grass_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["asphalt_tint"].as_array(), cfg.asphalt_tint)) {
        std::cerr << "Error: invalid colors.asphalt_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["concrete_tint"].as_array(), cfg.concrete_tint)) {
        std::cerr << "Error: invalid colors.concrete_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["metal_tint"].as_array(), cfg.metal_tint)) {
        std::cerr << "Error: invalid colors.metal_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["white_tint"].as_array(), cfg.white_tint)) {
        std::cerr << "Error: invalid colors.white_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["yellow_tint"].as_array(), cfg.yellow_tint)) {
        std::cerr << "Error: invalid colors.yellow_tint\n";
        return 1;
    }
    if (!read_color(tbl["colors"]["black_tint"].as_array(), cfg.black_tint)) {
        std::cerr << "Error: invalid colors.black_tint\n";
        return 1;
    }

    // ── Write binary ──────────────────────────────────────────────────
    // Write beside the target and rename: rename() is atomic within one filesystem, so a failed or interrupted
    // bake never leaves a truncated road.bin (the old file stays until the new one is complete).
    const std::string tmp_path = std::string(output_path) + ".tmp";
    FILE*             f        = std::fopen(tmp_path.c_str(), "wb");
    if (!f) {
        std::cerr << "Error: cannot open output file: " << tmp_path << "\n";
        return 1;
    }
    bool wrote = std::fwrite(&cfg, sizeof(RoadConfig), 1, f) == 1;
    wrote      = (std::fclose(f) == 0) && wrote;  // fclose flushes and can fail
    if (!wrote || std::rename(tmp_path.c_str(), output_path) != 0) {
        std::remove(tmp_path.c_str());
        std::cerr << "Error: failed to write config\n";
        return 1;
    }

    std::cout << "Baked " << input_path << " -> " << output_path << " (" << sizeof(RoadConfig) << " bytes)\n";
    return 0;
}
