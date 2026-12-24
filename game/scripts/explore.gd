extends Node3D

# The playable session: input, movement, camera and what the player is aiming at.
signal leave
const Art = preload("res://scripts/explore_art.gd")
const Hud = preload("res://scripts/explore_hud.gd")
const World = preload("res://scripts/explore_world.gd")
const Settings = preload("res://scripts/settings.gd")
const Heavens = preload("res://scripts/sky.gd")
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
const NEXT_BLOCK_SECONDS := 0.25 # The pause between blocks while the mining button stays down.
const NEXT_PLACE_SECONDS := 0.2 # The same for placing.
const JUMP_SPEED := 6.9
const GRAVITY := 18.0
const SWIM_SHARE := 0.5 # Of the walking speed.
const RISE_SPEED := 2.6 # Swimming up, and the speeds of sinking and of diving.
const SINK_SPEED := 1.4
const DIVE_SPEED := 3.2
const CLIMB_OUT_SPEED := 5.2 # Enough to get from the water onto a bank one block high.
const FLOAT_M := 0.4 # Water this high above the feet carries the player.
const WATER_DRIFT := 1.4 # How fast running water takes the player along, and lava.
const LAVA_DRIFT := 0.35
const SLOTS := 9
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
const FIRST_TORCHES := 64 # For everybody, as long as the player cannot make any.
const DAYLIGHT := 4 # With less sunlight than this around the eyes, distant dark places are black.
const LIGHT_SECONDS := 0.1 # How often the light around the eyes is looked at.

const SAVE_SECONDS := 1.0 # A changed block is in the file after about this long,
const REST_SECONDS := 15.0 # and a player who only walks around after this.

var save: CairnSave # Where this world is kept. Without one nothing outlasts the session.
var title := "" # What the player calls it.
var unsaved_seconds := 0.0
var art := Art.new()
var carried: Array[int] = []
var slots: Array[int] = [] # The kinds of block under the number keys. Zero is an empty hand.
var world: World
var visited: Array[CairnWorld] = [null, null, null] # Those the player has been to since the start.
# Where liquids were still running in the others. Null if the file does not say.
var running: Array = [[], [], []]
var probe := CairnProbe.new()
var player: Vector3
var eye_m := EYE_M
var vertical := 0.0
var grounded := false
var blocked_moves := 0
var camera := Camera3D.new()
var env := Environment.new()
var view_m := 0.0 # How far the player sees now. Follows the setting once that terrain is loaded.
var requested_frame := 0
var change_seconds := 0.0 # Until a moved slider takes effect.
var catching_up := false # A new render distance is still loading.
var arriving := false # From a journey or for the first time, with the best way to look still to be found.
var floating := false # Someone who arrives in the air stays there.
var first_full_frame := -1
var marker := Art.outline()
var samples := Node3D.new()
var hud := Hud.new()
var slot := 0
var closing := false
var mover := VoxelBoxMover.new()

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
var placing := false

var in_water := false
var head_under := 0 # The liquid the player looks out of: water, lava or none.
var air := Color.BLACK # The colour of the distance here,
var air_m := Vector2.ZERO # from where on it hides things and from where on it hides everything.
var gloom := 0.0 # From 0 near daylight to 1 where none of it gets.
var eye_light := Vector2i(15, 0) # Sunlight at noon and lamplight where the player's eyes are.
var light_age := INF
var target: VoxelRaycastResult
var target_block := 0
var mining_cell := Vector3i.ZERO
var mined_seconds := 0.0
var pause_seconds := 0.0
var place_pause := 0.0
var place_asked := false # A click that has not been answered yet.
var place_count := 0 # Blocks placed since the button went down.
var place_refusal := ""
var message_seconds := 0.0
var loading_seconds := 0.0
var day_seconds := 0.0 # Since the first morning of this world.
var has_torches := false # The player was given the first ones.
var sky := Heavens.new()

