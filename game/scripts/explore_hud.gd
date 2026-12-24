extends Control

# Everything on the screen during play, the pause screen, the list of places to
# travel to and the bag with everything the player carries.
signal resume
signal exit_requested
signal distance_changed
signal brightness_changed
signal travel_requested(dimension: int, biome: int)
signal hour_requested(hour: float)

const Menu = preload("res://scripts/explore_menu.gd")
const World = preload("res://scripts/explore_world.gd")
const Art = preload("res://scripts/explore_art.gd")
const Heavens = preload("res://scripts/sky.gd")
const HOURS := {"Morning": 6.5, "Noon": 12.0, "Evening": 17.8, "Night": 22.0} # To pass the time until there are beds.
const PANEL := Color("10242eef")
const LIGHT := Color("fff9e5")
const GOLD := Color("ffcf82")
const COLUMNS := 5 # Of the list of places.
var game: Node3D
var resume_button: Button
var exit_button: Button
var give_up_button: Button
var distance: HSlider
var pause_page := Control.new()
var travel_page: Control
var bag_page: Control
var bag_open := false
var paused := false
var loading := true
var progress := 0.0
var message := ""
var banner := "" # Shown at the top during the performance check.
var trouble := "" # Why the world cannot be saved right now.
var saving := false # The last of it goes to the file, and then the session ends.

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(pause_page)
	resume_button = Menu.button(pause_page, "Resume", Vector2(495, 316), true)
	Menu.button(pause_page, "Travel", Vector2(495, 384)).pressed.connect(_show_travel)
	distance = Menu.distance_slider(pause_page, Vector2(495, 452), func() -> void: distance_changed.emit())
	Menu.brightness_slider(pause_page, Vector2(495, 520), func() -> void: brightness_changed.emit())
	exit_button = Menu.button(pause_page, "Leave" if game.save == null else "Save and leave", Vector2(495, 588))
	resume_button.pressed.connect(func() -> void: resume.emit())
	exit_button.pressed.connect(func() -> void: exit_requested.emit())
	set_paused(false)

# On top of everything until the file is closed. If that does not work, the player decides.
func show_saving() -> void:
	saving = true
	pause_page.hide()
	give_up_button = Menu.button(self, "Leave without saving", Vector2(495, 452))
	give_up_button.pressed.connect(func() -> void: game.save.give_up())
	give_up_button.hide()

func _process(_delta: float) -> void:
	if not saving: return
	trouble = game.save.get_error()
	give_up_button.visible = not trouble.is_empty()
	queue_redraw()

func set_paused(value: bool, show_bag: bool = false) -> void:
	paused = value
	bag_open = value and show_bag
	pause_page.visible = value and not show_bag
	if travel_page != null: travel_page.hide()
	if bag_page != null:
		bag_page.queue_free()
		bag_page = null
	if bag_open: _show_bag()
	elif value: resume_button.grab_focus()
	queue_redraw()

