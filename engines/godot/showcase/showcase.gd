## AppDimens Games example for Godot: every strategy, custom strategies (code, formula, JSON), resize, physical units, text,
## the window and its viewports, and a 3D scene with upscaling and the governor.
##   godot --path engines/godot                          opens a window; resize it, change the scale mode and the text size
##   godot --path engines/godot -- --check [directory]   draws every page at several window sizes, checks them. For CI
extends Control

const World := preload("res://showcase/world.gd")
const BACKGROUND := Color(0.05, 0.06, 0.08)
const ACCENT := Color(0.0, 0.9, 1.0)
const WARM := Color(1.0, 0.77, 0.0)
const MUTED := Color(0.6, 0.64, 0.71)
const PAGES := ["Strategies", "Custom", "Resize", "Units", "Text", "Window", "Upscaling"]
const TOKENS := ["sdp", "asdp", "psdp", "pwsdp", "fsdp", "isdp", "logsdp", "dgsdp", "prsdp", "ftsdp", "flsdp", "dsdp"]
const FORMULA := "base * pow(sw / 360, 0.8)"
const UPSCALERS := {"native": AppDimensGames.Upscaler.NONE, "FSR 1": AppDimensGames.Upscaler.FSR1, "FSR 2": AppDimensGames.Upscaler.FSR2, "supersampling": -1}

var page := "Strategies"
var upscaler := "native"
var quality: int = AppDimensGames.Quality.QUALITY
var governed := true

var _arcade := AppDimensStrategy.custom("arcadeHud", func(m: AppDimensMetrics) -> float:
	return clampf(m.sw / 360.0, 0.85, 1.6) * (0.9 if m.is_landscape else 1.0))
var _governor: AppDimensFrameGovernor
var _world: Node3D
var _column: VBoxContainer
var _status: Label
var _json_ok := false

func _ready() -> void:
	RenderingServer.set_default_clear_color(BACKGROUND)
	_json_ok = AppDimensStrategy.load_json(FileAccess.get_file_as_string("res://showcase/strategies.json"))
	if not _json_ok:
		push_error("strategies.json: " + AppDimensStrategy.last_error)
	RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), true)
	# The only connection that is needed: it fires when the window, the rotation or the monitor changes.
	AppDimens.changed.connect(func(_metrics: AppDimensMetrics) -> void: rebuild())
	rebuild()
	var arguments := OS.get_cmdline_user_args()
	if arguments.has("--check"):
		var at := arguments.find("--check") + 1
		_check(arguments[at] if at < arguments.size() else "")

func _process(_delta: float) -> void:
	if page != "Upscaling":
		return
	if governed:
		_governor.apply(get_viewport())
	var view := get_viewport()
	var size_3d := Vector2i(view.get_visible_rect().size * view.scaling_3d_scale)
	var gpu := RenderingServer.viewport_get_measured_render_time_gpu(view.get_viewport_rid())
	var refresh := maxf(DisplayServer.screen_get_refresh_rate(), 60.0)
	# Godot has no frame generation of its own; the plan is for the extension that adds one.
	var plan := AppDimensGraphics.plan_frame_gen(refresh / 2, refresh, 2)
	_status.text = "%s, %s\n3D at %d x %d, GPU %.1f ms, governor %.2f at %d fps\nframe generation: x%d" % [RenderingServer.get_video_adapter_name(),
		"best here: " + AppDimensGames.Upscaler.keys()[AppDimensGraphics.pick_upscaler(AppDimensGraphics.current_vendor(), AppDimensGraphics.current_api(), AppDimensGraphics.engine_upscalers())],
		size_3d.x, size_3d.y, gpu, _governor.scale, _governor.fps, plan.multiplier]

