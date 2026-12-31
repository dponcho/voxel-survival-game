extends Node

# Moves stones between the world, the ground, the bag and two chests, and saves all the
# time, until tools/ci/save_check.py ends the game by force in the middle of it. Now and then
# the player dies, everything falls out, and they come back. A flock of sheep falls asleep and
# wakes up again, and a breastplate is put on and off. Every start counts all of it first.
# Nothing may be lost or doubled, and nothing that was reported as saved may be missing. A
# pickaxe that wears with every move counts the moves, and is saved with them. Old chests are
# opened for the first time, one by one: each is either still closed, or open and full. Some of
# the stones lie in the ender chest, which belongs to the player.
const Explore = preload("res://scripts/explore.gd")
const World = preload("res://scripts/explore_world.gd")
const Worlds = preload("res://scripts/worlds.gd")
const Items = preload("res://scripts/items.gd")
const Store = preload("res://scripts/store.gd")
const STONES := 600
const ACROSS := 40 # So wide that they lie in several columns of the file.
const LAYERS := 3
const HEIGHT := 60 # Above the player, where nothing grows. The player never moves.
const EXHIBIT := Vector3i(0, 10, 0) # From the corner of the stones.
const YARD := Vector3i(0, 20, 0) # The same, for what houses are built from.
const VILLAGE := Vector3i(0, 10, 20) # And for old chests, a field and somebody who lives there.
const FINDS := 30
const TREASURES := 5 # And chests from strongholds, fortresses and the End, in a row beside them.
const JEWEL := 3 # In this slot of the ender chest lie diamonds that nobody touches.
const CHESTS: Array[Vector3i] = [Vector3i(-2, 1, -2), Vector3i(ACROSS + 1, 1, ACROSS + 1)] # The same.
const COUNTER_SLOT := 35
const FLOCK := Vector3i(ACROSS / 2, 10, 2) # Where the first sheep stands, also from the corner.
const SHEEP := 12
const COLOUR := 9 # No sheep has this one by nature.
const DAY := 4
const LIFE := {"health": 13, "hunger": 11, "saturation": 0} # With so little hunger points nothing changes by itself.
var game: Explore
var corner: Vector3i
var cobble := Items.find("Cobblestone")
var pickaxe := Items.find("Diamond pickaxe")
var plate := Items.find("Diamond chestplate")

func _ready() -> void:
	_run.call_deferred()

# Not held back until there is more to print, as the output for ordinary text may be.
func _say(what: String, value: Variant) -> void:
	printerr("CAIRN_%s=%s" % [what, JSON.stringify(value)])

