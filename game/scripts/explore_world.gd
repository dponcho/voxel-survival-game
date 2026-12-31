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
const Items = preload("res://scripts/items.gd")
const Art = preload("res://scripts/explore_art.gd")
const Things = preload("res://scripts/things.gd")
const Store = preload("res://scripts/store.gd")
static var BLOCKS: Array = Items.BLOCKS
static var BIOMES: Array = CairnWorld.list_biomes()
static var TORCH := Items.find("Torch")
static var TABLE := Items.find("Crafting table")
static var ICE := Items.find("Ice")
static var FILM_ALONG_Z := BLOCKS.rfind_custom(_is_called.bind("Nether portal"))
# Whoever picks the berries of a bush or of a vine in a cave leaves the plant.
static var RIPE_BUSH := BLOCKS.find_custom(_is_called.bind("Sweet berry bush"))
static var BUSH := BLOCKS.rfind_custom(_is_called.bind("Sweet berry bush"))
static var RIPE_VINE := BLOCKS.find_custom(_is_called.bind("Glow berries"))
static var VINE := BLOCKS.find_custom(_is_called.bind("Cave vines"))
static var WART := BLOCKS.find_custom(_is_called.bind("Nether wart plant"))
static var BERRIES := Items.find("Sweet berries")
static var GLOW_BERRIES := Items.find("Glow berries")
static var FEEDS_BUSHES: Array = ["Turf", "Snowy turf", "Soil", "Coarse soil", "Rooted soil", "Podzol", "Mycelium", "Moss", "Mud"].map(Items.find)
# The first of the forms of each. They follow each other as in core/blocks.h: four for the
# sides a front can look at, for furnaces then four that burn, and for chests four each for
# the left and for the right half of a wide one.
static var FURNACE := Items.find("Furnace")
static var CHEST := Items.find("Chest")
static var VAULT := Items.find("Ender chest")
const TO_THE_RIGHT: Array[int] = [3, 2, 0, 1] # Of somebody who looks at a front on each side.
const DOOR_HALF := 16 # The upper halves of doors have numbers so much higher.

var terrain := VoxelTerrain.new()
var blocks: CairnWorld
var tool: VoxelTool
var viewer := VoxelViewer.new()
var bounds: AABB
var art: Art
var things: Things
var stores: Dictionary # What is in chests and furnaces, by place.
var touched: Dictionary # Places of those that may differ from what the file has.
var fires := {} # Places of the furnaces that are at work.
var fire_clock := 0.0
var falling := {} # The blocks on their way down, as they are drawn, by their numbers.
var shapes := {} # The meshes for them, by block and light.

func _init(from: CairnWorld, drawn_with: Art, contents: Dictionary = {}, unsaved: Dictionary = {}) -> void:
	blocks = from
	art = drawn_with
	stores = contents
	touched = unsaved
	for cell: Vector3i in stores: if stores[cell].is_furnace() and stores[cell].is_at_work(): fires[cell] = true
	bounds = blocks.get_world_bounds()
	things = Things.new(art)

static func _is_called(block: Dictionary, name: String) -> bool:
	return block.name == name

# One of the three worlds in a file. Without a file it lasts until the player leaves.
static func make(dimension: CairnWorld.Dimension, save: CairnSave) -> CairnWorld:
	var made := CairnWorld.new()
	made.dimension = dimension
	if save == null: made.world_seed = SEED
	else: made.save = save
	return made

func _ready() -> void:
	var mesher := CairnMesher.new()
	mesher.materials = art.materials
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
	add_child(things)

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

# Breaks a block with what is in the player's hand, or changes nothing at all and says why.
# What it leaves pops out of it in the same moment, so that a saved world always has either
# the one or the other.
func mine(cell: Vector3i, block: int, held: int = AIR) -> CairnWorld.EditResult:
	var result := blocks.try_edit(terrain, cell, block, _left_by(cell, block)) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		blocks.harvest(cell, block, held)
		blocks.burst(terrain, cell, block)
		if is_store(block): _spill(cell, block)
	return result

