extends Node3D

# What the player holds, as they see it, or their bare arm: it comes up when they choose
# something else, and swings when they use it. It hangs on the camera, small and very near, so
# that no wall ever gets in front of it.
const Items = preload("res://scripts/items.gd")
const Things = preload("res://scripts/things.gd")
const Art = preload("res://scripts/explore_art.gd")
const NEARER := 0.2 # Everything is this much smaller and nearer than it looks.
const WIDER := 1.096 # Java Edition shows the hand with a field of view of 70 degrees instead of 75.
const SWING_SECONDS := 0.3
const CHANGE_SECONDS := 0.2
# From the shoulder of the arm to where the hand is at rest.
static var ARM := Transform3D(Basis.IDENTITY, Vector3(-1, 3.6, 3.5)) * Transform3D(_around(Vector3.BACK, 120) * _around(Vector3.RIGHT, 200) * _around(Vector3.UP, -135)) \
		* Transform3D(_around(Vector3.BACK, 5.73), Vector3(5.2875, 0.125, 0)) * Transform3D(_around(Vector3.RIGHT, 180), Vector3(-1, 4, 0) / 16)
var art: Art
var shown: MultiMeshInstance3D
var arm := MeshInstance3D.new()
var item := -1 # Nothing at all yet. With 0 there is only the arm.
var lowered := 1.0 # From 0, where it is seen, to 1, out of sight.
var swing := 1.0 # From 0 to 1. At 1 it rests.

func _init(drawn_with: Art) -> void:
	art = drawn_with
	scale = Vector3(WIDER, WIDER, 1) * NEARER
	shown = Things.make_many(null, art.thing)
	shown.multimesh.instance_count = 1
	shown.multimesh.set_instance_transform(0, Transform3D.IDENTITY)
	shown.multimesh.set_instance_color(0, Color.WHITE)
	add_child(shown)
	arm.mesh = Art.arm()
	arm.material_override = art.skin
	arm.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(arm)

func strike() -> void:
	if swing >= 0.5: swing = 0

# "eaten" is the share of a meal that is done, and below 0 there is none.
func show_item(wanted: int, light: Vector2i, delta: float, eaten: float = -1) -> void:
	if wanted != item:
		lowered = minf(lowered + delta / CHANGE_SECONDS, 1)
		if lowered == 1:
			item = wanted
			if item != 0: shown.multimesh.mesh = art.mesh_of(item)
	else: lowered = maxf(lowered - delta / CHANGE_SECONDS, 0)
	swing = minf(swing + delta / SWING_SECONDS, 1)
	shown.visible = item > 0
	arm.visible = item == 0
	shown.multimesh.set_instance_custom_data(0, Color(light.x * 4, light.y * 4, 0, 0))
	art.skin.set_shader_parameter("level", Vector2(light) * 4)
	# As in Java Edition, down to the numbers.
	var there := sin(swing * swing * PI)
	var quick := sin(sqrt(swing) * PI)
	if item == 0:
		arm.transform = Transform3D(_around(Vector3.UP, 45 + 70 * quick) * _around(Vector3.BACK, -20 * there),
				Vector3(0.64 - 0.3 * quick, -0.6 - 0.6 * lowered + 0.4 * sin(sqrt(swing) * TAU), -0.72 - 0.4 * sin(swing * PI))) * ARM
		return
	var place := Vector3(0.56 - 0.4 * quick, -0.52 - 0.6 * lowered + 0.2 * sin(sqrt(swing) * TAU), -0.72 - 0.2 * sin(swing * PI))
	var turn := _around(Vector3.UP, 45 - 20 * there) * _around(Vector3.BACK, -20 * quick) * _around(Vector3.RIGHT, -80 * quick) * _around(Vector3.UP, -45)
	if CairnMesher.get_item_picture(item) < 0: shown.transform = Transform3D(turn * _around(Vector3.UP, 45) * Basis.from_scale(Vector3.ONE * 0.4), place)
	else: shown.transform = Transform3D(turn, place) * Transform3D(_around(Vector3.UP, -90) * _around(Vector3.BACK, 25) * Basis.from_scale(Vector3.ONE * 0.68), Vector3(1.13, 3.2, 1.13) / 16)
	if eaten < 0: return
	# Up to the mouth, and a little up and down with every bite.
	var near := 1 - pow(1 - eaten, 27)
	var bites := absf(cos(eaten * 8 * PI)) * 0.1 if eaten > 0.2 else 0.0
	shown.transform = Transform3D(_around(Vector3.UP, 90 * near) * _around(Vector3.RIGHT, 10 * near) * _around(Vector3.BACK, 30 * near), Vector3(0.6 * near, bites - 0.5 * near, 0)) * shown.transform

static func _around(axis: Vector3, degrees: float) -> Basis:
	return Basis(axis, deg_to_rad(degrees))
