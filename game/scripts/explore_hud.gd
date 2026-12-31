extends Control

# Everything on the screen during play, the pause screen and the list of places to travel to.
signal resume
signal exit_requested
signal distance_changed
signal brightness_changed
signal travel_requested(dimension: int, biome: int)
signal visit_requested(kind: int)
signal hour_requested(hour: float)
signal mode_requested
signal comeback_requested
signal difficulty_requested

const Menu = preload("res://scripts/explore_menu.gd")
const World = preload("res://scripts/explore_world.gd")
const Heavens = preload("res://scripts/sky.gd")
const Art = preload("res://scripts/explore_art.gd")
const Veil = preload("res://scripts/veil.gd")
const Fight = preload("res://scripts/fight.gd")
const Bag = preload("res://scripts/bag.gd")
const Options = preload("res://scripts/options.gd")
const Sounds = preload("res://scripts/sounds.gd")
const HOURS := {"Morning": 6.5, "Noon": 12.0, "Evening": 17.8, "Night": 22.0}
const DIFFICULTIES: Array[String] = ["Peaceful", "Easy", "Normal", "Hard"] # By their numbers in core/combat.h.
const PANEL := Color("10242eef")
const LIGHT := Color("fff9e5")
const GOLD := Color("ffcf82")
const COLUMNS := 6 # Of the list of places.
const COLUMN := 195.0
const ROW := 28.0
const PREY := Color("ff9d7a") # The crosshair on a creature that a blow would reach.
const GAUGE := 22 # The size of a heart. The picture has these beside each other:
enum { NO_HEART, LIT, HEART, LOST_HEART, COLD_HEART, NO_LOAF, LOAF, BUBBLE, BURST, NO_PLATE, PLATE, NO_SICK_LOAF, SICK_LOAF, POISONED_HEART, GOLD_HEART, WITHERED_HEART }
# What it was, by the numbers of CairnLife.Harm.
const CAUSES: Array[String] = ["", "That was a long way down.", "A stalagmite stood where you landed.", "There was no air left.", "Nothing stays whole in lava.",
	"The flames did not go out in time.", "You stayed in the fire for too long.", "That ground was hotter than it looked.", "The cactus was not in the mood for company.",
	"The thorns were too much.", "The ground closed over your head.", "There was nothing left to eat.", "The snow was too cold and too deep.", "There is no ground down there.",
	"A zombie got hold of you.", "The spider was faster.", "An arrow found you.", "You stood too close to a smoulder.", "Beds and this place do not get along.", "The poison was too strong.", "That was one blow too many.",
	"You withered away.", "Some would rather not be looked at.", "The blaze did not like company.", "A ball of fire hit you.", "The charred skeleton swung harder.", "There was more in the walls than stone.", "The spark of a guard was too bright.",
	"Lightning struck you.", "You were too close to the TNT."]
const TIPS := ["Hold the left mouse button to mine and the right one to place.", "Hold Shift to lean out over an edge without falling.",
	"E opens your bag, where you can also craft: planks from wood, then a crafting table.", "Choose Travel from the Esc menu to change the weather or visit any biome.",
	"Right-click villagers to trade. Use wheat to lead and feed sheep and cows."]
const SURVIVAL_TIPS := ["Hold the left mouse button to mine and the right one to place, to eat, to draw a bow and to raise a shield.",
	"E opens your bag, where you can also craft: planks from wood, then a crafting table.", "Monsters come out at night and live in dark caves. Torches keep them away, and beds bring the morning.",
	"Let your arm recover between two blows. Whoever strikes while falling hits half as hard again.", "Three blocks of wool and three planks make a bed. Shears take wool without hurting the sheep.",
	"Obsidian around two by three free blocks, lit with flint and steel, is a portal to the Nether.",
	"Feed two nearby animals to breed them. Cows and sheep like wheat, pigs like carrots and hens like seeds.",
	"Plant saplings on soil in the light. Dark oak needs a square of four. Right-click a villager to trade."]
