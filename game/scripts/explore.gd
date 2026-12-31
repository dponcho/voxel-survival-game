extends Node3D

# The playable session: input, movement, camera and what the player is aiming at.
signal leave
const Art = preload("res://scripts/explore_art.gd")
const Hud = preload("res://scripts/explore_hud.gd")
const World = preload("res://scripts/explore_world.gd")
const Settings = preload("res://scripts/settings.gd")
const Boats = preload("res://scripts/boats.gd")
const Weather = preload("res://scripts/weather.gd")
const Heavens = preload("res://scripts/sky.gd")
const Items = preload("res://scripts/items.gd")
const Bag = preload("res://scripts/bag.gd")
const BagScreen = preload("res://scripts/bag_screen.gd")
const Hand = preload("res://scripts/hand.gd")
const Survival = preload("res://scripts/survival.gd")
const Fight = preload("res://scripts/fight.gd")
const Rest = preload("res://scripts/rest.gd")
const Store = preload("res://scripts/store.gd")
const Portals = preload("res://scripts/portals.gd")
const Fields = preload("res://scripts/fields.gd")
const Aim = preload("res://scripts/aim.gd")
const Ears = preload("res://scripts/ears.gd")
const Sounds = preload("res://scripts/sounds.gd")
const BODY := AABB(Vector3(-0.3, 0, -0.3), Vector3(0.6, 1.8, 0.6))
const REACH := 4.5
# Java Edition's numbers, so that moving and building feel familiar.
const WALK_SPEED := 4.317
const SPRINT_SPEED := 5.612
const FLY_SPEED := 10.92
const FLY_CLIMB_SPEED := 7.5
const DOUBLE_TAP_MS := 300 # Pressing Space twice within this time starts or ends flight.
const SNEAK_SHARE := 0.3 # Of the walking speed.
const EYE_M := 1.62
const SNEAK_EYE_M := 1.27
const LEDGE_M := 0.6 # Sneaking does not step off anything higher.
const LAG := Vector2(14, 1.5) # Who steps up onto something sees that a moment later: the share of it that is made up for in a second, and the least in metres.
const NEXT_BLOCK_SECONDS := 0.25 # The pause between blocks while the mining button stays down.
const NEXT_PLACE_SECONDS := 0.2 # The same for placing.
const VIEW_DEGREES := 75.0 # From the lower edge of the screen to the upper one,
const FOCUS := 0.15 # and how much less of that is left while a bow is drawn.
const JUMP_SPEED := 6.9
const GRAVITY := 18.0
const LIFT_SPEED := 0.907 # How fast somebody floats upwards who has met a spark, and how soon.
const LIFT_PULL := 4.87
const SWIM_SHARE := 0.5 # Of the walking speed.
const RISE_SPEED := 2.6 # Swimming up, and the speeds of sinking and of diving.
const SINK_SPEED := 1.4
const DIVE_SPEED := 3.2
const CLIMB_OUT_SPEED := 5.2 # Enough to get from the water onto a bank one block high.
const LAVA_SHARE := 0.18 # Of the walking speed, and how fast one rises and sinks in lava.
const LAVA_SPEED := 0.8
const CLIMB_SPEED := 2.35 # Up on vines,
const HOLD_SPEED := 3.0 # and the most in every other direction.
# In a berry bush and in powder snow: the share of the walking speed, how fast one sinks, and
# how fast a jump begins that ends after a third or two thirds of a block.
const IN_BUSH := Vector3(0.36, 1.2, 3.4)
const IN_POWDER := Vector3(0.41, 2.35, 4.75)
const IN_WEB := Vector3(0.1135, 0.08, 0.42) # Nobody can jump there.
static var BUCKET := Items.find("Bucket")
static var FULL_BUCKETS: Array[int] = [Items.find("Water bucket"), Items.find("Lava bucket"), Items.find("Powder snow bucket")]
static var LAVA := World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.name == "Lava")
const FLOAT_M := 0.4 # Water this high above the feet carries the player.
const WATER_DRIFT := 1.4 # How fast running water takes the player along, and lava.
const LAVA_DRIFT := 0.35
const SLOTS := Bag.HAND
const CHIP_SECONDS := 0.05 # While the player mines, a piece flies off this often.
const LOADING_VIEW_M := 32.0 # Little is drawn behind the loading screen, so that loading is quick.
const START_VIEW_M := 128.0 # Play starts once the land is ready this far around. The rest follows.
# What each world looks like from inside: how much light there is where none gets, how
# far one can see at most, and which share of that is free of fog. Under the open sky the
# colour of the air follows the time of day. In some biomes it is another one.
const SKIES: Array[Dictionary] = [
	{"name": "Overworld", "sky": Color.BLACK, "twilight": Vector3.ZERO, "far": INF, "clear": 0.8, "air": {}},
	{"name": "Nether", "sky": Color("4a100c"), "twilight": Vector3(0.17, 0.125, 0.095), "far": 160.0, "clear": 0.1, "air": {
		"Soul sand valley": Color("1c4a48"), "Crimson forest": Color("4c0608"), "Warped forest": Color("1c0f30"), "Basalt deltas": Color("655d6c")}},
	{"name": "The End", "sky": Color("1a1424"), "twilight": Vector3(0.29, 0.30, 0.28), "far": INF, "clear": 0.4, "air": {}},
]
# The farthest anyone sees where no daylight gets. Regions deep underground are not drawn
# much farther (see BURIED_VIEW_M in engine_hooks.h), and dark air hides where they end.
const CAVE_VIEW_M := 96.0
const DAYLIGHT := 4 # With less sunlight than this around the eyes, distant dark places are black.
const LIGHT_SECONDS := 0.1 # How often the light around the eyes is looked at.

const NIGHT := 11 # How dark the sky gets, as the rules for creatures count it.

const DEAD_EYE_M := 0.5 # Whoever dies sinks to the ground,
const DEAD_TILT := deg_to_rad(16) # and to the side.

static var populated := true # Creatures come by themselves. Some automatic checks are better off alone.

const SAVE_SECONDS := 1.0 # A changed block is in the file after about this long,
const REST_SECONDS := 15.0 # and a player who only walks around after this.

var save: CairnSave # Where this world is kept. Without one nothing outlasts the session.
var title := "" # What the player calls it.
var creative := true # This world gives flight, travel and the hour of the day away. In others the player has to survive.
var unsaved_seconds := 0.0
var art := Art.new()
var bag := Bag.new()
var screen: BagScreen # The bag or whatever else is open. The world goes on meanwhile.
var world: World
var visited: Array[CairnWorld] = [null, null, null] # Those the player has been to since the start.
# Where liquids were still running in the others. Null if the file does not say.
var motions: Array = [{}, {}, {}]
var running: Array = [[], [], []]
var lying: Array = [[], [], []] # What lies around in each of them.
var living: Array = [[], [], []] # The creatures near the player in each, and the arrows.
var arrows: Array = [[], [], []]
var stores: Array = [{}, {}, {}] # What is in the chests and furnaces of each,
var touched: Array = [{}, {}, {}] # and which of them may differ from what the file has.
var vault := Store.new(Store.CHEST_SLOTS) # What is in all ender chests. It belongs to the player.
var probe := CairnProbe.new()
var player: Vector3
var eye_m := EYE_M
var eye_lag := 0.0 # So much lower is the view after a step up.
var vertical := 0.0
var grounded := false
var pushing := false # The last step ended at something that stood in the way.
var runs := false # The player is sprinting right now.
var motion := Vector3.ZERO # How fast they are, in blocks per second.
var survival := Survival.new(self)
var fight := Fight.new(self)
var rest := Rest.new(self)
var portals := Portals.new(self)
var fields := Fields.new(self)
var ears := Ears.new(self)
var difficulty := 2 # How dangerous the world is: 0 for peaceful, then easy, normal and hard.
var death: Array = [0, 0, 0, 0, 0, 0] # In which world the player died last, at which X, Y and Z, how many things fell out, and what it was.
var dead_seconds := 0.0 # Since then.
var lies_dead := false # Everything has fallen out already, and the player has not come back yet.
var is_away := false # Another window is in front meanwhile.
# Beside the bed or where the world began, a safe place still has to be found for somebody who comes back.
enum Return { NOT, FROM_DEATH, FROM_THE_END }
var coming_back := Return.NOT
var blocked_moves := 0
var camera := Camera3D.new()
var env := Environment.new()
var view_m := 0.0 # How far the player sees now. Follows the setting once that terrain is loaded.
var requested_frame := 0
var change_seconds := 0.0 # Until a moved slider takes effect.
var catching_up := false # A new render distance is still loading.
var arriving := false # From a journey or for the first time, with the best way to look still to be found.
var sight: Variant = null # The middle of what they have come to see, if there is something.
var floating := false # Someone who arrives in the air stays there.
var first_full_frame := -1
var marker := Art.outline()
var cracks := MeshInstance3D.new() # Over the block that is being mined.
var cracked := [0, Vector3i.ZERO] # Which block they were made for, and where.
var hand := Hand.new(art)
var other_hand := Hand.new(art, true)
var samples := Node3D.new()
var sample_screen: BagScreen
var hud := Hud.new()
var slot := 0
var closing := false