func _run() -> void:
	var title := get_parent()
	var worlds := Worlds.list()
	Explore.populated = false # Nobody else comes, to be counted or to hurt the player.
	title.play(worlds[0].folder if not worlds.is_empty() else Worlds.create("Save check", World.SEED, [], true))
	game = title.session
	if not is_instance_valid(game):
		_say("SAVE", {"problem": title.worlds.problem})
		get_tree().quit(1)
		return
	game.scripted = true
	game.world.blocks.minds = false # The sheep stay where they are.
	while game.hud.loading: await get_tree().process_frame
	corner = Vector3i(game.player.floor()) + Vector3i(-ACROSS / 2, HEIGHT, -ACROSS / 2)
	var finishing := "--finish" in OS.get_cmdline_user_args()
	if not finishing and game.world.block_at(corner + EXHIBIT) != World.WOOD:
		await _build(corner + EXHIBIT)
		await _build_portal(corner + EXHIBIT + Vector3i(36, 1, 3))
		await _build_yard(corner + YARD)
		for chest: Vector3i in CHESTS: await _put(corner + chest, World.CHEST)
		for number: int in range(SHEEP):
			var under := corner + FLOCK + Vector3i(number % 6 * 2, 0, number / 6 * 2)
			await _put(under, World.STONE)
			game.world.blocks.use_on(game.world.terrain, game.world.blocks.add_creature(2, Vector3(under) + Vector3(0.5, 1, 0.5)), Items.find("White dye") + COLOUR)
		await _build_village(corner + VILLAGE)
		game.vault.slots[JEWEL] = Vector3i(Items.find("Diamond"), 9, 0)
		game.bag.worn[1] = Vector3i(plate, 1, 0)
		game.bag.slots[COUNTER_SLOT] = Vector3i(pickaxe, 1, 0)
		game.bag.add(Vector3i(cobble, STONES, 0))
		game.survival.life.restore(LIFE)
	# Worlds from before there were tools count their moves in soil, and have stone.
	_say("SAVE", {"stones": _count_stones(), "expected": STONES, "moves": maxi(_count_moves(), game.bag.count(World.SOIL)),
		"life": [int(game.survival.life.get_health()), game.survival.life.get_hunger()],
		"land": _sum_up(), "message": game.hud.message, "exhibit": _sum_up_exhibit(corner + EXHIBIT), "chest": _describe_chest(corner + EXHIBIT),
		"day": int(game.day_seconds / game.Heavens.DAY_SECONDS), "torches": game.bag.count(World.TORCH),
		"sheep": game.world.blocks.count_all(2, COLOUR), "plates": game.bag.count(plate) + _count_lying(plate), "portals": _count_portals(),
		"house": _sum_up_yard(corner + YARD), "finds": _count_finds(), "treasures": _count_treasures(), "vault": str(game.vault.slots[JEWEL]), "field": _sum_up_field(corner + VILLAGE), "people": str(game.world.blocks.list_homes()),
		"missing": game.probe.missing_terrain(game.world.terrain, game.camera).missing})
	if finishing:
		title.propagate_notification(NOTIFICATION_WM_CLOSE_REQUEST)
		return
	var trouble := ""
	var handed := 0
	while true:
		for turn: int in range(12): _move()
		if not game.lies_dead:
			if randi() % 150 == 0: game.survival.life.restore({"health": 0})
		elif randi() % 8 == 0:
			game.come_back()
			game.survival.life.restore(LIFE)
		if randi() % 40 == 0: game.world.blocks.leave_creatures() # They wake up again one after the other.
		if randi() % 20 == 0 and not game.lies_dead: _change_clothes()
		if randi() % 12 == 0: game.world.open_stores(corner + VILLAGE + Vector3i(randi() % FINDS, 0, 0))
		if randi() % 60 == 0: game.world.open_stores(corner + VILLAGE + Vector3i(randi() % TREASURES, 0, 2))
		# This only succeeds once everything handed over before is in the file.
		if game._hand_over():
			_say("SAVED", handed)
			handed = maxi(_count_moves(), 0)
		if game.save.get_error() != trouble:
			trouble = game.save.get_error()
			_say("TROUBLE", trouble)
		await get_tree().process_frame

# How often the pickaxe has been used, wherever it is. Below 0 there is none.
func _count_moves() -> int:
	for stack: Vector3i in game.bag.slots: if stack.x == pickaxe: return stack.z
	for heap: Array in game.world.blocks.describe_drops(): if int(heap[0]) == pickaxe: return int(heap[2])
	return -1

func _count_lying(item: int) -> int:
	return game.world.blocks.describe_drops().reduce(func(sum: int, heap: Array) -> int: return sum + (int(heap[1]) if int(heap[0]) == item else 0), 0)

# The breastplate goes on or off, if the player has it.
func _change_clothes() -> void:
	var at := game.bag.slots.find_custom(func(stack: Vector3i) -> bool: return stack.x == plate) if game.bag.worn[1].y == 0 else game.bag.slots.find(Items.NOTHING)
	if at < 0: return
	var there := game.bag.slots[at]
	game.bag.slots[at] = game.bag.worn[1]
	game.bag.worn[1] = there

# Every stone there is, wherever it is at the moment.
func _count_stones() -> int:
	var kinds := [cobble, World.STONE]
	var stones := 0
	for kind: int in kinds: stones += game.bag.count(kind)
	for index: int in range(ACROSS * ACROSS * LAYERS): stones += int(game.world.block_at(corner + _cell(index)) in kinds)
	for heap: Array in game.world.blocks.describe_drops(): if int(heap[0]) in kinds: stones += int(heap[1])
	for cell: Vector3i in game.world.stores: if not _is_find(cell): for stack: Vector3i in game.world.stores[cell].slots: if stack.x in kinds: stones += stack.y
	for stack: Vector3i in game.vault.slots: if stack.x in kinds: stones += stack.y
	return stones

