// One vendor per build (ADG_CHECK_x): the SDKs cannot be included together, because they reuse names. See check_adapters.sh.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#if defined(ADG_CHECK_fsr)
#include "ffx_upscale.h"
#include "ffx_framegeneration.h"
#elif defined(ADG_CHECK_nss)
#include "ffx_api/ffx_nss.h"
#include "ffx_api/ffx_framegeneration.h"
#elif defined(ADG_CHECK_asr)
#include "host/ffxm_fsr2.h"
#elif defined(ADG_CHECK_xess)
#include <vulkan/vulkan.h>
#include "xess/xess_vk.h"
#include "xess_fg/xefg_swapchain.h"
#elif defined(ADG_CHECK_dlss)
#include <vulkan/vulkan.h>
#include "nvsdk_ngx_helpers_vk.h"
#elif defined(ADG_CHECK_streamline)
#include "sl_struct.h"
#include "sl_consts.h"
#elif defined(ADG_CHECK_anf)
#include "anf_types.h"
#include "anf_sr.h"
#endif
#include "appdimens/adapters.h"

using namespace appdimens;
static int fails = 0;
static void near_(double got, double want, const char *what) {
    if (!(std::fabs(got - want) <= 1e-4 * (1 + std::fabs(want)))) { std::printf("FAIL %s: got %g want %g\n", what, got, want); fails++; }
}
#define NEAR(got, want) near_((double)(got), (double)(want), #got)
#define IS(cond) do { if (!(cond)) { std::printf("FAIL %s\n", #cond); fails++; } } while (0)

static adg_frame sample() {
    adg_frame f;
    adg_frame_default(&f, 1280, 720, 1920, 1080);
    f.jitter = adg_upscale_jitter(1, 1280, 720, 1920); // (0, -1/6)
    f.jitter.px = 0.25f;
    f.motion_to_uv_x = 0.5f; f.motion_to_uv_y = -0.5f; // motion stored in NDC, +Y up
    f.frame_ms = 20; f.sharpness = 0.4f; f.reverse_z = 1; f.far_z = 0; f.hdr = 1; f.reset = 1; f.frame_id = 42;
    return f;
}

