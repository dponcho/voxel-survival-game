extends Node3D

# P1 has its own input, camera, world and session. No benchmark or save writers.
signal leave
const Art = preload("res://scripts/explore_art.gd")
const Hud = preload("res://scripts/explore_hud.gd")
const BODY := AABB(Vector3(-0.3, 0, -0.3), Vector3(0.6, 1.8, 0.6))
const WORLD := AABB(Vector3(-4096, -16, -4096), Vector3(8192, 48, 8192))
const REACH := 4.5
const LIMIT := 64 # CairnFixture stores this many distinct coordinates, including restored cells.
const MINE_SECONDS: Array[float] = [0.0, 0.75, 0.35]
const START := Vector3(30.5, 0.05, 10.5)
var player := START
var vertical := 0.0
var grounded := false
var jump := false
var terrain := VoxelTerrain.new()
var generator := CairnFixture.new()
var tool: VoxelTool
var mover := VoxelBoxMover.new()
var camera := Camera3D.new()
var viewer := VoxelViewer.new()
var data_viewer := VoxelViewer.new()
var marker := Art.outline()
var hud := Hud.new()
var edited: Dictionary = {}
var counts: Array[int] = [0, 0, 0]
var selected := 2
var holding := false
var mining_cell := Vector3i.ZERO
var elapsed := 0.0
var message_time := 0.0
var closing := false

func _ready() -> void:
	CairnProbe.new().configure(1, false)
	_build_world()
	_sync_pose()
	var layer := CanvasLayer.new()
	add_child(layer)
	layer.add_child(hud)
	hud.counts = counts
	hud.edit_limit = LIMIT
	hud.resume.connect(_pause.bind(false))
	hud.exit_requested.connect(_leave)
	_pause(false)

func _build_world() -> void:
	var sky := WorldEnvironment.new()
	var env := Environment.new()
	env.background_mode = Environment.BG_COLOR
	env.background_color = Color("98c4d8")
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("e5efff")
	env.ambient_light_energy = 0.65
	env.fog_light_color = env.background_color
	preload("res://scripts/benchmark_frontier.gd").configure_m1_fog(env)
	sky.environment = env
	add_child(sky)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-52, -32, 0)
	sun.light_color = Color("ffeaca")
	sun.shadow_enabled = false
	add_child(sun)
	var material := StandardMaterial3D.new()
	material.albedo_texture = Art.atlas()
	material.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	material.vertex_color_use_as_albedo = true
	var stone := VoxelBlockyModelCube.new()
	var turf := VoxelBlockyModelCube.new()
	for cube: VoxelBlockyModelCube in [stone, turf]:
		cube.atlas_size_in_tiles = Vector2i(4, 1)
		cube.set_material_override(0, material)
	for side: int in range(6):
		stone.set_tile(side, Vector2i.ZERO)
		turf.set_tile(side, Vector2i(2, 0))
	turf.set_tile(VoxelBlockyModel.SIDE_POSITIVE_Y, Vector2i(1, 0))
	turf.set_tile(VoxelBlockyModel.SIDE_NEGATIVE_Y, Vector2i(3, 0))
	var library := VoxelBlockyLibrary.new()
	library.models = [VoxelBlockyModelEmpty.new(), stone, turf]
	library.bake()
	var mesher := CairnMesher.new()
	mesher.library = library
	for side: int in range(6): mesher.set_shadow_occluder_side(side, false)
	terrain.mesh_block_size = 32
	terrain.generate_collisions = false
	terrain.bounds = WORLD
	terrain.max_view_distance = 128
	generator.fixture = 1
	terrain.generator = generator
	terrain.mesher = mesher
	add_child(terrain)
	tool = terrain.get_voxel_tool()
	tool.channel = VoxelBuffer.CHANNEL_TYPE
	viewer.view_distance = 96
	data_viewer.view_distance = 128
	data_viewer.requires_visuals = false
	for source: VoxelViewer in [viewer, data_viewer]:
		source.position = player
		source.requires_collisions = false
		add_child(source)
	camera.rotation = Vector3(-0.66, -PI * 0.5, 0)
	camera.far = 96.0
	camera.current = true
	add_child(camera)
	add_child(marker)

func _sync_pose() -> void:
	camera.position = player + Vector3.UP * 1.65
	viewer.position = player
	data_viewer.position = player

func _pause(value: bool) -> void:
	jump = false
	_stop_mining()
	hud.set_paused(value)
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if value else Input.MOUSE_MODE_CAPTURED

func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and is_node_ready() and not closing:
		_pause(true)

func _leave() -> void:
	if closing: return
	closing = true
	_pause(true)
	leave.emit()

func _exit_tree() -> void:
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE

func _input(event: InputEvent) -> void:
	if closing: return
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_ESCAPE:
		get_viewport().set_input_as_handled()
		_pause(not hud.paused)
		return
	if hud.paused or hud.loading: return
	if event is InputEventMouseMotion:
		camera.rotation.y -= event.relative.x * 0.002
		camera.rotation.x = clampf(camera.rotation.x - event.relative.y * 0.002, -1.56, 1.56)
	elif event is InputEventKey and event.pressed and not event.echo:
		match event.keycode:
			KEY_SPACE: jump = true
			KEY_1: selected = 1
			KEY_2: selected = 2
	elif event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_LEFT:
			if event.pressed: holding = true
			else: _stop_mining()
		elif event.pressed and event.button_index == MOUSE_BUTTON_RIGHT:
			_stop_mining()
			_place()
		elif event.pressed and event.button_index in [MOUSE_BUTTON_WHEEL_DOWN, MOUSE_BUTTON_WHEEL_UP]:
			selected = 3 - selected

