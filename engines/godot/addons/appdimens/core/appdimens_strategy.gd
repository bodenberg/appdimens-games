## Custom scaling strategies: the same JSON document, formulas, built-ins and presets as every AppDimens library.
##   AppDimensStrategy.load_json(FileAccess.get_file_as_string("res://strategies.json"))   # false + last_error when refused
##   var hud := AppDimensStrategy.define("hud", {"axis": "min", "curve": {"type": "power", "exponent": 0.85}, "clamp": {"max": 2}})
##   var pad := AppDimensStrategy.formula("base * pow(sw / 360, 0.8)")
##   var wide := AppDimensStrategy.custom("wide", func(m: AppDimensMetrics) -> float: return clampf(m.width / 360.0, 0.85, 1.8))
##   AppDimens.cdp(64, hud)                      # live window; AppDimens.csp(18, "readableText") for text
## The registry is meant for one thread; resolve() keeps the last window, so share a strategy between threads only behind a lock.
## Format reference: https://github.com/bodenberg/appdimens/blob/main/DOCS/CUSTOM.md
class_name AppDimensStrategy
extends RefCounted

const BUILT_IN := {
	"scaled": {}, "power": {"curve": "power"}, "logarithmic": {"curve": "logarithmic"}, "interpolated": {"curve": "interpolated"},
	"diagonal": {"axis": "diagonal"}, "perimeter": {"axis": "perimeter"}, "fixed": {"curve": "constant"}}
const PRESETS := {
	"tabletFriendly": {"clamp": {"max": 1.8}, "rules": [{"name": "large", "when": {"device": ["tablet", "desktop"]},
		"set": {"curve": {"type": "power", "exponent": 0.5}}}]},
	"compactFirst": {"reference": {"width": 360, "height": 640}, "curve": "interpolated", "clamp": {"min": 0.9, "max": 1.4}},
	"tvSafe": {"rules": [{"name": "tv", "when": {"device": "tv"},
		"set": {"axis": "height", "reference": {"width": 960, "height": 540}, "clamp": {"min": 1, "max": 2}}}]},
	"wearable": {"rules": [{"name": "watch", "when": {"device": "watch"},
		"set": {"axis": "min", "reference": {"width": 192, "height": 192}, "clamp": {"min": 0.85, "max": 1.15}}}]},
	"gameHud": {"axis": "min", "curve": {"type": "power", "exponent": 0.85}, "aspectRatio": true, "clamp": {"min": 0.75, "max": 2.5},
		"fontScale": "ignore"},
	"readableText": {"curve": {"type": "logarithmic", "k": 0.4}, "fontScale": {"max": 1.3}}}

const _AXES := ["smallestwidth", "width", "height", "min", "max", "diagonal", "perimeter"]
const _DEVICES := ["phone", "tablet", "desktop", "tv", "watch", "car", "vr"]  # order of AppDimensMetrics.Device
const _CURVES := {"linear": ["", 0.0], "power": ["exponent", 0.75], "logarithmic": ["k", 0.4], "interpolated": ["t", 0.5], "constant": ["factor", 1.0]}
const _RANGES := ["smallestWidth", "width", "height", "aspectRatio"]
const _DEFAULTS := {"ref_w": 300.0, "ref_h": 533.0, "axis": 0, "curve": ["linear", 0.0], "multiplier": 1.0, "ar": false, "k": null,
	"min_f": null, "max_f": null, "min_v": null, "max_v": null, "font_max": INF, "ignore_mw": false, "formula": null}
const _MAX_FORMULAS := 256
const _MAX_JSON_DEPTH := 64

## Why the last load_json(), define() or formula() was refused.
static var last_error := ""
static var _registered := {}
static var _known := {}     # built-ins and presets, by lower-case id
static var _formulas := {}
static var _default: AppDimensStrategy = null

var id := ""
var _config := {}
var _rules: Array = []      # [name, condition, patch]
var _factor := Callable()
var _memo_metrics: AppDimensMetrics = null
var _memo: Resolved = null

