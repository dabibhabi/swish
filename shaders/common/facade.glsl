// facade.glsl -- VR-12 building facades (debug builds). gbuffer.frag calls facadeDetail() for draws SceneGeometry tags
// with pave.x = -1 (DrawCall::facade): a world-space window grid, so storeys and bays line up across faces and never
// stretch, over curtain-wall glass (pave.w = 0) or a world-mapped brick / concrete texture (pave.w = tile, WU).
// Panes vary in tint, roughness and tilt, some have blinds, and a share is lit while the lamps are on.
// Needs gbuffer.frag's albedoTex / normalTex / roughnessTex and hash() first. Tuning: docs/corridor/tuning-notes.md.
#ifndef SWISH_FACADE_GLSL
#define SWISH_FACADE_GLSL

// Integral of a pulse train: bands of width w (cell units) centred on the integers.
float facadeBandInt(float x, float w) {
    x += 0.5 * w;
    return floor(x) * w + min(fract(x), w);
}

// Box-filtered band coverage over a pixel footprint fw: sharp up close, the mean w at range (no moire).
float facadeBand(float x, float w, float fw) {
    fw = max(fw, 1e-4);
    return (facadeBandInt(x + 0.5 * fw, w) - facadeBandInt(x - 0.5 * fw, w)) / fw;
}

// pave: y = grid strength, z = lit share at night, w = wall tile (WU, 0 = curtain wall). grid: bay, storey (WU),
// window width / height (cell fractions). tint = draw colour. Returns the emissive mask (lit glass).
float facadeDetail(inout vec3 albedo, inout float roughness, inout vec3 N, vec3 P, vec3 Ng, vec3 tint, vec4 pave,
                   vec4 grid, bool night) {
    const vec3 up      = vec3(0.0, 1.0, 0.0);
    vec3       T       = normalize(cross(up, Ng) + vec3(1e-4, 0.0, 0.0));  // along the wall, rightward seen from outside
    float      h       = dot(P, T);
    vec2       c       = vec2(h / grid.x, P.y / grid.y);  // bays, storeys
    vec2       fw      = fwidth(c);
    bool       curtain = pave.w <= 0.0;

    // Wall: tinted glass for a curtain wall, else the texture mapped on (along-wall, height), upright.
    vec3  wallA = tint;
    float wallR = 0.1;
    vec3  wallN = Ng;
    if (!curtain) {
        vec2 uv = vec2(h, -P.y) / pave.w;
        vec3 n  = texture(normalTex, uv).rgb * 2.0 - 1.0;  // NormalGL: +y = up the wall
        wallA   = texture(albedoTex, uv).rgb * tint;
        wallR   = texture(roughnessTex, uv).r;
        wallN   = normalize(T * n.x + up * n.y + Ng * n.z);
    }

    // Window openings; per-pane variation fades out once a pane is under a pixel, so distant towers do not sparkle.
    float glass  = (1.0 - facadeBand(c.x, 1.0 - grid.z, fw.x)) * (1.0 - facadeBand(c.y, 1.0 - grid.w, fw.y));
    glass       *= step(abs(Ng.y), 0.7);  // walls only, not roofs
    float detail = 1.0 - smoothstep(0.25, 0.75, max(fw.x, fw.y));
    vec2  id     = floor(c) + dot(floor(Ng.xz * 4.0 + 0.5), vec2(17.0, 59.0));  // each face its own panes
    vec4  r      = vec4(hash(id), hash(id + 31.7), hash(id + 77.1), hash(id + 13.9));
    float rl     = hash(id + 51.3);

    // Blinds: 20 % of panes, drawn down from the head by 20-90 % of the window (mean cover 0.11 at range).
    float head   = 0.5 + 0.5 * grid.w;
    float bottom = head - (0.2 + 0.7 * r.w) * grid.w;
    float blind  = mix(0.11, step(r.z, 0.2) * smoothstep(-fw.y, fw.y, fract(c.y) - bottom), detail);
    float lit    = mix(pave.z, step(rl, pave.z), detail);

    vec3  glassTint = curtain ? tint : vec3(0.07, 0.08, 0.09);
    vec3  paneA     = mix(glassTint * mix(1.0, 0.7 + 0.6 * r.x, detail), vec3(0.3, 0.28, 0.25), blind);  // blinds behind tinted glass
    float paneR     = mix(mix(0.1, 0.03 + 0.15 * r.y, detail), 0.7, blind);
    vec3  paneN     = normalize(Ng + (T * (r.x - 0.5) + up * (r.y - 0.5)) * 0.03 * detail);  // panes not coplanar
    if (night) paneA = mix(paneA, vec3(1.0, 0.85, 0.65), lit);  // warm interiors

    // Frames: aluminium mullions on a curtain wall, the wall itself around punched / ribbon windows.
    vec3  frameA = curtain ? vec3(0.24, 0.25, 0.26) : wallA;
    float frameR = curtain ? 0.4 : wallR;
    float g      = pave.y;
    albedo       = mix(wallA, mix(frameA, paneA, glass), g);
    roughness    = mix(wallR, mix(frameR, paneR, glass), g);
    N            = normalize(mix(wallN, mix(wallN, paneN, glass), g));
    return g * glass * lit * (1.0 - 0.5 * blind) * mix(1.0, 0.4 + 1.2 * r.y, detail);  // rooms differ in brightness
}
#endif
