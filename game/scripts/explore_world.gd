extends Node3D

# The editable world and the blocks the player carries. It knows nothing about
# the camera, the screen or input, so tests (and one day a host without a
# screen) can change blocks under exactly the same rules as the player.
const SEED := 738
const MARGIN_M := 16 # Terrain is requested this much farther out than it shows, so it is ready in time.
const STONE := 1
const TURF := 2
const SOIL := 3
const WOOD := 4
const LEAVES := 5
const KINDS := 5
const NAMES: Array[String] = ["", "Stone", "Turf", "Soil", "Wood", "Leaves"]
const Art = preload("res://scripts/explore_art.gd")
const Settings = preload("res://scripts/settings.gd")

var terrain := VoxelTerrain.new()
var blocks := CairnWorld.new()
var tool: VoxelTool
var viewer := VoxelViewer.new()
var bounds: AABB
var carried: Array[int] = [0, 0, 0, 0, 0, 0]

func _init() -> void:
	blocks.world_seed = SEED
	bounds = blocks.get_world_bounds()

func _ready() -> void:
	var material := StandardMaterial3D.new()
	material.albedo_texture = Art.atlas()
	material.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	material.vertex_color_use_as_albedo = true
	var models: Array[VoxelBlockyModel] = [VoxelBlockyModelEmpty.new()]
	# The top, side and bottom tile of each block, in the order of the numbers above.
	for tiles: Array in [[0, 0, 0], [1, 2, 3], [3, 3, 3], [5, 4, 5], [6, 6, 6]]:
		var cube := VoxelBlockyModelCube.new()
		cube.atlas_size_in_tiles = Vector2i(Art.TILES, 1)
		cube.set_material_override(0, material)
		for side: int in range(6):
			cube.set_tile(side, Vector2i(tiles[1], 0))
		cube.set_tile(VoxelBlockyModel.SIDE_POSITIVE_Y, Vector2i(tiles[0], 0))
		cube.set_tile(VoxelBlockyModel.SIDE_NEGATIVE_Y, Vector2i(tiles[2], 0))
		models.append(cube)
	var library := VoxelBlockyLibrary.new()
	library.bake_tangents = false # Nothing here uses a normal map.
	library.models = models
	library.bake()
	var mesher := CairnMesher.new()
	mesher.library = library
	for side: int in range(6):
		mesher.set_shadow_occluder_side(side, false)
	terrain.mesh_block_size = 32
	terrain.generate_collisions = false
	terrain.bounds = bounds
	terrain.max_view_distance = Settings.FARTHEST * Settings.CHUNK_M + MARGIN_M
	terrain.generator = blocks
	terrain.mesher = mesher
	add_child(terrain)
	tool = terrain.get_voxel_tool()
	tool.channel = VoxelBuffer.CHANNEL_TYPE
	viewer.requires_collisions = false
	add_child(viewer)

func spawn_point() -> Vector3:
	return Vector3(blocks.find_spawn()) + Vector3(0.5, 0.05, 0.5)

# Keep terrain ready to be seen this far around the viewer.
func load_within(metres: float) -> void:
	viewer.view_distance = int(metres) + MARGIN_M

func is_loaded(area: AABB) -> bool:
	return bounds.encloses(area) and tool.is_area_editable(area)

# Everything around the viewer is loaded and drawn, and nothing is still waiting.
func is_settled(probe: CairnProbe) -> bool:
	var waiting: Dictionary = terrain.get_statistics()
	return (int(probe.activity().busy) == 0 and int(waiting.resident_mesh) > 0
			and int(waiting.pending_data) + int(waiting.loading_data) + int(waiting.pending_mesh) == 0)

# Mining and placing move exactly one block between the world and the player, or
# change nothing at all and say why.
func mine(cell: Vector3i, block: int) -> CairnWorld.EditResult:
	var result := blocks.try_edit(terrain, cell, block, 0) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		carried[block] += 1
	return result

func place(cell: Vector3i, block: int) -> CairnWorld.EditResult:
	if carried[block] <= 0:
		return CairnWorld.EDIT_CHANGED
	var result := blocks.try_edit(terrain, cell, 0, block) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		carried[block] -= 1
	return result

static func explain(result: CairnWorld.EditResult) -> String:
	match result:
		CairnWorld.EDIT_TOO_DETAILED: return "This area is too detailed. Try a simpler shape."
		CairnWorld.EDIT_FULL: return "This world cannot hold any more changes"
		CairnWorld.EDIT_OUTSIDE: return "That is the edge of the world"
		CairnWorld.EDIT_NOT_LOADED: return "Still loading"
	return ""
