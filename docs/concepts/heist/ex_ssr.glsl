float weight = reflectivity * fres * pc.intensity;
#ifdef SWISH_DEBUG_UI
// Rain P2d: replace, don't add. lighting.frag left the env reflection's luminance in HDR alpha; where SSR hits,
// remove it (as grey: exact under overcast, a small hue error under a blue sky) so the composite's hdr += ssr
// gives L_env (1 - m) + L_ssr instead of L_env + L_ssr.
float envLum = texture(hdrScene, fragUV).a;
outColor = vec4(hitCol * fade * weight - vec3(envLum) * fade * min(pc.intensity, 1.0), fade * weight);
#else
outColor = vec4(hitCol * fade * weight, fade * weight);
#endif
}
