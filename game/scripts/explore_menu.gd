extends Control

# Fixed 1280 × 720 canvas. A stepped mountain skyline and stacked stone marker.
signal play
signal check

const INK := Color("11252f")
const SUN := Color("ffcf82")
const SNOW := Color("f7f3e5")
var start: Button
var build := ""

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	start = button(self, "Explore", Vector2(92, 344), true)
	start.pressed.connect(func() -> void: play.emit())
	button(self, "Performance check", Vector2(92, 412)).pressed.connect(func() -> void: check.emit())
	button(self, "Quit", Vector2(92, 480)).pressed.connect(func() -> void: get_tree().quit())
	start.grab_focus()

static func button(parent: Control, caption: String, pos: Vector2, primary: bool = false) -> Button:
	var item := Button.new()
	item.text = caption
	item.position = pos
	item.size = Vector2(290, 54)
	item.add_theme_font_size_override("font_size", 20)
	for state: String in ["normal", "hover", "pressed", "focus"]:
		var box := StyleBoxFlat.new()
		box.bg_color = SUN if primary else Color("203c47")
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
	parent.add_child(item)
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
	draw_string(font, Vector2(92, 144), "P L A Y A B L E    /    0 2", HORIZONTAL_ALIGNMENT_LEFT, -1, 16, SUN)
	draw_string(font, Vector2(86, 243), "CAIRN", HORIZONTAL_ALIGNMENT_LEFT, -1, 96, SNOW)
	draw_string(font, Vector2(92, 292), "Walk the hills. Dig in. Build something.", HORIZONTAL_ALIGNMENT_LEFT, -1, 19, SNOW)
	draw_string(font, Vector2(92, 653), "Temporary world   /   Your blocks reset when you leave.", HORIZONTAL_ALIGNMENT_LEFT, -1, 17, Color("b3ccd0"))
	draw_string(font, Vector2(92, 684), build, HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("6f8f98"))
