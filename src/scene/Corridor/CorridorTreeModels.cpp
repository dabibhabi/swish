// VR-11: tree meshes for the roadside dressing. Lives in the game target, not swish_scene_core: tinygltf's
// implementation is compiled once, in ModelManager.cpp, and the tests hold their own.
#define TINYGLTF_NO_INCLUDE_STB_IMAGE
#define TINYGLTF_NO_INCLUDE_STB_IMAGE_WRITE
#define TINYGLTF_NO_STB_IMAGE_WRITE

#include "CorridorDressing.h"
#include "utils/io/AppPaths.h"

#include <tiny_gltf.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <toml++/toml.hpp>

namespace swish {

namespace {

// shortcut: tightly packed accessors only (Blender's export of our own asset); honour byteStride for other GLBs.
template <class T>
const T* data(const tinygltf::Model& g, int acc) {
    const auto& a = g.accessors[static_cast<size_t>(acc)];
    const auto& v = g.bufferViews[static_cast<size_t>(a.bufferView)];
    return reinterpret_cast<const T*>(g.buffers[static_cast<size_t>(v.buffer)].data.data() + v.byteOffset +
                                      a.byteOffset);
}

// One primitive into `p`, with UV tangents for the bark normal map; leaves get every triangle twice (both windings)
// so back faces draw and cast with culling on, keeping the asset's crown-outward normals on both sides.
void add_prim(const tinygltf::Model& g, const tinygltf::Primitive& pr, TreeModels::Part& p, bool twoSided) {
    const int  ip = pr.attributes.at("POSITION"), in = pr.attributes.at("NORMAL"), it = pr.attributes.at("TEXCOORD_0");
    const auto n    = g.accessors[static_cast<size_t>(ip)].count;
    const auto base = static_cast<uint32_t>(p.v.size());
    for (size_t i = 0; i < n; ++i)
        p.v.push_back({data<Vec3>(g, ip)[i], data<Vec3>(g, in)[i], data<Vec2>(g, it)[i], Vec4(0.0f)});
    const auto&           ia = g.accessors[static_cast<size_t>(pr.indices)];
    std::vector<uint32_t> idx(ia.count);
    for (size_t i = 0; i < ia.count; ++i)
        idx[i] = base + (ia.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT ? data<uint16_t>(g, pr.indices)[i]
                                                                                    : data<uint32_t>(g, pr.indices)[i]);
    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
        Vertex &    a = p.v[idx[t]], &b = p.v[idx[t + 1]], &c = p.v[idx[t + 2]];
        const Vec3  e1 = b.position - a.position, e2 = c.position - a.position;
        const Vec2  d1 = b.uv - a.uv, d2 = c.uv - a.uv;
        const float det = d1.x * d2.y - d2.x * d1.y;
        if (std::abs(det) < 1e-12f) continue;
        const Vec3 tan = (e1 * d2.y - e2 * d1.y) / det;
        for (Vertex* v : {&a, &b, &c}) v->tangent += Vec4(tan, 0.0f);
    }
    for (uint32_t i = base; i < p.v.size(); ++i) {
        Vertex& v = p.v[i];
        Vec3    t = Vec3(v.tangent) - v.normal * glm::dot(v.normal, Vec3(v.tangent));
        if (glm::length(t) < 1e-6f)
            t = glm::cross(v.normal, std::abs(v.normal.y) < 0.9f ? Vec3(0, 1, 0) : Vec3(1, 0, 0));
        v.tangent = Vec4(glm::normalize(t), 1.0f);
    }
    p.i.insert(p.i.end(), idx.begin(), idx.end());
    if (twoSided)
        for (size_t t = 0; t + 2 < idx.size(); t += 3) p.i.insert(p.i.end(), {idx[t], idx[t + 2], idx[t + 1]});
}

void read_tint(const toml::table& t, const char* k, Vec4& out) {
    if (const toml::array* a = t[k].as_array())
        for (int i = 0; i < 3 && static_cast<size_t>(i) < a->size(); ++i)
            out[i] = (*a)[static_cast<size_t>(i)].value_or(out[i]);
}

std::unique_ptr<TreeModels> load() {
    toml::table tbl;
    try {
        tbl = toml::parse_file(util::paths::config_dir() + "trees.toml");
    } catch (const toml::parse_error&) { return nullptr; }
    const toml::table* c = tbl["trees"].as_table();
    if (!c || !(*c)["enabled"].value_or(true)) return nullptr;
    auto tm      = std::make_unique<TreeModels>();
    tm->range    = (*c)["range"].value_or(tm->range);
    tm->fade     = (*c)["fade"].value_or(tm->fade);
    tm->lateral  = (*c)["lateral"].value_or(tm->lateral);
    tm->transmit = (*c)["transmission"].value_or(tm->transmit);
    read_tint(*c, "bark_tint", tm->barkTint), read_tint(*c, "leaf_tint", tm->leafTint);
    read_tint(*c, "pine_tint", tm->pineTint);

    tinygltf::TinyGLTF loader;
    tinygltf::Model    g;
    std::string        err, warn;
    const std::string  path = util::paths::asset_dir() + "trees/trees.glb";
    if (!loader.LoadBinaryFromFile(&g, &err, &warn, path)) {
        std::fprintf(stderr, "VR-11: %s not loaded (%s); cards only\n", path.c_str(), err.c_str());
        return nullptr;
    }
    const char* names[4] = {"oak", "maple", "pine", "scrub"};  // Kit::species order
    for (int sp = 0; sp < 4; ++sp) {
        const tinygltf::Mesh* mesh = nullptr;
        for (const auto& x : g.meshes)
            if (x.name == names[sp]) mesh = &x;
        if (!mesh) {
            std::fprintf(stderr, "VR-11: no '%s' mesh in %s; cards only\n", names[sp], path.c_str());
            return nullptr;
        }
        for (const auto& pr : mesh->primitives) {
            const bool leaf =
                pr.material >= 0 && g.materials[static_cast<size_t>(pr.material)].name.find("Lea") != std::string::npos;
            add_prim(g, pr, leaf ? tm->leaf[sp] : tm->bark[sp], leaf);
        }
        float top = 0.0f;
        for (const auto* p : {&tm->bark[sp], &tm->leaf[sp]})
            for (const Vertex& v : p->v) top = std::max(top, v.position.y);
        tm->height[sp] = std::max(top, 0.1f);
        for (const auto* p : {&tm->bark[sp], &tm->leaf[sp]})
            for (const Vertex& v : p->v)
                tm->radius[sp] = std::max(tm->radius[sp], glm::length(v.position - Vec3(0.0f, 0.5f * top, 0.0f)));
    }
    return tm;
}

}  // namespace

const TreeModels* tree_models() {
    static const std::unique_ptr<TreeModels> tm = load();  // once; magic static is thread-safe for tile workers
    return tm.get();
}

}  // namespace swish
