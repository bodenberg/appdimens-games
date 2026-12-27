// AppDimens Games frame interpolation, pass 1: longest motion of each 16x16 block. SPDX-License-Identifier: Apache-2.0
// Target: RG16F, one texel per block. Output in texture units (0..1), from the current to the previous frame.
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uMotion);

void main() {
    ivec2 top = ivec2(uParam[0].xy) - 1;
    ivec2 tile = ivec2(gl_FragCoord.xy) * 16;
    vec2 best = vec2(0.0);
    float longest = -1.0;
    for (int y = 0; y < 16; y += 2) {
        for (int x = 0; x < 16; x += 2) {
            // A checkerboard of the block: finds anything two texels wide.
            vec2 m = texelFetch(uMotion, min(tile + ivec2(x + ((y >> 1) & 1), y), top), 0).xy;
            if (abs(m.x) > 1.0e4) continue;
            m *= uParam[0].zw;
            vec2 px = m * uParam[0].xy;
            float l = dot(px, px);
            if (l > longest) { longest = l; best = m; }
        }
    }
    oColor = vec4(best, 0.0, 1.0);
}
