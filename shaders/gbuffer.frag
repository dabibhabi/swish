#version 450

// G-Buffer fragment shader — outputs material properties to 4 MRT attachments.
// NO lighting computation here. Lighting is deferred to lighting.frag.

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragWorldPos;
layout(location = 3) in mat3 fragTBN;

// PBR material textures (same descriptor set as forward pass)
layout(set = 1, binding = 0) uniform sampler2D albedoTex;
layout(set = 1, binding = 1) uniform sampler2D normalTex;
layout(set = 1, binding = 2) uniform sampler2D roughnessTex;

#include "ruts.glsl"

layout(push_constant) uniform PushConstants {
    mat4 model;
    vec4 color;
    vec4 material;   // x = real per-material metalness [0,1] (dielectric = 0)
    // Clearcoat + flake (car paint BRDF — see tasks/todo.md "Clearcoat + flake car
    // paint" and lighting.frag). x = clearcoat lobe strength [0,1], y = flake
    // density [0,1] (probability a world-space flake cell sparkles), z = flake cell
    // scale (world units), w = flake normal-jitter strength [0,1]. z/w are global
    // debug tunables broadcast into every draw (see SceneGeometry::record_draws),
    // not authored per-material.
    vec4 paint;
    // Lighting L5 / L8: x = emissive strength, already pre-exposed; y = retroreflective (0/1);
    // z = wet car surface (0..1); w = asphalt UV tile for the ruts (0 = off), or a facade draw's origin z (VR-15).
    vec4 extra;
    vec4 pave;   // D1: x = surface tag, y = tile start station (WU), z = joint spacing, w = reflector spacing
    vec4 pave2;  // D1: x = polish, y = wear, z = sealant, w = rumble
} push;

// ── G-Buffer MRT outputs (4 color attachments) ──────────────────
layout(location = 0) out vec4 outAlbedo;         // RGB = base color, A = retro / foliage / wet-car flag (see main)
layout(location = 1) out vec4 outNormal;         // RGB = encoded world normal, A = emissive
layout(location = 2) out vec4 outMaterial;       // R = metallic, G = roughness, B = wettable, A = road tag
// R,G = octahedral-encoded flake-perturbed world normal (== N when inactive),
// B = clearcoat lobe strength, A = flake presence mask (0/1). Always-on MRT
// (not SWISH_DEBUG_UI-gated) — see lighting.frag for the BRDF that consumes it.
layout(location = 3) out vec4 outClearcoatFlake;

// ── Procedural noise for surface variation ────────────────────────
#include "hash.glsl"

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash(i);
    float b = hash(i + vec2(1.0, 0.0));
    float c = hash(i + vec2(0.0, 1.0));
    float d = hash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float val = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; i++) {
        val += amp * noise(p);
        p *= 2.0;
        amp *= 0.5;
    }
    return val;
}

