/*
 * AppDimens Games — frame quality layer (C99, header-only, C++ compatible).
 * Version 3.3.0 · Apache-2.0 · https://github.com/bodenberg/appdimens-games
 *
 * Decides how a frame is rendered, upscaled, generated and paced on the device it runs on:
 *
 *   - Which upscaler and which frame generator to use, among those the game ships
 *   - Frame generation: when it helps, how many frames, when to present them, added latency
 *   - Frame rate that divides the display refresh rate evenly (no judder)
 *   - Thermal headroom (Android ADPF) and dynamic resolution in one governor
 *   - Supersampling / downscaling sizes
 *   - Parameters of the shaders in native/shaders (FSR 1, SGSR 1, SGSR 2, downscale, frame interpolation)
 *
 * No vendor SDK is included or needed. The game links the ones it wants and reports them in `available`;
 * appdimens/adapters/ copies an adg_frame into each vendor's own structures.
 */
#ifndef APPDIMENS_GRAPHICS_H
#define APPDIMENS_GRAPHICS_H

#include "games.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ════════════════════════════════════════════════════════════════════════════════
 * 1. Device
 * ════════════════════════════════════════════════════════════════════════════════ */
typedef enum adg_gpu_vendor {
    ADG_GPU_UNKNOWN = 0, ADG_GPU_AMD, ADG_GPU_NVIDIA, ADG_GPU_INTEL, ADG_GPU_QUALCOMM, ADG_GPU_ARM,
    ADG_GPU_APPLE, ADG_GPU_IMAGINATION, ADG_GPU_SAMSUNG
} adg_gpu_vendor;

/** From VkPhysicalDeviceProperties::vendorID or DXGI_ADAPTER_DESC::VendorId. */
AD_FN adg_gpu_vendor adg_gpu_vendor_from_id(uint32_t vendor_id) {
    switch (vendor_id) {
    case 0x1002: case 0x1022: return ADG_GPU_AMD;
    case 0x10DE: return ADG_GPU_NVIDIA;
    case 0x8086: return ADG_GPU_INTEL;
    case 0x5143: case 0x4D4F4351: return ADG_GPU_QUALCOMM; /* the second is the ACPI id used by DXGI on Windows on Arm */
    case 0x13B5: return ADG_GPU_ARM;
    case 0x106B: return ADG_GPU_APPLE;
    case 0x1010: return ADG_GPU_IMAGINATION;
    case 0x144D: return ADG_GPU_SAMSUNG;
    default: return ADG_GPU_UNKNOWN;
    }
}

