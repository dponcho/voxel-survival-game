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
	dice.seed = world_seed ^ 0x1729a4d1
	choose(CLEAR)

func choose(value: int) -> void:
	kind = value
	left = dice.randf_range(240, 660) if kind == CLEAR else dice.randf_range(95, 300)
	next_flash = dice.randf_range(2, 6)
	rumble = 0
	flash = 0
	refresh = 0

func describe() -> Dictionary:
	return {"kind": kind, "left": left, "dice": str(dice.state), "next_flash": next_flash}

func restore(saved: Dictionary) -> void:
	if saved.is_empty(): return
	flash = 0
	rumble = 0
	kind = clampi(int(saved.kind), CLEAR, STORM)
	left = clampf(saved.left, 0, 660)
	dice.state = int(saved.dice)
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
	if kind == STORM:
		next_flash -= delta
		if next_flash <= 0:
			next_flash = dice.randf_range(12, 42)
			rumble = dice.randf_range(0.8, 3.2)
			if outside: flash = 0.32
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
