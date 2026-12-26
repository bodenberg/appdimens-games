## GPU time and temperature → 3D render scale and frame rate, with the behaviour of adg_governor in graphics.h.
## Resolution reacts first; the rate goes down one even step of the refresh rate only when the lowest scale is not enough.
##
##     var governor := AppDimensFrameGovernor.new(DisplayServer.screen_get_refresh_rate(), 60.0)
##     func _ready(): RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), true)
##     func _process(_delta): governor.apply(get_viewport())
class_name AppDimensFrameGovernor
extends RefCounted

const SMOOTHING := 0.2
const HEADROOM := 0.92
const STEP := 1.0 / 64.0

var fps: float          ## Rate to run at now.
var scale: float        ## Per-axis render scale.
var thermal := 0.0      ## Last headroom: 0 = cool, 1 = the device throttles.
var relief := 1.0       ## 1 = full budget; lower while the device is hot.
var _refresh: float
var _target: float
var _min_fps: float
var _min_scale: float
var _max_scale: float
var _average := 0.0
var _starving := 0
var _comfortable := 0

func _init(refresh_hz: float, target_fps: float, min_fps := 30.0, min_scale := 0.5, max_scale := 1.0) -> void:
	_refresh = refresh_hz if refresh_hz > 0.0 else 60.0
	_min_fps = min_fps if min_fps > 0.0 else 30.0
	_target = AppDimensGraphics.paced_fps(_refresh, target_fps if target_fps > 0.0 else _refresh, _min_fps)
	fps = _target
	_min_scale = min_scale
	_max_scale = max_scale
	scale = max_scale

## Measures the viewport and applies scale and rate. The viewport must have measure_render_time on.
func apply(viewport: Viewport) -> void:
	viewport.scaling_3d_scale = update(RenderingServer.viewport_get_measured_render_time_gpu(viewport.get_viewport_rid()))
	Engine.max_fps = roundi(fps)

## Android: PowerManager.getThermalHeadroom(10) from a plugin, at most once every 10 seconds. NaN is ignored.
func update_thermal(headroom: float) -> void:
	if not (headroom >= 0.0 and headroom < 100.0):
		return
	thermal = headroom
	relief = 1.0 if headroom < 0.85 else (1.0 - (headroom - 0.85) * 2.0 if headroom < 1.0 else 0.7)

func update(gpu_ms: float) -> float:
	if thermal >= 1.0 and fps >= _target * 0.995:
		_set_rate(_next_rate(false))
	var target_ms := 1000.0 / fps * relief
	if gpu_ms > 0.0 and gpu_ms < 1e6:
		_average = _average + SMOOTHING * (gpu_ms - _average) if _average > 0.0 else gpu_ms
		var want := scale * sqrt(target_ms * HEADROOM / _average)
		if want > scale:
			want = scale + (want - scale) * 0.25
		var q := floorf(clampf(want, _min_scale, _max_scale) / STEP + 0.5) * STEP
		if absf(q - scale) > STEP * 0.5:
			scale = q
		scale = clampf(scale, _min_scale, _max_scale)
	if _average <= 0.0:
		return scale
	if scale <= _min_scale + STEP * 0.5 and _average > target_ms:
		_comfortable = 0
		_starving += 1
		if _starving >= 30:
			_set_rate(_next_rate(false))
	else:
		var up := _next_rate(true)
		var s := (_min_scale + (_max_scale - _min_scale) * 0.25) / scale
		_starving = 0
		if up > fps and thermal < 0.85 and _average * s * s < 1000.0 / up * HEADROOM:
			_comfortable += 1
			if _comfortable >= 240:
				_set_rate(up)
		else:
			_comfortable = 0
	return scale

func _set_rate(value: float) -> void:
	fps = value
	_starving = 0
	_comfortable = 0

func _next_rate(up: bool) -> float:
	var last := _refresh
	for n in range(1, 241):
		var f := _refresh / n
		if f < _min_fps - 0.01:
			break
		if up:
			if f <= fps * 1.005:
				return last if last <= _target * 1.005 else fps
			last = f
		elif f < fps * 0.995:
			return f
	return fps
