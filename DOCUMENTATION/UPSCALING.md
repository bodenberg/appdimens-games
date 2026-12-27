# Upscaling, downscaling and frame generation

**Rule #1:** render the 3D scene at the *render* resolution, but size and draw the HUD at the *display* resolution. Build the
AppDimens snapshot from the display size, never from the render size.

What the library gives you, on phones as well as on computers:

- **Shaders that run on any GPU**: FSR 1 and SGSR 1 (one image in, no motion vectors), SGSR 2 (temporal), an area filter for
  supersampling, and frame interpolation. No SDK and no download.
- **The decisions around any upscaler**, its own or a vendor's: which one suits the GPU, the render size of each preset, mip
  bias, jitter, how many frames to generate, at which even rate to run, and what to lower when the GPU is late or hot.
- **Adapters for the vendors' SDKs** (C++), which fill their structures from one description of the frame. The SDKs are not
  included: you add the ones you want, under their licences.

## What exists for each GPU

| Technique | Upscaling | Frame generation | GPUs and APIs | Licence | In this repository |
|---|---|---|---|---|---|
| FSR 1 | spatial | – | any | MIT | **shader** |
| Snapdragon GSR 1 | spatial | – | any, made for phones | BSD-3 | **shader** |
| Snapdragon GSR 2 | temporal | – | any, made for phones | BSD-3 | **shader** (2-pass fragment version) |
| AppDimens interpolation | – | 2x to 4x | any | Apache-2.0 | **shader** |
| AMD FSR 2, 3 and 4 (FSR SDK 2.4) | temporal, ML from FSR 4 | yes, also ML | SDK 2.4: Direct3D 12. FSR 2 and 3.1 also have Vulkan versions | headers MIT, binaries redistributable | adapter |
| NVIDIA DLSS (NGX or Streamline) | temporal, ML | yes, up to 6x on the newest GPUs | GeForce RTX; Direct3D 11/12, Vulkan (generation: not Direct3D 11) | NVIDIA RTX SDKs licence | adapter |
| Intel XeSS | temporal, ML | yes, needs XeLL | any GPU with Shader Model 6.4; upscaling on Direct3D 11/12 and Vulkan, generation on Direct3D 12 | headers MIT, binaries Intel Simplified Software License | adapter |
| Apple MetalFX | spatial, temporal | yes, iOS, iPadOS and macOS 26 | Apple GPUs, Metal | part of the system | adapter |
| Arm ASR | temporal | – | any; Vulkan, OpenGL ES 3.2 | MIT | adapter |
| Arm NSS and NFRU | ML, 2x | yes, one frame | Vulkan with the Arm tensor extensions (Arm GPUs with neural accelerators) | MIT | adapter |
| Qualcomm Adreno Neural Fusion | ML, 2x | yes, one frame | Vulkan, Snapdragon 8 Elite Gen 6 and newer | headers BSD-3, library under Qualcomm's licence | adapter |
| TSR, STP, PSSR | temporal | – | Unreal, Unity, PlayStation 5 Pro | part of the engine or console | presets |

As of December 2026; sources at the end. `adg_upscaler_supports_api` and `adg_framegen_supports_api` answer the API column.
They never replace the vendor's own check on the player's machine.

```c
adg_device d = {0};
d.vendor = adg_gpu_vendor_from_id(vendor_id);         /* or adg_gpu_vendor_from_name(GL_RENDERER) */
d.api = ADG_GFX_VULKAN;
d.motion_vectors = 1;
d.low_power = is_phone;
d.upscalers = ADG_BIT(ADG_UPSCALER_SGSR2) | (dlss_ok ? ADG_BIT(ADG_UPSCALER_DLSS) : 0);  /* what you ship AND works here */
d.framegens = ADG_BIT(ADG_FG_BUILTIN) | (dlssg_ok ? ADG_BIT(ADG_FG_DLSS) : 0);
adg_upscaler u = adg_pick_upscaler(&d);               /* the GPU maker's own first, then the others, then spatial */
adg_framegen g = adg_pick_framegen(&d);
```

Which one for which game: 2D and pixel art need none (use `ADG_VIEW_INTEGER`, and the area filter to shrink); a light 3D
phone game does well with SGSR 1; anything with motion vectors gains the most from a temporal one. Competitive shooters
usually prefer upscaling **without** generated frames, because generation adds delay.

