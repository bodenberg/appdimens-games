## Headless test (CI): godot --headless --path engines/godot -s tests/test_runner.gd
extends SceneTree

var fails := 0
var checks := 0

func near(got: float, want: float, tol: float, what: String) -> void:
	checks += 1
	if absf(got - want) > tol:
		fails += 1
		if fails < 20:
			print("FAIL %s: got %.9f want %.9f" % [what, got, want])

func ok(c: bool, what: String) -> void:
	checks += 1
	if not c:
		fails += 1
		print("FAIL " + what)

func _initialize() -> void:
	var g: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://tests/golden.json"))
	for c in g.cases:
		var m := AppDimensMetrics.new(c.w, c.h, c.density, c.fontScale, c.multiWindow)
		for s in g.strategies.size():
			var row: Array = c.factors[g.strategies[s]]
			for i in row.size():
				near(m.factor(s, i), row[i], 2e-6 * maxf(1.0, absf(row[i])), "%s[%d] %sx%s" % [g.strategies[s], i, c.w, c.h])
		near(m.compute_factor(0, 0, 0, false, true, 0.01), c.customK001.scaled, 2e-6, "k scaled")
	ok(AppDimensMetrics.parse_token("sdpPxiaPh").slot == 15, "token sdpPxiaPh")
	ok(AppDimensMetrics.parse_token("pwdp").strategy == 2, "token pwdp → percent")
	ok(AppDimensMetrics.parse_token("hdpPh").is_empty(), "bad token")
	var ref := AppDimensMetrics.new(3840.0 / 3.6, 2160.0 / 3.6, 3.6)
	near(ref.dp(0, 0, 64), 128, 1e-6, "4K reference sdp")
	near(ref.resolve("asdp", 64), 64 * (1.6 + 0.4 * log(1.4)), 1e-6, "4K asdp")
	var vp := AppDimensGames.viewport(AppDimensGames.ViewportMode.INTEGER, Vector2(1366, 768), Vector2(320, 180))
	ok(vp.scale.x == 4.0 and vp.rect.position == Vector2(43, 24), "integer viewport")
	vp = AppDimensGames.viewport(AppDimensGames.ViewportMode.INTEGER, Vector2(1080, 1920), Vector2(1920, 1080))
	ok(AppDimensGames.screen_to_design(vp, Vector2(540, 960)) == Vector2(960, 540), "integer viewport smaller than the design keeps the centre")
	vp = AppDimensGames.viewport(AppDimensGames.ViewportMode.EXPAND, Vector2(2560, 1080), Vector2(1920, 1080))
	near(AppDimensGames.screen_to_design(vp, Vector2(320, 0)).x, 0, 1e-4, "expand mapping")
	for mode in AppDimensGames.ViewportMode.size():
		for size in [Vector2(800, 600), Vector2(1080, 1920), Vector2(3440, 1440)]:
			var view := AppDimensGames.viewport(mode, size, Vector2(1920, 1080))
			var back := AppDimensGames.design_to_screen(view, AppDimensGames.screen_to_design(view, Vector2(123, 456)))
			ok(back.distance_to(Vector2(123, 456)) < 0.01, "design_to_screen undoes screen_to_design, mode %d" % mode)
	ok(AppDimensGames.render_size(AppDimensGames.Upscaler.DLSS, AppDimensGames.Quality.BALANCED, Vector2i(3840, 2160)) == Vector2i(2227, 1253), "dlss balanced")
	near(AppDimensGames.mip_bias(AppDimensGames.Upscaler.FSR3, 1280, 1920), log(1280.0 / 1920.0) / log(2.0) - 1.0, 1e-9, "mip bias")
	var v := AppDimensGames.fov_for_aspect(AppDimensGames.FovPolicy.HYBRID, deg_to_rad(60), 16.0 / 9.0, 4.0 / 3.0)
	near(AppDimensGames.hfov_from_vfov(v, 4.0 / 3.0), AppDimensGames.hfov_from_vfov(deg_to_rad(60), 16.0 / 9.0), 1e-9, "hybrid fov")
	near(AppDimensGames.halton(1, 3), 1.0 / 3.0, 1e-12, "halton")
	var d := AppDimensGames.lod_distance(2.0, 100.0, 1.0, 1080.0)
	near(AppDimensGames.projected_px(2.0, d, 1.0, 1080.0), 100, 1e-6, "lod")
	_graphics()
	_custom_strategies()
	process_frame.connect(_after_first_frame, CONNECT_ONE_SHOT)

func same(got: float, want: float, what: String) -> void:
	near(got, want, 1e-5 * maxf(1.0, absf(want)), what)

