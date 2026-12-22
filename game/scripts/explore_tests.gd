extends Node

# Plays real sessions through the menu, mouse and keyboard, in the editor and in
# both exported players, and checks what the player would see happen.
const Explore = preload("res://scripts/explore.gd")
const World = preload("res://scripts/explore_world.gd")
const Settings = preload("res://scripts/settings.gd")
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

func _until(condition: Callable, seconds: float, label: String) -> bool:
	var deadline := Time.get_ticks_msec() + int(seconds * 1000)
	while not condition.call():
		if Time.get_ticks_msec() > deadline:
			failures.append("Timed out: " + label)
			return false
		await get_tree().process_frame
	return true

func _settled() -> bool:
	return await _until(func() -> bool: return game.world.is_settled(probe), 45, "terrain settles")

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

func _start() -> bool:
	get_parent().home.start.pressed.emit()
	game = get_parent().session
	if not is_instance_valid(game):
		failures.append("Explore did not start")
		return false
	return await _until(func() -> bool: return not game.hud.loading and game.grounded, 60, "session starts")

func _leave() -> void:
	game._pause(true)
	game.hud.exit_button.pressed.emit()
	await _until(func() -> bool: return get_parent().home.visible, 10, "menu returns")
	_expect(not is_instance_valid(game), "The session is gone after leaving")

func _run() -> void:
	if await _start():
		await _start_checks()
		await _mining_checks()
		await _placing_checks()
		await _bridging_checks()
		await _tree_checks()
		await _walking_checks()
		await _distance_checks()
		await _detail_checks()
		await _return_checks()
		await _leave()
	if failures.is_empty() and await _start():
		_expect(game.world.blocks.get_edit_count() == 0 and game.world.carried == [0, 0, 0, 0, 0, 0], "A new session starts fresh")
		await _leave()
	_expect(int(probe.terrain_work().faults) == 0, "The terrain engine reports no faults")
	print("CAIRN_EXPLORE=" + JSON.stringify({"checks": checks, "failures": failures, "passed": failures.is_empty()}))
	get_tree().quit(0 if failures.is_empty() else 1)

func _start_checks() -> void:
	var spawn := game.world.spawn_point()
	_expect(game.player.distance_to(spawn) < 0.1, "The player starts on the ground at the spawn point")
	_expect(game.world.tool.get_voxel(Vector3i(spawn.floor()) + Vector3i.DOWN) == World.TURF, "The spawn point is on turf")
	for turn: int in range(4):
		await _look(turn * PI / 2, -0.3)
		var view: Dictionary = probe.missing_terrain(game.world.terrain, game.camera)
		_expect(int(view.checked) > 10 and int(view.missing) == 0, "No terrain is missing at the start, direction %d" % turn)

func _mining_checks() -> void:
	await _look(0.3, -0.05)
	_expect(game.target == null and not game.marker.visible, "Ground out of reach is not targeted")
	await _look(0.3, -0.8)
	var first: Vector3i = game.target.position
	_expect(game.marker.visible and game.marker.position == Vector3(first), "The outline marks the targeted block")
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.blocks.get_edit_count() == 0 and game.hud.message == "Mine some turf first", "An empty hand places nothing")
	_mouse(MOUSE_BUTTON_LEFT)
	await _ticks(8)
	_expect(game.hud.progress > 0 and game.hud.progress < 1, "Mining shows progress")
	await _look(0.9, -0.8)
	_expect(game.target.position != first and game.hud.progress < 0.2, "Aiming at another block starts over")
	_mouse(MOUSE_BUTTON_LEFT, false)
	await _ticks(2)
	_expect(game.hud.progress == 0 and game.world.blocks.get_edit_count() == 0, "Letting go stops mining")
	_mouse(MOUSE_BUTTON_LEFT)
	game._notification(NOTIFICATION_APPLICATION_FOCUS_OUT)
	_expect(game.hud.paused and not game.mining, "Losing focus pauses the game")
	game.hud.resume_button.pressed.emit()
	# Hold the button once: turf, then the two soil blocks under it.
	await _look(0.3, -1.5)
	var column: Vector3i = game.target.position
	_mouse(MOUSE_BUTTON_LEFT)
	await _until(func() -> bool: return game.world.blocks.get_edit_count() >= 3, 6, "one press keeps mining")
	_mouse(MOUSE_BUTTON_LEFT, false)
	await _ticks(2)
	_expect(game.world.carried == [0, 0, 1, 2, 0, 0], "One long press mined turf and two soil blocks")
	_expect(game.world.tool.get_voxel(column) == 0 and game.world.tool.get_voxel(column + Vector3i.DOWN) == 0, "The mined blocks are gone")
	_expect(game.world.mine(column, World.TURF) == CairnWorld.EDIT_CHANGED and game.world.carried[World.TURF] == 1, "A block cannot be mined twice")

