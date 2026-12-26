#include "scene.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {
constexpr int Grid = 12;
constexpr float Fov = 0.9f, Near = 0.3f, Far = 80.0f, Supersampling = 1.5f;

const char *const Vertex = R"(#version 330 core
uniform mat4 uJittered, uNow, uBefore;
uniform vec2 uTime;
out vec3 vCube;
flat out vec3 vNormal;
flat out vec3 vColor;
out vec4 vNow, vBefore;
float hash(float n) { return fract(sin(n * 12.9898) * 43758.5453); }
vec3 place(vec3 p, float id, float t) {
    if (id < 0.5) return vec3(p.x * 24.0, p.y * 0.1 - 0.1, p.z * 24.0);
    float x = mod(id - 1.0, 12.0) - 5.5, z = floor((id - 1.0) / 12.0) - 5.5;
    float r = hash(id);
    if (r > 0.8) { // spinning and jumping
        float a = t * (1.0 + 2.0 * r);
        p.xz = mat2(cos(a), sin(a), -sin(a), cos(a)) * p.xz;
        return p * 0.45 + vec3(x * 1.7, 1.0 + 0.8 * abs(sin(t * 2.0 + id)), z * 1.7);
    }
    float h = 0.2 + 1.6 * r * r;
    return p * vec3(0.5, h, 0.5) + vec3(x * 1.7, h, z * 1.7);
}
void main() {
    int face = gl_VertexID / 6, corner = gl_VertexID % 6;
    vec2 q = vec2(corner == 1 || corner == 2 || corner == 4 ? 1.0 : -1.0, corner == 2 || corner == 4 || corner == 5 ? 1.0 : -1.0);
    float side = (face & 1) == 0 ? 1.0 : -1.0;
    vec3 p = face < 2 ? vec3(side, q) : face < 4 ? vec3(q.x, side, q.y) : vec3(q, side);
    vec3 n = face < 2 ? vec3(side, 0.0, 0.0) : face < 4 ? vec3(0.0, side, 0.0) : vec3(0.0, 0.0, side);
    float id = float(gl_InstanceID);
    vNormal = normalize(place(n, id, uTime.x) - place(vec3(0.0), id, uTime.x));
    vCube = id < 0.5 ? p * 12.0 : p;
    vColor = id < 0.5 ? vec3(0.45, 0.55, 0.4) : 0.35 + 0.6 * vec3(hash(id + 1.0), hash(id + 2.0), hash(id + 3.0));
    vec4 world = vec4(place(p, id, uTime.x), 1.0);
    vNow = uNow * world;
    vBefore = uBefore * vec4(place(p, id, uTime.y), 1.0);
    gl_Position = uJittered * world;
}
)";

const char *const Fragment = R"(#version 330 core
in vec3 vCube;
flat in vec3 vNormal;
flat in vec3 vColor;
in vec4 vNow, vBefore;
layout(location = 0) out vec4 oColor;
layout(location = 1) out vec4 oMotion;
void main() {
    vec3 g = abs(fract(vCube * 2.0) - 0.5);
    float line = step(0.44, max(min(g.x, g.y), min(max(g.x, g.y), g.z))); // the middle one: the largest is the face itself
    float light = 0.45 + 0.55 * max(dot(vNormal, normalize(vec3(0.5, 0.8, 0.3))), 0.0);
    oColor = vec4(vColor * light * (1.0 - 0.35 * line), 1.0);
    // From the current to the previous position, in texture units.
    oMotion = vec4((vBefore.xy / vBefore.w - vNow.xy / vNow.w) * 0.5, 0.0, 0.0);
}
)";

adg_upscaler upscaler_of(Mode m) {
    return m == Mode::Fsr1 ? ADG_UPSCALER_FSR1 : m == Mode::Sgsr1 ? ADG_UPSCALER_SGSR : m == Mode::Sgsr2 ? ADG_UPSCALER_SGSR2 : ADG_UPSCALER_NONE;
}
const char *upscaler_name(adg_upscaler u) {
    static const char *const names[] = {"none", "FSR 1", "FSR 2", "FSR 3/4", "DLSS", "XeSS", "MetalFX", "TSR", "PSSR", "SGSR 1", "SGSR 2", "Arm ASR", "Arm NSS", "Adreno Neural Fusion"};
    static_assert(sizeof names / sizeof *names == ADG_UPSCALER_COUNT);
    return names[u];
}
} // namespace