# What the player wants to do. The keyboard and mouse fill these in, unless a
# test or the performance check is steering.
var scripted := false
var wish := Vector2.ZERO
var speed := WALK_SPEED
var jumping := false
var sneaking := false
var sprinting := false
var flying := false
var space_pressed_at := -DOUBLE_TAP_MS
var mining := false
var mine_asked := false # A click could not be answered yet, because the worker was reading that spot.
var placing := false

var in_water := false
var head_under := 0 # What the player looks out of: water, lava, powder snow or nothing.
var air := Color.BLACK # The colour of the distance here,
var air_m := Vector2.ZERO # from where on it hides things and from where on it hides everything.
var gloom := 0.0 # From 0 near daylight to 1 where none of it gets.
var eye_light := Vector2i(15, 0) # Sunlight at noon and lamplight where the player's eyes are.
var light_age := INF
var target: Aim
var target_block := 0
var mining_cell := Vector3i.ZERO
var mining_with := 0 # What was in the hand when the player began.
var mined := 0.0 # How much of that block is done, up to 1.
var chip_seconds := 0.0
var pause_seconds := 0.0
var place_pause := 0.0
var place_asked := false # A click that has not been answered yet.
var place_count := 0 # Blocks placed since the button went down.
var place_refusal := ""
var message_seconds := 0.0
var full_seconds := 0.0 # Until it is time to say again that the bag is full.
var loading_seconds := 0.0
var day_seconds := 0.0 # Since the first morning of this world.
var sky := Heavens.new()
var weather := Weather.new()
var boats := Boats.new()
static var SPYGLASS := Items.find("Spyglass")
var scope_slot := -1

func _ready() -> void:
	var surroundings := WorldEnvironment.new()
	env.background_mode = Environment.BG_COLOR
	surroundings.environment = env
	add_child(surroundings)
	add_child(sky)
	add_child(boats)
	add_child(weather)
	add_child(weather.bolt)
	weather.start(save.get_world_seed() if save != null else 0)
	camera.rotation = Vector3(-0.1, 0, 0)
	creative = save == null or not save.is_survival()
	survival.on = not creative
	var before: Variant = JSON.parse_string(save.get_state()) if save != null and not save.get_state().is_empty() else null
	if before is Dictionary:
		_return_to(before)
		if not bag.rest.is_empty(): notice("Your bag is full. %d more things wait for free slots" % bag.count_rest(), 10)
	else:
		_enter(CairnWorld.OVERWORLD)
		player = world.spawn_point()
		arriving = true
	# Whoever left in the middle of a flight or a fall goes on with it.
	var before_loading := [flying and creative and not survival.on, vertical, survival.fallen]
	_start_loading()
	flying = before_loading[0]
	vertical = before_loading[1]
	survival.fallen = before_loading[2]
	camera.current = true
	add_child(camera)
	camera.fov = VIEW_DEGREES
	camera.add_child(hand)
	camera.add_child(other_hand)
	add_child(marker)
	cracks.material_override = art.cracks
	cracks.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(cracks)
	_sync_pose()
	var layer := CanvasLayer.new()
	add_child(layer)
	hud.game = self
	layer.add_child(hud)
	hud.resume.connect(_pause.bind(false))
	hud.exit_requested.connect(_leave)
	hud.distance_changed.connect(func() -> void: change_seconds = 0.25)
	hud.brightness_changed.connect(_tint_view)
	hud.travel_requested.connect(func(dimension: CairnWorld.Dimension, biome: int) -> void:
		if not travel(dimension, biome): notice("There is none in this world"))
	hud.visit_requested.connect(func(kind: int) -> void:
		if not visit(kind): notice("There is none in this world"))
	hud.hour_requested.connect(func(hour: float) -> void: day_seconds = Heavens.next(day_seconds, hour))
	hud.mode_requested.connect(_change_mode)
	hud.comeback_requested.connect(come_back)
	hud.difficulty_requested.connect(func() -> void: set_difficulty((difficulty + 1) % Hud.DIFFICULTIES.size()))
	_pause(false)
	# Draw the outline and a bit of every material behind the loading screen. Otherwise
	# the game would stutter when the player first sees water, a plant or a broken block,
	# while its shader compiles.
	weather.position = (camera.position - camera.basis.z * 3.0).floor()
	weather.bolt.position = camera.position - camera.basis.z * 3.0
	weather.bolt.show()
	marker.position = camera.position - camera.basis.z * 3.0
	marker.show()
	for material: Material in art.materials + [art.cracks, art.skin]:
		var sample := MeshInstance3D.new()
		sample.mesh = QuadMesh.new()
		sample.material_override = material
		sample.position = Vector3(0, 0, -3)
		samples.add_child(sample)
	for material: Material in [art.thing, art.chip]:
		var sample := World.Things.make_many(art.mesh_of(World.STONE), material)
		sample.multimesh.instance_count = 1
		sample.multimesh.set_instance_transform(0, Transform3D(Basis.IDENTITY, Vector3(0, 0, -3)))
		samples.add_child(sample)
	var being := World.Things.make_many(BoxMesh.new(), art.creature)
	being.multimesh.instance_count = 1
	being.multimesh.set_instance_transform(0, Transform3D(Basis.IDENTITY, Vector3(0, 0, -3)))
	being.multimesh.set_instance_color(0, Color(1, 1, 1, 0))
	being.multimesh.set_instance_custom_data(0, Color(0, 60, 0, 0))
	samples.add_child(being)
	camera.add_child(samples)
	sample_screen = BagScreen.new(self, BagScreen.Kind.TABLE)
	sample_screen.show_behind_parent = true
	hud.add_child(sample_screen)

func _enter(dimension: CairnWorld.Dimension) -> void:
	if world != null:
		if world.blocks.dimension == dimension: return
		boats.leave()
		world.settle()
		world.blocks.leave_creatures()
		world.queue_free()
	weather.visible = world == null
	weather.refresh = 0
	world = World.new(blocks_of(dimension), art, stores[dimension], touched[dimension])
	add_child(world)

# The blocks of one of the three worlds, which begins to exist when it is first needed.
func blocks_of(dimension: CairnWorld.Dimension) -> CairnWorld:
	if visited[dimension] == null:
		visited[dimension] = World.make(dimension, save)
		if running[dimension] == null: visited[dimension].wake_everything()
		else: visited[dimension].set_running(PackedInt32Array(running[dimension]))
		visited[dimension].resume_motion(motions[dimension])
		visited[dimension].resume_drops(lying[dimension])
		visited[dimension].resume_creatures(living[dimension])
		visited[dimension].resume_shots(arrows[dimension])
		if save != null: visited[dimension].resume_herds(save.read_herds(dimension))
		visited[dimension].difficulty = difficulty
		visited[dimension].populated = populated
		stores[dimension] = World.read_stores(save, dimension)
	return visited[dimension]

func _start_loading() -> void:
	if boats.riding != null and player.distance_squared_to(boats.riding.keel) > 4: boats.leave()
	probe.set_loading(true)
	vertical = 0
	flying = false
	grounded = false
	pushing = false
	eye_lag = 0
	survival.fallen = 0
	fight.forget()
	rest.get_up()
	ears.forget()
	target = null
	loading_seconds = 0
	first_full_frame = -1
	catching_up = false
	hud.loading = true
	_sync_pose()
	_request_distance()
	_see(LOADING_VIEW_M)