const OTHER_SLOT := Rect2(307, 594, 54, 58) # What is in the other hand.
var game: Node3D
var veil: Veil
var gauges := ImageTexture.create_from_image(Art.read_picture("gauges"))
var resume_button: Button
var exit_button: Button
var give_up_button: Button
var options := Options.new()
var pause_page := Control.new()
var pause_top := 316.0 # Where its first button is.
var travel_page: Control
var death_page := Control.new()
var mode_button: Button # Only in creative worlds.
var difficulty_button: Button
var paused := false
var loading := true
var message := ""
var banner := "" # Shown at the top during the performance check.
var trouble := "" # Why the world cannot be saved right now.
var saving := false # The last of it goes to the file, and then the session ends.

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	veil = Veil.new(game)
	add_child(veil)
	add_child(pause_page)
	pause_top = 222 if game.creative else 262
	var at := Vector2(495, pause_top)
	resume_button = Menu.button(pause_page, "Resume", at, true)
	if game.creative:
		at.y += 68
		Menu.button(pause_page, "Travel", at).pressed.connect(_show_travel)
		at.y += 68
		mode_button = Menu.button(pause_page, "", at)
		mode_button.pressed.connect(func() -> void:
			mode_requested.emit()
			_name_mode())
	at.y += 68
	difficulty_button = Menu.button(pause_page, "", at)
	difficulty_button.pressed.connect(func() -> void:
		difficulty_requested.emit()
		_name_mode())
	_name_mode()
	Menu.button(pause_page, "Options", at + Vector2(0, 68)).pressed.connect(func() -> void:
		pause_page.hide()
		options.open()
		queue_redraw())
	add_child(options)
	options.back.connect(func() -> void: set_paused(true))
	options.distance_changed.connect(func() -> void: distance_changed.emit())
	options.brightness_changed.connect(func() -> void: brightness_changed.emit())
	var leave := "Leave" if game.save == null else "Save and leave"
	exit_button = Menu.button(pause_page, leave, at + Vector2(0, 136))
	resume_button.pressed.connect(func() -> void: resume.emit())
	exit_button.pressed.connect(func() -> void: exit_requested.emit())
	add_child(death_page)
	Menu.button(death_page, "Come back", Vector2(495, 420), true).pressed.connect(func() -> void: comeback_requested.emit())
	Menu.button(death_page, leave, Vector2(495, 488)).pressed.connect(func() -> void: exit_requested.emit())
	death_page.hide()
	set_paused(false)

func _name_mode() -> void:
	if mode_button != null: mode_button.text = "Mode: Survival" if game.survival.on else "Mode: Creative"
	difficulty_button.text = "Difficulty: " + DIFFICULTIES[game.difficulty]

# Something in the game has changed that shows on the screen.
func refresh() -> void:
	queue_redraw()
	veil.queue_redraw()

# The player has died, or comes back. The buttons wait a moment, and none has the focus, so
# that nobody who still jumps or clicks presses one by accident.
func show_death(value: bool) -> void:
	death_page.visible = value
	for button: Button in death_page.get_children(): button.disabled = true
	refresh()

# On top of everything until the file is closed. If that does not work, the player decides.
func show_saving() -> void:
	saving = true
	pause_page.hide()
	death_page.hide()
	give_up_button = Menu.button(self, "Leave without saving", Vector2(495, 452))
	give_up_button.pressed.connect(func() -> void: game.save.give_up())
	give_up_button.hide()

func _process(_delta: float) -> void:
	if death_page.visible and game.dead_seconds >= 1:
		for button: Button in death_page.get_children(): button.disabled = false
	if not saving: return
	trouble = game.save.get_error()
	give_up_button.visible = not trouble.is_empty()
	queue_redraw()

