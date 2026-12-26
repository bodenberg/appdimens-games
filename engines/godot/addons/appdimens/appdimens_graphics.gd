## AppDimens Graphics for Godot 4 — which upscaler and frame generator fit the device, frame generation plan and pacing.
## Same decisions as native/include/appdimens/graphics.h. Godot renders FSR 1, FSR 2 and MetalFX by itself (see
## AppDimensGames.configure_3d_scaling); the other techniques need an extension that links the vendor's SDK.
class_name AppDimensGraphics
extends RefCounted

enum Vendor { UNKNOWN, AMD, NVIDIA, INTEL, QUALCOMM, ARM, APPLE, IMAGINATION, SAMSUNG }
enum Api { OPENGL, OPENGL_ES, WEBGL, VULKAN, D3D11, D3D12, METAL, WEBGPU }
enum FrameGen { NONE, FSR, DLSS, XESS, METALFX, ADRENO_NEURAL_FUSION, ARM_NFRU, BUILT_IN }

const _U := AppDimensGames.Upscaler
const _OWN := [[], [_U.FSR3, _U.FSR2], [_U.DLSS], [_U.XESS], [_U.ADRENO_NEURAL_FUSION, _U.SGSR2], [_U.ARM_NSS, _U.ARM_ASR],
	[_U.METALFX], [_U.ARM_ASR, _U.SGSR2], [_U.ARM_ASR, _U.SGSR2]]
const _DESKTOP := [_U.PSSR, _U.FSR3, _U.XESS, _U.TSR, _U.FSR2, _U.ARM_ASR, _U.SGSR2, _U.FSR1, _U.SGSR]
const _MOBILE := [_U.ARM_ASR, _U.SGSR2, _U.FSR3, _U.FSR2, _U.XESS, _U.TSR, _U.SGSR, _U.FSR1]

## What Godot 4 can render without an extension, as a bit mask for `pick_upscaler`.
static func engine_upscalers() -> int:
	if not has_forward_plus():
		return 0
	var mask := 1 << _U.FSR1 | 1 << _U.FSR2
	if ClassDB.class_has_integer_constant("Viewport", "SCALING_3D_MODE_METALFX_TEMPORAL") and current_api() == Api.METAL:
		mask |= 1 << _U.METALFX
	return mask

## Godot has FSR and MetalFX in the Forward+ renderer only; Mobile and Compatibility scale the 3D with a bilinear filter.
static func has_forward_plus() -> bool:
	if RenderingServer.get_rendering_device() == null:
		return false
	if RenderingServer.has_method("get_current_rendering_method"): # Godot 4.4 and later
		return RenderingServer.call("get_current_rendering_method") == "forward_plus"
	return ProjectSettings.get_setting_with_override("rendering/renderer/rendering_method") == "forward_plus"

static func current_vendor() -> int:
	return vendor_from_name(RenderingServer.get_video_adapter_name() + " " + RenderingServer.get_video_adapter_vendor())

static func current_api() -> int:
	var driver := ""
	if RenderingServer.has_method("get_current_rendering_driver_name"): # Godot 4.4 and later
		driver = RenderingServer.call("get_current_rendering_driver_name")
	elif RenderingServer.get_rendering_device() != null:
		driver = str(ProjectSettings.get_setting_with_override("rendering/rendering_device/driver"))
	match driver:
		"vulkan": return Api.VULKAN
		"d3d12": return Api.D3D12
		"metal": return Api.METAL
	if OS.has_feature("web"):
		return Api.WEBGL
	return Api.OPENGL_ES if OS.has_feature("mobile") else Api.OPENGL

static func vendor_from_name(gpu_name: String) -> int:
	var n := gpu_name.to_lower()
	for pair in [["adreno", Vendor.QUALCOMM], ["qualcomm", Vendor.QUALCOMM], ["xclipse", Vendor.SAMSUNG], ["samsung", Vendor.SAMSUNG],
			["mali", Vendor.ARM], ["immortalis", Vendor.ARM], ["powervr", Vendor.IMAGINATION], ["imagination", Vendor.IMAGINATION],
			["nvidia", Vendor.NVIDIA], ["geforce", Vendor.NVIDIA], ["tegra", Vendor.NVIDIA], ["intel", Vendor.INTEL],
			["radeon", Vendor.AMD], ["amd ", Vendor.AMD], ["apple", Vendor.APPLE]]:
		if n.contains(pair[0]):
			return pair[1]
	return Vendor.UNKNOWN