# One of the ways of a stone: into the world and out of it again, up from the ground, or
# between bag and chest.
func _move() -> void:
	var done := false
	match randi() % 5:
		0:
			var at := game.bag.slots.find_custom(func(stack: Vector3i) -> bool: return stack.x == cobble)
			var cell := corner + _cell(randi() % (ACROSS * ACROSS * LAYERS))
			if at >= 0 and game.world.block_at(cell) == World.AIR and game.world.place(cell, cobble) == CairnWorld.EDIT_DONE:
				game.bag.use(at)
				done = true
		1:
			for attempt: int in range(12):
				var cell := corner + _cell(randi() % (ACROSS * ACROSS * LAYERS))
				if game.world.block_at(cell) != cobble: continue
				done = game.world.mine(cell, cobble, pickaxe) == CairnWorld.EDIT_DONE
				break
		2:
			for heap: Array in [] if game.lies_dead else game.world.blocks.find_drops(game.world.bounds):
				var left := game.bag.add(Vector3i(heap[1], heap[2], heap[3]))
				game.world.blocks.take_drop(heap[0], heap[2] - left.y)
				done = true
				if randi() % 3 == 0: break
		3, 4:
			var number := randi() % (CHESTS.size() + 1)
			var store: Store = game.vault if number == CHESTS.size() else game.world.store_at(corner + CHESTS[number])
			var from: Array[Vector3i] = store.slots if randi() % 2 == 0 else game.bag.slots
			var to: Array[Vector3i] = game.bag.slots if from == store.slots else store.slots
			var at := from.find_custom(func(stack: Vector3i) -> bool: return stack.x == cobble)
			var free := to.find(Items.NOTHING)
			if at >= 0 and free >= 0 and not game.lies_dead: # The dead carry nothing.
				to[free] = from[at]
				from[at] = Items.NOTHING
				if store != game.vault: game.world.touch(store)
				done = true
	var counter := game.bag.slots.find_custom(func(stack: Vector3i) -> bool: return stack.x == pickaxe)
	if done and counter >= 0: game.bag.slots[counter].z += 1 # On the ground it does not count.

# One of everything that the file has to keep: water and lava that have run as far as they
# can and down into a hole, torches on the ground and on all sides of a post, blocks that
# are crafted, and a chest and a furnace with something in them. The block of wood at the
# corner comes last, so it is only there if all the rest is.
func _build(at: Vector3i) -> void:
	game.day_seconds = DAY * game.Heavens.DAY_SECONDS
	for x: int in range(1, 17): for z: int in range(9): await _put(at + Vector3i(x, 0, z), World.STONE)
	for trough: Array in [[1, 8, World.WATER_TOP], [4, 4, _number("Lava") + 1]]:
		var z: int = trough[0]
		var end: int = trough[1]
		for x: int in range(1, end + 2):
			for side: int in [-1, 1]: await _put(at + Vector3i(x, 1, z + side), World.STONE)
		for x: int in [1, end + 2]: await _put(at + Vector3i(x, 1, z), World.STONE)
		await _put(at + Vector3i(end, -1, z), World.STONE)
		await _put(at + Vector3i(end, 0, z), World.AIR)
		await _put(at + Vector3i(2, 1, z), trough[2])
	var post := at + Vector3i(13, 1, 4)
	await _put(post, _number("Cobblestone"))
	for side: int in range(4): await _put(post - World.SIDES[side], World.TORCH + 1 + side)
	await _put(at + Vector3i(13, 1, 7), World.TORCH)
	# Every block that is only there because somebody made it, as long as it hangs in the air by itself.
	var made := range(_number("Oak planks"), Items.BLOCKS.size()).filter(func(block: int) -> bool: return Items.BLOCKS[block].full and not Items.BLOCKS[block].name.ends_with("powder"))
	for index: int in range(made.size()): await _put(at + Vector3i(1 + index % 16, 3, index / 16), made[index])
	for part: Array in [[0, "Red bed", 2], [-1, "Red bed", 6], [2, "Blue carpet", 0], [4, "Lime concrete powder", 0]]: await _put(at + Vector3i(15, 1, 2 + part[0]), _number(part[1]) + part[2])
	await _put(at + Vector3i(8, 1, 7), World.CHEST)
	game.world.store_at(at + Vector3i(8, 1, 7)).slots.assign(range(Store.CHEST_SLOTS).map(func(n: int) -> Vector3i: return Vector3i(Items.FIRST + n * 5 % Items.THINGS.size(), 1, n % 7) if n % 4 != 3 else Items.NOTHING))
	game.world.touch(game.world.stores[at + Vector3i(8, 1, 7)])
	await _put(at + Vector3i(10, 1, 7), World.FURNACE)
	game.world.store_at(at + Vector3i(10, 1, 7)).slots.assign([Vector3i(Items.find("Raw iron"), 12, 0), Items.NOTHING, Vector3i(Items.find("Iron ingot"), 3, 0)])
	game.world.touch(game.world.stores[at + Vector3i(10, 1, 7)])
	for tick: int in range(20): await get_tree().physics_frame
	while game.world.blocks.count_motion() > 0: await get_tree().physics_frame
	await _put(at, World.WOOD)

