// Robust Contrast Adaptive Sharpening, ported from AMD FidelityFX Super Resolution 1 (ffx_fsr1.h, v1.20210629).
// Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved. SPDX-License-Identifier: MIT
// Full notice: licenses/FSR1-MIT.txt
// Changes: guarded divisions and exact reciprocals. Use it after fsr1_easu.frag, or alone at native resolution.
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uColor);

vec3 tap(ivec2 p) { return texelFetch(uColor, clamp(p, ivec2(0), ivec2(uParam[0].xy) - 1), 0).rgb; }

void main() {
    ivec2 p = ivec2(vUV * uParam[0].xy);
    vec3 b = tap(p + ivec2(0, -1)), d = tap(p + ivec2(-1, 0)), e = tap(p), f = tap(p + ivec2(1, 0)), h = tap(p + ivec2(0, 1));
    vec3 lo = min(min(b, d), min(f, h)), hi = max(max(b, d), max(f, h));
    vec3 hitMin = min(lo, e) / max(4.0 * hi, 1.0 / 65536.0);
    vec3 hitMax = (1.0 - max(hi, e)) / min(4.0 * lo - 4.0, -1.0 / 65536.0);
    vec3 lobes = max(-hitMin, hitMax);
    float lobe = max(-0.1875, min(max(lobes.r, max(lobes.g, lobes.b)), 0.0)) * uParam[0].z;
    oColor = vec4((lobe * (b + d + f + h) + e) / (4.0 * lobe + 1.0), 1.0);
}