# Plants in water leave the water, and ice melts if it lies on something.
func _left_by(cell: Vector3i, block: int) -> int:
	var below: Dictionary = BLOCKS[block_at(cell + Vector3i.DOWN)]
	if BLOCKS[block].grows_in_water or (block == ICE and blocks.dimension != CairnWorld.NETHER and (below.solid or below.level > 0)):
		return WATER if BLOCKS[block_at(cell + Vector3i.UP)].water else WATER_TOP
	return AIR

# Puts a block that the player carries into the world, or changes nothing and says why. The
# player pays for it. "against" leads to the block they aimed at, and "facing" is the side
# on which they stand, counted as in SIDES. "point" is where exactly they aimed: slabs and
# stairs go by that. A chest joins one beside it that looks the same way, unless it is to stay alone.
func place(cell: Vector3i, item: int, against: Vector3i = Vector3i.DOWN, facing: int = 3, alone: bool = false, point: Vector3 = Vector3.INF) -> CairnWorld.EditResult:
	var before := block_at(cell)
	var form := form_for(cell, item, against, facing, point)
	if not BLOCKS[before].loose and not is_filled_up(before, form): return CairnWorld.EDIT_CHANGED
	var beside := cell
	if item == CHEST and not alone:
		for half: int in [1, 2]: # The left one, and then the right one.
			var other := cell + SIDES[TO_THE_RIGHT[facing] ^ (half - 1)]
			if beside == cell and block_at(other) == CHEST + facing:
				form = CHEST + 4 * half + facing
				beside = other
	if form == before: return CairnWorld.EDIT_CHANGED
	if is_half(form):
		# The other half comes first. If the bed or the door does not fit, nothing of it stays.
		beside = place_of_half(cell, form)
		var there := block_at(beside)
		if not BLOCKS[there].loose or not is_loaded(AABB(Vector3(beside), Vector3.ONE)) or not bounds.has_point(beside): return CairnWorld.EDIT_CHANGED
		var first := blocks.try_edit(terrain, beside, there, form + (4 if is_bed(form) else DOOR_HALF)) as CairnWorld.EditResult
		if first != CairnWorld.EDIT_DONE: return first
		var second := _insist(cell, form)
		if second != CairnWorld.EDIT_DONE: _insist(beside, there)
		return second
	var result := blocks.try_edit(terrain, cell, before, form) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE and beside != cell: _insist(beside, CHEST + 12 - (form - facing - CHEST) + facing)
	return result

# Takes a block away, and nothing is left of it.
func remove(cell: Vector3i) -> void:
	_insist(cell, AIR)

# Takes the berries off a plant that bears some and leaves the plant. They pop out in the
# same moment.
func pick(cell: Vector3i, block: int) -> CairnWorld.EditResult:
	if block != RIPE_BUSH and block != RIPE_VINE: return CairnWorld.EDIT_CHANGED
	var result := blocks.try_edit(terrain, cell, block, BUSH if block == RIPE_BUSH else VINE) as CairnWorld.EditResult
	if result == CairnWorld.EDIT_DONE:
		blocks.drop(BERRIES if block == RIPE_BUSH else GLOW_BERRIES, randi_range(2, 3) if block == RIPE_BUSH else 1, 0, Vector3(cell) + Vector3(randf_range(0.3, 0.7), randf_range(0.3, 0.7), randf_range(0.3, 0.7)), Vector3(randf_range(-0.05, 0.05), 0.2, randf_range(-0.05, 0.05)), 10)
	return result

# The first solid block from a point on, along a line. Empty if there is none (see CairnWorld.look).
func find_wall(from: Vector3, way: Vector3) -> Array:
	return blocks.look(terrain, from, way, true)

# Whether somebody fits into this cell and the one above, with nothing solid or wet in them.
func has_room(cell: Vector3i) -> bool:
	return [cell, cell + Vector3i.UP].all(func(at: Vector3i) -> bool: return not BLOCKS[block_at(at)].solid and BLOCKS[block_at(at)].level == 0)