# Goes to another place, in this world or another one. Returns whether there is
# such a place. A biome of -1 stands for the world's own starting point.
func travel(dimension: CairnWorld.Dimension, biome: int = -1) -> bool:
	var from := Vector3i(player.floor())
	var blocks := blocks_of(dimension)
	var place: Variant = blocks.find_spawn() if biome < 0 else blocks.find_biome(biome, from)
	if place == null: return false
	_enter(dimension)
	player = World.standing_on(place)
	arriving = dimension != CairnWorld.THE_END or Vector2(player.x, player.z).length() > 150
	if not arriving: camera.rotation = Vector3(0, atan2(player.x, player.z), 0) # Towards the pillars.
	_start_loading()
	return true

# To the nearest village, temple and so on, by its number in CairnWorld.list_structures().
func visit(kind: int) -> bool:
	var dimension := CairnWorld.get_structure_dimension(kind) as CairnWorld.Dimension
	var place: Variant = blocks_of(dimension).find_structure(kind, Vector3i(player.floor()))
	if place == null: return false
	_enter(dimension)
	player = World.standing_on(place)
	arriving = true
	sight = blocks_of(dimension).find_sight(kind, place)
	_start_loading()
	return true

# Through a portal, to a place in another world.
func pass_to(dimension: CairnWorld.Dimension, place: Vector3) -> void:
	_enter(dimension)
	player = place
	arriving = false
	_start_loading()

# Goes to a point of this world, as Java Edition's /tp does. The text gives X, Y and Z, or
# only X and Z for the ground there. A "~" counts from where the player is. Returns what is
# wrong with it, or nothing. Survival worlds do not offer this.
func teleport(text: String) -> String:
	if not creative: return "Survival worlds have to be walked."
	var parts := text.replace(",", " ").replace("/tp", " ").split(" ", false)
	if parts.size() != 2 and parts.size() != 3: return "Three numbers are needed, or two for X and Z."
	var to := player
	for i: int in range(parts.size()):
		var axis := i if parts.size() == 3 else i * 2
		var part := parts[i].trim_prefix("~")
		var from_here := parts[i].begins_with("~")
		if not part.is_valid_float() and not (from_here and part.is_empty()): return "\"%s\" is not a number." % parts[i]
		to[axis] = (player[axis] if from_here else 0.0) + float(part)
		if axis != 1 and not from_here and part.is_valid_int(): to[axis] += 0.5 # The middle of the block.
	var room := world.bounds.grow(-2)
	if not is_finite(to.x + to.y + to.z) or to.clamp(room.position, room.end) != to:
		return "This world goes from %d to %d, and from %d to %d in height." % [room.position.x, room.end.x, room.position.y, room.end.y]
	var here := Vector3i(to.floor())
	if parts.size() == 2:
		var ground: Variant = world.blocks.find_ground(here)
		if ground == null: return "There is no ground there. Give a height too."
		to.y = ground.y + 0.05
	else:
		var room_above: Vector3i = world.blocks.find_room(here)
		if room_above != here:
			to.y = room_above.y + 0.05
			notice("There is rock at that height. This is the first free place above.", 6)
	var flew := flying
	player = to
	arriving = false
	_start_loading()
	floating = not survival.on and (flew or parts.size() == 3)
	return ""

# How far the player can see here with the chosen render distance.
func _reach() -> float:
	return minf(Settings.view_m(), SKIES[world.blocks.dimension].far)

# The air hides everything exactly where drawing stops.
func _see(metres: float) -> void:
	view_m = metres
	_tint_view()

func _tint_view() -> void:
	var here: Dictionary = SKIES[world.blocks.dimension]
	var outside: bool = world.blocks.dimension == CairnWorld.OVERWORLD
	var color := air
	if outside:
		# Towards the rising or setting sun the distance burns too.
		var dawn := Heavens.dawn_at(day_seconds)
		var towards := clampf(Vector2(-camera.basis.z.x, -camera.basis.z.z).normalized().dot(Vector2(Heavens.way_to_sun(day_seconds).x, 0).normalized()) * 0.5 + 0.5, 0, 1)
		color = weather.overcast(air).lerp(dawn, dawn.a * towards * towards * (1 - weather.cloud))
	air_m = Vector2(view_m * here.clear, view_m)
	if head_under != 0:
		var water: bool = World.BLOCKS[head_under].water
		var lava: bool = World.BLOCKS[head_under].lava
		color = Color("a83a08") if lava else (Color("1d3f78") if water else Color("bcd0e2")) * brightness_here()
		air_m = Vector2(0, minf(view_m, 40.0 if water else 3.0 if lava else 2.0))
	env.background_color = color
	camera.far = air_m.y
	sky.visible = outside and head_under == 0
	if sky.visible: sky.show_time(day_seconds, gloom, air_m.y, weather)
	var cave_m := minf(view_m, CAVE_VIEW_M)
	art.set_air(color, air_m, gloom if head_under == 0 else 0.0, Heavens.CAVE_AIR, Vector2(cave_m * 0.4, cave_m))
	art.set_light(Heavens.light_at(day_seconds) * weather.brightness() if outside else Vector3.ZERO, here.twilight, Settings.brightness / 100.0)

# How bright a grey wall in front of the player would be, roughly.
func brightness_here() -> float:
	var day := Heavens.brightness_at(day_seconds) * weather.brightness() if world.blocks.dimension == CairnWorld.OVERWORLD else 0.0
	return lerpf(0.12, 1.0, maxf(eye_light.x * day, eye_light.y) / 15.0)

# The air takes on the colour of the hour or the biome, and where no daylight gets it is
# dark. After an arrival that happens at once.
func _change_air(delta: float) -> void:
	var here := Vector3i(camera.position.floor())
	var outside: bool = world.blocks.dimension == CairnWorld.OVERWORLD
	light_age += delta
	if light_age >= LIGHT_SECONDS:
		light_age = 0
		eye_light = world.blocks.get_light(world.terrain, here)
		if outside and eye_light.x < DAYLIGHT: sky.set_ground(world.blocks.get_ground(camera.position, minf(view_m, CAVE_VIEW_M), Heavens.DIRECTIONS))
	var around: Dictionary = SKIES[world.blocks.dimension]
	var wanted: Color = Heavens.horizon_at(day_seconds) if outside else around.air.get(World.BIOMES[world.blocks.get_biome(here)].name, around.sky)
	air = air.lerp(wanted, minf(delta * 2, 1))
	gloom = move_toward(gloom, clampf(1 - eye_light.x / float(DAYLIGHT), 0, 1) if outside else 0.0, delta)
	_tint_view()

func _request_distance() -> void:
	world.load_within(_reach())
	requested_frame = Engine.get_process_frames()

# All terrain in range is loaded. The engine takes a frame to notice a new distance.
func _has_settled() -> bool:
	return Engine.get_process_frames() > requested_frame + 2 and world.is_settled(probe)

# The player moved the render distance slider and has let it rest. Seeing less
# happens at once. Seeing farther waits for that terrain, so that no gaps show.
func _change_distance() -> void:
	_request_distance()
	if hud.loading:
		first_full_frame = -1
		return
	_see(minf(view_m, _reach()))
	probe.set_loading(true)
	catching_up = true

# The view widens as terrain arrives, and never shows a place that is not ready.
func _catch_up(delta: float) -> void:
	if view_m < _reach():
		var wider := minf(view_m + 80 * delta, _reach())
		if _has_settled() or _is_drawn(wider): _see(wider)
	elif _has_settled():
		catching_up = false
		probe.set_loading(false)

func _sync_pose() -> void:
	if rest.is_down(): camera.transform = rest.pose()
	else: camera.position = player + Vector3.UP * (eye_m - eye_lag)
	world.viewer.position = player
	var around := _liquid_at(camera.position)
	var cell := Vector3i(camera.position.floor())
	if around == 0 and not hud.loading and world.block_at(cell) == Survival.POWDER: around = Survival.POWDER
	if around == head_under: return
	head_under = around
	_tint_view()

# The water or lava at a point, or 0. The topmost water does not fill its cell.
func _liquid_at(point: Vector3) -> int:
	var cell := Vector3i(point.floor())
	if hud.loading or not world.is_loaded(AABB(Vector3(cell), Vector3.ONE)): return 0
	var block := world.block_at(cell)
	if World.BLOCKS[block].level == 0: return 0
	var above: Dictionary = World.BLOCKS[world.block_at(cell + Vector3i.UP)]
	return block if point.y - cell.y < World.BLOCKS[block].level or (above.water if World.BLOCKS[block].water else above.lava) else 0

