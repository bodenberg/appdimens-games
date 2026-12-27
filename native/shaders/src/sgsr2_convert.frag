// Snapdragon Game Super Resolution 2, two-pass fragment version, pass 1: motion of every pixel and depth edges.
// Copyright (c) 2024, Qualcomm Innovation Center, Inc. All rights reserved. SPDX-License-Identifier: BSD-3-Clause
// Full notice: licenses/SGSR-BSD-3-Clause.txt
// Changes: works without textureGather; reversed depth; motion texture in the game's own units; camera motion through a
// matrix in texture space, so that it does not depend on the API; the centre depth uses the four texels of the compute version.
// Target: RGBA16F at render resolution. Output: xy = motion (current - previous, clip units), z = depth edge.
// The motion texture holds an impossible value (> 1e4) where only the camera moves; clear it to 65504.
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uDepth);
ADG_TEXTURE(1, uMotion);

// Depth of the 2x2 texels around the corner `c`, nearest = 0, in textureGather order: (-,+) (+,+) (+,-) (-,-).
vec4 gatherDepth(ivec2 c) {
    ivec2 top = ivec2(uParam[4].xy) - 1;
    ivec2 lo = clamp(c - 1, ivec2(0), top), hi = clamp(c, ivec2(0), top);
    vec4 d = vec4(texelFetch(uDepth, ivec2(lo.x, hi.y), 0).r, texelFetch(uDepth, hi, 0).r,
                  texelFetch(uDepth, ivec2(hi.x, lo.y), 0).r, texelFetch(uDepth, lo, 0).r);
    return uParam[6].w > 0.5 ? 1.0 - d : d;
}
float min4(vec4 v) { return min(min(v.x, v.y), min(v.z, v.w)); }

void main() {
    ivec2 p = ivec2(vUV * uParam[4].xy);
    vec4 a = gatherDepth(p), b = gatherDepth(p + ivec2(2, 0)), c = gatherDepth(p + ivec2(0, 2)), d = gatherDepth(p + ivec2(2, 2));
    float centre = min(min(a.y, b.x), min(c.z, d.w));
    float a4 = min4(a);
    float edge = 0.0;
    if (centre < 1.0 - 1.0e-05) {
        float separation = 1.37e-05 * uParam[6].x * length(uParam[4].xy) * (1.0 - centre);
        vec4 w = clamp(separation / (abs(centre - vec4(a4, min4(b), min4(c), min4(d))) + 1.19e-07), 0.0, 1.0);
        edge = clamp(1.0 - dot(w, vec4(0.25)), 0.0, 1.0);
    }
    vec2 stored = texelFetch(uMotion, p, 0).xy;
    vec2 toPrevious;
    if (uParam[7].z > 0.5 && abs(stored.x) > 1.0e4) {
        float near9 = min(min(c.w, b.w), min(centre, a4));
        float z = uParam[6].w > 0.5 ? 1.0 - near9 : near9;
        vec4 q = uParam[0] * vUV.x + uParam[1] * vUV.y + uParam[2] * z + uParam[3];
        toPrevious = q.xy / q.w - vUV;
    } else {
        toPrevious = abs(stored.x) > 1.0e4 ? vec2(0.0) : stored * uParam[7].xy;
    }
    oColor = vec4(-2.0 * toPrevious, edge, 0.0);
}