## The decisions of graphics.h, compared with the C library's own output.
func _graphics() -> void:
	var g: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://tests/graphics-golden.json"))
	for r in g.vendors:
		ok(AppDimensGraphics.vendor_from_name(r[0]) == int(r[1]), "vendor " + r[0])
	for r in g.ratio:
		same(AppDimensGames.upscale_ratio(int(r[0]), int(r[1])), r[2], "ratio %s" % [r])
		same(AppDimensGames.mip_bias(int(r[0]), AppDimensGames.render_size(int(r[0]), int(r[1]), Vector2i(1920, 1080)).x, 1920), r[3], "bias %s" % [r])
	for r in g.pick:
		ok(AppDimensGraphics.pick_upscaler(int(r[0]), int(r[1]), int(r[2]), r[4] != 0, r[5] != 0) == int(r[6]), "upscaler %s" % [r])
		ok(AppDimensGraphics.pick_frame_gen(int(r[0]), int(r[1]), int(r[3]), r[4] != 0) == int(r[7]), "frame generator %s" % [r])
	for r in g.plan:
		var p := AppDimensGraphics.plan_frame_gen(r[0], r[1], int(r[2]), r[3], r[4] != 0)
		ok(p.multiplier == int(r[5]), "plan %s" % [r])
		same(p.render_fps, r[6], "plan rate %s" % [r])
		same(p.display_fps, r[7], "plan display %s" % [r])
		same(p.added_latency_ms, r[9], "plan latency %s" % [r])
	var governor := AppDimensFrameGovernor.new(120.0, 60.0)
	for r in g.governor:
		if r[2] >= 0.0:
			governor.update_thermal(r[2])
		for i in int(r[0]):
			governor.update(r[1] * governor.scale * governor.scale)
		same(governor.scale, r[3], "governor scale %s" % [r])
		same(governor.fps, r[4], "governor rate %s" % [r])
	governor.update_thermal(NAN)
	ok(governor.thermal > 0.0, "NaN headroom is ignored")
	ok(AppDimensGraphics.current_api() >= 0 and AppDimensGraphics.engine_upscalers() == 0, "no upscaler without a GPU")

func _custom_strategies() -> void:
	var m := AppDimensMetrics.new(720, 1280, 2, 1.5)
	ok(m.device == AppDimensMetrics.Device.TABLET and AppDimensMetrics.new(720, 1280, 2, 1, false, 0, 1).device == AppDimensMetrics.Device.TV, "device class")
	near(AppDimensStrategy.formula("base * sw / 360").resolve(m).scale(10), 20, 1e-9, "formula")
	ok(AppDimensStrategy.formula("base * (sw / 360)").resolve(m)._formula.is_proportional(), "proportional formula: one multiplication")
	ok(AppDimensStrategy.formula("base *") == null and AppDimensStrategy.last_error != "", "bad formula")
	ok(AppDimensStrategy.formula("(".repeat(5000)) == null and AppDimensStrategy.formula("-".repeat(5000) + "1") == null, "deep nesting is refused")
	for pair in [["(", ")"], ["abs(", ")"], ["-", ""], ["1 ? ", " : 0"], ["2 ^ ", ""]]:
		ok(AppDimensStrategy.formula(pair[0].repeat(64) + "1" + pair[1].repeat(64)) != null, "64 nested levels of '%s'" % pair[0])
		ok(AppDimensStrategy.formula(pair[0].repeat(65) + "1" + pair[1].repeat(65)) == null, "65 nested levels of '%s'" % pair[0])
	near(AppDimensStrategy.formula("base" + " + 1".repeat(300)).resolve(m).scale(10), 310, 1e-9, "300 operators")
	ok(AppDimensStrategy.formula("base" + " + 1".repeat(301)) == null, "301 operators")
	near(AppDimensStrategy.formula("2 + 3 * 4 - 6 / 2 > 10 && 1 < 2 || 0 ? -2 ^ 2 : 7").resolve(m).scale(1), -4, 1e-9, "precedence")
	near(AppDimensStrategy.formula("20 - 8 - 2 * 3 % 4").resolve(m).scale(1), 10, 1e-9, "left to right")
	ok(AppDimensStrategy.formula("1 < 2 < 3") == null, "comparisons do not chain")
	var nested := '{"id": "deep", "notes": %s%s}'
	ok(AppDimensStrategy.load_json(nested % ["[".repeat(63), "]".repeat(63)]), "JSON with 64 levels")
	ok(not AppDimensStrategy.load_json(nested % ["[".repeat(64), "]".repeat(64)]), "JSON with 65 levels")
	var hud := AppDimensStrategy.define("hud", {"axis": "min", "reference": {"width": 360}, "clamp": {"max": 1.5}, "fontScale": {"max": 1.2},
		"rules": [{"name": "tv", "when": {"device": "tv"}, "set": {"multiplier": 0.5}}]})
	near(hud.resolve(m).scale(10), 15, 1e-9, "define")
	near(hud.resolve(m).scale_text(10), 18, 1e-9, "define text")
	ok(hud.resolve(m) == hud.resolve(m), "one resolution per snapshot")
	var big := AppDimensStrategy.define("big", {"extends": "hud", "clamp": null})
	near(big.resolve(m).scale(10), 20, 1e-9, "extends a registered strategy, clamp dropped")
	near(big.resolve(AppDimensMetrics.new(720, 1280, 2, 1, false, 0, 1)).scale(10), 10, 1e-9, "inherited rule")
	ok(AppDimensStrategy.define("bad", {"curve": "cubic"}) == null and AppDimensStrategy.find("bad") == null, "define refuses")
	ok(AppDimensStrategy.define(" ", {}) == null and AppDimensStrategy.define(" ", {"extends": "hud"}) == null, "blank id")
	ok(not AppDimensStrategy.load_json('[{"id": "ok"}, {"id": "no", "axis": "depth"}]') and AppDimensStrategy.find("ok") == null, "all or nothing")
	near(AppDimensStrategy.custom("wide", func(x: AppDimensMetrics) -> float: return x.width / 360.0).resolve(m).scale(10), 20, 1e-9, "custom")
	ok(AppDimensStrategy.find("GAMEHUD") != null and AppDimensStrategy.get_default().id == "scaled", "presets and default")
	ok(AppDimensStrategy.load_json('{"version": 1, "default": "text, ]", "strategies": [{"id": "text, ]"}]}'), "comma inside a text")
	ok(AppDimensStrategy.get_default().id == "text, ]", "default of the document")
	var noise := RandomNumberGenerator.new()
	noise.seed = 7
	var parts := ["base", "sw", "1.5", "2e3", "(", ")", "+", "-", "*", "/", "^", "%", "?", ":", "min(", ",", "!", "!=", "<", "&&", "||", " ", ".", "é", "x"]
	for i in 3000:
		var text := ""
		for k in noise.randi_range(1, 9):
			text += parts[noise.randi_range(0, parts.size() - 1)]
		var f := AppDimensStrategy.formula(text)
		if f != null:
			f.resolve(m).scale(10)
	AppDimensStrategy.reset()

