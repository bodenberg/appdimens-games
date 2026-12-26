/* Tests for appdimens/graphics.h — device picks, frame generation plan, pacing, governor, jitter and matrices. */
#include <math.h>
#include <stdio.h>
#include "appdimens/graphics.h"

static int fails = 0, checks = 0;
#define NEAR(got, want, tol, what) do { double g_ = (got), w_ = (want); checks++; \
    if (!(fabs(g_ - w_) <= (tol))) { printf("FAIL %s:%d %s: got %.6f want %.6f\n", __FILE__, __LINE__, what, g_, w_); fails++; } } while (0)
#define TRUE_(c, what) do { checks++; if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, what); fails++; } } while (0)

static void mul(const float m[16], const float v[4], float o[4]) { /* column-major */
    for (int r = 0; r < 4; r++) o[r] = m[r] * v[0] + m[4 + r] * v[1] + m[8 + r] * v[2] + m[12 + r] * v[3];
}

static void test_device(void) {
    adg_device d = {ADG_GPU_UNKNOWN, ADG_GFX_VULKAN, 0xFFFFFFFFu, 0xFFFFFFFFu, 1, 0};
    TRUE_(adg_gpu_vendor_from_id(0x5143) == ADG_GPU_QUALCOMM && adg_gpu_vendor_from_id(0x13B5) == ADG_GPU_ARM, "vendor ids");
    TRUE_(adg_gpu_vendor_from_name("Adreno (TM) 840") == ADG_GPU_QUALCOMM, "adreno");
    TRUE_(adg_gpu_vendor_from_name("Mali-G925-Immortalis MC12") == ADG_GPU_ARM, "mali");
    TRUE_(adg_gpu_vendor_from_name("ANGLE (Samsung Xclipse 950) on Vulkan") == ADG_GPU_SAMSUNG, "xclipse");
    TRUE_(adg_gpu_vendor_from_name("AMD Radeon RX 9070 (radeonsi)") == ADG_GPU_AMD, "radeon");
    TRUE_(adg_gpu_vendor_from_name("NVIDIA GeForce RTX 5080/PCIe/SSE2") == ADG_GPU_NVIDIA, "geforce");
    TRUE_(adg_gpu_vendor_from_name("llvmpipe (LLVM 20)") == ADG_GPU_UNKNOWN && adg_gpu_vendor_from_name(0) == ADG_GPU_UNKNOWN, "unknown");
    d.upscalers &= ~(ADG_BIT(ADG_UPSCALER_PSSR) | ADG_BIT(ADG_UPSCALER_TSR));

    d.vendor = ADG_GPU_NVIDIA; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_DLSS && adg_pick_framegen(&d) == ADG_FG_DLSS, "nvidia");
    d.vendor = ADG_GPU_AMD; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_FSR3 && adg_pick_framegen(&d) == ADG_FG_FSR, "amd");
    d.vendor = ADG_GPU_INTEL; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_XESS && adg_pick_framegen(&d) == ADG_FG_FSR, "intel vulkan");
    d.api = ADG_GFX_D3D12; TRUE_(adg_pick_framegen(&d) == ADG_FG_XESS, "intel d3d12");
    d.api = ADG_GFX_METAL; d.vendor = ADG_GPU_APPLE; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_METALFX && adg_pick_framegen(&d) == ADG_FG_METALFX, "apple");

    d.low_power = 1; d.api = ADG_GFX_VULKAN;
    d.vendor = ADG_GPU_QUALCOMM; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_ANF && adg_pick_framegen(&d) == ADG_FG_ANF, "snapdragon vulkan");
    d.vendor = ADG_GPU_ARM; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_NSS && adg_pick_framegen(&d) == ADG_FG_NFRU, "arm vulkan");
    d.api = ADG_GFX_OPENGL_ES;
    TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_ASR && adg_pick_framegen(&d) == ADG_FG_BUILTIN, "arm gles");
    d.vendor = ADG_GPU_QUALCOMM; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_SGSR2, "snapdragon gles");
    d.motion_vectors = 0; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_SGSR && adg_pick_framegen(&d) == ADG_FG_NONE, "no motion vectors");
    d.low_power = 0; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_FSR1, "desktop spatial");
    d.upscalers = 0; TRUE_(adg_pick_upscaler(&d) == ADG_UPSCALER_NONE, "nothing shipped");
    /* No pick may ever name something absent, or impossible for the API. */
    for (int v = 0; v <= ADG_GPU_SAMSUNG + 1; v++) for (int a = 0; a <= ADG_GFX_WEBGPU; a++) for (int m = 0; m < 4; m++) for (unsigned s = 0; s < 64; s++) {
        adg_device x = {(adg_gpu_vendor)v, (adg_graphics_api)a, s * 0x9E3779B1u >> 7, s * 0x85EBCA6Bu >> 11, m & 1, m >> 1};
        const adg_upscaler u = adg_pick_upscaler(&x); const adg_framegen g = adg_pick_framegen(&x);
        if (u != ADG_UPSCALER_NONE && (!(x.upscalers & ADG_BIT(u)) || !adg_upscaler_supports_api(u, x.api) || (adg_upscaler_is_temporal(u) && !x.motion_vectors))) TRUE_(0, "invalid upscaler pick");
        if (g != ADG_FG_NONE && (!(x.framegens & ADG_BIT(g)) || !adg_framegen_supports_api(g, x.api) || !x.motion_vectors)) TRUE_(0, "invalid framegen pick");
    }
}

