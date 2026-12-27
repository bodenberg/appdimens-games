// One triangle that covers the viewport; needs no vertex buffer. vUV is 0..1 across the viewport.
#ifdef ADG_VULKAN
layout(location = 0) out highp vec2 vUV;
#define ADG_VERTEX gl_VertexIndex
#else
out highp vec2 vUV;
#define ADG_VERTEX gl_VertexID
#endif
void main() {
    vUV = vec2(float((ADG_VERTEX << 1) & 2), float(ADG_VERTEX & 2));
    gl_Position = vec4(vUV * 2.0 - 1.0, 0.0, 1.0);
}