# Whether somebody can stand there without being hurt.
func is_safe(cell: Vector3i, eyes_m: float) -> bool:
	return BLOCKS[block_at(cell + Vector3i.DOWN)].full and has_room(cell) and blocks.feel(terrain, standing_on(cell) + Vector3.DOWN * 0.05, eyes_m, true) == 0

# The nearest place around a cell where somebody can stand without being hurt. The cell
# itself comes first, and then the highest ground around it. Null if there is none.
func find_footing(around: Vector3i, eyes_m: float) -> Variant:
	if is_safe(around, eyes_m): return around
	for ring: int in range(13):
		for z: int in range(-ring, ring + 1): for x: int in range(-ring, ring + 1):
			if maxi(absi(x), absi(z)) != ring: continue
			var cell := around + Vector3i(x, 24, z)
			while cell.y > around.y - 24 and not BLOCKS[block_at(cell + Vector3i.DOWN)].solid and BLOCKS[block_at(cell + Vector3i.DOWN)].level == 0: cell.y -= 1
			if is_safe(cell, eyes_m): return cell
	return null

# A change that belongs to another one, which has been made already. It only ever has to
# wait for the moment in which the terrain worker reads this place.
func _insist(cell: Vector3i, after: int) -> CairnWorld.EditResult:
	if block_at(cell) == after: return CairnWorld.EDIT_DONE
	var result := CairnWorld.EDIT_BUSY
	while result == CairnWorld.EDIT_BUSY:
		result = blocks.try_edit(terrain, cell, block_at(cell), after) as CairnWorld.EditResult
		if result == CairnWorld.EDIT_BUSY: OS.delay_usec(50)
	return result

# ---- Beds, doors and slabs ------------------------------------------------

static func is_bed(block: int) -> bool:
	return BLOCKS[block].bed >= 0

# Whether it is half of something that stands in two cells.
static func is_half(block: int) -> bool:
	return is_bed(block) or BLOCKS[block].is_door

# Where its other half is, or belongs.
static func place_of_half(cell: Vector3i, block: int) -> Vector3i:
	if BLOCKS[block].is_door: return cell + (Vector3i.UP if BLOCKS[block].form < DOOR_HALF else Vector3i.DOWN)
	var lies: int = BLOCKS[block].bed
	return cell + SIDES[lies % 4] * (1 if lies < 4 else -1)

# Whether the second of two slabs has come to the first.
static func is_filled_up(before: int, after: int) -> bool:
	if BLOCKS[before].snow > 0 and BLOCKS[after].snow == BLOCKS[before].snow + 1: return true
	return BLOCKS[before].is_slab and BLOCKS[after].full and not BLOCKS[before].full and BLOCKS[before].item == BLOCKS[after].item

# ---- Chests and furnaces --------------------------------------------------

static func is_furnace(block: int) -> bool:
	return block >= FURNACE and block < FURNACE + 8

static func is_chest(block: int) -> bool:
	return block >= CHEST and block < CHEST + 12

# All ender chests have the same things in them, which belong to the player.
static func is_vault(block: int) -> bool:
	return block >= VAULT and block < VAULT + 4

static func is_store(block: int) -> bool:
	return is_furnace(block) or is_chest(block) or BLOCKS[block].loot

# What is in a chest that nobody has opened yet is a matter of luck, but always the same for the same place.
func _fill(cell: Vector3i, block: int) -> void:
	var store := Store.new(Store.CHEST_SLOTS)
	store.cell = cell
	store.slots.assign(CairnItems.fill_chest(block, blocks.world_seed, cell))
	stores[cell] = store
	touched[cell] = true

# Whoever opens one finds an ordinary chest. The file gets both in one step, so nobody finds anything twice.
func _unlock(cell: Vector3i) -> void:
	var block := block_at(cell)
	if not BLOCKS[block].loot or _insist(cell, CHEST + BLOCKS[block].front) != CairnWorld.EDIT_DONE: return
	_fill(cell, block)

