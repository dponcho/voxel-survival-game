extends RefCounted

# What there is to carry. An item is a number: that of a block, or that of a thing, which
# begin at CairnItems.FIRST_THING. A stack of one kind is a Vector3i: the item, how many,
# and how often a tool was used. Vector3i.ZERO is nothing.
const NOTHING := Vector3i.ZERO
const FIRST := CairnItems.FIRST_THING
static var BLOCKS: Array = CairnWorld.list_blocks()
static var THINGS: Array = CairnItems.list_things()
static var RECIPES: Array = CairnItems.list_recipes()

static func is_block(item: int) -> bool:
	return item < FIRST

static func name_of(item: int) -> String:
	return BLOCKS[item].name if is_block(item) else THINGS[item - FIRST].name

static func stack_size(item: int) -> int:
	return 64 if is_block(item) else THINGS[item - FIRST].stack

# How many blocks a tool lasts. Zero for everything else.
static func uses_of(item: int) -> int:
	return 0 if is_block(item) else THINGS[item - FIRST].uses

# How many points of hunger it takes away. Zero for what nobody eats.
static func food_of(item: int) -> int:
	return 0 if is_block(item) else THINGS[item - FIRST].food

# What else is known about a thing. Nothing for blocks.
static func about(item: int) -> Dictionary:
	return {} if is_block(item) else THINGS[item - FIRST]

# Where it is worn: 0 on the head, then on the body, the legs and the feet. -1 if nobody wears it.
static func worn_on(item: int) -> int:
	return about(item).get("worn_on", -1)

# The number of a thing, or of a block the player can carry.
static func find(name: String) -> int:
	for n: int in range(THINGS.size()): if THINGS[n].name == name: return FIRST + n
	for block: int in range(BLOCKS.size()): if BLOCKS[block].name == name and BLOCKS[block].item == block: return block
	return -1

# Whether two stacks can lie on top of each other.
static func alike(a: Vector3i, b: Vector3i) -> bool:
	return a.x == b.x and a.y > 0 and b.y > 0 and stack_size(a.x) > 1

# A stack as it is written into the file, and read from there. Berries were blocks once, and
# what does not make sense is left out.
static func pack(stack: Vector3i) -> Variant:
	return 0 if stack.y == 0 else [stack.x, stack.y] if stack.z == 0 else [stack.x, stack.y, stack.z]

static func unpack(value: Variant) -> Vector3i:
	if not value is Array or value.size() < 2: return NOTHING
	var item := int(value[0])
	if item > 0 and item < BLOCKS.size(): item = BLOCKS[item].item
	var known := item > 0 and (item < BLOCKS.size() or (item >= FIRST and item < FIRST + THINGS.size()))
	return Vector3i(item, int(value[1]), int(value[2]) if value.size() > 2 else 0) if known and int(value[1]) > 0 else NOTHING