func _ready() -> void:
	carried.resize(World.BLOCKS.size())
	slots.resize(SLOTS)
	mover.set_collision_mask(CairnMesher.TOUCH_WALK)
	var surroundings := WorldEnvironment.new()
	env.background_mode = Environment.BG_COLOR
	surroundings.environment = env
	add_child(surroundings)
	add_child(sky)
	camera.rotation = Vector3(-0.1, 0, 0)
	var flew := false
	var before: Variant = JSON.parse_string(save.get_state()) if save != null and not save.get_state().is_empty() else null
	if before is Dictionary:
		_return_to(before)
		flew = flying
	else:
		_enter(CairnWorld.OVERWORLD)
		player = world.spawn_point()
		arriving = true
		_give_torches()
	_start_loading()
	flying = flew
	camera.current = true
	add_child(camera)
	add_child(marker)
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
		if not travel(dimension, biome): _notice("There is none in this world"))
	hud.hour_requested.connect(func(hour: float) -> void: day_seconds = Heavens.next(day_seconds, hour))
	_pause(false)
	# Draw the outline and a bit of every material behind the loading screen. Otherwise
	# the game would stutter when the player first sees water, a plant or the outline,
	# while its shader compiles.
	marker.position = camera.position - camera.basis.z * 3.0
	marker.show()
	for material: Material in art.materials:
		var sample := MeshInstance3D.new()
		sample.mesh = QuadMesh.new()
		sample.material_override = material
		sample.position = Vector3(0, 0, -3)
		samples.add_child(sample)
	camera.add_child(samples)

func _enter(dimension: CairnWorld.Dimension) -> void:
	if world != null:
		if world.blocks.dimension == dimension: return
		world.settle()
		world.queue_free()
	world = World.new(_blocks_of(dimension), carried, art.materials)
	add_child(world)

# The blocks of one of the three worlds, which begins to exist when it is first needed.
func _blocks_of(dimension: CairnWorld.Dimension) -> CairnWorld:
	if visited[dimension] == null:
		visited[dimension] = World.make(dimension, save)
		if running[dimension] == null: visited[dimension].wake_everything()
		else: visited[dimension].set_running(PackedInt32Array(running[dimension]))
	return visited[dimension]

func _start_loading() -> void:
	probe.set_loading(true)
	vertical = 0
	flying = false
	grounded = false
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
	var blocks := _blocks_of(dimension)
	var place: Variant = blocks.find_spawn() if biome < 0 else blocks.find_biome(biome, from)
	if place == null: return false
	_enter(dimension)
	player = World.standing_on(place)
	arriving = dimension != CairnWorld.THE_END or Vector2(player.x, player.z).length() > 150
	if not arriving: camera.rotation = Vector3(0, atan2(player.x, player.z), 0) # Towards the pillars.
	_start_loading()
	return true

# Goes to a point of this world, as Java Edition's /tp does. The text gives X, Y and Z, or
# only X and Z for the ground there. A "~" counts from where the player is. Returns what is
# wrong with it, or nothing. In a survival world this will not be there.
func teleport(text: String) -> String:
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
			_notice("There is rock at that height. This is the first free place above.", 6)
	var flew := flying
	player = to
	arriving = false
	_start_loading()
	floating = flew or parts.size() == 3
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
		color = air.lerp(dawn, dawn.a * towards * towards)
	air_m = Vector2(view_m * here.clear, view_m)
	if head_under != 0:
		var water: bool = World.BLOCKS[head_under].water
		color = Color("1d3f78") * brightness_here() if water else Color("a83a08")
		air_m = Vector2(0, minf(view_m, 40.0 if water else 3.0))
	env.background_color = color
	camera.far = air_m.y
	sky.visible = outside and head_under == 0
	if sky.visible: sky.show_time(day_seconds, gloom, air_m.y)
	var cave_m := minf(view_m, CAVE_VIEW_M)
	art.set_air(color, air_m, gloom if head_under == 0 else 0.0, Heavens.CAVE_AIR, Vector2(cave_m * 0.4, cave_m))
	art.set_light(Heavens.light_at(day_seconds) if outside else Vector3.ZERO, here.twilight, Settings.brightness / 100.0)

# How bright a grey wall in front of the player would be, roughly.
func brightness_here() -> float:
	var day := Heavens.brightness_at(day_seconds) if world.blocks.dimension == CairnWorld.OVERWORLD else 0.0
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

