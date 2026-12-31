extends Node

# Plays real sessions through the menu, mouse and keyboard, in the editor and in
# both exported players, and checks what the player would see happen.
const Explore = preload("res://scripts/explore.gd")
const World = preload("res://scripts/explore_world.gd")
const Settings = preload("res://scripts/settings.gd")
const Worlds = preload("res://scripts/worlds.gd")
const Items = preload("res://scripts/items.gd")
const BagScreen = preload("res://scripts/bag_screen.gd")
const Sounds = preload("res://scripts/sounds.gd")
const Ears = preload("res://scripts/ears.gd")
const Materials = preload("res://scripts/materials.gd")
const Part = BagScreen.Part
const NAME := "Cairn é 世界"
var failures: Array[String] = []
var checks := 0
var probe := CairnProbe.new()
var game: Explore

func _ready() -> void:
	_run.call_deferred()

func _expect(ok: bool, label: String) -> void:
	checks += 1
	if not ok: failures.append(label)

func _ticks(count: int) -> void:
	for tick: int in range(count): await get_tree().physics_frame

# At 4x speed several physics ticks may pass before a draw. Observe
# time-sensitive damage and landing events at their actual tick.
func _until(condition: Callable, seconds: float, label: String, each_tick: bool = false) -> bool:
	var deadline := Time.get_ticks_msec() + int(seconds * 1000)
	while not condition.call():
		if Time.get_ticks_msec() > deadline:
			failures.append("Timed out: " + label)
			return false
		if each_tick: await get_tree().physics_frame
		else: await get_tree().process_frame
	return true

func _settled() -> bool:
	return await _until(func() -> bool: return game.world.is_settled(probe), 45, "terrain settles")

# Nothing runs, falls or comes loose any more.
func _still() -> bool:
	await _ticks(10)
	return await _until(func() -> bool: return game.world.blocks.count_motion() == 0, 60, "everything comes to rest")

func _mouse(button: MouseButton, down: bool = true) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = button
	event.pressed = down
	get_viewport().push_input(event)

func _key(code: Key, down: bool) -> void:
	var event := InputEventKey.new()
	event.keycode = code
	event.physical_keycode = code
	event.pressed = down
	Input.parse_input_event(event)
	Input.flush_buffered_events()

func _look(yaw: float, pitch: float) -> void:
	game.camera.rotation = Vector3(pitch, yaw, 0)
	await _ticks(2)

# Presses the button that says this, wherever it is on the screen. "*" stands for any text.
func _press(caption: String) -> bool:
	for button: Button in get_parent().find_children("*", "Button", true, false):
		if button.text.match(caption) and button.is_visible_in_tree() and not button.disabled:
			if button.toggle_mode: button.button_pressed = true
			button.pressed.emit()
			return true
	failures.append("There is no button for " + caption)
	return false

func _playing() -> bool:
	game = get_parent().session
	if not is_instance_valid(game):
		failures.append("The game did not start: " + get_parent().worlds.problem)
		return false
	return await _until(func() -> bool: return not game.hud.loading, 60, "session starts")

func _create(world_name: String, world_seed: String, mode: String) -> bool:
	var fields := get_parent().find_children("*", "LineEdit", true, false).filter(func(field: LineEdit) -> bool: return field.is_visible_in_tree())
	fields[0].text = world_name
	fields[1].text = world_seed
	if mode != "Survival": _press(mode) # That one is chosen already.
	_press("Create")
	return await _playing() and await _until(func() -> bool: return game.grounded, 10, "the player lands")

func _leave() -> void:
	game._pause(true)
	_press("Save and leave")
	await _until(func() -> bool: return get_parent().home.visible, 20, "menu returns")
	_expect(not is_instance_valid(game), "The session is gone after leaving")

func _run() -> void:
	for world: Dictionary in Worlds.list(): Worlds.erase(world.folder)
	Explore.populated = false # Nobody comes by and gets in the way.
	_press("Play")
	if await _create(NAME, "738", "Creative"):
		await _start_checks()
		await _mining_checks()
		await _placing_checks()
		await _bridging_checks()
		await _tree_checks()
		await _drop_checks()
		await _tool_checks()
		await _bag_checks()
		await _crafting_checks()
		await _chest_checks()
		await _furnace_checks()
		await _bucket_checks()
		await _building_checks()
		await _random_checks()
		await _teleport_checks()
		await _walking_checks()
		await _distance_checks()
		await _detail_checks()
		await _return_checks()
		await _plant_checks()
		await _water_checks()
		await _running_checks()
		await _resting_checks()
		await _falling_checks()
		await _light_checks()
		await _cave_checks()
		await _travel_checks()
		await _portal_checks()
		await _eye_checks()
		await _end_checks()
		await _pearl_checks()
		await _vault_checks()
		await _stranger_checks()
		await _guard_checks()
		await _city_checks()
		await _field_checks()
		await _boat_checks()
		await _storm_checks()
		await _living_checks()
		await _find_checks()
		await _village_checks()
		await _harm_checks()
		await _moving_checks()
		await _eating_checks()
		await _creature_checks()
		await _blow_checks()
		await _wound_checks()
		await _bow_checks()
		await _bed_checks()
		await _sound_checks()
		await _saving_checks()
	if failures.is_empty(): await _survival_checks()
	if failures.is_empty(): await _file_checks()
	if failures.is_empty(): await _backup_checks()
	_expect(int(probe.terrain_work().faults) == 0, "The terrain engine reports no faults")
	# The engine lets go of the last sound a moment after it has ended.
	await _until(func() -> bool: return Sounds.main.count_voices() == 0, 10, "the last sound fades")
	await _ticks(10)
	print("CAIRN_EXPLORE=" + JSON.stringify({"checks": checks, "failures": failures, "passed": failures.is_empty()}))
	get_tree().quit(0 if failures.is_empty() else 1)

# How many of an item the player carries, and how many lie around.
func _have(item: int) -> int:
	return game.bag.count(item)

func _lying(item: int) -> int:
	return game.world.blocks.describe_drops().reduce(func(sum: int, heap: Array) -> int: return sum + (int(heap[1]) if int(heap[0]) == item else 0), 0)

# The player has nothing, and nothing lies around.
func _clear_away() -> void:
	for heap: Array in game.world.blocks.find_drops(game.world.bounds, true): game.world.blocks.take_drop(heap[0], 9999)
	game.bag.slots.fill(Items.NOTHING)
	game.bag.worn.fill(Items.NOTHING)

func _edit(cell: Vector3i, block: int) -> CairnWorld.EditResult:
	if game.world.block_at(cell) == block: return CairnWorld.EDIT_DONE
	var result := CairnWorld.EDIT_BUSY
	while result == CairnWorld.EDIT_BUSY:
		result = game.world.blocks.try_edit(game.world.terrain, cell, game.world.block_at(cell), block) as CairnWorld.EditResult
		if result == CairnWorld.EDIT_BUSY: await get_tree().process_frame
	return result

# As the player does it: while the terrain worker reads that place, try again in the next frame.
func _mine(cell: Vector3i, block: int, held: int = 0) -> CairnWorld.EditResult:
	var result := game.world.mine(cell, block, held)
	while result == CairnWorld.EDIT_BUSY:
		await get_tree().process_frame
		result = game.world.mine(cell, block, held)
	return result

func _place(cell: Vector3i, block: int, against: Vector3i = Vector3i.DOWN, facing: int = 3) -> CairnWorld.EditResult:
	var result := game.world.place(cell, block, against, facing)
	while result == CairnWorld.EDIT_BUSY:
		await get_tree().process_frame
		result = game.world.place(cell, block, against, facing)
	return result

# All blocks around a place, to compare them later.
func _copy(middle: Vector3i, reach: int) -> PackedInt32Array:
	var blocks := PackedInt32Array()
	for x: int in range(-reach, reach + 1): for z: int in range(-reach, reach + 1): for y: int in range(-reach, reach + 1): blocks.append(game.world.block_at(middle + Vector3i(x, y, z)))
	return blocks

# A square of turf without anything on it, so that the checks do not depend on
# what happens to grow here. The player stands in its middle.
func _make_lawn(middle: Vector3i, reach: int = 6) -> void:
	for x: int in range(-reach, reach + 1): for z: int in range(-reach, reach + 1):
		var cell := middle + Vector3i(x, 0, z)
		for y: int in range(-3, 5): await _edit(cell + Vector3i(0, y, 0), World.AIR if y >= 0 else (World.TURF if y == -1 else World.SOIL))
	await _settled()
	game.player = World.standing_on(middle)
	game.vertical = 0
	await _ticks(10)

# This and nothing else is in the first slot, and in the hand.
func _choose(item: int, count: int = 1, wear: int = 0) -> void:
	for at: int in range(game.bag.slots.size()): if game.bag.slots[at].x == item: game.bag.slots[at] = Items.NOTHING
	game.bag.slots[0] = Vector3i(item, count, wear)
	_key(KEY_1, true)
	_key(KEY_1, false)

func _start_checks() -> void:
	var spawn := game.world.spawn_point()
	_expect(game.player.distance_to(spawn) < 0.1, "The player starts on the ground at the spawn point")
	_expect(game.world.block_at(Vector3i(spawn.floor()) + Vector3i.DOWN) == World.TURF, "The spawn point is on turf")
	_expect(World.BLOCKS.size() > 80 and World.BLOCKS[World.WOOD].name == "Oak wood" and World.BLOCKS[World.WATER_TOP].water and World.BLOCKS[World.STONE].solid, "The block list is complete")
	for turn: int in range(4):
		await _look(turn * PI / 2, -0.3)
		var view: Dictionary = probe.missing_terrain(game.world.terrain, game.camera)
		_expect(int(view.checked) > 10 and int(view.missing) == 0, "No terrain is missing at the start, direction %d" % turn)
	_expect(game.bag.slots.size() == 37 and (game.bag.slots + game.bag.worn).all(func(stack: Vector3i) -> bool: return stack.y == 0), "A new player has nothing")
	_expect(game.Heavens.clock(game.day_seconds).begins_with("Day 1, 6:"), "The first day begins")
	# The sheet of icons ends with that of the last thing. If it were one short, everything would look like something else.
	var sheet: Image = game.world.art.icons.get_image()
	var last: Rect2 = game.world.art.icon_region(Items.FIRST + Items.THINGS.size() - 1)
	var after: Rect2 = game.world.art.icon_region(Items.FIRST + Items.THINGS.size())
	_expect(not sheet.get_region(Rect2i(last)).is_invisible() and (after.position.y >= sheet.get_height() or sheet.get_region(Rect2i(after)).is_invisible()), "Every thing has its own icon")

func _mining_checks() -> void:
	await _make_lawn(Vector3i(game.world.spawn_point().floor()))
	await _look(0.3, -0.05)
	_expect(game.target == null and not game.marker.visible, "Ground out of reach is not targeted")
	await _look(0.3, -0.8)
	var first: Vector3i = game.target.position
	_expect(game.marker.visible and game.marker.position == Vector3(first), "The outline marks the targeted block")
	var around := _copy(first, 3)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_copy(first, 3) == around and game.hud.message.is_empty(), "An empty hand places nothing (%s)" % game.hud.message)
	_mouse(MOUSE_BUTTON_LEFT)
	await _ticks(20)
	_expect(game.mined > 0.2 and game.mined < 0.6 and game.cracks.visible and game.cracks.position == Vector3(first) and not game.world.blocks.show_chips(first).is_empty(), "While the player mines, cracks spread and pieces fly")
	await _look(0.9, -0.8)
	_expect(game.target.position != first and game.mined < 0.1 and not game.cracks.visible, "Aiming at another block starts over")
	_mouse(MOUSE_BUTTON_LEFT, false)
	await _ticks(2)
	_expect(game.mined == 0 and not game.cracks.visible and _copy(first, 3) == around, "Letting go stops mining")
	_mouse(MOUSE_BUTTON_LEFT)
	game._notification(NOTIFICATION_APPLICATION_FOCUS_OUT)
	_expect(game.hud.paused and not game.mining, "Losing focus pauses the game")
	game.hud.resume_button.pressed.emit()
	# Hold the button once: turf, then the two soil blocks under it. All of them leave soil,
	# which flies to the player.
	await _look(0.3, -1.5)
	var column: Vector3i = game.target.position
	var began := Time.get_ticks_msec()
	_mouse(MOUSE_BUTTON_LEFT)
	await _until(func() -> bool: return _have(World.SOIL) == 1, 4, "the player picks up what the block leaves")
	_expect(not World.BLOCKS[game.world.block_at(column)].solid, "The mined block is gone")
	await _until(func() -> bool: return _have(World.SOIL) >= 3, 6, "one press keeps mining")
	_mouse(MOUSE_BUTTON_LEFT, false)
	await _ticks(2)
	_expect(Time.get_ticks_msec() - began > 2800, "Three blocks by hand take three seconds")
	_expect(game.bag.slots[0] == Vector3i(World.SOIL, 3, 0) and _have(World.TURF) == 0, "They lie in one stack in the first slot")
	_expect(not World.BLOCKS[game.world.block_at(column + Vector3i.DOWN)].solid, "The blocks below are gone too")
	_expect(await _mine(column, World.TURF) == CairnWorld.EDIT_CHANGED and _lying(World.SOIL) == 0, "A block cannot be mined twice")

func _placing_checks() -> void:
	await _settled()
	await _until(func() -> bool: return game.grounded, 5, "the player lands in the hole")
	_key(KEY_9, true)
	_key(KEY_9, false)
	_expect(game.slot == 8, "Number keys choose a block")
	_mouse(MOUSE_BUTTON_WHEEL_DOWN)
	_expect(game.slot == 0, "The wheel goes round to the first block")
	_mouse(MOUSE_BUTTON_WHEEL_UP)
	_expect(game.slot == 8, "And back to the last")
	_mouse(MOUSE_BUTTON_WHEEL_DOWN)
	_expect(game.in_hand() == World.SOIL and game.hud.message == "Soil", "What comes into the hand is named")
	await _look(0.3, -1.5)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_have(World.SOIL) == 3 and game.hud.message == "You are standing there", "A block cannot be placed inside the player")
	# Stand on the surface again, at a corner where four regions meet, and build there.
	var spawn := game.world.spawn_point()
	var corner := Vector3(floorf(spawn.x / 32) * 32, 0, floorf(spawn.z / 32) * 32)
	corner.y = game.world.find_wall(corner + Vector3(1.6, 200, 1.6), Vector3.DOWN * 200)[0].y + 1
	game.player = corner + Vector3(1.6, 0.05, 1.6)
	await _settled()
	await _until(func() -> bool: return game.grounded or game.in_water, 10, "the player lands")
	var cell := Vector3i(corner.floor())
	while not World.BLOCKS[game.world.block_at(cell)].loose: cell.y += 1
	while World.BLOCKS[game.world.block_at(cell + Vector3i.DOWN)].loose: cell.y -= 1
	probe.start_edit_trace()
	_expect(await _place(cell, World.SOIL) == CairnWorld.EDIT_DONE and game.world.block_at(cell) == World.SOIL, "A block can be placed at a corner where regions meet")
	await _settled()
	probe.finish_edit_trace()
	var events: Array = probe.take_edit_events()
	_expect(events.size() == 1 and events[0].outcome == "shown" and events[0].regions.size() >= 4, "A block at a region corner redraws every region it touches")
	var fall := game.world.blocks.move_body(game.world.terrain, Vector3(cell) + Vector3(0.5, 3, 0.5), Vector3.DOWN * 3, false)
	_expect(absf(fall.y + 2) < 0.05, "The placed block holds the player up")

# Build out over a drop and straight up, the way Java Edition players do.
func _bridging_checks() -> void:
	var slab := Vector3i(game.player.floor()) + Vector3i(0, 40, 0)
	await _edit(slab, World.STONE)
	_choose(World.STONE, 20)
	await _stand_on(slab)
	await _look(PI / 2, -1.4) # Facing -X, so that S backs out over +X.
	_key(KEY_SHIFT, true)
	_key(KEY_S, true)
	await _ticks(90)
	var edge := game.player.x - slab.x - 1
	_expect(game.grounded and edge > 0.2 and edge < 0.31, "Sneaking stops at the very edge (%.2f m past it)" % edge)
	_expect(is_equal_approx(game.eye_m, game.SNEAK_EYE_M), "Sneaking lowers the view")
	game.fight.pushed = Vector2(8, 0)
	await _ticks(20)
	_expect(game.grounded and absf(game.player.x - slab.x - 1 - edge) < 0.1, "Nobody can push the player over it")
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(210)
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_key(KEY_S, false)
	await _ticks(2)
	var length := 0
	while game.world.block_at(slab + Vector3i(length + 1, 0, 0)) == World.STONE: length += 1
	_expect(length >= 4 and _have(World.STONE) == 20 - length, "Holding the button while backing out builds a bridge (%d blocks)" % length)
	_expect(absf(game.player.y - slab.y - 1) < 0.01 and not game.hud.message.contains("standing"), "The player never leaves the bridge")
	_key(KEY_SHIFT, false)
	_key(KEY_S, true)
	await _ticks(45)
	_key(KEY_S, false)
	_expect(game.player.y < slab.y, "Without Shift the player walks off the end")
	await _stand_on(slab)
	await _look(0, -1.55)
	_key(KEY_SPACE, true)
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(180)
	_key(KEY_SPACE, false)
	_mouse(MOUSE_BUTTON_RIGHT, false)
	await _until(func() -> bool: return game.grounded, 5, "the player lands on the pillar")
	_expect(game.player.y > slab.y + 3.9 and game.hud.message.is_empty(), "Jumping with the button held builds upwards (%.0f blocks)" % (game.player.y - slab.y - 1))

func _stand_on(cell: Vector3i) -> void:
	game.player = Vector3(cell) + Vector3(0.5, 1.05, 0.5)
	game.vertical = 0
	await _ticks(10)

# Go to a forest, cut a log out of the nearest oak by hand and put it back beside it.
func _tree_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Forest"): return
	var here := Vector3i(game.player.floor())
	var trunk := Vector3i.MIN
	var nearest := INF
	for x: int in range(-28, 29): for z: int in range(-28, 29): for y: int in range(-14, 15):
		var cell := here + Vector3i(x, y, z)
		if Vector2(x, z).length() < nearest and game.world.block_at(cell) == World.WOOD and game.world.block_at(cell + Vector3i.DOWN) in [World.TURF, World.SOIL]:
			nearest = Vector2(x, z).length()
			trunk = cell
	_expect(nearest < 28, "There are oaks in a forest (%.0f m)" % nearest)
	if nearest == INF: return
	var logs := 0
	while game.world.block_at(trunk + Vector3i(0, logs, 0)) == World.WOOD: logs += 1
	_expect(logs >= 4 and game.world.block_at(trunk + Vector3i(0, logs, 0)) == World.LEAVES, "A tree has a trunk (%d logs) and a crown" % logs)
	# Stand beside it on a bit of lawn, and look at the trunk.
	for x: int in range(1, 4):
		for y: int in range(0, 3): await _edit(trunk + Vector3i(x, y, 0), 0)
		await _edit(trunk + Vector3i(x, -1, 0), World.TURF)
	# With walls on the other sides the log can only fall towards the player.
	for beside: Vector3i in [Vector3i.LEFT, Vector3i.FORWARD, Vector3i.BACK]: for y: int in range(3): await _edit(trunk + beside + Vector3i.UP * y, World.STONE)
	await _stand_on(trunk + Vector3i(2, -1, 0))
	await _until(func() -> bool: return game.grounded, 5, "the player lands beside the tree")
	await _look(PI / 2, 0)
	_expect(game.target_block == World.WOOD, "The trunk can be aimed at")
	var cut: Vector3i = game.target.position
	_clear_away()
	_choose(_item("Stone axe"))
	_mouse(MOUSE_BUTTON_LEFT)
	await _until(func() -> bool: return game.world.block_at(cut) == 0, 1.5, "a log is cut quickly with an axe")
	_mouse(MOUSE_BUTTON_LEFT, false)
	_expect(_lying(World.WOOD) == 1 and game.bag.slots[0].z == 1 and game.world.block_at(cut + Vector3i.UP) == World.WOOD, "The log lies there, and only that one is gone")
	_key(KEY_W, true)
	await _until(func() -> bool: return _have(World.WOOD) == 1, 4, "the player picks it up")
	_key(KEY_W, false)
	_choose(World.WOOD, 1)
	await _stand_on(trunk + Vector3i(2, -1, 0))
	await _look(PI / 2, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_have(World.WOOD) == 0 and game.in_hand() == 0, "The log can be placed again, and the hand is empty then")

# The number of a block, the first of those with this name.
func _number(block: String) -> int:
	return World.BLOCKS.find_custom(func(b: Dictionary) -> bool: return b.name == block)

# And that of anything the player can carry.
func _item(item: String) -> int:
	return Items.find(item)

# Travels the way the menu does and waits until the place is ready.
func _go(dimension: CairnWorld.Dimension, biome: String = "") -> bool:
	var number := -1
	for b: int in range(World.BIOMES.size()):
		if World.BIOMES[b].name == biome: number = b
	_expect(game.travel(dimension, number), "There is a way to %s" % (biome if number >= 0 else game.SKIES[dimension].name))
	await _ticks(2)
	return await _until(func() -> bool: return not game.hud.loading, 60, "arriving in " + biome)

# ---- What houses are built from ---------------------------------------------

func _aim(point: Vector3) -> void:
	var way := point - game.camera.position
	await _look(atan2(-way.x, -way.z), atan2(way.y, Vector2(way.x, way.z).length()))

# The player puts one of these down, or uses it, at a point.
func _use_at(point: Vector3, item: String = "", count: int = 1) -> void:
	if not item.is_empty(): _choose(_item(item), count)
	await _aim(point)
	await _click(MOUSE_BUTTON_RIGHT)

func _name_at(cell: Vector3i) -> String:
	return World.BLOCKS[game.world.block_at(cell)].name

# Walks this way for so many ticks and returns where the player is then.
func _walk(way: Vector3i, ticks: int, jumps: bool = false) -> Vector3:
	await _look(atan2(-way.x, -way.z), -0.2)
	_key(KEY_W, true)
	if jumps: _key(KEY_SPACE, true)
	await _ticks(ticks)
	_key(KEY_W, false)
	if jumps: _key(KEY_SPACE, false)
	await _ticks(2)
	return game.player

# Half blocks, stairs, doors, fences and the rest, placed with the mouse and walked on.
func _building_checks() -> void:
	var middle := await _back_home(8)
	Sounds.main.history.clear()
	Sounds.main.keeps_history = true
	var here := Vector3(middle)
	# Two slabs on each other fill a block.
	var at := middle + Vector3i(0, 0, -2)
	await _use_at(here + Vector3(0.5, 0, -1.5), "Oak slab", 5)
	_expect(_name_at(at) == "Oak slab" and not World.BLOCKS[game.world.block_at(at)].full and _have(_item("Oak slab")) == 4, "A slab takes the lower half of its cell")
	_expect(game.target != null and game.target.position == at and absf(game.target.point.y - middle.y - 0.5) < 0.01 or game.target_block == game.world.block_at(at), "And can be aimed at where it is")
	await _use_at(here + Vector3(0.5, 0.5, -1.5))
	_expect(_name_at(at) == "Oak slab" and World.BLOCKS[game.world.block_at(at)].full and _have(_item("Oak slab")) == 3, "The second one fills it up")
	await _use_at(here + Vector3(0.5, 0.75, -1))
	_expect(World.BLOCKS[game.world.block_at(at + Vector3i.BACK)].box.position.y == 0.5, "At the upper half of a side it takes the upper half")
	_clear_away()
	await _mine(at, game.world.block_at(at), _item("Stone axe"))
	_expect(_lying(_item("Oak slab")) == 2, "Two slabs on each other are two again")
	await _edit(at + Vector3i.BACK, World.AIR)
	# Stairs lead away from the player, who walks up without a jump.
	_clear_away()
	await _use_at(here + Vector3(0.5, 0, -1.5), "Oak stairs", 5)
	var stairs := game.world.block_at(at)
	_expect(World.BLOCKS[stairs].name == "Oak stairs" and World.BLOCKS[stairs].form == 2, "Stairs lead away from the player")
	_expect(game.target != null and game.target.position == at and game.marker.visible and game.marker.mesh.surface_get_array_len(0) == 18 * 4, "The outline follows their steps")
	for n: int in range(1, 4): for y: int in range(n + 1): await _edit(at + Vector3i(0, y, -n), stairs if y == n else World.STONE)
	var lag := 0.0
	await _look(0, -0.2)
	_key(KEY_W, true)
	for tick: int in range(70):
		await _ticks(1)
		lag = maxf(lag, game.eye_lag)
	_key(KEY_W, false)
	_expect(game.player.y > middle.y + 2.9 and lag > 0.1 and lag < 0.9, "The player walks up a flight of stairs (%.1f blocks), and the view follows smoothly" % (game.player.y - middle.y))
	for n: int in range(4): for y: int in range(n + 1): await _edit(at + Vector3i(0, y, -n), World.AIR)
	# Corners join by themselves.
	await _edit(at, stairs)
	var straight := game.world.blocks.outline(game.world.terrain, at)
	await _edit(at + Vector3i.FORWARD, stairs - 2)
	_expect(straight.size() == 2 * 18 and game.world.blocks.outline(game.world.terrain, at) != straight, "Stairs go around corners")
	await _edit(at, World.AIR)
	await _edit(at + Vector3i.FORWARD, World.AIR)
	# A wall with a door in it.
	for x: int in range(-3, 4): for y: int in range(3): if x != 0 or y == 2: await _edit(at + Vector3i(x, y, 0), World.STONE)
	await _stand_on(middle + Vector3i.DOWN)
	_clear_away()
	await _use_at(here + Vector3(0.7, 0, -1.4), "Oak door", 2)
	var door := game.world.block_at(at)
	_expect(World.BLOCKS[door].is_door and game.world.block_at(at + Vector3i.UP) == door + World.DOOR_HALF and _have(_item("Oak door")) == 1, "A door fills two blocks")
	_expect((await _walk(Vector3i.FORWARD, 40)).z > at.z + 1, "Closed, it stops the player")
	await _stand_on(middle + Vector3i.DOWN)
	await _use_at(here + Vector3(0.5, 1.4, -1.1))
	_expect(World.BLOCKS[game.world.block_at(at)].open and World.BLOCKS[game.world.block_at(at + Vector3i.UP)].open and "door_open" in _heard() and _have(_item("Oak door")) == 1, "A hand opens both halves at once, and that is heard")
	_expect((await _walk(Vector3i.FORWARD, 50)).z < at.z - 0.5, "Then the player gets through")
	await _look(PI, -0.6)
	await _aim(Vector3(at) + Vector3(0.1 if World.BLOCKS[game.world.block_at(at)].box.position.x < 0.5 else 0.9, 0.5, 0.3))
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(at) == door and "door_close" in _heard(), "And shuts it behind them")
	_clear_away()
	await _mine(at + Vector3i.UP, door + World.DOOR_HALF)
	await _still()
	_expect(game.world.block_at(at) == World.AIR and _lying(_item("Oak door")) == 1, "Without one half the other falls out, and it is one door")
	await _stand_on(middle + Vector3i.DOWN)
	_clear_away()
	await _use_at(here + Vector3(0.7, 0, -1.4), "Iron door", 1)
	var iron := game.world.block_at(at)
	await _use_at(here + Vector3(0.5, 1.4, -1.1))
	_expect(World.BLOCKS[iron].is_door and game.world.block_at(at) == iron, "Hands do not open iron")
	for x: int in range(-3, 4): for y: int in range(3): await _edit(at + Vector3i(x, y, 0), World.AIR)
	await _still()
	# Nobody jumps over a fence, but its gate opens, away from the player.
	for x: int in range(-8, 9): if x != 0: await _edit(at + Vector3i(x, 0, 0), _number("Oak fence"))
	await _stand_on(middle + Vector3i.DOWN)
	_clear_away()
	await _use_at(here + Vector3(0.5, 0, -1.5), "Oak fence gate", 1)
	_expect((await _walk(Vector3i.FORWARD, 90, true)).z > at.z + 0.5, "Nobody jumps over a fence")
	await _stand_on(middle + Vector3i.DOWN)
	await _use_at(here + Vector3(0.5, 0.8, -1.5))
	_expect(World.BLOCKS[game.world.block_at(at)].open and World.BLOCKS[game.world.block_at(at)].form == 6 and "gate_open" in _heard(), "Its gate opens away from the player")
	_expect((await _walk(Vector3i.FORWARD, 50)).z < at.z - 0.5, "Who walks through")
	for x: int in range(-8, 9): await _edit(at + Vector3i(x, 0, 0), World.AIR)
	# Up a ladder, and through a trapdoor above it.
	await _stand_on(middle + Vector3i.DOWN)
	_clear_away()
	for y: int in range(5): await _edit(at + Vector3i(0, y, 0), World.STONE)
	for y: int in range(4):
		await _edit(at + Vector3i(0, y, 1), _number("Ladder") + 2)
	_expect(game.world.has_support(at + Vector3i(0, 1, 1), _number("Ladder") + 2), "A ladder holds on to a wall")
	await _use_at(Vector3(at) + Vector3(0.5, 4.45, 1), "Oak trapdoor", 1)
	var lid := at + Vector3i(0, 4, 1)
	_expect(_name_at(lid) == "Oak trapdoor" and not World.BLOCKS[game.world.block_at(lid)].open, "A trapdoor hangs on the wall it was put to")
	await _look(0, 0)
	_key(KEY_W, true)
	await _ticks(150)
	_expect(game.player.y > middle.y + 1.5 and game.player.y < middle.y + 2.4, "The player climbs a ladder, up to the closed trapdoor")
	game.world.blocks.open_by_hand(game.world.terrain, lid, 3)
	await _ticks(100)
	_key(KEY_W, false)
	_expect(game.player.y > middle.y + 4.5, "And through it once it is open")
	for y: int in range(5):
		await _edit(at + Vector3i(0, y, 1), World.AIR)
		await _edit(at + Vector3i(0, y, 0), World.AIR)
	await _still()
	# A trunk lies along the way it was put, and what is walled in by nothing solid can stand right beside the player.
	await _stand_on(middle + Vector3i.DOWN)
	_clear_away()
	await _edit(at, World.STONE)
	await _use_at(Vector3(at) + Vector3(0.5, 0.5, 1), "Oak wood", 1)
	_expect(_name_at(at + Vector3i.BACK) == "Oak wood" and game.world.block_at(at + Vector3i.BACK) != World.WOOD, "A trunk put against a wall lies")
	await _edit(at + Vector3i.BACK, World.AIR)
	game.player = here + Vector3(0.5, 0.05, -0.45)
	await _ticks(5)
	await _use_at(Vector3(at) + Vector3(0.5, 0.4, 1), "Ladder", 1)
	_expect(_name_at(at + Vector3i.BACK) == "Ladder", "A ladder needs no more room than it takes")
	await _use_at(Vector3(at) + Vector3(0.5, 0.9, 1), "Stone", 1)
	Sounds.main.keeps_history = false
	await _edit(at + Vector3i.BACK, World.AIR)
	await _edit(at, World.AIR)

