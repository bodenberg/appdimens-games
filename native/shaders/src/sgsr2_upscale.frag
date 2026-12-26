// Snapdragon Game Super Resolution 2, two-pass fragment version, pass 2: upscale and accumulate.
// Copyright (c) 2024, Qualcomm Innovation Center, Inc. All rights reserved. SPDX-License-Identifier: BSD-3-Clause
// Full notice: licenses/SGSR-BSD-3-Clause.txt
// Changes: the five samples in a loop, reads limited to the rendered part of the texture, history rejected outside the
// image and where the motion changed since the previous frame (what a moving object uncovers left a coloured trail), shared
// parameter block. Target: the history of the next frame, at display resolution (RGBA8 or RGBA16F).
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uColor);
ADG_TEXTURE(1, uMotionEdge); // output of sgsr2_convert.frag, linear filter
ADG_TEXTURE(2, uHistory);    // previous output of this shader, linear filter
ADG_TEXTURE(3, uMotionBefore); // output of sgsr2_convert.frag in the previous frame

void main() {
    vec2 render = uParam[4].xy;
    vec2 jitter = uParam[5].xy;
    vec2 at = clamp(vUV + jitter / render, 0.0, 1.0);
    ivec2 p = ivec2(at * render), top = ivec2(render) - 1;
    vec3 mde = textureLod(uMotionEdge, at, 0.0).xyz;
    float edge = mde.z;
    vec2 previous = vUV - 0.5 * mde.xy;
    bool outside = any(lessThan(previous, vec2(0.0))) || any(greaterThan(previous, vec2(1.0)));
    vec3 history = textureLod(uHistory, clamp(previous, 0.0, 1.0), 0.0).rgb;

    float speed = length(mde.xy * uParam[4].zw);
    // The history belongs to another surface when that surface moved differently: more than about 2 display pixels.
    float change = 0.5 * length((textureLod(uMotionBefore, clamp(previous, 0.0, 1.0), 0.0).xy - mde.xy) * uParam[4].zw);
    // uParam[7].w = 1: that texture is new (the render size changed), so there is nothing to compare with.
    float uncovered = uParam[7].w > 0.5 ? 0.0 : smoothstep(1.5, 4.0, change - 0.125 * speed);
    float bias = 0.5 * mix(uParam[5].z, max(1.0, 0.3 + 0.3 * uParam[5].z), 0.25 * edge);
    float bias2 = bias * bias;
    float curve = mix(-2.0, -3.0, clamp(speed * 0.02, 0.0, 1.0));
    vec2 base = vec2(p) + 0.5 - jitter - vUV * render;

    vec4 up = vec4(0.0), box = vec4(0.0);
    vec3 square = vec3(0.0), lo = vec3(1.0e6), hi = vec3(-1.0e6);
    for (int i = 0; i < 5; i++) {
        ivec2 o = i == 0 ? ivec2(0) : i == 1 ? ivec2(0, 1) : i == 2 ? ivec2(1, 0) : i == 3 ? ivec2(-1, 0) : ivec2(0, -1);
        vec3 c = texelFetch(uColor, clamp(p + o, ivec2(0), top), 0).rgb;
        vec2 d = base + vec2(o);
        float d2 = dot(d, d);
        float y = clamp(d2 * bias2, 0.0, 1.0) - 1.0;
        float w = (0.75 * y + y * y) * (y * y);
        up += vec4(c * w, w);
        float bw = exp(d2 * curve);
        box += vec4(c * bw, bw);
        square += c * c * bw;
        lo = min(lo, c);
        hi = max(hi, c);
    }
    vec3 centre = box.rgb / box.a;
    vec3 deviation = sqrt(abs(square / box.a - centre * centre));
    vec3 color = clamp(up.rgb / up.a, lo - 0.075, hi + 0.075);
    float weight = up.a / 3.0;

    float update = 1.0 - edge;
    update = min(update, mix(update, weight * 10.0, clamp(10.0 * speed, 0.0, 1.0)));
    update = min(update, mix(update, weight, clamp(speed * 0.05, 0.0, 1.0)));
    vec3 range = deviation * mix(uParam[5].w, 1.0, max(edge, clamp(speed * 0.05, 0.0, 1.0)));
    hi = min(hi, centre + range);
    lo = max(lo, centre - range);
    bool rejected = any(lessThan(history, lo)) || any(greaterThan(history, hi));
    float still = abs(mde.x) + abs(mde.y) > 0.000001 ? 0.0 : uParam[6].y;
    float keep = rejected ? still : 1.0;
    history = mix(clamp(history, lo, hi), history, keep);
    update = mix(min(update, 0.1), update, keep);
    float alpha = clamp(weight / max(update + weight, 1.192e-07) + uParam[6].z + (outside ? 1.0 : uncovered), 0.0, 1.0);
    oColor = vec4(mix(history, color, alpha), 1.0);
}