# Every biome of Java Edition 1.19 has its place in the list.
func _show_travel() -> void:
	pause_page.hide()
	if travel_page == null:
		travel_page = Control.new()
		add_child(travel_page)
		var top := 122.0
		for dimension: int in range(3):
			var heading := Label.new()
			heading.text = game.SKIES[dimension].name
			heading.position = Vector2(60, top)
			heading.add_theme_font_size_override("font_size", 14)
			heading.add_theme_color_override("font_color", GOLD)
			travel_page.add_child(heading)
			top += 22
			var there: Array = range(World.BIOMES.size()).filter(func(b: int) -> bool: return World.BIOMES[b].dimension == dimension)
			there.sort_custom(func(a: int, b: int) -> bool: return World.BIOMES[a].name < World.BIOMES[b].name)
			for i: int in range(there.size()):
				var biome: Dictionary = World.BIOMES[there[i]]
				var item := Menu.button(travel_page, biome.name, Vector2(60 + i % COLUMNS * 234, top + i / COLUMNS * 33))
				item.add_theme_font_size_override("font_size", 15)
				item.size = Vector2(224, 30)
				item.pressed.connect(_travel_to.bind(dimension, there[i]))
			top += ceili(there.size() / float(COLUMNS)) * 33 + 6
		var goal := LineEdit.new()
		goal.placeholder_text = "Go to X Y Z, such as 120 70 -340"
		goal.position = Vector2(60, 34)
		goal.size = Vector2(330, 36)
		goal.add_theme_font_size_override("font_size", 16)
		travel_page.add_child(goal)
		var advice := Label.new()
		advice.position = Vector2(60, 76)
		advice.add_theme_font_size_override("font_size", 14)
		travel_page.add_child(advice)
		var explain := func(text: String, tint: Color) -> void:
			advice.text = text
			advice.add_theme_color_override("font_color", tint)
		travel_page.visibility_changed.connect(func() -> void:
			explain.call("X and Z alone lead to the ground there. ~ means here.", Menu.PALE)
			if travel_page.is_visible_in_tree(): goal.grab_focus())
		var go := func(text: String) -> void:
			var problem: String = game.teleport(text)
			if problem.is_empty(): resume.emit()
			else: explain.call(problem, GOLD)
		goal.text_submitted.connect(go)
		var ready := Menu.button(travel_page, "Go", Vector2(398, 34))
		ready.add_theme_font_size_override("font_size", 16)
		ready.size = Vector2(64, 36)
		ready.pressed.connect(func() -> void: go.call(goal.text))
		var at := 0
		for hour: String in HOURS:
			var item := Menu.button(travel_page, hour, Vector2(762 + at * 117, 112))
			item.add_theme_font_size_override("font_size", 15)
			item.size = Vector2(107, 28)
			item.pressed.connect(func() -> void:
				hour_requested.emit(HOURS[hour])
				resume.emit())
			at += 1
		Menu.button(travel_page, "Back", Vector2(495, 642)).pressed.connect(func() -> void: set_paused(true))
		travel_page.hide()
	travel_page.show()
	queue_redraw()

func _travel_to(dimension: int, biome: int) -> void:
	travel_requested.emit(dimension, biome)
	resume.emit()

func _show_bag() -> void:
	bag_page = Control.new()
	add_child(bag_page)
	var at := 0
	for block: int in range(World.BLOCKS.size()):
		if game.carried[block] == 0: continue
		# There is room for one of everything.
		var item := Menu.button(bag_page, str(game.carried[block]), Vector2(122 + at % 10 * 104, 166 + at / 10 * 38))
		var picture := AtlasTexture.new()
		picture.atlas = game.art.icons
		picture.region = Art.icon_region(block)
		item.icon = picture
		item.add_theme_font_size_override("font_size", 15)
		item.size = Vector2(100, 34)
		item.tooltip_text = World.BLOCKS[block].name
		item.pressed.connect(func() -> void:
			var already: int = game.slots.find(block)
			if already >= 0: game.slots[already] = game.slots[game.slot]
			game.slots[game.slot] = block
			resume.emit())
		at += 1
	if at > 0: (bag_page.get_child(0) as Button).grab_focus()

func _line(text: String, y: float, size_px: int, tint: Color = LIGHT) -> void:
	draw_string(ThemeDB.fallback_font, Vector2(0, y), text, HORIZONTAL_ALIGNMENT_CENTER, 1280, size_px, tint)

func _draw() -> void:
	if saving:
		draw_rect(Rect2(0, 0, 1280, 720), Menu.INK)
		_line("Saving your world…" if trouble.is_empty() else "Your world cannot be saved", 340, 30, GOLD)
		if not trouble.is_empty(): _line(trouble + " Cairn keeps trying.", 386, 18)
		return
	if paused:
		draw_rect(Rect2(0, 0, 1280, 720), Color("10242ee8"))
		if bag_open:
			_line("What you carry", 110, 32)
			_line("Pick a block to take it into your hand." if bag_page.get_child_count() > 0 else "Nothing yet. Hold the left mouse button to mine a block.", 145, 17)
			_line("E or Esc closes the bag", 690, 15)
		elif travel_page != null and travel_page.visible:
			_line("Travel", 62, 32)
			_line("Takes you to the nearest place of each kind.", 96, 17)
		else:
			_line("Paused", 238, 38)
			_line("This world is gone when you leave." if game.save == null else "%s   /   Seed %d" % [game.title, game.save.get_world_seed()], 275, 17)
		return
	_draw_play()
	if loading:
		# On top of the play screen, which has then been drawn once before it shows.
		draw_rect(Rect2(0, 0, 1280, 720), Menu.INK)
		_line("Building the world…", 340, 30, GOLD)
		_line("Hold the left mouse button to mine and the right one to place.", 386, 18)
		_line("Hold Shift to lean out over an edge without falling.", 414, 18)
		if game.slots.has(World.TORCH): _line("Nights are dim and caves are dark. Your torches are number %d." % (game.slots.find(World.TORCH) + 1), 470, 18)
		_line("Esc opens the menu, where you can travel to any biome.", 442, 18)

