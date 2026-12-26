/*
 * AppDimens Games — adapters from adg_frame to the structures of each vendor's SDK (C++11 or Objective-C++).
 * Version 3.3.0 · Apache-2.0 · https://github.com/bodenberg/appdimens-games
 *
 * Every function is a template that fills fields by name, so this file includes no vendor header and copies no vendor
 * code: include the SDK you use before calling its adapter. The adapters write the numbers that are easy to get wrong
 * (jitter sign, motion vector scale, units of time and angle, depth flags). Textures, command lists, contexts and
 * barriers stay with your renderer.
 *
 * Checked in CI against the real headers of FSR SDK 2.4, XeSS, DLSS (NGX), Streamline, Arm ASR, Arm Neural Graphics,
 * Qualcomm Adreno Neural Fusion and MetalFX.
 */
#ifndef APPDIMENS_ADAPTERS_H
#define APPDIMENS_ADAPTERS_H

#include "graphics.h"

#ifndef __cplusplus
#error "appdimens/adapters.h needs C++ or Objective-C++"
#endif

namespace appdimens {

/** Largest finite float: what the SDKs expect as the far plane of an infinite projection. */
AD_INLINE float adg_far_or_max(const adg_frame &f) { return f.far_z > 0.0f ? f.far_z : 3.402823466e+38f; }
AD_INLINE float adg_or_one(float v) { return v > 0.0f ? v : 1.0f; }
/** Factor from the values in the motion texture to pixels of the render size, current to previous, +Y down. */
AD_INLINE float adg_motion_px_x(const adg_frame &f) { return f.motion_to_uv_x * (float)f.render_w; }
AD_INLINE float adg_motion_px_y(const adg_frame &f) { return f.motion_to_uv_y * (float)f.render_h; }

struct adg_camera_axes { float position[3], right[3], up[3], forward[3]; };

/** Camera axes in world space from a column-major world-to-view matrix without scale. `right_handed` = 1 when the camera
 *  looks along -Z (OpenGL, Vulkan samples, Godot), 0 when it looks along +Z (Direct3D, Unreal, Unity world space). */
AD_INLINE adg_camera_axes adg_camera_from_view(const float view16[16], int right_handed) {
    adg_camera_axes c;
    const float s = right_handed ? -1.0f : 1.0f;
    for (int i = 0; i < 3; i++) {
        c.right[i] = view16[i * 4]; c.up[i] = view16[i * 4 + 1]; c.forward[i] = s * view16[i * 4 + 2];
        c.position[i] = -(view16[i * 4] * view16[12] + view16[i * 4 + 1] * view16[13] + view16[i * 4 + 2] * view16[14]);
    }
    return c;
}

/* The fields that FSR, Arm ASR and Arm NSS/NFRU name alike. `sample_jitter`: Arm's neural SDK takes the position of the
 * sample, which is the opposite of how far the image moved. */
template <class D> void adg__fill_common(D &d, const adg_frame &f, bool sample_jitter) {
    const float s = sample_jitter ? -1.0f : 1.0f;
    d.jitterOffset.x = s * f.jitter.px; d.jitterOffset.y = s * f.jitter.py;
    d.motionVectorScale.x = adg_motion_px_x(f); d.motionVectorScale.y = adg_motion_px_y(f);
    d.frameTimeDelta = f.frame_ms;
    d.cameraNear = f.near_z; d.cameraFar = adg_far_or_max(f); d.cameraFovAngleVertical = f.vfov_rad;
}
template <class D> void adg__fill_fsr(D &d, const adg_frame &f) {
    adg__fill_common(d, f, false);
    d.renderSize.width = f.render_w; d.renderSize.height = f.render_h;
    d.enableSharpening = f.sharpness > 0.0f; d.sharpness = f.sharpness;
    d.preExposure = adg_or_one(f.pre_exposure); d.viewSpaceToMetersFactor = adg_or_one(f.view_to_meters);
    d.reset = f.reset != 0;
}

/* ── AMD FSR (ffx_upscale.h, ffx_framegeneration.h) ─────────────────────────────────────────────────────────────── */
/** ffxDispatchDescUpscale: FSR 2.3, 3.1 and 4. */
template <class D> void adg_fill_fsr_upscale(D &d, const adg_frame &f) {
    adg__fill_fsr(d, f);
    d.upscaleSize.width = f.display_w; d.upscaleSize.height = f.display_h;
}
/** ffxDispatchDescFrameGenerationPrepareV2. FSR rejects frame ids that do not grow by exactly 1 (it resets). */
template <class D> void adg_fill_fsr_framegen_prepare(D &d, const adg_frame &f, const adg_camera_axes &camera) {
    adg__fill_common(d, f, false);
    d.renderSize.width = f.render_w; d.renderSize.height = f.render_h;
    d.viewSpaceToMetersFactor = adg_or_one(f.view_to_meters);
    d.frameID = f.frame_id; d.reset = f.reset != 0;
    for (int i = 0; i < 3; i++) {
        d.cameraPosition[i] = camera.position[i]; d.cameraUp[i] = camera.up[i];
        d.cameraRight[i] = camera.right[i]; d.cameraForward[i] = camera.forward[i];
    }
}
/** ffxDispatchDescFrameGeneration (dispatch), for `plan` from adg_plan_framegen(). */
template <class D> void adg_fill_fsr_framegen(D &d, const adg_frame &f, const adg_framegen_plan &plan) {
    d.numGeneratedFrames = (uint32_t)(plan.multiplier > 1 ? plan.multiplier - 1 : 0);
    d.reset = f.reset != 0; d.frameID = f.frame_id;
    d.generationRect.left = 0; d.generationRect.top = 0;
    d.generationRect.width = (int32_t)f.display_w; d.generationRect.height = (int32_t)f.display_h;
}
/** Bits of FfxApiCreateContextUpscaleFlags and of Arm ASR's FfxmFsr2InitializationFlagBits, which share these values. */
AD_INLINE uint32_t adg_fsr_upscale_flags(const adg_frame &f, bool auto_exposure, bool dynamic_resolution) {
    return (f.hdr ? 1u << 0 : 0u) | (f.reverse_z ? 1u << 3 : 0u) | (f.far_z > 0.0f ? 0u : 1u << 4)
         | (auto_exposure ? 1u << 5 : 0u) | (dynamic_resolution ? 1u << 6 : 0u);
}
/** Bits of FfxApiCreateContextFramegenerationFlags. */
AD_INLINE uint32_t adg_fsr_framegen_flags(const adg_frame &f, bool async_compute) {
    return (async_compute ? 1u << 0 : 0u) | (f.reverse_z ? 1u << 3 : 0u) | (f.far_z > 0.0f ? 0u : 1u << 4) | (f.hdr ? 1u << 5 : 0u);
}

/* ── Arm Accuracy Super Resolution (ffxm_fsr2.h) ────────────────────────────────────────────────────────────────── */
/** FfxmFsr2DispatchDescription. */
template <class D> void adg_fill_asr(D &d, const adg_frame &f) { adg__fill_fsr(d, f); }

/* ── Arm Neural Graphics (ffx_nss.h, ffx_framegeneration.h of that SDK) ─────────────────────────────────────────── */
/** ffxApiDispatchDescNss. `exposure` stays 1, right for colours that are already exposed; otherwise set it yourself. */
template <class D> void adg_fill_nss(D &d, const adg_frame &f) {
    adg__fill_common(d, f, true);
    d.renderSize.width = f.render_w; d.renderSize.height = f.render_h;
    d.upscaleSize.width = f.display_w; d.upscaleSize.height = f.display_h;
    d.exposure = 1.0f; d.reset = f.reset != 0;
}
/** Bits of FfxApiCreateContextNssFlags. */
AD_INLINE uint32_t adg_nss_flags(const adg_frame &f) {
    return (f.hdr ? 0u : 1u << 1) | (f.reverse_z ? 1u << 2 : 0u) | (f.far_z > 0.0f ? 0u : 1u << 3);
}
/** ffxApiDispatchDescFrameGenerationPrepare, for motion vectors of the render size. `view_proj16` is column-major and has no jitter. */
template <class D> void adg_fill_nfru_prepare(D &d, const adg_frame &f, const float view_proj16[16]) {
    adg__fill_common(d, f, true);
    d.viewSpaceToMetersFactor = adg_or_one(f.view_to_meters); d.frameID = f.frame_id;
    static_assert(sizeof d.viewProjection == 16 * sizeof(float), "4x4 floats");
    float *m = reinterpret_cast<float *>(&d.viewProjection);
    for (int i = 0; i < 16; i++) m[i] = view_proj16[i];
}

/* ── Qualcomm Adreno Neural Fusion (anf_sr.h) ───────────────────────────────────────────────────────────────────── */
/** AnfSRCreateInfo. Returns false when the size is not the 2x that the SDK supports. */
template <class D> bool adg_fill_anf_create(D &d, const adg_frame &f) {
    d.inputSize.width = f.render_w; d.inputSize.height = f.render_h;
    d.outputSize.width = f.display_w; d.outputSize.height = f.display_h;
    return f.render_w > 0 && f.render_h > 0 && f.display_w == f.render_w * 2u && f.display_h == f.render_h * 2u;
}
/** AnfSRDispatch. ANF reads motion vectors as they are, with no scale: write UV or pixel units as its debug overlay
 *  confirms, and check both jitter signs with ANF_DEBUG_OVERLAY_MODE_JITTER_ACCUMULATE as Qualcomm's guide asks. */
template <class D> void adg_fill_anf(D &d, const adg_frame &f) { d.jitterOffset.x = f.jitter.px; d.jitterOffset.y = f.jitter.py; }

/* ── Intel XeSS (xess_d3d11.h, xess_d3d12.h, xess_vk.h, xefg_swapchain.h) ───────────────────────────────────────── */
/** xess_d3d11/d3d12/vk_execute_params_t. Also call xessSetVelocityScale(context, adg_motion_px_x(f), adg_motion_px_y(f)). */
template <class D> void adg_fill_xess(D &d, const adg_frame &f) {
    d.jitterOffsetX = f.jitter.px; d.jitterOffsetY = f.jitter.py;
    d.exposureScale = 1.0f; d.resetHistory = f.reset ? 1u : 0u;
    d.inputWidth = f.render_w; d.inputHeight = f.render_h;
}
/** Bits of xess_init_flags_t. */
AD_INLINE uint32_t adg_xess_flags(const adg_frame &f, bool auto_exposure) {
    return (f.reverse_z ? 1u << 1 : 0u) | (f.hdr ? 0u : 1u << 6) | (auto_exposure ? 1u << 8 : 0u);
}
/** xefg_swapchain_frame_constant_data_t. Both matrices column-major for column vectors (OpenGL style) and without jitter;
 *  XeSS stores the row-vector form row by row, which is the same sequence of 16 floats. */
template <class D> void adg_fill_xess_framegen(D &d, const adg_frame &f, const float view16[16], const float proj16[16]) {
    for (int i = 0; i < 16; i++) { d.viewMatrix[i] = view16[i]; d.projectionMatrix[i] = proj16[i]; }
    d.jitterOffsetX = f.jitter.px; d.jitterOffsetY = f.jitter.py;
    d.motionVectorScaleX = adg_motion_px_x(f); d.motionVectorScaleY = adg_motion_px_y(f);
    d.resetHistory = f.reset ? 1u : 0u; d.frameRenderTime = f.frame_ms;
}

/* ── NVIDIA DLSS (NGX helpers, or Streamline) ───────────────────────────────────────────────────────────────────── */
/** NVSDK_NGX_D3D11/D3D12/VK_DLSS_Eval_Params. */
template <class D> void adg_fill_dlss(D &d, const adg_frame &f) {
    d.InJitterOffsetX = f.jitter.px; d.InJitterOffsetY = f.jitter.py;
    d.InRenderSubrectDimensions.Width = f.render_w; d.InRenderSubrectDimensions.Height = f.render_h;
    d.InReset = f.reset ? 1 : 0;
    d.InMVScaleX = adg_motion_px_x(f); d.InMVScaleY = adg_motion_px_y(f);
    d.InPreExposure = adg_or_one(f.pre_exposure); d.InFrameTimeDeltaInMsec = f.frame_ms;
}
/** Bits of NVSDK_NGX_DLSS_Feature_Flags, for motion vectors of the render size without jitter. */
AD_INLINE int adg_dlss_flags(const adg_frame &f, bool auto_exposure) {
    return (f.hdr ? 1 << 0 : 0) | 1 << 1 | (f.reverse_z ? 1 << 3 : 0) | (auto_exposure ? 1 << 6 : 0);
}
/**
 * sl::Constants, needed by DLSS Super Resolution and Frame Generation through Streamline. `Bool` is sl::Boolean.
 * The matrices are column-major for column vectors and have no jitter. Returns false when one has no inverse.
 */
template <class Bool, class D>
bool adg_fill_streamline(D &d, const adg_frame &f, const float proj16[16], const float view_proj16[16],
                         const float prev_view_proj16[16], const adg_camera_axes &camera, bool camera_motion_in_vectors) {
    float inv_proj[16], inv_vp[16], to_prev[16], from_prev[16];
    if (!adg_mat4_inverse(proj16, inv_proj) || !adg_mat4_inverse(view_proj16, inv_vp)) return false;
    adg__mul4(to_prev, prev_view_proj16, inv_vp);
    if (!adg_mat4_inverse(to_prev, from_prev)) return false;
    static_assert(sizeof d.cameraViewToClip == 16 * sizeof(float), "4x4 floats");
    for (int r = 0; r < 4; r++) {
        const float *a = proj16 + r * 4, *b = inv_proj + r * 4, *c = to_prev + r * 4, *e = from_prev + r * 4;
        d.cameraViewToClip[(uint32_t)r].x = a[0]; d.cameraViewToClip[(uint32_t)r].y = a[1]; d.cameraViewToClip[(uint32_t)r].z = a[2]; d.cameraViewToClip[(uint32_t)r].w = a[3];
        d.clipToCameraView[(uint32_t)r].x = b[0]; d.clipToCameraView[(uint32_t)r].y = b[1]; d.clipToCameraView[(uint32_t)r].z = b[2]; d.clipToCameraView[(uint32_t)r].w = b[3];
        d.clipToPrevClip[(uint32_t)r].x = c[0]; d.clipToPrevClip[(uint32_t)r].y = c[1]; d.clipToPrevClip[(uint32_t)r].z = c[2]; d.clipToPrevClip[(uint32_t)r].w = c[3];
        d.prevClipToClip[(uint32_t)r].x = e[0]; d.prevClipToClip[(uint32_t)r].y = e[1]; d.prevClipToClip[(uint32_t)r].z = e[2]; d.prevClipToClip[(uint32_t)r].w = e[3];
    }
    d.jitterOffset.x = f.jitter.px; d.jitterOffset.y = f.jitter.py;
    d.mvecScale.x = f.motion_to_uv_x; d.mvecScale.y = f.motion_to_uv_y; /* pixels / render size, as NVIDIA's guide says */
    d.cameraPinholeOffset.x = 0.0f; d.cameraPinholeOffset.y = 0.0f;
    d.cameraPos.x = camera.position[0]; d.cameraPos.y = camera.position[1]; d.cameraPos.z = camera.position[2];
    d.cameraUp.x = camera.up[0]; d.cameraUp.y = camera.up[1]; d.cameraUp.z = camera.up[2];
    d.cameraRight.x = camera.right[0]; d.cameraRight.y = camera.right[1]; d.cameraRight.z = camera.right[2];
    d.cameraFwd.x = camera.forward[0]; d.cameraFwd.y = camera.forward[1]; d.cameraFwd.z = camera.forward[2];
    d.cameraNear = f.near_z; d.cameraFar = adg_far_or_max(f); d.cameraFOV = f.vfov_rad;
    d.cameraAspectRatio = f.display_h ? (float)f.display_w / (float)f.display_h : 1.0f;
    d.depthInverted = static_cast<Bool>(f.reverse_z ? 1 : 0);
    d.cameraMotionIncluded = static_cast<Bool>(camera_motion_in_vectors ? 1 : 0);
    d.motionVectors3D = static_cast<Bool>(0);
    d.reset = static_cast<Bool>(f.reset ? 1 : 0);
    return true;
}

/* ── Apple MetalFX (Objective-C++) ──────────────────────────────────────────────────────────────────────────────── */
#ifdef __OBJC__
/** id<MTLFXTemporalScaler> (iOS 16, macOS 13). */
template <class S> void adg_fill_metalfx_scaler(S scaler, const adg_frame &f) {
    scaler.inputContentWidth = f.render_w; scaler.inputContentHeight = f.render_h;
    scaler.jitterOffsetX = f.jitter.px; scaler.jitterOffsetY = f.jitter.py;
    scaler.motionVectorScaleX = adg_motion_px_x(f); scaler.motionVectorScaleY = adg_motion_px_y(f);
    scaler.preExposure = adg_or_one(f.pre_exposure);
    scaler.depthReversed = f.reverse_z != 0; scaler.reset = f.reset != 0;
}
/** id<MTLFXFrameInterpolator> (iOS 26, macOS 26). Apple takes degrees and seconds here. */
template <class S> void adg_fill_metalfx_interpolator(S it, const adg_frame &f) {
    it.jitterOffsetX = f.jitter.px; it.jitterOffsetY = f.jitter.py;
    it.motionVectorScaleX = adg_motion_px_x(f); it.motionVectorScaleY = adg_motion_px_y(f);
    it.deltaTime = f.frame_ms / 1000.0f; it.fieldOfView = f.vfov_rad * 57.29577951f;
    it.nearPlane = f.near_z; it.farPlane = adg_far_or_max(f);
    it.aspectRatio = f.display_h ? (float)f.display_w / (float)f.display_h : 1.0f;
    it.depthReversed = f.reverse_z != 0; it.shouldResetHistory = f.reset != 0;
}
#endif

} /* namespace appdimens */
#endif /* APPDIMENS_ADAPTERS_H */