# ---- Portals ----------------------------------------------------------------

func _in_film() -> bool:
	return World.BLOCKS[game.world.block_at(Vector3i(game.player.floor()))].name == "Nether portal"

func _passed() -> bool:
	await _until(func() -> bool: return game.hud.loading, 10, "a portal takes the player along")
	return await _until(func() -> bool: return not game.hud.loading, 60, "the player comes out")

# A frame of obsidian, lit with flint and steel, leads to the Nether and back.
func _portal_checks() -> void:
	var middle := await _back_home(8)
	Sounds.main.history.clear()
	Sounds.main.keeps_history = true
	var obsidian := _number("Obsidian")
	var foot := middle + Vector3i(0, 0, -3) # The lowest block of the film.
	for i: int in range(-1, 3): for j: int in range(-1, 4):
		if i in [-1, 2] or j in [-1, 3]: await _edit(foot + Vector3i(i, j, 0), obsidian)
	await _settled()
	_choose(_item("Flint and steel"))
	await _look(0, -0.495)
	_expect(game.target != null and game.target.position == foot + Vector3i.DOWN, "The player aims at the frame")
	await _click(MOUSE_BUTTON_RIGHT)
	var portals: RefCounted = game.portals
	_expect(portals.known[0] == [[foot.x, foot.y, foot.z, 1, 2, 3]] and game.bag.slots[0].z == 1, "Flint and steel fills the frame")
	_expect(range(6).all(func(n: int) -> bool: return game.world.block_at(foot + Vector3i(n % 2, n / 2, 0)) == World.FILM_ALONG_Z - 1), "With a film of six blocks")
	await _still()
	_expect(game.world.block_at(foot) != World.AIR and "portal_light" in _heard(), "Which stays, and is heard")
	await _look(1.2, -0.7)
	var beside := game.target.previous_position
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(World.BLOCKS[game.world.block_at(beside)].name == "Fire", "Elsewhere it makes a fire")
	await _edit(beside, World.AIR)
	# In survival one has to stand in it for four seconds.
	game.survival.on = true
	game.camera.rotation = Vector3.ZERO
	game.player = World.standing_on(foot)
	await _ticks(120)
	_expect(not game.hud.loading and portals.share() > 0.4 and portals.share() < 0.6, "After two seconds the player is half gone")
	game.player = World.standing_on(middle)
	await _ticks(90)
	_expect(portals.share() == 0 and not game.hud.loading, "Whoever steps out in time stays")
	game.player = World.standing_on(foot)
	if not await _passed(): return
	var there: Array = portals.known[1]
	_expect(game.world.blocks.dimension == CairnWorld.NETHER and there.size() == 1 and _in_film(), "The player comes out of a new portal in the Nether")
	_expect(game.world.blocks.has_portal(game.world.terrain, there[0]) and absi(there[0][0] - floori(foot.x / 8.0)) <= 17 and absi(there[0][2] - floori(foot.z / 8.0)) <= 17, "At an eighth of the way from the middle of the world")
	_expect("portal_pass" in _heard(), "And hears that")
	game.survival.on = false
	await _ticks(60)
	_expect(not game.hud.loading and _in_film(), "It does not take them back before they have left it")
	var saved: Dictionary = JSON.parse_string(JSON.stringify(portals.describe()))
	var before: Array = portals.known.duplicate(true)
	portals.restore(saved)
	_expect(portals.known == before and typeof(portals.known[1][0][0]) == TYPE_INT and portals.passage.is_empty(), "The file can keep all of them")
	# One step aside and in again.
	var out := game.player
	game.flying = true
	game.player.y += 40
	await _until(func() -> bool: return not game.survival.touches(CairnLife.IN_PORTAL) or game.hud.loading, 5, "leaving the film")
	game.player = out
	if not await _passed(): return
	_expect(game.world.blocks.dimension == CairnWorld.OVERWORLD and Vector3i(game.player.floor()) - foot in [Vector3i.ZERO, Vector3i.RIGHT] and portals.known[0].size() == 1 and portals.known[1].size() == 1, "The way back leads to the first one")
	# Without its frame it shatters.
	await _mine(foot + Vector3i(-1, 1, 0), obsidian, _item("Diamond pickaxe"))
	await _still()
	_expect(range(6).all(func(n: int) -> bool: return game.world.block_at(foot + Vector3i(n % 2, n / 2, 0)) == World.AIR) and "glass_dig" in _heard(), "A broken frame loses its film")
	if not await _go(CairnWorld.NETHER): return
	game.player = out
	game._sync_pose()
	if not await _passed(): return
	_expect(game.world.blocks.dimension == CairnWorld.OVERWORLD and _in_film() and portals.known[0].size() == 1 and game.world.blocks.has_portal(game.world.terrain, portals.known[0][0]), "Another one is built when the old one is gone")
	Sounds.main.keeps_history = false
	portals.known = [[], [], []]

# An eye that somebody lets go shows the way to the nearest stronghold, and is still whole afterwards, or not.
func _eye_checks() -> void:
	var middle := await _back_home(6)
	_hurry(4)
	var blocks := game.world.blocks
	Sounds.main.history.clear()
	Sounds.main.keeps_history = true
	var eye := _item("Eye of ender")
	var goal: Vector3i = blocks.find_structure(CairnWorld.list_structures().find("Stronghold"), middle)
	var way := Vector2(goal.x - middle.x, goal.z - middle.z).normalized()
	var whole := 0
	for n: int in range(6):
		_clear_away()
		_choose(eye, 2)
		await _look(1.0, 0.9)
		await _click(MOUSE_BUTTON_RIGHT)
		var rows: Array = blocks.describe_shots()
		if n == 0:
			_expect(_have(eye) == 1 and rows.size() == 1 and rows[0].size() == 20 and "eye_throw" in _heard(), "An eye of ender leaves the hand")
			await _ticks(60)
			var at := Vector3(blocks.describe_shots()[0][1], 0, blocks.describe_shots()[0][3]) / 1000
			var gone := Vector2(at.x - game.player.x, at.z - game.player.z)
			_expect(gone.length() > 1 and gone.normalized().dot(way) > 0.99, "It flies towards the nearest stronghold (%.1f m, %.3f)" % [gone.length(), gone.normalized().dot(way)])
			# In the middle of its flight the file can keep it.
			rows = JSON.parse_string(JSON.stringify(blocks.describe_shots()))
			blocks.clear_creatures()
			blocks.resume_shots(rows)
			_expect(blocks.describe_shots() == Array(rows).map(func(row: Array) -> Array: return row.map(func(number: float) -> int: return int(number))), "It goes on after the world was closed")
		await _until(func() -> bool: return blocks.describe_shots().is_empty(), 8, "the eye comes to its end")
		if _lying(eye) == 1: whole += 1
	_expect("eye_break" in _heard() and whole >= 2, "Most of them can be picked up again (%d of 6)" % whole)
	Sounds.main.keeps_history = false
	_clear_away()
	_hurry(1)

# Through a stronghold into the End, and out of it again.
func _end_checks() -> void:
	game._pause(true)
	_press("Travel")
	await _ticks(2)
	_press("Stronghold")
	await _ticks(2)
	if not await _until(func() -> bool: return not game.hud.loading, 90, "arriving in a stronghold"): return
	var here := Vector3i(game.player.floor())
	var empty: Array[Vector3i] = []
	var full: Array[Vector3i] = []
	for x: int in range(-14, 15): for z: int in range(-14, 15): for y: int in range(-6, 8):
		var cell := here + Vector3i(x, y, z)
		if _name_at(cell) == "End portal frame": (empty if game.world.block_at(cell) == game.portals.FRAME else full).append(cell)
	_expect(empty.size() + full.size() == 12, "Twelve frames stand in the hall of the portal (%d)" % (empty.size() + full.size()))
	if empty.size() + full.size() != 12: return
	var sum: Vector3i = (empty + full).reduce(func(all: Vector3i, cell: Vector3i) -> Vector3i: return all + cell, Vector3i.ZERO)
	var middle := Vector3i(sum.x / 12, sum.y / 12, sum.z / 12)
	Sounds.main.history.clear()
	Sounds.main.keeps_history = true
	game.flying = true
	game.player = Vector3(middle) + Vector3(0.5, 1.3, 0.5)
	await _ticks(5)
	await _settled()
	var film := _number("End portal")
	var inside := func() -> int: return range(9).filter(func(n: int) -> bool: return game.world.block_at(middle + Vector3i(n % 3 - 1, 0, n / 3 - 1)) == film).size()
	for n: int in range(empty.size()):
		_expect(inside.call() == 0, "The portal is shut as long as a frame is empty")
		await _use_at(Vector3(empty[n]) + Vector3(0.5, 0.8, 0.5), "Eye of ender", 3)
		_expect(game.world.block_at(empty[n]) == game.portals.FRAME + 1 and _have(_item("Eye of ender")) == 2, "An eye goes into a frame (%d)" % n)
	var heard := _heard()
	_expect(inside.call() == 9 and heard.count("frame_fill") == empty.size() and heard.count("end_portal_open") == 1, "The last one opens the portal")
	game.player = Vector3(middle) + Vector3(0.5, 0.3, 0.5)
	if not await _passed(): return
	_expect(game.world.blocks.dimension == CairnWorld.THE_END and _name_at(Vector3i(game.player.floor()) + Vector3i.DOWN) == "Obsidian" and not game.portals.is_under_way() and "portal_pass" in _heard(), "It leads to a platform of obsidian in the End")
	if not await _until(func() -> bool: return game.portals.way_back != null, 10, "the way back is there"): return
	var back: Vector3i = game.portals.way_back
	_expect(_name_at(back + Vector3i.DOWN) == "End portal" and absi(back.x) <= 24 and absi(back.z) <= 24, "The way back stands in the middle of the island")
	game.portals.way_back = null
	_expect(game.world.blocks.raise_way_back(game.world.terrain) == back + Vector3i.DOWN, "There is only one")
	game.player = Vector3(back) + Vector3(0.5, -0.6, 0.5)
	if not await _passed(): return
	var start := game.world.spawn_point() if game.world.blocks.dimension == CairnWorld.OVERWORLD else Vector3.INF
	_expect(game.player.distance_to(start) < 32 and game.coming_back == game.Return.NOT, "And leads home (%.0f m)" % game.player.distance_to(start))
	Sounds.main.keeps_history = false

# Whoever throws a pearl is where it comes down.
func _pearl_checks() -> void:
	var middle := await _back_home(12)
	var pearl := _item("Ender pearl")
	game._change_mode()
	await _rest(middle + Vector3i(0, 0, 9))
	_choose(pearl, 5)
	await _look(0, 0.35)
	var from := game.player
	await _click(MOUSE_BUTTON_RIGHT)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_have(pearl) == 4, "One pearl a second is all that anybody can throw")
	await _until(func() -> bool: return game.player.distance_to(from) > 4, 8, "the pearl comes down")
	await _ticks(3)
	_expect(_health() == 15 and game.survival.life.get_harm() == CairnLife.FALL, "To follow it costs as much as a fall (%.1f)" % (20 - _health()))
	_expect(absf(game.player.x - from.x) < 2 and game.player.z < from.z - 4, "The player is where it came down (%.1f m)" % (from.z - game.player.z))
	# Beside a wall there is room for all of them.
	for y: int in range(4): for x: int in range(-2, 3): await _edit(middle + Vector3i(x, y, -4), World.STONE)
	await _settled()
	await _rest(middle + Vector3i(0, 0, 2))
	await _ticks(40)
	await _look(0, 0.05)
	from = game.player
	await _click(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return game.player.distance_to(from) > 2, 8, "the pearl meets the wall")
	await _until(func() -> bool: return game.grounded, 5, "the player lands before it")
	_expect(game.player.z > middle.z - 3 + 0.29 and game.player.z < middle.z - 1, "Nobody ends up in the wall (%.2f m before it)" % (game.player.z - middle.z + 3))
	game._change_mode()
	_clear_away()

# All ender chests hold the same things, and nobody else gets at them.
func _vault_checks() -> void:
	var middle := await _back_home(6)
	var here := Vector3(middle)
	var vault := _item("Ender chest")
	var cells: Array[Vector3i] = [middle + Vector3i(-1, 0, -2), middle + Vector3i(1, 0, -2)]
	for cell: Vector3i in cells: await _place(cell, vault)
	_choose(_item("Diamond"), 7)
	await _aim(Vector3(cells[0]) + Vector3(0.5, 0.6, 0.9))
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and game.screen.stores == [game.vault], "An ender chest opens")
	if game.screen == null: return
	_on(Part.HAND, 0, MOUSE_BUTTON_LEFT, true)
	_expect(game.vault.slots[0] == Vector3i(_item("Diamond"), 7, 0) and _have(_item("Diamond")) == 0, "And takes in what it is given")
	game.close_screen()
	_choose(World.SOIL)
	await _aim(Vector3(cells[1]) + Vector3(0.5, 0.6, 0.9))
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and _slot(Part.STORE, 0).stack == Vector3i(_item("Diamond"), 7, 0), "Another one has the same in it")
	game.close_screen()
	var saved: Dictionary = JSON.parse_string(game._describe_player())
	_expect(saved.vault.size() == 27 and Items.unpack(saved.vault[0]) == Vector3i(_item("Diamond"), 7, 0) and not game.world.stores.has(cells[0]) and not game.world.touched.has(cells[0]), "The file keeps it with the player")
	_clear_away()
	await _mine(cells[0], game.world.block_at(cells[0]), _item("Diamond pickaxe"))
	await _ticks(5)
	_expect(_lying(_item("Obsidian")) + _have(_item("Obsidian")) == 8 and _lying(_item("Diamond")) == 0 and game.vault.slots[0].y == 7, "A broken one leaves obsidian, and nothing falls out")
	game.vault.slots.fill(Items.NOTHING)
	await _edit(cells[1], World.AIR)
	_clear_away()
	# What else came with the Nether: charges that light a fire, and wart that only grows on soul sand.
	_choose(_item("Fire charge"), 2)
	await _use_at(here + Vector3(0.5, 0, -1.5))
	_expect(_name_at(middle + Vector3i(0, 0, -2)) == "Fire" and _have(_item("Fire charge")) == 1, "A fire charge sets a fire, once")
	await _edit(middle + Vector3i(0, 0, -2), World.AIR)
	await _use_at(here + Vector3(0.5, 0, -1.5), "Nether wart", 3)
	_expect(game.world.block_at(middle + Vector3i(0, 0, -2)) == World.AIR and game.hud.message.contains("soul sand"), "Nether wart does not grow on turf")
	await _edit(middle + Vector3i(0, -1, -2), _number("Soul sand"))
	await _use_at(here + Vector3(0.5, -0.13, -1.5))
	_expect(_name_at(middle + Vector3i(0, 0, -2)) == "Nether wart plant" and _have(_item("Nether wart")) == 2, "But on soul sand")
	_clear_away()

# Those who came with the Nether and the End.
func _stranger_checks() -> void:
	var middle := await _back_home(12)
	_hurry(4)
	_nobody()
	var ground := Vector3(middle) + Vector3(0.5, 0, 0.5)
	var noon := game.day_seconds
	game.day_seconds = game.Heavens.next(noon, 22)
	game.set_difficulty(2)
	# Silverfish wait in blocks that look like any others.
	var walls: Array = range(World.BLOCKS.size()).filter(func(b: int) -> bool: return World.BLOCKS[b].name == "Stone bricks" and World.BLOCKS[b].full)
	_expect(walls.size() == 2 and _item("Stone bricks") == walls[0], "Nobody can tell which stone bricks have silverfish in them")
	var cell := middle + Vector3i(0, 0, -3)
	game.world.blocks.minds = false
	for block: int in walls:
		await _edit(cell, block)
		await _mine(cell, block, _item("Iron pickaxe"))
		await _ticks(3)
		_expect(game.world.blocks.count_creatures(_species("Silverfish")) == int(block == walls[1]), "Only one of them has one")
	_nobody()
	game.world.blocks.minds = true
	game._change_mode()
	# An ender walker does not mind anybody who looks elsewhere.
	await _rest(middle)
	var walker := _meet("Ender walker", ground + Vector3(0, 0, -9))
	game.camera.rotation = Vector3(0, PI, 0)
	await _ticks(90)
	_expect(not game.world.blocks.get_creature(walker).get("angry", true), "An ender walker leaves alone whoever looks away")
	await _until(func() -> bool:
		var about := game.world.blocks.get_creature(walker)
		if about.is_empty(): return true
		var way: Vector3 = about.position + Vector3.UP * 2.55 - game.camera.position
		game.camera.rotation = Vector3(atan2(way.y, Vector2(way.x, way.z).length()), atan2(-way.x, -way.z), 0)
		return about.angry, 6, "a look into its eyes makes it angry")
	game.camera.rotation = Vector3(-1.2, 0, 0)
	await _until(func() -> bool: return _health() < 20, 20, "it comes and strikes")
	_expect(game.survival.life.get_harm() == CairnLife.WALKER and absf(20 - _health() - 7) < 0.01, "It hits hard (%.1f)" % (20 - _health()))
	_nobody()
	# A blaze throws fire.
	await _rest(middle)
	_meet("Blaze", ground + Vector3(0, 0, -9))
	await _until(func() -> bool: return game.survival.life.get_harm() == CairnLife.FIREBALL and _health() < 20, 20, "a ball of fire hits")
	await _ticks(2)
	_expect(game.survival.life.is_burning() and 20 - _health() >= 5, "It costs five points and sets the player on fire (%.1f)" % (20 - _health()))
	_nobody()
	game.world.blocks.minds = false
	# A charred skeleton lets wither whom it hits. Milk helps.
	await _rest(middle)
	game.world.blocks.minds = true
	_meet("Charred skeleton", ground + Vector3(0, 0, -1.4))
	await _until(func() -> bool: return _health() < 20, 10, "the charred skeleton strikes")
	_nobody()
	await _ticks(3)
	_expect(absf(20 - _health() - 8) < 0.01 and game.survival.life.is_withered(), "It costs eight points, and the player withers (%.1f)" % (20 - _health()))
	await _until(func() -> bool: return game.survival.life.get_harm() == CairnLife.WITHERING, 6, "withering hurts")
	game.survival.life.eat(_item("Milk bucket"), 99)
	_expect(not game.survival.life.is_withered(), "Milk ends that")
	game._change_mode()
	game.set_difficulty(game.difficulty)
	game.day_seconds = noon
	_nobody()
	_clear_away()
	_hurry(1)

# ---- Fields, and what people have left ---------------------------------------

func _field_checks() -> void:
	var middle := await _back_home(8)
	Sounds.main.history.clear()
	Sounds.main.keeps_history = true
	var here := Vector3(middle)
	var ground := middle + Vector3i(0, -1, -2)
	# Keep this patch irrigated. Otherwise a random drying tick just after
	# harvest can turn it back into soil before the player steps onto it.
	var water := ground + Vector3i.LEFT * 3
	await _edit(water, World.WATER_TOP)
	var spot := here + Vector3(0.5, 0, -1.5)
	await _use_at(spot, "Iron hoe")
	_expect(_name_at(ground) == "Farmland" and game.bag.slots[0].z == 1 and "soil_dig" in _heard(), "A hoe tills the ground")
	await _use_at(spot + Vector3(0, -0.0625, 0), "Wheat seeds", 3)
	var cell := ground + Vector3i.UP
	var plant := _number("Wheat plant")
	_expect(game.world.block_at(cell) == plant and _have(_item("Wheat seeds")) == 2, "Seeds go into tilled soil")
	await _use_at(here + Vector3(-1.5, 0, -1.5), "Wheat seeds", 3)
	_expect(_have(_item("Wheat seeds")) == 3 and game.hud.message.contains("tilled soil"), "And nowhere else (%s)" % game.hud.message)
	# Bone meal lets it grow at once, two to five steps each time.
	var grew: Array = []
	for n: int in range(4):
		var before := game.world.block_at(cell) - plant
		if before < 7: await _use_at(here + Vector3(0.5, 0.03, -1.5), "Bone meal", 5)
		if before < 7: grew.append([game.world.block_at(cell) - plant - before, _have(_item("Bone meal"))])
	_expect(game.world.block_at(cell) == plant + 7 and grew.all(func(step: Array) -> bool: return step[0] >= 1 and step[0] <= 5 and step[1] == 4), "Bone meal lets it grow (%s)" % str(grew))
	await _use_at(here + Vector3(0.5, 0.03, -1.5), "Bone meal", 5)
	_expect(_have(_item("Bone meal")) == 5, "Until it is ripe")
	_clear_away()
	await _mine(cell, plant + 7)
	_expect(_lying(_item("Wheat")) == 1 and _lying(_item("Wheat seeds")) >= 1 and _lying(_item("Wheat seeds")) <= 4, "Then it gives wheat and more seeds than it took")
	# Somebody jumps on it.
	await _stand_on(ground)
	await _ticks(10)
	_expect(_name_at(ground) == "Farmland", "One can walk on a field")
	game.player = World.standing_on(cell + Vector3i(0, 2, 0))
	await _until(func() -> bool: return _name_at(ground) == "Soil", 4, "a deep fall treads the field down")
	await _edit(water, World.TURF)
	# Paths, and coarse soil that becomes soil first.
	await _stand_on(middle + Vector3i.DOWN)
	await _edit(ground, World.TURF)
	await _use_at(spot, "Stone shovel")
	_expect(_name_at(ground) == "Dirt path" and game.bag.slots[0].z == 1, "A shovel treads a path")
	await _use_at(spot + Vector3(0, -0.0625, 0), "Wooden hoe")
	_expect(_name_at(ground) == "Farmland", "And a hoe tills that as well")
	await _edit(ground, _number("Coarse soil"))
	await _use_at(spot, "Wooden hoe")
	_expect(_name_at(ground) == "Soil", "Coarse soil becomes soil")
	await _edit(cell, World.STONE)
	await _edit(ground + Vector3i.BACK, World.AIR)
	await _use_at(Vector3(ground) + Vector3(0.5, 0.5, 1), "Wooden hoe")
	_expect(_name_at(ground) == "Soil" and game.bag.slots[0].z == 0, "Nothing can be tilled under a stone")
	await _edit(cell, World.AIR)
	await _edit(ground, World.TURF)
	await _edit(ground + Vector3i.BACK, World.TURF)
	# On turf bone meal brings up grass and flowers all around.
	await _use_at(spot, "Bone meal", 5)
	var green := 0
	for x: int in range(-6, 7): for z: int in range(-6, 7): green += int(game.world.block_at(cell + Vector3i(x, 0, z)) != World.AIR)
	_expect(_have(_item("Bone meal")) == 4 and green >= 8 and green < 129, "Bone meal on turf brings up grass (%d)" % green)
	Sounds.main.keeps_history = false