func _after_first_frame() -> void:
	var ad = root.get_node_or_null("AppDimens")
	ok(ad != null, "autoload present")
	if ad != null:
		var seen := [0]
		ad.changed.connect(func(_m): seen[0] += 1)
		ok(ad.publish_surface(Vector2(3840, 2160)), "publish")
		ok(not ad.publish_surface(Vector2(3840, 2160)), "identical publish ignored")
		near(ad.sdp(64), 128, 1e-6, "autoload sdp")
		near(ad.asdpa(64), ad.metrics.dp(1, 1, 64), 1e-6, "autoload asdpa")
		near(ad.hdpLw(10), ad.metrics.dp(0, 28, 10), 1e-6, "autoload hdpLw")
		near(ad.logssp(10), ad.resolve("logssp", 10), 1e-6, "autoload logssp = resolve")
		near(ad.sdpPx(10), ad.resolve("sdpPx", 10), 1e-6, "autoload sdpPx = resolve")
		near(ad.ftwemia(10), ad.resolve("ftwemia", 10), 1e-6, "autoload ftwemia = resolve")
		ok(ad.font_size(28) == int(round(28 * (1.6 + 0.4 * log(1.4)))), "font size")
		ok(seen[0] == 1, "changed signal once")
		near(ad.cdp(64, "base * 2"), 128, 1e-6, "cdp with a formula")
		near(ad.cdp(64), ad.sdp(64), 1e-6, "cdp default = scaled")
		near(ad.cdpPx(64, "fixed"), 64 * ad.metrics.density, 1e-6, "cdpPx with an id")
		near(ad.csp(10, AppDimensStrategy.find("gameHud")), ad.cdp(10, "gameHud"), 1e-6, "gameHud text ignores the font scale")
		ad.publish_surface(Vector2(1280, 800))
		ad.apply_ui_scale(0)
		near(root.content_scale_factor, 800.0 / 1080.0, 1e-5, "content scale factor")
	var sv := SubViewport.new()
	root.add_child(sv)
	AppDimensGames.configure_3d_scaling(sv, AppDimensGames.Upscaler.DLSS, AppDimensGames.Quality.QUALITY)
	near(sv.scaling_3d_scale, 1.0 / 1.5, 1e-6, "3d scaling scale")
	ok(sv.scaling_3d_mode == Viewport.SCALING_3D_MODE_BILINEAR, "bilinear without Forward+; showcase.gd --check covers the others")
	print("godot: %d checks, %d failures" % [checks, fails])
	quit(1 if fails > 0 else 0)
