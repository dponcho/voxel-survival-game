extends RefCounted

# Beds. Whoever lies down in the dark sleeps until the next morning, unless there are
# monsters near or something wakes them. A bed is also where the player comes back to after
# dying. In the other two worlds beds burst.
const World = preload("res://scripts/explore_world.gd")
const Heavens = preload("res://scripts/sky.gd")
const SECONDS := 5.0 # Of falling asleep.
const DARK := 4 # As soon as it is this dark, one can sleep.
const NEAR := Vector2(3, 2) # Farther to the sides and up or down is too far away.
const HUNTERS := Vector3(8, 5, 8) # Nobody sleeps with monsters this near.
const POWER := 5.0 # Of a bed that bursts.
const MORNING := 6.0
const EYES := Vector3(0, 0.75, 0) # Above the pillow.

var game: Node3D
var home: Array = [] # The place of the foot of the player's bed in the overworld. Empty without one.
var seconds := -1.0 # For how long the player has been lying down. Below 0 they are up.
var bed := Vector3i.ZERO # Its head.
var way := 0 # Where that points.
var look := Vector3.ZERO # Where the player looked before.

func _init(of: Node3D) -> void:
	game = of

func is_down() -> bool:
	return seconds >= 0

# From 0 to 1, how much of the world is gone already.
func share() -> float:
	return clampf(seconds / SECONDS, 0, 1)

# The player uses a bed.
func use(cell: Vector3i, block: int) -> void:
	var world: World = game.world
	var other: Vector3i = world.place_of_half(cell, block)
	var lies: int = World.BLOCKS[block].bed
	if world.blocks.dimension != CairnWorld.OVERWORLD:
		for half: Vector3i in [cell, other]: world.remove(half)
		world.blocks.blast(world.terrain, Vector3(other) + Vector3(0.5, 0.5, 0.5), POWER)
		return
	bed = cell if lies >= 4 else other
	way = lies % 4
	var foot := other if lies >= 4 else cell
	var away: Vector3 = (game.player - (Vector3(bed) + Vector3(0.5, 0, 0.5))).abs()
	var from_foot: Vector3 = (game.player - (Vector3(foot) + Vector3(0.5, 0, 0.5))).abs()
	if minf(maxf(away.x, away.z), maxf(from_foot.x, from_foot.z)) > NEAR.x or away.y > NEAR.y: return game.notice("The bed is too far away")
	if [bed, foot].any(func(half: Vector3i) -> bool: return World.BLOCKS[world.block_at(half + Vector3i.UP)].full): return game.notice("There is no room above the bed")
	var is_new := home != [foot.x, foot.y, foot.z]
	home = [foot.x, foot.y, foot.z]
	var middle := Vector3(bed) + Vector3(0.5, 0, 0.5)
	var news := "You will come back here from now on. " if is_new else ""
	if world.blocks.darkness < DARK: game.notice(news + "You can sleep once it gets dark", 4)
	elif game.survival.on and world.blocks.is_crowded(AABB(middle - HUNTERS, HUNTERS * 2), true): game.notice(news + "With monsters this close nobody can sleep", 4)
	else:
		game.stop()
		look = game.camera.rotation
		seconds = 0

func live(delta: float) -> void:
	if not is_down(): return
	seconds += delta
	if not World.is_bed(game.world.block_at(bed)): return get_up()
	if seconds < SECONDS: return
	game.day_seconds = Heavens.next(game.day_seconds, MORNING)
	game.weather.choose(game.Weather.CLEAR)
	get_up()

func get_up() -> void:
	if not is_down(): return
	seconds = -1
	game.camera.rotation = look
	game.camera.position = game.player + Vector3.UP * game.eye_m

# Where the eyes of somebody are who lies there. They look past the foot of the bed.
func pose() -> Transform3D:
	var along := Vector3(World.SIDES[way])
	return Transform3D(Basis.looking_at(-along + Vector3.UP * 0.55), Vector3(bed) + Vector3(0.5, 0, 0.5) + along * 0.1 + EYES)

# After dying: a safe place beside the bed, or on it. Null if the bed is gone or walled in.
func find_footing() -> Variant:
	if home.is_empty(): return null
	var foot := Vector3i(home[0], home[1], home[2])
	var world: World = game.world
	var block := world.block_at(foot)
	if not World.is_bed(block): return null
	var halves: Array[Vector3i] = [foot, world.place_of_half(foot, block)]
	for rise: int in [0, -1, 1]:
		for reach: int in [1, 2]:
			for half: Vector3i in halves:
				for z: int in range(-reach, reach + 1): for x: int in range(-reach, reach + 1):
					var cell := half + Vector3i(x, rise, z)
					if world.is_safe(cell, game.EYE_M): return World.standing_on(cell)
	for half: Vector3i in halves: if world.has_room(half + Vector3i.UP): return Vector3(half) + Vector3(0.5, 0.6, 0.5)
	return null