# Chests that nobody has opened, webs, golden apples and cages.
func _find_checks() -> void:
	var middle := await _back_home(7)
	var here := Vector3(middle)
	var cell := middle + Vector3i(0, 0, -2)
	var loot := World.BLOCKS.find_custom(func(block: Dictionary) -> bool: return block.loot)
	var inside: Array = CairnItems.fill_chest(loot + 3, game.world.blocks.world_seed, cell)
	_expect(inside.size() == 27 and inside.any(func(stack: Vector3i) -> bool: return stack.y > 0) and inside == CairnItems.fill_chest(loot + 3, game.world.blocks.world_seed, cell), "What is in an old chest depends on its place")
	await _edit(cell, loot + 3)
	await _use_at(here + Vector3(0.5, 0.6, -1.1))
	_expect(game.screen != null and game.screen.kind == BagScreen.Kind.CHEST and range(27).all(func(n: int) -> bool: return game.world.stores[cell].slots[n] == inside[n]), "Whoever opens it finds that")
	_expect(game.world.block_at(cell) == World.CHEST + 3, "And has an ordinary chest from then on")
	_open_bag()
	game.world.stores[cell].slots.fill(Items.NOTHING)
	await _use_at(here + Vector3(0.5, 0.6, -1.1))
	_expect(game.screen != null and game.world.stores[cell].slots.all(func(stack: Vector3i) -> bool: return stack.y == 0), "It is not filled a second time")
	_open_bag()
	await _edit(cell, World.AIR)
	game.world.stores.clear()
	await _edit(cell, loot + 3)
	_clear_away()
	await _mine(cell, loot + 3)
	var wanted := {World.CHEST: 1}
	for stack: Vector3i in inside: if stack.y > 0: wanted[stack.x] = wanted.get(stack.x, 0) + stack.y
	_expect(wanted.keys().all(func(item: int) -> bool: return _lying(item) == wanted[item]) and game.world.stores.is_empty(), "Whoever breaks it has everything around them")
	_clear_away()
	# In a web one hardly gets on, but nobody falls hard through it.
	var web := _number("Cobweb")
	for y: int in range(3): await _edit(middle + Vector3i(0, y, 0), web)
	game._change_mode()
	_heal({"hunger": 20})
	await _look(0, 0)
	game.player = here + Vector3(0.5, 8, 0.5)
	await _ticks(10)
	await _until(func() -> bool: return game.survival.touches(CairnLife.IN_WEB), 5, "falling into webs")
	await _ticks(10)
	var from := game.player
	await _ticks(120)
	var sunk := from.y - game.player.y
	_expect(sunk > 0.05 and sunk < 0.4 and not game.grounded, "Webs hold somebody who falls (%.2f m in two seconds)" % sunk)
	from = game.player
	var far := (await _walk(Vector3i.FORWARD, 60)).distance_to(from)
	_expect(far < 0.5, "Nobody runs through a web (%.2f m)" % far)
	for y: int in range(3): await _edit(middle + Vector3i(0, y, 0), World.AIR)
	await _until(func() -> bool: return game.grounded, 5, "the player lands")
	_expect(game.survival.life.get_health() == 20, "And the fall is forgotten")
	# A golden apple mends, and lends four points on top.
	await _stand_on(middle + Vector3i.DOWN)
	_heal({"hunger": 20, "health": 10})
	_choose(_item("Golden apple"), 2)
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return _have(_item("Golden apple")) == 1, 4, "the golden apple is eaten")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_expect(game.survival.life.get_lent() == 4, "It lends two golden hearts, also to somebody who is full")
	await _until(func() -> bool: return game.survival.life.get_health() >= 13, 8, "it mends")
	var health: float = game.survival.life.get_health()
	game.survival.life.hurt(CairnLife.STARVING, 3)
	_expect(game.survival.life.get_lent() == 1 and game.survival.life.get_health() >= health, "Those go first")
	game._change_mode()
	# Monsters come out of a cage in the dark.
	var blocks := game.world.blocks
	game.day_seconds = game.Heavens.next(game.day_seconds, 0)
	blocks.populated = true
	blocks.difficulty = 2
	await _edit(cell, _number("Monster spawner"))
	var kept: String = "Zombie"
	var species: int = CairnWorld.list_creatures().find_custom(func(one: Dictionary) -> bool: return one.name == kept)
	await _until(func() -> bool: return blocks.count_creatures(species) > 0, 45, "somebody comes out of the cage")
	blocks.populated = false
	await _edit(cell, World.AIR)
	blocks.clear_creatures()
	blocks.difficulty = game.difficulty

# The travel page leads to a village, where people live.
func _village_checks() -> void:
	await _back_home(3)
	var blocks := game.world.blocks
	blocks.populated = true
	blocks.difficulty = 0
	game.day_seconds = game.Heavens.next(game.day_seconds, 10)
	game._pause(true)
	_press("Travel")
	await _ticks(2)
	_press("Village")
	await _ticks(2)
	await _until(func() -> bool: return not game.hud.loading, 90, "arriving in a village")
	var here := Vector3i(game.player.floor())
	var found := {}
	for x: int in range(-14, 15): for z: int in range(-14, 15): for y: int in range(-4, 7): found[_name_at(here + Vector3i(x, y, z))] = true
	_expect(["Farmland", "Hay bale", "Chest", "Lantern", "Red bed", "White bed", "Glass pane", "Torch"].any(func(block: String) -> bool: return found.has(block)) and ["Oak door", "Spruce door", "Acacia door", "Birch door", "Jungle door"].any(func(block: String) -> bool: return found.has(block)), "There are houses with doors")
	var people: int = CairnWorld.list_creatures().find_custom(func(one: Dictionary) -> bool: return one.name == "Villager")
	await _until(func() -> bool: return blocks.count_creatures(people) >= 4, 30, "people come out")
	_expect(blocks.count_creatures(people) <= 40, "But not too many of them (%d)" % blocks.count_creatures(people))
	_expect(int(probe.missing_terrain(game.world.terrain, game.camera).missing) == 0, "Nothing is missing there")
	# Below the ground one arrives in a gallery, not in the rock.
	var mine: int = CairnWorld.list_structures().find("Mineshaft")
	_expect(game.visit(mine), "There is a mineshaft")
	await _ticks(2)
	await _until(func() -> bool: return not game.hud.loading and game.grounded, 90, "arriving in a mineshaft")
	var feet := Vector3i(game.player.floor())
	_expect(not World.BLOCKS[game.world.block_at(feet)].full and not World.BLOCKS[game.world.block_at(feet + Vector3i.UP)].full and game.world.blocks.get_light(game.world.terrain, feet).x < 15, "The player stands in a gallery under the ground")
	blocks.populated = false
	blocks.clear_creatures()
	blocks.difficulty = game.difficulty

# ---- Things, tools and crafting -------------------------------------------

func _back_home(reach: int = 6) -> Vector3i:
	game.travel(CairnWorld.OVERWORLD)
	await _until(func() -> bool: return not game.hud.loading, 60, "back at the start")
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, reach)
	_clear_away()
	return middle

# What a block leaves pops out of it, falls down, and comes along with a player who is near.
# Nothing gets lost if there is no room.
func _drop_checks() -> void:
	var middle := await _back_home()
	var cell := middle + Vector3i(4, 2, 0)
	await _edit(cell, _number("Cobblestone"))
	await _mine(cell, _number("Cobblestone"), _item("Stone pickaxe"))
	_expect(_lying(_item("Cobblestone")) == 1 and game.world.blocks.count_drops() == 1, "What a block leaves pops out of it")
	await _ticks(60)
	var heap: Array = game.world.blocks.describe_drops()[0]
	_expect(absi(int(heap[4]) - middle.y * 1000) < 5 and _have(_item("Cobblestone")) == 0, "It falls to the ground, and stays there while nobody is near")
	_expect(game.world.things.kinds.has(_item("Cobblestone")) and game.world.things.kinds[_item("Cobblestone")].visible, "It is shown")
	game.player = Vector3(int(heap[3]) / 1000.0 - 1.2, middle.y + 0.05, int(heap[5]) / 1000.0)
	await _until(func() -> bool: return _have(_item("Cobblestone")) == 1, 3, "the player picks it up")
	_expect(game.world.blocks.count_drops() == 0, "It is gone from the ground")
	# With a full bag it stays where it is, until something makes room.
	for at: int in range(36): game.bag.slots[at] = Vector3i(World.WOOD, 64, 0)
	game.bag.slots[35] = Vector3i(_item("Coal"), 60, 0)
	game.world.blocks.drop(_item("Coal"), 10, 0, game.player + Vector3.UP, Vector3.ZERO, 0)
	await _ticks(20)
	_expect(_have(_item("Coal")) == 64 and _lying(_item("Coal")) == 6 and game.hud.message.contains("full"), "The player takes as many as there is room for, and learns why the rest stays")
	game.bag.slots[3] = Items.NOTHING
	await _ticks(5)
	_expect(_have(_item("Coal")) == 70 and game.bag.slots[3].y == 6, "And the rest once there is more")
	# Q throws one away, with Ctrl all of them. It cannot be picked up again at once.
	_clear_away()
	await _look(PI / 2, -0.2)
	_choose(World.SOIL, 5)
	_key(KEY_Q, true)
	_key(KEY_Q, false)
	_expect(_have(World.SOIL) == 4 and _lying(World.SOIL) == 1, "Q throws one away")
	var stroke := InputEventKey.new()
	stroke.keycode = KEY_Q
	stroke.ctrl_pressed = true
	stroke.pressed = true
	Input.parse_input_event(stroke)
	Input.flush_buffered_events()
	_expect(_have(World.SOIL) == 0 and _lying(World.SOIL) == 5, "With Ctrl it throws the whole stack")
	await _until(func() -> bool: return game.world.blocks.count_drops() == 1, 5, "things of a kind join")
	_expect(_lying(World.SOIL) == 5 and _have(World.SOIL) == 0, "They lie in one heap ahead of the player")
	# Where water runs it takes them along, and lava burns them.
	_clear_away()
	game.world.blocks.drop(_item("Stick"), 3, 0, Vector3(middle) + Vector3(-3.5, 1, 3.5), Vector3.ZERO, 0)
	await _edit(middle + Vector3i(-4, -1, 3), _number("Lava") + 1)
	await _until(func() -> bool: return game.world.blocks.count_drops() == 0, 5, "lava burns what falls into it")
	await _edit(middle + Vector3i(-4, -1, 3), World.TURF)

# A tool is faster, gets more out of blocks and wears out.
func _tool_checks() -> void:
	var middle := await _back_home()
	var cell := middle + Vector3i(0, 1, -2)
	await _look(0, 0)
	var times := {}
	for held: String in ["Wooden pickaxe", "Stone pickaxe", "Iron pickaxe", "Diamond pickaxe"]:
		await _edit(cell, World.STONE)
		_choose(_item(held))
		await _ticks(2)
		var began := Engine.get_physics_frames()
		_mouse(MOUSE_BUTTON_LEFT)
		await _until(func() -> bool: return game.world.block_at(cell) == World.AIR, 3, "stone breaks")
		times[held] = Engine.get_physics_frames() - began
		_mouse(MOUSE_BUTTON_LEFT, false)
	_expect(absi(times["Wooden pickaxe"] - 69) < 4 and absi(times["Stone pickaxe"] - 36) < 4 and absi(times["Iron pickaxe"] - 24) < 4 and absi(times["Diamond pickaxe"] - 18) < 4, "Better pickaxes are faster, as in Java Edition %s" % times)
	_expect(_lying(_item("Cobblestone")) + _have(_item("Cobblestone")) == 4 and game.bag.slots[0].z == 1, "Stone leaves cobblestone, and the tool wears")
	_clear_away()
	for item: Array in [["Coal ore", "Wooden pickaxe", "Coal"], ["Iron ore", "Stone pickaxe", "Raw iron"], ["Diamond ore", "Iron pickaxe", "Diamond"], ["Oak leaves", "Shears", "Oak leaves"], ["Clay", "", "Clay ball"]]:
		await _edit(cell, _number(item[0]))
		await _mine(cell, _number(item[0]), maxi(_item(item[1]), 0))
		_expect(_lying(_item(item[2])) + _have(_item(item[2])) > 0, "%s leaves %s" % [item[0], item[2]])
	_clear_away()
	for item: Array in [["Stone", ""], ["Iron ore", "Wooden pickaxe"], ["Glass", "Diamond pickaxe"], ["Obsidian", "Iron pickaxe"]]:
		await _edit(cell, _number(item[0]))
		await _mine(cell, _number(item[0]), maxi(_item(item[1]), 0))
	_expect(game.world.blocks.count_drops() == 0, "The wrong tool gets nothing out of a block")
	# The last use breaks it.
	await _edit(cell, World.STONE)
	_choose(_item("Wooden pickaxe"), 1, 58)
	_mouse(MOUSE_BUTTON_LEFT)
	await _until(func() -> bool: return game.world.block_at(cell) == World.AIR, 3, "stone breaks once more")
	_mouse(MOUSE_BUTTON_LEFT, false)
	_expect(game.in_hand() == 0 and game.hud.message.contains("broke"), "A worn out tool breaks")
	# Ice melts, and turf comes back as soil.
	await _edit(cell + Vector3i.DOWN, World.STONE)
	await _edit(cell, World.ICE)
	await _mine(cell, World.ICE, 0)
	_expect(World.BLOCKS[game.world.block_at(cell)].water, "Ice on a block melts")
	await _edit(cell, World.AIR)
	await _still()

# The place on the screen for a slot of the open bag.
func _slot(part: BagScreen.Part, at: int = 0) -> BagScreen.Place:
	return game.screen.parts([part])[at]

# Presses and lets go of a mouse button over a point of the screen.
func _press_at(point: Vector2, button: MouseButton = MOUSE_BUTTON_LEFT, shift: bool = false, twice: bool = false) -> void:
	_point_at(point)
	for down: bool in [true, false]: _hold_at(point, button, down, shift, twice and down)

func _hold_at(point: Vector2, button: MouseButton, down: bool, shift: bool = false, twice: bool = false) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = button
	event.pressed = down
	event.position = point
	event.global_position = point
	event.shift_pressed = shift
	event.double_click = twice
	get_viewport().push_input(event, true)

func _point_at(point: Vector2) -> void:
	var event := InputEventMouseMotion.new()
	event.position = point
	event.global_position = point
	get_viewport().push_input(event, true)

func _on(part: BagScreen.Part, at: int = 0, button: MouseButton = MOUSE_BUTTON_LEFT, shift: bool = false, twice: bool = false) -> void:
	_press_at(_slot(part, at).box.get_center(), button, shift, twice)

func _open_bag() -> void:
	_key(KEY_E, true)
	_key(KEY_E, false)

# Slots work as in Java Edition.
func _bag_checks() -> void:
	await _back_home()
	var wood := World.WOOD
	game.bag.slots[0] = Vector3i(wood, 10, 0)
	game.bag.slots[9] = Vector3i(World.STONE, 60, 0)
	game.bag.slots[10] = Vector3i(World.STONE, 7, 0)
	_open_bag()
	_expect(game.screen != null and game.screen.kind == BagScreen.Kind.BAG and not game.hud.paused, "E opens the bag, and the world goes on")
	_on(Part.HAND, 0, MOUSE_BUTTON_RIGHT)
	_expect(game.bag.held == Vector3i(wood, 5, 0) and game.bag.slots[0].y == 5, "The right button takes half a stack")
	_on(Part.PACK, 5, MOUSE_BUTTON_RIGHT)
	_expect(game.bag.held.y == 4 and game.bag.slots[14] == Vector3i(wood, 1, 0), "And puts down one at a time")
	_on(Part.PACK, 0)
	_expect(game.bag.held == Vector3i(World.STONE, 60, 0) and game.bag.slots[9] == Vector3i(wood, 4, 0), "Different stacks change places")
	_on(Part.PACK, 1)
	_expect(game.bag.held.y == 3 and game.bag.slots[10].y == 64, "Stacks of a kind join, up to 64")
	# Drag over four slots.
	_on(Part.PACK, 2)
	game.bag.held = Vector3i(World.SOIL, 10, 0)
	_hold_at(_slot(Part.PACK, 18).box.get_center(), MOUSE_BUTTON_LEFT, true)
	for at: int in range(18, 22): _point_at(_slot(Part.PACK, at).box.get_center())
	_hold_at(_slot(Part.PACK, 21).box.get_center(), MOUSE_BUTTON_LEFT, false)
	_expect(range(27, 31).all(func(at: int) -> bool: return game.bag.slots[at] == Vector3i(World.SOIL, 2, 0)) and game.bag.held.y == 2, "Dragging spreads a stack out evenly")
	_on(Part.PACK, 18)
	_on(Part.PACK, 18)
	_on(Part.PACK, 18, MOUSE_BUTTON_LEFT, false, true)
	_expect(game.bag.held == Vector3i(World.SOIL, 10, 0), "A double click gathers all of a kind")
	_on(Part.HAND, 4)
	_on(Part.HAND, 4, MOUSE_BUTTON_LEFT, true)
	_expect(game.bag.slots[4].y == 0 and game.bag.slots.slice(9).any(func(stack: Vector3i) -> bool: return stack == Vector3i(World.SOIL, 10, 0)), "Shift sends a stack to the other part of the bag")
	_point_at(_slot(Part.PACK, 1).box.get_center())
	_key(KEY_3, true)
	_key(KEY_3, false)
	_expect(game.bag.slots[2] == Vector3i(World.STONE, 64, 0) and game.bag.slots[10].y == 0, "A number key takes what is under the pointer into the hand")
	_on(Part.HAND, 2)
	_press_at(Vector2(30, 300))
	_expect(game.bag.held.y == 0 and _lying(World.STONE) == 64, "A click outside throws a stack away")
	_on(Part.HAND, 0)
	_open_bag()
	_expect(game.screen == null and _have(wood) == 10 and game.bag.held.y == 0, "E closes the bag, and what was on the pointer is back in it")
	# From a world where the player could carry any number of blocks.
	var before := game.bag
	game.bag = game.Bag.new()
	var counts := {str(World.STONE): 200, str(World.TORCH): 64}
	var kinds := range(20, 55).filter(func(block: int) -> bool: return World.BLOCKS[block].item == block)
	for block: int in kinds: counts[str(block)] = 70
	game.bag.restore_counts(counts, [World.TORCH, World.STONE, 0, 0, 0, 0, 0, 0, 0])
	_expect(game.bag.slots[0] == Vector3i(World.TORCH, 64, 0) and game.bag.slots[1] == Vector3i(World.STONE, 64, 0) and _have(World.STONE) == 200, "Older bags are sorted into stacks")
	var things: int = game.bag.slots.reduce(func(sum: int, stack: Vector3i) -> int: return sum + stack.y, 0) + game.bag.count_rest()
	_expect(things == 264 + kinds.size() * 70 and not game.bag.rest.is_empty(), "What has no room waits, and nothing is lost")
	var waiting := game.bag.rest[0].x
	var had := _have(waiting)
	game.bag.use(5, 64)
	_expect(game.bag.slots[5].y > 0 and _have(waiting) == had, "It moves up into a free slot")
	game.bag = before

# From a log to a stone pickaxe, by hand and with the recipe book.
func _crafting_checks() -> void:
	var middle := await _back_home()
	game.bag.slots[0] = Vector3i(World.WOOD, 3, 0)
	_open_bag()
	_on(Part.HAND, 0)
	_on(Part.GRID, 0, MOUSE_BUTTON_RIGHT)
	_expect(_slot(Part.RESULT).stack == Vector3i(_item("Oak planks"), 4, 0), "A log makes four planks")
	_on(Part.HAND, 0)
	_on(Part.RESULT)
	_expect(game.bag.held == Vector3i(_item("Oak planks"), 4, 0) and game.bag.grid[0].y == 0 and _slot(Part.RESULT).stack.y == 0, "Taking them uses up the log")
	_on(Part.PACK, 0)
	# Planks, sticks and a table from the book.
	var book := func(item: String, shift: bool = false) -> void:
		game.screen.search.text = item
		game.screen._refresh()
		_press_at(game.screen._book_cell(0).get_center(), MOUSE_BUTTON_LEFT, shift)
	book.call("oak planks", true)
	_expect(game.bag.grid[0].y == 2 or game.bag.grid[1].y == 2, "The recipe book puts everything into the grid")
	_on(Part.RESULT, 0, MOUSE_BUTTON_LEFT, true)
	_expect(_have(_item("Oak planks")) == 12 and _have(World.WOOD) == 0, "Shift makes as many as possible")
	book.call("crafting table")
	_on(Part.RESULT, 0, MOUSE_BUTTON_LEFT, true)
	book.call("stick")
	_on(Part.RESULT, 0, MOUSE_BUTTON_LEFT, true)
	_expect(_have(World.TABLE) == 1 and _have(_item("Stick")) == 4 and _have(_item("Oak planks")) == 6, "Planks make a crafting table and sticks")
	game.screen.search.text = "pickaxe"
	game.screen._refresh()
	_expect(game.screen.listed.is_empty(), "A pickaxe does not fit into the small grid")
	_open_bag()
	# Put the table on the ground and open it.
	_choose(World.TABLE)
	await _look(0, -0.7)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.target_block == World.TABLE and _have(World.TABLE) == 0, "The table stands on the ground")
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and game.screen.kind == BagScreen.Kind.TABLE and game.screen.parts([Part.GRID]).size() == 9, "It opens with a grid of nine")
	game.bag.slots[8] = Vector3i(_item("Cobblestone"), 5, 0)
	book.call("stone pickaxe")
	_expect(_slot(Part.RESULT).stack == Vector3i(_item("Stone pickaxe"), 1, 0) and game.bag.grid[4].x == _item("Stick") and game.bag.grid[7].x == _item("Stick"), "Three stones and two sticks make a pickaxe")
	_on(Part.RESULT, 0, MOUSE_BUTTON_LEFT, true)
	book.call("diamond pickaxe")
	_expect(not game.screen.ghost.is_empty() and game.bag.grid.all(func(stack: Vector3i) -> bool: return stack.y == 0) and _slot(Part.RESULT).stack.y == 0, "What cannot be made only shows what it needs")
	# Two worn axes make one that is as good as both, and a little better.
	game.bag.grid[0] = Vector3i(_item("Stone axe"), 1, 100)
	game.bag.grid[8] = Vector3i(_item("Stone axe"), 1, 60)
	game.screen._refresh()
	_on(Part.RESULT)
	_expect(game.bag.held == Vector3i(_item("Stone axe"), 1, 100 + 60 - 131 - 6) and game.bag.grid.all(func(stack: Vector3i) -> bool: return stack.y == 0), "Two worn axes make a better one")
	game.bag.held = Items.NOTHING
	_on(Part.HAND, 8)
	_on(Part.GRID, 4)
	_key(KEY_ESCAPE, true)
	_key(KEY_ESCAPE, false)
	_expect(game.screen == null and not game.hud.paused and _have(_item("Cobblestone")) == 2 and _have(_item("Stone pickaxe")) == 1 and _have(_item("Stick")) == 2, "Esc closes it, and what lay in the grid is back in the bag")
	_expect(game.world.blocks.count_drops() == 0 and middle != Vector3i.ZERO, "Nothing fell to the ground")
	# Sneaking with a block in the hand builds instead of opening.
	_choose(World.STONE, 1)
	_key(KEY_SHIFT, true)
	await _ticks(20)
	await _look(0, -0.62)
	await _click(MOUSE_BUTTON_RIGHT)
	_key(KEY_SHIFT, false)
	_expect(game.screen == null and _have(World.STONE) == 0, "Who sneaks builds against the table")

# Two chests side by side become one. Nothing in them gets lost when they break.
func _chest_checks() -> void:
	var middle := await _back_home()
	var left := middle + Vector3i(0, 0, -2)
	_expect(await _place(left, World.CHEST, Vector3i.DOWN, 3) == CairnWorld.EDIT_DONE and game.world.block_at(left) == World.CHEST + 3, "A chest looks at the player")
	_expect(await _place(left + Vector3i(0, 0, -1), World.CHEST, Vector3i.DOWN, 3) == CairnWorld.EDIT_DONE and game.world.block_at(left) == World.CHEST + 3, "One behind another stays single")
	await _edit(left + Vector3i(0, 0, -1), World.AIR)
	await _look(0, -0.6)
	game.bag.slots[0] = Vector3i(World.STONE, 64, 0)
	game.bag.slots[1] = Vector3i(_item("Iron pickaxe"), 1, 12)
	game.slot = 2
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and game.screen.kind == BagScreen.Kind.CHEST and game.screen.parts([Part.STORE]).size() == 27, "It opens")
	for at: int in range(2): _on(Part.HAND, at, MOUSE_BUTTON_LEFT, true)
	_open_bag()
	_expect(_have(World.STONE) == 0 and game.world.stores[left].slots[0] == Vector3i(World.STONE, 64, 0) and game.world.stores[left].slots[1].z == 12, "Shift puts things into it")
	var right := left + Vector3i.RIGHT
	_expect(await _place(right, World.CHEST, Vector3i.DOWN, 3) == CairnWorld.EDIT_DONE and game.world.block_at(left) == World.CHEST + 7 and game.world.block_at(right) == World.CHEST + 11, "A second one beside it makes a large chest")
	game.bag.slots[0] = Vector3i(World.SOIL, 9, 0)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and game.screen.parts([Part.STORE]).size() == 54 and _slot(Part.STORE, 0).stack.x == World.STONE, "It has 54 slots, the left ones first")
	_on(Part.HAND, 0)
	_on(Part.STORE, 30)
	_open_bag()
	_expect(game.world.stores[right].slots[3] == Vector3i(World.SOIL, 9, 0), "The right half has its own")
	await _edit(right + Vector3i.UP, World.STONE)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen == null and game.hud.message.contains("lid"), "A block on top keeps it shut")
	await _edit(right + Vector3i.UP, World.AIR)
	await _mine(left, World.CHEST + 7)
	_expect(_lying(World.STONE) == 64 and _lying(_item("Iron pickaxe")) == 1 and _lying(World.CHEST) == 1 and _lying(World.SOIL) == 0, "Everything falls out of the half that breaks")
	_expect(game.world.block_at(right) == World.CHEST + 3 and game.world.stores[right].slots[3].y == 9 and not game.world.stores.has(left), "The other half stays, with what is in it")
	await _mine(right, World.CHEST + 3)
	_expect(_lying(World.SOIL) == 9 and _lying(World.CHEST) == 2 and game.world.stores.is_empty(), "And that one too")

