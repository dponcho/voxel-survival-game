extends RefCounted

# What the player carries: 36 stacks, and the first nine of them lie under the number keys.
# While the bag is open there may also be something on the mouse pointer and in the
# crafting grid.
const Items = preload("res://scripts/items.gd")
const NOTHING := Items.NOTHING
const SLOTS := 36
const HAND := 9
const GRID := 9

var slots: Array[Vector3i] = []
var held := NOTHING
var grid: Array[Vector3i] = []
# What has no place. In older worlds the player could carry any number of blocks. It moves
# up as soon as there is a free slot.
var rest: Array[Vector3i] = []

func _init() -> void:
	slots.resize(SLOTS)
	grid.resize(GRID)

# Puts a stack where it belongs: on top of others of its kind, beginning with the one in the
# hand, and then into the first free slot. Returns what is left of it.
func add(stack: Vector3i, hand: int = 0) -> Vector3i:
	var order: Array = [hand]
	order.append_array(range(SLOTS))
	stack = pour(stack, slots, order)
	if stack.y > 0:
		for at: int in range(SLOTS):
			if slots[at].y > 0: continue
			slots[at] = Vector3i(stack.x, mini(stack.y, Items.stack_size(stack.x)), stack.z)
			stack.y -= slots[at].y
			if stack.y == 0: break
	return stack if stack.y > 0 else NOTHING

# Tops up the stacks of the same kind in these places of a list. Returns what is left.
static func pour(stack: Vector3i, list: Array[Vector3i], order: Array) -> Vector3i:
	for at: int in order:
		if stack.y == 0: return NOTHING
		if not Items.alike(stack, list[at]): continue
		var more := mini(stack.y, Items.stack_size(stack.x) - list[at].y)
		list[at].y += more
		stack.y -= more
	return stack if stack.y > 0 else NOTHING

# How many of a kind there still is room for.
func room_for(item: int) -> int:
	var room := 0
	for stack: Vector3i in slots:
		if stack.y == 0: room += Items.stack_size(item)
		elif stack.x == item: room += Items.stack_size(item) - stack.y
	return room

# How many of a kind the player has, wherever they are.
func count(item: int) -> int:
	var sum := held.y if held.x == item else 0
	for list: Array[Vector3i] in [slots, grid, rest]:
		for stack: Vector3i in list: if stack.x == item: sum += stack.y
	return sum

# How many things have no place.
func count_rest() -> int:
	return rest.reduce(func(sum: int, stack: Vector3i) -> int: return sum + stack.y, 0)

# Takes so many from one slot.
func use(at: int, amount: int = 1) -> void:
	slots[at].y -= amount
	if slots[at].y <= 0: slots[at] = NOTHING
	settle()

# Wears out the tool in a slot. Returns whether it broke.
func wear(at: int, amount: int) -> bool:
	if amount == 0 or slots[at].y == 0: return false
	slots[at].z += amount
	if slots[at].z < Items.uses_of(slots[at].x): return false
	use(at)
	return true

# What had no place moves up into free slots.
func settle() -> void:
	while not rest.is_empty():
		var before: Vector3i = rest[0]
		rest[0] = add(before)
		if rest[0].y == 0: rest.remove_at(0)
		elif rest[0] == before: return

# Everything that is not in a slot, when the bag is closed or the world is saved.
func loose_ends() -> Array[Vector3i]:
	var found: Array[Vector3i] = []
	if held.y > 0: found.append(held)
	for stack: Vector3i in grid: if stack.y > 0: found.append(stack)
	return found

func is_empty() -> bool:
	return loose_ends().is_empty() and rest.is_empty() and slots.all(func(stack: Vector3i) -> bool: return stack.y == 0)

# Takes out everything there is and leaves the bag empty.
func take_all() -> Array[Vector3i]:
	var all := loose_ends()
	for list: Array[Vector3i] in [slots, rest]: for stack: Vector3i in list: if stack.y > 0: all.append(stack)
	held = NOTHING
	rest.clear()
	for list: Array[Vector3i] in [slots, grid]: list.fill(NOTHING)
	return all

# For the file. What lies on the pointer or in the grid at that moment has no place yet.
func describe() -> Dictionary:
	return {"slots": slots.map(Items.pack), "rest": (loose_ends() + rest).map(Items.pack)}

func restore(saved: Dictionary) -> void:
	for at: int in range(mini(SLOTS, saved.slots.size())): slots[at] = Items.unpack(saved.slots[at])
	for each: Variant in saved.rest: if Items.unpack(each).y > 0: rest.append(Items.unpack(each))
	settle()

# From a world of an earlier version: how many of each block there were, and which of them
# lay under the number keys.
func restore_counts(counts: Dictionary, keys: Array) -> void:
	for at: int in range(mini(HAND, keys.size())):
		var block := int(keys[at])
		var many := int(counts.get(str(block), 0))
		var item: int = Items.BLOCKS[block].item if block > 0 and block < Items.BLOCKS.size() else 0
		if many <= 0 or item == 0 or slots.any(func(stack: Vector3i) -> bool: return stack.x == item): continue
		slots[at] = Vector3i(item, mini(many, 64), 0)
		counts[str(block)] = many - slots[at].y
	for block: String in counts:
		var item: int = Items.BLOCKS[int(block)].item if int(block) > 0 and int(block) < Items.BLOCKS.size() else 0
		if int(counts[block]) > 0 and item != 0: rest.append(Vector3i(item, int(counts[block]), 0))
	settle()
