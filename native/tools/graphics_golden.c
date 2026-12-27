/* Prints native/tests/graphics-golden.json: results of graphics.h that the C#, GDScript and Kotlin ports must reproduce.
 * cc -std=c99 -Inative/include native/tools/graphics_golden.c -o gg -lm && ./gg > native/tests/graphics-golden.json */
#include <stdio.h>
#include "appdimens/graphics.h"

static int first = 1;
static void open_(const char *name) { printf("%s\n\"%s\": [", first ? "" : ",", name); first = 1; }
static void close_(void) { printf("\n]"); first = 0; }
static void row(const double *v, int n) {
    printf("%s\n[", first ? "" : ","); first = 0;
    for (int i = 0; i < n; i++) printf("%s%.9g", i ? "," : "", v[i]);
    printf("]");
}

int main(void) {
    double v[64];
    static const char *const names[] = {"Adreno (TM) 840", "Mali-G925-Immortalis MC12", "ANGLE (Samsung Xclipse 950) on Vulkan", "PowerVR D-Series DXT-48-1536",
        "Apple A19 GPU", "NVIDIA GeForce RTX 5080/PCIe/SSE2", "AMD Radeon RX 9070 (radeonsi)", "Mesa Intel(R) Arc(tm) A770", "llvmpipe (LLVM 20)", ""};
    printf("{\"source\": \"native/tools/graphics_golden.c\"");
    first = 0;
    printf(",\n\"vendors\": [");
    for (int i = 0; i < 10; i++) printf("%s\n[\"%s\",%d]", i ? "," : "", names[i], (int)adg_gpu_vendor_from_name(names[i]));
    printf("\n]");
    open_("ratio"); /* upscaler, quality, ratio, mip bias at 1920 */
    for (int u = 0; u < ADG_UPSCALER_COUNT; u++) for (int q = 0; q < ADG_Q_COUNT; q++) {
        const adg_render_size s = adg_upscale_render_size((adg_upscaler)u, (adg_upscale_quality)q, 1920, 1080);
        v[0] = u; v[1] = q; v[2] = (double)adg_upscale_ratio((adg_upscaler)u, (adg_upscale_quality)q); v[3] = (double)adg_upscale_mip_bias((adg_upscaler)u, s.width, 1920);
        row(v, 4);
    }
    close_();
    open_("pick"); /* vendor, api, upscalers, framegens, motion vectors, low power → upscaler, frame generator */
    for (unsigned i = 0; i < 160; i++) {
        const unsigned h = (i + 1u) * 2654435761u;
        adg_device d;
        d.vendor = (adg_gpu_vendor)(i % 9); d.api = (adg_graphics_api)((h >> 5) % 8u); d.motion_vectors = (h >> 9) % 4u != 0; d.low_power = (int)((h >> 12) & 1u);
        d.upscalers = i % 3u ? (h >> 13) & 0x3FFFu : 0x3FFFu; d.framegens = i % 5u ? (h >> 17) & 0xFFu : 0xFFu;
        v[0] = d.vendor; v[1] = d.api; v[2] = d.upscalers; v[3] = d.framegens; v[4] = d.motion_vectors; v[5] = d.low_power;
        v[6] = adg_pick_upscaler(&d); v[7] = adg_pick_framegen(&d);
        row(v, 8);
    }
    close_();
    open_("plan"); /* fps, refresh, max multiplier, min base, vrr → multiplier, render, display, interval, latency */
    {
        static const float fps[] = {0, 24, 33, 45, 58.5f, 60, 75, 118, 200}, hz[] = {60, 90, 120, 144, 165};
        for (int a = 0; a < 9; a++) for (int b = 0; b < 5; b++) for (int m = 2; m <= 4; m++) for (int vrr = 0; vrr < 2; vrr++) {
            const float lowest = m == 3 ? 30.0f : 0.0f;
            const adg_framegen_plan p = adg_plan_framegen(fps[a], hz[b], m, lowest, vrr);
            v[0] = (double)fps[a]; v[1] = (double)hz[b]; v[2] = m; v[3] = (double)lowest; v[4] = vrr;
            v[5] = p.multiplier; v[6] = (double)p.render_fps; v[7] = (double)p.display_fps; v[8] = (double)p.present_interval_ms; v[9] = (double)p.added_latency_ms;
            row(v, 10);
        }
    }
    close_();
    open_("jitter"); /* frame, render w, render h, display w, api, right-handed → px, py, clip x, clip y, 16 of the jittered projection */
    for (int i = 0; i < 24; i++) {
        const adg_graphics_api api = (adg_graphics_api)(i % 8);
        const adg_jitter j = adg_upscale_jitter((uint32_t)(i * 7), 1280, 720, i % 2 ? 1920 : 2560);
        const float zs = i % 3 ? -1.0f : 1.0f;
        float m[16] = {0};
        m[0] = 1.0f; m[5] = 1.75f; m[10] = zs; m[11] = zs; m[14] = -0.25f;
        adg_apply_jitter(api, m, 0, &j);
        v[0] = i * 7; v[1] = 1280; v[2] = 720; v[3] = i % 2 ? 1920 : 2560; v[4] = api; v[5] = i % 3 ? 1 : 0;
        v[6] = (double)j.px; v[7] = (double)j.py; v[8] = (double)j.clip_x; v[9] = (double)j.clip_y;
        for (int k = 0; k < 16; k++) v[10 + k] = (double)m[k];
        row(v, 26);
    }
    close_();
    open_("supersample"); /* w, h, factor, max texture → w, h */
    for (int i = 0; i < 12; i++) {
        const float f = 0.5f + (float)i * 0.4f; const uint32_t max = i % 2 ? 4096 : 0;
        const adg_render_size r = adg_supersample_size(2340, 1080, f, max);
        v[0] = 2340; v[1] = 1080; v[2] = (double)f; v[3] = max; v[4] = r.width; v[5] = r.height;
        row(v, 6);
    }
    close_();
    open_("governor"); /* 120 Hz, target 60, minimum 30, scale 0.5 … 1. Repeat, full-size ms, headroom (-1: none) → scale, fps */
    {
        static const float step[][3] = {{120, 10, -1}, {200, 24, 0.5f}, {300, 90, -1}, {900, 12, 0.6f}, {200, 20, 0.95f}, {200, 20, 1.2f}, {900, 14, 0.3f}, {60, 40, 0.88f}};
        adg_governor g; float s = 1.0f;
        adg_governor_init(&g, 120, 60, 30, 0.5f, 1.0f);
        for (int i = 0; i < 8; i++) {
            if (step[i][2] >= 0.0f) adg_governor_thermal(&g, step[i][2]);
            for (int k = 0; k < (int)step[i][0]; k++) s = adg_governor_update(&g, step[i][1] * s * s);
            v[0] = (double)step[i][0]; v[1] = (double)step[i][1]; v[2] = (double)step[i][2]; v[3] = (double)s; v[4] = (double)g.fps;
            row(v, 5);
        }
    }
    close_();
    open_("params"); /* api, with reprojection, still, phase → 32 temporal, 8 interpolate, 32 of motion tiles are its first 4 */
    for (int i = 0; i < 16; i++) {
        const adg_graphics_api api = (adg_graphics_api)(i % 8);
        float cur[16] = {1, 0, 0, 0, 0, 1.75f, 0, 0, 0, 0, -1.002f, -1, 0, 0, -0.2f, 0}, prev[16], re[16];
        adg_frame f; adg_shader_params p;
        for (int k = 0; k < 16; k++) prev[k] = cur[k];
        prev[12] = 0.05f; prev[8] = 0.01f;
        adg_frame_default(&f, 854, 480, i % 2 ? 1280 : 2400, i % 2 ? 720 : 1080);
        f.jitter = adg_upscale_jitter((uint32_t)i, f.render_w, f.render_h, f.display_w);
        f.motion_to_uv_x = 0.5f; f.motion_to_uv_y = -0.5f; f.reverse_z = i / 8; f.reset = i == 3;
        adg_reprojection(api, cur, prev, i / 8, re);
        adg_params_temporal(&p, &f, api, i % 3 ? re : 0, i % 4 == 0);
        v[0] = api; v[1] = i % 3 != 0; v[2] = i % 4 == 0; v[3] = (double)(i % 4) / 4.0; v[4] = i; v[5] = f.display_w; v[6] = f.display_h;
        for (int k = 0; k < 32; k++) v[7 + k] = (double)p.v[k / 4][k % 4];
        adg_params_interpolate(&p, &f, api, (float)(i % 4) / 4.0f);
        for (int k = 0; k < 8; k++) v[39 + k] = (double)p.v[k / 4][k % 4];
        row(v, 47);
    }
    close_();
    printf("\n}\n");
    return 0;
}
