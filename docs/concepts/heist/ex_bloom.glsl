// Luminance (Rec. 709) AFTER exposure (L1.6): the threshold means "brighter than the display can show", so a
// sunlit scene and a dark one bloom by the same rule. The output stays in raw units because the composite
// adds bloom first and multiplies by exposure after, so the bloom intensity needs no retune.
float brightness = dot(color, LUMA_709) * params.exposure;

// Soft extraction with knee curve
float contribution = max(brightness - params.threshold, 0.0);
contribution = contribution / (contribution + 1.0);

// VR-02: cap what one pixel feeds the blur; a 20,000-nit lamp head at night was ~1000x display white.
float fed = brightness * contribution;
outColor  = vec4(color * contribution * min(1.0, params.bloom_max / max(fed, 1e-4)), 1.0);
}