## Presets (per-axis display/render ratio)

| Preset | FSR 2/3 | DLSS | XeSS 1.3+ | FSR 1 / SGSR 1 | SGSR 2 / Arm ASR | MetalFX | TSR / PSSR |
|---|---|---|---|---|---|---|---|
| Native AA / DLAA | 1.0 | 1.0 | 1.0 | – | 1.0 | 1.0 | 1.0 |
| Ultra Quality+ | – | – | 1.3 | – | – | – | – |
| Ultra Quality | – | – | 1.5 | 1.3 | – | 1.3 | – |
| Quality | 1.5 | 1.5 | 1.7 | 1.5 | 1.5 | 1.5 | 1.5 |
| Balanced | 1.7 | 1.724 | 2.0 | 1.7 | 1.7 | 1.7 | 1.7 |
| Performance | 2.0 | 2.0 | 2.3 | 2.0 | 2.0 | 2.0 | 2.0 |
| Ultra Performance | 3.0 | 3.0 | 3.0 | – | – | 3.0 | 3.0 |

Arm NSS offers 1.5 and 2.0, Adreno Neural Fusion only 2.0. A preset that a technique does not have falls back to the nearest
one (`adg_upscale_ratio`). When you link an SDK, prefer its own query. DLSS Balanced at 4K gives 2227×1253.

`adg_supersample_size(w, h, 1.5f, max_texture)` gives the larger size for supersampling; the area filter shrinks the result
without the shimmer that a bilinear filter leaves.

## Jitter, motion vectors and mip bias

- `adg_upscale_jitter(frame, render_w, render_h, display_w)` is Halton(2,3) with `8 × (display/render)²` phases. Give `px` and
  `py` to the upscaler and call **`adg_apply_jitter(api, projection, row_major, &j)`** on the matrix.
  Earlier versions of this page said to add `clip_x` and `clip_y` to `proj[8]` and `proj[9]`. With right-handed matrices
  (OpenGL, Godot, most Vulkan code) that moves the image the wrong way and makes temporal upscalers blurry.
- Motion vectors go from the current position to the previous one. `motion_to_uv_x/y` in `adg_frame` says how to turn your
  texture into units of the image, +Y down; from there the adapters derive the scale that each SDK wants.
- `adg_upscale_mip_bias()`: `log2(render/display) − 1` for temporal upscalers, `log2(render/display)` for spatial ones and
  XeSS. Set it on the samplers of the materials.

## Frame generation

A generated frame sits between two rendered ones, so the newest rendered frame has to wait: more smoothness for more delay.
The plan says whether that is worth it.

```c
/* 62 fps with the generator running, on a 120 Hz screen: render 60, show 120. At 30 fps it says no. */
adg_framegen_plan plan = adg_plan_framegen(62, 120, adg_framegen_max_multiplier(g), 0 /* at least 40 */, 0 /* no VRR */);
if (plan.multiplier > 1) { /* cap the game at plan.render_fps, show k = 1 … multiplier at adg_present_time_ns() */ }
```

- `render_fps` must be measured **with** the generator on, because it costs GPU time as well.
- After a camera cut, a resize or a hitch call `adg_should_skip_generation()` and show the rendered frame.
- Draw the HUD after interpolating, on every shown frame. Interpolated HUDs smear.
- Even pacing matters more than the rate. Present with `EGL_ANDROID_presentation_time` or `VK_GOOGLE_display_timing` on
  Android, or leave it to the swapchain of the vendor.

## GPU time and heat: the governor

```c
adg_governor gov;
adg_governor_init(&gov, 120 /* Hz */, 60 /* fps */, 30 /* at least */, 0.5f, 1.0f);
adg_governor_thermal(&gov, headroom);                    /* Android: getThermalHeadroom(10), at most every 10 s */
float scale = adg_governor_update(&gov, last_gpu_ms);    /* per-axis render scale; gov.fps is the rate to run at */
adg_render_size r = adg_render_size_for_scale(display_w, display_h, scale / ratio);
```

It lowers the resolution first, and the rate only when the lowest resolution is still too slow, always to a rate that divides
the refresh rate evenly. Above a headroom of 0.85 it saves power before the system throttles. `adg_dynres` is the resolution
part alone. Keep one texture of the largest size and draw into a corner of it: every shader here takes the size of the image
and the size of the texture, so changing the scale allocates nothing.