# What is in the chest or furnace at a place.
func store_at(cell: Vector3i) -> Store:
	if not stores.has(cell): stores[cell] = Store.new(Store.CHEST_SLOTS if is_chest(block_at(cell)) else Store.OUTPUT + 1)
	stores[cell].cell = cell
	return stores[cell]

# Somebody has moved something in it.
func touch(store: Store) -> void:
	store.changed = true
	touched[store.cell] = true
	if store.is_furnace() and store.is_at_work(): fires[store.cell] = true

# The place of the other half of a wide chest, or the same place.
func other_half(cell: Vector3i, block: int) -> Vector3i:
	var half := (block - CHEST) / 4
	if not is_chest(block) or half == 0: return cell
	var facing := (block - CHEST) % 4
	var other := cell + SIDES[TO_THE_RIGHT[facing] ^ (half - 1)]
	return other if block_at(other) == CHEST + 4 * (3 - half) + facing else cell

# Everything that opens with a chest or furnace, the left half of a wide chest first.
# Nothing if something solid lies on the lid.
func open_stores(cell: Vector3i) -> Array:
	if BLOCKS[block_at(cell + Vector3i.UP)].full: return []
	_unlock(cell)
	var block := block_at(cell)
	if is_furnace(block): return [store_at(cell)]
	var other := other_half(cell, block)
	for each: Vector3i in [cell, other]: if BLOCKS[block_at(each + Vector3i.UP)].full: return []
	if other == cell: return [store_at(cell)]
	return [store_at(cell), store_at(other)] if (block - CHEST) / 4 == 1 else [store_at(other), store_at(cell)]

# A chest or furnace has been broken. Everything in it falls out, and of a wide chest the
# other half stays.
func _spill(cell: Vector3i, block: int) -> void:
	if BLOCKS[block].loot: _fill(cell, block)
	if stores.has(cell):
		for stack: Vector3i in stores[cell].slots:
			if stack.y > 0: blocks.drop(stack.x, stack.y, stack.z, Vector3(cell) + Vector3(randf_range(0.2, 0.8), randf_range(0.2, 0.6), randf_range(0.2, 0.8)), Vector3(randf_range(-0.05, 0.05), 0.2, randf_range(-0.05, 0.05)), 10)
		stores.erase(cell)
		fires.erase(cell)
		touched[cell] = true
	var other := other_half(cell, block)
	if other != cell: _insist(other, CHEST + (block - CHEST) % 4)

# Lets the furnaces burn, 20 times a second. Their fronts show whether they do.
func _tend_fires(delta: float) -> void:
	fire_clock = minf(fire_clock + delta * 20, 3)
	while fire_clock >= 1:
		fire_clock -= 1
		for cell: Vector3i in fires.keys():
			if not is_loaded(AABB(Vector3(cell), Vector3.ONE)): continue
			var store: Store = stores[cell]
			store.tick()
			touched[cell] = true
			var block := block_at(cell)
			if is_furnace(block): _insist(cell, FURNACE + (block - FURNACE) % 4 + (4 if store.burns > 0 else 0))
			if not store.is_at_work(): fires.erase(cell)

# Whether something in the chests and furnaces of a world has changed since the last handover.
static func has_news(contents: Dictionary, unsaved: Dictionary) -> bool:
	return unsaved.keys().any(func(cell: Vector3i) -> bool: return not contents.has(cell) or contents[cell].changed)

# What has to be written with the next handover, as texts by the numbers the file has for
# these places. Empty chests need no text. "forget_news" has to follow once it is handed over.
static func describe_stores(dimension: int, contents: Dictionary, unsaved: Dictionary) -> Dictionary:
	var texts := {}
	for cell: Vector3i in unsaved: texts[CairnSave.store_key(dimension, cell)] = "" if not contents.has(cell) or contents[cell].is_empty() else contents[cell].describe()
	return texts

static func forget_news(contents: Dictionary, unsaved: Dictionary) -> void:
	for cell: Vector3i in unsaved: if contents.has(cell): contents[cell].changed = false
	unsaved.clear()

