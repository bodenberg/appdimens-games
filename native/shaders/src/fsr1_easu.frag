// Edge Adaptive Spatial Upsampling, ported from AMD FidelityFX Super Resolution 1 (ffx_fsr1.h, v1.20210629).
// Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved. SPDX-License-Identifier: MIT
// Full notice: licenses/FSR1-MIT.txt
// Changes: texel fetches instead of gathers, so that it runs on OpenGL ES 3.0 and WebGL 2 and never reads outside the
// rendered part of the texture; exact reciprocals. Follow it with fsr1_rcas.frag.
// Input: anti-aliased colour in a perceptual space (sRGB or gamma), values 0..1.
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uColor);

vec3 tap(ivec2 p) { return texelFetch(uColor, clamp(p, ivec2(0), ivec2(uParam[0].xy) - 1), 0).rgb; }
float luma2(vec3 c) { return c.b * 0.5 + (c.r * 0.5 + c.g); }

void edge(inout vec2 dir, inout float len, float w, float a, float b, float c, float d, float e) {
    float dc = d - c, cb = c - b, ec = e - c, ca = c - a;
    float dx = d - b, dy = e - a;
    dir += vec2(dx, dy) * w;
    vec2 l = clamp(abs(vec2(dx, dy)) / max(vec2(max(abs(dc), abs(cb)), max(abs(ec), abs(ca))), 1.0 / 65536.0), 0.0, 1.0);
    len += dot(l * l, vec2(w));
}

void accumulate(inout vec4 sum, vec2 off, vec2 dir, vec2 len, float lob, float clp, vec3 c) {
    vec2 v = vec2(dot(off, dir), dot(off, vec2(-dir.y, dir.x))) * len;
    float d2 = min(dot(v, v), clp);
    float wB = 0.4 * d2 - 1.0, wA = lob * d2 - 1.0;
    wB = 1.5625 * wB * wB - 0.5625;
    float w = wB * (wA * wA);
    sum += vec4(c * w, w);
}

void main() {
    vec2 pp = vUV * uParam[0].xy - 0.5;
    vec2 fp = floor(pp);
    pp -= fp;
    ivec2 p = ivec2(fp);
    //    b c
    //  e f g h
    //  i j k l
    //    n o
    vec3 b = tap(p + ivec2(0, -1)), c = tap(p + ivec2(1, -1));
    vec3 e = tap(p + ivec2(-1, 0)), f = tap(p), g = tap(p + ivec2(1, 0)), h = tap(p + ivec2(2, 0));
    vec3 i = tap(p + ivec2(-1, 1)), j = tap(p + ivec2(0, 1)), k = tap(p + ivec2(1, 1)), l = tap(p + ivec2(2, 1));
    vec3 n = tap(p + ivec2(0, 2)), o = tap(p + ivec2(1, 2));
    float bL = luma2(b), cL = luma2(c), eL = luma2(e), fL = luma2(f), gL = luma2(g), hL = luma2(h);
    float iL = luma2(i), jL = luma2(j), kL = luma2(k), lL = luma2(l), nL = luma2(n), oL = luma2(o);

    vec2 dir = vec2(0.0);
    float len = 0.0;
    edge(dir, len, (1.0 - pp.x) * (1.0 - pp.y), bL, eL, fL, gL, jL);
    edge(dir, len, pp.x * (1.0 - pp.y), cL, fL, gL, hL, kL);
    edge(dir, len, (1.0 - pp.x) * pp.y, fL, iL, jL, kL, nL);
    edge(dir, len, pp.x * pp.y, gL, jL, kL, lL, oL);

    float d2 = dot(dir, dir);
    dir = d2 < 1.0 / 32768.0 ? vec2(1.0, 0.0) : dir * inversesqrt(d2);
    len *= 0.5;
    len *= len;
    float stretch = 1.0 / max(abs(dir.x), abs(dir.y));
    vec2 len2 = vec2(1.0 + (stretch - 1.0) * len, 1.0 - 0.5 * len);
    float lob = 0.5 + (0.21 - 0.5) * len;
    float clp = 1.0 / lob;

    vec3 lo = min(min(f, g), min(j, k)), hi = max(max(f, g), max(j, k));
    vec4 sum = vec4(0.0);
    accumulate(sum, vec2(0.0, -1.0) - pp, dir, len2, lob, clp, b);
    accumulate(sum, vec2(1.0, -1.0) - pp, dir, len2, lob, clp, c);
    accumulate(sum, vec2(-1.0, 1.0) - pp, dir, len2, lob, clp, i);
    accumulate(sum, vec2(0.0, 1.0) - pp, dir, len2, lob, clp, j);
    accumulate(sum, -pp, dir, len2, lob, clp, f);
    accumulate(sum, vec2(-1.0, 0.0) - pp, dir, len2, lob, clp, e);
    accumulate(sum, vec2(1.0, 1.0) - pp, dir, len2, lob, clp, k);
    accumulate(sum, vec2(2.0, 1.0) - pp, dir, len2, lob, clp, l);
    accumulate(sum, vec2(2.0, 0.0) - pp, dir, len2, lob, clp, h);
    accumulate(sum, vec2(1.0, 0.0) - pp, dir, len2, lob, clp, g);
    accumulate(sum, vec2(1.0, 2.0) - pp, dir, len2, lob, clp, o);
    accumulate(sum, vec2(0.0, 2.0) - pp, dir, len2, lob, clp, n);
    oColor = vec4(clamp(sum.rgb / sum.a, lo, hi), 1.0);
}
