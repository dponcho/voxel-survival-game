extends Node3D

# The hours of the day and what they do to the light. A day lasts 20 minutes, as in Java
# Edition: ten of them by day, seven by night and the rest at dawn and dusk. Only the
# overworld shows its sky. The other two worlds have neither day nor night.
const Art = preload("res://scripts/explore_art.gd")
const DAY_SECONDS := 1200.0
const HOURS_AT_START := 6.0 # The clock in the first moment of a world, when the sun rises.
const STARS := 900
const ZENITH := Color("5b93dc")
const HORIZON := Color("a9cbe4")
const NIGHT_ZENITH := Color("05070f")
const NIGHT_HORIZON := Color("0e1420")
const DAWN := Color("f08a3c")
const CAVE_AIR := Color("050608") # The colour of the distance where no daylight gets.
const PHASES := 8
const EDGE := 0.97 # Of what the camera sees. Farther out there is only fog.
const DIRECTIONS := 64 # Around the eyes, to know how high the ground reaches there.

var dome := MeshInstance3D.new()
var turning := Node3D.new() # Turns once a day, with everything that shines on it.
var sun: MeshInstance3D
var moon: MeshInstance3D
var stars: MeshInstance3D
var moon_phase := -1

# Where the day stands, from 0 at noon through 0.5 at midnight. The sun hurries at noon
# and midnight and lingers at the horizon, so that dawn and dusk last a while.
static func turn_at(seconds: float) -> float:
	var even := fposmod(seconds / DAY_SECONDS - 0.25, 1.0)
	return (even * 2 + 0.5 - cos(even * PI) / 2) / 3

# How bright the day is: 1 around noon, 0.2 at night.
static func brightness_at(seconds: float) -> float:
	return 0.2 + 0.8 * clampf(cos(turn_at(seconds) * TAU) * 2 + 0.2, 0, 1)

# What full sunlight looks like. The nights are blue.
static func light_at(seconds: float) -> Vector3:
	var bright := brightness_at(seconds)
	return Vector3(0.65 * bright + 0.35, 0.65 * bright + 0.35, 1) * (0.95 * bright + 0.05)

# From 1 by day to 0 by night, for the colours of the sky.
static func day_share(seconds: float) -> float:
	return clampf(cos(turn_at(seconds) * TAU) * 2 + 0.5, 0, 1)

# The colour of dawn and dusk. Its alpha is how much of it there is.
static func dawn_at(seconds: float) -> Color:
	var height := cos(turn_at(seconds) * TAU)
	return Color(DAWN.lerp(Color("c8473a"), clampf(-height * 3, 0, 1)), 0.85 * (1 - smoothstep(0.0, 0.4, absf(height))))

static func way_to_sun(seconds: float) -> Vector3:
	return Vector3.UP.rotated(Vector3.BACK, turn_at(seconds) * TAU)

static func horizon_at(seconds: float) -> Color:
	return NIGHT_HORIZON.lerp(HORIZON, day_share(seconds))

# "Day 3, 17:40"
static func clock(seconds: float) -> String:
	var minutes := int(fposmod(seconds / DAY_SECONDS * 24 + HOURS_AT_START, 24) * 60)
	return "Day %d, %d:%02d" % [int((seconds / DAY_SECONDS * 24 + HOURS_AT_START) / 24) + 1, minutes / 60, minutes % 60]

# The moment when this hour comes next.
static func next(seconds: float, hour: float) -> float:
	var wait := fposmod((hour - HOURS_AT_START) / 24 * DAY_SECONDS - seconds, DAY_SECONDS)
	return seconds + (wait if wait > 1 else wait + DAY_SECONDS)

func _init() -> void:
	var ball := SphereMesh.new()
	ball.radius = 1
	ball.height = 2
	ball.radial_segments = 24
	ball.rings = 16
	dome.mesh = ball
	_add(dome, self, "sky", -128)
	dome.material_override.set_shader_parameter("cave_air", CAVE_AIR)
	add_child(turning)
	var sheet := Art.read_picture("sky")
	sun = _disc(sheet, 0, 0.30)
	moon = _disc(sheet, 1, 0.22)
	moon.rotation.x = PI
	stars = MeshInstance3D.new()
	stars.mesh = _make_stars()
	_add(stars, turning, "stars", -127)

