/* Renders a moving scene in a software OpenGL ES context and measures every shader against the exact image. Needs EGL (Mesa). */
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl32.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "appdimens/gl_frame.h"

static int fails = 0, checks = 0;
#define TRUE_(c, ...) do { checks++; if (!(c)) { printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); puts(""); fails++; } } while (0)

enum { W = 640, H = 360 };

/* A textured floor plane that scrolls, a textured disc and a thin fast bar in front of it. Everything is a function of the
 * position, so any resolution, sub-pixel offset and moment can be drawn. Writes colour, motion (texture units, current to
 * previous) and depth. uCam moves the whole scene like a camera pan. */
static const char *scene_fs =
    "#version 300 es\nprecision highp float;\nin vec2 vUV;\n"
    "layout(location=0) out vec4 oColor;\nlayout(location=1) out vec4 oMotion;\n"
    "uniform vec4 uJitter; uniform vec4 uTime; /* now, previous, speed, reverse */\n"
    "float grid(vec2 p) { vec2 g = abs(fract(p) - 0.5); return step(0.42, max(g.x, g.y)); }\n"
    "vec2 pan(float t) { return vec2(0.020, 0.008) * t * uTime.z; }\n"
    "vec2 disc(float t) { return vec2(0.40 + 0.045 * t * uTime.z, 0.55 - 0.02 * t * uTime.z); }\n"
    "vec2 bar(float t) { return vec2(0.70 - 0.05 * t * uTime.z, 0.30); }\n"
    "void main() {\n"
    "  vec2 uv = vUV - uJitter.xy; float a = 16.0 / 9.0;\n"
    "  vec2 q = uv - pan(uTime.x); vec2 s = q * vec2(a, 1.0);\n"
    "  vec3 c = mix(vec3(0.25, 0.35, 0.45), vec3(0.75, 0.7, 0.55), 0.5 + 0.5 * sin(s.x * 90.0 + 20.0 * s.y));\n"
    "  c = mix(c, vec3(0.1, 0.12, 0.15), grid(s * 9.0)); vec2 m = pan(uTime.y) - pan(uTime.x); float z = 0.9;\n"
    "  vec2 d = (uv - disc(uTime.x)) * vec2(a, 1.0);\n"
    "  if (dot(d, d) < 0.02) { c = mix(vec3(0.85, 0.3, 0.2), vec3(0.95, 0.8, 0.3), grid(d * 22.0)); m = disc(uTime.y) - disc(uTime.x); z = 0.5; }\n"
    "  vec2 b = uv - bar(uTime.x);\n"
    "  if (abs(b.x) < 0.008 && abs(b.y) < 0.16) { c = vec3(0.2, 0.9, 0.5); m = bar(uTime.y) - bar(uTime.x); z = 0.3; }\n"
    "  oColor = vec4(c, 1.0); oMotion = vec4(m, 0.0, 0.0); gl_FragDepth = uTime.w > 0.5 ? 1.0 - z : z;\n"
    "}\n";
static GLuint scene;

typedef struct image { GLuint fbo, color, motion, depth; uint32_t w, h; } image;

static GLuint texture(GLenum f, uint32_t w, uint32_t h) {
    GLuint t;
    glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexStorage2D(GL_TEXTURE_2D, 1, f, (GLsizei)w, (GLsizei)h);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    return t;
}
static image image_make(uint32_t w, uint32_t h, int scene_buffers) {
    static const GLenum both[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    image i = {0};
    i.w = w; i.h = h; i.color = texture(GL_RGBA8, w, h);
    glGenFramebuffers(1, &i.fbo); glBindFramebuffer(GL_FRAMEBUFFER, i.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, i.color, 0);
    if (scene_buffers) {
        i.motion = texture(GL_RG16F, w, h); i.depth = texture(GL_DEPTH_COMPONENT32F, w, h);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, i.motion, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, i.depth, 0);
        glDrawBuffers(2, both);
    }
    TRUE_(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE, "framebuffer");
    return i;
}
static void image_free(image *i) {
    glDeleteFramebuffers(1, &i->fbo); glDeleteTextures(1, &i->color); glDeleteTextures(1, &i->motion); glDeleteTextures(1, &i->depth);
}