# Raw iron and coal make iron while time passes, and only as much as there is fuel for.
func _furnace_checks() -> void:
	var middle := await _back_home()
	var place := middle + Vector3i(0, 0, -2)
	await _place(place, World.FURNACE, Vector3i.DOWN, 3)
	await _look(0, -0.6)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and game.screen.kind == BagScreen.Kind.FURNACE, "A furnace opens")
	game.bag.slots[0] = Vector3i(_item("Raw iron"), 5, 0)
	game.bag.slots[1] = Vector3i(_item("Oak planks"), 2, 0)
	_on(Part.HAND, 0, MOUSE_BUTTON_LEFT, true)
	_on(Part.HAND, 1, MOUSE_BUTTON_LEFT, true)
	var store: BagScreen.Store = game.world.stores[place]
	_expect(store.slots[0] == Vector3i(_item("Raw iron"), 5, 0) and store.slots[1] == Vector3i(_item("Oak planks"), 2, 0), "Shift puts ore on top and fuel below")
	await _ticks(20)
	_expect(store.burns > 280 and store.slots[1].y == 1 and store.done > 0, "The fire burns")
	_expect(game.world.block_at(place) == World.FURNACE + 7 and _light(place + Vector3i(0, 0, 1)).y == 12, "It can be seen, and gives light")
	_on(Part.HAND, 5)
	_open_bag()
	for tick: int in range(580): store.tick()
	await _ticks(60)
	_expect(store.slots[2] == Vector3i(_item("Iron ingot"), 3, 0) and store.slots[0].y == 2 and store.slots[1].y == 0, "Two planks smelt three pieces")
	_expect(store.burns == 0 and game.world.block_at(place) == World.FURNACE + 3 and not game.world.fires.has(place), "Without fuel the fire goes out")
	await _click(MOUSE_BUTTON_RIGHT)
	_on(Part.OUTPUT, 0, MOUSE_BUTTON_LEFT, true)
	_open_bag()
	_expect(_have(_item("Iron ingot")) == 3 and store.slots[2].y == 0, "The iron comes into the bag")
	# A lava bucket is fuel too, and the bucket is left.
	store.slots[1] = Vector3i(_item("Lava bucket"), 1, 0)
	game.world.touch(store)
	await _ticks(20)
	_expect(store.slots[1] == Vector3i(_item("Bucket"), 1, 0) and store.burns > 19900, "Of a lava bucket the bucket is left")
	await _mine(place, World.FURNACE + 7, _item("Stone pickaxe"))
	_expect(_lying(World.FURNACE) == 1 and _lying(_item("Raw iron")) == 2 and _lying(_item("Bucket")) == 1, "When it breaks everything falls out")

func _bucket_checks() -> void:
	var middle := await _back_home()
	var pool := middle + Vector3i(0, -1, -2)
	await _edit(pool, World.WATER_TOP)
	await _still()
	await _look(0, -0.75)
	_choose(_item("Bucket"), 3)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(pool) == World.AIR and _have(_item("Bucket")) == 2 and _have(_item("Water bucket")) == 1, "A bucket takes up water")
	_clear_away()
	_choose(_item("Water bucket"))
	await _look(0, -0.76)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(World.BLOCKS[game.world.block_at(pool)].source and game.in_hand() == _item("Bucket"), "And pours it out again")
	await _edit(pool, World.TURF)
	await _still()

# How many of everything there is: in the bag, in chests and furnaces and on the ground.
func _count_all() -> Dictionary:
	var stacks: Array = game.bag.slots + game.bag.worn + game.bag.grid + game.bag.rest + [game.bag.held]
	for store: BagScreen.Store in game.world.stores.values(): stacks.append_array(store.slots)
	for heap: Array in game.world.blocks.describe_drops(): stacks.append(Vector3i(heap[0], heap[1], heap[2]))
	var sums := {}
	for stack: Vector3i in stacks: if stack.y > 0: sums[stack.x] = sums.get(stack.x, 0) + stack.y
	return sums

# Whether the difference between two counts is nothing, or what a recipe says, any number of times.
func _is_paid(before: Dictionary, after: Dictionary, recipe: int) -> bool:
	if before == after: return true
	if recipe < 0: # Two worn things have become one.
		var gone := before.keys().filter(func(item: int) -> bool: return after.get(item, 0) != before[item])
		return gone.size() == 1 and Items.uses_of(gone[0]) > 0 and after.get(gone[0], 0) == before[gone[0]] - 1 and after.keys().all(func(item: int) -> bool: return before.has(item))
	var about: Dictionary = Items.RECIPES[recipe]
	var times: int = (after.get(about.makes, 0) - before.get(about.makes, 0)) / about.count
	var used := 0
	for item: int in before: if item != about.makes: used += before[item] - after.get(item, 0)
	return times > 0 and used == times * about.wants.reduce(func(sum: int, want: Array) -> int: return sum + want[1], 0)

# Clicks, drags and keys at random, in the bag, at a table, at a furnace and at chests. Nothing
# gets lost or doubled, and what is crafted costs what its recipe says.
func _random_checks() -> void:
	await _back_home()
	seed(9)
	game.set_physics_process(false) # No furnace burns and nobody picks anything up meanwhile.
	var items: Array = ["Oak wood", "Oak planks", "Stick", "Cobblestone", "Coal", "Iron ingot", "Snowball", "Stone pickaxe", "Lava bucket", "Raw iron", "Iron helmet", "Diamond boots", "Shield"].map(_item)
	var wrong := {}
	var crafted := 0
	for round: int in range(96):
		var kind := round % 4 as BagScreen.Kind
		var opened: Array = []
		for number: int in range([0, 0, 1, 2][kind]):
			var store := BagScreen.Store.new(3 if kind == BagScreen.Kind.FURNACE else 27)
			store.cell = Vector3i(number, 300, 0)
			game.world.stores[store.cell] = store
			opened.append(store)
		for at: int in range(game.bag.slots.size()):
			var item: int = items.pick_random()
			if randf() < 0.7: game.bag.slots[at] = Vector3i(item, 1 + randi() % Items.stack_size(item), 0)
		game.open_screen(kind, opened)
		var screen := game.screen
		for step: int in range(60):
			var before := _count_all()
			var recipe := screen._find_recipe() if screen.grid_side > 0 else -1
			var spots: Array = screen.places.map(func(place: BagScreen.Place) -> Vector2: return place.box.get_center())
			if screen.book.has_area(): for index: int in range(20): spots.append(screen._book_cell(index).get_center())
			spots.append(Vector2(20, 300)) # Outside, which throws things away.
			var spot: Vector2 = spots.pick_random() if screen.result[0].y == 0 or randf() < 0.7 else _slot(Part.RESULT).box.get_center()
			var button := MOUSE_BUTTON_LEFT if randf() < 0.6 else MOUSE_BUTTON_RIGHT
			var what: String = ["click", "click", "shift", "drag", "drag", "number", "throw", "other hand"].pick_random()
			match what:
				"click", "shift": _press_at(spot, button, what == "shift")
				"drag":
					_hold_at(spot, button, true)
					for stop: int in range(1 + randi() % 6): _point_at(spots.pick_random())
					_hold_at(spots.pick_random(), button, false)
				_:
					_point_at(spot)
					_key(KEY_Q if what == "throw" else KEY_F if what == "other hand" else KEY_1 + randi() % 9 as Key, true)
			var after := _count_all()
			crafted += int(before != after)
			if not _is_paid(before, after, recipe): wrong[what] = [before, after]
		var full := _count_all()
		game.close_screen()
		if _count_all() != full or game.bag.held.y > 0 or game.bag.grid.any(func(stack: Vector3i) -> bool: return stack.y > 0): wrong.closing = full
		game.world.stores.clear()
		_clear_away()
	_expect(wrong.is_empty() and crafted > 50, "Nothing is lost or doubled, whatever the player clicks: %d crafted, %s" % [crafted, wrong])
	randomize()
	game.set_physics_process(true)

# The travel page takes the player to any place, and knows what makes no sense.
func _teleport_checks() -> void:
	var here := game.player
	game._pause(true)
	game.hud._show_travel()
	var field: LineEdit = game.hud.travel_page.find_children("*", "LineEdit", true, false)[0]
	field.text_submitted.emit("over there")
	_expect(game.hud.paused and game.player == here, "Words lead nowhere")
	field.text_submitted.emit("99999 70 0")
	_expect(game.hud.paused and game.player == here, "Nor does a place outside of the world")
	field.text_submitted.emit("-420 131 77.25")
	_expect(not game.hud.paused and game.hud.loading, "A place in the world does")
	await _until(func() -> bool: return not game.hud.loading, 60, "arriving there")
	await _ticks(20)
	_expect(game.player.is_equal_approx(Vector3(-419.5, 131, 77.25)) and game.flying, "The player is exactly there, and does not fall")
	_expect(game.teleport("300 -200").is_empty(), "Two numbers will do")
	await _until(func() -> bool: return not game.hud.loading, 60, "arriving on the ground")
	await _ticks(30)
	_expect(floori(game.player.x) == 300 and floori(game.player.z) == -200 and (game.grounded or game.in_water) and not game.flying, "Then they stand on the ground")
	_expect(game.teleport("~ ~-40 ~5").is_empty(), "It can count from here")
	await _until(func() -> bool: return not game.hud.loading, 60, "arriving below")
	_expect(not World.BLOCKS[game.world.block_at(Vector3i(game.player.floor()))].solid and floori(game.player.z) == -195, "Nobody ends up in solid rock")
	game.flying = false

# A flower comes loose when the ground under it goes, and gives way to nothing.
func _plant_checks() -> void:
	game.travel(CairnWorld.OVERWORLD)
	await _until(func() -> bool: return not game.hud.loading, 60, "back at the start")
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, 3)
	var poppy := _number("Poppy")
	var grass := _number("Grass")
	var cell := middle + Vector3i(2, 0, 0)
	_expect(game.world.has_support(cell, poppy) and not game.world.has_support(cell + Vector3i.UP, poppy), "Flowers need ground")
	await _edit(cell, poppy)
	_expect(not game.world.has_support(cell + Vector3i.UP, poppy) and game.world.has_support(cell, _number("Sugar cane")), "They do not grow on each other")
	await _look(-PI / 2, -0.75)
	_expect(game.target_block == poppy, "A flower can be aimed at")
	_clear_away()
	await _mine(cell + Vector3i.DOWN, World.TURF)
	await _until(func() -> bool: return game.world.block_at(cell) == 0, 3, "the flower comes loose")
	_expect(_lying(poppy) == 1, "The flower lies there")
	await _edit(cell + Vector3i.DOWN, World.TURF)
	await _edit(cell, grass)
	_choose(grass, 2)
	await _look(-PI / 2, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(cell) == grass and not game.hud.message.contains("edge") and _have(grass) + _lying(grass) == 2 - int(game.world.block_at(cell + Vector3i.LEFT) == grass), "Grass does not take the place of grass")
	await _edit(cell + Vector3i.LEFT, World.AIR)
	_choose(World.STONE, 2)
	await _look(-PI / 2, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(cell) == World.STONE, "A block takes the place of grass")

func _water_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Ocean"): return
	await _ticks(120)
	_expect(game.in_water and game.head_under != 0 and not game.grounded, "The player sinks in the sea")
	_expect(game.air_m.y <= 40 and not game.sky.visible, "One cannot see far under water")
	_key(KEY_SPACE, true)
	await _ticks(240)
	_expect(game.head_under == 0 and game.player.y > 61 and game.player.y < 63, "Space brings the player up to the surface (%.1f)" % game.player.y)
	# Build a block at the surface, swim against it and climb out.
	var cell := Vector3i(game.player.floor()) + Vector3i(2, 0, 0)
	cell.y = 62
	_expect(game.world.block_at(cell) == World.WATER_TOP and await _place(cell, World.STONE) == CairnWorld.EDIT_DONE, "A block can be placed in water")
	await _look(-PI / 2, -0.3)
	_key(KEY_W, true)
	await _until(func() -> bool: return game.grounded and game.player.y > 62.99, 6, "the player climbs out of the water")
	_key(KEY_W, false)
	_key(KEY_SPACE, false)
	_expect(not game.in_water, "The player stands dry")
	_expect(await _mine(cell, World.STONE) == CairnWorld.EDIT_DONE and game.world.block_at(cell) == World.AIR, "The block leaves a hole")
	await _until(func() -> bool: return game.world.block_at(cell) == World.WATER_TOP, 3, "water fills the hole again")

# Water let out of a basin runs seven blocks far, takes the player along, washes flowers
# away and dries up behind a dam. Lava makes stone and cobblestone with it.
func _running_checks() -> void:
	game.travel(CairnWorld.OVERWORLD)
	await _until(func() -> bool: return not game.hud.loading, 60, "back at the start")
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, 9)
	var dam := middle + Vector3i(-7, 0, 0)
	for cell: Vector3i in [Vector3i.ZERO, Vector3i(-2, 0, 0), Vector3i(-1, 0, 1), Vector3i(-1, 0, -1)]: await _edit(dam + cell, World.STONE)
	await _edit(dam + Vector3i.LEFT, World.WATER_TOP)
	var poppy := _number("Poppy")
	_clear_away()
	await _edit(dam + Vector3i(3, 0, 0), poppy)
	await _still()
	_expect(game.world.block_at(dam + Vector3i.RIGHT) == World.AIR, "Water stays in its basin")
	await _mine(dam, World.STONE)
	game.player = Vector3(dam) + Vector3(1.5, 0.05, 0.5)
	await _still()
	var levels: Array = range(9).map(func(step: int) -> int: return roundi(World.BLOCKS[game.world.block_at(dam + Vector3i(step, 0, 0))].level * 9))
	_expect(levels == [7, 6, 5, 4, 3, 2, 1, 0, 0], "Water runs seven blocks and gets lower on the way %s" % [levels])
	_expect(_lying(poppy) + _have(poppy) == 1, "It washes a flower away")
	await _until(func() -> bool: return game.player.x > dam.x + 5, 5, "the water takes the player along")
	_expect(not game.in_water, "One can walk where it is shallow")
	await _edit(dam, World.STONE)
	await _still()
	_expect(range(1, 9).all(func(step: int) -> bool: return game.world.block_at(dam + Vector3i(step, 0, 0)) == World.AIR), "Behind a dam it dries up")
	var lava := _number("Lava")
	await _edit(dam + Vector3i(4, 0, 0), World.WATER_TOP)
	await _still()
	await _edit(dam + Vector3i(4, 3, 0), lava)
	await _still()
	_expect(game.world.block_at(dam + Vector3i(4, 0, 0)) == World.STONE, "Lava that falls into water becomes stone")
	_expect(range(-4, 5).any(func(step: int) -> bool: return game.world.block_at(dam + Vector3i(4 + step, 0, 1)) == _number("Cobblestone") or game.world.block_at(dam + Vector3i(4 + step, 1, 0)) == _number("Cobblestone")) or game.world.block_at(dam + Vector3i(4, 1, 0)) != World.AIR, "And where they meet there is rock")

# Water that has come to rest stays as it is, also if the player goes away and returns.
func _resting_checks() -> void:
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, 9)
	await _still()
	var spring := middle + Vector3i(0, 0, 5)
	await _edit(spring + Vector3i(3, -1, 0), World.AIR)
	await _edit(spring, World.WATER_TOP)
	await _still()
	_expect(game.world.block_at(spring + Vector3i(2, 0, 0)) != World.AIR and game.world.block_at(spring + Vector3i.LEFT) == World.AIR, "Water takes the nearest way down")
	await _edit(spring + Vector3i(-2, -1, 0), World.AIR) # Nearer still, but nothing tells the water.
	await _still()
	var around := _copy(middle, 10)
	await _reload()
	await _still()
	_expect(_copy(middle, 10) == around, "Water at rest is the same after coming back")

# Sand falls when nothing is under it, stone does not, and none of it gets lost.
func _falling_checks() -> void:
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, 9)
	await _still()
	var sand := _number("Sand")
	var post := middle + Vector3i(3, 0, 0)
	for up: int in range(3): await _edit(post + Vector3i.UP * up, World.STONE)
	_choose(sand, 5)
	_expect(await _place(post + Vector3i(1, 2, 0), sand, Vector3i.LEFT) == CairnWorld.EDIT_DONE, "Sand can be placed at the side of a block")
	await _until(func() -> bool: return not game.world.falling.is_empty(), 3, "the sand begins to fall")
	_expect(game.world.block_at(post + Vector3i(1, 2, 0)) == World.AIR, "It leaves its place")
	await _still()
	_expect(game.world.block_at(post + Vector3i.RIGHT) == sand and game.world.falling.is_empty(), "And lands on the ground")
	for up: int in range(3, 7): await _place(post + Vector3i.UP * up, sand)
	await _still()
	_expect(game.world.block_at(post + Vector3i.UP * 6) == sand, "On top of a block it stays")
	for up: int in range(2, -1, -1): await _mine(post + Vector3i.UP * up, World.STONE)
	await _until(func() -> bool: return game.world.falling.size() > 1, 3, "the pillar begins to fall")
	# A world that is left in the middle of this has it all in its place later.
	_expect(game.world.blocks.describe_motion().falling.size() > 1, "What falls is saved with the world")
	game.world.settle()
	_expect(range(4).all(func(up: int) -> bool: return game.world.block_at(post + Vector3i.UP * up) == sand) and game.world.block_at(post + Vector3i.UP * 4) == World.AIR, "A pillar of sand comes down as a pillar")

func _light(cell: Vector3i) -> Vector2i:
	return game.world.blocks.get_light(game.world.terrain, cell)

# The light at the player's height all around a place, to compare it later.
func _lights(middle: Vector3i) -> Array[Vector2i]:
	var lights: Array[Vector2i] = []
	for x: int in range(-8, 9): for z: int in range(-8, 9): lights.append(_light(middle + Vector3i(x, 1, z)))
	return lights

# Night falls and passes. Walls and a roof keep daylight out, and torches replace it.
func _light_checks() -> void:
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, 7)
	await _still()
	game._pause(true)
	game.hud._show_travel()
	_press("Night")
	await _ticks(10)
	_expect(not game.hud.paused and game.Heavens.clock(game.day_seconds).contains(", 22:0") and game.sky.stars.visible, "The night can be called, and the stars are out")
	_expect(game.eye_light == Vector2i(15, 0) and game.Heavens.light_at(game.day_seconds).x < 0.2, "The same sunlight is dim at night")
	var time := game.day_seconds
	await _ticks(60)
	_expect(absf(game.day_seconds - time - 1) < 0.2, "Time passes")
	game.day_seconds = game.Heavens.next(game.day_seconds, 12)
	await _ticks(10)
	_expect(game.Heavens.light_at(game.day_seconds) == Vector3.ONE and game.gloom == 0 and not game.sky.stars.visible, "At noon it is as bright as can be")
	# A torch lights up regions that it does not stand in, and leaves no trace when it is gone.
	var corner := Vector3i(floori(middle.x / 32.0) * 32, 0, floori(middle.z / 32.0) * 32)
	var torch := corner + Vector3i(8, 0, 8)
	torch.y = game.world.find_wall(Vector3(torch.x + 0.5, 200, torch.z + 0.5), Vector3.DOWN * 200)[0].y + 1
	var near := torch + Vector3i(-12, 0, 0)
	var far := torch + Vector3i(-44, 0, 0)
	await _settled()
	var shown := func(cell: Vector3i) -> int: return probe.drawn_content(game.world.terrain, cell)
	var before: Array = [torch, near, far].map(shown)
	_clear_away()
	_expect(await _place(torch, World.TORCH) == CairnWorld.EDIT_DONE, "A torch can be placed on the ground")
	await _settled()
	var lit: Array = [torch, near, far].map(shown)
	_expect(not 0 in before and lit[0] != before[0] and lit[1] != before[1] and lit[2] == before[2], "It lights up the region beside its own, but none farther away")
	_expect(_light(torch) == Vector2i(15, 14) and _light(torch + Vector3i(0, 3, 0)).y == 11, "Its light gets weaker on the way")
	_expect(await _mine(torch, World.TORCH) == CairnWorld.EDIT_DONE and _lying(World.TORCH) == 1, "It can be taken along again")
	await _settled()
	_expect([torch, near, far].map(shown) == before, "Then everything looks as before")
	# A single block high up shades the ground, although it is in another region.
	var high := middle + Vector3i(4, 70, 4)
	await _edit(high, World.STONE)
	_expect(_light(middle + Vector3i(4, 0, 4)).x == 14 and _light(high + Vector3i.UP).x == 15, "What is high up casts a shadow")
	await _edit(high, World.AIR)
	_expect(_light(middle + Vector3i(4, 0, 4)).x == 15, "And the sun comes back when it is gone")
	# A hut without a door.
	for x: int in range(-3, 4): for z: int in range(-3, 4): for y: int in range(0, 5):
		if y == 4 or absi(x) == 3 or absi(z) == 3: await _edit(middle + Vector3i(x, y, z), World.STONE)
	_expect(_light(middle) == Vector2i.ZERO, "No light gets into a closed hut")
	_expect(await _until(func() -> bool: return game.gloom == 1, 5, "the eyes notice the dark"), "It is dark inside")
	_expect(await _place(middle + Vector3i(2, 2, 0), World.TORCH, Vector3i.RIGHT) == CairnWorld.EDIT_DONE and game.world.block_at(middle + Vector3i(2, 2, 0)) != World.TORCH, "A torch can hang on a wall")
	_expect(_light(middle) == Vector2i(0, 10), "It lights up the hut")
	await _edit(middle + Vector3i(-1, 4, 0), World.AIR)
	_expect(_light(middle + Vector3i(-1, 0, 0)).x == 15 and _light(middle).x == 14, "Through a hole in the roof the sun shines on the floor")
	_expect(await _until(func() -> bool: return game.gloom == 0, 5, "the eyes notice the light"), "It is day again")
	await _mine(middle + Vector3i(3, 2, 0), World.STONE)
	await _still()
	_expect(_light(middle).y == 0 and _lying(World.TORCH) + _have(World.TORCH) == 2, "A torch falls with its wall")

# Caves are dark, and what holds on to a block falls when that is gone.
func _cave_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Lush caves"): return
	await _ticks(10)
	var here := Vector3i(game.player.floor())
	_expect(World.BIOMES[game.world.blocks.get_biome(here)].name == "Lush caves" and here.y < 40, "The player arrives in a cave")
	_expect(game.gloom == 1 and game.eye_light.x == 0 and game.sky.visible, "No daylight gets there")
	var slopes := game.world.blocks.get_ground(game.camera.position, 96, game.Heavens.DIRECTIONS)
	_expect(slopes.size() == game.Heavens.DIRECTIONS and Array(slopes).all(func(slope: float) -> bool: return slope > 0 and slope < 2), "The ground reaches up all around, and no sky shines through it")
	_expect(int(probe.missing_terrain(game.world.terrain, game.camera).missing) == 0, "Nothing is missing in the cave")
	await _make_lawn(here, 5)
	var hold := here + Vector3i(2, 4, 0)
	var berries := _number("Glow berries")
	await _edit(hold, World.STONE)
	for down: int in range(1, 4): await _edit(hold + Vector3i.DOWN * down, berries)
	_expect(not game.world.has_support(hold + Vector3i.UP, berries), "Vines need something to hang from")
	_clear_away()
	await _mine(hold, World.STONE)
	await _until(func() -> bool: return game.world.block_at(hold + Vector3i.DOWN * 3) == 0, 3, "the vines fall")
	_expect(_lying(_item("Glow berries")) + _have(_item("Glow berries")) == 3, "They leave berries")
	var wall := here + Vector3i(-2, 3, 2)
	var vine := _number("Vines") # The first of four looks to the west for its wall.
	await _edit(wall, World.STONE)
	for cell: Vector3i in [wall + Vector3i.RIGHT, wall + Vector3i(1, -1, 0)]: await _edit(cell, vine)
	await _edit(wall + Vector3i.LEFT, _number("Glow lichen") + 2) # This one clings to the east.
	_expect(game.world.has_support(wall + Vector3i(1, -1, 0), vine) and not game.world.has_support(wall + Vector3i(2, 0, 0), vine), "Vines cling to a wall or hang from each other")
	await _mine(wall, World.STONE)
	await _until(func() -> bool: return game.world.block_at(wall + Vector3i(1, -1, 0)) == 0 and game.world.block_at(wall + Vector3i.LEFT) == 0, 3, "vines and lichen fall with their wall")
	var spike := _item("Stalagmite")
	var ground := here + Vector3i(2, 0, 2)
	await _edit(hold, World.STONE)
	_expect(await _place(ground, spike) == CairnWorld.EDIT_DONE and game.world.block_at(ground) == spike, "A stalagmite stands on the ground")
	_expect(await _place(hold + Vector3i.DOWN, spike) == CairnWorld.EDIT_DONE and World.BLOCKS[game.world.block_at(hold + Vector3i.DOWN)].hangs, "Under a ceiling it hangs")
	var plant := _number("Chorus plant")
	var root := here + Vector3i(-2, 0, 0)
	for cell: Vector3i in [root, root + Vector3i.UP, root + Vector3i(-1, 1, 0), root + Vector3i(-1, 2, 0)]: await _edit(cell, plant)
	_expect(game.world.has_support(root + Vector3i(-1, 1, 0), plant) and not game.world.has_support(root + Vector3i(-2, 1, 0), plant), "A branch holds on to a stem beside it, but not to another branch")
	await _mine(root, plant)
	await _until(func() -> bool: return game.world.block_at(root + Vector3i(-1, 2, 0)) == 0, 3, "the plant falls")
	_expect(range(4).all(func(n: int) -> bool: return game.world.block_at([root, root + Vector3i.UP, root + Vector3i(-1, 1, 0), root + Vector3i(-1, 2, 0)][n]) == World.AIR) and _lying(_item("Chorus fruit")) + _have(_item("Chorus fruit")) <= 4 and _lying(plant) == 0,
			"Cutting its root fells the whole plant, and some of it leaves fruit")
	await _settled()

# Each world is kept while the player is in another one.
func _travel_checks() -> void:
	game.travel(CairnWorld.OVERWORLD)
	await _until(func() -> bool: return not game.hud.loading, 60, "back at the start")
	var mark := Vector3i(game.player.floor()) + Vector3i(0, 6, 2)
	await _edit(mark, World.STONE)
	for dimension: int in [CairnWorld.NETHER, CairnWorld.THE_END]:
		if not await _go(dimension): return
		await _until(func() -> bool: return game.grounded, 10, "the player lands in another world")
		_expect(game.world.blocks.dimension == dimension and game.world.block_at(mark) != World.STONE, "It is a world of its own")
		_expect(game.in_water == false and World.BLOCKS[game.world.block_at(Vector3i(game.player.floor()) + Vector3i.DOWN)].solid, "The player arrives on solid ground")
		_expect(int(probe.missing_terrain(game.world.terrain, game.camera).missing) == 0, "Nothing is missing there")
		_expect(game.world.find_wall(game.camera.position, -game.camera.basis.z * 4).is_empty(), "The player does not arrive facing a wall")
	game.player = Vector3(3000, 20, 3000) # Far out, where the End has no ground.
	game._sync_pose()
	await _until(func() -> bool: return game.player.x < 1000, 60, "falling into the void ends")
	await _until(func() -> bool: return not game.hud.loading and game.grounded, 60, "the player is back on the island")
	_expect(game.world.blocks.dimension == CairnWorld.THE_END, "Falling out of the world leads back to its start")
	if not await _go(CairnWorld.OVERWORLD): return
	_expect(game.world.block_at(mark) == World.STONE, "The first world is as it was left")

func _click(button: MouseButton) -> void:
	_mouse(button)
	await _ticks(3)
	_mouse(button, false)
	await _ticks(2)