# Until the player can make torches everybody has some. Coal ore gives more.
func _give_torches() -> void:
	carried[World.TORCH] += FIRST_TORCHES
	if not World.TORCH in slots and slots[SLOTS - 1] == 0: slots[SLOTS - 1] = World.TORCH
	has_torches = true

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
	camera.position = player + Vector3.UP * eye_m
	world.viewer.position = player
	var liquid := _liquid_at(camera.position)
	if liquid == head_under: return
	head_under = liquid
	_tint_view()

# The water or lava at a point, or 0. The topmost water does not fill its cell.
func _liquid_at(point: Vector3) -> int:
	var cell := Vector3i(point.floor())
	if hud.loading or not world.is_loaded(AABB(Vector3(cell), Vector3.ONE)): return 0
	var block := world.block_at(cell)
	if World.BLOCKS[block].level == 0: return 0
	var above: Dictionary = World.BLOCKS[world.block_at(cell + Vector3i.UP)]
	return block if point.y - cell.y < World.BLOCKS[block].level or (above.water if World.BLOCKS[block].water else above.lava) else 0

func _pause(value: bool, show_bag: bool = false) -> void:
	wish = Vector2.ZERO
	jumping = false
	sneaking = false
	sprinting = false
	placing = false
	place_asked = false
	_stop_mining()
	hud.set_paused(value, show_bag)
	if not scripted:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if value else Input.MOUSE_MODE_CAPTURED

func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and is_node_ready() and not closing and not scripted:
		_pause(true)

func _leave() -> void:
	if closing: return
	closing = true
	_pause(true)
	if save != null:
		world.settle()
		hud.show_saving()
		while not save.is_finished() and not save.write(_describe_player()): await get_tree().process_frame
		save.finish()
		while not save.is_finished(): await get_tree().process_frame
	leave.emit()

# ---- Saving ---------------------------------------------------------------

# Everything that is not a block, as a text for the file: the player, the time, what is
# falling, and where liquids still run. Blocks go by their numbers, which never change.
func _describe_player() -> String:
	var bag := {}
	for block: int in range(carried.size()):
		if carried[block] > 0: bag[block] = carried[block]
	for dimension: int in range(3): if visited[dimension] != null: running[dimension] = Array(visited[dimension].get_running())
	return JSON.stringify({"world": world.blocks.dimension, "position": [player.x, player.y, player.z], "view": [camera.rotation.x, camera.rotation.y],
		"flying": flying, "slot": slot, "slots": slots, "carried": bag, "torches": has_torches, "time": day_seconds, "motion": world.blocks.describe_motion(), "running": running}, "", true, true)

# Takes up play where such a text says.
func _return_to(saved: Dictionary) -> void:
	var bag: Dictionary = saved.carried
	for block: String in bag: carried[int(block)] = int(bag[block])
	for i: int in range(SLOTS): slots[i] = int(saved.slots[i])
	slot = int(saved.slot)
	flying = saved.flying
	player = Vector3(saved.position[0], saved.position[1], saved.position[2])
	camera.rotation = Vector3(saved.view[0], saved.view[1], 0)
	day_seconds = saved.get("time", 0.0)
	running = saved.get("running", [null, null, null])
	has_torches = saved.get("torches", false)
	if not has_torches: _give_torches()
	_enter(int(saved.world) as CairnWorld.Dimension)
	world.blocks.resume_motion(saved.get("motion", {}))

# Hands over what is new. The file is written in the background.
func _keep(delta: float) -> void:
	if save == null: return
	unsaved_seconds += delta
	var changed := visited.any(func(blocks: CairnWorld) -> bool: return blocks != null and blocks.count_changes() > 0)
	if unsaved_seconds > (SAVE_SECONDS if changed else REST_SECONDS) and save.write(_describe_player()): unsaved_seconds = 0
	hud.trouble = save.get_error()
	var news := save.take_notice()
	if not news.is_empty(): _notice(news, 6)

func _exit_tree() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE

func _input(event: InputEvent) -> void:
	if closing or scripted: return
	if event is InputEventKey and event.pressed and not event.echo and (event.keycode == KEY_ESCAPE or (event.keycode == KEY_E and not hud.loading and (hud.bag_open or not hud.paused))):
		get_viewport().set_input_as_handled()
		_pause(not hud.paused, event.keycode == KEY_E)
		return
	if hud.paused or hud.loading: return
	if event is InputEventMouseMotion:
		camera.rotation.y -= event.relative.x * 0.002
		camera.rotation.x = clampf(camera.rotation.x - event.relative.y * 0.002, -1.56, 1.56)
	elif event is InputEventKey and event.pressed and not event.echo:
		if event.keycode > KEY_0 and event.keycode <= KEY_0 + SLOTS: slot = event.keycode - KEY_1
		elif event.physical_keycode == KEY_SPACE:
			# As in Java Edition's Creative mode. It helps to look at the land from above.
			if Time.get_ticks_msec() - space_pressed_at < DOUBLE_TAP_MS:
				flying = not flying
				if flying: _notice("Flying. Press Space twice to stop")
				vertical = 0
				space_pressed_at = -DOUBLE_TAP_MS
			else: space_pressed_at = Time.get_ticks_msec()
	elif event is InputEventMouseButton:
		match event.button_index:
			MOUSE_BUTTON_LEFT:
				_stop_mining()
				mining = event.pressed
				placing = placing and not mining
			MOUSE_BUTTON_RIGHT:
				_hold_placing(event.pressed)
			MOUSE_BUTTON_WHEEL_DOWN:
				if event.pressed: slot = (slot + 1) % SLOTS
			MOUSE_BUTTON_WHEEL_UP:
				if event.pressed: slot = (slot + SLOTS - 1) % SLOTS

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
	if not scripted:
		wish = Vector2(float(Input.is_physical_key_pressed(KEY_D)) - float(Input.is_physical_key_pressed(KEY_A)),
				float(Input.is_physical_key_pressed(KEY_S)) - float(Input.is_physical_key_pressed(KEY_W)))
		jumping = Input.is_physical_key_pressed(KEY_SPACE)
		sneaking = Input.is_physical_key_pressed(KEY_SHIFT)
		sprinting = Input.is_physical_key_pressed(KEY_CTRL) and wish.y < 0
	_move(delta)
	_change_air(delta)
	target = aim()
	target_block = 0 if target == null else world.block_at(target.position)
	_mine(delta)
	world.live(delta)
	day_seconds += delta
	place_pause = maxf(place_pause - delta, 0)
	if place_asked or (placing and place_pause == 0): _place()
	message_seconds -= delta
	if message_seconds <= 0: hud.message = ""
	marker.visible = target != null
	if target != null: marker.position = Vector3(target.position)
	hud.queue_redraw()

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
	samples.hide()
	hud.loading = false
	_step_out_of_blocks()
	if arriving: _face_the_open()
	arriving = false
	if floating and not flying and not _has_ground(Vector3.ZERO) and _liquid_at(player) == 0:
		flying = true
		_notice("Flying. Press Space twice to stop", 4)
	floating = false
	_change_air(INF)
	probe.set_loading(catching_up)
	hud.queue_redraw()

# The player may have built something where a journey ends.
func _step_out_of_blocks() -> void:
	var is_full := func(height: float) -> bool: return World.BLOCKS[world.block_at(Vector3i((player + Vector3.UP * height).floor()))].full
	while is_full.call(0.1) or is_full.call(1.1): player.y = floorf(player.y) + 1.05
	_sync_pose()

# After a journey the player looks where the view is widest, and not at a wall. If
# the way they look already is as good as any, they keep looking there.
func _face_the_open() -> void:
	var widest := -INF
	var yaw := camera.rotation.y
	for turn: int in range(16):
		var way := Vector3.FORWARD.rotated(Vector3.UP, yaw + turn * PI / 8)
		var open := 0.0
		for rise: float in [-0.1, 0.0, 0.15]:
			var hit := world.tool.raycast(camera.position, (way + Vector3.UP * rise).normalized(), 64, CairnMesher.TOUCH_WALK)
			open += 64.0 if hit == null else hit.distance
		if open > widest + 1:
			widest = open
			camera.rotation = Vector3(-0.1, wrapf(yaw + turn * PI / 8, -PI, PI), 0)

