extends Control

signal resume
signal exit_requested

const Menu = preload("res://scripts/explore_menu.gd")
const PANEL := Color("10242eef")
const LIGHT := Color("fff9e5")
const GOLD := Color("ffcf82")
const NAMES: Array[String] = ["", "Stone", "Turf"]
var resume_button: Button
var exit_button: Button
var paused := false
var loading := true
var counts: Array[int] = [0, 0, 0]
var selected := 2
var progress := 0.0
var message := ""
var target_id := 0
var edited := 0
var edit_limit := 0

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	resume_button = Menu.button(self, "Resume", Vector2(495, 324), true)
	exit_button = Menu.button(self, "Leave and discard blocks", Vector2(495, 396))
	resume_button.pressed.connect(func() -> void: resume.emit())
	exit_button.pressed.connect(func() -> void: exit_requested.emit())
	set_paused(false)

func set_paused(value: bool) -> void:
	paused = value
	resume_button.visible = value
	exit_button.visible = value
	if value: resume_button.grab_focus()
	queue_redraw()

func _line(text: String, y: float, size_px: int, tint: Color = LIGHT) -> void:
	draw_string(ThemeDB.fallback_font, Vector2(0, y), text, HORIZONTAL_ALIGNMENT_CENTER, 1280, size_px, tint)

func _draw() -> void:
	if paused or loading:
		draw_rect(Rect2(0, 0, 1280, 720), Color("10242ee8") if paused else Menu.INK)
		if paused:
			_line("Paused", 246, 38)
			_line("Leaving resets this world and everything you carry.", 283, 17)
		else:
			_line("Preparing the hillside…", 340, 30, GOLD)
			_line("Hold left mouse to mine. Right-click to place.", 386, 18)
			_line("Esc opens the menu", 430, 15)
		return

	var font := ThemeDB.fallback_font
	draw_rect(Rect2(20, 20, 298, 38), PANEL)
	draw_string(font, Vector2(34, 45), "Temporary world   /   %d of %d edited" % [edited, edit_limit],
			HORIZONTAL_ALIGNMENT_LEFT, -1, 16, LIGHT)
	var color := GOLD if target_id != 0 else LIGHT
	for direction: Vector2 in [Vector2.RIGHT, Vector2.LEFT, Vector2.UP, Vector2.DOWN]:
		var from := Vector2(640, 360) + direction * 3
		draw_line(from, from + direction * 7, PANEL, 4)
		draw_line(from, from + direction * 7, color, 2)
	if progress > 0:
		draw_rect(Rect2(599, 381, 82, 8), PANEL)
		draw_rect(Rect2(601, 383, 78 * progress, 4), GOLD)
	if not message.is_empty() or target_id != 0:
		var label := message if not message.is_empty() else NAMES[target_id]
		var width := font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, 16).x + 32
		draw_rect(Rect2(640 - width * 0.5, 542, width, 34), PANEL)
		_line(label, 565, 16, GOLD if not message.is_empty() else LIGHT)
	for id: int in [1, 2]:
		var x := 474 + (id - 1) * 170
		var slot := Rect2(x, 590, 162, 56)
		draw_rect(slot, PANEL)
		if id == selected: draw_rect(slot, GOLD, false, 3)
		draw_string(font, Vector2(x + 12, 624), str(id), HORIZONTAL_ALIGNMENT_LEFT, -1, 15, GOLD)
		draw_rect(Rect2(x + 34, 605, 25, 25), Color("919da6") if id == 1 else Color("916744"))
		draw_rect(Rect2(x + 34, 605, 25, 8), Color("bcc6cd") if id == 1 else Color("9ec866"))
		draw_string(font, Vector2(x + 71, 624), "%s  %d" % [NAMES[id], counts[id]], HORIZONTAL_ALIGNMENT_LEFT, -1, 17, LIGHT)
	draw_rect(Rect2(0, 666, 1280, 54), PANEL)
	_line("WASD  Move      Space  Jump      Hold left  Mine      Right-click  Place      1 / 2 or wheel  Select      Esc  Menu", 699, 17)