func _pause(value: bool) -> void:
	stop()
	if screen != null: close_screen()
	hud.set_paused(value)
	Sounds.pause(value)
	if not scripted:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if value else Input.MOUSE_MODE_CAPTURED

# The player lets go of everything.
func stop() -> void:
	scope_slot = -1
	fight.let_go()
	wish = Vector2.ZERO
	jumping = false
	sneaking = false
	sprinting = false
	placing = false
	place_asked = false
	_stop_mining()

func open_screen(kind: BagScreen.Kind, opened: Array = []) -> void:
	if screen != null or hud.paused or hud.loading: return
	stop()
	if kind == BagScreen.Kind.CHEST: ears.open_lid(opened[0].cell)
	screen = BagScreen.new(self, kind, opened)
	hud.add_child(screen)
	if not scripted: Input.mouse_mode = Input.MOUSE_MODE_VISIBLE

# What is still on the pointer or in the crafting grid goes back into the bag. The player
# drops what does not fit.
func close_screen() -> void:
	if screen == null: return
	if screen.kind == BagScreen.Kind.CHEST: ears.shut_lid()
	screen.queue_free()
	screen = null
	var loose := bag.loose_ends()
	bag.held = Items.NOTHING
	bag.grid.fill(Items.NOTHING)
	for stack: Vector3i in loose:
		var left := bag.add(stack, slot)
		if left.y > 0: throw_away(left)
	if not scripted: Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_IN: is_away = false
	if what != NOTIFICATION_APPLICATION_FOCUS_OUT or not is_node_ready() or closing or scripted: return
	is_away = true
	if screen == null and not survival.is_dead(): _pause(true)

func _leave() -> void:
	if closing: return
	closing = true
	_pause(true)
	ears.forget()
	if save != null:
		world.settle()
		hud.show_saving()
		while not save.is_finished() and not _hand_over(): await get_tree().process_frame
		save.finish()
		while not save.is_finished(): await get_tree().process_frame
	leave.emit()

# ---- Saving ---------------------------------------------------------------

# Everything of this moment together: changed blocks, the player with all they carry, what
# lies around, what is in chests and furnaces, and all creatures. So nothing can be lost or
# doubled. False while the last handover is still being written.
func _hand_over() -> bool:
	var news := {}
	var herds := {}
	for dimension: int in range(3):
		news.merge(World.describe_stores(dimension, stores[dimension], touched[dimension]))
		if visited[dimension] == null: continue
		var asleep: Dictionary = visited[dimension].describe_herds()
		for area: Vector2i in asleep: herds[CairnSave.herd_key(dimension, area)] = asleep[area]
	if not save.write(_describe_player(), news, herds): return false
	for dimension: int in range(3):
		World.forget_news(stores[dimension], touched[dimension])
		if visited[dimension] != null: visited[dimension].keep_herds()
	unsaved_seconds = 0
	boats.dirty = false
	return true

# Everything that is neither a block nor in a chest nor asleep, as a text for the file: the
# player, the time, creatures near them, what is falling or lies around, and where liquids
# still run. Blocks, items and creatures go by their numbers, which never change.
func _describe_player() -> String:
	for dimension: int in range(3):
		if visited[dimension] == null: continue
		running[dimension] = Array(visited[dimension].get_running())
		motions[dimension] = visited[dimension].describe_motion()
		lying[dimension] = visited[dimension].describe_drops()
		living[dimension] = visited[dimension].describe_creatures()
		arrows[dimension] = visited[dimension].describe_shots()
	return JSON.stringify({"world": world.blocks.dimension, "position": [player.x, player.y, player.z], "view": [camera.rotation.x, camera.rotation.y],
		"flying": flying, "falling": vertical, "survival": survival.describe(), "death": death, "coming_back": coming_back, "vault": vault.slots.map(Items.pack), "home": rest.home, "difficulty": difficulty, "portals": portals.describe(),
		"slot": slot, "bag": bag.describe(), "time": day_seconds, "weather": weather.describe(), "boats": boats.describe(), "motions": motions, "running": running, "lying": lying, "living": living, "arrows": arrows}, "", true, true)

# Takes up play where such a text says.
func _return_to(saved: Dictionary) -> void:
	if saved.has("bag"): bag.restore(saved.bag)
	else: bag.restore_counts(saved.carried, saved.slots) # From before there were stacks.
	slot = int(saved.slot)
	flying = saved.flying
	vertical = float(saved.get("falling", 0))
	survival.restore(saved.get("survival", {}))
	death = saved.get("death", death)
	coming_back = int(saved.get("coming_back", Return.NOT)) as Return
	var kept: Array = saved.get("vault", [])
	for at: int in range(mini(kept.size(), Store.CHEST_SLOTS)): vault.slots[at] = Items.unpack(kept[at])
	rest.home = saved.get("home", []).map(func(number: float) -> int: return int(number)) # A file does not know whole numbers.
	set_difficulty(int(saved.get("difficulty", difficulty)))
	portals.restore(saved.get("portals", {}))
	player = Vector3(saved.position[0], saved.position[1], saved.position[2])
	camera.rotation = Vector3(saved.view[0], saved.view[1], 0)
	day_seconds = saved.get("time", 0.0)
	weather.restore(saved.get("weather", {}))
	running = saved.get("running", [null, null, null])
	lying = saved.get("lying", lying)
	living = saved.get("living", living)
	arrows = saved.get("arrows", arrows)
	motions = saved.get("motions", [{}, {}, {}])
	if saved.has("motion"): motions[int(saved.world)] = saved.motion
	_enter(int(saved.world) as CairnWorld.Dimension)
	boats.restore(saved.get("boats", []), int(saved.world))

# Hands over what is new. The file is written in the background.
func _keep(delta: float) -> void:
	if save == null: return
	unsaved_seconds += delta
	var changed := boats.dirty or range(3).any(func(d: int) -> bool: return (visited[d] != null and visited[d].count_changes() > 0) or World.has_news(stores[d], touched[d]))
	if unsaved_seconds > (SAVE_SECONDS if changed else REST_SECONDS): _hand_over()
	hud.trouble = save.get_error()
	var news := save.take_notice()
	if not news.is_empty(): notice(news, 6)

func _exit_tree() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	Sounds.hush()
	Sounds.pause(false)

func _input(event: InputEvent) -> void:
	if closing or scripted or screen != null or survival.is_dead(): return
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_ESCAPE:
		get_viewport().set_input_as_handled()
		_pause(not hud.paused)
		return
	if hud.paused or hud.loading: return
	if rest.is_down():
		if event.is_pressed() and not event.is_echo(): rest.get_up()
		return
	if event is InputEventMouseMotion:
		var turn := 0.00028 if scope_slot >= 0 else 0.002
		camera.rotation.y -= event.relative.x * turn
		camera.rotation.x = clampf(camera.rotation.x - event.relative.y * turn, -1.56, 1.56)
	elif event is InputEventKey and event.pressed and not event.echo:
		if event.keycode > KEY_0 and event.keycode <= KEY_0 + SLOTS: _choose_slot(event.keycode - KEY_1)
		elif event.keycode == KEY_E:
			get_viewport().set_input_as_handled()
			open_screen(BagScreen.Kind.BAG)
		elif event.keycode == KEY_Q and bag.slots[slot].y > 0:
			var stack := bag.slots[slot]
			if not event.ctrl_pressed: stack.y = 1
			throw_away(stack)
			bag.use(slot, stack.y)
			hand.strike()
		elif event.keycode == KEY_F:
			fight.let_go()
			bag.swap(slot)
		elif event.physical_keycode == KEY_SPACE and not survival.on and boats.riding == null:
			# As in Java Edition's Creative mode. It helps to look at the land from above.
			if Time.get_ticks_msec() - space_pressed_at < DOUBLE_TAP_MS:
				flying = not flying
				if flying: notice("Flying. Press Space twice to stop")
				vertical = 0
				space_pressed_at = -DOUBLE_TAP_MS
			else: space_pressed_at = Time.get_ticks_msec()
	elif event is InputEventMouseButton:
		match event.button_index:
			MOUSE_BUTTON_LEFT: strike(event.pressed)
			MOUSE_BUTTON_RIGHT:
				_hold_placing(event.pressed)
			MOUSE_BUTTON_MIDDLE:
				if event.pressed: _pick_target()
			MOUSE_BUTTON_WHEEL_DOWN:
				if event.pressed: _choose_slot((slot + 1) % SLOTS)
			MOUSE_BUTTON_WHEEL_UP:
				if event.pressed: _choose_slot((slot + SLOTS - 1) % SLOTS)