## Builds the page again from the current numbers.
func rebuild() -> void:
	for child in get_children():
		if child != _world:
			remove_child(child)
			child.queue_free()
	var margin := MarginContainer.new()
	margin.set_anchors_preset(PRESET_FULL_RECT)
	# The notch of a phone, and 5% of overscan would go here for a TV.
	var surface := AppDimens.surface_size()
	var safe := AppDimensGames.safe_rect(surface)
	var edge := px(16)
	margin.add_theme_constant_override("margin_left", int(safe.position.x + edge))
	margin.add_theme_constant_override("margin_top", int(safe.position.y + edge))
	margin.add_theme_constant_override("margin_right", int(surface.x - safe.end.x + edge))
	margin.add_theme_constant_override("margin_bottom", int(surface.y - safe.end.y + edge))
	margin.theme = _theme()
	add_child(margin)
	var layout := VBoxContainer.new()
	margin.add_child(layout)
	_buttons(layout, PAGES, func(name_: String) -> bool: return name_ == page, func(name_: String) -> void: page = name_)
	var scroll := ScrollContainer.new()
	scroll.size_flags_vertical = SIZE_EXPAND_FILL
	layout.add_child(scroll)
	_column = VBoxContainer.new()
	_column.size_flags_horizontal = SIZE_EXPAND_FILL
	scroll.add_child(_column)
	_show_world(page == "Upscaling")
	match page:
		"Strategies": _strategies()
		"Custom": _custom()
		"Resize": _resize()
		"Units": _units()
		"Text": _text()
		"Window": _window()
		"Upscaling": _upscaling()
	var modes := {"reference 1080p": AppDimens.ScaleMode.REFERENCE, "content scale": AppDimens.ScaleMode.CONTENT, "physical dpi": AppDimens.ScaleMode.DPI}
	_buttons(layout, modes.keys() + ["text -", "text +"], func(name_: String) -> bool: return modes.get(name_, -1) == AppDimens.mode, func(name_: String) -> void:
		if name_ == "text -":
			AppDimens.text_scale = maxf(0.8, AppDimens.text_scale - 0.1)
		elif name_ == "text +":
			AppDimens.text_scale = minf(2.0, AppDimens.text_scale + 0.1)
		else:
			AppDimens.mode = modes[name_]
		AppDimens.refresh())

## Design sizes of this app are px at 1080p; in the other two modes they are halved into dp, which need the density.
func px(v: float, strategy: int = AppDimensMetrics.Strategy.AUTO) -> float:
	return AppDimens.metrics.dp(strategy, 0, v) if AppDimens.mode == AppDimens.ScaleMode.REFERENCE else AppDimens.metrics.px(strategy, 0, v / 2)

func _density() -> float:
	return 1.0 if AppDimens.mode == AppDimens.ScaleMode.REFERENCE else AppDimens.metrics.density

## One Theme sized from the metrics is enough for every Control below it.
func _theme() -> Theme:
	var theme_ := Theme.new()
	theme_.default_font_size = roundi(px(20) * AppDimens.metrics.font_scale)
	for state in ["normal", "hover", "pressed", "focus"]:
		var box := StyleBoxFlat.new()
		box.bg_color = ACCENT if state == "pressed" else Color(0.09, 0.11, 0.15) if state == "normal" else Color(0.15, 0.19, 0.26)
		box.set_content_margin_all(px(12))
		box.set_corner_radius_all(int(px(6)))
		if state == "focus":
			box.draw_center = false
			box.border_color = ACCENT
			box.set_border_width_all(maxi(1, int(px(2))))
		theme_.set_stylebox(state, "Button", box)
	theme_.set_color("font_pressed_color", "Button", Color.BLACK)
	for container in ["HFlowContainer", "VBoxContainer", "HBoxContainer"]:
		for gap in ["separation", "h_separation", "v_separation"]:
			theme_.set_constant(gap, container, int(px(8)))
	return theme_

func _buttons(parent: Control, names: Array, selected: Callable, chosen: Callable) -> void:
	var row := HFlowContainer.new()
	parent.add_child(row)
	for name_: String in names:
		var button := Button.new()
		button.text = name_
		button.toggle_mode = true
		button.button_pressed = selected.call(name_)
		button.custom_minimum_size.y = px(44)
		button.pressed.connect(func() -> void:
			chosen.call(name_)
			rebuild())
		row.add_child(button)