# Walk by keyboard only, in one direction, and climb whatever is in the way.
func _walking_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Plains"): return
	var from := game.player
	var lowest := from.y
	var highest := from.y
	game.camera.rotation = Vector3(-0.2, 0.6, 0)
	_key(KEY_W, true)
	_key(KEY_SPACE, true)
	for step: int in range(60):
		await _ticks(10)
		lowest = minf(lowest, game.player.y)
		highest = maxf(highest, game.player.y)
	_key(KEY_W, false)
	_key(KEY_SPACE, false)
	var walked := Vector2(game.player.x - from.x, game.player.z - from.z).length()
	_expect(walked > 34, "Ten seconds of walking covers the ground (%.1f m)" % walked)
	_expect(highest - lowest > 0.9, "Walking follows the ground (%.1f m)" % (highest - lowest))
	_expect(game.blocked_moves == 0, "Terrain is always there before the player")
	# Sprint over a lawn, then rise into the air and come down again.
	await _make_lawn(Vector3i(game.player.floor()), 8)
	game.camera.rotation = Vector3.ZERO
	from = game.player + Vector3(0, 0, 7)
	game.player = from
	_key(KEY_CTRL, true)
	_key(KEY_W, true)
	await _ticks(120)
	_key(KEY_W, false)
	_key(KEY_CTRL, false)
	_expect(absf((from.z - game.player.z) / 2 - game.SPRINT_SPEED) < 0.2, "Ctrl makes the player sprint (%.1f m/s)" % ((from.z - game.player.z) / 2))
	for tap: int in range(2):
		_key(KEY_SPACE, true)
		await _ticks(2)
		_key(KEY_SPACE, false)
		await _ticks(2)
	_expect(game.flying, "Pressing Space twice starts flight")
	_key(KEY_SPACE, true)
	await _ticks(60)
	_key(KEY_SPACE, false)
	var height := game.player.y
	await _ticks(30)
	_expect(height > from.y + 6 and is_equal_approx(game.player.y, height), "Flying goes up and stays there")
	_key(KEY_SHIFT, true)
	await _until(func() -> bool: return game.grounded, 5, "the player lands")
	_key(KEY_SHIFT, false)
	await _ticks(2)
	_expect(not game.flying and absf(game.player.y - from.y) < 0.1, "Landing ends the flight")

# The pause screen changes how far the player sees, and no gap ever shows.
func _distance_checks() -> void:
	var usual := Settings.render_distance
	_expect(game.view_m == usual * 16, "The player sees as far as the setting says")
	for chunks: int in [10, 4, usual]:
		game._pause(true)
		game.hud.options.distance.value = chunks
		game.hud.resume_button.pressed.emit()
		var gaps := [0]
		await _until(func() -> bool:
			gaps[0] += int(probe.missing_terrain(game.world.terrain, game.camera).missing)
			return game.view_m == chunks * 16 and game.change_seconds <= 0 and not game.catching_up, 45, "a render distance of %d chunks" % chunks)
		_expect(gaps[0] == 0, "No gap shows while changing to %d chunks" % chunks)
		_expect(game.camera.far == chunks * 16 and game.air_m.y == chunks * 16, "The view ends in the haze at %d chunks" % chunks)
		for turn: int in range(4):
			await _look(turn * PI / 2, -0.2)
			gaps[0] += int(probe.missing_terrain(game.world.terrain, game.camera).missing)
		_expect(gaps[0] == 0, "Nothing is missing around the player at %d chunks" % chunks)
	var path := "user://settings-check.cfg"
	Settings.set_render_distance(99)
	Settings.set_brightness(85)
	Settings.set_volume(40, 2)
	Settings.captions = true
	Settings.keep(path)
	Settings.set_render_distance(usual)
	Settings.set_brightness(50)
	Settings.set_volume(100, 2)
	Settings.captions = false
	Settings.restore(path)
	DirAccess.remove_absolute(path)
	_expect(Settings.render_distance == Settings.FARTHEST and Settings.brightness == 85 and Settings.volumes == [100, 100, 40, 100, 100, 100] and Settings.captions, "The settings are kept within their range and remembered")
	Settings.set_render_distance(usual)
	Settings.set_brightness(50)
	Settings.set_volume(100, 2)
	Settings.captions = false

# One region that is too detailed must not stop the rest of the world from updating.
func _detail_checks() -> void:
	var base := Vector3i(floori(game.player.x / 32.0) * 32, 128, floori(game.player.z / 32.0) * 32)
	var placed := 0
	var refused := CairnWorld.EDIT_DONE
	for index: int in range(32 * 32 * 16):
		var cell := base + Vector3i(index / 16 % 32, index % 16 * 2 + (index / 16 + index / 512) % 2, index / 512)
		if cell.y in [base.y, base.y + 31] or posmod(cell.x, 32) in [0, 31] or posmod(cell.z, 32) in [0, 31]: continue
		refused = game.world.blocks.try_edit(game.world.terrain, cell, 0, World.STONE) as CairnWorld.EditResult
		while refused == CairnWorld.EDIT_BUSY:
			await get_tree().process_frame
			refused = game.world.blocks.try_edit(game.world.terrain, cell, 0, World.STONE) as CairnWorld.EditResult
		if refused != CairnWorld.EDIT_DONE: break
		placed += 1
	_expect(refused == CairnWorld.EDIT_TOO_DETAILED, "An over-detailed region is refused")
	_expect(placed == 16384 / 6, "It is refused exactly at the limit (%d blocks)" % placed)
	await _settled()
	var ground := game.world.find_wall(game.player + Vector3(2, 3, 2), Vector3.DOWN * 40)
	probe.start_edit_trace()
	_expect(not ground.is_empty() and await _mine(ground[0], ground[4]) == CairnWorld.EDIT_DONE, "Mining still works afterwards")
	await _settled()
	_expect(int(probe.edit_trace().shown) >= 1, "Terrain still updates afterwards")
	probe.finish_edit_trace()

# The land around the player is unloaded and loaded again.
func _reload() -> void:
	var home := game.player
	game.scripted = true
	game.set_physics_process(false)
	game.world.viewer.position = home + Vector3(900, 0, 0)
	await _ticks(4)
	await _settled()
	_expect(not game.world.is_loaded(AABB(home, Vector3.ONE)), "Distant terrain is unloaded")
	game.world.viewer.position = home
	await _ticks(4)
	await _settled()
	game.set_physics_process(true)
	game.scripted = false

# Changes survive leaving the area and coming back.
func _return_checks() -> void:
	var changed := Vector3i(game.player.floor()) + Vector3i(2, 3, 0)
	await _edit(changed, World.STONE)
	await _reload()
	_expect(game.world.block_at(changed) == World.STONE, "A placed block is still there after coming back")

# ---- Survival -------------------------------------------------------------

# The world goes on so many times as fast, in steps as small as always.
func _hurry(times: int) -> void:
	Engine.physics_ticks_per_second = 60 * times
	Engine.time_scale = times
	Engine.max_physics_steps_per_frame = 8 * times

# What a city guard sends out follows the player around, and lets them float.
func _guard_checks() -> void:
	var middle := await _back_home(12)
	var blocks := game.world.blocks
	_nobody()
	game.set_difficulty(2)
	game._change_mode()
	await _rest(middle)
	Sounds.main.history.clear()
	Sounds.main.keeps_history = true
	var ground := Vector3(middle) + Vector3(0.5, 0, 0.5)
	var guard := _meet("City guard", ground + Vector3(0, 0, -7))
	if not await _until(func() -> bool: return _health() < 20, 25, "a spark hits"): return
	_expect(game.survival.life.get_harm() == CairnLife.SPARK and absf(20 - _health() - 4) < 0.01 and game.survival.life.is_lifted(), "It costs four points, and the ground lets go (%.1f)" % (20 - _health()))
	_expect(blocks.get_creature(guard).position.is_equal_approx(ground + Vector3(0, 0, -7)), "The guard stays where it is")
	_nobody() # Another spark that is on its way would push them once more.
	await _ticks(60)
	var low := game.player.y
	await _ticks(120)
	_expect(absf(game.player.y - low - 1.81) < 0.12 and not game.grounded, "The player floats upwards, nearly one block in a second (%.2f in two)" % (game.player.y - low))
	game.survival.life.eat(_item("Milk bucket"), 99)
	await _until(func() -> bool: return game.grounded, 10, "milk brings them down")
	var heard := _heard()
	_expect("guard_open" in heard and "guard_shoot" in heard and "spark_hit" in heard, "One can hear it open, send out a spark, and the spark strike")
	# Whoever hits a spark puts it out.
	_heal()
	_meet("City guard", ground + Vector3(0, 0, -7))
	game.world.blocks.minds = true
	var out := false
	for tick: int in range(1500):
		await _ticks(1)
		game.survival.life.restore({"health": 20, "lifted": 0})
		for place: Vector3 in blocks.list_sparks():
			var way := place - game.camera.position
			if way.length() > 2.8: continue
			game.camera.rotation = Vector3(atan2(way.y, Vector2(way.x, way.z).length()), atan2(-way.x, -way.z), 0)
			game._sync_pose()
			await _click(MOUSE_BUTTON_LEFT)
			out = "spark_break" in _heard()
		if out: break
	_expect(out, "A blow puts out a spark")
	Sounds.main.keeps_history = false
	_nobody()
	game._change_mode()
	game.set_difficulty(game.difficulty)
	_clear_away()

# A city on the islands far out in the End, with its treasure, and the gates that lead there and back.
func _city_checks() -> void:
	game._pause(true)
	_press("Travel")
	await _ticks(2)
	_press("End city")
	await _ticks(2)
	if not await _until(func() -> bool: return not game.hud.loading, 90, "arriving at a city"): return
	var way := -game.camera.basis.z
	var ahead := Vector3(way.x, 0, way.z).normalized() * 50
	var seen := {}
	for turn: float in [-0.4, -0.2, 0.0, 0.2, 0.4]: for up: int in [3, 10, 17]:
		var met := game.world.blocks.look(game.world.terrain, game.player + Vector3.UP * up, ahead.rotated(Vector3.UP, turn))
		if not met.is_empty(): seen[_name_at(met[0])] = true
	_expect(game.world.blocks.dimension == CairnWorld.THE_END and Vector2(game.player.x, game.player.z).length() > 700 and seen.has("End stone bricks"), "One arrives before a city far out and sees it (%s)" % [seen.keys()])
	# Its treasure lies high up in one of the towers.
	var treasure: Array[Vector3i] = []
	var here := Vector3i(game.player.floor())
	for x: int in range(-90, 91): for z: int in range(-90, 91): for y: int in range(here.y, 126):
		var cell := Vector3i(here.x + x, y, here.z + z)
		if World.BLOCKS[game.world.block_at(cell)].loot: treasure.append(cell)
	if treasure.size() > 0:
		var chest := treasure[0]
		game.flying = true
		game.player = Vector3(chest) + Vector3(0.5, 1.2, 0.5)
		await _ticks(5)
		await _settled()
		var stores: Array = game.world.open_stores(chest)
		_expect(treasure.size() in [2, 4] and stores.size() == 1 and stores[0].slots.any(func(stack: Vector3i) -> bool: return stack.y > 0) and _name_at(chest) == "Chest", "There are finds in its chests (%d)" % treasure.size())
	# A gate of the main island leads far out, and the one there leads back.
	game.travel(CairnWorld.THE_END)
	if not await _until(func() -> bool: return not game.hud.loading, 60, "arriving on the main island"): return
	var near := func() -> Array: return range(8).filter(func(n: int) -> bool: return game.portals.films.size() == 16 and game.portals.films[n] != null)
	if not await _until(func() -> bool: return not near.call().is_empty(), 40, "a gate stands on the island"): return
	var gate: int = near.call()[0]
	var film: Vector3i = game.portals.films[gate]
	_expect(_name_at(film) == "End gateway" and absf(Vector2(film.x, film.z).length() - 76) < 10, "It is between the pillars and the coast")
	game.player = Vector3(film) + Vector3(0.5, 0.3, 0.5)
	if not await _passed(): return
	var far: Variant = game.portals.films[gate + 8]
	_expect(far != null and _name_at(far) == "End gateway" and Vector2(game.player.x, game.player.z).length() > 780 and Vector3(far).distance_to(game.player) < 4 and not game.portals.is_under_way(), "It leads to another one on the islands far out")
	if far == null: return
	await _ticks(30)
	_expect(not game.hud.loading and game.grounded, "Whoever comes out of it stands beside it")
	game.player = Vector3(far) + Vector3(0.5, 0.3, 0.5)
	if not await _passed(): return
	_expect(game.portals.films[gate] == film and Vector3(film).distance_to(game.player) < 4, "And that one leads back")

# Nothing has happened to the player yet, and nothing heals by itself.
func _heal(what: Dictionary = {}) -> void:
	game.stop()
	game.vertical = 0
	game.survival.calm()
	var life := {"health": 20, "hunger": 17, "saturation": 0, "effort": 0, "spared": 0, "waited": 0, "mends": 0, "lent": 0, "lent_for": 0}
	life.merge(what, true)
	game.survival.life.restore(life)

func _health() -> float:
	return game.survival.life.get_health()

# Stands where nothing can happen until the last hit is forgotten, and is well again.
func _rest(at: Vector3i, what: Dictionary = {}) -> void:
	game.player = World.standing_on(at)
	_heal(what)
	await _ticks(36)
	_heal(what)

# How much health a fall costs, from so many blocks above a height.
func _fall(onto: Vector3, blocks: float) -> float:
	game.player = onto + Vector3.UP * blocks
	_heal()
	await _ticks(1)
	await _until(func() -> bool: return game.grounded or game.in_water or game.survival.touches(game.survival.SOFT), 10, "the player lands", true)
	await _ticks(2)
	return 20 - _health()

# How much health it costs to be here for so many ticks, from the first hit on.
func _suffer(ticks: int, what: String) -> float:
	var hits: int = game.survival.life.get_hits()
	if not await _until(func() -> bool: return game.survival.life.get_hits() > hits, 5, what + " hurts", true): return 0
	await _ticks(ticks * 3)
	return 20 - _health()

# Everything that the Minecraft wiki lists and that exists here, with its numbers.
func _harm_checks() -> void:
	var middle := await _back_home(7)
	game.weather.choose(game.Weather.CLEAR) # Measure uninterrupted burning on dry ground.
	game._pause(true)
	_press("Mode: Creative")
	_expect(game.survival.on and game.hud.mode_button.text == "Mode: Survival", "In a creative world one can try to survive")
	_press("Resume")
	_hurry(4)
	var air := middle + Vector3i(0, 0, 4) # Where nothing is.
	var ground := Vector3(middle) + Vector3(0.5, 0, 0.5)
	for fall: Array in [[3.0, 0.0], [3.5, 1.0], [4.0, 1.0], [10.0, 7.0], [22.0, 19.0]]:
		await _rest(air)
		var cost := await _fall(ground, fall[0])
		_expect(cost == fall[1], "A fall of %.1f blocks costs %.0f points (%.1f)" % [fall[0], fall[1], cost])
	_expect(game.survival.life.get_harm() == CairnLife.FALL and game.survival.hit_ago < 1 and absf(game.camera.rotation.z) > 0.01, "The player sees what happened, and the view tilts")
	# Softly into something. Lava makes the fall shorter as well, but it burns.
	await _edit(middle + Vector3i.LEFT, World.STONE)
	for item: Array in [["Water", World.WATER_TOP, 0], ["Sweet berry bush", World.BUSH, 0], ["Powder snow", game.Survival.POWDER, 0], ["Vines", _number("Vines"), 0], ["Stalagmite", _item("Stalagmite"), 19]]:
		await _rest(air)
		await _edit(middle, item[1])
		var cost := await _fall(ground + Vector3.UP * int(item[0] == "Stalagmite"), 10.5)
		_expect(cost == item[2] and (cost == 0 or game.survival.life.get_harm() == CairnLife.SPIKE), "Falling onto %s costs %d points (%.1f)" % [item[0], item[2], cost])
		await _edit(middle, World.AIR)
		await _still()
	await _edit(middle + Vector3i.LEFT, World.AIR)
	# What hurts all the time strikes twice a second, and what burns goes on burning.
	var sand := _number("Sand")
	var harms: Array = [ # What it is, where, what it is called here, what it costs in a second and a half, and for how many ticks it burns on.
		[_number("Cactus"), Vector3i.RIGHT, CairnLife.CACTUS, 3, 0], [_number("Magma"), Vector3i.DOWN, CairnLife.MAGMA, 3, 0],
		[_number("Fire"), Vector3i.ZERO, CairnLife.FLAMES, 3, 160], [_number("Soul fire"), Vector3i.ZERO, CairnLife.FLAMES, 6, 160],
		[game.LAVA + 1, Vector3i.ZERO, CairnLife.LAVA, 12, 300], [World.RIPE_BUSH, Vector3i.ZERO, CairnLife.THORNS, 3, 0]]
	for item: Array in harms:
		var block: String = World.BLOCKS[item[0]].name
		await _rest(air)
		await _edit(middle + item[1], item[0])
		if item[2] == CairnLife.CACTUS:
			await _edit(middle + Vector3i(1, -1, 0), sand)
			await _edit(middle + item[1], item[0])
		game.scripted = true
		game.camera.rotation = Vector3.ZERO
		game.player = World.standing_on(middle)
		if item[2] in [CairnLife.CACTUS, CairnLife.THORNS]:
			await _ticks(40)
			_heal() # Getting there counts as moving.
			await _ticks(60)
			_expect(_health() == 20, "%s leaves alone who stands still beside or inside it" % block)
			game.wish = Vector2.RIGHT if item[2] == CairnLife.CACTUS else Vector2(0, 1)
		if item[2] == CairnLife.THORNS: game.speed = 0.5 # So that they stay inside.
		var cost := await _suffer(29, block)
		_expect(cost == item[3] and game.survival.life.get_harm() in [item[2], CairnLife.BURNING if item[2] == CairnLife.FLAMES else item[2]], "%s costs %d points in a second and a half (%.1f)" % [block, item[3], cost])
		_expect(game.survival.life.is_burning() == (item[4] > 0), "%s %s" % [block, "sets the player on fire" if item[4] > 0 else "does not burn"])
		game.wish = Vector2.ZERO
		game.speed = game.WALK_SPEED
		if item[2] == CairnLife.LAVA: _expect(game.head_under == 0 and game.in_water, "Lava carries the player")
		if item[2] == CairnLife.CACTUS:
			await _rest(air)
			game.player = Vector3(middle + item[1]) + Vector3(0.5, 1, 0.5)
			_expect(await _suffer(9, "standing on a cactus") == 1, "Its top hurts as well")
		if item[2] == CairnLife.MAGMA:
			await _rest(air)
			game.sneaking = true
			game.player = World.standing_on(middle)
			await _ticks(60)
			_expect(_health() == 20, "Who sneaks does not burn their feet")
			game.sneaking = false
		if item[2] == CairnLife.FLAMES and item[0] == _number("Fire"):
			game.player = World.standing_on(air)
			await _ticks(3)
			var left := _health()
			await _ticks(3 * 62)
			_expect(left - _health() == 3 and game.survival.life.get_harm() == CairnLife.BURNING, "Burning costs a point a second")
			await _until(func() -> bool: return not game.survival.life.is_burning(), 8, "the flames go out")
			_expect(absf(left - _health() - 8) <= 1, "They go out after eight seconds (%.0f)" % (left - _health()))
			_heal({"burns": 100})
			await _edit(air + Vector3i.RIGHT, World.WATER_TOP)
			game.player = World.standing_on(air + Vector3i.RIGHT)
			await _ticks(6)
			_expect(not game.survival.life.is_burning() and _health() == 20, "Water puts them out")
			await _edit(air + Vector3i.RIGHT, World.AIR)
			await _still()
		await _edit(middle + item[1], World.AIR if item[1] != Vector3i.DOWN else World.TURF)
		if item[2] == CairnLife.CACTUS: await _edit(middle + Vector3i(1, -1, 0), World.TURF)
		game.scripted = false
		await _still()
	# Under water the breath lasts for 15 seconds.
	for y: int in range(-3, 0): for x: int in range(-1, 2): for z: int in range(-1, 2): await _edit(middle + Vector3i(x, y, z), World.STONE if x != 0 or z != 0 else World.WATER_TOP if y == -1 else World.WATER)
	await _rest(air)
	game.player = World.standing_on(middle + Vector3i.DOWN * 3)
	var began: int = game.survival.life.get_air()
	await _ticks(3 * 100)
	_expect(began == 300 and absi(game.survival.life.get_air() - 200) < 4, "Under water the air runs out (%d of 300 after 5 seconds)" % game.survival.life.get_air())
	game.survival.life.restore({"air": 6})
	_expect(await _suffer(45, "drowning") == 6 and game.survival.life.get_harm() == CairnLife.DROWNING, "Then it costs two points a second")
	game.player = World.standing_on(air)
	await _ticks(3 * 17)
	_expect(absi(game.survival.life.get_air() - 125) < 12, "In the air every bubble is back after four ticks (%d)" % game.survival.life.get_air())
	for y: int in range(-3, 0): for x: int in range(-1, 2): for z: int in range(-1, 2): await _edit(middle + Vector3i(x, y, z), World.TURF if y == -1 else World.SOIL)
	await _still()
	# Sand over the head.
	for item: Array in [[World.LEAVES, 0], [sand, 3]]:
		await _rest(air)
		game.player = World.standing_on(middle)
		for up: int in range(2): await _edit(middle + Vector3i.UP * up, item[0])
		var cost := 0.0
		if item[1] > 0: cost = await _suffer(29, "sand")
		else:
			await _ticks(60)
			cost = 20 - _health()
		_expect(cost == item[1] and game.survival.touches(CairnLife.SMOTHERED) == (item[1] > 0), "Eyes inside of %s cost %d points in a second and a half (%.1f)" % [World.BLOCKS[item[0]].name.to_lower(), item[1], cost])
		for up: int in range(1, -1, -1): await _edit(middle + Vector3i.UP * up, World.AIR)
	for turn: int in range(4):
		await _rest(air)
		game.player = World.standing_on(middle)
		await _look(turn * 1.6, turn * 0.5 - 0.8)
		for up: int in range(2): await _edit(middle + Vector3i.UP * up, sand)
		await _ticks(3)
		_expect(game.target != null and game.target.position == middle + Vector3i.UP, "Somebody buried has the block around their head before them")
		_mouse(MOUSE_BUTTON_LEFT)
		await _until(func() -> bool: return game.world.block_at(middle + Vector3i.UP) == World.AIR, 6, "the player digs free")
		_mouse(MOUSE_BUTTON_LEFT, false)
	await _edit(middle, World.AIR)
	# Cold.
	await _edit(middle + Vector3i.DOWN, game.Survival.POWDER)
	await _rest(air)
	game.player = World.standing_on(middle)
	await _ticks(30)
	_expect(absf(game.player.y - middle.y + 1) < 0.01 and game.survival.touches(CairnLife.IN_POWDER), "The player sinks into powder snow")
	await _until(func() -> bool: return game.survival.life.get_frost() == CairnLife.FROZEN, 8, "the player freezes")
	_expect(_health() == 20 and absf(game.survival.pace() - 0.5) < 0.01, "After seven seconds the player is slow with cold")
	_expect(await _suffer(41, "the cold") == 2 and game.survival.life.get_harm() == CairnLife.FREEZING, "And then it hurts every other second")
	game.scripted = true
	game.wish = Vector2.UP
	game.jumping = true
	await _until(func() -> bool: return game.player.y >= middle.y, 4, "the player climbs out of the snow")
	await _ticks(60)
	game.wish = Vector2.ZERO
	game.jumping = false
	game.scripted = false
	await _ticks(3 * 70)
	_expect(game.survival.life.get_frost() == 0, "Outside of it one gets warm again")
	_heal({"burns": 100})
	game.player = World.standing_on(middle)
	await _until(func() -> bool: return game.world.block_at(middle + Vector3i.DOWN) == World.AIR, 3, "the snow is gone")
	_expect(not game.survival.life.is_burning(), "Who burns goes out in powder snow, and melts it")
	await _edit(middle + Vector3i.DOWN, World.TURF)
	# Hunger.
	await _rest(air, {"health": 3, "hunger": 0})
	await _until(func() -> bool: return _health() < 3, 6, "hunger hurts")
	await _ticks(3 * 200)
	_expect(_health() == 1 and game.survival.life.get_harm() == CairnLife.STARVING and not game.survival.is_dead(), "Hunger takes all but the last half of a heart")
	await _rest(air, {"health": 10, "hunger": 20})
	await _ticks(3 * 165)
	_expect(_health() == 12, "Who is well fed gets two points back in eight seconds (%.1f)" % (_health() - 10))
	await _rest(air, {"health": 10, "hunger": 20, "saturation": 12})
	await _ticks(3 * 23)
	_expect(_health() == 12, "And twice a second right after a good meal (%.1f)" % (_health() - 10))
	# Nothing of all that in creative mode.
	await _rest(air)
	game._pause(true)
	_press("Mode: Survival")
	_press("Resume")
	game.player = ground + Vector3.UP * 30
	await _ticks(2)
	await _until(func() -> bool: return game.grounded, 10, "the player lands once more")
	_expect(not game.survival.on and _health() == 20, "In creative mode nothing hurts")
	_hurry(1)

# How fast the player gets along where something holds them back.
func _moving_checks() -> void:
	var middle := await _back_home(7)
	game._change_mode()
	game.scripted = true
	game.camera.rotation = Vector3.ZERO
	var timed := func(from: Vector3, ticks: int, what: Dictionary = {}) -> Vector3:
		_heal(what)
		game.wish = Vector2.UP
		game.sprinting = not what.is_empty()
		game.player = from
		await _ticks(12)
		var began := game.player
		await _ticks(ticks)
		return (game.player - began) / ticks * 60
	var south := Vector3(middle) + Vector3(0.5, 0.05, 6.5)
	var way: Vector3 = await timed.call(south, 40, {"hunger": 7})
	_expect(absf(-way.z - game.SPRINT_SPEED) < 0.1, "With seven points of hunger one can sprint (%.2f m/s)" % -way.z)
	way = await timed.call(south, 40, {"hunger": 6})
	_expect(absf(-way.z - game.WALK_SPEED) < 0.1, "With six one can only walk (%.2f m/s)" % -way.z)
	for item: Array in [[World.BUSH, 1.55], [game.Survival.POWDER, 1.77]]:
		for step: int in range(7): await _edit(middle + Vector3i(0, 0, step), item[0])
		way = await timed.call(south, 40)
		_expect(absf(-way.z - item[1]) < 0.1, "%s holds the player back (%.2f m/s)" % [World.BLOCKS[item[0]].name, -way.z])
		for step: int in range(7): await _edit(middle + Vector3i(0, 0, step), World.AIR)
	# Up a wall of vines, down again, and staying there.
	for up: int in range(8):
		await _edit(middle + Vector3i(0, up, -1), World.STONE)
		await _edit(middle + Vector3i(0, up, 0), _number("Vines") + 2)
	way = await timed.call(Vector3(middle) + Vector3(0.5, 0.05, 0.5), 60)
	_expect(absf(way.y - game.CLIMB_SPEED) < 0.1, "Against a wall with vines one climbs (%.2f m/s)" % way.y)
	game.wish = Vector2.ZERO
	game.sneaking = true
	await _ticks(20)
	var height := game.player.y
	await _ticks(60)
	_expect(is_equal_approx(game.player.y, height) and not game.grounded, "Who sneaks holds on")
	game.sneaking = false
	await _ticks(20)
	height = game.player.y
	await _ticks(20)
	_expect(absf((height - game.player.y) * 3 - game.HOLD_SPEED) < 0.1, "Who lets go slides down slowly (%.2f m/s)" % ((height - game.player.y) * 3))
	await _until(func() -> bool: return game.grounded, 5, "the player is back on the ground")
	_expect(_health() == 20, "And is not hurt")
	for up: int in range(7, -1, -1): for deep: int in range(2): await _edit(middle + Vector3i(0, up, -deep), World.AIR)
	# Effort makes hungry: 40 metres of sprinting are a point, and so are 80 jumps from standing.
	_heal({"effort": 3.9, "hunger": 15})
	game.jumping = true
	await _ticks(150)
	game.jumping = false
	_expect(game.survival.life.get_hunger() == 14, "Jumping makes hungry")
	game.scripted = false
	game._change_mode()
	await _still()