static void test_pacing(void) {
    adg_framegen_plan p;
    NEAR(adg_paced_fps(120, 47, 30), 40, 1e-3, "120 Hz, 47");
    NEAR(adg_paced_fps(60, 59.9f, 30), 60, 1e-3, "tolerates measuring noise");
    NEAR(adg_paced_fps(60, 45, 30), 30, 1e-3, "60 Hz, 45");
    NEAR(adg_paced_fps(144, 50, 30), 48, 1e-3, "144 Hz, 50");
    NEAR(adg_paced_fps(120, 5, 30), 30, 1e-3, "floor");
    NEAR(adg_paced_fps(0, 50, 30), 50, 1e-3, "unknown refresh");

    p = adg_plan_framegen(60, 120, 2, 0, 0);
    TRUE_(p.multiplier == 2, "60 to 120"); NEAR(p.render_fps, 60, 1e-3, "render"); NEAR(p.display_fps, 120, 1e-3, "display");
    NEAR(p.present_interval_ms, 1000.0 / 120, 1e-3, "interval"); NEAR(p.added_latency_ms, 1000.0 / 120, 1e-3, "latency");
    NEAR(adg_framegen_phase(&p, 1), 0.5, 0, "phase");
    TRUE_(adg_present_time_ns(&p, 1000, 0) == 1000, "anchor");
    NEAR((double)adg_present_time_ns(&p, 0, 2), 1e9 / 60, 100, "the rendered image is one rendered frame later");
    p = adg_plan_framegen(60, 60, 4, 0, 0); TRUE_(p.multiplier == 1 && p.render_fps == 60, "no room on 60 Hz");
    p = adg_plan_framegen(30, 120, 4, 0, 0); TRUE_(p.multiplier == 1, "30 is below the 40 floor");
    p = adg_plan_framegen(30, 120, 4, 30, 0); TRUE_(p.multiplier == 4 && fabsf(p.display_fps - 120) < 0.01f, "30 x4 when allowed");
    p = adg_plan_framegen(50, 120, 2, 0, 0); TRUE_(p.multiplier == 1 || fabsf(fmodf(120.0f / p.display_fps + 0.001f, 1.0f)) < 0.01f, "whole refreshes");
    p = adg_plan_framegen(75, 144, 2, 0, 1); NEAR(p.display_fps, 144, 0.01, "vrr stops at the refresh rate");
    p = adg_plan_framegen(NAN, 120, 2, 0, 0); TRUE_(p.multiplier == 1, "NaN");
    for (int fps = 0; fps <= 260; fps += 7) for (int hz = 48; hz <= 240; hz += 12) for (int m = 1; m <= 6; m++) for (int vrr = 0; vrr < 2; vrr++) {
        const adg_framegen_plan q = adg_plan_framegen((float)fps, (float)hz, m, 0, vrr);
        if (q.multiplier < 1 || q.multiplier > m || q.display_fps > (float)hz * 1.001f) TRUE_(0, "plan out of range");
        if (q.multiplier > 1 && (q.render_fps < 39.9f || q.render_fps > (float)fps * 1.01f)) TRUE_(0, "plan asks for what the game cannot render");
        if (!vrr && q.display_fps > 0) { const float n = (float)hz / q.display_fps; if (fabsf(n - floorf(n + 0.5f)) > 0.01f) TRUE_(0, "uneven refreshes"); }
    }
    TRUE_(adg_should_skip_generation(1, 0, 16, 16) && adg_should_skip_generation(0, 1, 16, 16) && adg_should_skip_generation(0, 0, 60, 16)
          && !adg_should_skip_generation(0, 0, 20, 16), "skip");
}

