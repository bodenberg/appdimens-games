// AppDimens Games frame interpolation, pass 2: the image at `phase` between two rendered frames. SPDX-License-Identifier: Apache-2.0
// Works on any GPU with OpenGL ES 3.0, Vulkan, D3D11 or Metal class features. Give it the finished 3D scene without the HUD
// and draw the HUD on top of every presented frame.
//
// For each output pixel it looks for the surface that is there at that moment: a point p of the current frame whose motion,
// followed backwards for the remaining time, lands on the pixel. Two starting points are tried, the pixel itself and the
// longest motion of the neighbourhood (a fast object that is not over the pixel in either frame), and the nearest surface
// that fits wins. Where none fits, the background was covered in the current frame and is taken from the previous one.
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uPrevious); // linear filter
ADG_TEXTURE(1, uCurrent);  // linear filter
ADG_TEXTURE(2, uMotion);   // render resolution, current to previous
ADG_TEXTURE(3, uDepth);    // render resolution, current frame
ADG_TEXTURE(4, uTiles);    // output of motion_tiles.frag

vec2 motionAt(vec2 uv) {
    ivec2 top = ivec2(uParam[0].xy) - 1;
    vec2 m = texelFetch(uMotion, clamp(ivec2(uv * uParam[0].xy), ivec2(0), top), 0).xy;
    return abs(m.x) > 1.0e4 ? vec2(0.0) : m * uParam[0].zw;
}
float depthAt(vec2 uv) { // 0 = nearest
    ivec2 top = ivec2(uParam[0].xy) - 1;
    float d = texelFetch(uDepth, clamp(ivec2(uv * uParam[0].xy), ivec2(0), top), 0).r;
    return uParam[1].w > 0.5 ? 1.0 - d : d;
}
bool inside(vec2 uv) { return all(greaterThanEqual(uv, vec2(0.0))) && all(lessThanEqual(uv, vec2(1.0))); }

struct Hit { vec2 at; vec2 motion; float error; float depth; };

Hit follow(vec2 seed, float left) {
    Hit h;
    h.at = vUV - seed * left;
    h.motion = motionAt(h.at);
    for (int i = 0; i < 2; i++) {
        h.at = vUV - h.motion * left;
        h.motion = motionAt(h.at);
    }
    h.error = length((h.at + h.motion * left - vUV) * uParam[0].xy);
    h.depth = depthAt(h.at);
    return h;
}

void main() {
    float phase = uParam[1].z, left = 1.0 - phase;
    ivec2 tiles = textureSize(uTiles, 0);
    ivec2 tile = min(ivec2(vUV * uParam[0].xy) / 16, tiles - 1);
    vec2 fastest = vec2(0.0);
    float longest = -1.0;
    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            vec2 m = texelFetch(uTiles, clamp(tile + ivec2(x, y), ivec2(0), tiles - 1), 0).xy;
            vec2 px = m * uParam[0].xy;
            float l = dot(px, px);
            if (l > longest) { longest = l; fastest = m; }
        }
    }
    Hit h = follow(motionAt(vUV), left);
    Hit g = follow(fastest, left);
    bool okH = h.error < 1.0, okG = g.error < 1.0;
    if (okG && (!okH || g.depth < h.depth)) { h = g; okH = true; }

    vec2 before = h.at + h.motion;
    if (okH) {
        vec3 now = textureLod(uCurrent, clamp(h.at, 0.0, 1.0), 0.0).rgb;
        if (!inside(h.at)) {
            now = textureLod(uPrevious, clamp(before, 0.0, 1.0), 0.0).rgb;
        } else if (inside(before)) {
            // The point is visible in the current frame by construction. If the previous one disagrees, it was hidden there.
            vec3 then = textureLod(uPrevious, before, 0.0).rgb;
            vec3 d = abs(now - then);
            float differ = max(d.r, max(d.g, d.b));
            now = mix(now, then, left * (1.0 - smoothstep(0.08, 0.25, differ)));
        }
        oColor = vec4(now, 1.0);
    } else {
        // Covered in the current frame: the farther of the two motions is the background's.
        vec2 back = g.depth > h.depth ? g.motion : h.motion;
        vec2 a = vUV + fastest * phase;  // away from the object that covers it
        if (depthAt(a) > max(g.depth, h.depth)) back = motionAt(a);
        vec2 at = vUV + back * phase;
        oColor = vec4(inside(at) ? textureLod(uPrevious, at, 0.0).rgb : textureLod(uCurrent, clamp(vUV - back * left, 0.0, 1.0), 0.0).rgb, 1.0);
    }
}
