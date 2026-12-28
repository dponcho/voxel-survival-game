extends Control

# The list of the player's worlds, and what can be done with them: play one, make a
# new one, go back to a backup, delete one.
signal picked(folder: String)
signal back

const Menu = preload("res://scripts/explore_menu.gd")
const Worlds = preload("res://scripts/worlds.gd")
const PALE := Menu.PALE
# What the player can choose for a new world, and what that means.
const MODES := {"Survival": "Mine, eat and stay alive. Falls, deep water, fire and much else can kill you. This cannot be changed later.",
	"Creative": "Nothing hurts. You can fly, travel to any biome and choose the hour, and try survival whenever you like."}
var page: Control
var way_back: Callable # What the Back button and Esc do.
var heading := ""
var hint := ""
var problem := ""

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)

func _unhandled_key_input(event: InputEvent) -> void:
	if not is_visible_in_tree() or not event.is_action_pressed("ui_cancel"): return
	get_viewport().set_input_as_handled()
	way_back.call()

# Clears the screen for another page.
func _turn_to(title: String, line: String, back_to: Callable) -> void:
	if page != null:
		page.hide()
		page.queue_free()
	page = Control.new()
	add_child(page)
	way_back = back_to
	heading = title
	hint = line
	problem = ""
	queue_redraw()

func _button(caption: String, at: Vector2, pressed: Callable, primary: bool = false, wide: float = 290) -> Button:
	var item := Menu.button(page, caption, at, primary)
	item.size.x = wide
	item.pressed.connect(pressed)
	return item

func _complain(text: String) -> void:
	problem = text
	queue_redraw()

func open() -> void:
	var worlds := Worlds.list()
	if worlds.is_empty(): show_new()
	else: show_list(worlds)

func show_list(worlds: Array[Dictionary]) -> void:
	_turn_to("Your worlds", "They are saved by themselves while you play.", back.emit)
	var list := ScrollContainer.new()
	list.position = Vector2(88, 168)
	list.size = Vector2(1120, 396)
	list.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED
	list.follow_focus = true
	page.add_child(list)
	var rows := Control.new()
	rows.custom_minimum_size = Vector2(1104, worlds.size() * 80 - 6)
	list.add_child(rows)
	for i: int in range(worlds.size()):
		var world := worlds[i]
		var play := Menu.button(rows, world.name, Vector2(4, i * 80 + 4), i == 0)
		play.size = Vector2(760, 66)
		play.alignment = HORIZONTAL_ALIGNMENT_LEFT
		play.clip_text = true
		for state: String in ["normal", "hover", "pressed", "disabled"]:
			var box: StyleBoxFlat = play.get_theme_stylebox(state)
			box.content_margin_left = 20
			box.content_margin_bottom = 24
		play.disabled = not str(world.error).is_empty()
		play.pressed.connect(func() -> void: picked.emit(world.folder))
		var details := Label.new()
		details.text = world.error if play.disabled else "%s   /   Played %s   /   Seed %s   /   %.1f MB" % ["Survival" if world.survival else "Creative", Worlds.say_time(world.played), world.seed, world.megabytes]
		details.position = Vector2(20, 38)
		details.add_theme_font_size_override("font_size", 14)
		details.add_theme_color_override("font_color", Menu.INK if i == 0 and not play.disabled else PALE)
		play.add_child(details)
		var copies := Menu.button(rows, "Backups", Vector2(776, i * 80 + 4))
		copies.size = Vector2(156, 66)
		copies.pressed.connect(show_backups.bind(world))
		var remove := Menu.button(rows, "Delete", Vector2(944, i * 80 + 4))
		remove.size = Vector2(156, 66)
		remove.pressed.connect(show_delete.bind(world))
		if i == 0: play.grab_focus()
	_button("New world", Vector2(92, 594), show_new)
	_button("Back", Vector2(402, 594), way_back)