# The button for blows and for mining goes down or up. Nobody strikes while they draw a bow,
# hold up a shield or eat. What breaks at once does so right away: a tap on a touchpad can be
# over before the next tick.
func strike(down: bool) -> void:
	var asked := mine_asked and not down
	_stop_mining()
	mine_asked = asked
	if down and (fight.is_busy() or survival.meal != 0 or scope_slot >= 0): return
	if down and boats.interact(self, true): return
	mining = down
	placing = placing and not mining
	if not mining: return
	fight.swing()
	_mine(0)

# The number of what is in the player's hand, or 0.
func in_hand() -> int:
	return bag.slots[slot].x

# What is in a slot wears out.
func wear_out(at: int, amount: int) -> void:
	var name := Items.name_of(bag.slots[at].x)
	if not bag.wear(at, amount): return
	notice("Your %s broke" % name.to_lower(), 3)
	Sounds.play("tool_break")

func _choose_slot(number: int) -> void:
	scope_slot = -1
	slot = number
	if in_hand() != 0: notice(Items.name_of(in_hand()))

# Takes the block under the crosshair into the hand, if the player has one.
func _pick_target() -> void:
	var item: int = World.BLOCKS[target_block].item
	var at := bag.slots.find_custom(func(stack: Vector3i) -> bool: return stack.x == item)
	if target == null or item == 0 or at < 0: return
	if at < SLOTS:
		_choose_slot(at)
		return
	var there := bag.slots[at]
	bag.slots[at] = bag.slots[slot]
	bag.slots[slot] = there
	_choose_slot(slot)

# The player throws something ahead. It takes a while until they could pick it up again.
func throw_away(stack: Vector3i) -> void:
	var speed_now := -camera.basis.z * 0.3 + Vector3(randf_range(-0.02, 0.02), 0.1 + randf_range(-0.02, 0.02), randf_range(-0.02, 0.02))
	world.blocks.drop(stack.x, stack.y, stack.z, camera.position + Vector3.DOWN * 0.3, speed_now, 40)

# Everything around the player's body comes along, as far as there is room for it.
func _pick_up(delta: float) -> void:
	full_seconds -= delta
	var got := false
	var around := AABB(player + BODY.position - Vector3(1, 0.5, 1), BODY.size + Vector3(2, 1, 2))
	for heap: Array in world.blocks.find_drops(around):
		var left := bag.add(Vector3i(heap[1], heap[2], heap[3]), slot)
		got = got or left.y < heap[2]
		if left.y < heap[2]: world.blocks.take_drop(heap[0], heap[2] - left.y)
		elif full_seconds <= 0:
			full_seconds = 30
			notice("Your bag is full", 2)
	for arrow: int in world.blocks.find_arrows(around):
		if bag.add(Vector3i(Fight.ARROW, 1, 0), slot).y > 0: break
		world.blocks.take_arrow(arrow)
		got = true
	if got: Sounds.play("pop")

func _physics_process(delta: float) -> void:
	if closing: return
	_keep(delta)
	if change_seconds > 0:
		change_seconds -= delta
		if change_seconds <= 0: _change_distance()
	elif catching_up and not hud.loading: _catch_up(delta)
	if hud.paused: return
	if hud.loading:
		_finish_loading(delta)
		return
	if lies_dead:
		if not is_away: _lie(delta) # What the player lost does not get older while they are.
		return
	if not scripted and screen == null:
		wish = Vector2(float(Input.is_physical_key_pressed(KEY_D)) - float(Input.is_physical_key_pressed(KEY_A)),
				float(Input.is_physical_key_pressed(KEY_S)) - float(Input.is_physical_key_pressed(KEY_W)))
		jumping = Input.is_physical_key_pressed(KEY_SPACE)
		sneaking = Input.is_physical_key_pressed(KEY_SHIFT)
		sprinting = Input.is_physical_key_pressed(KEY_CTRL) and wish.y < 0
	if not boats.live(self, delta): _move(delta)
	fight.suffer()
	survival.live(delta)
	if survival.is_dead():
		_die()
		return
	if survival.hit_ago == 0: rest.get_up()
	rest.live(delta)
	portals.live(delta)
	if hud.loading: return
	camera.rotation.z = survival.tilt() + portals.sway()
	_change_air(delta)
	look_ahead()
	fight.live(delta)
	_mine(delta)
	_pick_up(delta)
	_live(delta)
	_show_hands(delta)
	day_seconds += delta
	place_pause = maxf(place_pause - delta, 0)
	if survival.meal == 0 and not fight.is_busy() and (place_asked or (placing and place_pause == 0)): _place()
	message_seconds -= delta
	if message_seconds <= 0: hud.message = ""
	marker.visible = target != null and screen == null
	if marker.visible: _show_outline()
	hud.refresh()

func _show_outline() -> void:
	marker.position = Vector3(target.position)
	marker.mesh = art.outline_of(target_block, world.blocks.outline(world.terrain, target.position) if World.BLOCKS[target_block].joins else PackedVector3Array())

# What the player aims at: a block, or a creature before it.
func look_ahead() -> void:
	target = null if rest.is_down() else aim()
	target_block = 0 if target == null else world.block_at(target.position)
	fight.aim()

# The world goes on for a moment, and everybody in it knows where the player is.
func _live(delta: float) -> void:
	var state := CairnWorld.IS_THERE | (CairnWorld.SNEAKS if sneaking else 0) | (CairnWorld.BLOCKS if fight.is_blocking() else 0)
	if survival.on and not lies_dead: state |= CairnWorld.IS_PREY
	world.blocks.set_player(player, eye_m, Vector2(camera.rotation.x, camera.rotation.y), state)
	world.blocks.set_hands(in_hand(), bag.slots[Bag.OTHER].x, screen.merchant if screen != null else 0)
	# There is neither sun nor day in the other two worlds.
	weather.live(self, delta)
	world.blocks.darkness = maxi(weather.shade(), int((1 - Heavens.day_share(day_seconds)) * NIGHT)) if world.blocks.dimension == CairnWorld.OVERWORLD else NIGHT
	world.live(delta, camera.position, player + Vector3.UP * 0.9, -camera.basis.z)
	for place: Vector3 in world.blocks.take_landings(): fight.follow_pearl(place)
	ears.live(delta)

func _show_hands(delta: float) -> void:
	if scope_slot >= 0 and bag.slots[scope_slot].x != SPYGLASS: scope_slot = -1
	var angle := 10.0 if scope_slot >= 0 else VIEW_DEGREES * (1 - FOCUS * fight.focus())
	if not is_equal_approx(camera.fov, angle):
		camera.fov = angle
		for each: Hand in [hand, other_hand]: each.suit(tan(deg_to_rad(camera.fov / 2)) / tan(deg_to_rad(VIEW_DEGREES / 2)))
	if scope_slot >= 0:
		hand.hide()
		other_hand.hide()
		return
	var mine := fight.at == slot
	hand.visible = not rest.is_down() and not (fight.drawn >= 0 and not mine)
	other_hand.visible = not rest.is_down() and not (fight.drawn >= 0 and mine)
	hand.show_item(in_hand(), eye_light, delta, survival.meal_share() if survival.meal_at == slot else -1.0, fight.share() if fight.shows else 1.0, fight.drawn if mine else -1.0, fight.raised >= 0 and mine)
	other_hand.show_item(bag.slots[Bag.OTHER].x, eye_light, delta, survival.meal_share() if survival.meal_at != slot else -1.0, 1.0, -1.0 if mine else fight.drawn, fight.raised >= 0 and not mine)

# Every world the player has been to is as dangerous as this.
func set_difficulty(value: int) -> void:
	difficulty = clampi(value, 0, Hud.DIFFICULTIES.size() - 1)
	survival.life.difficulty = difficulty
	for blocks: CairnWorld in visited: if blocks != null: blocks.difficulty = difficulty