## A strategy applied to one window: `factor`, then one multiplication per value unless a formula needs the value itself.
class Resolved extends RefCounted:
	var factor := 1.0
	var applied_rules := PackedStringArray()
	var axis_dp := 0.0
	var reference_dp := 0.0
	var _min: Variant = null
	var _max: Variant = null
	var _font := 1.0
	var _formula: AppDimensFormula = null
	var _coefficient := 1.0
	var _variables := PackedFloat64Array()

	## Scaled value in dp (REFERENCE mode: final px).
	func scale(base: float) -> float:
		if _formula != null and _formula.is_proportional():
			return base * _coefficient
		var out := base * factor
		if out != 0.0:  # the limits act on the magnitude; zero stays zero
			var size := absf(out)
			if _min != null and size < _min:
				size = _min
			if _max != null and size > _max:
				size = _max
			out = -size if out < 0.0 else size
		if _formula != null:
			_variables[AppDimensFormula.BASE] = base
			_variables[AppDimensFormula.SCALED] = out
			_variables[AppDimensFormula.FACTOR] = factor
			return _formula.evaluate(_variables)
		return out

	## Final text size: scale() × the font scale the strategy allows.
	func scale_text(base: float) -> float:
		return scale(base) * _font

# ── Creating and finding strategies ──

## Loads one strategy, an array of them or {"version", "default", "strategies"} and registers their ids.
## All or nothing: false (see last_error) leaves the registry as it was.
static func load_json(text: String) -> bool:
	var json := JSON.new()
	if json.parse(text) != OK:
		return _refuse("line %d: %s" % [json.get_error_line(), json.get_error_message()])
	var problem := _text_problem(text)
	if problem != "":
		return _refuse(problem)
	return load_data(json.data)

## Same as load_json() for data that is already parsed.
static func load_data(root: Variant) -> bool:
	var items: Variant = root
	var default_id: Variant = null
	if root is Dictionary:
		items = [root]
		if root.has("strategies"):
			if _is_number(root.get("version")) and root.version >= 2:
				return _refuse("unsupported version %s" % root.version)
			items = root.strategies
			default_id = root.get("default")
	if not items is Array:
		return _refuse("strategies must be an array")
	var raw := {}
	for item in items:
		if not item is Dictionary or not item.get("id") is String or item.id.strip_edges() == "":
			return _refuse("a strategy needs an id")
		if raw.has(item.id):
			return _refuse("the id '%s' is repeated" % item.id)
		raw[item.id] = item
	var built := {}
	for key in raw:
		if _build(key, raw, built, []) == null:
			return false
	var chosen: AppDimensStrategy = null
	if default_id is String:
		chosen = built.get(default_id)
		if chosen == null:
			chosen = _find_known(default_id)
		if chosen == null:
			return _refuse("unknown default '%s'" % default_id)
	_registered.merge(built, true)
	if chosen != null:
		_default = chosen
	last_error = ""
	return true

## Creates and registers a strategy from the fields of the JSON format; null (see last_error) when they are not valid.
static func define(strategy_id: String, fields := {}) -> AppDimensStrategy:
	var data := fields.duplicate()
	data["id"] = strategy_id
	var parent: Variant = data.get("extends")
	if parent is String and _registered.has(parent) and parent != strategy_id:  # code may also extend what is registered
		var s := _read(data, _registered[parent])
		if s == null or strategy_id.strip_edges() == "":
			_refuse(last_error if last_error != "" else "a strategy needs an id")
			return null
		_registered[strategy_id] = s
		return s
	return _registered[strategy_id] if load_data(data) else null

## The text is the value ("base * pow(sw / 360, 0.8)"). Shared per text; null (see last_error) when it does not parse.
static func formula(text: String) -> AppDimensStrategy:
	if _formulas.has(text):
		return _formulas[text]
	var parsed := AppDimensFormula.new(text)
	if parsed.error != "":
		_refuse(parsed.error)
		return null
	if _formulas.size() >= _MAX_FORMULAS:
		_formulas.clear()
	var s := AppDimensStrategy.new()
	s.id = "formula:" + text
	s._config = _DEFAULTS.duplicate()
	s._config.formula = parsed
	_formulas[text] = s
	return s

## Registers a factor written in GDScript; `factor` receives the AppDimensMetrics once per window.
static func custom(strategy_id: String, factor: Callable) -> AppDimensStrategy:
	if strategy_id.strip_edges() == "":
		_refuse("a strategy needs an id")
		return null
	var s := AppDimensStrategy.new()
	s.id = strategy_id
	s._config = _DEFAULTS.duplicate()
	s._factor = factor
	_registered[strategy_id] = s
	return s

## Registered, then built-in, then preset; null when there is none.
static func find(strategy_id: String) -> AppDimensStrategy:
	return _registered[strategy_id] if _registered.has(strategy_id) else _find_known(strategy_id)

## Strategy used when a call names none: "scaled" unless a document or set_default() chose another.
static func get_default() -> AppDimensStrategy:
	return _default if _default != null else _find_known("scaled")

static func set_default(strategy: AppDimensStrategy) -> void:
	_default = strategy

