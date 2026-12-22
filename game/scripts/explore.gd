extends Node3D

# The playable session: input, movement, camera and what the player is aiming at.
signal leave
const Art = preload("res://scripts/explore_art.gd")
const Hud = preload("res://scripts/explore_hud.gd")
const World = preload("res://scripts/explore_world.gd")
const Settings = preload("res://scripts/settings.gd")
const BODY := AABB(Vector3(-0.3, 0, -0.3), Vector3(0.6, 1.8, 0.6))
const REACH := 4.5
# Java Edition's numbers, so that moving and building feel familiar.
const WALK_SPEED := 4.317
const SNEAK_SHARE := 0.3 # Of the walking speed.
const EYE_M := 1.62
const SNEAK_EYE_M := 1.27
const LEDGE_M := 0.6 # Sneaking does not step off anything higher.
const NEXT_BLOCK_SECONDS := 0.25 # The pause between blocks while the mining button stays down.
const NEXT_PLACE_SECONDS := 0.2 # The same for placing.
const JUMP_SPEED := 6.9
const GRAVITY := 18.0
const MINE_SECONDS: Array[float] = [0.0, 0.75, 0.35, 0.3, 0.6, 0.15]
const CLEAR_SHARE := 0.8 # How much of the render distance is free of fog.
const LOADING_VIEW_M := 32.0 # Little is drawn behind the loading screen, so that loading is quick.

var world := World.new()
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
var first_full_frame := -1
var marker := Art.outline()
var hud := Hud.new()
var selected := World.TURF
var closing := false
var mover := VoxelBoxMover.new()

# What the player wants to do. The keyboard and mouse fill these in, unless a
# test or the performance check is steering.
var scripted := false
var wish := Vector2.ZERO
var speed := WALK_SPEED
var jumping := false
var sneaking := false
var mining := false
var placing := false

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

func _ready() -> void:
	probe.set_loading(true)
	_add_sky()
	add_child(world)
	player = world.spawn_point()
	_request_distance()
	_see(LOADING_VIEW_M)
	camera.rotation = Vector3(-0.1, 0, 0)
	camera.current = true
	add_child(camera)
	add_child(marker)
	_sync_pose()
	var layer := CanvasLayer.new()
	add_child(layer)
	layer.add_child(hud)
	hud.carried = world.carried
	hud.resume.connect(_pause.bind(false))
	hud.exit_requested.connect(_leave)
	hud.distance_changed.connect(func() -> void: change_seconds = 0.25)
	_pause(false)
	# Draw the outline once behind the loading screen. Otherwise the first block the
	# player aims at would stutter while the outline's shader compiles.
	marker.position = camera.position - camera.basis.z * 3.0
	marker.show()

func _add_sky() -> void:
	var sky := WorldEnvironment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("98c4d8")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("e5efff")
	env.ambient_light_energy = 0.65
	env.fog_enabled = true
	env.fog_mode = Environment.FOG_MODE_DEPTH
	env.fog_light_color = env.background_color
	env.fog_density = 1.0
	env.fog_depth_curve = 1.0
	sky.environment = env
	add_child(sky)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-52, -32, 0)
	sun.light_color = Color("ffeaca")
	sun.shadow_enabled = false
	add_child(sun)

# The fog reaches full strength exactly where drawing stops.
func _see(metres: float) -> void:
	view_m = metres
	camera.far = metres
	env.fog_depth_begin = metres * CLEAR_SHARE
	env.fog_depth_end = metres

func _request_distance() -> void:
	world.load_within(Settings.view_m())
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
	_see(minf(view_m, Settings.view_m()))
	probe.set_loading(true)
	catching_up = true

func _catch_up(delta: float) -> void:
	if not _has_settled(): return
	if view_m < Settings.view_m():
		_see(minf(view_m + 80 * delta, Settings.view_m()))
	else:
		catching_up = false
		probe.set_loading(false)

func _sync_pose() -> void:
	camera.position = player + Vector3.UP * eye_m
	world.viewer.position = player

func _pause(value: bool) -> void:
	wish = Vector2.ZERO
	jumping = false
	sneaking = false
	placing = false
	place_asked = false
	_stop_mining()
	hud.set_paused(value)
	if not scripted:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if value else Input.MOUSE_MODE_CAPTURED

func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and is_node_ready() and not closing and not scripted:
		_pause(true)

func _leave() -> void:
	if closing: return
	closing = true
	_pause(true)
	leave.emit()

func _exit_tree() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE

func _input(event: InputEvent) -> void:
	if closing or scripted: return
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_ESCAPE:
		get_viewport().set_input_as_handled()
		_pause(not hud.paused)
		return
	if hud.paused or hud.loading: return
	if event is InputEventMouseMotion:
		camera.rotation.y -= event.relative.x * 0.002
		camera.rotation.x = clampf(camera.rotation.x - event.relative.y * 0.002, -1.56, 1.56)
	elif event is InputEventKey and event.pressed and not event.echo:
		if event.keycode > KEY_0 and event.keycode <= KEY_0 + World.KINDS: selected = event.keycode - KEY_0
	elif event is InputEventMouseButton:
		match event.button_index:
			MOUSE_BUTTON_LEFT:
				_stop_mining()
				mining = event.pressed
				placing = placing and not mining
			MOUSE_BUTTON_RIGHT:
				_hold_placing(event.pressed)
			MOUSE_BUTTON_WHEEL_DOWN:
				if event.pressed: selected = selected % World.KINDS + 1
			MOUSE_BUTTON_WHEEL_UP:
				if event.pressed: selected = (selected + World.KINDS - 2) % World.KINDS + 1

func _physics_process(delta: float) -> void:
	if closing: return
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
	_move(delta)
	target = aim()
	target_block = 0 if target == null else world.tool.get_voxel(target.position)
	_mine(delta)
	place_pause = maxf(place_pause - delta, 0)
	if place_asked or (placing and place_pause == 0): _place()
	message_seconds -= delta
	if message_seconds <= 0: hud.message = ""
	marker.visible = target != null
	if target != null: marker.position = Vector3(target.position)
	hud.target_id = target_block
	hud.selected = selected
	hud.queue_redraw()

func _finish_loading(delta: float) -> void:
	loading_seconds += delta
	if first_full_frame < 0:
		# Normally everything in range is ready. On a very slow computer, start once
		# the ground nearby is, and let the distance catch up during play.
		var reach := Settings.view_m()
		if not _has_settled():
			if loading_seconds < 20.0 or not _is_drawn(LOADING_VIEW_M): return
			reach = LOADING_VIEW_M
			while _is_drawn(reach + Settings.CHUNK_M): reach += Settings.CHUNK_M
			catching_up = true
		_see(minf(reach, Settings.view_m()))
		first_full_frame = Engine.get_process_frames()
	# Draw everything a few times behind the loading screen before it shows.
	if Engine.get_process_frames() < first_full_frame + 4: return
	hud.loading = false
	probe.set_loading(catching_up)
	hud.queue_redraw()

func _is_drawn(reach: float) -> bool:
	return world.terrain.is_area_meshed(AABB(player - Vector3.ONE * reach, Vector3.ONE * reach * 2).intersection(world.bounds))

func _move(delta: float) -> void:
	eye_m = move_toward(eye_m, SNEAK_EYE_M if sneaking else EYE_M, 3 * delta)
	var motion := Vector3(wish.x, 0, wish.y).normalized().rotated(Vector3.UP, camera.rotation.y) * speed * delta
	if sneaking:
		motion *= SNEAK_SHARE
		if grounded and not jumping: motion = _stay_on_ledge(motion)
	if jumping and grounded: vertical = JUMP_SPEED
	vertical = maxf(vertical - GRAVITY * delta, -30.0)
	motion.y = vertical * delta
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
	_sync_pose()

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
	hud.progress = minf(1, mined_seconds / MINE_SECONDS[target_block])
	if hud.progress < 1: return
	var result := world.mine(mining_cell, target_block)
	if result == CairnWorld.EDIT_BUSY: return # The worker is reading this spot. Try again next tick.
	mined_seconds = 0
	hud.progress = 0
	pause_seconds = NEXT_BLOCK_SECONDS
	if result == CairnWorld.EDIT_DONE:
		if world.carried[selected] == 0: selected = target_block
		_notice("+1 " + World.NAMES[target_block])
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
	if target == null: place_refusal = "Aim at a nearby block"
	elif world.carried[selected] == 0: place_refusal = "Mine some %s first" % World.NAMES[selected].to_lower()
	elif (target.previous_position - target.position).length_squared() != 1: place_refusal = "Aim at the side of a block"
	elif AABB(player + BODY.position, BODY.size).intersects(AABB(Vector3(target.previous_position), Vector3.ONE)): place_refusal = "You are standing there"
	else:
		var result := world.place(target.previous_position, selected)
		if result == CairnWorld.EDIT_BUSY: return
		place_refusal = World.explain(result)
		if result == CairnWorld.EDIT_DONE:
			place_count += 1
			place_pause = NEXT_PLACE_SECONDS
	place_asked = false
	if not placing and place_count == 0 and not place_refusal.is_empty(): _notice(place_refusal)

func _notice(text: String) -> void:
	hud.message = text
	message_seconds = 1.4