const char *mode_name(Mode m) {
    static const char *const names[] = {"native", "FSR 1", "SGSR 1", "SGSR 2 (temporal)", "supersampling"};
    return names[static_cast<int>(m)];
}

bool Scene::init(float refresh_hz) {
    refresh = refresh_hz > 0 ? refresh_hz : 60;
    if (!adg_gl_init(&gl, "#version 330 core\n")) { error = gl.error; return false; }
    program = glCreateProgram();
    for (const auto &[type, source] : {std::pair{GL_VERTEX_SHADER, Vertex}, std::pair{GL_FRAGMENT_SHADER, Fragment}}) {
        const GLuint s = glCreateShader(type);
        glShaderSource(s, 1, &source, nullptr);
        glCompileShader(s);
        glAttachShader(program, s);
        glDeleteShader(s);
    }
    glLinkProgram(program);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) { char log[1024]; glGetProgramInfoLog(program, sizeof log, nullptr, log); error = log; return false; }
    glGenVertexArrays(1, &vao);
    glGenFramebuffers(1, &scene_fbo);
    glGenQueries(1, &timer);

    // What this game includes. A game that also links DLSS, XeSS or FSR adds their bits once their own check has passed.
    device.vendor = adg_gpu_vendor_from_name(reinterpret_cast<const char *>(glGetString(GL_RENDERER)));
    device.api = ADG_GFX_OPENGL;
    device.upscalers = 1u << ADG_UPSCALER_FSR1 | 1u << ADG_UPSCALER_SGSR | 1u << ADG_UPSCALER_SGSR2;
    device.framegens = 1u << ADG_FG_BUILTIN;
    device.motion_vectors = 1;
    return true;
}

void Scene::shutdown() {
    adg_gl_shutdown(&gl);
    glDeleteProgram(program);
    glDeleteVertexArrays(1, &vao);
    glDeleteFramebuffers(1, &scene_fbo);
    glDeleteQueries(1, &timer);
    for (Target *t : {&color, &motion, &depth, &frames[0], &frames[1]}) {
        glDeleteTextures(1, &t->texture);
        if (t->fbo) glDeleteFramebuffers(1, &t->fbo);
    }
}

void Scene::target(Target &t, GLenum format, int w, int h, bool framebuffer) {
    if (t.w == w && t.h == h) return;
    if (t.texture) glDeleteTextures(1, &t.texture);
    glGenTextures(1, &t.texture);
    glBindTexture(GL_TEXTURE_2D, t.texture);
    const bool is_depth = format == GL_DEPTH_COMPONENT32F;
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(format), w, h, 0, is_depth ? GL_DEPTH_COMPONENT : format == GL_RG16F ? GL_RG : GL_RGBA,
                 format == GL_RGBA8 ? GL_UNSIGNED_BYTE : GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    t.w = w; t.h = h;
    if (!framebuffer) return;
    if (!t.fbo) glGenFramebuffers(1, &t.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.texture, 0);
}

void Scene::camera(float t, int width, int height, float projection[16], float view[16], float out[16]) const {
    adg_perspective(ADG_GFX_OPENGL, Fov, static_cast<float>(width) / static_cast<float>(height), Near, Far, 0, 0, projection);
    const float eye[3] = {13 * std::cos(t * 0.2f), 6, 13 * std::sin(t * 0.2f)};
    float f[3] = {-eye[0], 1.2f - eye[1], -eye[2]};
    const float n = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    for (float &v : f) v /= n;
    float s[3] = {-f[2], 0, f[0]}; // forward × up
    const float k = std::sqrt(s[0] * s[0] + s[2] * s[2]);
    s[0] /= k; s[2] /= k;
    const float u[3] = {s[1] * f[2] - s[2] * f[1], s[2] * f[0] - s[0] * f[2], s[0] * f[1] - s[1] * f[0]};
    const auto dot = [&](const float *a) { return -(a[0] * eye[0] + a[1] * eye[1] + a[2] * eye[2]); };
    const float m[16] = {s[0], u[0], -f[0], 0, s[1], u[1], -f[1], 0, s[2], u[2], -f[2], 0, dot(s), dot(u), -dot(f), 1};
    std::memcpy(view, m, sizeof m);
    adg__mul4(out, projection, view);
}