func _line(text: String, color := Color.WHITE, size_ := 20.0) -> Label:
	var label := Label.new()
	label.text = text
	label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	label.add_theme_color_override("font_color", color)
	label.add_theme_font_size_override("font_size", roundi(px(size_) * AppDimens.metrics.font_scale))
	_column.add_child(label)
	return label

func _bar(name_: String, code: String, width_px: float) -> void:
	_line("%s    %s = %.1f px" % [name_, code, width_px], MUTED, 18)
	var bar := ColorRect.new()
	bar.color = ACCENT
	bar.custom_minimum_size = Vector2(width_px, px(8))
	bar.size_flags_horizontal = SIZE_SHRINK_BEGIN
	_column.add_child(bar)

func _strategies() -> void:
	_line("The same 100 units in every strategy", WARM, 26)
	for i in TOKENS.size():
		_bar(AppDimensMetrics.Strategy.keys()[i].capitalize(), "100 " + TOKENS[i], px(100, i))
	# Any token of the family is a method and also works as text, e.g. from a file.
	_bar("Aspect ratio", "AppDimens.sdpa(100)", AppDimens.sdpa(100) * _density())
	_bar("Ignore split screen", "AppDimens.sdpi(100)", AppDimens.sdpi(100) * _density())
	for token in ["hdp", "wdp"]:
		_bar("By " + ("height" if token == "hdp" else "width"), "AppDimens.resolve(\"%s\", 100)" % token, AppDimens.resolve(token, 100) * _density())

func _custom() -> void:
	_line("In code", WARM, 26)
	_bar("arcadeHud", "AppDimensStrategy.custom(...)", AppDimens.cdp(100, _arcade) * _density())
	_line("In a formula", WARM, 26)
	_bar(FORMULA, "AppDimens.cdp(100, formula)", AppDimens.cdp(100, FORMULA) * _density())
	_line("In JSON: edit strategies.json", WARM, 26)
	for id in ["brand", "brandText", "hud"]:
		_bar(id, "AppDimens.cdp(100, \"%s\")" % id, AppDimens.cdp(100, id) * _density())
	_line("Presets", WARM, 26)
	for id in ["tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText"]:
		_bar(id, "AppDimens.cdp(100, \"%s\")" % id, AppDimens.cdp(100, id) * _density())

func _resize() -> void:
	_line("Largest size that fits", WARM, 26)
	_line("Make the window narrower: the title and the grid take the largest step that fits.", MUTED, 18)
	var room := Vector2(AppDimens.surface_size().x - 2 * px(24), px(220))
	var font := get_theme_default_font()
	var title := "GAME OVER"
	var best := AppDimensMetrics.resize_fit(8, 400, 1, func(size_: float) -> bool:
		var needed := font.get_string_size(title, HORIZONTAL_ALIGNMENT_LEFT, -1, int(size_))
		return needed.x <= room.x and needed.y <= room.y)
	var label := _line(title, WARM)
	label.autowrap_mode = TextServer.AUTOWRAP_OFF
	label.add_theme_font_size_override("font_size", int(best))
	_line("resize_fit -> text of %d px" % best, MUTED, 18)
	var side := AppDimensMetrics.resize_fit(8, 200, 2, func(size_: float) -> bool: return size_ * 6 + px(8) * 5 <= room.x)
	var grid := HBoxContainer.new()
	_column.add_child(grid)
	for i in 6:
		var cell := Panel.new()
		cell.custom_minimum_size = Vector2(side, side)
		grid.add_child(cell)
	_line("inventory of 6: %d px each" % side, MUTED, 18)

func _units() -> void:
	var m := AppDimens.metrics
	_line("Physical sizes", WARM, 26)
	_line("From the %d dpi that the screen reports. Hold a ruler to it." % m.dpi, MUTED, 18)
	_bar("10 mm", "metrics.mm_px(10)", m.mm_px(10))
	_bar("5 cm", "metrics.cm_px(5)", m.cm_px(5))
	_bar("1 inch", "metrics.inch_px(1)", m.inch_px(1))
	_bar("Smallest touch target", "metrics.mm_px(9)", m.mm_px(9))