## True when the technique can exist for this API at all; it does not replace the vendor's own runtime check.
static func upscaler_supports(upscaler: int, api: int) -> bool:
	match upscaler:
		_U.FSR2, _U.FSR3: return api == Api.D3D12 or api == Api.VULKAN
		_U.DLSS, _U.XESS: return api == Api.D3D11 or api == Api.D3D12 or api == Api.VULKAN
		_U.METALFX: return api == Api.METAL
		_U.ARM_ASR: return api == Api.VULKAN or api == Api.OPENGL_ES
		_U.ARM_NSS, _U.ADRENO_NEURAL_FUSION: return api == Api.VULKAN
	return upscaler >= 0 and upscaler <= _U.ADRENO_NEURAL_FUSION

static func frame_gen_supports(generator: int, api: int) -> bool:
	match generator:
		FrameGen.NONE, FrameGen.BUILT_IN: return true
		FrameGen.FSR, FrameGen.DLSS: return api == Api.D3D12 or api == Api.VULKAN
		FrameGen.XESS: return api == Api.D3D12
		FrameGen.METALFX: return api == Api.METAL
		FrameGen.ADRENO_NEURAL_FUSION, FrameGen.ARM_NFRU: return api == Api.VULKAN
	return false

## Best upscaler among those in the bit mask `available` (1 << Upscaler.X): the GPU maker's own first, then cross-vendor
## temporal ones, then spatial. `low_power` is for phones, tablets and handhelds.
static func pick_upscaler(vendor: int, api: int, available: int, motion_vectors := true, low_power := false) -> int:
	var own: Array = _OWN[vendor] if vendor >= 0 and vendor < _OWN.size() else []
	for u in own + (_MOBILE if low_power else _DESKTOP):
		if available & (1 << u) and upscaler_supports(u, api) and (motion_vectors or not AppDimensGames.is_temporal(u)):
			return u
	return _U.NONE

## Best frame generator among those in the bit mask `available` (1 << FrameGen.X). All of them need motion vectors.
static func pick_frame_gen(vendor: int, api: int, available: int, motion_vectors := true) -> int:
	if not motion_vectors:
		return FrameGen.NONE
	var order: Array = [FrameGen.XESS, FrameGen.FSR, FrameGen.BUILT_IN] if vendor == Vendor.INTEL else [FrameGen.FSR, FrameGen.XESS, FrameGen.BUILT_IN]
	match vendor:
		Vendor.NVIDIA: order.push_front(FrameGen.DLSS)
		Vendor.APPLE: order.push_front(FrameGen.METALFX)
		Vendor.QUALCOMM: order.push_front(FrameGen.ADRENO_NEURAL_FUSION)
		Vendor.ARM: order.push_front(FrameGen.ARM_NFRU)
	for g in order:
		if available & (1 << g) and frame_gen_supports(g, api):
			return g
	return FrameGen.NONE

## Highest rate up to `achievable_fps` that divides the refresh rate evenly (120 Hz: 120, 60, 40, 30). Use it for Engine.max_fps.
static func paced_fps(refresh_hz: float, achievable_fps: float, min_fps := 30.0) -> float:
	if refresh_hz <= 0.0:
		return maxf(achievable_fps, 0.0)
	var best := refresh_hz
	for n in range(1, 241):
		var f := refresh_hz / n
		if n > 1 and f < min_fps - 0.01:
			break
		best = f
		if f <= achievable_fps * 1.005:
			break
	return best

## Frame generation plan: {multiplier, render_fps, display_fps, present_interval_ms, added_latency_ms}. `render_fps` is what the
## game sustains with the generator running. `min_render_fps` 0 means 40; below it interpolation costs more than it gives.
static func plan_frame_gen(render_fps: float, refresh_hz: float, max_multiplier: int, min_render_fps := 0.0, vrr := false) -> Dictionary:
	var lowest := min_render_fps if min_render_fps > 0.0 else 40.0
	render_fps = maxf(render_fps, 0.0)
	if refresh_hz <= 0.0:
		refresh_hz = render_fps
	var multiplier := 1
	var rate := minf(render_fps, refresh_hz) if vrr else paced_fps(refresh_hz, render_fps, 1.0)
	for m in range(2, max_multiplier + 1):
		var r := minf(render_fps, refresh_hz / m)
		if not vrr:
			r = paced_fps(refresh_hz, r * m, 1.0) / m
		if r >= lowest - 0.01 and r * m > rate * multiplier * 1.01:
			multiplier = m
			rate = r
	var shown := rate * multiplier
	var interval := 1000.0 / shown if shown > 0.0 else 0.0
	return {"multiplier": multiplier, "render_fps": rate, "display_fps": shown, "present_interval_ms": interval, "added_latency_ms": interval * (multiplier - 1)}