# What the file knows about one of the worlds.
static func read_stores(save: CairnSave, dimension: CairnWorld.Dimension) -> Dictionary:
	var found := {}
	var texts := save.read_stores(dimension) if save != null else {}
	for cell: Vector3i in texts:
		var store := Store.restore(texts[cell])
		if store != null: found[cell] = store
	return found

# Some blocks need ground below them, some a block to hang from and some a wall. Berries only
# grow on soil. Elsewhere the player would rather eat them. The halves of a bed hold each other,
# and a door stands on whatever a torch can stand on.
func has_support(cell: Vector3i, block: int) -> bool:
	if BLOCKS[block].is_door: block = TORCH
	return is_bed(block) or blocks.has_support(terrain, cell, block) and (block != BUSH or block_at(cell + Vector3i.DOWN) in FEEDS_BUSHES)

# What a block looks like in this place. A stalagmite put under a ceiling hangs, cocoa
# turns to the first side where there is something to cling to, a torch leans on the wall
# that the player aimed at, and what has a front turns it to them. What houses are built from
# has rules of its own (see core/building.h).
func form_for(cell: Vector3i, block: int, against: Vector3i = Vector3i.DOWN, facing: int = 3, point: Vector3 = Vector3.INF) -> int:
	if BLOCKS[block].is_built: return blocks.form_placed(terrain, cell, block, -against, point if point != Vector3.INF else Vector3(cell) + Vector3(0.5, 0, 0.5), facing)
	if BLOCKS[block].front >= 0: return block - BLOCKS[block].front + facing
	if is_bed(block): return block + (facing ^ 1) # The head is on the far side.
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

# Lets liquids run, sand fall, things lie about and creatures live. "eye" is where the player sees from, and
# "to" where things fly that they pick up. "ahead" is where they look.
func live(delta: float, eye: Vector3, to: Vector3, ahead: Vector3) -> void:
	blocks.pass_time(terrain, delta)
	# What was in chests and furnaces that something has torn apart falls out.
	for ruin: Array in blocks.take_ruins(): _spill(ruin[0], ruin[1])
	_tend_fires(delta)
	_show_falling()
	things.show_all(blocks, eye, to, ahead)

# Brings everything that falls to its end at once, before the player leaves.
func settle() -> void:
	blocks.settle(terrain)
	_show_falling()

func _show_falling() -> void:
	var gone := falling.duplicate()
	for item: Array in blocks.get_falling():
		if not falling.has(item[0]):
			var look := [item[1], blocks.get_light(terrain, Vector3i(item[2].floor()))]
			if not shapes.has(look): shapes[look] = CairnMesher.make_block(look[0], look[1])
			var shown := MeshInstance3D.new()
			shown.mesh = shapes[look]
			shown.material_override = art.materials[0]
			add_child(shown)
			falling[item[0]] = shown
		var body: MeshInstance3D = falling[item[0]]
		body.position = item[2]
		if item.size() == 4:
			# The fuse flashes faster as it runs down. Keep just two shapes.
			var left: int = item[3]
			var light := Vector2i(15, 15) if (left / (3 if left < 20 else 6)) % 2 else Vector2i(7, 3)
			var key := [item[1], light]
			if not shapes.has(key): shapes[key] = CairnMesher.make_block(item[1], light)
			body.mesh = shapes[key]
			var size := 0.97 + 0.16 * pow(maxf(0, 1 - left / 10.0), 2)
			body.scale = Vector3.ONE * size
			body.position += Vector3.ONE * (0.5 - size * 0.5)
		gone.erase(item[0])
	for number: int in gone:
		falling[number].queue_free()
		falling.erase(number)

static func explain(result: CairnWorld.EditResult) -> String:
	match result:
		CairnWorld.EDIT_TOO_DETAILED: return "This area is too detailed. Try a simpler shape."
		CairnWorld.EDIT_FULL: return "Too much is waiting to be saved"
		CairnWorld.EDIT_OUTSIDE: return "That is the edge of the world"
		CairnWorld.EDIT_NOT_LOADED: return "Still loading"
	return ""