# Eats with the right button held down, picks berries and plants some, and fills a bucket with snow.
func _eating_checks() -> void:
	var middle := await _back_home(7)
	game._change_mode()
	_heal({"hunger": 10})
	var apple := _item("Apple")
	_choose(apple, 3)
	await _look(0, 0.6)
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(60)
	_expect(game.survival.meal == apple and _have(apple) == 3 and game.survival.pace() < 0.21 and not game.world.blocks.show_chips(middle).is_empty(), "Eating takes a while, slows down and leaves crumbs")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	await _ticks(6)
	_expect(game.survival.meal == 0 and _have(apple) == 3 and game.survival.life.get_hunger() == 10, "Who lets go has not eaten it")
	var began := Engine.get_physics_frames()
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return _have(apple) == 2, 4, "the apple is eaten")
	_expect(absi(Engine.get_physics_frames() - began - 96) < 8 and game.survival.life.get_hunger() == 14 and absf(game.survival.life.get_saturation() - 2.4) < 0.01, "An apple takes 1.6 seconds and four points of hunger away")
	await _until(func() -> bool: return _have(apple) == 1, 4, "the next one follows")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	await _ticks(3)
	_heal({"hunger": 20})
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_have(apple) == 1 and game.hud.message == "You are not hungry", "Who is full does not eat")
	_heal({"hunger": 10})
	_choose(_item("Mushroom stew"))
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return game.in_hand() == _item("Bowl"), 4, "the stew is eaten")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_expect(game.survival.life.get_hunger() == 16 and game.bag.slots[0] == Vector3i(_item("Bowl"), 1, 0), "Of a stew the bowl is left")
	_heal({"hunger": 10})
	_choose(_item("Dried kelp"), 2)
	began = Engine.get_physics_frames()
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return _have(_item("Dried kelp")) == 1, 4, "the kelp is eaten")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_expect(absi(Engine.get_physics_frames() - began - 48) < 8 and game.survival.life.get_hunger() == 11, "Dried kelp is eaten in half the time")
	# Berries on turf become a bush. On stone nothing grows, so they are eaten.
	var berries := _item("Sweet berries")
	var ahead := middle + Vector3i(0, 0, -2)
	_clear_away()
	_choose(berries, 4)
	await _look(0, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(ahead) == World.BUSH and _have(berries) == 3 and game.survival.meal == 0, "Berries can be planted")
	await _edit(ahead, World.AIR)
	await _edit(ahead + Vector3i.DOWN, World.STONE)
	await _ticks(20)
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return _have(berries) == 2, 4, "berries are eaten")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_expect(game.world.block_at(ahead) == World.AIR and game.survival.life.get_hunger() == 13, "Where nothing grows they are eaten")
	# Picking leaves the plant, breaking it does not.
	await _edit(ahead + Vector3i.DOWN, World.TURF)
	for plant: Array in [[World.RIPE_BUSH, World.BUSH, berries, 2, 3], [World.RIPE_VINE, World.VINE, _item("Glow berries"), 1, 1]]:
		_clear_away()
		if plant[0] == World.RIPE_VINE: await _edit(ahead + Vector3i.UP, World.STONE)
		await _edit(ahead, plant[0])
		await _look(0, -0.6)
		await _click(MOUSE_BUTTON_RIGHT)
		var got := _lying(plant[2]) + _have(plant[2])
		_expect(game.world.block_at(ahead) == plant[1] and got >= plant[3] and got <= plant[4], "%s can be picked (%d berries)" % [World.BLOCKS[plant[0]].name, got])
		await _click(MOUSE_BUTTON_RIGHT)
		_expect(game.world.block_at(ahead) == plant[1] and _lying(plant[2]) + _have(plant[2]) == got, "Only once")
		await _edit(ahead, World.AIR)
		await _edit(ahead + Vector3i.UP, World.AIR)
	# A bucket holds powder snow too.
	_clear_away()
	await _edit(ahead, game.Survival.POWDER)
	_choose(_item("Bucket"), 2)
	await _look(0, -0.6)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(ahead) == World.AIR and _have(_item("Powder snow bucket")) == 1 and _have(_item("Bucket")) == 1, "A bucket takes up powder snow")
	_choose(_item("Powder snow bucket"))
	await _look(0, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.block_at(ahead) == game.Survival.POWDER and game.in_hand() == _item("Bucket"), "And puts it down again")
	await _edit(ahead, World.AIR)
	# Chorus fruit takes the player somewhere else, also if they are full.
	_clear_away()
	_heal({"hunger": 20})
	_choose(_item("Chorus fruit"), 1)
	await _look(0, 0.6)
	var place := game.player
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return _have(_item("Chorus fruit")) == 0, 4, "the fruit is eaten")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_expect(game.player.distance_to(place) < 25 and World.BLOCKS[game.world.block_at(Vector3i(game.player.floor()) + Vector3i.DOWN)].solid, "Chorus fruit takes the player to another place with ground to stand on")
	game._change_mode()
	_clear_away()

# An artificial pond high above the plains. Leave in the boat with a
# fuse burning on shore, then reload the same session and finish the trip.
func _boat_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Plains"): return
	var middle := Vector3i(game.player.floor()) + Vector3i.UP * 25
	await _make_lawn(middle, 8)
	_nobody()
	_clear_away()
	game.weather.choose(game.Weather.CLEAR)
	_choose(_item("Spyglass"))
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(4)
	_expect(game.camera.fov < 12 and game.scope_slot == 0, "Holding the spyglass brings the horizon close")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	await _ticks(3)
	_expect(is_equal_approx(game.camera.fov, game.VIEW_DEGREES), "Releasing the spyglass restores the view")
	var landing := Vector3(middle) + Vector3(0.5, -0.2, -1.5)
	var oak := _item("Oak boat")
	await _use_at(landing, "Oak boat")
	_expect(game.boats.fleet.is_empty() and _have(oak) == 1, "A boat stays in the bag on dry land")
	for x: int in range(-2, 3): for z: int in range(-7, 0):
		await _edit(middle + Vector3i(x, -1, z), World.WATER_TOP)
	await _use_at(landing)
	_expect(game.boats.fleet.size() == 1 and _have(oak) == 0, "A boat launches on water")
	if game.boats.fleet.is_empty(): return
	await _use_at(game.boats.fleet[0].keel + Vector3.UP * 0.3)
	_expect(game.boats.riding != null and not game.flying, "Right-click boards the boat")
	if game.boats.riding == null: return
	var where := game.player
	var loaded := middle + Vector3i(4, 0, 0)
	var bank := middle + Vector3i(-4, 0, 0)
	for n: int in range(3): await _place(bank, _item("Snow cover"))
	await _edit(loaded, _item("TNT"))
	_expect(game.world.blocks.light_tnt(game.world.terrain, loaded), "A fuse starts on the bank")
	await _leave()
	_press("Play")
	_press(NAME)
	if not await _playing(): return
	_expect(game.boats.riding != null and game.boats.fleet.size() == 1 and _have(oak) == 0 and game.player.distance_to(where) < 0.1, "The boat and its passenger return together")
	_expect(World.BLOCKS[game.world.block_at(bank)].snow == 3 and game.world.blocks.describe_motion().has("fuses"), "Snow depth and a lit fuse both survive reopening")
	await _look(0, -0.3)
	var bridge := middle + Vector3i(0, 1, -5)
	await _edit(bridge, World.STONE)
	_key(KEY_W, true)
	await _ticks(65)
	_key(KEY_W, false)
	_expect(game.player.z > middle.z - 3.72 and game.player.z < middle.z - 3.62, "A low bridge stops the rider")
	await _edit(bridge, World.AIR)
	_key(KEY_W, true)
	await _ticks(100)
	_key(KEY_W, false)
	await _ticks(4)
	_expect(game.player.z < where.z - 3 and game.player.z > middle.z - 6.3 and absf(game.player.y - where.y) < 0.15, "The boat stays afloat and stops at the bank")
	_key(KEY_A, true)
	await _ticks(12)
	_key(KEY_A, false)
	_expect(game.boats.riding != null and game.boats.riding.yaw > 0.1, "The oars steer the boat")
	_key(KEY_SHIFT, true)
	await _ticks(2)
	_key(KEY_SHIFT, false)
	_expect(game.boats.riding == null and game.boats.fleet.size() == 1, "Shift leaves the hull in the water")
	await _stand_on(middle + Vector3i(0, -1, -8))
	game.bag.slots.fill(Vector3i(World.STONE, 64, 0))
	await _aim(game.boats.fleet[0].keel + Vector3.UP * 0.2)
	await _click(MOUSE_BUTTON_LEFT)
	_expect(game.boats.fleet.size() == 1, "A full bag cannot swallow a boat")
	_clear_away()
	await _click(MOUSE_BUTTON_LEFT)
	_expect(game.boats.fleet.is_empty() and _have(oak) == 1, "Left-click recovers the same boat once")
	_hurry(4)
	await _ticks(140)
	_hurry(1)
	_expect(game.world.block_at(loaded + Vector3i.DOWN) == World.AIR, "The saved fuse finishes burning")
	_clear_away()

# ---- Storms and fuses ------------------------------------------------------

func _storm_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Snowy plains"): return
	var field := Vector3i(game.player.floor()) + Vector3i.UP * 16
	await _make_lawn(field)
	_clear_away()
	_nobody()
	var blocks := game.world.blocks
	var terrain := game.world.terrain
	var flake := field + Vector3i(2, 0, 0)
	var glass := _item("Red stained glass")
	var cover := flake + Vector3i.UP * 3
	await _edit(cover, glass)
	game.weather.choose(game.Weather.SHOWERS)
	await _ticks(2)
	blocks.settle_snow(terrain, flake.x, flake.z)
	_expect(blocks.rain_height(flake.x, flake.z) == cover.y + 1 and game.world.block_at(flake) == World.AIR, "Stained glass keeps snow off the floor")
	await _edit(cover + Vector3i.UP, World.AIR)
	await _edit(cover, World.AIR)
	for n: int in range(16): blocks.settle_snow(terrain, flake.x, flake.z)
	var drift: Dictionary = World.BLOCKS[game.world.block_at(flake)]
	_expect(drift.snow == 4 and drift.solid and drift.box.size.y == 0.5, "A snow drift builds up to half a block")
	game.weather.choose(game.Weather.CLEAR)
	await _stand_on(flake + Vector3i.UP)
	await _ticks(40)
	_expect(absf(game.player.y - flake.y - 0.5) < 0.02, "The player stands on the snow")
	await _stand_on(field + Vector3i.DOWN)
	await _use_at(Vector3(flake) + Vector3(0.5, 0.5, 0.5), "Snow cover")
	_expect(World.BLOCKS[game.world.block_at(flake)].snow == 5, "Snow cover stacks by hand")
	await _edit(flake + Vector3i.RIGHT, World.TORCH)
	for n: int in range(20): blocks.settle_snow(terrain, flake.x, flake.z)
	_expect(game.world.block_at(flake) == World.AIR, "A nearby torch melts snow")
	await _edit(flake + Vector3i.RIGHT, World.AIR)

	if not await _go(CairnWorld.OVERWORLD, "Plains"): return
	field = Vector3i(game.player.floor()) + Vector3i.UP * 16
	await _make_lawn(field)
	_nobody()
	_clear_away()
	game.weather.choose(game.Weather.STORM)
	game.weather.next_flash = 30
	game._change_mode()
	_heal()
	var minds := blocks.minds
	blocks.minds = false
	var cow := _meet("Cow", Vector3(field) + Vector3(2.5, 0, 0.5))
	var roof := field + Vector3i.UP * 3
	await _edit(roof, glass)
	await _ticks(4)
	game.weather._strike(game, field.x + 1, field.z)
	await _ticks(3)
	_expect(game.weather.bolt.visible and _health() == 20 and _left(cow) == 5, "Lightning hurts the exposed cow, but the player under glass is safe")
	await _edit(roof, World.AIR)
	var rod := field + Vector3i(-5, 0, 0)
	await _place(rod, _item("Lightning rod"))
	game.weather._strike(game, field.x, field.z)
	await _ticks(3)
	_expect(_health() == 20 and game.weather.bolt.position == Vector3(rod) + Vector3(0.5, 1, 0.5), "An exposed copper rod diverts the bolt")
	await _edit(rod, World.AIR)
	game.weather._strike(game, field.x, field.z)
	await _ticks(3)
	_expect(_health() == 15 and game.survival.life.get_harm() == CairnLife.THUNDERBOLT, "A direct strike costs five health")
	game._change_mode()
	_heal()
	game.weather.choose(game.Weather.CLEAR)
	_nobody()
	blocks.minds = minds
	var first := field + Vector3i.FORWARD * 3
	var second := first + Vector3i.RIGHT
	var at := Vector3(first) + Vector3(0.5, 0, 0.5)
	await _use_at(at, "TNT")
	await _edit(second, _item("TNT"))
	await _use_at(at + Vector3.UP * 0.4, "Fire charge")
	var saved := blocks.describe_motion()
	_expect(game.world.block_at(first) == World.AIR and _have(_item("Fire charge")) == 0 and saved.get("fuses", []).size() == 1, "A fire charge lights exactly one fuse")
	var copy := CairnWorld.new()
	copy.resume_motion(JSON.parse_string(JSON.stringify(saved)))
	_expect(copy.describe_motion().get("fuses", []) == saved.get("fuses", []), "An active fuse keeps its remaining time in a save")
	_hurry(3)
	await _ticks(150)
	_expect(game.world.block_at(second) == _item("TNT") and game.world.block_at(first + Vector3i.DOWN) == World.TURF, "The fuse gives time to get away")
	await _ticks(210)
	_hurry(1)
	_expect(game.world.block_at(second) == World.AIR and game.world.block_at(first + Vector3i.DOWN) == World.AIR and not blocks.describe_motion().has("fuses"), "A TNT blast tears up turf and sets off its neighbour")
	_clear_away()

# ---- Creatures ------------------------------------------------------------
# A day in a small clearing above the plains. Exercise the same hands,
# trade rows and weather buttons that are available to the player.
func _living_checks() -> void:
	if not await _go(CairnWorld.OVERWORLD, "Plains"): return
	var middle := Vector3i(game.player.floor()) + Vector3i.UP * 16
	await _make_lawn(middle, 6)
	_nobody()
	_clear_away()
	var blocks := game.world.blocks
	var minds := blocks.minds
	blocks.minds = false
	game.weather.choose(game.Weather.CLEAR)
	var here := Vector3(middle)
	var ahead := here + Vector3(0.5, 0, -1.5)
	var tree := middle + Vector3i.FORWARD * 2
	await _use_at(ahead, "Oak sapling", 2)
	_expect(game.world.block_at(tree) == _item("Oak sapling") and _have(_item("Oak sapling")) == 1, "A sapling goes into the turf")
	_choose(_item("Bone meal"), 48)
	for attempt: int in range(48):
		if game.world.block_at(tree) == World.WOOD: break
		await _use_at(ahead + Vector3.UP * 0.19)
	_expect(game.world.block_at(tree) == World.WOOD and _have(_item("Bone meal")) < 48, "The sapling becomes a tree")
	var hedge := middle + Vector3i(2, 0, 0)
	await _use_at(Vector3(hedge) + Vector3(0.5, 0, 0.5), "Oak leaves")
	_expect(game.world.block_at(hedge) != World.LEAVES and _name_at(hedge) == "Oak leaves", "Leaves put down by hand stay green")
	var branch := middle + Vector3i(2, 1, 3)
	await _edit(branch, World.WOOD)
	await _edit(branch + Vector3i.RIGHT, World.LEAVES)
	await _mine(branch, World.WOOD)
	_expect(not blocks.describe_motion().restless.is_empty(), "A severed branch is remembered across saves")
	_hurry(4)
	await _until(func() -> bool: return game.world.block_at(branch + Vector3i.RIGHT) == World.AIR, 10, "unsupported leaves wither")
	_expect(_name_at(hedge) == "Oak leaves", "The hedge remains")
	_hurry(1)
	# A large oak reaches six blocks from the trunk, including over glass.
	# Start beyond its crown so only the roof we add can shelter either fire.
	var outside := tree + Vector3i(-3, 0, 7)
	var inside := outside + Vector3i.LEFT
	for site: Vector3i in [outside, inside]:
		_expect(blocks.rain_height(site.x, site.z) == site.y and blocks.precipitation_at(site) == game.Weather.RAIN, "Open ground for the rain test at %s" % site)
	var fire := _number("Fire")
	var roof := inside + Vector3i.UP * 2
	await _edit(roof, _item("Glass"))
	_expect(blocks.rain_height(inside.x, inside.z) == roof.y + 1 and blocks.get_light(game.world.terrain, inside).x == 15, "Glass keeps rain out and lets sunlight in")
	await _edit(outside, fire)
	await _edit(inside, fire)
	game._pause(true)
	game.hud._show_travel()
	_press("Storm")
	_hurry(3)
	await _ticks(155)
	_expect(game.weather.kind == game.Weather.STORM and game.weather.visible and blocks.darkness >= 6, "Storms darken the sky and draw rain")
	_expect(game.world.block_at(outside) == World.AIR and game.world.block_at(inside) == fire, "Rain puts out the exposed fire alone")
	# The oak can overhang the starting spot. Use the same open column
	# where the fire went out and change only the roof above the player.
	await _stand_on(outside + Vector3i.DOWN)
	var awning := outside + Vector3i.UP * 3
	await _edit(awning, _item("Glass"))
	await _ticks(16)
	game.survival.life.catch_fire(80)
	await _ticks(5)
	_expect(not game.weather.exposed and game.survival.life.is_burning(), "Glass shelters a burning player")
	await _edit(awning, World.AIR)
	await _ticks(16)
	_expect(game.weather.here == game.Weather.RAIN and game.weather.exposed and not game.survival.life.is_burning(), "Rain puts out a burning player")
	await _stand_on(middle + Vector3i.DOWN)
	await _edit(roof, World.AIR)
	await _ticks(150)
	_expect(game.world.block_at(inside) == World.AIR, "Removing the roof lets rain reach the fire")
	var saved: Dictionary = JSON.parse_string(game._describe_player())
	var remaining := game.weather.left
	game.weather.choose(game.Weather.CLEAR)
	game.weather.restore(saved.weather)
	_expect(game.weather.kind == game.Weather.STORM and is_equal_approx(game.weather.left, remaining) and game.weather.describe().dice == saved.weather.dice, "A storm resumes with its clock and random sequence")
	game.weather.left = 0.01
	await _ticks(4)
	_expect(game.weather.kind == game.Weather.CLEAR, "The storm passes by itself")
	await _edit(inside, World.AIR)
	_hurry(1)
	await _mine(tree, World.WOOD)
	await _edit(tree + Vector3i.UP, World.AIR)
	_clear_away()
	var spot := here + Vector3(0.5, 0, 2.4)
	var cow := _meet("Cow", spot)
	_choose(_item("Wheat"), 3)
	await _ticks(3)
	await _click(MOUSE_BUTTON_RIGHT)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(blocks.get_creature(cow).court > 0 and _have(_item("Wheat")) == 2, "A fed cow refuses a second helping")
	var mate := _meet("Cow", spot + Vector3.RIGHT * 1.5)
	await _ticks(3)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(blocks.get_creature(mate).court > 0 and _have(_item("Wheat")) == 1, "The player feeds the other cow")
	blocks.minds = true
	_hurry(4)
	await _ticks(222)
	_hurry(1)
	_expect(blocks.count_creatures(_species("Cow")) == 3 and blocks.get_creature(cow).cooldown > 0, "One calf is born")
	var family := CairnWorld.new()
	family.resume_creatures(JSON.parse_string(JSON.stringify(blocks.describe_creatures())))
	_expect(family.describe_creatures() == blocks.describe_creatures(), "The family and its cooldowns survive a round trip")
	_nobody()
	_clear_away()
	blocks.minds = false
	var trader := _meet("Villager", spot)
	await _ticks(4)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and game.screen.merchant == trader, "An empty hand opens the villager's offers")
	if game.screen != null and game.screen.merchant == trader:
		var offer: Array = blocks.get_creature(trader).offers[0]
		var button := game.screen._row(0).get_center()
		_press_at(button)
		_expect(blocks.get_creature(trader).offers[0] == offer and game.bag.is_empty(), "An empty bag buys nothing")
		game.bag.slots.fill(Vector3i(World.STONE, 64, 0))
		game.bag.slots[0] = Vector3i(offer[0], offer[1] + 1, 0)
		_press_at(button)
		_expect(blocks.get_creature(trader).offers[0] == offer and _have(offer[0]) == offer[1] + 1, "No room means no charge")
		game.bag.slots[0].y -= 1
		_press_at(button)
		_expect(blocks.get_creature(trader).offers[0][4] == offer[4] - 1 and _have(offer[0]) == 0 and _have(offer[2]) == offer[3], "The payment frees its slot for the emerald")
		var market := CairnWorld.new()
		blocks.give_home(trader, middle)
		market.resume_creatures(JSON.parse_string(JSON.stringify(blocks.describe_creatures())))
		_expect(market.describe_creatures() == blocks.describe_creatures(), "A trader remembers both home and stock")
	_nobody()
	await _ticks(4)
	_expect(game.screen == null, "A departing villager closes the trade")
	game.close_screen()
	blocks.minds = minds
	_clear_away()


func _species(name: String) -> int:
	return game.Fight.SPECIES.find_custom(func(kind: Dictionary) -> bool: return kind.name == name)

# Puts a creature somewhere, and the player looks at it. Returns its number.
func _meet(name: String, at: Vector3, young: bool = false) -> int:
	var number := game.world.blocks.add_creature(_species(name), at, young)
	_face(number)
	return number

func _face(number: int) -> void:
	var about := game.world.blocks.get_creature(number)
	if about.is_empty(): return
	var way: Vector3 = about.position + Vector3.UP * about.high * 0.6 - game.camera.position
	game.camera.rotation = Vector3(atan2(way.y, Vector2(way.x, way.z).length()), atan2(-way.x, -way.z), 0)

# What is left of its health, or 0 if there is no such creature any more.
func _left(number: int) -> float:
	return game.world.blocks.get_creature(number).get("health", 0.0)

func _nobody() -> void:
	game.world.blocks.clear_creatures()

# The left button goes down and up again, at this very moment.
func _hit() -> void:
	_mouse(MOUSE_BUTTON_LEFT)
	_mouse(MOUSE_BUTTON_LEFT, false)

# Waits until the arm has recovered from the last blow.
func _recover() -> void:
	await _ticks(2)
	await _until(func() -> bool: return game.fight.share() >= 1, 5, "the arm recovers")

# Animals: what they are called, what they give, and what is left of them.
func _creature_checks() -> void:
	var middle := await _back_home(9)
	_hurry(4)
	_nobody()
	game.world.blocks.minds = false # They stay where they are put.
	var ahead := Vector3(middle) + Vector3(0.5, 0, -1.7)
	# Grass is in the way of a blow, but only once, even if every click is over within one frame.
	var tuft := middle + Vector3i.FORWARD
	await _edit(tuft, _number("Grass"))
	await _settled()
	var hidden := _meet("Pig", ahead)
	var low := ahead + Vector3.UP * 0.25 - game.camera.position
	game.camera.rotation = Vector3(atan2(low.y, Vector2(low.x, low.z).length()), atan2(-low.x, -low.z), 0)
	await _ticks(2)
	_expect(game.fight.ahead == 0 and game.target_block == _number("Grass"), "Grass hides a creature")
	for blow: int in range(2):
		for down: bool in [true, false]: _mouse(MOUSE_BUTTON_LEFT, down)
		_expect(await _until(func() -> bool: return game.world.block_at(tuft) == World.AIR, 5, "a tap breaks grass") and (_left(hidden) < 10) == (blow == 1), "Tap %d hits the %s" % [blow + 1, ["grass", "pig"][blow]])
		await _ticks(12)
	_nobody()
	var sheep := _meet("Sheep", ahead)
	await _ticks(2)
	_face(sheep)
	await _ticks(2)
	_expect(game.fight.ahead == sheep and game.fight.has_prey() and game.target == null and not game.marker.visible, "A creature before a block is what the player looks at")
	_expect(game.world.things.creatures.visible and game.world.things.creatures.multimesh.visible_instance_count >= 6, "It is drawn")
	# Shears take its wool, once.
	_choose(_item("Shears"))
	await _ticks(2)
	_face(sheep)
	await _click(MOUSE_BUTTON_RIGHT)
	var wool := _number("White wool") + int(game.world.blocks.get_creature(sheep).colour)
	await _ticks(6)
	var got := _lying(wool) + _have(wool)
	_expect(game.world.blocks.get_creature(sheep).shorn and got >= 1 and got <= 3 and game.bag.slots[0].z == 1 and _left(sheep) == 8, "Shears take one to three pieces of wool and do not hurt (%d)" % got)
	await _ticks(12)
	_face(sheep)
	await _click(MOUSE_BUTTON_RIGHT)
	await _ticks(6)
	_expect(_lying(wool) + _have(wool) == got and game.bag.slots[0].z == 1, "There is no more on it")
	_nobody()
	# Dye, on one that still has its wool.
	sheep = _meet("Sheep", ahead)
	_choose(_item("Blue dye"), 5)
	await _ticks(2)
	_face(sheep)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.blocks.get_creature(sheep).colour == 11 and _have(_item("Blue dye")) == 4, "A sheep can be dyed")
	_nobody()
	var cow := _meet("Cow", ahead)
	_choose(_item("Bucket"), 2)
	await _ticks(2)
	_face(cow)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_have(_item("Milk bucket")) == 1 and _have(_item("Bucket")) == 1, "A bucket takes milk from a cow")
	# Whoever dies leaves something at once, falls over, and is gone a second later.
	_clear_away()
	_choose(_item("Diamond sword"))
	_nobody()
	var hen := _meet("Chicken", ahead)
	await _recover()
	_face(hen)
	_hit()
	_expect(_left(hen) <= 0 and _lying(_item("Raw chicken")) + _have(_item("Raw chicken")) == 1, "One good blow with a diamond sword is too much for a hen, and leaves its meat")
	await _ticks(2)
	_expect(not game.world.blocks.get_creature(hen).is_empty() and not game.fight.has_prey(), "It falls over, and nobody can hit it any more")
	await _until(func() -> bool: return game.world.blocks.get_creature(hen).is_empty(), 5, "the hen is gone")
	_expect(not game.world.blocks.show_chips(middle).is_empty(), "In a cloud of dust")
	# Nobody gets walled in.
	var pig := _meet("Pig", Vector3(middle) + Vector3(0.5, 0, -1.5))
	_choose(World.STONE, 9)
	await _look(0, -0.9)
	var under: Vector3i = middle + Vector3i(0, 0, -2)
	_expect(not game._who_is_in_the_way(under, World.STONE).is_empty() and game._who_is_in_the_way(middle + Vector3i(3, 0, 3), World.STONE).is_empty() and _left(pig) == 10, "No block fits where an animal stands")
	# With a mind of their own they walk around, and run away from whoever hits them.
	game.world.blocks.minds = true
	var before: Vector3 = game.world.blocks.get_creature(pig).position
	_choose(_item("Wooden shovel"))
	await _recover()
	_face(pig)
	_hit()
	_expect(await _until(func() -> bool: return before.distance_to(game.world.blocks.get_creature(pig).position) > 3, 6, "the pig runs"), "Who was hit runs away")
	_nobody()
	_clear_away()
	_hurry(1)