## Ready-made renderers

**OpenGL 3.3, OpenGL ES 3.0 and WebGL 2, C or C++** (`appdimens/gl_frame.h`, header only, include your loader first):

```c
adg_gl gl; if (!adg_gl_init(&gl, "#version 300 es\n")) puts(gl.error);
adg_gl_spatial(&gl, ADG_UPSCALER_SGSR, color, rw, rh, tex_w, tex_h, fbo, 0, 0, w, h, 0.3f /* sharpness */);

GLuint out = adg_gl_temporal(&gl, &frame, reprojection, still, color, depth, motion);     /* SGSR 2 */
adg_gl_interpolate_begin(&gl, &frame, motion);
adg_gl_interpolate(&gl, &frame, 0.5f, previous, current, motion, depth, fbo, 0, 0, w, h);  /* one generated frame */
```

**Android, Kotlin** (`io.github.bodenberg:appdimens-games-graphics`): `GlFrame` has the same functions, `GpuTimer` measures the
GPU, `ThermalMonitor` reads the temperature, and `FramePlan`, `FrameGovernor`, `GraphicsDevice` decide.

**Vulkan**: `native/shaders/vulkan/*.frag` compile with glslc; the parameters are one push constant of 128 bytes, filled by
`adg_params_spatial`, `adg_params_temporal`, `adg_params_interpolate`…

**.NET**: `GameShaders` has the GLSL sources, `ShaderParameters` the values.

**Vendors' SDKs, C++** (`appdimens/adapters.h`): include the SDK, then the adapter.

```cpp
ffxDispatchDescUpscale d{}; d.header.type = FFX_API_DISPATCH_DESC_TYPE_UPSCALE;
adg_fill_fsr_upscale(d, frame);                       // FSR
adg_fill_xess(exec_params, frame);                    // XeSS
adg_fill_dlss(eval_params, frame);                    // DLSS through NGX
```

Textures, contexts and barriers stay yours. The CI compiles the adapters against the real headers of every SDK in the table;
it has no such GPUs, so test them on the hardware you support.

## Engines

| Engine | Upscaling | Governor | Frame generation |
|---|---|---|---|
| Unity | `AppDimensUpscaling.ApplyToPipeline(Upscaler.Dlss, UpscaleQuality.Quality)` sets URP's `renderScale`; the pipeline or the vendor's package upscales | `AppDimensFrameGovernor` component | `FramePlan.Create`, plus the vendor's package |
| Unreal | `ApplyUpscalerPreset(TSR, Quality)`; `PickUpscaler` among the plugins you enable | the engine's `r.DynamicRes.*`, or `adg_governor` as in the example | `PlanFrameGeneration` and `ApplyFramePlan`, plus the vendor's plugin |
| Godot | `configure_3d_scaling(viewport, FSR2, QUALITY)`; Godot has FSR 1, FSR 2 and, on Apple, MetalFX, in Forward+ | `AppDimensFrameGovernor.apply(viewport)` | `AppDimensGraphics.plan_frame_gen`, for an extension that generates |

Complete programs: [C++](../native/examples/showcase), [Android](../android/sample), [.NET](../dotnet/AppDimens.Games.Showcase),
[Godot](../engines/godot/showcase), [Unity](../engines/unity/demo), [Unreal](../engines/unreal/Demo).

## Licences

FSR 1 and SGSR carry notices that must reach your players: [`native/shaders/licenses`](../native/shaders/licenses). The Android
artifact and the NuGet package already contain them. The binaries of DLSS, FSR 4, XeSS and Adreno Neural Fusion have their own
terms, which is why they are not here; read them before you ship.

## Sources

[AMD FSR SDK](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK) · [NVIDIA DLSS](https://github.com/NVIDIA/DLSS) and
[Streamline](https://github.com/NVIDIA-RTX/Streamline) · [Intel XeSS](https://github.com/intel/xess) ·
[Apple MetalFX](https://developer.apple.com/documentation/metalfx) ·
[Snapdragon GSR](https://github.com/SnapdragonStudios/snapdragon-gsr) · [Arm ASR](https://github.com/arm/accuracy-super-resolution) ·
[Android thermal headroom](https://developer.android.com/games/optimize/adpf/thermal)
