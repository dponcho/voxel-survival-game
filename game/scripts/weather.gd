extends MultiMeshInstance3D

# One clock for the whole world. Climate and shelter decide what actually
# reaches each column. Neither the visual effect nor its frame rate rolls dice.
const Art = preload("res://scripts/explore_art.gd")
const Sounds = preload("res://scripts/sounds.gd")
enum { CLEAR, SHOWERS, STORM }
const RAIN := 1
const RADIUS := 7
const SIDE := 2 * RADIUS + 1

var dice := RandomNumberGenerator.new()
# Separate from the weather clock. Snow samples cannot change storm timing.
var ground := RandomNumberGenerator.new()
var stroke := RandomNumberGenerator.new()
var sample_in := 0.0
var bolt := MeshInstance3D.new()
var bolt_left := 0.0
var kind := CLEAR
var left := 0.0
var next_flash := 0.0
var flash := 0.0
var rumble := 0.0
var cloud := 0.0
var elapsed := 0.0
var refresh := 0.0
var look := Art.make_material("weather")
var last := Vector3i.ZERO
var centre := Vector3i.ZERO
var here := 0
var exposed := false

func _init() -> void:
	bolt.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	bolt.material_override = Art.make_material("lightning")
	bolt.mesh = _fork(72)
	multimesh = MultiMesh.new()
	multimesh.transform_format = MultiMesh.TRANSFORM_3D
	multimesh.use_custom_data = true
	multimesh.mesh = QuadMesh.new()
	multimesh.instance_count = SIDE * SIDE
	custom_aabb = AABB(Vector3(-10, -10, -10), Vector3(20, 20, 20))
	cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	material_override = look
	# Draw once under the loading screen so the first storm needs no new shader.
	multimesh.set_instance_transform(0, Transform3D.IDENTITY)
	multimesh.visible_instance_count = 1

func start(world_seed: int) -> void:
	ground.seed = world_seed ^ 0x38c634b1
	stroke.seed = world_seed ^ 0x5ace7b18
	dice.seed = world_seed ^ 0x1729a4d1
	choose(CLEAR)

func choose(value: int) -> void:
	bolt_left = 0.0
	bolt.hide()
	kind = value
	left = dice.randf_range(240, 660) if kind == CLEAR else dice.randf_range(95, 300)
	next_flash = dice.randf_range(2, 6)
	rumble = 0
	flash = 0
	refresh = 0

func describe() -> Dictionary:
	return {"kind": kind, "left": left, "dice": str(dice.state), "ground": str(ground.state), "stroke": str(stroke.state), "next_flash": next_flash}

func restore(saved: Dictionary) -> void:
	if saved.is_empty(): return
	flash = 0
	rumble = 0
	kind = clampi(int(saved.kind), CLEAR, STORM)
	left = clampf(saved.left, 0, 660)
	dice.state = int(saved.dice)
	if saved.has("ground"): ground.state = int(saved.ground)
	if saved.has("stroke"): stroke.state = int(saved.stroke)
	next_flash = clampf(saved.next_flash, 0, 45)
	cloud = _cover()
	refresh = 0

func _cover() -> float:
	return 1.0 if kind == STORM else 0.68 if kind == SHOWERS else 0.0

func shade() -> int:
	return 6 if kind == STORM else 3 if kind == SHOWERS else 0

func brightness() -> float:
	return 1.0 - cloud * 0.43 + flash

func overcast(colour: Color) -> Color:
	var grey := colour.get_luminance() * 0.76
	return colour.lerp(Color(grey * 0.92, grey, grey * 1.08), cloud).lerp(Color("deeaff"), flash)