static func unregister(strategy_id: String) -> void:
	_registered.erase(strategy_id)

## Forgets every registered strategy, the default and the shared formulas.
static func reset() -> void:
	_registered.clear()
	_formulas.clear()
	_default = null
	last_error = ""

# ── Calculation ──

## Memoized per snapshot: the same AppDimensMetrics object is resolved once.
func resolve(m: AppDimensMetrics) -> Resolved:
	if _memo != null and is_same(m, _memo_metrics):
		return _memo
	var aspect := m.max_dim / m.min_dim if m.min_dim > 0.0 else 1.0
	var c := _config
	var r := Resolved.new()
	for k in _rules.size():
		if _matches(_rules[k][1], m, aspect):
			c = c.merged(_rules[k][2], true)
			r.applied_rules.append(_rules[k][0] if _rules[k][0] is String else "#%d" % k)
	r.axis_dp = _read_axis(c.axis, m.width, m.height, m.sw)
	r.reference_dp = _read_axis(c.axis, c.ref_w, c.ref_h, minf(c.ref_w, c.ref_h))
	var skip: bool = c.ignore_mw and m.multi_window
	if not skip:
		var needs_variables: bool = c.formula != null or c.curve[0] == "expression"
		if needs_variables:
			r._variables = _screen_variables(m, aspect, r.axis_dp, r.reference_dp, c.ref_w, c.ref_h)
		var f: float = float(_factor.call(m)) if _factor.is_valid() else _curve(c.curve, r)
		f *= c.multiplier
		if c.ar:
			f *= 1.0 + (AppDimensMetrics.SENSITIVITY if c.k == null else c.k) * log(aspect / AppDimensMetrics.REFERENCE_AR)
		if c.min_f != null:
			f = maxf(f, c.min_f)
		if c.max_f != null:
			f = minf(f, c.max_f)
		r.factor = f
		r._formula = c.formula
		if r._formula != null and r._formula.is_proportional():
			r._coefficient = r._formula.coefficient(r._variables)
	r._min = c.min_v
	r._max = c.max_v
	r._font = 1.0 if c.font_max == null else minf(m.font_scale, c.font_max)
	_memo_metrics = m
	_memo = r
	return r

static func _curve(curve: Array, r: Resolved) -> float:
	var ratio := r.axis_dp / r.reference_dp
	match curve[0]:
		"power": return pow(ratio, curve[1]) if ratio > 0.0 else 0.0
		"logarithmic": return 1.0 + curve[1] * log(ratio) if ratio > 0.0 else 1.0
		"interpolated": return 1.0 + (ratio - 1.0) * curve[1]
		"constant": return curve[1]
		"expression": return curve[1].evaluate(r._variables)
		"breakpoints":
			var points: Array = curve[1]
			if r.axis_dp <= points[0][0]:
				return points[0][1]
			for k in range(1, points.size()):
				var a: Array = points[k - 1]
				var b: Array = points[k]
				if r.axis_dp <= b[0]:
					return b[1] if b[0] <= a[0] else a[1] + (b[1] - a[1]) * (r.axis_dp - a[0]) / (b[0] - a[0])
			return points[-1][1]
	return ratio

static func _screen_variables(m: AppDimensMetrics, aspect: float, axis: float, ref: float, rw: float, rh: float) -> PackedFloat64Array:
	var v := PackedFloat64Array([m.sw, m.width, m.height, m.min_dim, m.max_dim, _read_axis(5, m.width, m.height, m.sw), m.width + m.height, aspect,
		m.density, m.font_scale, float(m.is_landscape), float(not m.is_landscape), float(m.multi_window)])
	for d in _DEVICES.size():
		v.append(float(d == m.device))
	v.append_array(PackedFloat64Array([PI, exp(1.0), axis / ref, axis, ref, rw, rh, NAN, NAN, NAN]))
	return v

static func _read_axis(axis: int, w: float, h: float, sw: float) -> float:
	match axis:
		0: return sw
		1: return w
		2: return h
		3: return minf(w, h)
		4: return maxf(w, h)
		5: return sqrt(w * w + h * h)
	return w + h

static func _matches(when: Dictionary, m: AppDimensMetrics, aspect: float) -> bool:
	var values := [m.sw, m.width, m.height, aspect]
	for range_ in when.ranges:  # [index, min or null, max or null]
		var x: float = values[range_[0]]
		if (range_[1] != null and x < range_[1]) or (range_[2] != null and x >= range_[2]):
			return false
	if when.devices != null and not m.device in when.devices:
		return false
	if when.landscape != null and m.is_landscape != when.landscape:
		return false
	return when.multi_window == null or m.multi_window == when.multi_window