# Blows, by the numbers of Java Edition: they need time to recover, and are harder on the way down.
func _blow_checks() -> void:
	var middle := await _back_home(9)
	_hurry(4)
	_nobody()
	game.world.blocks.minds = false
	var ahead := Vector3(middle) + Vector3(0.5, 0, -1.9)
	# A cow has ten points. The sword costs six at full strength, and a second blow right after the first nothing.
	_choose(_item("Iron sword"))
	var cow := _meet("Cow", ahead)
	await _recover()
	_face(cow)
	_hit()
	_expect(_left(cow) == 4 and game.bag.slots[0].z == 1 and game.fight.shows and game.fight.rested == 0, "An iron sword costs six points (%.1f left)" % _left(cow))
	await _ticks(9)
	_expect(game.hand.lowered > 0.5 and game.fight.share() < 0.35, "The arm sinks and has to recover")
	_face(cow)
	_hit()
	_expect(_left(cow) == 4, "During the moment after a hit only a harder one counts")
	_nobody()
	# After five ticks a blow has a third of its strength.
	var pig := _meet("Pig", ahead)
	await _recover()
	_hit_air()
	await _ticks(15)
	_face(pig)
	var share: float = game.fight.share()
	_hit()
	_expect(share > 0.3 and share < 0.55 and absf(10 - _left(pig) - 6 * (0.2 + 0.8 * share * share)) < 0.01, "A quick blow is weak (%.2f points)" % (10 - _left(pig)))
	_nobody()
	# While falling: half as much again, and sparks.
	await _recover()
	_key(KEY_SPACE, true)
	await _ticks(3)
	_key(KEY_SPACE, false)
	await _until(func() -> bool: return game.vertical < -1.5, 3, "the player comes down again")
	pig = _meet("Pig", ahead)
	_hit()
	_expect(absf(_left(pig) - 1) < 0.01 and not game.world.blocks.show_chips(middle).is_empty(), "A critical hit costs nine points (%.1f left)" % _left(pig))
	_nobody()
	await _until(func() -> bool: return game.grounded, 3, "the player stands")
	# With all the others around, who get a point each.
	var many: Array[int] = []
	for step: float in [0.0, -1.0, 1.0]: many.append(game.world.blocks.add_creature(_species("Pig"), ahead + Vector3(step, 0, 0)))
	await _recover()
	_face(many[0])
	_hit()
	_expect(absf(_left(many[0]) - 4) < 0.01 and _left(many[1]) == 9 and _left(many[2]) == 9, "A sword sweeps (%s left)" % [many.map(_left)])
	_nobody()
	_choose(_item("Iron axe"))
	many.clear()
	for step: float in [0.0, -1.0, 1.0]: many.append(game.world.blocks.add_creature(_species("Pig"), ahead + Vector3(step, 0, 0)))
	await _recover()
	_face(many[0])
	_hit()
	_expect(_left(many[0]) == 1 and _left(many[1]) == 10 and _left(many[2]) == 10 and game.bag.slots[0].z == 2, "An axe hits one, and hard (%s left)" % [many.map(_left)])
	_nobody()
	# Out of a sprint somebody flies much farther.
	var flown: Array[float] = []
	_choose(_item("Wooden sword"))
	for runs: bool in [false, true]:
		game.player = World.standing_on(middle + Vector3i(0, 0, 7))
		game.camera.rotation = Vector3.ZERO
		await _recover()
		game.scripted = true
		if runs:
			game.wish = Vector2.UP
			game.sprinting = true
			await _until(func() -> bool: return game.player.z < middle.z + 3.5, 5, "the player gets there")
		pig = _meet("Pig", game.player + Vector3(0, 0, -3.3 if runs else -2.2))
		await _ticks(12)
		_face(pig)
		game.strike(true)
		game.strike(false)
		game.wish = Vector2.ZERO
		game.sprinting = false
		_expect((game.fight.resting > 0) == runs, "A blow out of a sprint slows the player down, and no other")
		var at: Vector3 = game.world.blocks.get_creature(pig).position
		await _ticks(3 * 10)
		flown.append(at.distance_to(game.world.blocks.get_creature(pig).position))
		game.scripted = false
		_nobody()
	_expect(flown[0] > 1.2 and flown[1] > flown[0] * 1.6, "A blow out of a sprint throws farther (%.1f and %.1f m)" % flown)
	# Too far away to hit, but not too far to be in the way.
	game.player = World.standing_on(middle)
	await _ticks(10)
	_choose(_item("Iron pickaxe"))
	pig = _meet("Pig", Vector3(middle) + Vector3(0.5, 0, -3.6))
	await _edit(middle + Vector3i(0, 0, -5), World.STONE)
	await _recover()
	_face(pig)
	await _ticks(1)
	_expect(game.fight.ahead == pig and not game.fight.has_prey(), "Four blocks away nobody can be hit")
	_mouse(MOUSE_BUTTON_LEFT)
	_expect(_left(pig) == 10 and game.fight.rested == 0 and game.mined == 0, "The blow goes into the air")
	_mouse(MOUSE_BUTTON_LEFT, false)
	await _edit(middle + Vector3i(0, 0, -5), World.AIR)
	_nobody()
	game.world.blocks.minds = true
	_clear_away()
	_hurry(1)

# A blow at nothing. The arm has to recover all the same.
func _hit_air() -> void:
	var before := game.camera.rotation
	game.camera.rotation = Vector3(1.4, 0, 0)
	_hit()
	game.camera.rotation = before

# Being hit: what it costs, armour, a shield, and being thrown back.
func _wound_checks() -> void:
	var middle := await _back_home(9)
	_hurry(4)
	_nobody()
	var ground := Vector3(middle) + Vector3(0.5, 0, 0.5)
	var noon := game.day_seconds
	game.day_seconds = game.Heavens.next(noon, 22) # The dead burn by day.
	_heal()
	# In creative mode a monster does not mind the player.
	var zombie := _meet("Zombie", ground + Vector3(0, 0, -1.5))
	await _ticks(3 * 60)
	_expect(_health() == 20 and not game.world.blocks.get_creature(zombie).angry, "In creative mode no monster minds the player")
	_nobody()
	game._change_mode()
	for level: Array in [[1, 2.5], [2, 3.0], [3, 4.5]]:
		await _rest(middle)
		game.set_difficulty(level[0])
		zombie = _meet("Zombie", ground + Vector3(0, 0, -1.2))
		await _until(func() -> bool: return _health() < 20, 8, "the zombie strikes")
		_expect(absf(20 - _health() - level[1]) < 0.01 and game.survival.life.get_harm() == CairnLife.ZOMBIE, "On %s a zombie costs %.1f points (%.1f)" % [game.Hud.DIFFICULTIES[level[0]], level[1], 20 - _health()])
		if level[0] == 2:
			await _ticks(3 * 10)
			_expect(game.player.z > ground.z + 0.8 and absf(game.player.x - ground.x) < 1.5, "It throws the player back (%.1f m)" % (game.player.z - ground.z))
		_nobody()
	game.set_difficulty(2)
	await _ticks(6)
	# A suit of iron.
	for piece: int in range(4): game.bag.worn[piece] = Vector3i(_item(["Iron helmet", "Iron chestplate", "Iron leggings", "Iron boots"][piece]), 1, 0)
	await _rest(middle)
	_expect(game.survival.life.get_armour() == 15, "A suit of iron is worth 15 points")
	zombie = _meet("Zombie", ground + Vector3(0, 0, -1.2))
	await _until(func() -> bool: return _health() < 20, 8, "the zombie strikes again")
	_nobody()
	await _ticks(6)
	_expect(absf(20 - _health() - 3 * (1 - 13.5 / 25)) < 0.01 and game.bag.worn.all(func(stack: Vector3i) -> bool: return stack.z == 1), "It takes more than half off a blow, and wears (%.2f, %s)" % [20 - _health(), game.bag.worn])
	game.bag.worn[0].z = Items.uses_of(game.bag.worn[0].x) - 1
	await _rest(middle)
	game.survival.life.hurt(CairnLife.BLOW, 4)
	await _ticks(6)
	_expect(game.bag.worn[0] == Items.NOTHING and game.survival.life.get_armour() == 13 and game.hud.message.contains("broke"), "Worn out, it breaks")
	game.bag.worn.fill(Items.NOTHING)
	# The right button puts armour on, and takes it off for another piece.
	_choose(_item("Golden helmet"), 1, 5)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.bag.worn[0] == Vector3i(_item("Golden helmet"), 1, 5) and game.in_hand() == 0, "The right button puts a helmet on")
	_choose(_item("Diamond helmet"))
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.bag.worn[0].x == _item("Diamond helmet") and game.bag.slots[0] == Vector3i(_item("Golden helmet"), 1, 5), "And another one instead")
	_open_bag()
	await _ticks(1)
	_expect(_slot(Part.ARMOUR, 0).stack.x == _item("Diamond helmet") and not game.screen.accepts(_slot(Part.ARMOUR, 1), game.bag.slots[0]) and game.screen.accepts(_slot(Part.ARMOUR, 0), game.bag.slots[0]), "In the bag every piece has its place")
	_on(Part.ARMOUR, 0, MOUSE_BUTTON_LEFT, true)
	_on(Part.HAND, 0, MOUSE_BUTTON_LEFT, true)
	_expect(game.bag.worn[0] == Vector3i(_item("Golden helmet"), 1, 5) and _have(_item("Diamond helmet")) == 1, "Shift takes one off and puts one on")
	game.close_screen()
	_clear_away()
	# A shield in the other hand, with a sword in the first.
	game.bag.slots[game.Bag.OTHER] = Vector3i(_item("Iron sword"), 1, 0)
	_choose(_item("Shield"))
	_key(KEY_F, true)
	_key(KEY_F, false)
	_expect(game.in_hand() == _item("Iron sword") and game.bag.slots[game.Bag.OTHER].x == _item("Shield"), "F changes hands")
	await _rest(middle)
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(3)
	_expect(game.fight.raised >= 0 and not game.fight.is_blocking() and game.survival.pace() < 0.21, "A shield takes a moment, and slows down")
	await _ticks(18)
	zombie = _meet("Zombie", ground + Vector3(0, 0, -1.2))
	await _until(func() -> bool:
		_face(zombie)
		return game.bag.slots[game.Bag.OTHER].z > 0, 8, "the zombie hits the shield")
	_expect(_health() == 20 and game.bag.slots[game.Bag.OTHER].z == 4 and game.fight.is_blocking(), "It keeps the blow off, and wears (%s, %.1f, %.1f)" % [game.bag.slots[game.Bag.OTHER], _health(), game.fight.raised])
	game.camera.rotation.y += PI
	await _until(func() -> bool: return _health() < 20, 8, "the zombie strikes from behind")
	_expect(game.bag.slots[game.Bag.OTHER].z == 4, "But not one from behind")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	await _ticks(2)
	_expect(not game.fight.is_busy(), "Letting go lowers it")
	_nobody()
	# A smoulder bursts, and digs a hole. What was in a chest there falls out.
	await _rest(middle)
	var chest := middle + Vector3i(1, 0, -2)
	await _place(chest, World.CHEST)
	game.world.store_at(chest).slots[0] = Vector3i(_item("Diamond"), 40, 0)
	game.world.touch(game.world.stores[chest])
	_meet("Smoulder", ground + Vector3(0, 0, -2.9))
	await _until(func() -> bool: return _health() < 20 or game.survival.is_dead(), 10, "the smoulder bursts")
	await _ticks(3)
	_expect(game.survival.life.get_harm() == CairnLife.BURST and game.world.block_at(chest) == World.AIR and not game.world.stores.has(chest), "A smoulder bursts, and tears open what is near (%.1f points)" % (20 - _health()))
	_expect(_lying(_item("Diamond")) + _have(_item("Diamond")) == 40, "Nothing that was in the chest is lost")
	if game.lies_dead: game.come_back()
	await _playing()
	game._change_mode()
	game.day_seconds = noon
	_nobody()
	_clear_away()
	_hurry(1)

# Arrows, snowballs and eggs.
func _bow_checks() -> void:
	var middle := await _back_home(12)
	_hurry(4)
	_nobody()
	game.player = World.standing_on(middle + Vector3i(0, 0, 9))
	_choose(_item("Bow"))
	await _look(0, 0)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.fight.drawn < 0 and game.hud.message == "You have no arrows", "A bow needs arrows")
	game.bag.slots[20] = Vector3i(_item("Arrow"), 10, 0)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(_have(_item("Arrow")) == 10 and game.bag.slots[0].z == 0, "Too short a draw shoots nothing")
	# Into the ground: the arrow sticks there, and can be taken back.
	await _look(0, -0.5)
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(45)
	_expect(game.fight.drawn >= 12 and game.camera.fov < game.VIEW_DEGREES and game.survival.pace() < 0.21, "Drawing it narrows the view and slows down")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	await _ticks(60)
	_expect(_have(_item("Arrow")) == 9 and game.bag.slots[0].z == 1 and game.world.blocks.describe_shots().size() == 1 and game.camera.fov == game.VIEW_DEGREES, "An arrow is on its way")
	var stuck: Array = game.world.blocks.describe_shots()[0]
	game.player = Vector3(stuck[1], stuck[2], stuck[3]) / 1000 + Vector3.UP * 0.2
	await _until(func() -> bool: return _have(_item("Arrow")) == 10, 4, "the arrow is taken back")
	_expect(game.world.blocks.describe_shots().is_empty(), "There is only one of it")
	# At somebody ten blocks away, fully drawn.
	game.player = World.standing_on(middle + Vector3i(0, 0, 9))
	var noon := game.day_seconds
	game.day_seconds = game.Heavens.next(noon, 22) # The dead burn by day.
	await _ticks(10)
	game.world.blocks.minds = false
	var zombie := _meet("Zombie", Vector3(middle) + Vector3(0.5, 0, -0.5))
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return game.fight.drawn >= 21, 4, "the bow is drawn")
	for shot: int in range(4):
		if _left(zombie) < 20: break
		_mouse(MOUSE_BUTTON_RIGHT)
		await _until(func() -> bool: return game.fight.drawn >= 21, 4, "the bow is drawn again")
		_face(zombie)
		game.camera.rotation.x += 0.02
		_mouse(MOUSE_BUTTON_RIGHT, false)
		await _ticks(30)
	var cost := 20 - _left(zombie)
	_expect(cost > 5.5 and cost < 11, "An arrow at full speed costs six to ten points (%.1f)" % cost)
	_nobody()
	game.world.blocks.minds = true
	game.day_seconds = noon
	# Eggs and snowballs.
	await _look(0, 0.2)
	for thing: String in ["Snowball", "Egg"]:
		_choose(_item(thing), 9)
		await _click(MOUSE_BUTTON_RIGHT)
		await _ticks(6)
		_expect(_have(_item(thing)) == 8 and game.world.things.kinds.has(_item(thing)), "%s flies" % thing)
		await _ticks(200)
	_expect(game.world.blocks.count_creatures(_species("Chicken")) in [0, 1, 4], "Sometimes an egg holds a chick")
	_nobody()
	_clear_away()
	_hurry(1)

# Beds: two halves, a night's sleep, and a place to come back to.
func _bed_checks() -> void:
	var middle := await _back_home(9)
	_hurry(4)
	_nobody()
	var foot := middle + Vector3i(0, 0, -2)
	var bed := _item("Red bed")
	_choose(bed)
	await _look(0, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(World.BLOCKS[game.world.block_at(foot)].bed == 2 and World.BLOCKS[game.world.block_at(foot + Vector3i.FORWARD)].bed == 6 and _have(bed) == 0, "A bed takes two blocks, and its head is on the far side")
	# Without one half the other does not stay, and there is one bed again.
	for half: int in range(2):
		await _mine(foot + Vector3i.FORWARD * half, game.world.block_at(foot + Vector3i.FORWARD * half))
		await _ticks(12)
		_expect(game.world.block_at(foot) == World.AIR and game.world.block_at(foot + Vector3i.FORWARD) == World.AIR and _lying(bed) + _have(bed) == 1, "Taking one half away takes the whole bed")
		_clear_away()
		await _place(foot, bed, Vector3i.DOWN, 3)
	await _edit(foot + Vector3i(2, 0, -1), World.STONE)
	_expect(await _place(foot + Vector3i(2, 0, 0), bed, Vector3i.DOWN, 3) == CairnWorld.EDIT_CHANGED and game.world.block_at(foot + Vector3i(2, 0, 0)) == World.AIR, "Half a bed does not fit")
	await _edit(foot + Vector3i(2, 0, -1), World.AIR)
	# By day it only becomes the place to come back to. With monsters around nobody sleeps.
	game._change_mode()
	_heal()
	game.day_seconds = game.Heavens.next(game.day_seconds, 10)
	await _ticks(3)
	await _look(0, -0.7)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(not game.rest.is_down() and game.rest.home == [foot.x, foot.y, foot.z] and game.hud.message.contains("dark"), "By day nobody sleeps, but the bed is theirs")
	game.day_seconds = game.Heavens.next(game.day_seconds, 22)
	await _ticks(3)
	var spider := game.world.blocks.add_creature(_species("Skeleton"), Vector3(middle) + Vector3(6.5, 0, -2.5))
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(not game.rest.is_down() and game.hud.message.contains("monsters") and spider > 0, "Nobody sleeps beside a monster")
	_nobody()
	await _ticks(30)
	_heal()
	var day := int(game.day_seconds / game.Heavens.DAY_SECONDS)
	await _look(0, -0.7)
	await _click(MOUSE_BUTTON_RIGHT)
	await _ticks(20)
	_expect(game.rest.is_down() and game.camera.position.distance_to(Vector3(foot + Vector3i.FORWARD)) < 1.6 and not game.hand.visible, "At night the player lies down")
	_expect(-game.camera.basis.z.z > 0.8, "And looks past the foot of the bed")
	await _until(func() -> bool: return not game.rest.is_down(), 8, "the player wakes up")
	_expect(game.camera.rotation.distance_to(Vector3(-0.7, 0, 0)) < 0.01 and is_equal_approx(game.camera.position.y, game.player.y + game.eye_m), "Awake, the player stands and looks where they did before")
	_expect(int(game.day_seconds / game.Heavens.DAY_SECONDS) == day + 1 and game.Heavens.clock(game.day_seconds).contains(", 6:0") and game.world.blocks.darkness < 8, "And it is the next morning")
	# Something wakes them.
	game.day_seconds = game.Heavens.next(game.day_seconds, 22)
	await _ticks(3)
	await _click(MOUSE_BUTTON_RIGHT)
	await _ticks(20)
	var sleeps: bool = game.rest.is_down()
	game.survival.life.hurt(CairnLife.BLOW, 1)
	await _ticks(6)
	_expect(sleeps and not game.rest.is_down() and game.Heavens.clock(game.day_seconds).contains("22:"), "A hit wakes the player")
	# Whoever dies comes back beside their bed, for as long as it is there.
	game.player = World.standing_on(middle + Vector3i(7, 0, 7))
	game.survival.life.restore({"health": 0})
	await _until(func() -> bool: return game.lies_dead, 5, "the player dies")
	game.come_back()
	await _playing()
	_expect(game.player.distance_to(Vector3(foot)) < 3.2 and _health() == 20, "The player comes back beside the bed (%.1f)" % game.player.distance_to(Vector3(foot)))
	await _edit(foot, World.AIR)
	await _ticks(12)
	game.survival.life.restore({"health": 0})
	await _until(func() -> bool: return game.lies_dead, 5, "the player dies once more")
	game.come_back()
	await _playing()
	_expect(game.rest.home.is_empty() and game.player.distance_to(game.world.spawn_point()) < 14 and game.hud.message.contains("bed"), "Without the bed it is the first place again")
	# In the Nether beds burst.
	if not await _go(CairnWorld.NETHER): return
	_heal()
	var there := Vector3i(game.player.floor())
	for x: int in range(-3, 4): for z: int in range(-4, 4): for y: int in range(-1, 4): await _edit(there + Vector3i(x, y, z), World.STONE if y < 0 else World.AIR)
	game.player = World.standing_on(there + Vector3i(0, 0, 2))
	await _ticks(10)
	await _place(there, bed, Vector3i.DOWN, 3)
	await _look(0, -0.7)
	await _click(MOUSE_BUTTON_RIGHT)
	await _ticks(6)
	_expect(game.world.block_at(there) == World.AIR and game.survival.life.get_harm() == CairnLife.BLAST and _health() < 20 and game.world.blocks.count_drops() < 200, "In the Nether a bed bursts (%.1f points)" % (20 - _health()))
	if game.lies_dead or game.survival.is_dead():
		await _until(func() -> bool: return game.lies_dead, 5, "the player is dead")
		game.come_back()
		await _playing()
	game._change_mode()
	_clear_away()
	_hurry(1)

# A world for survival: no flight, no travel, and whoever dies loses what they carry.
# ---- Sounds ---------------------------------------------------------------

# The names of all sounds that were played since the last question.
func _heard() -> Array:
	var names: Array = Sounds.main.history.map(func(each: Array) -> String: return each[0])
	Sounds.main.history.clear()
	return names

func _hears(sound: String, seconds: float = 5) -> bool:
	return await _until(func() -> bool: return sound in _heard(), seconds, "one hears " + sound)

# Everything has its sound, and there is no sound for nothing.
func _sound_checks() -> void:
	await _until(func() -> bool: return not Sounds.main.sounds.is_empty(), 30, "the sounds are read")
	var needed := {}
	for sound: String in Sounds.ABOUT: needed[sound] = true
	for material: String in Materials.OF: if not material.is_empty(): for part: String in ["_step", "_dig"]: needed[material + part] = true
	for land: String in Ears.NETHER.values(): needed[land + "_far"] = true
	for voice: String in Ears.VOICES: for what: String in ["_say", "_hurt", "_death", "_step"]:
		if voice in Ears.SILENT_FEET and what == "_step": continue # One hears the ground under their feet.
		if voice != "smoulder" or what in ["_hurt", "_death"]: needed[Ears.INSTEAD.get(voice + what, voice + what)] = true
	var missing := needed.keys().filter(func(sound: String) -> bool: return not Sounds.main.sounds.has(sound))
	var idle: Array = Sounds.main.sounds.keys().filter(func(sound: String) -> bool: return not needed.has(sound))
	_expect(missing.is_empty() and idle.is_empty(), "Every sound is there and has its use (missing %s, idle %s)" % [missing, idle])
	_expect(World.BLOCKS.size() == Materials.OF.size() and Materials.OF[World.STONE] == "stone" and Materials.OF[World.TURF] == "turf" and Materials.OF[_number("Oak planks")] == "wood" and Materials.OF[World.WATER].is_empty(), "Every block sounds like something")
	Sounds.main.keeps_history = true
	var middle := await _back_home(9)
	_hurry(4)
	_nobody()
	game.world.blocks.minds = false
	# Digging can be heard stroke by stroke, and louder at the end. What is put down sounds the same.
	await _look(0.3, -0.8)
	var first: Vector3i = game.target.position
	_heard()
	_mouse(MOUSE_BUTTON_LEFT)
	await _until(func() -> bool: return not World.BLOCKS[game.world.block_at(first)].solid, 5, "the block breaks")
	_mouse(MOUSE_BUTTON_LEFT, false)
	var strokes: Array = Sounds.main.history.filter(func(each: Array) -> bool: return each[0] == "turf_dig" and each[1] == Vector3(first) + Vector3.ONE * 0.5)
	_expect(strokes.size() >= 4 and strokes.size() <= 6 and strokes[0][2] == 0.25 and strokes[-1][2] == 1.0, "Turf rustles with every stroke, and loudest when it breaks (%s)" % [strokes.map(func(each: Array) -> float: return each[2])])
	_heard()
	game.world.blocks.drop(World.SOIL, 1, 0, game.player + Vector3.UP, Vector3.ZERO, 0)
	_expect(await _hears("pop"), "Something flies into the bag with a small pop")
	_choose(_number("Oak planks"), 4)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect("wood_dig" in _heard(), "Planks knock when they are put down")
	# Steps, by what is underfoot: three on five blocks.
	await _make_lawn(middle, 9)
	await _look(0, 0)
	await _ticks(10)
	_heard()
	var from := game.player
	_key(KEY_W, true)
	await _until(func() -> bool: return game.player.distance_to(from) > 6.5, 5, "the player walks")
	_key(KEY_W, false)
	await _ticks(2)
	var steps := _heard().count("turf_step")
	_expect(absi(steps - int(game.player.distance_to(from) * 0.6)) <= 1, "Steps on turf (%d)" % steps)
	_key(KEY_SHIFT, true)
	_key(KEY_S, true)
	await _ticks(90)
	_key(KEY_S, false)
	_key(KEY_SHIFT, false)
	_expect(not "turf_step" in _heard(), "Whoever sneaks makes no noise")
	# Into the water, under it and out again.
	for x: int in range(-2, 3): for z: int in range(-2, 3): for y: int in range(-3, 0): await _edit(middle + Vector3i(x, y, z), World.WATER_TOP if y == -1 else World.WATER)
	await _settled()
	game.player = Vector3(middle) + Vector3(0.5, 1.5, 0.5)
	_heard()
	await _until(func() -> bool: return game.head_under != 0, 5, "the player goes under")
	await _ticks(30)
	var heard := _heard()
	_expect(("splash" in heard or "splash_big" in heard) and "dive" in heard and Sounds.main.hums.has("underwater") and Sounds.main.hums["underwater"].loud > 0, "A splash, and then the water closes over the ears")
	game.player = World.standing_on(middle + Vector3i(5, 0, 0))
	_expect(await _hears("surface") and await _until(func() -> bool: return Sounds.main.hums["underwater"].loud == 0, 5, "the water falls silent"), "Until the head comes up")
	await _make_lawn(middle, 9)
	# Blows and voices, each from where it is.
	var ahead := Vector3(middle) + Vector3(0.5, 0, -1.9)
	var cow := _meet("Cow", ahead)
	_choose(_item("Iron sword"))
	await _recover()
	_face(cow)
	_heard()
	_hit()
	await _ticks(2)
	var near: Array = Sounds.main.history.filter(func(each: Array) -> bool: return each[0] == "cow_hurt" and each[1] != null and Vector3(each[1]).distance_to(ahead) < 1.5)
	_expect(near.size() == 1 and "blow_sweep" in _heard(), "A good blow while standing still sweeps, and the cow cries out where it stands")
	_hit()
	_expect("swing" in _heard(), "A second blow right after it goes through the air")
	_nobody()
	# Everything that hurts, and a meal after it.
	game.survival.on = true
	await _rest(middle)
	_heard()
	_expect(await _fall(Vector3(middle) + Vector3(0.5, 0, 0.5), 10) > 5 and _heard().filter(func(sound: String) -> bool: return sound in ["fall_big", "turf_dig", "hurt"]).size() == 3, "A deep fall ends with a thud, on turf, and hurts")
	await _rest(middle)
	_choose(_item("Steak"), 1)
	_heard()
	_mouse(MOUSE_BUTTON_RIGHT)
	await _until(func() -> bool: return _have(_item("Steak")) == 0, 5, "the player eats")
	_mouse(MOUSE_BUTTON_RIGHT, false)
	heard = _heard()
	_expect(heard.count("eat") >= 4 and "burp" in heard, "One hears the player eat (%d)" % heard.count("eat"))
	game.survival.on = false
	# A chest, and armour that is put on.
	await _edit(middle + Vector3i(0, 0, -2), World.CHEST + 3)
	await _look(0, -0.7)
	_heard()
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.screen != null and "chest_open" in _heard(), "A chest creaks open")
	game.close_screen()
	_expect("chest_close" in _heard(), "And falls shut")
	await _edit(middle + Vector3i(0, 0, -2), World.AIR)
	_choose(_item("Iron helmet"))
	await _look(0, 0.5)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.bag.worn[0].x == _item("Iron helmet") and "wear_iron" in _heard(), "Iron armour can be heard when it is put on")
	_clear_away()
	# Something bursts far away, and is still heard. There are never too many voices at once, and what
	# is urgent always gets one.
	game.world.blocks.blast(game.world.terrain, Vector3(middle) + Vector3(30, 60, 0), 3)
	_expect(await _hears("explosion"), "A blast is heard far away")
	for n: int in range(200): Sounds.play_at("cow_say", game.player + Vector3(randf_range(-9, 9), 0, randf_range(-9, 9)))
	for n: int in range(50): Sounds.play("swing")
	await _ticks(2)
	Sounds.play_at("smoulder_fuse", game.player + Vector3(6, 0, 0))
	var fuses: Array = Sounds.main.placed.filter(func(voice: AudioStreamPlayer3D) -> bool: return voice.playing and voice.stream in Sounds.main.sounds["smoulder_fuse"])
	_expect(Sounds.main.count_voices() <= 24 and fuses.size() == 1, "No more than 24 voices at once, and the urgent one is among them (%d)" % Sounds.main.count_voices())
	# Running water, lava and fire hum where they are. Lava and water together hiss.
	Sounds.hush()
	await _edit(middle + Vector3i(6, -1, 0), _number("Lava") + 1)
	await _until(func() -> bool: return Sounds.main.hums.has("lava") and Sounds.main.hums["lava"].loud > 0.02, 5, "lava gurgles")
	_expect(Sounds.main.hums["lava"].player.position.distance_to(Vector3(middle) + Vector3(6.5, -0.5, 0.5)) < 0.1, "One hears where the lava is")
	_heard()
	await _edit(middle + Vector3i(6, 0, 0), World.WATER_TOP)
	_expect(await _hears("fizz"), "Water over it hisses")
	await _until(func() -> bool: return Sounds.main.hums.has("water") and Sounds.main.hums["water"].loud > 0.2, 10, "water runs")
	# What the captions say, and from where.
	Settings.captions = true
	Sounds.main.captions.clear()
	await _look(0, 0)
	Sounds.play_at("zombie_say", game.player + Vector3(8, 0, 0))
	Sounds.play_at("zombie_say", game.player + Vector3(7, 0, 0))
	Sounds.play_at("skeleton_say", game.player + Vector3(100, 0, 0))
	_expect(Sounds.main.captions.size() == 1 and Sounds.main.captions[0].words == "A zombie groans" and Sounds.main.captions[0].place == game.player + Vector3(7, 0, 0), "Captions name what is near enough to be heard, once")
	Settings.captions = false
	Sounds.main.captions.clear()
	# The sliders, and silence during a pause.
	Settings.set_volume(25, 2)
	Sounds.follow_settings()
	_expect(is_equal_approx(AudioServer.get_bus_volume_linear(AudioServer.get_bus_index("Monsters")), 0.25), "Monsters can be turned down")
	Settings.set_volume(100, 2)
	Sounds.follow_settings()
	Sounds.play_at("cave", game.player + Vector3(3, 0, 0)) # It lasts for several seconds.
	await _ticks(3)
	game._pause(true)
	_heard()
	Sounds.play_at("cow_say", game.player + Vector3(2, 0, 0))
	await _ticks(3)
	var speaks := func(voice: Node) -> bool: return voice.playing and not voice.stream_paused
	_expect(not (Sounds.main.placed + Sounds.main.own).any(speaks) and not Sounds.main.hums.values().any(func(one: Sounds.Hum) -> bool: return speaks.call(one.player)), "Nothing is heard during a pause")
	Sounds.try_out("zombie_say")
	await _ticks(3)
	_expect(speaks.call(Sounds.main.example), "Except for what the sliders change")
	_press("Resume")
	await _ticks(3)
	_expect("click" in _heard() and not Sounds.main.example.playing, "And the buttons")
	_expect(speaks.call(Sounds.main.hums["water"].player) and Sounds.main.placed.any(func(voice: Node) -> bool: return speaks.call(voice) and voice.stream in Sounds.main.sounds["cave"]), "Afterwards everything goes on")
	await _make_lawn(middle, 9)
	# Every part of the Nether hums in its own way, and the dark stirs after some time.
	await _go(CairnWorld.NETHER, "Soul sand valley")
	await _until(func() -> bool: return Sounds.main.hums.has("soul_valley") and Sounds.main.hums["soul_valley"].loud > 0.2, 10, "the soul sand valley hums")
	game.ears.gloom = 0.999
	_heard()
	game.travel(CairnWorld.OVERWORLD)
	await _until(func() -> bool: return not game.hud.loading, 60, "back at the start")
	_expect(Sounds.main.hums["soul_valley"].loud == 0 and not Sounds.main.hums["soul_valley"].player.playing, "And falls silent when the player leaves")
	game.player = World.standing_on(Vector3i(middle.x, 20, middle.z))
	game.ears.gloom = 0.999
	_expect(await _hears("cave", 60), "Something stirs in the dark")
	Sounds.main.keeps_history = false
	Sounds.main.history.clear()
	game.world.blocks.minds = true
	await _back_home()
	_hurry(1)