void Scene::draw_scene(const adg_frame &f, float before) {
    const int w = static_cast<int>(f.render_w), h = static_cast<int>(f.render_h);
    target(color, GL_RGBA8, w, h, false);
    target(motion, GL_RG16F, w, h, false);
    target(depth, GL_DEPTH_COMPONENT32F, w, h, false);
    float projection[16], view[16], jittered[16];
    camera(before, static_cast<int>(f.display_w), static_cast<int>(f.display_h), projection, view, previous_view_proj);
    camera(time, static_cast<int>(f.display_w), static_cast<int>(f.display_h), projection, view, view_proj);
    // Only the matrix that places the pixels is jittered; the motion comes from the two clean ones.
    adg_apply_jitter(ADG_GFX_OPENGL, projection, 0, &f.jitter);
    adg__mul4(jittered, projection, view);

    glBindFramebuffer(GL_FRAMEBUFFER, scene_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color.texture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, motion.texture, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth.texture, 0);
    const GLenum buffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, buffers);
    glViewport(0, 0, w, h);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    // 65504 = "only the camera moves here": the upscaler takes the motion from the matrices.
    const float sky[] = {0.42f, 0.62f, 0.82f, 1}, none[] = {65504, 65504, 0, 0}, far_depth = 1;
    glClearBufferfv(GL_COLOR, 0, sky);
    glClearBufferfv(GL_COLOR, 1, none);
    glClearBufferfv(GL_DEPTH, 0, &far_depth);
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program, "uJittered"), 1, GL_FALSE, jittered);
    glUniformMatrix4fv(glGetUniformLocation(program, "uNow"), 1, GL_FALSE, view_proj);
    glUniformMatrix4fv(glGetUniformLocation(program, "uBefore"), 1, GL_FALSE, previous_view_proj);
    glUniform2f(glGetUniformLocation(program, "uTime"), time, before);
    glBindVertexArray(vao);
    glDrawArraysInstanced(GL_TRIANGLES, 0, 36, 1 + Grid * Grid);
    glBindVertexArray(0);
    glDisable(GL_DEPTH_TEST);
}