# ── Reading the format. Every reader reports the first problem in last_error and returns null. ──

static func _refuse(message: String) -> bool:
	last_error = message
	return false

static func _find_known(strategy_id: String) -> AppDimensStrategy:
	if _known.is_empty():
		for table: Dictionary in [BUILT_IN, PRESETS]:
			for key in table:
				_known[key.to_lower()] = _read(table[key].merged({"id": key}), null)
	return _known.get(strategy_id.to_lower())

static func _build(key: String, raw: Dictionary, built: Dictionary, stack: Array) -> AppDimensStrategy:
	if built.has(key):
		return built[key]
	if key in stack:
		_refuse("'%s' extends itself" % key)
		return null
	var parent: AppDimensStrategy = null
	var up: Variant = raw[key].get("extends")
	if up is String:
		parent = _build(up, raw, built, stack + [key]) if raw.has(up) else _find_known(up)
		if parent == null:
			if not raw.has(up):
				_refuse("'%s' extends the unknown strategy '%s'" % [key, up])
			return null
	var s := _read(raw[key], parent)
	if s != null:
		built[key] = s
	return s

static func _read(o: Dictionary, parent: AppDimensStrategy) -> AppDimensStrategy:
	last_error = ""
	var s := AppDimensStrategy.new()
	s.id = o.id
	s._config = (parent._config if parent != null else _DEFAULTS).merged(_read_patch(o), true)
	if parent != null:
		s._rules = parent._rules.duplicate()
		s._factor = Callable() if o.get("curve") != null else parent._factor
	for field in [["clamp", "min_f", "max_f"], ["valueClamp", "min_v", "max_v"], ["formula", "formula", "formula"]]:
		if o.has(field[0]) and o[field[0]] == null:  # an explicit null drops the inherited value
			s._config[field[1]] = null
			s._config[field[2]] = null
	var rules: Variant = o.get("rules")
	if rules != null and not rules is Array:
		_problem("rules must be an array")
	elif rules != null:
		for rule in rules:
			if not rule is Dictionary or not rule.get("set") is Dictionary:
				_problem("a rule needs 'set'")
				break
			s._rules.append([rule.get("name"), _read_when(_object(rule, "when")), _read_patch(rule.set)])
	_check_bounds(s._config)
	for rule in s._rules:
		_check_bounds(s._config.merged(rule[2], true))
	if last_error != "":
		last_error = "strategy '%s': %s" % [s.id, last_error]
		return null
	return s

static func _problem(message: String) -> void:
	if last_error == "":
		last_error = message

static func _is_number(v: Variant) -> bool:
	return v is float or v is int

static func _object(o: Dictionary, key: String) -> Dictionary:
	var v: Variant = o.get(key)
	if v is Dictionary:
		return v
	if v != null:
		_problem("%s must be an object" % key)
	return {}

static func _number(o: Dictionary, key: String) -> Variant:
	var v: Variant = o.get(key)
	if v == null:
		return null
	if not _is_number(v) or not absf(v) <= 3.4028235e38:
		_problem("%s must be a finite number" % key)
		return null
	return float(v)

static func _bool(o: Dictionary, key: String) -> Variant:
	var v: Variant = o.get(key)
	if v != null and not v is bool:
		_problem("%s must be true or false" % key)
		return null
	return v

static func _read_patch(o: Dictionary) -> Dictionary:
	var p := {"multiplier": _number(o, "multiplier"), "min_f": _number(_object(o, "clamp"), "min"), "max_f": _number(_object(o, "clamp"), "max"),
		"min_v": _number(_object(o, "valueClamp"), "min"), "max_v": _number(_object(o, "valueClamp"), "max"),
		"ignore_mw": _bool(o, "ignoreMultiWindow"), "k": _number(o, "sensitivity")}
	if o.get("reference") is Dictionary:
		var w: Variant = _number(o.reference, "width")
		var h: Variant = _number(o.reference, "height")
		p.ref_w = 300.0 if w == null else w
		p.ref_h = 533.0 if h == null else h
		if p.ref_w <= 0.0 or p.ref_h <= 0.0:
			_problem("reference must be > 0")
	if o.get("axis") is String:
		p.axis = _AXES.find(o.axis.to_lower().replace("smallest_width", "smallestwidth"))
		if p.axis < 0:
			_problem("unknown axis '%s'" % o.axis)
	if o.get("curve") != null:
		p.curve = _read_curve(o.curve)
	var ar: Variant = o.get("aspectRatio")
	if ar is Dictionary:
		var enabled: Variant = _bool(ar, "enabled")
		var k: Variant = _number(ar, "sensitivity")
		p.ar = enabled != false
		if k != null:
			p.k = k
	elif ar != null:
		p.ar = _bool(o, "aspectRatio")
	var text: Variant = o.get("formula")
	if text is String:
		p.formula = AppDimensFormula.new(text)
		if p.formula.error != "":
			_problem(p.formula.error)
	elif text != null:
		_problem("formula must be a text")
	for key in p.keys():
		if p[key] == null:
			p.erase(key)
	var font: Variant = o.get("fontScale")  # after the clean-up: null here means "ignore"
	if font is Dictionary:
		p.font_max = _number(font, "max")
		if p.font_max == null or p.font_max <= 0.0:
			_problem("fontScale.max must be > 0")
	elif font is String and font in ["follow", "ignore"]:
		p.font_max = INF if font == "follow" else null
	elif font != null:
		_problem("fontScale must be 'follow', 'ignore' or {max}")
	return p