func _finish_loading(delta: float) -> void:
	loading_seconds += delta
	if first_full_frame < 0:
		var reach := _reach()
		if not _has_settled():
			# On a very slow computer, start with even less.
			reach = START_VIEW_M if loading_seconds < 20.0 else LOADING_VIEW_M
			if _reach() <= reach or not _is_drawn(reach): return
			catching_up = true
		_see(reach)
		first_full_frame = Engine.get_process_frames()
	# Draw everything a few times behind the loading screen before it shows.
	if Engine.get_process_frames() < first_full_frame + 4: return
	if coming_back != Return.NOT and not _find_footing(): return
	if portals.is_under_way() and not portals.arrive(): return
	samples.hide()
	weather.bolt.hide()
	weather.visible = false # Finished warming the shader. The first live tick chooses the local effect.
	if sample_screen != null: sample_screen.queue_free()
	sample_screen = null
	hud.loading = false
	_step_out_of_blocks()
	if arriving: _face_the_open()
	arriving = false
	sight = null
	if floating and not flying and not _has_ground(Vector3.ZERO) and _liquid_at(player) == 0:
		flying = true
		notice("Flying. Press Space twice to stop", 4)
	floating = false
	_change_air(INF)
	probe.set_loading(catching_up)
	if survival.is_dead() and bag.is_empty(): _show_death()
	hud.refresh()

# The player may have built something where a journey ends.
func _step_out_of_blocks() -> void:
	var is_full := func(height: float) -> bool: return World.BLOCKS[world.block_at(Vector3i((player + Vector3.UP * height).floor()))].full
	while is_full.call(0.1) or is_full.call(1.1): player.y = floorf(player.y) + 1.05
	_sync_pose()

# After a journey the player looks where the view is widest, and not at a wall. If
# the way they look already is as good as any, they keep looking there.
func _face_the_open() -> void:
	if sight != null:
		var way: Vector3 = Vector3(sight) + Vector3.ONE * 0.5 - camera.position
		var away := Vector2(way.x, way.z).length()
		if away > 4:
			camera.rotation = Vector3(clampf(atan2(way.y, away), -0.4, 0.5), atan2(-way.x, -way.z), 0)
			return
	var widest := -INF
	var yaw := camera.rotation.y
	for turn: int in range(16):
		var way := Vector3.FORWARD.rotated(Vector3.UP, yaw + turn * PI / 8)
		var open := 0.0
		for rise: float in [-0.1, 0.0, 0.15]:
			var hit := world.find_wall(camera.position, (way + Vector3.UP * rise).normalized() * 64)
			open += 64.0 if hit.is_empty() else 64.0 * hit[3]
		if open > widest + 1:
			widest = open
			camera.rotation = Vector3(-0.1, wrapf(yaw + turn * PI / 8, -PI, PI), 0)

func _is_drawn(reach: float) -> bool:
	return world.terrain.is_area_meshed(AABB(player - Vector3.ONE * reach, Vector3.ONE * reach * 2).intersection(world.bounds))

func _move(delta: float) -> void:
	if rest.is_down(): return _sync_pose()
	if survival.is_dead(): eye_m = move_toward(eye_m, DEAD_EYE_M, 2 * delta)
	else: eye_m = move_toward(eye_m, SNEAK_EYE_M if sneaking and not flying else EYE_M, 3 * delta)
	var liquid := _liquid_at(player + Vector3.UP * FLOAT_M)
	in_water = liquid != 0
	runs = sprinting and not sneaking and survival.can_run()
	var step := Vector3(wish.x, 0, wish.y).normalized().rotated(Vector3.UP, camera.rotation.y) * speed * survival.pace() * fight.will() * delta
	if runs: step *= SPRINT_SPEED / WALK_SPEED
	var push := Vector3(fight.pushed.x, 0, fight.pushed.y) * delta
	if flying:
		step *= FLY_SPEED / (SPRINT_SPEED if runs else WALK_SPEED)
		vertical = FLY_CLIMB_SPEED * (float(jumping) - float(sneaking))
	elif in_water:
		var lava: bool = World.BLOCKS[liquid].lava
		step *= LAVA_SHARE if lava else SWIM_SHARE
		var swim := (LAVA_SPEED if lava else RISE_SPEED) if jumping else -(LAVA_SPEED if lava else DIVE_SPEED if sneaking else SINK_SPEED)
		vertical = move_toward(vertical, swim, 40.0 * delta if vertical < swim else 14.0 * delta)
	elif survival.touches(CairnLife.CLIMBS):
		if sneaking: step *= SNEAK_SHARE
		step = step.limit_length(HOLD_SPEED * delta)
		vertical = CLIMB_SPEED if jumping or pushing else 0.0 if sneaking else maxf(vertical - GRAVITY * delta, -HOLD_SPEED)
	else:
		var hold := IN_WEB if survival.touches(CairnLife.IN_WEB) else IN_POWDER if survival.touches(CairnLife.SINKS_IN_POWDER) else IN_BUSH if survival.touches(CairnLife.IN_BUSH) else Vector3(1, 40, JUMP_SPEED)
		step *= hold.x
		if sneaking:
			step *= SNEAK_SHARE
			# Nobody can push them over an edge either, only throw them.
			if grounded and not jumping and vertical <= 0:
				step = _stay_on_ledge(step + push)
				push = Vector3.ZERO
		if jumping and grounded:
			vertical = hold.z
			if survival.on: survival.life.jump(runs)
		if survival.on and survival.life.is_lifted():
			vertical = lerpf(LIFT_SPEED, vertical, exp(-LIFT_PULL * delta))
			survival.fallen = 0
		else: vertical = maxf(vertical - GRAVITY * delta, -hold.y)
	step.y = vertical * delta
	step += push
	if not flying: step += _drift() * delta
	var body := AABB(player + BODY.position, BODY.size)
	if not world.is_loaded(body.merge(AABB(body.position + step, BODY.size)).grow(0.1)):
		# Wait rather than step into terrain that is not there yet.
		vertical = 0
		blocked_moves += 1
		notice("Waiting for terrain" if world.bounds.grow(-2).has_point(player) else "That is the edge of the world")
		return
	var actual := world.blocks.move_body(world.terrain, player, step, grounded)
	player += actual
	eye_lag = move_toward(eye_lag, 0, maxf(eye_lag * LAG.x, LAG.y) * delta)
	if actual.y > maxf(step.y, 0) + 0.001: eye_lag += actual.y
	motion = actual / delta
	grounded = step.y < 0 and actual.y > step.y + 0.0001
	if absf(actual.y - step.y) > 0.0001: vertical = 0
	if grounded: flying = false
	survival.follow(actual, delta)
	survival.tire(actual, runs)
	if not lies_dead: ears.follow(actual, delta)
	pushing = Vector2(actual.x - step.x, actual.z - step.z).length() > 0.0001
	if pushing and not flying:
		if in_water and (jumping or head_under == 0): vertical = CLIMB_OUT_SPEED
		# Nobody can climb up through powder snow, only out of it.
		elif jumping and survival.touches(CairnLife.SINKS_IN_POWDER) and world.block_at(Vector3i(player.floor()) + Vector3i.UP) != Survival.POWDER: vertical = CLIMB_SPEED
	if player.y < world.bounds.position.y - 40 and not survival.on: _return_from_the_void()
	_sync_pose()

# Running water takes the player along, also where it is shallow.
func _drift() -> Vector3:
	var liquid := _liquid_at(player + Vector3.UP * 0.05)
	if liquid == 0: return Vector3.ZERO
	return world.blocks.get_current(world.terrain, Vector3i(player.floor())) * (WATER_DRIFT if World.BLOCKS[liquid].water else LAVA_DRIFT)

func _return_from_the_void() -> void:
	notice("You fell out of the world")
	travel(world.blocks.dimension)

# Sneaking leans out over an edge but never steps off it. The two directions are
# tried one at a time, so the player can still slide along the edge.
func _stay_on_ledge(motion: Vector3) -> Vector3:
	if not _has_ground(Vector3(motion.x, 0, 0)): motion.x = 0
	if not _has_ground(Vector3(0, 0, motion.z)): motion.z = 0
	return motion if _has_ground(motion) else Vector3.ZERO

func _has_ground(step: Vector3) -> bool:
	return world.blocks.move_body(world.terrain, player + step, Vector3.DOWN * LEDGE_M, false).y > 0.01 - LEDGE_M

