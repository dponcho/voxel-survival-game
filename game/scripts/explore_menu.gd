extends Control

# Fixed 1280 × 720 canvas. A stepped mountain skyline and stacked stone marker.
signal play
signal check

const Settings = preload("res://scripts/settings.gd")
const Sounds = preload("res://scripts/sounds.gd")
const Options = preload("res://scripts/options.gd")
const INK := Color("11252f")
const SUN := Color("ffcf82")
const SNOW := Color("f7f3e5")
const PALE := Color("b3ccd0")
var start: Button
var options := Options.new()
var build := ""

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	start = button(self, "Play", Vector2(92, 344), true)
	start.pressed.connect(func() -> void: play.emit())
	button(self, "Performance check", Vector2(92, 412)).pressed.connect(func() -> void: check.emit())
	var choose := button(self, "Options", Vector2(92, 480))
	button(self, "Quit", Vector2(92, 548)).pressed.connect(func() -> void: get_tree().quit())
	options.covers = true
	add_child(options)
	choose.pressed.connect(options.open)
	options.back.connect(func() -> void:
		options.hide()
		choose.grab_focus())
	start.grab_focus()

static func button(parent: Control, caption: String, pos: Vector2, primary: bool = false) -> Button:
	var item := Button.new()
	item.text = caption
	item.position = pos
	item.size = Vector2(290, 54)
	item.add_theme_font_size_override("font_size", 20)
	for state: String in ["normal", "hover", "pressed", "focus", "disabled"]:
		var box := StyleBoxFlat.new()
		box.bg_color = SUN if primary else Color("203c47")
		if state == "disabled": box.bg_color = Color("1a2f38")
		if state == "hover": box.bg_color = box.bg_color.lightened(0.16)
		if state == "pressed": box.bg_color = box.bg_color.darkened(0.16)
		if state == "focus":
			box.draw_center = false
			box.set_border_width_all(2)
			box.border_color = SNOW
			box.set_expand_margin_all(3)
		item.add_theme_stylebox_override(state, box)
		item.add_theme_color_override("font_" + state + "_color", INK if primary else SNOW)
	item.add_theme_color_override("font_color", INK if primary else SNOW)
	item.add_theme_color_override("font_disabled_color", Color("6f8f98"))
	item.pressed.connect(Sounds.play.bind("click"))
	parent.add_child(item)
	return item

static func distance_slider(parent: Control, pos: Vector2, changed: Callable) -> HSlider:
	return _slider(parent, pos, Vector3i(Settings.NEAREST, Settings.FARTHEST, Settings.STEP), Settings.set_render_distance, changed,
		func() -> int: return Settings.render_distance, func(chunks: int) -> String: return "Render distance: %d chunks" % chunks)

static func brightness_slider(parent: Control, pos: Vector2, changed: Callable) -> HSlider:
	return _slider(parent, pos, Vector3i(0, 100, 5), Settings.set_brightness, changed,
		func() -> int: return Settings.brightness, func(percent: int) -> String: return "Brightness: %s" % {0: "Moody", 100: "Bright"}.get(percent, "%d%%" % percent))

# How loud one group of sounds is. Once it is let go, one hears it.
static func volume_slider(parent: Control, pos: Vector2, which: int) -> HSlider:
	const EXAMPLES: Array[String] = ["click", "stone_dig", "zombie_say", "cow_say", "eat", "cave"]
	var item := _slider(parent, pos, Vector3i(0, 100, 5), Settings.set_volume.bind(which), Sounds.follow_settings,
		func() -> int: return Settings.volumes[which], func(percent: int) -> String: return "%s: %s" % [Settings.VOLUMES[which], "%d%%" % percent if percent > 0 else "Off"])
	item.drag_ended.connect(func(changed: bool) -> void: if changed: Sounds.try_out(EXAMPLES[which]))
	return item

