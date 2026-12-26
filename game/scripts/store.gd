extends RefCounted

# What is in a chest or in a furnace. A furnace also knows how far it has got. It works as in
# Java Edition, 20 times a second, and only while its place is loaded.
const Items = preload("res://scripts/items.gd")
const CHEST_SLOTS := 27
const INPUT := 0
const FUEL := 1
const OUTPUT := 2
const SMELTING_TICKS := 200

var cell := Vector3i.ZERO # Where it stands.
var slots: Array[Vector3i] = []
var burns := 0 # For how many more ticks there is a fire,
var burnt_at_first := 0 # and how many it was when this piece of fuel caught fire.
var done := 0 # Of the ticks that the piece on top needs.
var inside := 0 # The kind of that piece.
var changed := true # Since the world was last saved.

func _init(count: int) -> void:
	slots.resize(count)

func is_furnace() -> bool:
	return slots.size() == OUTPUT + 1

func is_empty() -> bool:
	return burns == 0 and done == 0 and slots.all(func(stack: Vector3i) -> bool: return stack.y == 0)

# Whether the next tick may change anything.
func is_at_work() -> bool:
	return burns > 0 or done > 0 or (slots[FUEL].y > 0 and _can_smelt())

func _can_smelt() -> bool:
	if slots[INPUT].y == 0: return false
	var makes := CairnItems.smelts_into(slots[INPUT].x)
	return makes != 0 and (slots[OUTPUT].y == 0 or (slots[OUTPUT].x == makes and slots[OUTPUT].y < Items.stack_size(makes)))

# One tick of a furnace.
func tick() -> void:
	if slots[INPUT].x != inside:
		inside = slots[INPUT].x
		done = 0
	burns = maxi(burns - 1, 0)
	if burns == 0 and _can_smelt() and slots[FUEL].y > 0 and CairnItems.burns_for(slots[FUEL].x) > 0:
		var fuel := slots[FUEL].x
		burns = CairnItems.burns_for(fuel)
		burnt_at_first = burns
		slots[FUEL].y -= 1
		if slots[FUEL].y == 0: slots[FUEL] = Vector3i(CairnItems.leaves_behind(fuel), int(CairnItems.leaves_behind(fuel) != 0), 0)
		changed = true
	if burns == 0: done = maxi(done - 2, 0)
	elif not _can_smelt(): done = 0
	else:
		done += 1
		if done < SMELTING_TICKS: return
		done = 0
		slots[OUTPUT] = Vector3i(CairnItems.smelts_into(slots[INPUT].x), slots[OUTPUT].y + 1, 0)
		slots[INPUT].y -= 1
		if slots[INPUT].y == 0: slots[INPUT] = Items.NOTHING
		changed = true

# For the file.
func describe() -> String:
	var about := {"slots": slots.map(Items.pack)}
	if is_furnace(): about.fire = [burns, burnt_at_first, done]
	return JSON.stringify(about)

static func restore(text: String) -> RefCounted:
	var saved: Variant = JSON.parse_string(text)
	if not saved is Dictionary or not saved.get("slots") is Array: return null
	var store := new(saved.slots.size())
	for at: int in range(saved.slots.size()): store.slots[at] = Items.unpack(saved.slots[at])
	if saved.has("fire"):
		store.burns = int(saved.fire[0])
		store.burnt_at_first = int(saved.fire[1])
		store.done = int(saved.fire[2])
		store.inside = store.slots[INPUT].x
	store.changed = false
	return store