AD_FN int adg__contains(const char *text, const char *lower_word) {
    for (; *text; text++) {
        const char *a = text, *b = lower_word;
        while (*b && ((*a >= 'A' && *a <= 'Z') ? *a + 32 : *a) == *b) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}

/** From glGetString(GL_RENDERER) / GL_VENDOR (OpenGL, OpenGL ES, WebGL). */
AD_FN adg_gpu_vendor adg_gpu_vendor_from_name(const char *name) {
    if (!name) return ADG_GPU_UNKNOWN;
    if (adg__contains(name, "adreno") || adg__contains(name, "qualcomm")) return ADG_GPU_QUALCOMM;
    if (adg__contains(name, "xclipse") || adg__contains(name, "samsung")) return ADG_GPU_SAMSUNG;
    if (adg__contains(name, "mali") || adg__contains(name, "immortalis")) return ADG_GPU_ARM;
    if (adg__contains(name, "powervr") || adg__contains(name, "imagination")) return ADG_GPU_IMAGINATION;
    if (adg__contains(name, "nvidia") || adg__contains(name, "geforce") || adg__contains(name, "tegra")) return ADG_GPU_NVIDIA;
    if (adg__contains(name, "intel")) return ADG_GPU_INTEL;
    if (adg__contains(name, "radeon") || adg__contains(name, "amd ")) return ADG_GPU_AMD;
    if (adg__contains(name, "apple")) return ADG_GPU_APPLE;
    return ADG_GPU_UNKNOWN;
}

typedef enum adg_framegen {
    ADG_FG_NONE = 0,
    ADG_FG_FSR,          /* AMD FSR Frame Generation 3.1 / 4 (Windows, D3D12; Vulkan with FSR 3.1)   */
    ADG_FG_DLSS,         /* NVIDIA DLSS Frame Generation (GeForce RTX 40 and later, Windows)         */
    ADG_FG_XESS,         /* Intel XeSS Frame Generation (Windows, D3D12)                             */
    ADG_FG_METALFX,      /* Apple MetalFX frame interpolation (iOS / macOS 26 and later)             */
    ADG_FG_ANF,          /* Qualcomm Adreno Neural Fusion (Android, Vulkan)                          */
    ADG_FG_NFRU,         /* Arm Neural Frame Rate Upscaling (Android, Vulkan)                        */
    ADG_FG_BUILTIN,      /* native/shaders/interpolate.frag: any GPU, including OpenGL ES 3.0 phones */
    ADG_FG_COUNT
} adg_framegen;

#define ADG_BIT(x) (1u << (unsigned)(x))

typedef struct adg_device {
    adg_gpu_vendor vendor;
    adg_graphics_api api;
    /** ADG_BIT(ADG_UPSCALER_x) of every upscaler the game ships AND whose runtime check passed on this device. */
    uint32_t upscalers;
    /** ADG_BIT(ADG_FG_x), under the same rule. */
    uint32_t framegens;
    int motion_vectors;     /* 1 when the renderer writes motion vectors and depth (needed by everything temporal) */
    int low_power;          /* 1 on phones, tablets and handhelds: prefers techniques made for tile-based GPUs     */
} adg_device;

/** 1 when the technique can exist for this API at all; it does not replace the vendor's own runtime check. */
AD_FN int adg_upscaler_supports_api(adg_upscaler u, adg_graphics_api a) {
    switch (u) {
    case ADG_UPSCALER_NONE: case ADG_UPSCALER_FSR1: case ADG_UPSCALER_SGSR: case ADG_UPSCALER_SGSR2: return 1;
    case ADG_UPSCALER_FSR2: case ADG_UPSCALER_FSR3: return a == ADG_GFX_D3D12 || a == ADG_GFX_VULKAN;
    case ADG_UPSCALER_DLSS: case ADG_UPSCALER_XESS: return a == ADG_GFX_D3D11 || a == ADG_GFX_D3D12 || a == ADG_GFX_VULKAN;
    case ADG_UPSCALER_METALFX: return a == ADG_GFX_METAL;
    case ADG_UPSCALER_ASR: return a == ADG_GFX_VULKAN || a == ADG_GFX_OPENGL_ES;
    case ADG_UPSCALER_NSS: case ADG_UPSCALER_ANF: return a == ADG_GFX_VULKAN;
    case ADG_UPSCALER_TSR: case ADG_UPSCALER_PSSR: return 1; /* the engine or the console decides */
    default: return 0;
    }
}

AD_FN int adg_framegen_supports_api(adg_framegen g, adg_graphics_api a) {
    switch (g) {
    case ADG_FG_NONE: case ADG_FG_BUILTIN: return 1;
    case ADG_FG_FSR: case ADG_FG_DLSS: return a == ADG_GFX_D3D12 || a == ADG_GFX_VULKAN;
    case ADG_FG_XESS: return a == ADG_GFX_D3D12;
    case ADG_FG_METALFX: return a == ADG_GFX_METAL;
    case ADG_FG_ANF: case ADG_FG_NFRU: return a == ADG_GFX_VULKAN;
    default: return 0;
    }
}

/**
 * Best available upscaler for the device: the GPU maker's own first, then cross-vendor temporal ones, then spatial.
 * Temporal upscalers are skipped when the renderer has no motion vectors. Returns NONE when nothing fits.
 */
AD_FN adg_upscaler adg_pick_upscaler(const adg_device *d) {
    static const uint8_t own[][3] = {
        /* UNKNOWN     */ {0, 0, 0},
        /* AMD         */ {ADG_UPSCALER_FSR3, ADG_UPSCALER_FSR2, 0},
        /* NVIDIA      */ {ADG_UPSCALER_DLSS, 0, 0},
        /* INTEL       */ {ADG_UPSCALER_XESS, 0, 0},
        /* QUALCOMM    */ {ADG_UPSCALER_ANF, ADG_UPSCALER_SGSR2, 0},
        /* ARM         */ {ADG_UPSCALER_NSS, ADG_UPSCALER_ASR, 0},
        /* APPLE       */ {ADG_UPSCALER_METALFX, 0, 0},
        /* IMAGINATION */ {ADG_UPSCALER_ASR, ADG_UPSCALER_SGSR2, 0},
        /* SAMSUNG     */ {ADG_UPSCALER_ASR, ADG_UPSCALER_SGSR2, 0},
    };
    static const uint8_t desktop[] = {ADG_UPSCALER_PSSR, ADG_UPSCALER_FSR3, ADG_UPSCALER_XESS, ADG_UPSCALER_TSR, ADG_UPSCALER_FSR2,
                                      ADG_UPSCALER_ASR, ADG_UPSCALER_SGSR2, ADG_UPSCALER_FSR1, ADG_UPSCALER_SGSR};
    static const uint8_t mobile[] = {ADG_UPSCALER_ASR, ADG_UPSCALER_SGSR2, ADG_UPSCALER_FSR3, ADG_UPSCALER_FSR2, ADG_UPSCALER_XESS,
                                     ADG_UPSCALER_TSR, ADG_UPSCALER_SGSR, ADG_UPSCALER_FSR1};
    const unsigned v = (unsigned)d->vendor <= ADG_GPU_SAMSUNG ? (unsigned)d->vendor : 0u;
    const uint8_t *rest = d->low_power ? mobile : desktop;
    const int rest_count = d->low_power ? (int)sizeof mobile : (int)sizeof desktop;
    for (int i = 0; i < 3 + rest_count; i++) {
        const adg_upscaler u = (adg_upscaler)(i < 3 ? own[v][i] : rest[i - 3]);
        if (u == ADG_UPSCALER_NONE || !(d->upscalers & ADG_BIT(u)) || !adg_upscaler_supports_api(u, d->api)) continue;
        if (adg_upscaler_is_temporal(u) && !d->motion_vectors) continue;
        return u;
    }
    return ADG_UPSCALER_NONE;
}

/** Best available frame generator. All of them need motion vectors; DLSS, ANF, MetalFX and NFRU run on one vendor only. */
AD_FN adg_framegen adg_pick_framegen(const adg_device *d) {
    static const uint8_t order[] = {ADG_FG_DLSS, ADG_FG_METALFX, ADG_FG_ANF, ADG_FG_NFRU};
    static const uint8_t vendor[] = {ADG_GPU_NVIDIA, ADG_GPU_APPLE, ADG_GPU_QUALCOMM, ADG_GPU_ARM};
    if (!d->motion_vectors) return ADG_FG_NONE;
    for (int i = 0; i < 4; i++)
        if (d->vendor == (adg_gpu_vendor)vendor[i] && (d->framegens & ADG_BIT(order[i])) && adg_framegen_supports_api((adg_framegen)order[i], d->api))
            return (adg_framegen)order[i];
    {
        const adg_framegen a = d->vendor == ADG_GPU_INTEL ? ADG_FG_XESS : ADG_FG_FSR, b = d->vendor == ADG_GPU_INTEL ? ADG_FG_FSR : ADG_FG_XESS;
        if ((d->framegens & ADG_BIT(a)) && adg_framegen_supports_api(a, d->api)) return a;
        if ((d->framegens & ADG_BIT(b)) && adg_framegen_supports_api(b, d->api)) return b;
    }
    return (d->framegens & ADG_BIT(ADG_FG_BUILTIN)) ? ADG_FG_BUILTIN : ADG_FG_NONE;
}

/** Most frames shown per rendered frame that each generator can reach (2 = one generated frame). Query the SDK for the
 *  exact limit of the GPU: DLSS above 2x and XeSS above 2x depend on the model. */
AD_FN int adg_framegen_max_multiplier(adg_framegen g) {
    switch (g) {
    case ADG_FG_NONE: return 1;
    case ADG_FG_DLSS: return 6;
    case ADG_FG_XESS: return 4;
    case ADG_FG_BUILTIN: return 4;
    default: return 2;
    }
}

/* ════════════════════════════════════════════════════════════════════════════════
 * 2. Frame rate, frame generation and pacing
 * ════════════════════════════════════════════════════════════════════════════════ */
/**
 * Highest rate ≤ `achievable_fps` that divides `refresh_hz` evenly (60, 30, 20 on 60 Hz; 120, 60, 40, 30 on 120 Hz), so
 * that every frame stays on screen for the same number of refreshes. A frame that needs 21 ms on a 120 Hz screen gives
 * 40, not an uneven 47. `min_fps` stops the search (e.g. 30); below it the lowest allowed divisor is returned.
 */
AD_FN float adg_paced_fps(float refresh_hz, float achievable_fps, float min_fps) {
    float best;
    if (!(refresh_hz > 0.0f)) return achievable_fps > 0.0f ? achievable_fps : 0.0f;
    best = refresh_hz;
    for (int n = 1; n <= 240; n++) {
        const float f = refresh_hz / (float)n;
        if (n > 1 && f < min_fps - 0.01f) break;
        best = f;
        if (f <= achievable_fps * 1.005f) break;
    }
    return best;
}

typedef struct adg_framegen_plan {
    int multiplier;             /* frames shown per rendered frame; 1 = frame generation off                    */
    float render_fps;           /* cap the renderer at this rate                                                */
    float display_fps;          /* render_fps × multiplier, never above the refresh rate                        */
    float present_interval_ms;  /* time between two presents                                                    */
    float added_latency_ms;     /* delay of the newest rendered frame, caused by waiting to interpolate         */
} adg_framegen_plan;

/**
 * Plans frame generation. `render_fps` is what the game sustains WITH the generator running (its cost included).
 * `min_render_fps` is the lowest base rate you accept: interpolation adds about one rendered frame of delay and shows more
 * artefacts the slower the base is. Intel asks for 40 as the minimum and recommends 60; 40 is used when it is ≤ 0.
 * With `vrr` = 0 the plan keeps a whole number of refreshes per present. The plan is off (multiplier 1) when the base
 * rate is too low, when the display has no room for more frames, or when `max_multiplier` < 2.
 */
AD_FN adg_framegen_plan adg_plan_framegen(float render_fps, float refresh_hz, int max_multiplier, float min_render_fps, int vrr) {
    adg_framegen_plan p;
    const float floor_fps = min_render_fps > 0.0f ? min_render_fps : 40.0f;
    if (!(render_fps > 0.0f)) render_fps = 0.0f;
    if (!(refresh_hz > 0.0f)) refresh_hz = render_fps;
    p.multiplier = 1;
    p.render_fps = vrr ? (render_fps < refresh_hz ? render_fps : refresh_hz) : adg_paced_fps(refresh_hz, render_fps, 1.0f);
    for (int m = 2; m <= max_multiplier; m++) {
        const float base = refresh_hz / (float)m; /* rendering faster than this would only drop frames */
        float r = render_fps < base ? render_fps : base;
        if (!vrr) r = adg_paced_fps(refresh_hz, r * (float)m, 1.0f) / (float)m;
        if (r < floor_fps - 0.01f) continue;
        if (r * (float)m > p.render_fps * (float)p.multiplier * 1.01f) { p.multiplier = m; p.render_fps = r; }
    }
    p.display_fps = p.render_fps * (float)p.multiplier;
    p.present_interval_ms = p.display_fps > 0.0f ? 1000.0f / p.display_fps : 0.0f;
    /* The rendered frame N waits for the frames generated between N-1 and N: (m-1) presents. */
    p.added_latency_ms = p.present_interval_ms * (float)(p.multiplier - 1);
    return p;
}

/** Position in time of generated frame `k` (1 … multiplier-1) between the previous (0) and the current (1) rendered frame. */
AD_INLINE float adg_framegen_phase(const adg_framegen_plan *p, int k) { return (float)k / (float)(p->multiplier > 0 ? p->multiplier : 1); }

/**
 * When to present image `k` of a rendered frame, in nanoseconds: 1 … multiplier-1 are the generated ones, `multiplier` is
 * the rendered one. `anchor_ns` is the time the previous rendered frame was presented. Pass it to
 * eglPresentationTimeANDROID, VkPresentTimeGOOGLE::desiredPresentTime or presentDrawable:atTime:.
 */
AD_INLINE int64_t adg_present_time_ns(const adg_framegen_plan *p, int64_t anchor_ns, int k) {
    return anchor_ns + (int64_t)((double)p->present_interval_ms * 1e6 * (double)k + 0.5);
}

/** 1 when interpolating between the last two frames would show garbage: camera cut, teleport, a resize or a hitch.
 *  Show the rendered frame and reset the history instead. */
AD_INLINE int adg_should_skip_generation(int camera_cut, int size_changed, float frame_ms, float expected_ms) {
    return camera_cut || size_changed || (expected_ms > 0.0f && frame_ms > expected_ms * 2.5f);
}

/* ════════════════════════════════════════════════════════════════════════════════
 * 3. Governor: GPU time and temperature → render scale and frame rate
 * ════════════════════════════════════════════════════════════════════════════════ */
typedef struct adg_governor {
    adg_dynres dynres;
    float refresh_hz, target_fps, min_fps;
    float fps;              /* rate to run at now (output)                                                  */
    float thermal;          /* last valid headroom: 0 = cool, 1 = the device throttles                      */
    float relief;           /* 1 = full budget; lower while the device is hot                               */
    int32_t starving;       /* consecutive updates at the lowest scale and still over budget                */
    int32_t comfortable;    /* consecutive updates that would also fit the next higher rate                 */
} adg_governor;

AD_FN void adg_governor_init(adg_governor *g, float refresh_hz, float target_fps, float min_fps, float min_scale, float max_scale) {
    g->refresh_hz = refresh_hz > 0.0f ? refresh_hz : 60.0f;
    g->min_fps = min_fps > 0.0f ? min_fps : 30.0f;
    g->target_fps = adg_paced_fps(g->refresh_hz, target_fps > 0.0f ? target_fps : g->refresh_hz, g->min_fps);
    g->fps = g->target_fps;
    g->thermal = 0.0f; g->relief = 1.0f; g->starving = 0; g->comfortable = 0;
    adg_dynres_init(&g->dynres, 1000.0f / g->fps, min_scale, max_scale);
}

/**
 * Feeds the temperature. On Android pass PowerManager.getThermalHeadroom(10) or AThermal_getThermalHeadroom(…, 10), at most
 * once every 10 seconds (the platform answers NaN when asked more often; NaN is ignored). Google's heuristics are used:
 * from 0.85 the budget shrinks, at 0.95 clearly, and from 1.0 the frame rate also drops one step.
 */
AD_FN void adg_governor_thermal(adg_governor *g, float headroom) {
    if (!(headroom >= 0.0f && headroom < 100.0f)) return;
    g->thermal = headroom;
    if (headroom < 0.85f) g->relief = 1.0f;
    else if (headroom < 1.0f) g->relief = 1.0f - (headroom - 0.85f) * 2.0f; /* 0.85 → 1.0, 0.95 → 0.8, 1.0 → 0.7 */
    else g->relief = 0.7f;
}

AD_FN float adg__next_rate(const adg_governor *g, int up) {
    float last = g->refresh_hz;
    for (int n = 1; n <= 240; n++) {
        const float f = g->refresh_hz / (float)n;
        if (f < g->min_fps - 0.01f) break;
        if (up) { if (f <= g->fps * 1.005f) return last <= g->target_fps * 1.005f ? last : g->fps; last = f; }
        else if (f < g->fps * 0.995f) return f;
    }
    return g->fps;
}

AD_FN void adg__governor_rate(adg_governor *g, float fps) {
    g->fps = fps; g->starving = 0; g->comfortable = 0;
}

/**
 * Feeds the GPU time of the last rendered frame and returns the per-axis render scale. Resolution reacts first. Only when
 * the lowest scale has not been enough for 30 updates does `fps` go down one even step of the refresh rate; it returns
 * after 240 updates with room to spare, so the rate does not oscillate.
 */
AD_FN float adg_governor_update(adg_governor *g, float gpu_ms) {
    adg_dynres *d = &g->dynres;
    float scale;
    if (g->thermal >= 1.0f && g->fps >= g->target_fps * 0.995f) adg__governor_rate(g, adg__next_rate(g, 0));
    d->target_ms = 1000.0f / g->fps * g->relief;
    scale = adg_dynres_update(d, gpu_ms);
    if (!(d->gpu_ms_avg > 0.0f)) return scale;
    if (scale <= d->min_scale + d->step * 0.5f && d->gpu_ms_avg > d->target_ms) {
        g->comfortable = 0;
        if (++g->starving >= 30) adg__governor_rate(g, adg__next_rate(g, 0));
    } else {
        /* The scale grows to fill the budget, so judge the higher rate at a scale a quarter above the minimum. */
        const float up = adg__next_rate(g, 1), s = (d->min_scale + (d->max_scale - d->min_scale) * 0.25f) / scale;
        g->starving = 0;
        if (up > g->fps && g->thermal < 0.85f && d->gpu_ms_avg * s * s < 1000.0f / up * d->headroom) {
            if (++g->comfortable >= 240) adg__governor_rate(g, up);
        } else g->comfortable = 0;
    }
    return scale;
}

/* ════════════════════════════════════════════════════════════════════════════════
 * 4. Supersampling (render larger, downscale)
 * ════════════════════════════════════════════════════════════════════════════════ */
/** Render size for supersampling: `factor` per axis (1 … 4), limited by the largest texture the GPU supports. The aspect
 *  ratio is kept. Resolve it with native/shaders/downscale.frag. */
AD_FN adg_render_size adg_supersample_size(uint32_t display_w, uint32_t display_h, float factor, uint32_t max_texture) {
    adg_render_size r;
    const uint32_t longest = display_w > display_h ? display_w : display_h;
    if (!(factor > 1.0f)) factor = 1.0f;
    if (factor > 4.0f) factor = 4.0f;
    if (max_texture > 0 && longest > 0 && (float)longest * factor > (float)max_texture) factor = (float)max_texture / (float)longest;
    r.width = (uint32_t)((float)display_w * factor + 0.5f);
    r.height = (uint32_t)((float)display_h * factor + 0.5f);
    if (r.width < 1) r.width = 1;
    if (r.height < 1) r.height = 1;
    r.scale = factor;
    return r;
}

/* ════════════════════════════════════════════════════════════════════════════════
 * 5. One description of a frame for every technique
 * ════════════════════════════════════════════════════════════════════════════════ */
typedef struct adg_frame {
    uint32_t render_w, render_h, display_w, display_h;
    adg_jitter jitter;                    /* what adg_apply_jitter() received; 0 without jitter                        */
    /** Multiply the values stored in the motion texture by this to get UV units (0 … 1 across the image, +Y down, as in
     *  D3D, Vulkan and Metal textures) that lead from the CURRENT to the PREVIOUS position. Pixels: 1/render_w, 1/render_h.
     *  Previous-to-current vectors: negative values. */
    float motion_to_uv_x, motion_to_uv_y;
    float near_z, far_z;                  /* far_z ≤ 0: infinite far plane                                             */
    float vfov_rad;
    float frame_ms;
    float pre_exposure;                   /* 0 → 1                                                                     */
    float sharpness;                      /* 0 … 1                                                                     */
    float view_to_meters;                 /* 0 → 1                                                                     */
    int reverse_z, hdr, reset;            /* reset = 1 on a camera cut                                                 */
    uint64_t frame_id;                    /* increases by exactly 1 per rendered frame                                 */
} adg_frame;

AD_FN void adg_frame_default(adg_frame *f, uint32_t render_w, uint32_t render_h, uint32_t display_w, uint32_t display_h) {
    f->render_w = render_w; f->render_h = render_h; f->display_w = display_w; f->display_h = display_h;
    f->jitter.px = f->jitter.py = f->jitter.clip_x = f->jitter.clip_y = 0.0f;
    f->motion_to_uv_x = f->motion_to_uv_y = 1.0f;
    f->near_z = 0.1f; f->far_z = 1000.0f; f->vfov_rad = 1.0471976f; f->frame_ms = 1000.0f / 60.0f;
    f->pre_exposure = 1.0f; f->sharpness = 0.0f; f->view_to_meters = 1.0f;
    f->reverse_z = 0; f->hdr = 0; f->reset = 0; f->frame_id = 0;
}

/* ════════════════════════════════════════════════════════════════════════════════
 * 6. Parameters of the shaders in native/shaders (8 vec4 each: `uParam` or push constants)
 * ════════════════════════════════════════════════════════════════════════════════ */
typedef struct adg_shader_params { float v[8][4]; } adg_shader_params;

AD_INLINE void adg__params_zero(adg_shader_params *p) {
    for (int i = 0; i < 8; i++) for (int j = 0; j < 4; j++) p->v[i][j] = 0.0f;
}
AD_INLINE void adg__set4(float *v, float a, float b, float c, float d) { v[0] = a; v[1] = b; v[2] = c; v[3] = d; }

/** fsr1_easu.frag and sgsr1.frag. The image occupies render_w × render_h at the origin of a tex_w × tex_h texture. */
AD_FN void adg_params_spatial(adg_shader_params *p, uint32_t render_w, uint32_t render_h, uint32_t tex_w, uint32_t tex_h,
                              uint32_t out_w, uint32_t out_h) {
    adg__params_zero(p);
    adg__set4(p->v[0], (float)render_w, (float)render_h, (float)tex_w, (float)tex_h);
    adg__set4(p->v[1], (float)out_w, (float)out_h, 0.0f, 0.0f);
}

/** fsr1_rcas.frag. `sharpness` 0 … 1; 1 is the strongest (0 stops in AMD's terms), 0 the weakest (2 stops). */
AD_FN void adg_params_sharpen(adg_shader_params *p, uint32_t w, uint32_t h, float sharpness) {
    if (!(sharpness > 0.0f)) sharpness = 0.0f;
    if (sharpness > 1.0f) sharpness = 1.0f;
    adg__params_zero(p);
    adg__set4(p->v[0], (float)w, (float)h, (float)exp((double)(-2.0f * (1.0f - sharpness)) * 0.6931471805599453), 0.0f);
}

/** downscale.frag. Sizes as in adg_params_spatial; good from 1x to 4x per axis. */
AD_INLINE void adg_params_downscale(adg_shader_params *p, uint32_t render_w, uint32_t render_h, uint32_t tex_w, uint32_t tex_h,
                                    uint32_t out_w, uint32_t out_h) {
    adg_params_spatial(p, render_w, render_h, tex_w, tex_h, out_w, out_h);
}

/** out = a × b, column-major. */
AD_FN void adg__mul4(float out[16], const float a[16], const float b[16]) {
    for (int c = 0; c < 4; c++)
        for (int r = 0; r < 4; r++) {
            float s = 0.0f;
            for (int k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k];
            out[c * 4 + r] = s;
        }
}

/** Inverse of a column-major 4×4 matrix. Returns 0 (and leaves `out` alone) when there is none. */
AD_FN int adg_mat4_inverse(const float in[16], float out[16]) {
    double a[4][8];
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 8; c++) a[r][c] = c < 4 ? (double)in[c * 4 + r] : (c - 4 == r ? 1.0 : 0.0);
    for (int c = 0; c < 4; c++) {
        int best = c;
        double inv;
        for (int r = c + 1; r < 4; r++) if (fabs(a[r][c]) > fabs(a[best][c])) best = r;
        if (!(fabs(a[best][c]) > 1e-30)) return 0;
        for (int k = 0; k < 8; k++) { const double t = a[c][k]; a[c][k] = a[best][k]; a[best][k] = t; }
        inv = 1.0 / a[c][c];
        for (int k = 0; k < 8; k++) a[c][k] *= inv;
        for (int r = 0; r < 4; r++) {
            const double f = a[r][c];
            if (r == c || f == 0.0) continue;
            for (int k = 0; k < 8; k++) a[r][k] -= f * a[c][k];
        }
    }
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) out[c * 4 + r] = (float)a[r][c + 4];
    return 1;
}