func _survival_checks() -> void:
	if is_instance_valid(get_parent().session): await _leave()
	_press("Play")
	_press("New world")
	if not await _create("Survival", "738", "Survival"): return
	var folder: String = Worlds.list().filter(func(world: Dictionary) -> bool: return world.name == "Survival")[0].folder
	_expect(game.survival.on and not game.creative and game.save.is_survival() and Worlds.list().filter(func(world: Dictionary) -> bool: return world.survival).size() == 1, "The world is one for survival")
	game._pause(true)
	_expect(get_parent().find_children("*", "Button", true, false).all(func(button: Button) -> bool: return not button.is_visible_in_tree() or not (button.text == "Travel" or button.text.begins_with("Mode"))), "Its menu has neither travel nor a way to stop surviving")
	_press("Resume")
	for tap: int in range(2):
		_key(KEY_SPACE, true)
		await _ticks(2)
		_key(KEY_SPACE, false)
		await _ticks(2)
	var here := game.player
	game._change_mode()
	_expect(not game.flying and game.survival.on and not game.teleport("0 100 0").is_empty() and not game.hud.loading and game.player.distance_to(here) < 2, "Nobody flies there, and no command helps")
	_hurry(4)
	# Dies with the bag open, something on the pointer and something in the grid.
	var middle := Vector3i(game.world.spawn_point().floor())
	await _make_lawn(middle, 6)
	var stacks: Array[Vector3i] = [Vector3i(World.WOOD, 64, 0), Vector3i(_item("Iron pickaxe"), 1, 33), Vector3i(_item("Coal"), 7, 0)]
	for at: int in range(3): game.bag.slots[at * 16] = stacks[at]
	_open_bag()
	game.bag.held = Vector3i(_item("Diamond"), 5, 0)
	game.bag.grid[1] = Vector3i(World.SOIL, 3, 0)
	_heal({"health": 5})
	game.player.y += 12
	await _until(func() -> bool: return game.lies_dead, 10, "the player dies")
	_expect(game.screen == null and game.bag.is_empty() and game.hud.death_page.visible, "Whoever dies carries nothing any more")
	var all_there := func() -> bool: return _lying(World.WOOD) == 64 and _lying(_item("Coal")) == 7 and _lying(_item("Diamond")) == 5 and _lying(World.SOIL) == 3 and _lying(_item("Iron pickaxe")) == 1
	_expect(all_there.call() and game.world.blocks.describe_drops().any(func(heap: Array) -> bool: return int(heap[2]) == 33), "All of it lies there, as worn as it was")
	_expect(int(game.death[4]) == 80 and game.death[5] == CairnLife.FALL and game.describe_loss().contains("%d %d" % [middle.x, middle.y]), "The player learns where")
	_key(KEY_ESCAPE, true)
	_key(KEY_ESCAPE, false)
	_expect(not game.hud.paused and game.hud.death_page.get_child(0).disabled, "No key leads away from there, and the buttons wait a moment")
	await _until(func() -> bool: return not game.hud.death_page.get_child(0).disabled, 5, "the buttons can be pressed")
	# Leaves and comes back dead.
	_hurry(1)
	_press("Save and leave")
	await _until(func() -> bool: return get_parent().home.visible, 20, "menu returns")
	_press("Play")
	_press("Survival")
	if not await _playing(): return
	await _ticks(5)
	_expect(game.lies_dead and game.hud.death_page.visible and all_there.call() and game.bag.is_empty(), "A dead player is still dead later, and everything still lies there")
	game._notification(NOTIFICATION_APPLICATION_FOCUS_OUT)
	var hour := game.day_seconds
	await _ticks(20)
	_expect(game.day_seconds == hour and not game.hud.paused, "Time stands still while the dead look at another window")
	game._notification(NOTIFICATION_APPLICATION_FOCUS_IN)
	await _ticks(20)
	_expect(game.day_seconds > hour, "And goes on when they are back")
	# In the meantime somebody has filled the starting place with lava.
	for x: int in range(-1, 2): for z: int in range(-1, 2): await _edit(middle + Vector3i(x, -1, z), game.LAVA + 1)
	await _until(func() -> bool: return not game.hud.death_page.get_child(0).disabled, 5, "the buttons can be pressed again")
	_press("Come back")
	_expect(await _until(func() -> bool: return not game.hud.loading and not game.lies_dead, 60, "the player comes back"), "The player comes back")
	await _ticks(80)
	_expect(_health() == 20 and game.survival.life.get_hunger() == 20 and not game.survival.life.is_burning() and not game.hud.death_page.visible, "As well as on the first day")
	_expect(Vector2(game.player.x - middle.x, game.player.z - middle.z).length() < 14 and World.BLOCKS[game.world.block_at(Vector3i((game.player + Vector3.DOWN * 0.1).floor()))].solid, "On firm ground close to the starting place")
	for x: int in range(-1, 2): for z: int in range(-1, 2): await _edit(middle + Vector3i(x, -1, z), World.TURF)
	await _still()
	# Leaves with half a heart in the middle of a fall, and goes on falling.
	_clear_away()
	game.bag.slots[2] = Vector3i(_item("Apple"), 9, 0)
	_heal({"health": 10, "hunger": 7, "saturation": 1.5, "effort": 2.5, "air": 120, "frost": 60})
	game.player = Vector3(middle) + Vector3(0.5, 40, 0.5)
	await _until(func() -> bool: return game.survival.fallen > 5, 5, "the player falls")
	var fallen: float = game.survival.fallen
	var speed := game.vertical
	await _leave()
	_press("Play")
	_expect(get_parent().find_children("*", "Label", true, false).any(func(label: Label) -> bool: return label.is_visible_in_tree() and label.text.begins_with("Survival   /")), "The list says what each world is for")
	_press("Survival")
	if not is_instance_valid(get_parent().session): return
	game = get_parent().session
	var life: Dictionary = game.survival.life.describe()
	_expect(life.health == 10 and life.hunger == 7 and absf(life.saturation - 1.5) < 0.1 and life.frost > 20 and life.air > 110, "Hearts, hunger, cold and breath are saved")
	_expect(absf(game.survival.fallen - fallen) < 1.5 and absf(game.vertical - speed) < 2, "And how far and how fast the player was falling")
	if not await _playing(): return
	await _until(func() -> bool: return game.lies_dead, 10, "the fall ends")
	_expect(game.death[5] == CairnLife.FALL and _lying(_item("Apple")) == 9, "It ends as it would have ended")
	# Whoever dies in the Nether comes back at the start as well.
	game.come_back()
	await _playing()
	game.travel(CairnWorld.NETHER)
	await _until(func() -> bool: return not game.hud.loading, 60, "arriving in the Nether")
	game.bag.slots[0] = Vector3i(World.WOOD, 3, 0)
	game.survival.life.restore({"health": 0})
	await _until(func() -> bool: return game.lies_dead, 5, "the player dies there")
	_expect(game.describe_loss().ends_with("in the Nether"), "The player learns in which world their things are")
	game.come_back()
	await _playing()
	_expect(game.world.blocks.dimension == CairnWorld.OVERWORLD and _health() == 20, "From there one comes back to the first world")
	# Below the End there is nothing.
	game.travel(CairnWorld.THE_END)
	await _until(func() -> bool: return not game.hud.loading, 60, "arriving in the End")
	game.bag.slots[0] = Vector3i(World.WOOD, 3, 0)
	_heal()
	game.player = Vector3(700, game.world.bounds.position.y - 50, 700)
	await _until(func() -> bool: return game.lies_dead, 20, "the void ends the fall")
	_expect(game.death[5] == CairnLife.THE_VOID and game.describe_loss().contains("gone"), "The void kills and keeps everything")
	await _ticks(30)
	_expect(game.world.blocks.count_drops() == 0, "Nothing is left of it")
	game.come_back()
	await _playing()
	await _night_checks()
	await _leave()
	Worlds.erase(folder)

# Everybody comes by themselves: herds by day, and monsters at night.
func _night_checks() -> void:
	_nobody()
	game.day_seconds = game.Heavens.next(game.day_seconds, 9)
	game.world.blocks.populated = true
	_heal()
	_hurry(4)
	var animals := func() -> int: return range(4).reduce(func(sum: int, kind: int) -> int: return sum + game.world.blocks.count_creatures(kind), 0)
	var hunters := func() -> int: return game.world.blocks.count_creatures(-1) - animals.call()
	await _ticks(60 * 12)
	print("By day there are %d animals and %d monsters around" % [animals.call(), hunters.call()])
	_expect(animals.call() >= 4 and hunters.call() <= 20, "There are animals on the plains (%d)" % animals.call())
	game.day_seconds = game.Heavens.next(game.day_seconds, 22)
	var met := await _until(func() -> bool:
		_heal()
		return game.world.blocks.describe_creatures().any(func(row: Array) -> bool: return int(row[0]) >= 4 and row[2] / 1000.0 > game.player.y - 8 and Vector2(row[1] / 1000.0 - game.player.x, row[3] / 1000.0 - game.player.z).length() < 60), 90, "monsters come at night")
	_expect(met, "At night monsters come out")
	game._pause(true)
	_press("Difficulty: Normal")
	_press("Difficulty: Hard")
	_expect(game.difficulty == 0, "The menu changes how dangerous it is")
	_press("Resume")
	await _ticks(10)
	_expect(hunters.call() == 0, "In a peaceful world there are none")
	game.set_difficulty(2)
	game.world.blocks.populated = false
	_nobody()
	_hurry(1)

# Leaves the game in the Nether and comes back to the same place, with the same bag and
# the same blocks in all three worlds.
func _saving_checks() -> void:
	var marks := {}
	var lamb := Vector3.ZERO
	for dimension: int in [CairnWorld.THE_END, CairnWorld.OVERWORLD, CairnWorld.NETHER]:
		if not await _go(dimension): return
		var middle := Vector3i(game.player.floor())
		if dimension == CairnWorld.OVERWORLD: lamb = Vector3(middle) + Vector3(0.5, 0, 2.5)
		for step: int in range(12): await _edit(middle + Vector3i(step - 6, 4, 6 - step), 1 + step)
		if dimension == CairnWorld.OVERWORLD:
			# High above there is a trough. Water in it has just begun to run when the player leaves.
			for x: int in range(-1, 9): for z: int in range(-1, 2):
				await _edit(middle + Vector3i(x, 26, z), World.STONE)
				if z != 0 or x in [-1, 8]: await _edit(middle + Vector3i(x, 27, z), World.STONE)
		await _still()
		marks[dimension] = [middle, _copy(middle, 20), _lights(middle)]
		if dimension == CairnWorld.OVERWORLD:
			# A blue lamb stays behind, and falls asleep when the player leaves.
			_nobody()
			game.world.blocks.minds = false
			game.world.blocks.use_on(game.world.terrain, game.world.blocks.add_creature(_species("Sheep"), lamb, true), _item("Blue dye"))
			await _edit(middle + Vector3i(0, 27, 0), World.WATER_TOP)
			_expect(game.world.block_at(middle + Vector3i(7, 27, 0)) == World.AIR and game.world.blocks.get_running().size() >= 3, "Where water runs is known")
	await _until(func() -> bool: return game.grounded, 10, "the player lands")
	# A chest, a furnace at work, and something on the ground out of reach.
	var chest := Vector3i(game.player.floor()) + Vector3i(3, 5, 3)
	await _place(chest, World.CHEST)
	game.world.store_at(chest).slots[26] = Vector3i(_item("Diamond"), 11, 0)
	game.world.touch(game.world.stores[chest])
	await _place(chest + Vector3i.UP * 2, World.FURNACE)
	var fire: BagScreen.Store = game.world.store_at(chest + Vector3i.UP * 2)
	fire.slots.assign([Vector3i(_number("Sand"), 64, 0), Vector3i(_item("Coal"), 8, 0), Items.NOTHING])
	game.world.touch(fire)
	game.world.blocks.drop(_item("Emerald"), 7, 0, Vector3(chest) + Vector3(0.5, 1.2, 0.5), Vector3.ZERO, 0)
	await _ticks(30)
	var home: Vector3i = marks[CairnWorld.NETHER][0]
	marks[CairnWorld.NETHER] = [home, _copy(home, 20), _lights(home)]
	_expect(await _until(func() -> bool: return game.world.blocks.count_changes() == 0, 5, "changes reach the file"), "Changed blocks are saved while playing")
	var folder: String = Worlds.list()[0].folder
	var why: Array[String] = []
	_expect(Worlds.open(folder, why) == null and why[0].contains("already open"), "A world can only be open once")
	_choose(World.WOOD, 7)
	# A chicken stands beside the player, an arrow is stuck in the ground, and it is a hard world.
	_nobody()
	game.world.blocks.minds = false
	var hen := game.world.blocks.add_creature(_species("Chicken"), game.player + Vector3(1.2, 0.1, 0))
	game.world.blocks.shoot(_item("Arrow"), game.player + Vector3(-1, 1.5, 0), Vector3.DOWN, Vector3.ZERO, 1, false)
	game.set_difficulty(3)
	game.rest.home = [11, 70, -5]
	game.bag.worn[1] = Vector3i(_item("Iron chestplate"), 1, 21)
	game.bag.slots[game.Bag.OTHER] = Vector3i(_item("Shield"), 1, 8)
	await _ticks(20)
	var hen_at: Vector3 = game.world.blocks.get_creature(hen).position
	_expect(game.world.blocks.describe_shots().size() == 1, "An arrow is stuck in the ground")
	game.bag.slots[20] = Vector3i(_item("Iron pickaxe"), 1, 77)
	game.slot = 4
	game.camera.rotation = Vector3(-0.3, 2.1, 0)
	var bag := game.bag.slots.duplicate()
	var place := game.player
	var time := game.day_seconds
	game.weather.choose(game.Weather.STORM)
	var duration := game.weather.left
	game.world.blocks.use_on(game.world.terrain, hen, _item("Wheat seeds"))
	await _leave()
	_expect(DirAccess.get_files_at(folder) == PackedStringArray([Worlds.FILE]), "A world that is not being played is a single file")
	_press("Play")
	_press(NAME)
	if not await _playing(): return
	_expect(game.world.blocks.dimension == CairnWorld.NETHER and game.player.distance_to(place) < 0.1 and game.camera.rotation.is_equal_approx(Vector3(-0.3, 2.1, 0)), "The player is where they left")
	_expect(game.bag.slots == bag and game.slot == 4 and bag[game.Bag.OTHER] == Vector3i(_item("Shield"), 1, 8) and game.bag.worn[1] == Vector3i(_item("Iron chestplate"), 1, 21), "The player still has everything in its place")
	_expect(game.difficulty == 3 and game.survival.life.difficulty == 3 and game.world.blocks.difficulty == 3 and game.rest.home == [11, 70, -5], "It is still a hard world, and the bed is known")
	var living := game.world.blocks.describe_creatures()
	_expect(living.size() == 1 and int(living[0][0]) == _species("Chicken") and hen_at.distance_to(Vector3(living[0][1], living[0][2], living[0][3]) / 1000) < 1, "The chicken is where it was")
	_expect(living.size() == 1 and living[0][-1] is Array and living[0][-1][0] > 0, "The chicken still remembers being fed")
	_expect(game.weather.kind == game.Weather.STORM and absf(game.weather.left - duration) < 5 and not game.weather.visible, "The overworld storm resumes but stays out of the Nether")
	game.weather.choose(game.Weather.CLEAR)
	_expect(game.world.blocks.describe_shots().size() == 1, "And so is the arrow")
	game.set_difficulty(2)
	game.rest.home = []
	game.bag.worn.fill(Items.NOTHING)
	game.bag.slots[game.Bag.OTHER] = Items.NOTHING
	var again: BagScreen.Store = game.world.stores.get(chest + Vector3i.UP * 2)
	_expect(game.world.stores.has(chest) and game.world.stores[chest].slots[26] == Vector3i(_item("Diamond"), 11, 0), "The chest still holds what was in it")
	_expect(again != null and again.slots[1].y == 7 and again.burns < fire.burns + 1 and again.burns > fire.burns - 80, "The furnace goes on where it was")
	_expect(_lying(_item("Emerald")) == 7, "And what lay around lies there still")
	_expect(absf(game.day_seconds - time) < 5, "It is still the same hour")
	for dimension: int in [CairnWorld.NETHER, CairnWorld.THE_END, CairnWorld.OVERWORLD]:
		if dimension != CairnWorld.NETHER and not await _go(dimension): return
		_expect(_copy(marks[dimension][0], 20) == marks[dimension][1], "Every block in world %d is as it was" % dimension)
		if dimension == CairnWorld.OVERWORLD:
			await _until(func() -> bool: return not game.world.blocks.describe_creatures().is_empty(), 5, "somebody wakes up")
			var sheep := game.world.blocks.describe_creatures()
			_expect(sheep.size() == 1 and int(sheep[0][7]) == 11 and int(sheep[0][6]) > 0 and lamb.distance_to(Vector3(sheep[0][1], sheep[0][2], sheep[0][3]) / 1000) < 1, "The lamb has woken up again, still blue")
			_nobody()
		_expect(_lights(marks[dimension][0]) == marks[dimension][2], "And so is the light")
	await _still()
	_expect(roundi(World.BLOCKS[game.world.block_at(marks[CairnWorld.OVERWORLD][0] + Vector3i(7, 27, 0))].level * 9) == 1, "Water that was running when the player left has gone on")
	_expect(marks[CairnWorld.OVERWORLD][2].any(func(light: Vector2i) -> bool: return light.x < 15), "The blocks cast shadows")
	# Leave in the air, and be there again.
	game.flying = true
	game.player.y += 30
	await _ticks(2)
	place = game.player
	await _leave()
	_press("Play")
	_press(NAME)
	if not await _playing(): return
	await _ticks(20)
	_expect(game.flying and game.player.is_equal_approx(place), "A player who was flying still is")
	await _leave()

# Files that cannot be used.
func _file_checks() -> void:
	var folder: String = Worlds.list()[0].folder
	var path := folder.path_join(Worlds.FILE)
	var whole := FileAccess.get_file_as_bytes(path)
	var put := func(bytes: PackedByteArray) -> void: FileAccess.open(path, FileAccess.WRITE).store_buffer(bytes)
	for item: Array in [[62, "newer version", "a file from the future"], [70, "not a world", "someone else's file"], [3, "damaged", "a broken file"]]:
		var changed := whole.duplicate()
		changed[item[0]] = 99
		put.call(changed)
		_press("Play")
		_expect(str(Worlds.list()[0].error).contains(item[1]), "Cairn recognizes " + item[2])
		_expect(get_parent().worlds.page.find_children("*", "Button", true, false)[0].disabled, "And does not open it")
		_key(KEY_ESCAPE, true)
		_key(KEY_ESCAPE, false)
		_expect(get_parent().home.visible, "Esc leads back")
	put.call(whole)

func _backup_checks() -> void:
	Worlds.backup_seconds = -1
	var folder: String = Worlds.list()[0].folder
	_press("Play")
	_press(NAME)
	if not await _playing(): return
	await _until(func() -> bool: return not game.save.is_busy(), 20, "the backup is made")
	_expect(Worlds.backups(folder).size() == 1, "Cairn makes a backup")
	var cell := Vector3i(game.player.floor()) + Vector3i(2, 1, 0)
	var before := game.world.block_at(cell)
	await _edit(cell, World.STONE)
	await _leave()
	_press("Play")
	_press("Backups")
	_press("Go back to *")
	_expect(Worlds.backups(folder).size() == 2, "Going back keeps the world as it was as another backup")
	_press(NAME)
	if not await _playing(): return
	_expect(before != World.STONE and game.world.block_at(cell) == before, "The backup has the older state")
	await _leave()
	_press("Play")
	_press("Delete")
	_press("Delete")
	_expect(not DirAccess.dir_exists_absolute(folder) and Worlds.list().is_empty(), "A world can be deleted")
	_press("Back")