func _add(item: MeshInstance3D, to: Node3D, shader: String, priority: int) -> void:
	item.material_override = Art.make_material(shader)
	item.material_override.render_priority = priority
	item.extra_cull_margin = 16384 # It is drawn around the eye, not where it stands.
	item.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	to.add_child(item)

# A square in the sky, straight up at first.
func _disc(sheet: Image, number: int, half: float) -> MeshInstance3D:
	var item := MeshInstance3D.new()
	var square := PlaneMesh.new()
	square.size = Vector2(half, half) * 2
	square.center_offset = Vector3.UP
	item.mesh = square
	_add(item, turning, "stars", -126)
	_show_picture(item, sheet, number)
	return item

func _show_picture(item: MeshInstance3D, sheet: Image, number: int) -> void:
	var size := sheet.get_height()
	item.material_override.set_shader_parameter("picture", ImageTexture.create_from_image(sheet.get_region(Rect2i(number * size, 0, size, size))))

func _make_stars() -> ArrayMesh:
	var dice := RandomNumberGenerator.new()
	dice.seed = 7
	var tool := SurfaceTool.new()
	tool.begin(Mesh.PRIMITIVE_TRIANGLES)
	for number: int in range(STARS):
		var way := Vector3(dice.randfn(), dice.randfn(), dice.randfn()).normalized()
		var across := way.cross(Vector3(dice.randfn(), dice.randfn(), dice.randfn())).normalized()
		var up := way.cross(across)
		var half := dice.randf_range(0.0014, 0.0030)
		var light := dice.randf_range(0.35, 1.0)
		tool.set_color(Color(light, light, light * dice.randf_range(0.9, 1.1)))
		for corner: Vector2 in [Vector2(-1, -1), Vector2(1, -1), Vector2(1, 1), Vector2(-1, -1), Vector2(1, 1), Vector2(-1, 1)]:
			tool.set_uv(corner * 0.5 + Vector2(0.5, 0.5))
			tool.add_vertex(way + (across * corner.x + up * corner.y) * half)
	return tool.commit()

# "gloom" says how dark it is around the eyes, from 0 to 1.
func show_time(seconds: float, gloom: float, sees_m: float, weather: MultiMeshInstance3D) -> void:
	var day := day_share(seconds)
	var look: ShaderMaterial = dome.material_override
	look.set_shader_parameter("zenith", weather.overcast(NIGHT_ZENITH.lerp(ZENITH, day)))
	look.set_shader_parameter("horizon", weather.overcast(horizon_at(seconds)))
	var dawn := dawn_at(seconds)
	dawn.a *= 1 - weather.cloud
	look.set_shader_parameter("fire", dawn)
	look.set_shader_parameter("sun", way_to_sun(seconds))
	turning.rotation.z = turn_at(seconds) * TAU
	var phase := int(seconds / DAY_SECONDS) % PHASES
	if phase != moon_phase:
		moon_phase = phase
		_show_picture(moon, Art.read_picture("sky"), 1 + phase)
	stars.visible = day < 1
	var strength := 1.0 - smoothstep(0.0, 0.85, weather.cloud)
	stars.material_override.set_shader_parameter("strength", (1 - day) * strength)
	for disc: MeshInstance3D in [sun, moon]: disc.material_override.set_shader_parameter("strength", strength)
	for item: MeshInstance3D in [dome, sun, moon, stars]:
		item.material_override.set_shader_parameter("gloom", gloom)
		item.material_override.set_shader_parameter("distance_m", sees_m * EDGE)

# No sky shines through the ground for eyes in the dark. This says how steep it is up to
# where the ground ends, for every direction around.
func set_ground(slopes: PackedFloat32Array) -> void:
	for item: MeshInstance3D in [dome, sun, moon, stars]: item.material_override.set_shader_parameter("ground", slopes)
