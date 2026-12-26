extends RefCounted

# What the player aims at: a block, and where their look meets it.
var position: Vector3i # The cell of the block,
var previous_position: Vector3i # and the one before the side that they see.
var point: Vector3 # Where exactly.
var distance: float

# From the answer of CairnWorld.look() for a line of this length. Null if there is nothing.
static func from(found: Array, length: float) -> RefCounted:
	if found.is_empty(): return null
	var aim := new()
	aim.position = found[0]
	aim.previous_position = found[0] + found[1]
	aim.point = found[2]
	aim.distance = found[3] * length
	return aim
