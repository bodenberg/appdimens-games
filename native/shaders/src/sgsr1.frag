// Snapdragon Game Super Resolution 1, ported from sgsr1_shader_mobile.frag.
// Copyright (c) 2025, Qualcomm Innovation Center, Inc. All rights reserved. SPDX-License-Identifier: BSD-3-Clause
// Full notice: licenses/SGSR-BSD-3-Clause.txt
// Changes: texel fetches when textureGather is missing (OpenGL ES 3.0, WebGL 2), reads limited to the rendered part of the
// texture, early exit written with one return. One pass: upscales and sharpens.
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uColor);

const float kEdgeThreshold = 8.0 / 255.0;
const float kEdgeSharpness = 2.0;

// Green of the 2x2 texels around the corner `c`, in textureGather order.
vec4 gatherG(vec2 c) {
#ifdef ADG_GATHER
    return textureGather(uColor, clamp(c, vec2(1.0), uParam[0].xy - 1.0) / uParam[0].zw, 1);
#else
    ivec2 q = ivec2(c), top = ivec2(uParam[0].xy) - 1;
    ivec2 lo = clamp(q - 1, ivec2(0), top), hi = clamp(q, ivec2(0), top);
    return vec4(texelFetch(uColor, ivec2(lo.x, hi.y), 0).g, texelFetch(uColor, hi, 0).g,
                texelFetch(uColor, ivec2(hi.x, lo.y), 0).g, texelFetch(uColor, lo, 0).g);
#endif
}

vec2 weightY(vec2 d, float c, float spread) {
    float x = dot(d, d) * 0.55 + clamp(abs(c) * spread, 0.0, 1.0);
    float a = x - 4.0, b = x * a - a;
    float w = b * (a * a);
    return vec2(w, w * c);
}

void main() {
    vec2 size = uParam[0].xy;
    vec2 at = clamp(vUV * size, vec2(0.5), size - 0.5);
    vec3 color = textureLod(uColor, at / uParam[0].zw, 0.0).rgb;
    vec2 pos = vUV * size + vec2(-0.5, 0.5);
    vec2 cell = floor(pos);
    vec2 pl = pos - cell;
    vec4 left = gatherG(cell);
    float vote = abs(left.z - left.y) + abs(color.g - left.y) + abs(color.g - left.z);
    if (vote > kEdgeThreshold) {
        vec4 right = gatherG(cell + vec2(2.0, 0.0));
        vec4 upDown = vec4(gatherG(cell + vec2(1.0, -1.0)).wz, gatherG(cell + vec2(1.0, 1.0)).yx);
        float mean = (left.y + left.z + right.x + right.w) * 0.25;
        left -= mean;
        right -= mean;
        upDown -= mean;
        float spread = 2.181818 / max(dot(abs(left) + abs(right) + abs(upDown), vec4(1.0)), 1.0 / 65536.0);
        vec2 w = weightY(vec2(pl.x, pl.y + 1.0), upDown.x, spread);
        w += weightY(vec2(pl.x - 1.0, pl.y + 1.0), upDown.y, spread);
        w += weightY(vec2(pl.x - 1.0, pl.y - 2.0), upDown.z, spread);
        w += weightY(vec2(pl.x, pl.y - 2.0), upDown.w, spread);
        w += weightY(vec2(pl.x + 1.0, pl.y - 1.0), left.x, spread);
        w += weightY(vec2(pl.x, pl.y - 1.0), left.y, spread);
        w += weightY(vec2(pl.x, pl.y), left.z, spread);
        w += weightY(vec2(pl.x + 1.0, pl.y), left.w, spread);
        w += weightY(vec2(pl.x - 1.0, pl.y - 1.0), right.x, spread);
        w += weightY(vec2(pl.x - 2.0, pl.y - 1.0), right.y, spread);
        w += weightY(vec2(pl.x - 2.0, pl.y), right.z, spread);
        w += weightY(vec2(pl.x - 1.0, pl.y), right.w, spread);
        float lo = min(min(left.y, left.z), min(right.x, right.w)), hi = max(max(left.y, left.z), max(right.x, right.w));
        float delta = clamp(kEdgeSharpness * w.y / w.x, lo, hi) - (color.g - mean);
        color = clamp(color + clamp(delta, -23.0 / 255.0, 23.0 / 255.0), 0.0, 1.0);
    }
    oColor = vec4(color, 1.0);
}