func _is_drawn(reach: float) -> bool:
	return world.terrain.is_area_meshed(AABB(player - Vector3.ONE * reach, Vector3.ONE * reach * 2).intersection(world.bounds))

func _move(delta: float) -> void:
	eye_m = move_toward(eye_m, SNEAK_EYE_M if sneaking and not flying else EYE_M, 3 * delta)
	in_water = _liquid_at(player + Vector3.UP * FLOAT_M) != 0
	var motion := Vector3(wish.x, 0, wish.y).normalized().rotated(Vector3.UP, camera.rotation.y) * speed * delta
	if sprinting and not sneaking: motion *= SPRINT_SPEED / WALK_SPEED
	if flying:
		motion *= FLY_SPEED / (SPRINT_SPEED if sprinting and not sneaking else WALK_SPEED)
		vertical = FLY_CLIMB_SPEED * (float(jumping) - float(sneaking))
	elif in_water:
		motion *= SWIM_SHARE
		var swim := RISE_SPEED if jumping else (-DIVE_SPEED if sneaking else -SINK_SPEED)
		vertical = move_toward(vertical, swim, 40.0 * delta if vertical < swim else 14.0 * delta)
	else:
		if sneaking:
			motion *= SNEAK_SHARE
			if grounded and not jumping: motion = _stay_on_ledge(motion)
		if jumping and grounded: vertical = JUMP_SPEED
		vertical = maxf(vertical - GRAVITY * delta, -40.0)
	motion.y = vertical * delta
	if not flying: motion += _drift() * delta
	var body := AABB(player + BODY.position, BODY.size)
	if not world.is_loaded(body.merge(AABB(body.position + motion, BODY.size)).grow(0.1)):
		# Wait rather than step into terrain that is not there yet.
		vertical = 0
		blocked_moves += 1
		_notice("Waiting for terrain" if world.bounds.grow(-2).has_point(player) else "That is the edge of the world")
		return
	var actual: Vector3 = mover.get_motion(player, motion, BODY, world.terrain)
	player += actual
	grounded = motion.y < 0 and actual.y > motion.y + 0.0001
	if absf(actual.y - motion.y) > 0.0001: vertical = 0
	if grounded: flying = false
	var bank := Vector2(actual.x - motion.x, actual.z - motion.z).length() > 0.0001
	if in_water and not flying and bank and (jumping or head_under == 0): vertical = CLIMB_OUT_SPEED
	if player.y < world.bounds.position.y - 40: _return_from_the_void()
	_sync_pose()

# Running water takes the player along, also where it is shallow.
func _drift() -> Vector3:
	var liquid := _liquid_at(player + Vector3.UP * 0.05)
	if liquid == 0: return Vector3.ZERO
	return world.blocks.get_current(world.terrain, Vector3i(player.floor())) * (WATER_DRIFT if World.BLOCKS[liquid].water else LAVA_DRIFT)

func _return_from_the_void() -> void:
	_notice("You fell out of the world")
	travel(world.blocks.dimension)

# Sneaking leans out over an edge but never steps off it. The two directions are
# tried one at a time, so the player can still slide along the edge.
func _stay_on_ledge(motion: Vector3) -> Vector3:
	if not _has_ground(Vector3(motion.x, 0, 0)): motion.x = 0
	if not _has_ground(Vector3(0, 0, motion.z)): motion.z = 0
	return motion if _has_ground(motion) else Vector3.ZERO

func _has_ground(step: Vector3) -> bool:
	return mover.get_motion(player + step, Vector3.DOWN * LEDGE_M, BODY, world.terrain).y > 0.01 - LEDGE_M