int main() {
    const adg_frame f = sample();
    // World-to-view of a right-handed camera at (1, 2, 3) that looks along -Z.
    const float view[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, -1, -2, -3, 1};
    const adg_camera_axes camera = adg_camera_from_view(view, 1);
    NEAR(camera.position[0], 1); NEAR(camera.position[1], 2); NEAR(camera.position[2], 3); NEAR(camera.forward[2], -1); NEAR(camera.up[1], 1);
#if defined(ADG_CHECK_fsr)
    ffxDispatchDescUpscale d{};
    adg_fill_fsr_upscale(d, f);
    NEAR(d.jitterOffset.x, 0.25); NEAR(d.motionVectorScale.x, 640); NEAR(d.motionVectorScale.y, -360); NEAR(d.frameTimeDelta, 20);
    IS(d.renderSize.width == 1280 && d.upscaleSize.height == 1080 && d.enableSharpening && d.reset && d.cameraFar > 1e38f); NEAR(d.preExposure, 1);
    IS(adg_fsr_upscale_flags(f, true, true) == (FFX_UPSCALE_ENABLE_HIGH_DYNAMIC_RANGE | FFX_UPSCALE_ENABLE_DEPTH_INVERTED | FFX_UPSCALE_ENABLE_DEPTH_INFINITE
                                                | FFX_UPSCALE_ENABLE_AUTO_EXPOSURE | FFX_UPSCALE_ENABLE_DYNAMIC_RESOLUTION));
    IS(adg_fsr_framegen_flags(f, true) == (FFX_FRAMEGENERATION_ENABLE_ASYNC_WORKLOAD_SUPPORT | FFX_FRAMEGENERATION_ENABLE_DEPTH_INVERTED
                                           | FFX_FRAMEGENERATION_ENABLE_DEPTH_INFINITE | FFX_FRAMEGENERATION_ENABLE_HIGH_DYNAMIC_RANGE));
    ffxDispatchDescFrameGenerationPrepareV2 p{};
    adg_fill_fsr_framegen_prepare(p, f, camera);
    IS(p.frameID == 42 && p.reset); NEAR(p.cameraPosition[2], 3); NEAR(p.jitterOffset.y, d.jitterOffset.y);
    ffxDispatchDescFrameGeneration g{};
    adg_fill_fsr_framegen(g, f, adg_plan_framegen(60, 120, 2, 0, 0));
    IS(g.numGeneratedFrames == 1 && g.generationRect.width == 1920 && g.frameID == 42);
#elif defined(ADG_CHECK_nss)
    ffxApiDispatchDescNss d{};
    adg_fill_nss(d, f);
    NEAR(d.jitterOffset.x, -0.25); NEAR(d.motionVectorScale.x, 640); IS(d.upscaleSize.width == 1920 && d.reset); NEAR(d.exposure, 1);
    IS(adg_nss_flags(f) == (FFX_API_NSS_CONTEXT_FLAG_DEPTH_INVERTED | FFX_API_NSS_CONTEXT_FLAG_DEPTH_INFINITE));
    adg_frame ldr = f; ldr.hdr = 0; ldr.reverse_z = 0; ldr.far_z = 100;
    IS(adg_nss_flags(ldr) == FFX_API_NSS_CONTEXT_FLAG_LOW_DYNAMIC_RANGE);
    ffxApiDispatchDescFrameGenerationPrepare p{};
    adg_fill_nfru_prepare(p, f, view);
    float m[16]; std::memcpy(m, &p.viewProjection, sizeof m);
    NEAR(m[12], -1); NEAR(p.jitterOffset.x, -0.25); IS(p.frameID == 42);
#elif defined(ADG_CHECK_asr)
    using namespace arm;
    FfxmFsr2DispatchDescription d{};
    adg_fill_asr(d, f);
    NEAR(d.jitterOffset.x, 0.25); NEAR(d.motionVectorScale.y, -360); IS(d.renderSize.height == 720 && d.reset);
    IS(adg_fsr_upscale_flags(f, true, true) == (uint32_t)(FFXM_FSR2_ENABLE_HIGH_DYNAMIC_RANGE | FFXM_FSR2_ENABLE_DEPTH_INVERTED | FFXM_FSR2_ENABLE_DEPTH_INFINITE
                                                          | FFXM_FSR2_ENABLE_AUTO_EXPOSURE | FFXM_FSR2_ENABLE_DYNAMIC_RESOLUTION));
#elif defined(ADG_CHECK_xess)
    xess_vk_execute_params_t d{};
    adg_fill_xess(d, f);
    NEAR(d.jitterOffsetX, 0.25); IS(d.inputWidth == 1280 && d.resetHistory == 1);
    IS(adg_xess_flags(f, true) == (XESS_INIT_FLAG_INVERTED_DEPTH | XESS_INIT_FLAG_ENABLE_AUTOEXPOSURE));
    adg_frame ldr = f; ldr.hdr = 0; ldr.reverse_z = 0;
    IS(adg_xess_flags(ldr, false) == XESS_INIT_FLAG_LDR_INPUT_COLOR);
    xefg_swapchain_frame_constant_data_t g{};
    adg_fill_xess_framegen(g, f, view, view);
    NEAR(g.viewMatrix[12], -1); NEAR(g.motionVectorScaleX, 640); NEAR(g.frameRenderTime, 20);
#elif defined(ADG_CHECK_dlss)
    NVSDK_NGX_VK_DLSS_Eval_Params d{};
    adg_fill_dlss(d, f);
    NEAR(d.InJitterOffsetX, 0.25); NEAR(d.InMVScaleY, -360); IS(d.InRenderSubrectDimensions.Width == 1280 && d.InReset == 1); NEAR(d.InFrameTimeDeltaInMsec, 20);
    IS(adg_dlss_flags(f, true) == (NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_MVLowRes | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted
                                   | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure));
#elif defined(ADG_CHECK_streamline)
    sl::Constants d{};
    const float proj[16] = {1, 0, 0, 0, 0, 1.7f, 0, 0, 0, 0, 0, -1, 0, 0, 0.1f, 0}; // reversed, infinite
    float vp[16], id[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}, prev[16];
    adg__mul4(vp, proj, view); adg__mul4(prev, proj, id);
    IS(adg_fill_streamline<sl::Boolean>(d, f, proj, vp, prev, camera, true));
    IS(d.depthInverted == sl::Boolean::eTrue && d.reset == sl::Boolean::eTrue && d.motionVectors3D == sl::Boolean::eFalse && d.cameraMotionIncluded == sl::Boolean::eTrue);
    NEAR(d.mvecScale.x, 0.5); NEAR(d.cameraPos.y, 2);
    // Row vectors, as Streamline multiplies: point × clipToPrevClip.
    const float w[4] = {0.5f, 0.2f, -4, 1}; float now[4], old[4], got[4];
    for (int i = 0; i < 4; i++) { now[i] = old[i] = 0; for (int k = 0; k < 4; k++) { now[i] += vp[k * 4 + i] * w[k]; old[i] += prev[k * 4 + i] * w[k]; } }
    const float *m = &d.clipToPrevClip[0].x;
    for (int i = 0; i < 4; i++) { got[i] = 0; for (int k = 0; k < 4; k++) got[i] += now[k] * m[k * 4 + i]; NEAR(got[i], old[i]); }
#elif defined(ADG_CHECK_anf)
    AnfSRCreateInfo c{}; AnfSRDispatch d{};
    IS(!adg_fill_anf_create(c, f)); // 1.5x is not offered
    adg_frame half = f; half.render_w = 960; half.render_h = 540;
    IS(adg_fill_anf_create(c, half) && c.outputSize.width == 1920);
    adg_fill_anf(d, half); NEAR(d.jitterOffset.x, 0.25);
#else
#error "define ADG_CHECK_fsr, _nss, _asr, _xess, _dlss, _streamline or _anf"
#endif
    std::printf("adapter values: %d failures\n", fails);
    return fails != 0;
}