# The block under the crosshair, or null if there is none within reach.
func aim() -> Aim:
	var origin := camera.position
	var direction := -camera.basis.z.normalized()
	# Check the whole line first, so that missing terrain cannot pass for air.
	var end := origin + direction * REACH
	var low := origin.min(end).floor()
	var area := AABB(low, origin.max(end).floor() + Vector3.ONE - low).intersection(world.bounds)
	if not area.has_volume() or not world.is_loaded(area) or not world.terrain.is_area_meshed(area):
		return null
	return Aim.from(world.blocks.look(world.terrain, origin, direction * REACH), REACH)

func _stop_mining() -> void:
	mining = false
	mine_asked = false
	mined = 0
	pause_seconds = 0
	cracks.hide()

# Mining goes on from block to block for as long as the button is held. How long a block
# takes depends on what is in the hand. In the air and with the head under water it takes
# five times as long each.
func _mine(delta: float) -> void:
	pause_seconds = maxf(pause_seconds - delta, 0)
	var again := mine_asked and target != null and mining_cell == target.position
	mine_asked = false
	if not (mining or again) or target == null or target_block == 0 or pause_seconds > 0:
		mined = 0
		cracks.hide()
		return
	if mining_cell != target.position or mining_with != in_hand():
		mining_cell = target.position
		mining_with = in_hand()
		mined = 0
		ears.stroke = 0
		cracks.hide()
	hand.strike()
	var slower := (1 if grounded or flying else 5) * (5 if head_under != 0 and World.BLOCKS[head_under].water else 1)
	var seconds := CairnItems.seconds_to_mine(target_block, mining_with, slower)
	if seconds < 0: return # Nothing gets through bedrock.
	mined = mined + delta / seconds if seconds > 0 else 1.0
	chip_seconds += delta
	if chip_seconds >= CHIP_SECONDS and mined < 1:
		chip_seconds = 0
		world.blocks.chip(world.terrain, mining_cell, target_block, target.previous_position - mining_cell)
	_show_cracks()
	if mined < 1: return ears.dig(mining_cell, target_block, delta)
	var result := world.mine(mining_cell, target_block, mining_with)
	if result == CairnWorld.EDIT_BUSY: # The worker is reading this spot. Try again next tick.
		mine_asked = true
		return
	mined = 0
	cracks.hide()
	pause_seconds = NEXT_BLOCK_SECONDS if seconds > 0 else CHIP_SECONDS
	if result == CairnWorld.EDIT_DONE:
		ears.block(mining_cell, target_block)
		if survival.on: survival.life.mine()
		wear_out(slot, CairnItems.wear_from(target_block, mining_with))
		fight.tire()
		marker.hide()
		target = null
	else:
		notice(World.explain(result))

# They spread in ten steps, over the block's own faces.
func _show_cracks() -> void:
	var stage := mini(int(mined * Art.STAGES), Art.STAGES) - 1
	cracks.visible = stage >= 0
	if stage < 0: return
	if cracked != [target_block, mining_cell]:
		cracked = [target_block, mining_cell]
		cracks.mesh = world.blocks.make_shape(world.terrain, mining_cell)
		cracks.position = Vector3(mining_cell)
	art.cracks.set_shader_parameter("stage", float(stage))

func _hold_placing(down: bool) -> void:
	if not down: scope_slot = -1
	placing = down
	if down:
		_stop_mining()
		place_asked = true
		place_count = 0
		place_refusal = ""
	elif place_count == 0 and not place_refusal.is_empty(): notice(place_refusal)

# Like mining, placing goes on for as long as the button is held. A spot that is
# refused is tried again on every tick, so a block goes down as soon as it can:
# at the edge while backing out over a drop, or underfoot at the top of a jump.
# Only a press that placed nothing at all says why, once the button is let go.
func _place() -> void:
	place_refusal = ""
	if place_count == 0 and place_asked and _open_target():
		placing = false
		place_asked = false
		return
	if _pick_berries(): return
	# The other hand has its turn when the first one has nothing to do. A block that does not
	# fit yet still is something to do.
	var outcome := _use(slot)
	if outcome == NOTHING and (CairnItems.becomes(in_hand()) == 0 or target == null): outcome = _use(Bag.OTHER)
	if outcome == AGAIN: return
	place_asked = false
	if not placing and place_count == 0 and not place_refusal.is_empty(): notice(place_refusal)

# What the player can do with the stack in one of their hands. AGAIN means that it has to be
# tried once more on the next tick.
enum { NOTHING, DONE, AGAIN }
func _use(at: int) -> int:
	var item := bag.slots[at].x
	if item == 0: return NOTHING
	if item == Fight.BOW and bag.find(Fight.ARROW) < 0:
		place_refusal = "You have no arrows"
		return NOTHING
	if place_asked:
		if item == SPYGLASS:
			if placing: scope_slot = at
			placing = false
			return DONE
		if Boats.carries(item):
			boats.launch(self, at)
			placing = false
			return DONE
		if fight.use_on(at):
			placing = false
			return DONE
		if item == BUCKET or item in FULL_BUCKETS: return DONE if _use_bucket(at) else AGAIN
		if item == Portals.LIGHTER or item == Portals.FIRE_CHARGE: return DONE if portals.strike(at) else NOTHING
		if item == Portals.EYE: return DONE if portals.use_eye(at) else NOTHING
		if fields.use(at): return DONE
		if fight.use(at): return DONE
	elif item in Fight.THROWS: return DONE if fight.use(at) else NOTHING
	var block := CairnItems.becomes(item)
	if block != 0:
		# Grass and the like give way, but not to more of the same.
		var cell := Vector3i.ZERO
		var against := Vector3i.DOWN
		var point := Vector3.INF
		if target != null:
			# A slab also gives way, to the other half of its cell.
			var gives_way: bool = World.BLOCKS[target_block].loose and World.BLOCKS[target_block].item != item or CairnWorld.takes_in(target_block, block, target.previous_position - target.position, target.point.y - target.position.y)
			cell = target.position if gives_way else target.previous_position
			against = target.position - target.previous_position
			point = target.point
		var form := world.form_for(cell, block, against, _side_to_me(), point)
		if target == null: place_refusal = "Aim at a nearby block"
		elif cell != target.position and (cell - target.position).length_squared() != 1: place_refusal = "Aim at the side of a block"
		elif not world.has_support(cell, form): place_refusal = "That only grows on soil" if block == World.BUSH or World.BLOCKS[block].sapling else "That only grows on soul sand" if block == World.WART else "That only grows on tilled soil" if World.BLOCKS[block].crop > 0 else "That needs a block %s it" % ("beside" if World.BLOCKS[block].clings_to >= 0 else "above" if World.BLOCKS[block].hangs else "below")
		elif World.is_half(form) and not World.BLOCKS[world.block_at(World.place_of_half(cell, form))].loose: place_refusal = "A %s needs room for two blocks" % ("bed" if World.is_bed(form) else "door")
		else: place_refusal = _who_is_in_the_way(cell, form)
		if place_refusal.is_empty():
			var result := world.place(cell, block, against, _side_to_me(), sneaking, point)
			if result == CairnWorld.EDIT_BUSY: return AGAIN
			place_refusal = World.explain(result)
			if result == CairnWorld.EDIT_DONE:
				ears.block(cell, block)
				place_count += 1
				place_pause = NEXT_PLACE_SECONDS
				bag.use(at)
				strike_with(at)
				return DONE
	# What cannot be planted here can still be eaten.
	if Items.about(item).get("eaten_in", 0) > 0 and place_count == 0:
		if survival.begin_meal(at):
			place_refusal = ""
			return DONE
		if place_refusal.is_empty(): place_refusal = "You are not hungry" if survival.on else "Nobody gets hungry in creative mode"
	return NOTHING

# Nobody gets walled in by something solid. Empty if there is room.
func _who_is_in_the_way(cell: Vector3i, form: int) -> String:
	var cells: Array[Vector3i] = [cell]
	if World.is_half(form): cells.append(World.place_of_half(cell, form))
	for each: Vector3i in cells:
		if boats.in_way(world.blocks.dimension, each): return "A boat is in the way"
		var who := world.blocks.who_is_in_the_way(world.terrain, each, form, AABB(player + BODY.position, BODY.size))
		if who > 0: return "You are standing there" if who == 1 else "Somebody is standing there"
	return ""

func strike_with(at: int) -> void:
	(other_hand if at == Bag.OTHER else hand).strike()

