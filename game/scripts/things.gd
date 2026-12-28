extends Node3D

# Shows what lies around in a world, the pieces that fly off its blocks, and its creatures.
# Everything of one kind is drawn in one go, and so are all creatures together. The world
# itself knows where it all is.
const Art = preload("res://scripts/explore_art.gd")
const SEEN_M := 40.0
const CREATURES_M := 84.0 # They can be seen from farther away.
const NUMBERS := 20 # For each copy.
var art: Art
var kinds := {} # Those shown so far, by the number of the item.
var chips: MultiMeshInstance3D
var creatures: MultiMeshInstance3D

func _init(drawn_with: Art) -> void:
	art = drawn_with
	var square := QuadMesh.new()
	square.size = Vector2(2, 2)
	chips = make_many(square, art.chip)
	chips.multimesh.instance_count = 256
	add_child(chips)
	creatures = make_many(BoxMesh.new(), art.creature)
	creatures.multimesh.custom_aabb = AABB(Vector3.ONE * -CREATURES_M, Vector3.ONE * CREATURES_M * 2)
	creatures.multimesh.instance_count = 512
	add_child(creatures)

# Many copies of a mesh. Each brings its place, a colour and four numbers for the shader.
# Without the colours the renderer would draw everything black.
static func make_many(mesh: Mesh, material: Material) -> MultiMeshInstance3D:
	var many := MultiMesh.new()
	many.transform_format = MultiMesh.TRANSFORM_3D
	many.use_colors = true
	many.use_custom_data = true
	many.mesh = mesh
	many.custom_aabb = AABB(Vector3.ONE * -SEEN_M, Vector3.ONE * SEEN_M * 2)
	var shown := MultiMeshInstance3D.new()
	shown.multimesh = many
	shown.material_override = material
	shown.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return shown

# "eye" is where the player sees from, "to" where things fly that they pick up, and "ahead"
# where they look.
func show_all(blocks: CairnWorld, eye: Vector3, to: Vector3, ahead: Vector3) -> void:
	# Places count from the player's cell. Far from the middle of the world there would be too few digits.
	var origin := Vector3i(eye.floor())
	position = Vector3(origin)
	var heaps := blocks.show_drops(origin, eye, to)
	for item: int in kinds: if not heaps.has(item): kinds[item].hide()
	for item: int in heaps:
		if not kinds.has(item):
			kinds[item] = make_many(art.mesh_of(item), art.thing)
			add_child(kinds[item])
		_fill(kinds[item], heaps[item])
	_fill(chips, blocks.show_chips(origin))
	_fill(creatures, blocks.show_creatures(origin, eye, ahead))

func _fill(shown: MultiMeshInstance3D, numbers: PackedFloat32Array) -> void:
	var count := numbers.size() / NUMBERS
	shown.visible = count > 0
	if count == 0: return
	var many := shown.multimesh
	if many.instance_count < count: many.instance_count = nearest_po2(maxi(count, 16))
	numbers.resize(many.instance_count * NUMBERS)
	many.buffer = numbers
	many.visible_instance_count = count