func _draw_play() -> void:
	var font := ThemeDB.fallback_font
	if game.head_under != 0: draw_rect(Rect2(0, 0, 1280, 720), Color(Color("1f4f9a") * game.brightness_here(), 0.27) if World.BLOCKS[game.head_under].water else Color("d8500caa"))
	if banner.is_empty():
		var at := Vector3i(game.player.floor())
		draw_string_outline(font, Vector2(16, 30), World.BIOMES[game.world.blocks.get_biome(at)].name, HORIZONTAL_ALIGNMENT_LEFT, -1, 17, 5, PANEL)
		draw_string(font, Vector2(16, 30), World.BIOMES[game.world.blocks.get_biome(at)].name, HORIZONTAL_ALIGNMENT_LEFT, -1, 17, LIGHT)
		draw_string_outline(font, Vector2(16, 51), "%d  %d  %d" % [at.x, at.y, at.z], HORIZONTAL_ALIGNMENT_LEFT, -1, 14, 5, PANEL)
		draw_string(font, Vector2(16, 51), "%d  %d  %d" % [at.x, at.y, at.z], HORIZONTAL_ALIGNMENT_LEFT, -1, 14, LIGHT)
		draw_string_outline(font, Vector2(16, 70), Heavens.clock(game.day_seconds), HORIZONTAL_ALIGNMENT_LEFT, -1, 14, 5, PANEL)
		draw_string(font, Vector2(16, 70), Heavens.clock(game.day_seconds), HORIZONTAL_ALIGNMENT_LEFT, -1, 14, LIGHT)
	else:
		draw_rect(Rect2(340, 20, 600, 38), PANEL)
		_line(banner, 45, 16, GOLD)
	if not trouble.is_empty():
		draw_rect(Rect2(290, 66, 700, 38), PANEL)
		_line("This world cannot be saved right now. " + trouble, 91, 16, GOLD)
	var target: int = game.target_block
	var color := GOLD if target != 0 else LIGHT
	for direction: Vector2 in [Vector2.RIGHT, Vector2.LEFT, Vector2.UP, Vector2.DOWN]:
		var from := Vector2(640, 360) + direction * 3
		draw_line(from, from + direction * 7, PANEL, 4)
		draw_line(from, from + direction * 7, color, 2)
	if progress > 0:
		draw_rect(Rect2(599, 381, 82, 8), PANEL)
		draw_rect(Rect2(601, 383, 78 * progress, 4), GOLD)
	if not message.is_empty() or target != 0:
		var label: String = message if not message.is_empty() else World.BLOCKS[target].name
		var width := font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, 16).x + 32
		draw_rect(Rect2(640 - width * 0.5, 542, width, 34), PANEL)
		_line(label, 565, 16, GOLD if not message.is_empty() else LIGHT)
	for i: int in range(game.SLOTS):
		var slot := Rect2(373 + i * 60, 594, 54, 58)
		draw_rect(slot, PANEL)
		if i == game.slot: draw_rect(slot, GOLD, false, 3)
		var block: int = game.slots[i]
		if block == 0:
			draw_string(font, slot.position + Vector2(0, 36), str(i + 1), HORIZONTAL_ALIGNMENT_CENTER, 54, 15, Color(LIGHT, 0.35))
			continue
		draw_texture_rect_region(game.art.icons, Rect2(slot.position + Vector2(9, 5), Vector2(36, 36)), Art.icon_region(block))
		draw_string(font, slot.position + Vector2(0, 53), str(game.carried[block]), HORIZONTAL_ALIGNMENT_RIGHT, 48, 13, LIGHT)
	draw_rect(Rect2(0, 666, 1280, 54), PANEL)
	_line("WASD  Move    Ctrl  Sprint    Space  Jump, twice to fly    Shift  Sneak    Hold left  Mine    Hold right  Place    1–9  Select    E  Bag    Esc  Menu", 699, 16)