# The block under the crosshair, or null if there is none within reach.
func aim() -> VoxelRaycastResult:
	var origin := camera.position
	var direction := -camera.basis.z.normalized()
	# Check the whole line first, so that missing terrain cannot pass for air.
	var end := origin + direction * REACH
	var low := origin.min(end).floor()
	var area := AABB(low, origin.max(end).floor() + Vector3.ONE - low).intersection(world.bounds)
	if not area.has_volume() or not world.is_loaded(area) or not world.terrain.is_area_meshed(area):
		return null
	var hit := world.tool.raycast(origin, direction, REACH)
	return hit if hit != null and hit.distance >= 0 and hit.distance <= REACH else null

func _stop_mining() -> void:
	mining = false
	mined_seconds = 0
	pause_seconds = 0
	hud.progress = 0

# Mining goes on from block to block for as long as the button is held.
func _mine(delta: float) -> void:
	pause_seconds = maxf(pause_seconds - delta, 0)
	if not mining or target == null or target_block == 0 or pause_seconds > 0:
		mined_seconds = 0
		hud.progress = 0
		return
	if mining_cell != target.position:
		mining_cell = target.position
		mined_seconds = 0
	mined_seconds += delta
	if World.BLOCKS[target_block].seconds == 0: return # Nothing gets through bedrock.
	hud.progress = minf(1, mined_seconds / World.BLOCKS[target_block].seconds)
	if hud.progress < 1: return
	var result := world.mine(mining_cell, target_block)
	if result == CairnWorld.EDIT_BUSY: return # The worker is reading this spot. Try again next tick.
	mined_seconds = 0
	hud.progress = 0
	pause_seconds = NEXT_BLOCK_SECONDS
	if result == CairnWorld.EDIT_DONE:
		if not World.BLOCKS[target_block].loose:
			_put_in_hand(World.BLOCKS[target_block].yields)
			_notice("+%d %s" % [World.BLOCKS[target_block].yield_count, World.BLOCKS[World.BLOCKS[target_block].yields].name])
		marker.hide()
		target = null
	else:
		_notice(World.explain(result))

func _hold_placing(down: bool) -> void:
	placing = down
	if down:
		_stop_mining()
		place_asked = true
		place_count = 0
		place_refusal = ""
	elif place_count == 0 and not place_refusal.is_empty(): _notice(place_refusal)

# Like mining, placing goes on for as long as the button is held. A spot that is
# refused is tried again on every tick, so a block goes down as soon as it can:
# at the edge while backing out over a drop, or underfoot at the top of a jump.
# Only a press that placed nothing at all says why, once the button is let go.
func _place() -> void:
	place_refusal = ""
	var block := slots[slot]
	var cell := Vector3i.ZERO
	if target != null: cell = target.position if World.BLOCKS[target_block].loose else target.previous_position
	var against := target.position - cell if target != null else Vector3i.DOWN
	if target == null: place_refusal = "Aim at a nearby block"
	elif block == 0: place_refusal = "Your hand is empty. Mine something first"
	elif cell != target.position and (cell - target.position).length_squared() != 1: place_refusal = "Aim at the side of a block"
	elif not world.has_support(cell, world.form_for(cell, block, against)): place_refusal = "That needs a block %s it" % ("beside" if World.BLOCKS[block].clings_to >= 0 else "above" if World.BLOCKS[block].hangs else "below")
	elif World.BLOCKS[block].solid and AABB(player + BODY.position, BODY.size).intersects(AABB(Vector3(cell), Vector3.ONE)): place_refusal = "You are standing there"
	else:
		var result := world.place(cell, block, against)
		if result == CairnWorld.EDIT_BUSY: return
		place_refusal = World.explain(result)
		if result == CairnWorld.EDIT_DONE:
			place_count += 1
			place_pause = NEXT_PLACE_SECONDS
			if carried[block] == 0: slots[slot] = 0
	place_asked = false
	if not placing and place_count == 0 and not place_refusal.is_empty(): _notice(place_refusal)

# A new kind of block goes into the hand if that is empty, or else into the first
# free place. If all are taken it stays in the bag.
func _put_in_hand(block: int) -> void:
	if block in slots: return
	var free := slot if slots[slot] == 0 else slots.find(0)
	if free >= 0: slots[free] = block

func _notice(text: String, seconds: float = 1.4) -> void:
	hud.message = text
	message_seconds = seconds