func _physics_process(delta: float) -> void:
	if closing or hud.paused: return
	if hud.loading:
		var spawn := AABB(player - Vector3.ONE * 16, Vector3.ONE * 32)
		if not tool.is_area_editable(spawn) or not terrain.is_area_meshed(spawn): return
		hud.loading = false
	_move(delta)
	message_time -= delta
	if message_time <= 0: hud.message = ""
	var hit := _target()
	marker.visible = hit != null
	var block := 0
	if hit != null:
		marker.position = Vector3(hit.position)
		block = tool.get_voxel(hit.position)
	hud.target_id = block
	_mine(hit, block, delta)
	hud.selected = selected
	hud.edited = edited.size()
	hud.queue_redraw()

func _move(delta: float) -> void:
	var axes := Vector3(float(Input.is_physical_key_pressed(KEY_D)) - float(Input.is_physical_key_pressed(KEY_A)),
			0, float(Input.is_physical_key_pressed(KEY_S)) - float(Input.is_physical_key_pressed(KEY_W)))
	var motion := axes.normalized().rotated(Vector3.UP, camera.rotation.y) * 3.0 * delta
	if jump and grounded: vertical = 6.9
	jump = false
	vertical = maxf(vertical - 18.0 * delta, -30.0)
	motion.y = vertical * delta
	var body := AABB(player + BODY.position, BODY.size)
	var swept := body.merge(AABB(body.position + motion, BODY.size)).grow(0.1)
	if not WORLD.encloses(swept) or not tool.is_area_editable(swept):
		vertical = 0
		_notice("Movement blocked at the terrain boundary")
		return
	var actual := mover.get_motion(player, motion, BODY, terrain)
	player += actual
	grounded = motion.y < 0 and actual.y > motion.y + 0.0001
	if absf(actual.y - motion.y) > 0.0001: vertical = 0
	_sync_pose()

func _target() -> VoxelRaycastResult:
	var origin := camera.position
	var direction := -camera.basis.z.normalized()
	# Check the entire segment before DDA so absent voxels cannot look like air.
	var end := origin + direction * REACH
	var lo := origin.min(end).floor()
	var area := AABB(lo, origin.max(end).floor() + Vector3.ONE - lo).intersection(WORLD)
	if not area.has_volume() or not tool.is_area_editable(area) or not terrain.is_area_meshed(area):
		return null
	var hit := tool.raycast(origin, direction, REACH)
	if hit == null or hit.distance > REACH or hit.distance < 0: return null
	return hit

func _stop_mining() -> void:
	holding = false
	elapsed = 0
	hud.progress = 0

func _mine(hit: VoxelRaycastResult, block: int, delta: float) -> void:
	if not holding or hit == null or block == 0:
		elapsed = 0
		hud.progress = 0
		return
	if mining_cell != hit.position:
		mining_cell = hit.position
		elapsed = 0
	elapsed += delta
	hud.progress = minf(1, elapsed / MINE_SECONDS[block])
	if hud.progress < 1: return
	_stop_mining()
	if _commit(hit.position, block, 0):
		selected = block
		marker.hide()
		_notice("+1 " + Hud.NAMES[block])

func _place() -> void:
	var hit := _target()
	if hit == null:
		_notice("Aim at a nearby face")
		return
	if counts[selected] == 0:
		_notice("Mine " + Hud.NAMES[selected].to_lower() + " first")
		return
	var cell := hit.previous_position
	if (cell - hit.position).length_squared() != 1:
		_notice("Aim at the centre of a face")
		return
	if AABB(player + BODY.position, BODY.size).intersects(AABB(Vector3(cell), Vector3.ONE)):
		_notice("Step out of the way")
		return
	if _commit(cell, 0, selected):
		_notice("Placed " + Hud.NAMES[selected].to_lower())

func _commit(cell: Vector3i, before: int, after: int) -> bool:
	if cell.y <= -15 or cell.y >= 29:
		_notice("World height limit")
		return false
	if not edited.has(cell) and edited.size() >= LIMIT:
		_notice("64 locations edited. Reuse one or start a fresh session.")
		return false
	var area := AABB(Vector3(cell) - Vector3.ONE, Vector3.ONE * 3)
	if not WORLD.encloses(area) or not tool.is_area_editable(area) or tool.get_voxel(cell) != before:
		_notice("Terrain changed or is still loading")
		return false
	if after != 0 and (before != 0 or counts[after] <= 0): return false
	if not generator.try_edit(terrain, cell, after):
		_notice("Terrain busy. Try again.")
		return false
	# The native change and its matching transfer run together without yielding.
	edited[cell] = true
	if before != 0: counts[before] += 1
	if after != 0: counts[after] -= 1
	return true

func _notice(text: String) -> void:
	hud.message = text
	message_time = 1.4