# A slider with its value inside, as in Java Edition's options. "values" are the lowest
# and the highest one and the step between them.
static func _slider(parent: Control, pos: Vector2, values: Vector3i, write: Callable, changed: Callable, read: Callable, describe: Callable) -> HSlider:
	var item := HSlider.new()
	item.min_value = values.x
	item.max_value = values.y
	item.step = values.z
	item.position = pos
	item.size = Vector2(290, 54)
	for part: Array in [["slider", "203c47"], ["grabber_area", "2c5260"], ["grabber_area_highlight", "376879"]]:
		var box := StyleBoxFlat.new()
		box.bg_color = Color(part[1])
		box.set_content_margin_all(27) # Makes the track as tall as a button.
		item.add_theme_stylebox_override(part[0], box)
	for part: Array in [["grabber", SUN.darkened(0.2)], ["grabber_highlight", SUN]]:
		var bar := Image.create_empty(10, 54, false, Image.FORMAT_RGBA8)
		bar.fill(part[1])
		item.add_theme_icon_override(part[0], ImageTexture.create_from_image(bar))
	var label := Label.new()
	label.mouse_filter = Control.MOUSE_FILTER_IGNORE
	label.size = item.size
	label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	label.add_theme_font_size_override("font_size", 18)
	label.add_theme_color_override("font_color", SNOW)
	label.add_theme_color_override("font_outline_color", INK)
	label.add_theme_constant_override("outline_size", 6)
	item.add_child(label)
	# The menu and the pause screen have one each, so read the setting when shown.
	var show_value := func() -> void:
		item.set_value_no_signal(read.call())
		label.text = describe.call(read.call())
	item.visibility_changed.connect(show_value)
	item.value_changed.connect(func(value: float) -> void:
		write.call(value)
		Settings.keep()
		show_value.call()
		changed.call())
	parent.add_child(item)
	show_value.call()
	return item

func _draw() -> void:
	var font := ThemeDB.fallback_font
	for band: int in range(36):
		draw_rect(Rect2(0, band * 12, 1280, 12), Color("618fa0").lerp(Color("ffca8d"), band / 35.0))
	draw_circle(Vector2(944, 205), 75, Color("fff1c7"))
	for layer: int in range(3):
		var tint: Color = [Color("848f90"), Color("446977"), Color("21434c")][layer]
		for column: int in range(80):
			var height := 320 + layer * 105 + 60 * sin(column * 0.16 + layer * 2.4) + 35 * sin(column * 0.34 + layer)
			var top := floorf(height / 16.0) * 16
			draw_rect(Rect2(column * 16, top, 16, 720 - top), tint)
	for index: int in range(4):
		var width := 184 - 36 * index
		var stone := Rect2(960 - width / 2.0 + (index % 2) * 12, 526 - index * 44, width, 44)
		draw_rect(stone, Color("19323b"))
		draw_rect(Rect2(stone.position, Vector2(width, 7)), Color("f4bd78"))
		draw_rect(Rect2(stone.position, Vector2(15, 44)), Color("ac7457"))
	draw_colored_polygon(PackedVector2Array([Vector2(0,0), Vector2(490,0), Vector2(585,570),
			Vector2(1280,570), Vector2(1280,720), Vector2(0,720)]), INK)
	draw_string(font, Vector2(92, 144), "P L A Y A B L E    /    1 2", HORIZONTAL_ALIGNMENT_LEFT, -1, 16, SUN)
	draw_string(font, Vector2(86, 243), "CAIRN", HORIZONTAL_ALIGNMENT_LEFT, -1, 96, SNOW)
	draw_string(font, Vector2(92, 292), "Roam the wilds. Dig in. Build. Stay alive.", HORIZONTAL_ALIGNMENT_LEFT, -1, 19, SNOW)
	draw_string(font, Vector2(92, 642), "Your worlds are saved on this computer.", HORIZONTAL_ALIGNMENT_LEFT, -1, 15, PALE)
	draw_string(font, Vector2(92, 684), build, HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("6f8f98"))