func _text() -> void:
	_line("Text, at a font scale of %.1f (buttons below)" % AppDimens.metrics.font_scale, WARM, 26)
	var samples := {
		"ssp follows the screen and the setting": AppDimens.ssp(30), "sem ignores the setting": AppDimens.sem(30),
		"assp grows more slowly on big screens": AppDimens.assp(30), "readableText stops at 1.3x": AppDimens.csp(30, "readableText"),
		"gameHud ignores the setting": AppDimens.csp(30, "gameHud")}
	for text: String in samples:
		var unit := 1.0 if AppDimens.mode == AppDimens.ScaleMode.REFERENCE else _density() / 2
		_line(text).add_theme_font_size_override("font_size", roundi(samples[text] * unit))

func _window() -> void:
	var m := AppDimens.metrics
	var surface := AppDimens.surface_size()
	_line("This window", WARM, 26)
	_line("%d x %d px, %s\n%.1f x %.1f units, density %.3f, smallest width %.1f" % [surface.x, surface.y, "landscape" if m.is_landscape else "portrait", m.width, m.height, m.density, m.sw])
	_bar("60, or 120 in landscape", "is_landscape", px(120 if m.is_landscape else 60))
	_line("A 1920 x 1080 world in this window: the window is blue, the world yellow", WARM, 22)
	var row := HFlowContainer.new()
	_column.add_child(row)
	for mode in AppDimensGames.ViewportMode.size():
		var cell := Control.new()
		cell.custom_minimum_size = Vector2.ONE * minf(px(220), surface.x / 4)
		cell.draw.connect(func() -> void:
			var view := AppDimensGames.viewport(mode, surface, Vector2(1920, 1080))
			var k := cell.size.x * 0.55 / maxf(surface.x, surface.y)
			var origin := (cell.size - surface * k) * 0.5
			var from := AppDimensGames.design_to_screen(view, Vector2.ZERO)
			var to := AppDimensGames.design_to_screen(view, Vector2(1920, 1080))
			cell.draw_rect(Rect2(origin, surface * k), Color(ACCENT, 0.35))
			cell.draw_rect(Rect2(origin + from * k, (to - from) * k), WARM, false, 2)
			cell.draw_string(get_theme_default_font(), Vector2(0, cell.size.y), AppDimensGames.ViewportMode.keys()[mode], HORIZONTAL_ALIGNMENT_CENTER, cell.size.x, roundi(px(16))))
		row.add_child(cell)
	var tv := AppDimensGames.safe_rect(surface, 0.05, 16.0 / 9.0)
	_line("safe area of a TV, HUD in a 16:9 band: %d, %d, %d x %d" % [tv.position.x, tv.position.y, tv.size.x, tv.size.y], MUTED, 18)

## FSR needs the Forward+ renderer.
func _upscalers() -> Array:
	return UPSCALERS.keys().filter(func(name_: String) -> bool: return AppDimensGraphics.has_forward_plus() or not name_.begins_with("FSR"))