func live(game: Node3D, delta: float) -> void:
	var blocks: CairnWorld = game.world.blocks
	var outside := blocks.dimension == CairnWorld.OVERWORLD
	left -= delta
	if left <= 0: choose(CLEAR if kind != CLEAR else STORM if dice.randi_range(0, 3) == 0 else SHOWERS)
	blocks.set_raining(outside and kind != CLEAR)
	cloud = move_toward(cloud, _cover(), delta * 0.3)
	flash = move_toward(flash, 0, delta * 0.9)
	bolt_left = maxf(0.0, bolt_left - delta)
	bolt.visible = outside and (bolt_left > 0.10 or (bolt_left > 0 and bolt_left < 0.065))
	if outside:
		sample_in -= delta
		if sample_in <= 0:
			# A bounded number of cells, even after loading or a slow frame.
			sample_in = 0.55 if kind == CLEAR else 0.1
			var centre_cell := Vector3i(game.player.floor())
			blocks.settle_snow(game.world.terrain, centre_cell.x + ground.randi_range(-11, 11), centre_cell.z + ground.randi_range(-11, 11))
	if kind == STORM:
		next_flash -= delta
		if next_flash <= 0:
			next_flash = dice.randf_range(12, 42)
			if outside:
				var cell := Vector3i(game.player.floor())
				_strike(game, cell.x + stroke.randi_range(-32, 32), cell.z + stroke.randi_range(-32, 32))
		if rumble > 0:
			rumble -= delta
			if rumble <= 0 and outside: Sounds.play("thunder", lerpf(0.16, 1.0, game.eye_light.x / 15.0))
	if not outside or cloud <= 0:
		visible = false
		refresh = 0
		Sounds.hum("rain", 0)
		return
	var eye := Vector3i(game.camera.position.floor())
	refresh -= delta
	if refresh <= 0 or centre.distance_squared_to(eye) > 4:
		_columns(blocks, eye)
		refresh = 0.2
	elif last != eye:
		here = blocks.precipitation_at(eye)
		exposed = eye.y >= blocks.rain_height(eye.x, eye.z)
	last = eye
	visible = game.head_under == 0 and multimesh.visible_instance_count > 0
	elapsed += delta
	look.set_shader_parameter("seconds", elapsed)
	look.set_shader_parameter("amount", cloud)
	look.set_shader_parameter("brightness", game.Heavens.brightness_at(game.day_seconds) + flash)
	var loud := cloud if here == RAIN and game.head_under == 0 else 0.0
	Sounds.hum("rain", loud if exposed else loud * 0.32 * game.eye_light.x / 15.0)
	if kind != CLEAR and here == RAIN and exposed and game.survival.life.is_burning() and not game.survival.touches(CairnLife.IN_LAVA):
		game.survival.life.put_out()
		Sounds.play("fire_out")

# Light, thunder and damage share a point. Distant flashes are still
# visible over dry ground, where the bolt itself cannot land.
func _strike(game: Node3D, x: int, z: int) -> void:
	var hit: Variant = game.world.blocks.lightning(game.world.terrain, x, z)
	flash = 0.30
	rumble = 2.0
	if hit == null: return
	bolt.position = hit
	bolt.mesh = _fork(stroke.randi())
	bolt_left = 0.22
	bolt.show()
	rumble = clampf(game.camera.position.distance_to(hit) / 75.0, 0.08, 1.8)

# Crossed ribbons of triangles keep the fork visible from every direction.
static func _fork(seed_value: int) -> ArrayMesh:
	var path := RandomNumberGenerator.new()
	path.seed = seed_value
	var vertices := PackedVector3Array()
	var at := Vector3.ZERO
	for length: int in range(18):
		var end := at + Vector3(path.randf_range(-2, 2), path.randf_range(3, 7), path.randf_range(-2, 2))
		_segment(vertices, at, end, 0.13)
		if length in [2, 5, 9, 12]:
			var side := Vector3(path.randf_range(1.2, 3.5) * (-1 if length % 2 else 1), -1, path.randf_range(-2, 2))
			var branch := at
			for n: int in range(4):
				var tip := branch + side + Vector3(0, path.randf_range(-1, 1), path.randf_range(-1, 1))
				_segment(vertices, branch, tip, 0.065 - n * 0.014)
				branch = tip
		at = end
	var arrays := []
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX] = vertices
	var mesh_now := ArrayMesh.new()
	mesh_now.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arrays)
	return mesh_now

static func _segment(vertices: PackedVector3Array, a: Vector3, b: Vector3, width: float) -> void:
	for axis: Vector3 in [Vector3.RIGHT, Vector3.BACK]:
		var edge := axis * width
		vertices.append_array(PackedVector3Array([a - edge, b - edge, a + edge, a + edge, b - edge, b + edge]))

# One draw call. The shader scatters flakes and streaks independently and
# clips them at the cached roof, including when looking out from under a ledge.
func _columns(blocks: CairnWorld, eye: Vector3i) -> void:
	centre = eye
	position = Vector3(eye)
	here = blocks.precipitation_at(eye)
	exposed = eye.y >= blocks.rain_height(eye.x, eye.z)
	var count := 0
	for x: int in range(-RADIUS, RADIUS + 1):
		for z: int in range(-RADIUS, RADIUS + 1):
			var cell := eye + Vector3i(x, 0, z)
			var roof := blocks.rain_height(cell.x, cell.z)
			if roof > eye.y + 7: continue
			var climate := blocks.precipitation_at(cell)
			if climate == 0: continue
			multimesh.set_instance_transform(count, Transform3D(Basis.IDENTITY, Vector3(x, 0, z)))
			multimesh.set_instance_custom_data(count, Color(float(roof), float(climate), 0, 0))
			count += 1
	multimesh.visible_instance_count = count