/* A GPU whose time follows the number of pixels. Returns the scale after `n` frames. */
static float run(adg_governor *g, float full_ms, int n) {
    float s = g->dynres.scale;
    for (int i = 0; i < n; i++) s = adg_governor_update(g, full_ms * s * s);
    return s;
}
static void test_governor(void) {
    adg_governor g; float s, before;
    adg_governor_init(&g, 120, 60, 30, 0.5f, 1.0f);
    NEAR(run(&g, 10, 300), 1, 1e-3, "light load stays at full size"); NEAR(g.fps, 60, 1e-3, "and at the target");
    s = run(&g, 24, 300); TRUE_(s < 0.9f && s > 0.7f && g.fps == 60, "resolution reacts first");
    run(&g, 90, 200); TRUE_(g.fps < 60, "rate falls when the lowest scale is not enough");
    run(&g, 10, 2000); NEAR(g.fps, 60, 1e-3, "and recovers");
    adg_governor_init(&g, 120, 60, 30, 0.5f, 1.0f);
    s = run(&g, 20, 300); adg_governor_thermal(&g, 0.95f); NEAR(g.relief, 0.8, 1e-4, "relief");
    before = s; s = run(&g, 20, 300); TRUE_(s < before, "hot: smaller"); NEAR(g.fps, 60, 1e-3, "hot: same rate");
    adg_governor_thermal(&g, NAN); NEAR(g.thermal, 0.95, 1e-4, "NaN is ignored");
    adg_governor_thermal(&g, 1.1f); run(&g, 20, 500); NEAR(g.fps, 40, 1e-3, "throttling: one step only");
    adg_governor_thermal(&g, 0.5f); run(&g, 20, 1000); NEAR(g.fps, 60, 1e-3, "cool again");
    adg_governor_init(&g, 60, 60, 30, 0.5f, 1.0f); s = run(&g, NAN, 10); NEAR(s, 1, 1e-6, "NaN time");
    { /* a load on the edge must not make the rate go up and down */
        int changes = 0; float last;
        adg_governor_init(&g, 120, 60, 30, 0.5f, 1.0f); run(&g, 70, 600); last = g.fps;
        for (int i = 0; i < 6000; i++) { run(&g, 62.0f + (float)(i % 7), 1); if (g.fps != last) { changes++; last = g.fps; } }
        TRUE_(changes <= 1, "no oscillation");
    }
    { adg_render_size r = adg_supersample_size(1920, 1080, 2, 16384); TRUE_(r.width == 3840 && r.height == 2160, "ssaa 2x");
      r = adg_supersample_size(1920, 1080, 4, 4096); TRUE_(r.width == 4096 && r.height == 2304, "texture limit");
      r = adg_supersample_size(1920, 1080, NAN, 0); TRUE_(r.width == 1920, "ssaa NaN"); }
}