func _label(text: String, at: Vector2) -> Label:
	var label := Label.new()
	label.text = text
	label.position = at
	label.add_theme_font_size_override("font_size", 16)
	label.add_theme_color_override("font_color", PALE)
	page.add_child(label)
	return label

func _field(caption: String, at: Vector2, text: String, empty: String) -> LineEdit:
	_label(caption, at)
	var field := LineEdit.new()
	field.text = text
	field.placeholder_text = empty
	field.max_length = 60
	field.position = at + Vector2(0, 28)
	field.size = Vector2(600, 48)
	field.add_theme_font_size_override("font_size", 20)
	page.add_child(field)
	return field

func show_new() -> void:
	_turn_to("New world", "The same seed always gives the same land.", back.emit if Worlds.list().is_empty() else open)
	var name_field := _field("Name", Vector2(92, 190), Worlds.free_name(Worlds.NEW_NAME), Worlds.NEW_NAME)
	var seed_field := _field("Seed", Vector2(92, 296), "", "Leave this empty for a random world")
	var modes := ButtonGroup.new()
	var meaning := _label("", Vector2(92, 478))
	for mode: String in MODES:
		var choice := _button(mode, Vector2(92 + 310 * modes.get_buttons().size(), 412), func() -> void: meaning.text = MODES[mode])
		choice.toggle_mode = true
		choice.button_group = modes
		choice.name = mode
		var chosen: StyleBoxFlat = choice.get_theme_stylebox("normal").duplicate()
		chosen.bg_color = Menu.SUN
		for state: String in ["pressed", "hover_pressed"]:
			choice.add_theme_stylebox_override(state, chosen)
			choice.add_theme_color_override("font_%s_color" % state, Menu.INK)
	var first: Button = modes.get_buttons()[0]
	first.button_pressed = true
	first.pressed.emit()
	var make := func(_text: String = "") -> void:
		var why: Array[String] = []
		var folder := Worlds.create(name_field.text, Worlds.seed_from(seed_field.text), why, first.button_pressed)
		if folder.is_empty(): _complain(why[0])
		else: picked.emit(folder)
	name_field.text_submitted.connect(make)
	seed_field.text_submitted.connect(make)
	_button("Create", Vector2(92, 540), make, true)
	_button("Back", Vector2(402, 540), way_back)
	name_field.grab_focus()
	name_field.select_all()

func show_backups(world: Dictionary) -> void:
	var copies := Worlds.backups(world.folder)
	_turn_to("Backups", "%s has none yet. Cairn makes one about every day you play." % world.name if copies.is_empty()
			else "%s. Going back turns the world as it is now into a backup, too." % world.name, open)
	for i: int in range(copies.size()):
		var copy := copies[i]
		_button("Go back to %s  (%.1f MB)" % [Worlds.say_time(copy.time, true), copy.megabytes], Vector2(92, 190 + i * 66), func() -> void:
			var why := Worlds.restore(world.folder, copy.path)
			if why.is_empty(): open()
			else: _complain(why), false, 600)
	_button("Back", Vector2(92, 594), way_back).grab_focus()

func show_delete(world: Dictionary) -> void:
	_turn_to("Delete this world?", "%s goes to the recycle bin, together with its backups." % world.name, open)
	_button("Delete", Vector2(92, 190), func() -> void:
		var why := Worlds.discard(world.folder)
		if why.is_empty(): open()
		else: _complain(why))
	_button("Keep it", Vector2(402, 190), way_back, true).grab_focus()

func _draw() -> void:
	var font := ThemeDB.fallback_font
	draw_rect(Rect2(0, 0, 1280, 720), Menu.INK)
	draw_string(font, Vector2(90, 112), heading, HORIZONTAL_ALIGNMENT_LEFT, 1100, 40, Menu.SNOW)
	draw_string(font, Vector2(92, 146), hint, HORIZONTAL_ALIGNMENT_LEFT, 1100, 17, PALE)
	draw_multiline_string(font, Vector2(92, 676), problem, HORIZONTAL_ALIGNMENT_LEFT, 1096, 16, 2, Menu.SUN)