// 3D hash (flake-cell lookup) — independent of the 2D UV hash above so flake
// sparkle is keyed to WORLD position, not texture space (stays put as the
// camera moves; matches the road-puddle pattern in lighting.frag).
float hash3(vec3 p) {
    return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

#include "pavement.glsl"
#include "facade.glsl"

// Octahedral normal encoding (packs the flake normal into 2 UNORM8 channels).
#define SWISH_OCT_ENCODE
#include "oct.glsl"

void main() {
    // ── Alpha test (billboard transparency) ───────────────────────
    vec4 albedoSample = texture(albedoTex, fragUV);
    if (albedoSample.a < 0.5) discard;

    // ── Sample PBR textures ───────────────────────────────────────
    vec3 albedo     = albedoSample.rgb * push.color.rgb;
    // Rain cabin wash (back-compatible sentinel on color.a). color.a is NOT used
    // for output alpha (outAlbedo.a is a hard 1.0 below), so this is free to repurpose:
    //   a <= 1  → wash = 0 → albedo unchanged (ALL existing draws use a = 1).
    //   a in (1,2] → wash in (0,1] → albedo tinted toward light gray (cabin only).
    float wash = clamp(push.color.a - 1.0, 0.0, 1.0);
    albedo     = mix(albedo, vec3(0.55), wash);  // tasteful LIGHT GRAY target (not white)
    vec3 normalMap  = texture(normalTex, fragUV).rgb * 2.0 - 1.0;
    float roughness = texture(roughnessTex, fragUV).r;  // greyscale; car ORM G expanded at load

    // ── Surface variation (procedural weathering) ─────────────────
    float wear  = fbm(fragUV * 0.08);
    float crack = fbm(fragUV * 0.4) * 0.3;
    float variation = mix(0.82, 1.08, wear);
    albedo *= variation;
    albedo = mix(albedo, albedo * vec3(0.9, 0.88, 0.85), crack);
    roughness = clamp(roughness + crack * 0.15, 0.0, 1.0);

    // ── Normal mapping via TBN matrix ─────────────────────────────
    vec3 N = normalize(fragTBN * normalMap);

    float retro    = push.extra.y;
    float foliage  = -1.0;          // VR-11: set by the tree LOD below (debug world content)
    float emissive = push.extra.x;  // batch 4A: lamp lenses glow in release too
    // D1: mainline pavement detail (CorridorScene tags the draw; untagged draws skip it).
    if (push.pave.x > 0.5 && push.extra.w > 0.0) {
        vec2 uvWU = fragUV * push.extra.w;
        if (retro < 0.5) {
            // break the 3 m texture repeat: a rotated second sample under a slow mask, plus a macro tone
            vec3 a2 = texture(albedoTex, mat2(0.8, 0.6, -0.6, 0.8) * fragUV * 0.61 + 0.37).rgb * push.color.rgb;
            albedo  = mix(albedo, a2 * variation, 0.5 * smoothstep(0.3, 0.7, noise(fragUV * 0.35)));
            albedo *= mix(0.9, 1.08, noise(fragUV * 0.05 + 11.0));
        }
        pavementDetail(albedo, roughness, N, retro, uvWU, fragTBN[0], push.pave, push.pave2, retro > 0.5);
    }
    // VR-11: tree LOD (pave.x = -2). Mesh keeps a pixel where the band ramp t is under a per-pixel threshold, the card
    // where it is not, so the two dissolve into each other across pave.y +- pave.z with no overlap and no pop.
    if (push.pave.x < -1.5) {
        float t = clamp((distance(fragWorldPos, push.pave2.xyz) - abs(push.pave.y)) / (2.0 * push.pave.z) + 0.5, 0.0, 1.0);
        float d = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));  // Jimenez IGN
        if ((t >= d) == (push.pave.y > 0.0)) discard;
        foliage = push.pave2.w;
    }
    // VR-12: building facade window grid (SceneGeometry tags the draw pave.x = -1); lamps on = night.
    if (push.pave.x < -0.5 && push.pave.x > -1.5)
        // VR-15: z relative to the draw origin (extra.w), which moves with the origin rebase; x never shifts.
        emissive *= facadeDetail(albedo, roughness, N, fragWorldPos - vec3(0.0, 0.0, push.extra.w), normalize(fragNormal),
                                 push.color.rgb, push.pave, push.pave2, push.extra.x > 0.0);

    // Debug per-material roughness multiplier (material.z; 1.0 = unchanged, so
    // release — which always pushes 1.0 — is unaffected).
    roughness = clamp(roughness * push.material.z, 0.0, 1.0);

    // ── Specular anti-aliasing ────────────────────────────────────
    float filterWidth = length(fwidth(N));
    roughness = max(roughness, sqrt(2.0 * filterWidth));

    // ── Write G-Buffer ────────────────────────────────────────────
    // The two spare alpha channels carry the retroreflective flag (8-bit) and the emissive strength (16-bit
    // float); lighting.frag reads them.
    // Alpha: 0.5 = retroreflective (road paint); otherwise 0.25 x the wet-car amount. Never both.
    // VR-11: foliage = 0.625 + 0.375 x leaf transmission (lighting.frag wraps and transmits the sun there).
    outAlbedo   = vec4(albedo, retro > 0.5     ? 0.5
                           : foliage >= 0.0 ? 0.625 + 0.375 * clamp(foliage, 0.0, 1.0)
                                            : 0.25 * clamp(push.extra.z, 0.0, 1.0));
    outNormal   = vec4(N * 0.5 + 0.5, emissive);
    // R = real metalness (dielectric F0 is a separate constant in lighting.frag),
    // G = roughness, B = wettable mask (1 = rain-exposed, 0 = enclosed cabin) so the
    // lighting pass keeps wet-weather effects off the dry interior.
    // A = road tag (material.w; 1 = asphalt) — gates screen-space puddles in
    // lighting.frag/ssr.frag. Was a hardcoded 1.0; no release consumer read it.
    // Previously R was hardcoded 0.04, conflating F0 with metalness.
    // Rain P3: wheel-track ruts packed into the road tag. Asphalt keeps road >= 0.5 (so every road-tag gate still
    // sees asphalt) and carries the rut as 0.55 + 0.45 rut; extra.w = the asphalt UV tile (0 = ruts off).
    float roadTag = push.material.w;
    if (roadTag > 0.5)
        roadTag = 0.55 + 0.45 * (push.extra.w > 0.0 ? rutAmount(fragUV.x * push.extra.w, fragUV.y * push.extra.w) : 0.0);
    outMaterial = vec4(push.material.x, roughness, push.material.y, roadTag);

    // ── Clearcoat + flake (stochastic, procedural — no baked texture) ──────
    // Flake sparkle is generated per WORLD-SPACE cell (not per pixel/UV), so it
    // reads as discrete metal-flake glints that track the paint surface as the
    // camera moves rather than a uniform grain. A cell either sparkles (its
    // normal is perturbed by a per-cell random offset) or doesn't — the flake
    // lobe in lighting.frag then only lights up where the perturbed normal
    // happens to catch the sun, giving the glint (not a static bright patch).
    float clearcoatStrength = push.paint.x;  // per-material (or its debug override)
    float flakeDensity      = push.paint.y;
    float flakeScale        = max(push.paint.z, 1.0);
    float flakeJitter       = push.paint.w;

    vec3  flakeNormal = N;
    float flakeMask   = 0.0;
    if (flakeDensity > 0.0) {
        vec3  cell     = floor(fragWorldPos / flakeScale);
        float presence = hash3(cell);
        if (presence < flakeDensity) {
            vec3 rnd = vec3(hash3(cell + 17.23), hash3(cell + 91.71), hash3(cell + 53.13)) * 2.0 - 1.0;
            flakeNormal = normalize(N + rnd * flakeJitter);
            flakeMask   = 1.0;
        }
    }

    outClearcoatFlake = vec4(octEncode(flakeNormal), clearcoatStrength, flakeMask);
}
