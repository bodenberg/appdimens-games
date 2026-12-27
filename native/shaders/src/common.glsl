// AppDimens Games shaders. One source for OpenGL ES 3.0+, WebGL 2, desktop OpenGL 3.3+ and Vulkan.
// tools/gen_shaders.py puts the #version line and this block in front of every shader.
precision highp float;
precision highp int;
#ifdef ADG_VULKAN
layout(push_constant) uniform AdgParams { vec4 uParam[8]; };
#define ADG_TEXTURE(slot, name) layout(set = 0, binding = slot) uniform highp sampler2D name
#define ADG_IN layout(location = 0) in highp vec2 vUV
#define ADG_OUT layout(location = 0) out highp vec4 oColor
#else
uniform highp vec4 uParam[8];
#define ADG_TEXTURE(slot, name) uniform highp sampler2D name
#define ADG_IN in highp vec2 vUV
#define ADG_OUT layout(location = 0) out highp vec4 oColor
#endif