static func _read_curve(v: Variant) -> Array:
	var o: Dictionary = {"type": v} if v is String else (v if v is Dictionary else {})
	var kind: Variant = o.get("type")
	if kind is String and _CURVES.has(kind):
		var value: Variant = _number(o, _CURVES[kind][0])
		return [kind, _CURVES[kind][1] if value == null else value]
	if kind is String and kind == "expression" and o.get("expression") is String:
		var f := AppDimensFormula.new(o.expression, false)
		if f.error != "":
			_problem(f.error)
		return [kind, f]
	if kind is String and kind == "breakpoints" and o.get("points") is Array and not o.points.is_empty():
		var points: Array = []
		for p in o.points:
			var at: Variant = _number(p, "at") if p is Dictionary else null
			var factor: Variant = _number(p, "factor") if p is Dictionary else null
			if at == null or at < 0.0 or factor == null:
				_problem("a breakpoint needs 'at' >= 0 and 'factor'")
				return [kind, points]
			points.append([at, factor, points.size()])
		points.sort_custom(func(a, b): return a[0] < b[0] or (a[0] == b[0] and a[2] < b[2]))  # sort_custom is not stable
		return [kind, points]
	_problem("unknown or incomplete curve")
	return ["linear", 0.0]

static func _read_when(o: Dictionary) -> Dictionary:
	var when := {"ranges": [], "devices": null, "landscape": null, "multi_window": _bool(o, "multiWindow")}
	for k in _RANGES.size():
		var r := _object(o, _RANGES[k])
		var lo: Variant = _number(r, "min")
		var hi: Variant = _number(r, "max")
		if lo != null or hi != null:
			when.ranges.append([k, lo, hi])
	var devices: Variant = o.get("device")
	if devices is String:
		devices = [devices]
	if devices is Array:
		when.devices = []
		for d in devices:
			var index: int = _DEVICES.find(d.to_lower()) if d is String else -1
			if index < 0:
				_problem("unknown device '%s'" % str(d))
			when.devices.append(index)
	elif devices != null:
		_problem("device must be a text or an array")
	if o.get("orientation") is String:
		if not o.orientation in ["portrait", "landscape"]:
			_problem("unknown orientation '%s'" % o.orientation)
		when.landscape = o.orientation == "landscape"
	return when

static func _check_bounds(c: Dictionary) -> void:
	if (c.min_f != null and c.max_f != null and c.min_f > c.max_f) or (c.min_v != null and c.max_v != null and c.min_v > c.max_v):
		_problem("min must be <= max")
	if (c.min_v != null and c.min_v < 0.0) or (c.max_v != null and c.max_v < 0.0):
		_problem("valueClamp must be >= 0")

## What Godot's JSON parser accepts and the other platforms refuse: "[1,]" and more than 64 nested levels. "" when nothing.
static func _text_problem(text: String) -> String:
	var in_string := false
	var comma := false
	var depth := 0
	var i := 0
	while i < text.length():
		var c := text[i]
		if in_string:
			if c == "\\":
				i += 1
			elif c == "\"":
				in_string = false
		elif c == "\"":
			in_string = true
			comma = false
		elif comma and (c == "]" or c == "}"):
			return "a comma before ']' or '}' is not valid JSON"
		elif not c in " \t\r\n":
			comma = c == ","
			if c == "[" or c == "{":
				depth += 1
				if depth > _MAX_JSON_DEPTH:
					return "nested too deeply"
			elif c == "]" or c == "}":
				depth -= 1
		i += 1
	return ""