# The side of a block that faces the player, counted as in World.SIDES.
func _side_to_me() -> int:
	var look := -camera.basis.z
	if absf(look.x) > absf(look.z): return 0 if look.x > 0 else 1
	return 2 if look.z > 0 else 3

# Opens what the player aims at, unless they sneak with something in their hands.
func _open_target() -> bool:
	if not sneaking and boats.interact(self, false): return true
	if not sneaking and fight.has_prey() and world.blocks.get_creature(fight.ahead).has("trade"):
		open_screen(BagScreen.Kind.TRADE, [fight.ahead])
		return true
	if target == null or (sneaking and (in_hand() != 0 or bag.slots[Bag.OTHER].y > 0)): return false
	if target_block == World.TABLE: open_screen(BagScreen.Kind.TABLE)
	elif World.is_vault(target_block):
		if World.BLOCKS[world.block_at(target.position + Vector3i.UP)].full: notice("Something lies on the lid")
		else:
			vault.cell = target.position
			open_screen(BagScreen.Kind.CHEST, [vault])
	elif World.is_store(target_block):
		var opened := world.open_stores(target.position)
		if opened.is_empty(): notice("Something lies on the lid")
		else: open_screen(BagScreen.Kind.FURNACE if World.is_furnace(target_block) else BagScreen.Kind.CHEST, opened)
	elif World.is_bed(target_block): rest.use(target.position, target_block)
	elif World.BLOCKS[target_block].by_hand:
		if not world.blocks.open_by_hand(world.terrain, target.position, _side_to_me()): return false
		ears.swing(target.position, target_block)
	else: return false
	hand.strike()
	return true

# Takes the berries of a bush or a vine, unless the player sneaks with something in their
# hand. False if there are none.
func _pick_berries() -> bool:
	if target == null or not target_block in [World.RIPE_BUSH, World.RIPE_VINE] or (sneaking and in_hand() != 0): return false
	if world.pick(target.position, target_block) == CairnWorld.EDIT_BUSY: return true # Try again next tick.
	Sounds.play("berries")
	place_asked = false
	place_count += 1
	place_pause = NEXT_PLACE_SECONDS
	hand.strike()
	return true

# An empty bucket takes up powder snow or a source of water or lava, and a full one is
# emptied where a block would go. False if it has to be tried again.
func _use_bucket(at: int) -> bool:
	var kind := FULL_BUCKETS.find(bag.slots[at].x) # Water, lava or powder snow, and below 0 nothing.
	var cell := Vector3i.MIN
	if kind < 0:
		cell = _liquid_ahead()
		if cell == Vector3i.MIN and target != null and target_block == Survival.POWDER: cell = target.position
	elif target != null: cell = target.position if World.BLOCKS[target_block].loose else target.previous_position
	if cell == Vector3i.MIN: return true
	var before := world.block_at(cell)
	var after := World.AIR
	if kind == 2: after = Survival.POWDER
	elif kind >= 0:
		var covered: Dictionary = World.BLOCKS[world.block_at(cell + Vector3i.UP)]
		after = (World.WATER if kind == 0 else LAVA) + (0 if (covered.water if kind == 0 else covered.lava) else 1)
	if kind == 0 and world.blocks.dimension == CairnWorld.NETHER:
		notice("The water turns to steam")
		Sounds.play("fizz")
	elif after != before:
		var result := world.blocks.try_edit(world.terrain, cell, before, after)
		if result == CairnWorld.EDIT_BUSY: return false
		if result != CairnWorld.EDIT_DONE: return true
		if kind >= 0: world.blocks.harvest(cell, before, World.AIR)
		if after == Survival.POWDER or before == Survival.POWDER: ears.block(cell, Survival.POWDER)
		else: Sounds.play("bucket_%s%s" % ["empty" if kind >= 0 else "fill", "_lava" if kind == 1 or World.BLOCKS[before].lava and kind < 0 else ""])
	turn_into(BUCKET if kind >= 0 else FULL_BUCKETS[0 if World.BLOCKS[before].water else 1 if World.BLOCKS[before].lava else 2], at)
	strike_with(at)
	return true

# One of what is in a hand becomes something else, such as a full bucket or an empty bowl.
func turn_into(item: int, at: int) -> void:
	var other := Vector3i(item, 1, 0)
	bag.use(at)
	if bag.slots[at].y == 0: bag.slots[at] = other
	elif bag.add(other).y > 0: throw_away(other)

# The first source of a liquid that the player looks at, before any block. Vector3i.MIN if there is none.
func _liquid_ahead() -> Vector3i:
	var way := -camera.basis.z * 0.02
	for step: int in range(int(REACH / 0.02)):
		var cell := Vector3i((camera.position + way * step).floor())
		if target != null and cell == target.position: break
		if world.is_loaded(AABB(Vector3(cell), Vector3.ONE)) and World.BLOCKS[world.block_at(cell)].source: return cell
	return Vector3i.MIN

# ---- Dying and coming back ------------------------------------------------

# Everything that the player carried falls out where they died, and the file gets both in one
# step. After that the world goes on without them.
func _die() -> void:
	boats.leave()
	close_screen()
	stop()
	fight.forget()
	flying = false
	survival.meal = 0
	var all := bag.take_all()
	for stack: Vector3i in all:
		var way := randf() * TAU
		var fast := randf() * 0.5
		world.blocks.drop(stack.x, stack.y, stack.z, camera.position + Vector3.DOWN * 0.3, Vector3(-sin(way) * fast, 0.2, cos(way) * fast), 40)
	death = [world.blocks.dimension, floori(player.x), floori(player.y), floori(player.z),
			all.reduce(func(sum: int, stack: Vector3i) -> int: return sum + stack.y, 0), survival.life.get_harm()]
	dead_seconds = 0
	hud.message = ""
	unsaved_seconds = INF
	_show_death()

func _show_death() -> void:
	lies_dead = true
	target = null
	target_block = 0
	marker.hide()
	hand.hide()
	other_hand.hide()
	hud.show_death(true)
	if not scripted: Input.mouse_mode = Input.MOUSE_MODE_VISIBLE

func _lie(delta: float) -> void:
	dead_seconds += delta
	if player.y > world.bounds.position.y - 100: _move(delta)
	camera.rotation.z = DEAD_TILT * smoothstep(0, 1, dead_seconds)
	_change_air(delta)
	_live(delta)
	world.blocks.take_attacks() # Nothing hurts any more.
	day_seconds += delta
	hud.refresh()

# Whoever died comes back beside their bed, or where this world began, as on the first day.
func come_back() -> void:
	if closing or not lies_dead: return
	lies_dead = false
	survival.renew()
	eye_m = EYE_M
	camera.rotation.z = 0
	hud.show_death(false)
	go_home(Return.FROM_DEATH)
	if not scripted: Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func go_home(from: Return) -> void:
	coming_back = from
	if rest.home.is_empty(): travel(CairnWorld.OVERWORLD)
	else:
		_enter(CairnWorld.OVERWORLD)
		player = World.standing_on(Vector3i(rest.home[0], rest.home[1], rest.home[2]))
		_start_loading()

# The bed may be gone, and the starting place may have been dug up or built over in the
# meantime. False if the player has to go somewhere else.
func _find_footing() -> bool:
	if not rest.home.is_empty():
		var beside: Variant = rest.find_footing()
		if beside == null:
			rest.home = []
			travel(CairnWorld.OVERWORLD)
			notice("Your bed is gone, or there is no room beside it", 8)
			return false
		player = beside
	else:
		var place: Variant = world.find_footing(Vector3i(player.floor()), EYE_M)
		if place != null: player = World.standing_on(place)
	if coming_back == Return.FROM_DEATH and not describe_loss().is_empty(): notice(describe_loss(), 12)
	coming_back = Return.NOT
	_sync_pose()
	return true

# Where the things are that fell out when the player died.
func describe_loss() -> String:
	if int(death[4]) == 0: return ""
	if int(death[5]) == CairnLife.THE_VOID: return "What you carried is gone for good"
	return "What you carried lies at %d %d %d%s" % [death[1], death[2], death[3], ["", " in the Nether", " in the End"][int(death[0])]]

# In a creative world the player can try how it is to survive, and go back again.
func _change_mode() -> void:
	if not creative: return
	survival.on = not survival.on
	survival.calm()
	if survival.on: flying = false

func notice(text: String, seconds: float = 1.4) -> void:
	hud.message = text
	message_seconds = seconds
