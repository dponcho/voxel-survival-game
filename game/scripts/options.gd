extends Control

# How the game looks and sounds, from the title as well as from the pause screen.
signal back
signal distance_changed
signal brightness_changed
const Menu = preload("res://scripts/explore_menu.gd")
const Settings = preload("res://scripts/settings.gd")
const LEFT := Vector2(335, 178)
const RIGHT := Vector2(655, 178)
const ROW := 66.0
var covers := false # There is something behind it that nobody should see now.
var distance: HSlider
var captions: Button

func _ready() -> void:
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	distance = Menu.distance_slider(self, LEFT, func() -> void: distance_changed.emit())
	Menu.brightness_slider(self, LEFT + Vector2(0, ROW), func() -> void: brightness_changed.emit())
	captions = Menu.button(self, "", LEFT + Vector2(0, ROW * 2))
	captions.pressed.connect(func() -> void:
		Settings.captions = not Settings.captions
		Settings.keep()
		_name_captions())
	for n: int in range(Settings.VOLUMES.size()): Menu.volume_slider(self, RIGHT + Vector2(0, ROW * n), n)
	Menu.button(self, "Back", Vector2(495, 606), true).pressed.connect(func() -> void: back.emit())
	hide()

func open() -> void:
	_name_captions()
	show()
	distance.grab_focus()

func _name_captions() -> void:
	captions.text = "Captions: On" if Settings.captions else "Captions: Off"

func _input(event: InputEvent) -> void:
	if not is_visible_in_tree() or not (event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_ESCAPE): return
	get_viewport().set_input_as_handled()
	back.emit()

func _draw() -> void:
	var font := ThemeDB.fallback_font
	if covers: draw_rect(Rect2(0, 0, 1280, 720), Menu.INK)
	draw_string(font, Vector2(0, 92), "Options", HORIZONTAL_ALIGNMENT_CENTER, 1280, 38, Menu.SNOW)
	for column: Array in [["Picture", LEFT], ["Sound", RIGHT]]: draw_string(font, column[1] + Vector2(2, -16), column[0], HORIZONTAL_ALIGNMENT_LEFT, -1, 18, Menu.SUN)
	draw_multiline_string(font, LEFT + Vector2(2, ROW * 3 + 14), "Seeing farther needs a faster computer. The performance check on the title shows what this one can do.\n\nCaptions tell in words what can be heard, and from which side it comes.", HORIZONTAL_ALIGNMENT_LEFT, 286, 15, -1, Menu.PALE)
