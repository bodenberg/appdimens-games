## Answers the AppDimens conformance kit with the public API of the addon. <hub> is a checkout of github.com/bodenberg/appdimens:
##   python3 <hub>/conformance/run.py -- godot --headless --path engines/godot -s tests/conformance/adapter.gd --
extends SceneTree

const STRATEGIES := ["scaled", "auto", "percent", "power", "fluid", "interpolated", "logarithmic", "diagonal", "perimeter", "fit", "fill", "density"]
const QUALIFIERS := ["SMALL_WIDTH", "HEIGHT", "WIDTH"]
const INVERTERS := ["DEFAULT", "PH_TO_LW", "PW_TO_LH", "LH_TO_PW", "LW_TO_PH", "SW_TO_LH", "SW_TO_LW", "SW_TO_PH", "SW_TO_PW"]
const DEVICES := ["phone", "tablet", "desktop", "tv", "watch", "car", "vr"]
const KINDS := ["dp", "sp", "em"]

var loaded := ""
var autoload: Node

func _initialize() -> void:
	process_frame.connect(_run, CONNECT_ONE_SHOT)  # the autoload exists from the first frame on

func _run() -> void:
	autoload = root.get_node("AppDimens")
	var args := OS.get_cmdline_user_args()
	var requests := FileAccess.open(args[0], FileAccess.READ)
	var answers := FileAccess.open(args[1], FileAccess.WRITE)
	while requests.get_position() < requests.get_length():
		var request: Dictionary = JSON.parse_string(requests.get_line())
		var out := answer(request.op, request["in"])
		out["id"] = request.id
		answers.store_line(JSON.stringify(out, "", false, true))
	answers.close()
	quit(0)

func value(v: float) -> Dictionary:
	return {"value": v} if is_finite(v) else {"nonFinite": true}

func screen(s: Dictionary) -> AppDimensMetrics:
	return AppDimensMetrics.new(s.width, s.height, s.density, s.fontScale, s.multiWindow, 0.0, 0, s.smallestWidth,
		AppDimensMetrics.Orientation.LANDSCAPE if s.landscape else AppDimensMetrics.Orientation.PORTRAIT, DEVICES.find(s.device))

func physical(c: Dictionary, to: String) -> float:
	var m := AppDimensMetrics.new(300, 533, c.density, c.fontScale, false, c.ppi)
	return m.call(c.unit if to == "dp" else c.unit + "_" + to, c.value)

func answer(op: String, c: Dictionary) -> Dictionary:
	var m: AppDimensMetrics = screen(c.screen) if c.has("screen") else null
	match op:
		"factor":
			var s := STRATEGIES.find(c.strategy)
			var q := QUALIFIERS.find(c.qualifier)
			var inv := INVERTERS.find(c.inverter)
			if c.sensitivity != null:
				return value(m.compute_factor(s, q, inv, c.ignoreMultiWindow, c.aspectRatio, c.sensitivity))
			for v in 11:  # the precomputed table where the pair (axis, inverter) has a slot: it is what every token reads
				if AppDimensMetrics._VQ[v] == q and AppDimensMetrics._VINV[v] == inv:
					return value(m.factor(s, AppDimensMetrics.slot(v, c.aspectRatio, c.ignoreMultiWindow)))
			return value(m.compute_factor(s, q, inv, c.ignoreMultiWindow, c.aspectRatio))
		"name":
			var resolved := m.resolve(c.name, c.base)
			if autoload.has_method(c.name):  # AppDimens.hdpLw(64)
				autoload.metrics = m
				var called: float = autoload.call(c.name, c.base)
				if called != resolved:
					return {"error": "AppDimens.%s gives %s and resolve() %s" % [c.name, called, resolved]}
			return value(resolved) if not AppDimensMetrics.parse_token(c.name).is_empty() else {"unsupported": "token " + c.name}
		"size":
			var s := STRATEGIES.find(c.strategy)
			var r := m.sp(s, 0, c.base) if c.kind == "sp" else m.dp(s, 0, c.base)
			return value(r * m.density if c.px else r)
		"space":
			return value(m.space_w(c.percent) if c.axis == "WIDTH" else (m.space_h(c.percent) if c.axis == "HEIGHT" else m.space_sw(c.percent)))
		"unit":
			return value(physical(c, c.to))
		"radius":
			var v: float = c.value if c.unit == "dp" else physical(c, "dp")
			return value(AppDimensMetrics.radius_from_diameter(v) if c.from == "diameter" else AppDimensMetrics.radius_from_circumference(v))
		"resize":
			return value(AppDimensMetrics.resize_fit(c.min, c.max, c.step, func(x: float) -> bool: return x <= c.limit))
		"resizeSteps":
			var steps := AppDimensMetrics.resize_steps(c.min, c.max, c.step)
			return {"count": steps.size(), "first": steps[0], "last": steps[-1]}
		"expression":
			var f := AppDimensStrategy.formula(c.formula)
			return value(f.resolve(m).scale(c.base)) if f != null else {"error": true}
		"document":
			AppDimensStrategy.reset()
			loaded = ""
			return {"accepted": AppDimensStrategy.load_json(c.document)}
		"custom":
			if loaded != c.document:
				AppDimensStrategy.reset()
				if not AppDimensStrategy.load_json(c.document):
					return {"error": AppDimensStrategy.last_error}
				loaded = c.document
			var r := AppDimensStrategy.find(c.strategy).resolve(m)
			return {"factor": r.factor, "dp": r.scale(c.base), "spDp": r.scale_text(c.base), "rules": Array(r.applied_rules)}
	return {"unsupported": op}
