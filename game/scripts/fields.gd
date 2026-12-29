extends RefCounted

# What the player does to the land with a hoe, a shovel or bone meal, by the rules of Java
# Edition, and what their feet do to tilled soil. How crops grow stands in core/growing.h.
const World = preload("res://scripts/explore_world.gd")
const Items = preload("res://scripts/items.gd")
const Sounds = preload("res://scripts/sounds.gd")
static var BONE_MEAL := Items.find("Bone meal")
static var SOIL := _block("Soil")
static var FARMLAND := _block("Farmland")
static var PATH := _block("Dirt path")
static var TURF := _block("Turf")
static var GRASS := _block("Grass")
static var HOES := _tools("hoe")
static var SHOVELS := _tools("shovel")
# What a hoe and a shovel make of each block, as long as nothing stands on it.
static var TILLED := {TURF: FARMLAND, SOIL: FARMLAND, PATH: FARMLAND, _block("Coarse soil"): SOIL, _block("Rooted soil"): SOIL}
static var TRODDEN := {TURF: PATH, SOIL: PATH, _block("Coarse soil"): PATH, _block("Rooted soil"): PATH, _block("Podzol"): PATH, _block("Mycelium"): PATH}
# What bone meal makes of some plants at once.
static var GROWN := {GRASS: _block("Tall grass"), _block("Fern"): _block("Large fern"), World.BUSH: World.RIPE_BUSH, World.VINE: World.RIPE_VINE}
static var FLOWERS: Array = ["Dandelion", "Poppy", "Azure bluet", "Oxeye daisy", "Cornflower"].map(_block)
const SPREADS := 128 # Bone meal on turf looks at so many places around it.

var game: Node3D

func _init(of: Node3D) -> void:
	game = of

static func _block(name: String) -> int:
	return World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.name == name)

static func _tools(kind: String) -> Array:
	return ["Wooden ", "Stone ", "Iron ", "Golden ", "Diamond "].map(func(of: String) -> int: return Items.find(of + kind))

# The player uses what is in one of their hands on the land. Returns whether there was anything to do.
func use(at: int) -> bool:
	var item: int = game.bag.slots[at].x
	if game.target == null: return false
	var cell: Vector3i = game.target.position
	var block: int = game.target_block
	if item == BONE_MEAL:
		if not _feed(cell, block): return false
		game.bag.use(at)
	else:
		var into: Dictionary = TILLED if item in HOES else TRODDEN if item in SHOVELS else {}
		if not into.has(block) or game.target.previous_position == cell + Vector3i.DOWN or game.world.block_at(cell + Vector3i.UP) != World.AIR: return false
		if not _change(cell, block, into[block]): return false
		game.ears.block(cell, SOIL)
		game.wear_out(at, 1)
	game.strike_with(at)
	return true

func _change(cell: Vector3i, before: int, after: int) -> bool:
	return game.world.blocks.try_edit(game.world.terrain, cell, before, after) == CairnWorld.EDIT_DONE

func _feed(cell: Vector3i, block: int) -> bool:
	if World.BLOCKS[block].name == World.BLOCKS[World.WART].name: return false # It takes its time.
	if World.BLOCKS[block].sapling:
		if not game.world.blocks.feed_tree(game.world.terrain, cell):
			game.notice("The tree needs room and suitable soil")
			return false
	elif World.BLOCKS[block].crop == 1: # It still grows.
		var next := CairnItems.feed(block)
		if next != block and not _change(cell, block, next): return false
	elif GROWN.has(block): return _change(cell, block, GROWN[block])
	elif block != TURF or game.world.block_at(cell + Vector3i.UP) != World.AIR: return false
	else:
		# Grass and a few flowers come up all around.
		for n: int in range(SPREADS):
			var spot := cell + Vector3i.UP
			for step: int in range(n / 16): spot += Vector3i(randi_range(-1, 1), randi_range(-1, 1) * randi_range(0, 2) / 2, randi_range(-1, 1))
			if game.world.block_at(spot) != World.AIR or game.world.block_at(spot + Vector3i.DOWN) != TURF: continue
			_change(spot, World.AIR, FLOWERS.pick_random() if randi() % 8 == 0 else GRASS)
	game.ears.block(cell, GRASS)
	return true

# Somebody has come down on a block after falling so far.
func land(cell: Vector3i, fallen: float) -> void:
	var onto: int = game.world.block_at(cell)
	if CairnItems.tramples(onto, fallen): _change(cell, onto, SOIL)