static GLuint empty_vao;
/* Draws into the w × h area at the origin; the rest of the texture is magenta so that reads outside the area show up. */
static void draw_scene(const image *t, uint32_t w, uint32_t h, float now, float before, float speed, int reverse, const adg_jitter *j) {
    const float magenta[4] = {1, 0, 1, 1};
    glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
    glClearBufferfv(GL_COLOR, 0, magenta);
    glViewport(0, 0, (GLsizei)w, (GLsizei)h);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_ALWAYS); glDepthMask(GL_TRUE);
    glUseProgram(scene);
    glUniform4f(glGetUniformLocation(scene, "uJitter"), j ? j->clip_x * 0.5f : 0, j ? j->clip_y * 0.5f : 0, 0, 0);
    glUniform4f(glGetUniformLocation(scene, "uTime"), now, before, speed, (float)reverse);
    glBindVertexArray(empty_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDisable(GL_DEPTH_TEST);
}

static uint8_t *pixels(GLuint fbo, uint32_t w, uint32_t h) {
    uint8_t *p = (uint8_t *)malloc((size_t)w * h * 4);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
    glReadPixels(0, 0, (GLsizei)w, (GLsizei)h, GL_RGBA, GL_UNSIGNED_BYTE, p);
    return p;
}
/* The exact image: 36 samples per pixel. */
static uint8_t *truth(float now, float speed) {
    enum { K = 6 };
    image big = image_make(W * K, H * K, 1);
    uint8_t *b, *out = (uint8_t *)malloc(W * H * 4);
    draw_scene(&big, W * K, H * K, now, now, speed, 0, NULL);
    b = pixels(big.fbo, W * K, H * K);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int c = 0; c < 4; c++) {
        int s = 0;
        for (int j = 0; j < K; j++) for (int i = 0; i < K; i++) s += b[((y * K + j) * W * K + x * K + i) * 4 + c];
        out[(y * W + x) * 4 + c] = (uint8_t)((s + K * K / 2) / (K * K));
    }
    free(b); image_free(&big);
    return out;
}
static double psnr(const uint8_t *a, const uint8_t *b, size_t n) {
    double e = 0;
    for (size_t i = 0; i < n; i++) if (i % 4 != 3) { const double d = (double)a[i] - b[i]; e += d * d; }
    e /= (double)n * 0.75;
    return e > 0 ? 10 * log10(255 * 255 / e) : 99;
}
static double score(GLuint fbo, const uint8_t *ref) {
    uint8_t *p = pixels(fbo, W, H);
    const double r = psnr(p, ref, W * H * 4);
    free(p);
    return r;
}
static void dump(const char *name, GLuint fbo) {
    const char *dir = getenv("ADG_DUMP");
    char path[512];
    FILE *f;
    uint8_t *p;
    if (!dir) return;
    snprintf(path, sizeof path, "%s/%s.ppm", dir, name);
    f = fopen(path, "wb");
    if (!f) return;
    p = pixels(fbo, W, H);
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(p + (y * W + x) * 4, 1, 3, f);
    fclose(f); free(p);
}
static void bilinear(const image *src, uint32_t rw, uint32_t rh, const image *dst) {
    glBindFramebuffer(GL_READ_FRAMEBUFFER, src->fbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst->fbo);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glBlitFramebuffer(0, 0, (GLint)rw, (GLint)rh, 0, 0, (GLint)dst->w, (GLint)dst->h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
}

static void test_spatial(adg_gl *g) {
    const uint32_t rw = 427, rh = 240;
    image big = image_make(rw * 4, rh * 4, 1), exact = image_make(rw, rh, 0), low = image_make(512, 300, 0), out = image_make(W, H, 0);
    uint8_t *ref = truth(0.37f, 1);
    const float magenta[4] = {1, 0, 1, 1};
    double base, fsr, sgsr, sharp;
    /* anti-aliased input, made by the downscaler itself */
    draw_scene(&big, big.w, big.h, 0.37f, 0, 1, 0, NULL);
    glBindFramebuffer(GL_FRAMEBUFFER, low.fbo); glClearBufferfv(GL_COLOR, 0, magenta);
    adg_gl_downscale(g, big.color, big.w, big.h, big.w, big.h, 0, low.fbo, 0, 0, rw, rh);
    adg_gl_downscale(g, big.color, big.w, big.h, big.w, big.h, 0, exact.fbo, 0, 0, rw, rh);
    bilinear(&exact, rw, rh, &out); base = score(out.fbo, ref); dump("bilinear", out.fbo);
    TRUE_(adg_gl_spatial(g, ADG_UPSCALER_FSR1, low.color, rw, rh, low.w, low.h, out.fbo, 0, 0, W, H, 0), "%s", g->error);
    fsr = score(out.fbo, ref); dump("fsr1", out.fbo);
    TRUE_(adg_gl_spatial(g, ADG_UPSCALER_FSR1, low.color, rw, rh, low.w, low.h, out.fbo, 0, 0, W, H, 0.8f), "%s", g->error);
    sharp = score(out.fbo, ref); dump("fsr1_sharp", out.fbo);
    TRUE_(adg_gl_spatial(g, ADG_UPSCALER_SGSR, low.color, rw, rh, low.w, low.h, out.fbo, 0, 0, W, H, 0), "%s", g->error);
    sgsr = score(out.fbo, ref); dump("sgsr1", out.fbo);
    printf("spatial 1.5x: bilinear %.2f dB, FSR 1 %.2f, FSR 1 + sharpening %.2f, SGSR 1 %.2f\n", base, fsr, sharp, sgsr);
    TRUE_(fsr > base + 0.5, "FSR 1 beats bilinear"); TRUE_(sharp > base + 0.5, "FSR 1 with RCAS beats bilinear");
    TRUE_(sgsr > base + 0.5, "SGSR 1 beats bilinear");
    free(ref); image_free(&big); image_free(&exact); image_free(&low); image_free(&out);
}

static void test_downscale(adg_gl *g) {
    const uint32_t k[3][2] = {{W * 2, H * 2}, {W * 3 / 2, H * 3 / 2}, {W * 4, H * 4}};
    uint8_t *ref = truth(0.37f, 1);
    for (int i = 0; i < 3; i++) {
        image big = image_make(k[i][0], k[i][1], 1), out = image_make(W, H, 0);
        double base, ours;
        draw_scene(&big, big.w, big.h, 0.37f, 0, 1, 0, NULL);
        bilinear(&big, big.w, big.h, &out); base = score(out.fbo, ref);
        adg_gl_downscale(g, big.color, big.w, big.h, big.w, big.h, 0, out.fbo, 0, 0, W, H);
        ours = score(out.fbo, ref);
        printf("downscale %.1fx: blit %.2f dB, AppDimens %.2f\n", (double)k[i][0] / W, base, ours);
        TRUE_(ours > 28, "downscale quality"); if (i == 2) TRUE_(ours > base + 3, "4x beats a blit");
        image_free(&big); image_free(&out);
    }
    free(ref);
}

/* 40 frames of temporal upscaling 2x; returns the quality of the last one. */
static double temporal(adg_gl *g, float speed, int jitter_sign, int reverse, int use_matrix, int dynamic, const char *name) {
    uint32_t rw = W / 2, rh = H / 2;
    image low = image_make(rw + 20, rh + 12, 1), out = image_make(W, H, 0);
    uint8_t *ref;
    double s;
    GLuint t = 0;
    adg_frame f;
    adg_frame_default(&f, rw, rh, W, H);
    f.motion_to_uv_y = -1; /* the test writes OpenGL texture units */
    f.reverse_z = reverse;
    adg_gl_shutdown(g); adg_gl_init(g, "#version 300 es\n");
    for (uint32_t i = 0; i < 40; i++) {
        adg_jitter j;
        if (dynamic) { rw = W / 2 - (i % 4) * 4; rh = H / 2 - (i % 4) * 2; f.render_w = rw; f.render_h = rh; } /* a governor at work */
        j = adg_upscale_jitter(i, rw, rh, W);
        float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
        const float now = (float)i / 8;
        draw_scene(&low, rw, rh, now, i ? now - 0.125f : now, speed, reverse, &j);
        f.jitter = j; f.frame_id = i;
        f.jitter.px *= (float)jitter_sign; f.jitter.py *= (float)jitter_sign;
        if (use_matrix) { /* only valid for a still scene here: identity reprojection and "no vector" everywhere */
            const float none[4] = {65504, 65504, 0, 0};
            glBindFramebuffer(GL_FRAMEBUFFER, low.fbo); glClearBufferfv(GL_COLOR, 1, none);
        }
        t = adg_gl_temporal(g, &f, use_matrix ? m : NULL, 0, low.color, low.depth, low.motion);
        TRUE_(t != 0, "%s", g->error);
        if (!t) break;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, out.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
    ref = truth(39.0f / 8, speed);
    s = score(out.fbo, ref);
    if (name) dump(name, out.fbo);
    free(ref); image_free(&low); image_free(&out);
    return s;
}

static void test_temporal(adg_gl *g) {
    const uint32_t rw = W / 2, rh = H / 2;
    image low = image_make(rw, rh, 1), out = image_make(W, H, 0);
    uint8_t *ref = truth(39.0f / 8, 1), *ref0 = truth(39.0f / 8, 0);
    double base, base0, still, moving, wrong, reverse, matrix, dynamic;
    draw_scene(&low, rw, rh, 39.0f / 8, 0, 1, 0, NULL); bilinear(&low, rw, rh, &out); base = score(out.fbo, ref); dump("temporal_base", out.fbo);
    draw_scene(&low, rw, rh, 39.0f / 8, 0, 0, 0, NULL); bilinear(&low, rw, rh, &out); base0 = score(out.fbo, ref0);
    still = temporal(g, 0, 1, 0, 0, 0, "temporal_still");
    moving = temporal(g, 1, 1, 0, 0, 0, "temporal_moving");
    wrong = temporal(g, 0, -1, 0, 0, 0, NULL);
    reverse = temporal(g, 1, 1, 1, 0, 0, NULL);
    matrix = temporal(g, 0, 1, 0, 1, 0, NULL);
    dynamic = temporal(g, 1, 1, 0, 0, 1, NULL);
    printf("temporal 2x: still: bilinear %.2f dB, SGSR 2 %.2f; moving: bilinear %.2f, SGSR 2 %.2f\n", base0, still, base, moving);
    printf("temporal 2x: jitter with the wrong sign %.2f, reversed depth %.2f, camera matrix %.2f, dynamic resolution %.2f\n", wrong, reverse, matrix, dynamic);
    /* the last frame is 4 % smaller, which alone costs 0.6 dB */
    TRUE_(dynamic > moving - 1.0, "changing the render size keeps the detail");
    TRUE_(still > base0 + 3, "still scene gains detail"); TRUE_(moving > base + 1.5, "moving scene gains detail");
    TRUE_(still > wrong + 1, "jitter sign matters and is right");
    TRUE_(fabs(reverse - moving) < 0.3, "reversed depth gives the same image"); TRUE_(fabs(matrix - still) < 0.1, "camera matrix = motion vectors");
    free(ref); free(ref0); image_free(&low); image_free(&out);
}

static void test_interpolation(adg_gl *g) {
    const float phases[3] = {0.25f, 0.5f, 0.75f};
    for (int render = 0; render < 2; render++) {
        const uint32_t rw = render ? W / 2 : W, rh = render ? H / 2 : H;
        image a = image_make(W * 4, H * 4, 1), pa = image_make(W, H, 0), pb = image_make(W, H, 0), low = image_make(rw, rh, 1), out = image_make(W, H, 0);
        adg_frame f;
        adg_frame_default(&f, rw, rh, W, H);
        f.motion_to_uv_y = -1;
        draw_scene(&a, a.w, a.h, 0, 0, 1, 0, NULL); adg_gl_downscale(g, a.color, a.w, a.h, a.w, a.h, 0, pa.fbo, 0, 0, W, H);
        draw_scene(&a, a.w, a.h, 1, 0, 1, 0, NULL); adg_gl_downscale(g, a.color, a.w, a.h, a.w, a.h, 0, pb.fbo, 0, 0, W, H);
        draw_scene(&low, rw, rh, 1, 0, 1, 0, NULL);
        dump("frame0", pa.fbo); dump("frame1", pb.fbo);
        TRUE_(adg_gl_interpolate_begin(g, &f, low.motion), "%s", g->error);
        for (int i = 0; i < 3; i++) {
            uint8_t *ref = truth(phases[i], 1), *x = pixels(pa.fbo, W, H), *y = pixels(pb.fbo, W, H);
            double hold = psnr(phases[i] < 0.5f ? x : y, ref, W * H * 4), blend, ours;
            for (int k = 0; k < W * H * 4; k++) x[k] = (uint8_t)(x[k] * (1 - phases[i]) + y[k] * phases[i] + 0.5f);
            blend = psnr(x, ref, W * H * 4);
            adg_gl_interpolate(g, &f, phases[i], pa.color, pb.color, low.motion, low.depth, out.fbo, 0, 0, W, H);
            ours = score(out.fbo, ref);
            if (i == 1) dump(render ? "interpolated_half" : "interpolated", out.fbo);
            printf("interpolation at %.2f, motion %ux%u: repeated frame %.2f dB, blend %.2f, AppDimens %.2f\n", (double)phases[i], rw, rh, hold, blend, ours);
            TRUE_(ours > blend + 6 && ours > hold + 6, "interpolation beats repeating and blending");
            free(ref); free(x); free(y);
        }
        /* the ends of the interval give the rendered frames back */
        {
            uint8_t *y = pixels(pb.fbo, W, H), *x = pixels(pa.fbo, W, H);
            adg_gl_interpolate(g, &f, 1.0f, pa.color, pb.color, low.motion, low.depth, out.fbo, 0, 0, W, H);
            TRUE_(score(out.fbo, y) > 45, "phase 1 = current frame: %.2f", score(out.fbo, y));
            adg_gl_interpolate(g, &f, 0.0f, pa.color, pb.color, low.motion, low.depth, out.fbo, 0, 0, W, H);
            printf("interpolation at 0.00 against the previous frame: %.2f dB\n", score(out.fbo, x));
            free(x); free(y);
        }
        image_free(&a); image_free(&pa); image_free(&pb); image_free(&low); image_free(&out);
    }
}

int main(void) {
    static const EGLint cfg[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE};
    static const EGLint ctx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 1, EGL_NONE};
    PFNEGLGETPLATFORMDISPLAYEXTPROC get = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
    EGLDisplay d = get ? get(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL) : eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLConfig c;
    EGLint n = 0;
    EGLContext x;
    adg_gl g;
    GLuint vs, fs;
    if (!eglInitialize(d, NULL, NULL) || !eglBindAPI(EGL_OPENGL_ES_API) || !eglChooseConfig(d, cfg, &c, 1, &n) || n < 1) { puts("no EGL"); return 1; }
    x = eglCreateContext(d, c, EGL_NO_CONTEXT, ctx);
    if (!eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, x)) { puts("no context"); return 1; }
    printf("%s, %s\n", (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION));

    TRUE_(!adg_gl_init(&g, "#version 100\n") && g.error[0], "an error is reported, not ignored");
    TRUE_(adg_gl_init(&g, "#version 300 es\n"), "%s", g.error);
    glGenVertexArrays(1, &empty_vao);
    scene = glCreateProgram();
    vs = adg__gl_compile(&g, GL_VERTEX_SHADER, "#version 300 es\n", adg_glsl_fullscreen);
    fs = adg__gl_compile(&g, GL_FRAGMENT_SHADER, "", scene_fs);
    if (!vs || !fs) { puts(g.error); return 1; }
    glAttachShader(scene, vs); glAttachShader(scene, fs); glLinkProgram(scene);

    test_spatial(&g);
    test_downscale(&g);
    test_interpolation(&g);
    test_temporal(&g);
    adg_gl_shutdown(&g);
    TRUE_(adg_gl_init(&g, "#version 310 es\n#define ADG_GATHER 1\n"), "%s", g.error);
    puts("with textureGather:"); test_spatial(&g);
    TRUE_(glGetError() == GL_NO_ERROR, "no OpenGL error");
    adg_gl_shutdown(&g);
    printf("gl_frame: %d checks, %d failures\n", checks, fails);
    return fails != 0;
}