func set_paused(value: bool) -> void:
	paused = value
	pause_page.visible = value
	if value: _name_mode()
	options.hide()
	if travel_page != null: travel_page.hide()
	if value: resume_button.grab_focus()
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
			top += 21
			var there: Array = range(World.BIOMES.size()).filter(func(b: int) -> bool: return World.BIOMES[b].dimension == dimension)
			there.sort_custom(func(a: int, b: int) -> bool: return World.BIOMES[a].name < World.BIOMES[b].name)
			for i: int in range(there.size()):
				var biome: Dictionary = World.BIOMES[there[i]]
				_place_button(biome.name, i, top).pressed.connect(_travel_to.bind(dimension, there[i]))
			top += ceili(there.size() / float(COLUMNS)) * ROW + 3
			# Villages and what else people have left there.
			var names := CairnWorld.list_structures()
			var kinds := range(names.size()).filter(func(kind: int) -> bool: return CairnWorld.get_structure_dimension(kind) == dimension)
			if kinds.is_empty(): continue
			for i: int in range(kinds.size()): _place_button(names[kinds[i]], i, top + 4, GOLD).pressed.connect(func() -> void:
				visit_requested.emit(kinds[i])
				resume.emit())
			top += ceili(kinds.size() / float(COLUMNS)) * ROW + 7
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
		var skies := ["Clear", "Rain / snow", "Storm"]
		for i: int in range(skies.size()):
			var sky_button := Menu.button(travel_page, skies[i], Vector2(762 + i * 156, 36))
			sky_button.add_theme_font_size_override("font_size", 15)
			sky_button.size = Vector2(146, 28)
			sky_button.pressed.connect(func() -> void:
				game.weather.choose(i)
				game.notice("Overworld weather · " + skies[i])
				resume.emit())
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

func _place_button(caption: String, number: int, top: float, tint: Color = LIGHT) -> Button:
	var item := Menu.button(travel_page, caption, Vector2(60 + number % COLUMNS * COLUMN, top + number / COLUMNS * ROW))
	item.add_theme_font_size_override("font_size", 14)
	item.add_theme_color_override("font_color", tint)
	item.size = Vector2(COLUMN - 10, ROW - 3)
	return item

func _travel_to(dimension: int, biome: int) -> void:
	travel_requested.emit(dimension, biome)
	resume.emit()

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
		if travel_page != null and travel_page.visible:
			_line("Travel", 62, 32)
			_line("Takes you to the nearest place of each kind.", 96, 17)
		elif not options.visible:
			_line("Paused", pause_top - 78, 38)
			_line("This world is gone when you leave." if game.save == null else "%s   /   %s world   /   Seed %d" % [game.title, "Creative" if game.creative else "Survival", game.save.get_world_seed()], pause_top - 41, 17)
		return
	if death_page.visible: _draw_death()
	elif game.rest.is_down(): _draw_rest()
	else: _draw_play()
	if loading:
		# On top of the other screens, which have then been drawn once before they show.
		_draw_gauges()
		_draw_death()
		draw_rect(Rect2(0, 0, 1280, 720), Menu.INK)
		_line("Through the portal…" if game.portals.is_under_way() else "Building the world…", 340, 30, GOLD)
		var tips: Array = SURVIVAL_TIPS if game.survival.on else TIPS
		for number: int in range(tips.size()): _line(tips[number], 386 + 28 * number, 18)

# Falling asleep.
func _draw_rest() -> void:
	draw_rect(Rect2(0, 0, 1280, 720), Color(Color("05070c"), smoothstep(0, 0.9, game.rest.share())))
	_line("Any key gets you up again.", 640, 17, Color(LIGHT, 1 - game.rest.share()))

func _draw_death() -> void:
	_line("You died", 268, 60)
	_line(CAUSES[int(game.death[5])], 318, 22, GOLD)
	var loss: String = game.describe_loss()
	if not loss.is_empty(): _line(loss + ("." if int(game.death[5]) == CairnLife.THE_VOID else ". It stays there for five minutes in which you are near."), 366, 17)
	_draw_trouble()

func _draw_trouble() -> void:
	if trouble.is_empty(): return
	draw_rect(Rect2(290, 66, 700, 38), PANEL)
	_line("This world cannot be saved right now. " + trouble, 91, 16, GOLD)