void Scene::show(const Target &t, GLuint fbo) const {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, t.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
    glBlitFramebuffer(0, 0, t.w, t.h, 0, 0, t.w, t.h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

void Scene::present(const SceneOptions &o, GLuint fbo, int width, int height, float seconds) {
    presented++;
    elapsed += seconds;
    if (pending) { // the rendered image waited while a generated one was on the screen
        pending = false;
        if (frames[frame & 1].w == width && frames[frame & 1].h == height) { show(frames[frame & 1], fbo); return; }
    }
    // Two images per rendered frame need a base rate of 40 or more: below it the delay costs more than the motion gives.
    // 60 Hz screens generate from 30 here, only to have something to see; a game should keep the default (0 = 40).
    const adg_framegen_plan plan = adg_plan_framegen(refresh / 2, refresh, o.generate ? 2 : 1, 30, 0);
    const bool generate = o.generate && plan.multiplier == 2;
    const bool cut = restart || o.mode != used.mode || o.quality != used.quality || o.generate != used.generate || o.governor != used.governor ||
                     frames[frame & 1].w != width || frames[frame & 1].h != height;
    if (cut) adg_governor_init(&governor, refresh, generate ? plan.render_fps : refresh, 30, 0.5f, 1);
    used = o; restart = false;

    if (timer_open) { // read the timer of an earlier frame without waiting for the GPU
        GLint ready = 0;
        glGetQueryObjectiv(timer, GL_QUERY_RESULT_AVAILABLE, &ready);
        if (ready) {
            GLuint64 ns = 0;
            glGetQueryObjectui64v(timer, GL_QUERY_RESULT, &ns);
            gpu_ms = static_cast<float>(static_cast<double>(ns) / 1e6);
            timer_open = false;
            if (o.governor) adg_governor_update(&governor, gpu_ms);
        }
    }
    const adg_upscaler upscaler = upscaler_of(o.mode);
    const float ratio = o.mode == Mode::Supersample ? 1 / Supersampling : adg_upscale_ratio(upscaler, o.quality);
    const adg_render_size size = o.mode == Mode::Supersample
        ? adg_supersample_size(static_cast<uint32_t>(width), static_cast<uint32_t>(height), Supersampling, 8192)
        : adg_render_size_for_scale(static_cast<uint32_t>(width), static_cast<uint32_t>(height), (o.governor ? governor.dynres.scale : 1) / ratio);

    const float before = time, step = std::fmin(elapsed, 0.1f);
    time += step;
    elapsed = 0;
    frame++;
    adg_frame f;
    adg_frame_default(&f, size.width, size.height, static_cast<uint32_t>(width), static_cast<uint32_t>(height));
    f.motion_to_uv_y = -1; // OpenGL texture units: Y goes up
    f.near_z = Near; f.far_z = Far; f.vfov_rad = Fov;
    f.frame_ms = step * 1000;
    f.reset = cut;
    const bool temporal = adg_upscaler_is_temporal(upscaler) != 0;
    if (temporal) f.jitter = adg_upscale_jitter(static_cast<uint32_t>(frame), size.width, size.height, static_cast<uint32_t>(width));

    const bool timing = !timer_open;
    if (timing) glBeginQuery(GL_TIME_ELAPSED, timer);
    draw_scene(f, before);
    Target &out = frames[frame & 1];
    target(out, GL_RGBA8, width, height, true);
    const uint32_t w = static_cast<uint32_t>(width), h = static_cast<uint32_t>(height);
    if (temporal) {
        float back[16];
        const bool ok = adg_reprojection(ADG_GFX_OPENGL, view_proj, previous_view_proj, 0, back) != 0;
        const GLuint t = adg_gl_temporal(&gl, &f, ok ? back : nullptr, 0, color.texture, depth.texture, motion.texture);
        if (!t) error = gl.error; else adg_gl_sharpen(&gl, t, w, h, 0.5f, out.fbo, 0, 0);
    } else if (o.mode == Mode::Supersample) {
        adg_gl_downscale(&gl, color.texture, size.width, size.height, size.width, size.height, 1, out.fbo, 0, 0, w, h);
    } else { // the governor can lower the native mode too, and then it needs an upscaler as well
        adg_gl_spatial(&gl, upscaler == ADG_UPSCALER_NONE ? ADG_UPSCALER_SGSR : upscaler, color.texture, size.width, size.height, size.width, size.height, out.fbo, 0, 0, w, h, 0.3f);
    }
    const Target &old = frames[(frame & 1) ^ 1];
    if (generate && !cut && old.w == width && old.h == height && !adg_should_skip_generation(0, 0, step * 1000, 1000 / plan.render_fps)) {
        const GLuint vectors = temporal ? 0 : motion.texture;
        adg_gl_interpolate_begin(&gl, &f, vectors);
        adg_gl_interpolate(&gl, &f, adg_framegen_phase(&plan, 1), old.texture, out.texture, vectors, depth.texture, fbo, 0, 0, w, h);
        pending = true;
        generated++;
    } else show(out, fbo);
    if (timing) { glEndQuery(GL_TIME_ELAPSED); timer_open = true; }

    char text[256];
    std::snprintf(text, sizeof text, "%s\nbest here: %s\n%u x %u -> %d x %d\nx%d, GPU %.1f ms, scale %.2f",
                  reinterpret_cast<const char *>(glGetString(GL_RENDERER)), upscaler_name(adg_pick_upscaler(&device)), size.width, size.height, width, height,
                  generate ? 2 : 1, static_cast<double>(gpu_ms), static_cast<double>(governor.dynres.scale));
    status = text;
}