static void test_matrices(void) {
    static const float point[4] = {0.7f, -0.4f, -5.0f, 1.0f}; /* view space, right-handed */
    for (int api = 0; api <= ADG_GFX_WEBGPU; api++) for (int rh = 0; rh < 2; rh++) {
        const adg_graphics_api a = (adg_graphics_api)api;
        float proj[16] = {0}, moved[16], rows[16], pos[4], c0[4], c1[4];
        const float zs = rh ? -1.0f : 1.0f, y = adg_gfx_ndc_y_down(a) ? -1.0f : 1.0f; /* +Y down in Vulkan */
        adg_jitter j = adg_upscale_jitter(3, 1280, 720, 1920);
        proj[0] = 1.0f; proj[5] = 1.7f * y; proj[10] = zs * 1.001f; proj[11] = zs; proj[14] = -0.1f;
        for (int i = 0; i < 16; i++) { moved[i] = proj[i]; rows[i / 4 + (i % 4) * 4] = proj[i]; }
        adg_apply_jitter(a, moved, 0, &j); adg_apply_jitter(a, rows, 1, &j);
        for (int i = 0; i < 16; i++) NEAR(rows[i / 4 + (i % 4) * 4], moved[i], 1e-7, "row major");
        pos[0] = point[0]; pos[1] = point[1]; pos[2] = rh ? point[2] : -point[2]; pos[3] = 1;
        mul(proj, pos, c0); mul(moved, pos, c1);
        /* On screen, +X right and +Y down, every image moves by exactly (px, py) render pixels. */
        NEAR((c1[0] / c1[3] - c0[0] / c0[3]) * 640, j.px, 1e-3, "jitter x");
        NEAR((c1[1] / c1[3] - c0[1] / c0[3]) * -y * 360, j.py, 1e-3, "jitter y");
    }
    {
        float m[16] = {2, 0, 0, 0, 0, 0, 3, 0, 0, 1, 0, 0, 4, 5, 6, 1}, inv[16], id[16], zero[16] = {0};
        TRUE_(adg_mat4_inverse(m, inv), "invertible, needs a pivot"); adg__mul4(id, m, inv);
        for (int i = 0; i < 16; i++) NEAR(id[i], i % 5 == 0, 1e-6, "identity");
        inv[0] = 7; TRUE_(!adg_mat4_inverse(zero, inv) && inv[0] == 7, "singular");
    }
    for (int api = 0; api <= ADG_GFX_WEBGPU; api++) for (int flip = 0; flip < 2; flip++) {
        /* A camera that moves: a world point must land where the previous frame drew it. */
        const adg_graphics_api a = (adg_graphics_api)api;
        const float down = (adg_gfx_ndc_y_down(a) && !flip) ? -1.0f : 1.0f; /* the projection of a y-down NDC */
        float proj[16] = {0}, now[16], old[16], view0[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, view1[16], re[16];
        const float n = 0.1f, f = 100.0f, ca = 0.9950042f, sa = 0.0998334f;
        const float world[4] = {0.6f, 0.3f, -6.0f, 1.0f};
        float c[4], p[4], in[4], out[4], u, v, pu, pv;
        const int bottom = adg_gfx_origin_bottom_left(a);
        proj[0] = 1.0f; proj[5] = 1.7f * down; proj[11] = -1.0f;
        if (adg_gfx_depth_minus_one(a)) { proj[10] = -(f + n) / (f - n); proj[14] = -2 * f * n / (f - n); }
        else { proj[10] = -f / (f - n); proj[14] = -f * n / (f - n); }
        for (int i = 0; i < 16; i++) view1[i] = view0[i];
        view1[0] = ca; view1[2] = -sa; view1[8] = sa; view1[10] = ca; view1[12] = 0.2f; view1[13] = -0.1f; view1[14] = 0.3f;
        adg__mul4(now, proj, view1); adg__mul4(old, proj, view0);
        TRUE_(adg_reprojection(a, now, old, flip, re), "reprojection");
        mul(now, world, c); mul(old, world, p);
        u = c[0] / c[3] * 0.5f + 0.5f; pu = p[0] / p[3] * 0.5f + 0.5f;
        v = c[1] / c[3] * ((bottom || down < 0) ? 0.5f : -0.5f) + 0.5f; pv = p[1] / p[3] * ((bottom || down < 0) ? 0.5f : -0.5f) + 0.5f;
        in[0] = u; in[1] = v; in[2] = adg_gfx_depth_minus_one(a) ? c[2] / c[3] * 0.5f + 0.5f : c[2] / c[3]; in[3] = 1;
        mul(re, in, out);
        NEAR(out[0] / out[3], pu, 2e-4, "previous u"); NEAR(out[1] / out[3], pv, 2e-4, "previous v");
    }
}

static void test_upscalers(void) {
    for (int u = 0; u < ADG_UPSCALER_COUNT; u++) for (int q = 0; q < ADG_Q_COUNT; q++) {
        const float r = adg_upscale_ratio((adg_upscaler)u, (adg_upscale_quality)q);
        TRUE_(r >= 1.0f && r <= 3.0f, "ratio");
    }
    NEAR(adg_upscale_ratio(ADG_UPSCALER_ANF, ADG_Q_QUALITY), 2, 0, "ANF is 2x only");
    NEAR(adg_upscale_mip_bias(ADG_UPSCALER_SGSR2, 960, 1920), -2, 1e-5, "temporal bias");
    NEAR(adg_upscale_mip_bias(ADG_UPSCALER_XESS, 960, 1920), -1, 1e-5, "xess bias");
}

int main(void) {
    test_device(); test_pacing(); test_governor(); test_matrices(); test_upscalers();
    printf("graphics: %d checks, %d failures\n", checks, fails);
    return fails != 0;
}