func _placing_checks() -> void:
	await _settled()
	await _until(func() -> bool: return game.grounded, 5, "the player lands in the hole")
	_key(KEY_1, true)
	_key(KEY_1, false)
	_expect(game.selected == World.STONE, "Number keys choose a block")
	_mouse(MOUSE_BUTTON_WHEEL_UP)
	_expect(game.selected == World.LEAVES, "The wheel goes round to the last block")
	for step: int in range(2): _mouse(MOUSE_BUTTON_WHEEL_DOWN)
	_expect(game.selected == World.TURF, "The wheel chooses a block")
	_mouse(MOUSE_BUTTON_WHEEL_DOWN)
	await _look(0.3, -1.5)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.carried[World.SOIL] == 2 and game.hud.message == "You are standing there", "A block cannot be placed inside the player")
	# Stand on the surface again, at a corner where four regions meet, and build there.
	var corner := Vector3(0.5, 0, 0.5)
	for x: int in [32, 64, -32, -64]:
		var top := game.world.tool.raycast(Vector3(x + 0.5, 140, 0.5), Vector3.DOWN, 150)
		if top != null and top.position.y > 40: corner = Vector3(x + 0.5, top.position.y + 1, 0.5)
	game.player = corner + Vector3(1.6, 0.05, 1.6)
	await _settled()
	await _until(func() -> bool: return game.grounded, 10, "the player lands")
	var cell := Vector3i(corner.floor())
	while game.world.tool.get_voxel(cell) != 0: cell.y += 1
	while game.world.tool.get_voxel(cell + Vector3i.DOWN) == 0: cell.y -= 1
	probe.start_edit_trace()
	_expect(game.world.place(cell, World.SOIL) == CairnWorld.EDIT_DONE and game.world.carried[World.SOIL] == 1, "Placing uses exactly one block")
	await _settled()
	probe.finish_edit_trace()
	var events: Array = probe.take_edit_events()
	_expect(events.size() == 1 and events[0].outcome == "shown" and events[0].regions.size() >= 4, "A block at a region corner redraws every region it touches")
	var fall := game.mover.get_motion(Vector3(cell) + Vector3(0.5, 3, 0.5), Vector3.DOWN * 3, game.BODY, game.world.terrain)
	_expect(absf(fall.y + 2) < 0.05, "The placed block holds the player up")

# Build out over a drop and straight up, the way Java Edition players do.
func _bridging_checks() -> void:
	var slab := Vector3i(game.player.floor()) + Vector3i(0, 9, 0)
	while game.world.blocks.try_edit(game.world.terrain, slab, 0, World.STONE) == CairnWorld.EDIT_BUSY: await get_tree().process_frame
	game.world.carried[World.STONE] = 20
	_key(KEY_1, true)
	_key(KEY_1, false)
	await _stand_on(slab)
	await _look(PI / 2, -1.4) # Facing -X, so that S backs out over +X.
	_key(KEY_SHIFT, true)
	_key(KEY_S, true)
	await _ticks(90)
	var edge := game.player.x - slab.x - 1
	_expect(game.grounded and edge > 0.2 and edge < 0.31, "Sneaking stops at the very edge (%.2f m past it)" % edge)
	_expect(is_equal_approx(game.eye_m, game.SNEAK_EYE_M), "Sneaking lowers the view")
	_mouse(MOUSE_BUTTON_RIGHT)
	await _ticks(210)
	_mouse(MOUSE_BUTTON_RIGHT, false)
	_key(KEY_S, false)
	await _ticks(2)
	var length := 0
	while game.world.tool.get_voxel(slab + Vector3i(length + 1, 0, 0)) == World.STONE: length += 1
	_expect(length >= 4 and game.world.carried[World.STONE] == 20 - length, "Holding the button while backing out builds a bridge (%d blocks)" % length)
	_expect(absf(game.player.y - slab.y - 1) < 0.01 and game.hud.message.is_empty(), "The player never leaves the bridge")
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