# A frame of obsidian beside it, with a light struck in it.
func _build_portal(at: Vector3i) -> void:
	for i: int in range(-1, 3): for j: int in range(-1, 4): if i in [-1, 2] or j in [-1, 3]: await _put(at + Vector3i(0, j, i), Items.find("Obsidian"))
	game.portals.known[0].append(game.world.blocks.light_portal(game.world.terrain, at))

# Everything that houses are built from, in all its forms: doors that stand on the ground, some of
# them open, ladders around a post, and above them whatever holds in the air by itself.
func _build_yard(at: Vector3i) -> void:
	var needs_more := ["Ladder", "Lantern", "Farmland", "Wheat plant", "Carrot plant", "Potato plant", "Beetroot plant", "Nether wart plant"]
	var forms := range(_number("Oak stairs"), Items.BLOCKS.size()).filter(func(block: int) -> bool: return not Items.BLOCKS[block].is_door and not Items.BLOCKS[block].sapling and not Items.BLOCKS[block].name in needs_more)
	for index: int in range(forms.size()): await _put(at + Vector3i(index % 16, 4 + index / 256, index / 16 % 16), forms[index])
	for x: int in range(9): for z: int in range(9): await _put(at + Vector3i(x, 0, z), World.STONE)
	for number: int in range(16):
		var cell := at + Vector3i(1 + number % 4 * 2, 1, 1 + number / 4 * 2)
		var aside := 0.1 if number / 4 % 2 == 0 else 0.9
		while game.world.place(cell, Items.find("Iron door" if number == 5 else "Oak door"), Vector3i.DOWN, number % 4, false, Vector3(cell) + Vector3(aside, 0, aside)) == CairnWorld.EDIT_BUSY: await get_tree().process_frame
		if number >= 8: game.world.blocks.open_by_hand(game.world.terrain, cell, 0)
	await _put(at + Vector3i(12, 1, 4), World.STONE)
	for side: int in range(4): await _put(at + Vector3i(12, 1, 4) - World.SIDES[side], _number("Ladder") + side)

func _sum_up_yard(at: Vector3i) -> String:
	var blocks := PackedInt32Array()
	for x: int in range(-1, 17): for z: int in range(-1, 17): for y: int in range(0, 9): blocks.append(game.world.block_at(at + Vector3i(x, y, z)))
	return _checksum(blocks)

# Chests of every kind that nobody has opened, a field that is watered and ripe, so that nothing changes there by
# itself, a lantern of each kind, and a villager with a home.
func _build_village(at: Vector3i) -> void:
	for n: int in range(FINDS): await _put(at + Vector3i(n, 0, 0), _old_chest(n))
	for n: int in range(TREASURES): await _put(at + Vector3i(n, 0, 2), _treasure(n))
	for x: int in range(-1, 9): for z: int in range(5, 8): await _put(at + Vector3i(x, 0, z), World.STONE)
	for x: int in range(8): await _put(at + Vector3i(x, -1, 6), World.STONE)
	for x: int in range(8): await _put(at + Vector3i(x, 0, 6), World.WATER_TOP)
	var ripe := [_number("Wheat plant") + 7, _number("Carrot plant") + 7, _number("Potato plant") + 7, _number("Beetroot plant") + 3]
	for x: int in range(8): for z: int in [5, 7]:
		await _put(at + Vector3i(x, 0, z), _number("Farmland") + 1)
		await _put(at + Vector3i(x, 1, z), ripe[(x + z) % 4])
	await _put(at + Vector3i(12, 0, 6), World.STONE)
	await _put(at + Vector3i(12, 1, 6), _number("Lantern"))
	await _put(at + Vector3i(12, -1, 6), _number("Lantern") + 1)
	await _put(at + Vector3i(16, 0, 6), World.STONE)
	game.world.blocks.give_home(game.world.blocks.add_creature(8, Vector3(at) + Vector3(16.5, 1, 6.5)), Vector3i(3, -4, 5))