/**
 * Matrix that takes (u, v, depth, 1) of the current frame to homogeneous (u, v) of the previous one, where uv are texture
 * coordinates and depth is the value stored in the depth texture. Built from the two view-projection matrices WITHOUT
 * jitter (column-major). It moves static geometry in sgsr2_convert.frag, so only moving objects need motion vectors.
 * `flip_y` = 1 when Vulkan renders with a negative viewport height. Returns 0 when `cur_view_proj` cannot be inverted.
 */
AD_FN int adg_reprojection(adg_graphics_api api, const float cur_view_proj[16], const float prev_view_proj[16], int flip_y, float out16[16]) {
    float to_ndc[16] = {0}, to_uv[16] = {0}, inv[16], a[16], b[16];
    const float ys = (adg_gfx_origin_bottom_left(api) || (adg_gfx_ndc_y_down(api) && !flip_y)) ? 1.0f : -1.0f;
    const int gl_depth = adg_gfx_depth_minus_one(api);
    if (!adg_mat4_inverse(cur_view_proj, inv)) return 0;
    to_ndc[0] = 2.0f; to_ndc[12] = -1.0f; to_ndc[5] = 2.0f * ys; to_ndc[13] = -ys;
    to_ndc[10] = gl_depth ? 2.0f : 1.0f; to_ndc[14] = gl_depth ? -1.0f : 0.0f; to_ndc[15] = 1.0f;
    to_uv[0] = 0.5f; to_uv[12] = 0.5f; to_uv[5] = 0.5f * ys; to_uv[13] = 0.5f;
    to_uv[10] = 1.0f; to_uv[15] = 1.0f;
    adg__mul4(a, inv, to_ndc);
    adg__mul4(b, prev_view_proj, a);
    adg__mul4(out16, to_uv, b);
    return 1;
}