func _draw_play() -> void:
	if game.scope_slot >= 0:
		var centre := Vector2(640, 360)
		draw_arc(centre, 537, 0, TAU, 112, Color("070b10"), 500)
		draw_arc(centre, 287, 0, TAU, 112, Color("9c6642"), 7, true)
		draw_arc(centre, 281, 0, TAU, 112, GOLD, 2, true)
		for side: Vector2 in [Vector2.LEFT, Vector2.RIGHT, Vector2.UP, Vector2.DOWN]:
			draw_line(centre + side * 264, centre + side * 281, GOLD, 2)
		return
	var font := ThemeDB.fallback_font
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
	_draw_trouble()
	var target: int = game.target_block
	var fight: Fight = game.fight
	var color := PREY if fight.has_prey() else GOLD if target != 0 else LIGHT
	for direction: Vector2 in [Vector2.RIGHT, Vector2.LEFT, Vector2.UP, Vector2.DOWN]:
		var from := Vector2(640, 360) + direction * 3
		draw_line(from, from + direction * 7, PANEL, 4)
		draw_line(from, from + direction * 7, color, 2)
	_draw_arm()
	if not message.is_empty() or target != 0 or fight.has_prey():
		var label: String = message if not message.is_empty() else Fight.SPECIES[fight.species].name if fight.has_prey() else World.BLOCKS[target].name
		var width := font.get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, 16).x + 32
		var top := 496.0 if game.survival.on else 542.0 # Above the hearts.
		draw_rect(Rect2(640 - width * 0.5, top, width, 34), PANEL)
		_line(label, top + 23, 16, GOLD if not message.is_empty() else LIGHT)
	if game.survival.on: _draw_gauges()
	for i: int in range(game.SLOTS):
		var slot := Rect2(373 + i * 60, 594, 54, 58)
		draw_rect(slot, PANEL)
		if i == game.slot: draw_rect(slot, GOLD, false, 3)
		if game.bag.slots[i].y == 0: draw_string(font, slot.position + Vector2(0, 36), str(i + 1), HORIZONTAL_ALIGNMENT_CENTER, 54, 15, Color(LIGHT, 0.35))
		else: game.art.draw_stack(self, slot, game.bag.slots[i])
	if game.bag.slots[Bag.OTHER].y > 0:
		draw_rect(OTHER_SLOT, PANEL)
		game.art.draw_stack(self, OTHER_SLOT, game.bag.slots[Bag.OTHER])
	draw_rect(Rect2(0, 666, 1280, 54), PANEL)
	_draw_captions()
	_line("WASD  Move    Ctrl  Sprint    Space  Jump%s    Shift  Sneak    Left  Hit, mine    Right  Place, use%s    1–9  Select    F  Other hand    Q  Drop    E  Bag    Esc  Menu" % (["", ", eat"] if game.survival.on else [", twice to fly", ""]), 699, 15)

# What can be heard, in words, with an arrow to the side it comes from unless that is ahead.
func _draw_captions() -> void:
	if Sounds.main == null: return
	var font := ThemeDB.fallback_font
	var top := 570.0
	for n: int in range(Sounds.main.captions.size() - 1, -1, -1):
		var note: Dictionary = Sounds.main.captions[n]
		var from: Vector3 = game.camera.global_transform.affine_inverse() * note.place
		var ahead := -from.normalized().z > 0.5
		var words: String = ("" if ahead or from.x > 0 else "<  ") + note.words + ("" if ahead or from.x <= 0 else "  >")
		var width := font.get_string_size(words, HORIZONTAL_ALIGNMENT_LEFT, -1, 15).x + 24
		draw_rect(Rect2(1268 - width, top, width, 26), PANEL)
		draw_string(font, Vector2(1280 - width, top + 18), words, HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color(LIGHT, 1 - 0.6 * note.age / Sounds.CAPTION_SECONDS))
		top -= 28

