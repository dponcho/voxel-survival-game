extends Node

# Run the same Explore button, native voxel tool, mover, edits and session
# teardown in the matching editor and Windows players. Never touch user files.
const Play = preload("res://scripts/explore.gd")
const BORDER := Vector3i(32, -1, 10)
const PLACED := Vector3i(31, 0, 10)
var failures: Array[String] = []
var checks := 0
var probe := CairnProbe.new()
var game: Play

func _ready() -> void:
	call_deferred("_run")

func _expect(ok: bool, label: String) -> void:
	checks += 1
	if not ok: failures.append(label)

func _settle() -> bool:
	var deadline := Time.get_ticks_msec() + 45000
	for step: int in range(4): await get_tree().process_frame
	while Time.get_ticks_msec() < deadline:
		var stats: Dictionary = probe.snapshot()
		var busy := int(stats.generation_jobs) + int(stats.mesh_jobs) + int(stats.result_jobs) + int(stats.main_jobs) + int(stats.retired_meshes)
		if is_instance_valid(game):
			var live: Dictionary = game.terrain.get_statistics()
			busy += int(live.pending_data) + int(live.pending_mesh) + int(live.loading_data)
			if game.hud.loading or not game.grounded: busy += 1
		if busy == 0: return true
		await get_tree().process_frame
	failures.append("World did not settle")
	return false

func _click(button: MouseButton, down: bool = true) -> void:
	var press := InputEventMouseButton.new()
	press.button_index = button
	press.pressed = down
	get_viewport().push_input(press)

func _play() -> bool:
	get_parent().get("home").get("start").pressed.emit()
	game = get_parent().get("session")
	if not is_instance_valid(game):
		failures.append("Explore button did not start a session")
		return false
	return await _settle()

func _end() -> void:
	game._pause(true)
	game.hud.exit_button.pressed.emit()
	await get_tree().process_frame
	await get_tree().process_frame
	_expect(not is_instance_valid(game) and get_parent().get("home").visible, "Menu after exit")
	await _settle()

func _run() -> void:
	if await _play():
		await _exercise()
		await _end()
	if failures.is_empty() and (await _play()):
		_expect(game.tool.get_voxel(BORDER) == 2 and game.tool.get_voxel(PLACED) == 0, "Fresh terrain")
		_expect(game.counts == [0, 0, 0] and game.edited.is_empty(), "Fresh inventory")
		await _end()
	_expect(int(probe.snapshot().overloads) == 0, "No native overload")
	var report := {"checks": checks, "failures": failures, "passed": failures.is_empty()}
	print("CAIRN_EXPLORE=" + JSON.stringify(report))
	get_tree().quit(0 if failures.is_empty() else 1)

func _exercise() -> void:
	_expect(game.grounded and absf(game.player.y) < 0.02, "Spawn on turf")
	_expect(game.marker.visible and game.marker.position == Vector3(BORDER), "Outline at first hit")
	game.camera.rotation.x = -0.1
	_expect(game._target() == null, "Ground outside reach")
	game.camera.rotation.x = -0.66
	var hit := game._target()
	_expect(hit != null and hit.position == BORDER and hit.previous_position == BORDER + Vector3i.UP, "Native face at seam")
	if hit == null: return
	_click(MOUSE_BUTTON_RIGHT)
	_expect(game.edited.is_empty() and game.counts[2] == 0, "Empty hand refused")
	_click(MOUSE_BUTTON_LEFT)
	for tick: int in range(10): await get_tree().physics_frame
	_expect(game.hud.progress > 0 and game.hud.progress < 1, "Partial mine")
	game.camera.rotation.x = -1.03
	for tick: int in range(13): await get_tree().physics_frame
	_expect(game.tool.get_voxel(Vector3i(31, -1, 10)) == 2 and game.edited.is_empty(), "Aim change cancelled progress")
	_click(MOUSE_BUTTON_LEFT, false)
	_expect(game.hud.progress == 0 and not game.holding, "Release cancelled progress")
	game.camera.rotation.x = -0.66
	_click(MOUSE_BUTTON_LEFT)
	game._notification(NOTIFICATION_APPLICATION_FOCUS_OUT)
	_click(MOUSE_BUTTON_LEFT)
	_expect(game.hud.paused and not game.holding, "Focus loss cancelled input")
	game.hud.resume_button.pressed.emit()
	probe.start_edit_trace(true)
	_click(MOUSE_BUTTON_LEFT)
	for tick: int in range(30): await get_tree().physics_frame
	_click(MOUSE_BUTTON_LEFT, false)
	await _settle()
	probe.finish_edit_trace()
	var events: Array = probe.take_edit_events()
	_expect(events.size() == 1 and events[0].outcome == "submitted" and events[0].targets.size() >= 2, "Border remeshed")
	_expect(game.tool.get_voxel(BORDER) == 0 and game.counts == [0, 0, 1], "Exactly one turf credited")
	_expect(not game._commit(BORDER, 2, 0) and game.counts[2] == 1, "Stale edit denied")
	game.camera.rotation.x = -1.52
	_click(MOUSE_BUTTON_RIGHT)
	_expect(game.tool.get_voxel(Vector3i(30, 0, 10)) == 0 and game.counts[2] == 1, "Body overlap denied")
	game.camera.rotation.x = -1.03
	_click(MOUSE_BUTTON_RIGHT)
	await _settle()
	_expect(game.tool.get_voxel(PLACED) == 2 and game.counts == [0, 0, 0], "Place on adjacent face once")
	_expect(game.edited.size() == 2, "Exactly two coordinates edited")
	var motion := game.mover.get_motion(game.player, Vector3.RIGHT, game.BODY, game.terrain)
	_expect(motion.x >= 0 and motion.x < 0.3, "Placed block stops player")
	_click(MOUSE_BUTTON_WHEEL_DOWN)
	_expect(game.selected == 1, "Wheel selection")
	var jump := InputEventKey.new()
	jump.pressed = true
	jump.keycode = KEY_SPACE
	get_viewport().push_input(jump)
	for tick: int in range(20): await get_tree().physics_frame
	_expect(game.player.y > 1.0, "Jump clears one block")
	for tick: int in range(45): await get_tree().physics_frame
	_expect(game.grounded, "Landed")