# Find the nearest tree, cut a log out of it by hand and put it back beside it.
func _tree_checks() -> void:
	var spawn := Vector3i(game.world.spawn_point().floor())
	game.player = game.world.spawn_point()
	await _settled()
	var trunk := Vector3i.MIN
	var nearest := INF
	for x: int in range(-24, 25): for z: int in range(-24, 25): for y: int in range(-12, 13):
		var cell := spawn + Vector3i(x, y, z)
		if Vector2(x, z).length() < nearest and game.world.tool.get_voxel(cell) == World.WOOD and game.world.tool.get_voxel(cell + Vector3i.DOWN) == World.TURF:
			nearest = Vector2(x, z).length()
			trunk = cell
	_expect(nearest > 3 and nearest < 24, "There are trees near the start, but not over it (%.0f m)" % nearest)
	if nearest == INF: return
	var logs := 0
	while game.world.tool.get_voxel(trunk + Vector3i(0, logs, 0)) == World.WOOD: logs += 1
	_expect(logs >= 6 and game.world.tool.get_voxel(trunk + Vector3i(0, logs, 0)) == World.LEAVES and game.world.tool.get_voxel(trunk + Vector3i(2, logs - 3, 0)) == World.LEAVES, "A tree has a trunk (%d logs) and a crown" % logs)
	# Stand beside it, wherever the ground is there, and look at the trunk.
	game.player = Vector3(trunk) + Vector3(2.5, 2.05, 0.5)
	await _ticks(2)
	await _until(func() -> bool: return game.grounded, 5, "the player lands beside the tree")
	await _look(PI / 2, 0)
	_expect(game.target_block == World.WOOD, "The trunk can be aimed at")
	var cut: Vector3i = game.target.position
	_mouse(MOUSE_BUTTON_LEFT)
	await _until(func() -> bool: return game.world.carried[World.WOOD] == 1, 3, "a log is cut")
	_mouse(MOUSE_BUTTON_LEFT, false)
	_expect(game.world.tool.get_voxel(cut) == 0 and game.world.tool.get_voxel(cut + Vector3i.UP) == World.WOOD, "Only that log is gone")
	_key(KEY_4, true)
	_key(KEY_4, false)
	await _look(PI / 2, -0.75)
	await _click(MOUSE_BUTTON_RIGHT)
	_expect(game.world.carried[World.WOOD] == 0, "The log can be placed again")

func _click(button: MouseButton) -> void:
	_mouse(button)
	await _ticks(3)
	_mouse(button, false)
	await _ticks(2)

# Walk by keyboard only, in one direction, and climb whatever is in the way.
func _walking_checks() -> void:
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
	_expect(highest - lowest > 2.5, "Walking follows the hills (%.1f m)" % (highest - lowest))
	_expect(game.blocked_moves == 0, "Terrain is always there before the player")

# The pause screen changes how far the player sees, and no gap ever shows.
func _distance_checks() -> void:
	var usual := Settings.render_distance
	_expect(game.view_m == usual * 16, "The player sees as far as the setting says")
	for chunks: int in [10, 4, usual]:
		game._pause(true)
		game.hud.distance.value = chunks
		game.hud.resume_button.pressed.emit()
		var gaps := [0]
		await _until(func() -> bool:
			gaps[0] += int(probe.missing_terrain(game.world.terrain, game.camera).missing)
			return game.view_m == chunks * 16 and game.change_seconds <= 0 and not game.catching_up, 45, "a render distance of %d chunks" % chunks)
		_expect(gaps[0] == 0, "No gap shows while changing to %d chunks" % chunks)
		_expect(game.camera.far == chunks * 16 and game.env.fog_depth_end == chunks * 16, "The view and the fog end at %d chunks" % chunks)
		for turn: int in range(4):
			await _look(turn * PI / 2, -0.2)
			gaps[0] += int(probe.missing_terrain(game.world.terrain, game.camera).missing)
		_expect(gaps[0] == 0, "Nothing is missing around the player at %d chunks" % chunks)
	var path := "user://settings-check.cfg"
	Settings.set_render_distance(99)
	Settings.keep(path)
	Settings.set_render_distance(usual)
	Settings.restore(path)
	DirAccess.remove_absolute(path)
	_expect(Settings.render_distance == Settings.FARTHEST, "The setting is kept within its range and remembered")
	Settings.set_render_distance(usual)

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
	var ground := game.world.tool.raycast(game.player + Vector3(2, 3, 2), Vector3.DOWN, 40)
	probe.start_edit_trace()
	_expect(ground != null and game.world.mine(ground.position, game.world.tool.get_voxel(ground.position)) == CairnWorld.EDIT_DONE, "Mining still works afterwards")
	await _settled()
	_expect(int(probe.edit_trace().shown) == 1, "Terrain still updates afterwards")
	probe.finish_edit_trace()

# Changes survive leaving the area and coming back.
func _return_checks() -> void:
	var home := game.player
	var changed := Vector3i(home.floor()) + Vector3i(2, 3, 0)
	while game.world.blocks.try_edit(game.world.terrain, changed, 0, World.STONE) == CairnWorld.EDIT_BUSY: await get_tree().process_frame
	game.scripted = true
	game.set_physics_process(false)
	game.world.viewer.position = home + Vector3(900, 0, 0)
	await _ticks(4)
	await _settled()
	_expect(not game.world.is_loaded(AABB(Vector3(changed), Vector3.ONE)), "Distant terrain is unloaded")
	game.world.viewer.position = home
	await _ticks(4)
	await _settled()
	_expect(game.world.tool.get_voxel(changed) == World.STONE, "A placed block is still there after coming back")
	game.set_physics_process(true)
	game.scripted = false