# How far the arm has recovered from a blow, or how far a bow is drawn. Under a heavy weapon
# that is ready there is a small mark, as soon as somebody is in reach.
func _draw_arm() -> void:
	var fight: Fight = game.fight
	var part := clampf(fight.drawn / Fight.DRAWN_TICKS, 0, 1) if fight.drawn >= 0 else fight.share() if fight.shows else 1.0
	if part < 1 or fight.drawn >= 0:
		draw_rect(Rect2(622, 382, 36, 7), PANEL)
		draw_rect(Rect2(624, 384, 32 * part, 3), GOLD if part >= 1 else LIGHT)
	elif fight.has_prey() and Fight.Items.about(game.in_hand()).get("a_second", 4.0) < 4:
		draw_colored_polygon(PackedVector2Array([Vector2(640, 380), Vector2(645, 386), Vector2(640, 392), Vector2(635, 386)]), PREY)

# Hearts on the left and loaves on the right, two points each, plates of armour above the
# hearts, and bubbles above the loaves while the player holds their breath.
func _draw_gauges() -> void:
	var life: CairnLife = game.survival.life
	var ticks := int(Time.get_ticks_msec() / 50.0)
	var health := ceili(life.get_health())
	var had := ceili(game.survival.had)
	var blinks: bool = game.survival.blinks()
	var frozen := life.get_frost() >= CairnLife.FROZEN
	for i: int in range(10):
		var at := Vector2(373 + i * GAUGE, 566)
		if health <= 4: at.y += 2 * (hash(ticks * 10 + i) % 2) # Close to the end they tremble.
		_draw_gauge(LIT if blinks else NO_HEART, at)
		if blinks: _draw_gauge(LOST_HEART, at, had - i * 2)
		_draw_gauge(WITHERED_HEART if life.is_withered() else COLD_HEART if frozen else POISONED_HEART if life.is_poisoned() else HEART, at, health - i * 2)
	# What a golden apple has lent.
	for i: int in range(2): _draw_gauge(GOLD_HEART, Vector2(365 - (i + 1) * GAUGE, 566), ceili(life.get_lent()) - i * 2 if not loading else 2)
	var armour := roundi(life.get_armour())
	if armour > 0 or loading: for i: int in range(10):
		_draw_gauge(NO_PLATE, Vector2(373 + i * GAUGE, 540))
		_draw_gauge(PLATE, Vector2(373 + i * GAUGE, 540), armour - i * 2)
	var hunger := life.get_hunger()
	for i: int in range(10):
		var at := Vector2(907 - (i + 1) * GAUGE, 566)
		if life.get_saturation() <= 0 and ticks % (hunger * 3 + 1) == 0: at.y += 2 * (hash(ticks * 10 + i) % 3 - 1) # So do these when the next loaf is about to go.
		_draw_gauge(NO_SICK_LOAF if life.is_sick() else NO_LOAF, at)
		_draw_gauge(SICK_LOAF if life.is_sick() else LOAF, at, hunger - i * 2, true)
	if life.get_air() >= CairnLife.BREATH and not game.survival.touches(CairnLife.UNDER_WATER): return
	var whole := ceili((life.get_air() - 2) * 10.0 / CairnLife.BREATH)
	var all := ceili(life.get_air() * 10.0 / CairnLife.BREATH)
	for i: int in range(all): _draw_gauge(BUBBLE if i < whole else BURST, Vector2(907 - (i + 1) * GAUGE, 540))

# With only one point there is only half of the picture.
func _draw_gauge(kind: int, at: Vector2, points: int = 2, from_the_right: bool = false) -> void:
	if points <= 0: return
	var part := Rect2(0, 0, GAUGE, GAUGE)
	if points == 1: part = Rect2(10 if from_the_right else 0, 0, 12, GAUGE)
	draw_texture_rect_region(gauges, Rect2(at + part.position, part.size), Rect2(part.position + Vector2(kind * GAUGE, 0), part.size))