/** Vertical direction of texture rows compared with adg_frame (+Y down): −1 in the OpenGL family, whose first row is the bottom one. */
AD_INLINE float adg__texture_y(adg_graphics_api api) { return adg_gfx_origin_bottom_left(api) ? -1.0f : 1.0f; }

/**
 * sgsr2_convert.frag and sgsr2_upscale.frag (both take the same block). `reproject16` comes from adg_reprojection();
 * pass NULL when the motion texture covers the whole image, camera motion included.
 * `still` = 1 when the camera did not move: it keeps thin detail from flickering.
 */
AD_FN void adg_params_temporal(adg_shader_params *p, const adg_frame *f, adg_graphics_api api, const float *reproject16, int still) {
    const float ys = adg__texture_y(api);
    const float scale = f->render_w ? (float)f->display_w / (float)f->render_w : 1.0f;
    const float area = scale * (f->render_h ? (float)f->display_h / (float)f->render_h : 1.0f);
    const float aspect = f->render_h ? (float)f->render_w / (float)f->render_h : 1.0f;
    adg__params_zero(p);
    for (int i = 0; i < 16; i++) p->v[i / 4][i % 4] = reproject16 ? reproject16[i] : (i % 5 == 0 ? 1.0f : 0.0f);
    adg__set4(p->v[4], (float)f->render_w, (float)f->render_h, (float)f->display_w, (float)f->display_h);
    adg__set4(p->v[5], f->jitter.px, f->jitter.py * ys, scale < 1.99f ? scale : 1.99f, area < 2.714f ? area * area * area : 20.0f);
    adg__set4(p->v[6], adg__tanf(f->vfov_rad * 0.5f) * aspect, still ? 0.3f : 0.0f, f->reset ? 1.0f : 0.0f, f->reverse_z ? 1.0f : 0.0f);
    adg__set4(p->v[7], f->motion_to_uv_x, f->motion_to_uv_y * ys, reproject16 ? 1.0f : 0.0f, 0.0f);
}

/** motion_tiles.frag: the longest motion of each 16×16 block. Output size: adg_motion_tiles_size(). */
AD_INLINE void adg_motion_tiles_size(uint32_t render_w, uint32_t render_h, uint32_t *w, uint32_t *h) {
    *w = (render_w + 15u) / 16u; *h = (render_h + 15u) / 16u;
}
AD_FN void adg_params_motion_tiles(adg_shader_params *p, const adg_frame *f, adg_graphics_api api) {
    adg__params_zero(p);
    adg__set4(p->v[0], (float)f->render_w, (float)f->render_h, f->motion_to_uv_x, f->motion_to_uv_y * adg__texture_y(api));
}

/** interpolate.frag. `phase` from adg_framegen_phase(). Colours must be the finished 3D scene without the HUD. */
AD_FN void adg_params_interpolate(adg_shader_params *p, const adg_frame *f, adg_graphics_api api, float phase) {
    adg_params_motion_tiles(p, f, api);
    adg__set4(p->v[1], (float)f->display_w, (float)f->display_h, phase, f->reverse_z ? 1.0f : 0.0f);
}

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* APPDIMENS_GRAPHICS_H */