func _upscaling() -> void:
	_buttons(_column, _upscalers(), func(name_: String) -> bool: return name_ == upscaler, func(name_: String) -> void: upscaler = name_)
	var qualities := {"quality": AppDimensGames.Quality.QUALITY, "balanced": AppDimensGames.Quality.BALANCED, "performance": AppDimensGames.Quality.PERFORMANCE}
	_buttons(_column, qualities.keys() + ["governor"], func(name_: String) -> bool: return governed if name_ == "governor" else qualities[name_] == quality, func(name_: String) -> void:
		if name_ == "governor":
			governed = not governed
		else:
			quality = qualities[name_])
	# Controls are never scaled down with the 3D, so the HUD stays sharp.
	_status = _line("", Color.WHITE, 18)
	_status.add_theme_color_override("font_outline_color", Color.BLACK)
	_status.add_theme_constant_override("outline_size", int(px(6)))
	var view := get_viewport()
	var highest := 1.0
	if UPSCALERS[upscaler] < 0:
		view.scaling_3d_mode = Viewport.SCALING_3D_MODE_BILINEAR
		view.scaling_3d_scale = 1.5
		highest = 1.5
	else:
		AppDimensGames.configure_3d_scaling(view, UPSCALERS[upscaler], quality)
		highest = view.scaling_3d_scale
	# The preset is the best quality allowed; the governor goes below it while the GPU is late.
	var refresh := maxf(DisplayServer.screen_get_refresh_rate(), 60.0)
	_governor = AppDimensFrameGovernor.new(refresh, refresh, 30.0, minf(0.5, highest), highest)
	Engine.max_fps = 0

func _show_world(visible_: bool) -> void:
	if visible_ and _world == null:
		_world = World.new()
		add_child(_world)
	elif not visible_ and _world != null:
		_world.queue_free()
		_world = null
		get_viewport().scaling_3d_scale = 1.0
		Engine.max_fps = 0

func _check(folder: String) -> void:
	var failures := [0]
	var expect := func(ok: bool, what: String) -> void:
		if not ok:
			failures[0] += 1
			print("FAIL " + what)
	expect.call(_json_ok, "strategies.json loads")
	if folder != "":
		DirAccess.make_dir_recursive_absolute(folder)
	var shot := func(name_: String, frames: int) -> void:
		rebuild()
		for i in frames:
			await get_tree().process_frame
		await RenderingServer.frame_post_draw
		var image := get_viewport().get_texture().get_image()
		var colors := {}
		for i in range(0, image.get_width() * image.get_height(), 997):
			colors[image.get_pixel(i % image.get_width(), int(i / float(image.get_width())))] = true
		expect.call(colors.size() >= 4, name_ + ": almost nothing was drawn")
		if folder != "":
			expect.call(image.save_png(folder.path_join(name_ + ".png")) == OK, name_ + ": not saved")
	var sizes := {"wide": Vector2i(1920, 1080), "tall": Vector2i(1080, 1920), "ultrawide": Vector2i(2560, 1080)}
	for shape: String in sizes:
		get_window().size = sizes[shape]
		for i in 5:
			await get_tree().process_frame
		expect.call(AppDimens.surface_size() == Vector2(sizes[shape]), shape + ": the window has the size")
		expect.call(absf(AppDimens.metrics.min_dim - 300) < 0.01, shape + ": measured again after the resize")
		for name_: String in PAGES.slice(0, -1):
			page = name_
			await shot.call("%s-%s" % [shape, name_], 3)
		page = "Upscaling"
		quality = AppDimensGames.Quality.PERFORMANCE
		governed = false
		for name_: String in _upscalers():
			upscaler = name_
			await shot.call("%s-upscaling-%s" % [shape, name_.replace(" ", "")], 8)
			var wanted: float = {"native": 1.0, "supersampling": 1.5}.get(name_, 0.5)
			expect.call(absf(get_viewport().scaling_3d_scale - wanted) < 0.01, "%s: 3D scale %.2f" % [name_, get_viewport().scaling_3d_scale])
			var mode: int = {"FSR 1": Viewport.SCALING_3D_MODE_FSR, "FSR 2": Viewport.SCALING_3D_MODE_FSR2}.get(name_, Viewport.SCALING_3D_MODE_BILINEAR)
			expect.call(get_viewport().scaling_3d_mode == mode, name_ + ": scaling mode")
	expect.call(absf(AppDimens.sdp(100) - 100) < 0.01, "100 sdp at 1080p is 100 px")
	page = "Strategies"
	rebuild()
	for i in 3:
		await get_tree().process_frame
	print("showcase: %d failures, %s" % [failures[0], RenderingServer.get_video_adapter_name()])
	get_tree().quit(1 if failures[0] > 0 else 0)
