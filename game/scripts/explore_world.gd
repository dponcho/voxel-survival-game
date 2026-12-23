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

var terrain := VoxelTerrain.new()
var blocks: CairnWorld
var tool: VoxelTool
var viewer := VoxelViewer.new()
var bounds: AABB
var carried: Array[int] # How many of each block the player has, by its number.
var materials: Array[Material]
var loose_ends: Array[Vector3i] = [] # Cells around a mined block, where something may have lost its hold.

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
	var result := blocks.try_edit(terrain, cell, block, _left_behind(cell)) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		if not BLOCKS[block].loose: carried[BLOCKS[block].yields] += 1
		for beside: Vector3i in [Vector3i.UP, Vector3i.DOWN] + SIDES: loose_ends.append(cell + beside)
	return result

func place(cell: Vector3i, block: int) -> CairnWorld.EditResult:
	var before := block_at(cell)
	if carried[block] <= 0 or not BLOCKS[before].loose:
		return CairnWorld.EDIT_CHANGED
	var result := blocks.try_edit(terrain, cell, before, form_for(cell, block)) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		carried[block] -= 1
	return result

# Water runs into a hole beside or below it.
func _left_behind(cell: Vector3i) -> int:
	var above := block_at(cell + Vector3i.UP)
	for side: Vector3i in [Vector3i.UP] + SIDES:
		if BLOCKS[block_at(cell + side)].water: return WATER_TOP if above == AIR else WATER
	return AIR

# Some blocks need ground below them, some a block to hang from and some a wall. A
# branch can also hold on to one beside it that has something below.
func has_support(cell: Vector3i, block: int) -> bool:
	if BLOCKS[block].clings_to >= 0:
		if BLOCKS[block_at(cell + SIDES[BLOCKS[block].clings_to])].solid: return true
		var holds := block_at(cell + Vector3i.UP) # Vines also hang down from a block or from each other.
		return BLOCKS[block].trails and (BLOCKS[holds].trails or BLOCKS[holds].solid)
	if BLOCKS[block].hangs:
		var above: Dictionary = BLOCKS[block_at(cell + Vector3i.UP)]
		return above.solid or above.hangs
	if not BLOCKS[block].needs_ground: return true
	var below := block_at(cell + Vector3i.DOWN)
	if BLOCKS[below].solid or (below == block and BLOCKS[block].stacks) or (BLOCKS[below].water and BLOCKS[block].floats): return true
	return BLOCKS[block].branches and SIDES.any(func(side: Vector3i) -> bool:
		return BLOCKS[block_at(cell + side)].branches and BLOCKS[block_at(cell + side + Vector3i.DOWN)].solid)

# What a block looks like in this place. A stalagmite put under a ceiling hangs, and
# cocoa turns to the first side where there is something to cling to.
func form_for(cell: Vector3i, block: int) -> int:
	if BLOCKS[block].clings_to >= 0:
		var first: int = block - BLOCKS[block].clings_to
		for side: int in range(4):
			if has_support(cell, first + side): return first + side
		return block
	var hanging: int = BLOCKS[block].hangs_as
	return hanging if hanging != 0 and not has_support(cell, block) and has_support(cell, hanging) else block

# What lost its hold comes loose, one block after the other.
func tidy() -> void:
	while not loose_ends.is_empty():
		var cell: Vector3i = loose_ends[0]
		var block := block_at(cell)
		var falls := not has_support(cell, block)
		if falls and mine(cell, block) == CairnWorld.EDIT_BUSY: return
		loose_ends.erase(cell)
		if falls: return

# Before the player leaves: all at once.
func tidy_everything() -> void:
	while not loose_ends.is_empty(): tidy()

static func explain(result: CairnWorld.EditResult) -> String:
	match result:
		CairnWorld.EDIT_TOO_DETAILED: return "This area is too detailed. Try a simpler shape."
		CairnWorld.EDIT_FULL: return "Too much is waiting to be saved"
		CairnWorld.EDIT_OUTSIDE: return "That is the edge of the world"
		CairnWorld.EDIT_NOT_LOADED: return "Still loading"
	return ""