func _old_chest(n: int) -> int:
	return World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.loot) + n * 7 % 96

# The last blocks among the old chests, a different side of each.
func _treasure(n: int) -> int:
	return World.BLOCKS.rfind_custom(func(block: Dictionary) -> bool: return block.loot) - 4 * n - n % 4

func _is_find(cell: Vector3i) -> bool:
	return cell.x >= corner.x and cell.x < corner.x + FINDS and cell.y == corner.y + VILLAGE.y and cell.z in [corner.z + VILLAGE.z, corner.z + VILLAGE.z + 2]

# How many of the old chests are either closed, with nothing noted about them, or open and full of what luck has put there.
func _count_finds() -> int:
	return _count_whole(FINDS, 0, _old_chest)

func _count_treasures() -> int:
	return _count_whole(TREASURES, 2, _treasure)

func _count_whole(count: int, row: int, kind: Callable) -> int:
	var whole := 0
	for n: int in range(count):
		var cell := corner + VILLAGE + Vector3i(n, 0, row)
		var old: int = kind.call(n)
		var found := game.world.block_at(cell)
		if found == old: whole += int(not game.world.stores.has(cell))
		elif found == World.CHEST + World.BLOCKS[old].front and game.world.stores.has(cell):
			whole += int(Array(game.world.stores[cell].slots) == CairnItems.fill_chest(old, game.world.blocks.world_seed, cell))
	return whole

func _sum_up_field(at: Vector3i) -> String:
	var blocks := PackedInt32Array()
	for x: int in range(-2, 18): for z: int in range(4, 9): for y: int in range(-2, 3): blocks.append(game.world.block_at(at + Vector3i(x, y, z)))
	return _checksum(blocks)

# Those that the world remembers and that are there.
func _count_portals() -> int:
	return game.portals.known[0].filter(func(portal: Array) -> bool: return game.world.blocks.has_portal(game.world.terrain, portal)).size()

func _put(cell: Vector3i, block: int) -> void:
	while game.world.block_at(cell) != block and game.world.blocks.try_edit(game.world.terrain, cell, game.world.block_at(cell), block) == CairnWorld.EDIT_BUSY:
		await get_tree().process_frame

func _number(block: String) -> int:
	return World.BLOCKS.find_custom(func(item: Dictionary) -> bool: return item.name == block)

func _sum_up_exhibit(at: Vector3i) -> String:
	var blocks := PackedInt32Array()
	for x: int in range(-1, 18): for z: int in range(-1, 10): for y: int in range(-2, 4): blocks.append(game.world.block_at(at + Vector3i(x, y, z)))
	return _checksum(blocks)

func _describe_chest(at: Vector3i) -> String:
	var texts: Array = []
	for cell: Vector3i in [at + Vector3i(8, 1, 7), at + Vector3i(10, 1, 7)]: if game.world.stores.has(cell): texts.append(game.world.stores[cell].describe())
	return "\n".join(texts).md5_text().left(16)

# A checksum of the land below the stones, down to the bottom of the world.
func _sum_up() -> String:
	var blocks := PackedInt32Array()
	for x: int in range(0, ACROSS, 3): for z: int in range(0, ACROSS, 3):
		for y: int in range(int(game.world.bounds.position.y), corner.y): blocks.append(game.world.block_at(Vector3i(corner.x + x, y, corner.z + z)))
	return _checksum(blocks)

func _checksum(blocks: PackedInt32Array) -> String:
	var sum := HashingContext.new()
	sum.start(HashingContext.HASH_SHA256)
	sum.update(blocks.to_byte_array())
	return sum.finish().hex_encode().left(16)

func _cell(index: int) -> Vector3i:
	return Vector3i(index % ACROSS, index / (ACROSS * ACROSS), index / ACROSS % ACROSS)
