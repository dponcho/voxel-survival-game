extends Node3D

# What the player holds in one of their hands, as they see it, or their bare arm: it comes up
# when they choose something else, swings when they use it, and sinks after a blow until the
# arm has recovered. It hangs on the camera, small and very near, so that no wall ever gets
# in front of it.
const Items = preload("res://scripts/items.gd")
const Things = preload("res://scripts/things.gd")
const Art = preload("res://scripts/explore_art.gd")
const Fight = preload("res://scripts/fight.gd")
const NEARER := 0.2 # Everything is this much smaller and nearer than it looks.
const WIDER := 1.096 # Java Edition shows the hand with a field of view of 70 degrees instead of 75.
const SWING_SECONDS := 0.3
const CHANGES := 8.0 # From out of sight into view, so often in a second.
const DRAWN_TICKS := 20.0 # Until a bow is fully drawn. From these shares on it looks like it.
const STAGES: Array[float] = [0.65, 0.9]
# From the shoulder of the arm to where the hand is at rest.
static var ARM := Transform3D(Basis.IDENTITY, Vector3(-1, 3.6, 3.5)) * Transform3D(_around(Vector3.BACK, 120) * _around(Vector3.RIGHT, 200) * _around(Vector3.UP, -135)) \
		* Transform3D(_around(Vector3.BACK, 5.73), Vector3(5.2875, 0.125, 0)) * Transform3D(_around(Vector3.RIGHT, 180), Vector3(-1, 4, 0) / 16)
# How something that is cut out of its picture lies in the hand.
static var FLAT := Transform3D(_around(Vector3.UP, -90) * _around(Vector3.BACK, 25) * Basis.from_scale(Vector3.ONE * 0.68), Vector3(1.13, 3.2, 1.13) / 16)
static var MIRROR := Transform3D(Basis.from_scale(Vector3(-1, 1, 1)), Vector3.ZERO)
var art: Art
var shown: MultiMeshInstance3D
var arm := MeshInstance3D.new()
var item := -1 # Nothing at all yet. With 0 there is only the arm.
var lowered := 1.0 # From 0, where it is seen, to 1, out of sight.
var swing := 1.0 # From 0 to 1. At 1 it rests.
var is_other := false # The left hand mirrors everything that the right one does, and shows no bare arm.
var up := 0.0 # How far a shield is up, from 0 to 1.

func _init(drawn_with: Art, other: bool = false) -> void:
	art = drawn_with
	is_other = other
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

# The hand keeps its size when the view gets narrower to this share.
func suit(share: float) -> void:
	scale = Vector3(WIDER * share, WIDER * share, 1) * NEARER

# "eaten" is the share of a meal that is done, and below 0 there is none. "recovered" says how
# far the arm has recovered from a blow, up to 1. "draws" counts the ticks for which the player
# has been drawing a bow, and below 0 they are not. "blocks" is whether they raise a shield.
func show_item(wanted: int, light: Vector2i, delta: float, eaten: float = -1, recovered: float = 1, draws: float = -1, blocks: bool = false) -> void:
	lowered = move_toward(lowered, 1.0 - pow(recovered, 3) if wanted == item else 1.0, delta * CHANGES)
	if wanted != item and lowered >= 0.9: item = wanted
	swing = minf(swing + delta / SWING_SECONDS, 1)
	up = move_toward(up, float(blocks), delta * CHANGES)
	shown.visible = item > 0
	arm.visible = item == 0 and not is_other
	if item <= 0 and is_other: return
	var stage := STAGES.filter(func(least: float) -> bool: return draws / DRAWN_TICKS >= least).size()
	var mesh: Mesh = null if item == 0 else art.bows[stage] if draws >= 0 else art.mesh_of(item)
	if shown.multimesh.mesh != mesh: shown.multimesh.mesh = mesh
	shown.multimesh.set_instance_custom_data(0, Color(light.x * 4, light.y * 4, 0, 0))
	art.skin.set_shader_parameter("level", Vector2(light) * 4)
	var pose := _pose(eaten, draws)
	if item == 0: arm.transform = pose
	elif is_other: shown.transform = MIRROR * pose * MIRROR
	else: shown.transform = pose

# As in Java Edition, down to the numbers, except for the shield.
func _pose(eaten: float, draws: float) -> Transform3D:
	var there := sin(swing * swing * PI)
	var quick := sin(sqrt(swing) * PI)
	if item == 0:
		return Transform3D(_around(Vector3.UP, 45 + 70 * quick) * _around(Vector3.BACK, -20 * there),
				Vector3(0.64 - 0.3 * quick, -0.6 - 0.6 * lowered + 0.4 * sin(sqrt(swing) * TAU), -0.72 - 0.4 * sin(swing * PI))) * ARM
	if draws >= 0:
		var pull := minf(draws / DRAWN_TICKS, 1)
		var strength := minf((pull * pull + 2 * pull) / 3, 1)
		var trembles := sin((draws - 0.1) * 1.3) * maxf(strength - 0.1, 0) * 0.004
		return Transform3D(_around(Vector3.RIGHT, -13.935) * _around(Vector3.UP, 35.3) * _around(Vector3.BACK, -9.785), Vector3(0.2814, -0.3366 - 0.6 * lowered, -0.5627)) \
				* Transform3D(Basis.from_scale(Vector3(1, 1, 1 + 0.2 * strength)) * _around(Vector3.UP, -45), Vector3(0, trembles, 0.04 * strength)) * FLAT
	if item == Fight.SHIELD:
		var rests := Transform3D(_around(Vector3.UP, -58 - 20 * there) * _around(Vector3.RIGHT, 6) * Basis.from_scale(Vector3.ONE * 0.5), Vector3(0.72 - 0.2 * quick, -0.56 - 0.6 * lowered, -0.95))
		var covers := Transform3D(_around(Vector3.UP, -14) * _around(Vector3.RIGHT, 4) * Basis.from_scale(Vector3.ONE * 0.58), Vector3(0.3, -0.38, -0.78))
		return rests.interpolate_with(covers, smoothstep(0, 1, up))
	var place := Vector3(0.56 - 0.4 * quick, -0.52 - 0.6 * lowered + 0.2 * sin(sqrt(swing) * TAU), -0.72 - 0.2 * sin(swing * PI))
	var turn := _around(Vector3.UP, 45 - 20 * there) * _around(Vector3.BACK, -20 * quick) * _around(Vector3.RIGHT, -80 * quick) * _around(Vector3.UP, -45)
	var pose := Transform3D(turn, place) * FLAT
	if CairnMesher.get_item_picture(item) < 0: pose = Transform3D(turn * _around(Vector3.UP, 45) * Basis.from_scale(Vector3.ONE * 0.4), place)
	if eaten < 0: return pose
	# Up to the mouth, and a little up and down with every bite.
	var close := 1 - pow(1 - eaten, 27)
	var bites := absf(cos(eaten * 8 * PI)) * 0.1 if eaten > 0.2 else 0.0
	return Transform3D(_around(Vector3.UP, 90 * close) * _around(Vector3.RIGHT, 10 * close) * _around(Vector3.BACK, 30 * close), Vector3(0.6 * close, bites - 0.5 * close, 0)) * pose

static func _around(axis: Vector3, degrees: float) -> Basis:
	return Basis(axis, deg_to_rad(degrees))
