extends Node3D

# One of the three worlds, with its terrain and everything the player changed in
# it. It knows nothing about the camera, the screen or input, so tests (and one day
# a host without a screen) can change blocks under exactly the same rules as the
# player.
const SEED := 738 # Of a world that is not kept.
const MARGIN_M := 16 # Terrain is requested this much farther out than it shows, so it is ready in time.
const AIR := 0
const STONE := 1
const TURF := 2
const SOIL := 3
const WOOD := 4
const LEAVES := 5
const WATER := 6
const WATER_TOP := 7
const SIDES: Array[Vector3i] = [Vector3i.LEFT, Vector3i.RIGHT, Vector3i.FORWARD, Vector3i.BACK] # West, east, north and south.
const Settings = preload("res://scripts/settings.gd")
static var BLOCKS: Array = CairnWorld.list_blocks()
static var BIOMES: Array = CairnWorld.list_biomes()
static var TORCH := _find("Torch") # After the list that it looks in.

var terrain := VoxelTerrain.new()
var blocks: CairnWorld
var tool: VoxelTool
var viewer := VoxelViewer.new()
var bounds: AABB
var carried: Array[int] # How many of each block the player has, by its number.
var materials: Array[Material]
var falling := {} # The blocks on their way down, as they are drawn, by their numbers.
var shapes := {} # The meshes for them, by block and light.

func _init(from: CairnWorld, inventory: Array[int], drawn_with: Array[Material]) -> void:
	blocks = from
	carried = inventory
	materials = drawn_with
	bounds = blocks.get_world_bounds()

# One of the three worlds in a file. Without a file it lasts until the player leaves.
static func make(dimension: CairnWorld.Dimension, save: CairnSave) -> CairnWorld:
	var made := CairnWorld.new()
	made.dimension = dimension
	if save == null: made.world_seed = SEED
	else: made.save = save
	return made

func _ready() -> void:
	var mesher := CairnMesher.new()
	mesher.materials = materials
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
	return standing_on(blocks.find_spawn())

static func standing_on(cell: Vector3i) -> Vector3:
	return Vector3(cell) + Vector3(0.5, 0.05, 0.5)

# Keep terrain ready to be seen this far around the viewer.
func load_within(metres: float) -> void:
	viewer.view_distance = int(metres) + MARGIN_M

func is_loaded(area: AABB) -> bool:
	if area.position.x < bounds.position.x or area.position.z < bounds.position.z or area.end.x > bounds.end.x or area.end.z > bounds.end.z:
		return false
	area = area.intersection(bounds) # Above and below the world there is nothing to load.
	return not area.has_volume() or tool.is_area_editable(area)

# Everything around the viewer is loaded and drawn, and nothing is still waiting.
func is_settled(probe: CairnProbe) -> bool:
	var waiting: Dictionary = terrain.get_statistics()
	return (int(probe.activity().busy) == 0 and int(waiting.resident_mesh) > 0
			and int(waiting.pending_data) + int(waiting.loading_data) + int(waiting.pending_mesh) == 0)

func block_at(cell: Vector3i) -> int:
	return tool.get_voxel(cell) if bounds.has_point(cell) else AIR

# Mining and placing move exactly one block between the world and the player, or
# change nothing at all and say why.
func mine(cell: Vector3i, block: int) -> CairnWorld.EditResult:
	var left := AIR
	if BLOCKS[block].grows_in_water: left = WATER if BLOCKS[block_at(cell + Vector3i.UP)].water else WATER_TOP
	var result := blocks.try_edit(terrain, cell, block, left) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE and not BLOCKS[block].loose: carried[BLOCKS[block].yields] += BLOCKS[block].yield_count
	return result

# "against" leads to the block that the player aimed at.
func place(cell: Vector3i, block: int, against: Vector3i = Vector3i.DOWN) -> CairnWorld.EditResult:
	var before := block_at(cell)
	if carried[block] <= 0 or not BLOCKS[before].loose:
		return CairnWorld.EDIT_CHANGED
	var result := blocks.try_edit(terrain, cell, before, form_for(cell, block, against)) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		carried[block] -= 1
	return result

# Some blocks need ground below them, some a block to hang from and some a wall.
func has_support(cell: Vector3i, block: int) -> bool:
	return blocks.has_support(terrain, cell, block)

# What a block looks like in this place. A stalagmite put under a ceiling hangs, cocoa
# turns to the first side where there is something to cling to, and a torch leans on
# the wall that the player aimed at.
func form_for(cell: Vector3i, block: int, against: Vector3i = Vector3i.DOWN) -> int:
	if block == TORCH:
		if against in SIDES and has_support(cell, TORCH + 1 + SIDES.find(against)): return TORCH + 1 + SIDES.find(against)
		if has_support(cell, TORCH): return TORCH
	if BLOCKS[block].clings_to >= 0 or block == TORCH:
		var first: int = TORCH + 1 if block == TORCH else block - BLOCKS[block].clings_to
		for side: int in range(4):
			if has_support(cell, first + side): return first + side
		return block
	var hanging: int = BLOCKS[block].hangs_as
	return hanging if hanging != 0 and not has_support(cell, block) and has_support(cell, hanging) else block

# Lets liquids run and sand fall, and gives the player what has lost its hold.
func live(delta: float) -> void:
	blocks.pass_time(terrain, delta)
	for block: int in blocks.take_loose(): carried[block] += 1
	_show_falling()

# Brings everything that falls to its end at once, before the player leaves.
func settle() -> void:
	blocks.settle(terrain)
	for block: int in blocks.take_loose(): carried[block] += 1
	_show_falling()

func _show_falling() -> void:
	var gone := falling.duplicate()
	for item: Array in blocks.get_falling():
		if not falling.has(item[0]):
			var look := [item[1], blocks.get_light(terrain, Vector3i(item[2].floor()))]
			if not shapes.has(look): shapes[look] = CairnMesher.make_block(look[0], look[1])
			var shown := MeshInstance3D.new()
			shown.mesh = shapes[look]
			shown.material_override = materials[0]
			add_child(shown)
			falling[item[0]] = shown
		falling[item[0]].position = item[2]
		gone.erase(item[0])
	for number: int in gone:
		falling[number].queue_free()
		falling.erase(number)

# The number of the first block with this name.
static func _find(name: String) -> int:
	for block: int in range(BLOCKS.size()):
		if BLOCKS[block].name == name: return block
	return AIR

static func explain(result: CairnWorld.EditResult) -> String:
	match result:
		CairnWorld.EDIT_TOO_DETAILED: return "This area is too detailed. Try a simpler shape."
		CairnWorld.EDIT_FULL: return "Too much is waiting to be saved"
		CairnWorld.EDIT_OUTSIDE: return "That is the edge of the world"
		CairnWorld.EDIT_NOT_LOADED: return "Still loading"
	return ""
