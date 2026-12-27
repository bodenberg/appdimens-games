// AppDimens Games: supersampling resolve and general downscale, 1x to 4x per axis. SPDX-License-Identifier: Apache-2.0
// Averages exactly the area each output pixel covers, partial texels included, so thin lines and text do not shimmer as they
// do with a bilinear blit, which reads only four texels.
// uParam[1].z = 1 when the texture holds gamma-encoded colour that the sampler does not decode (averages light, not codes).
ADG_IN;
ADG_OUT;
ADG_TEXTURE(0, uColor);

void main() {
    vec2 size = uParam[0].xy;
    vec2 extent = 0.5 * max(size / uParam[1].xy, vec2(1.0));
    vec2 from = vUV * size - extent, to = vUV * size + extent;
    ivec2 first = ivec2(floor(from)), last = ivec2(ceil(to)) - 1, top = ivec2(size) - 1;
    last = min(last, first + 4);
    vec4 sum = vec4(0.0);
    for (int y = first.y; y <= last.y; y++) {
        float wy = min(to.y, float(y) + 1.0) - max(from.y, float(y));
        for (int x = first.x; x <= last.x; x++) {
            float w = wy * (min(to.x, float(x) + 1.0) - max(from.x, float(x)));
            vec3 c = texelFetch(uColor, clamp(ivec2(x, y), ivec2(0), top), 0).rgb;
            sum += vec4(uParam[1].z > 0.5 ? c * c : c, 1.0) * w;
        }
    }
    vec3 c = sum.rgb / sum.a;
    oColor = vec4(uParam[1].z > 0.5 ? sqrt(c) : c, 1.0);
}
