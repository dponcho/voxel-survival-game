extends Control

# Plays a fixed route through the real world and judges it by what a player
# would notice: slow frames, too much memory or missing terrain. The engine's
# smaller limits are listed for a developer to look at and never decide the result.
signal leave
const Explore = preload("res://scripts/explore.gd")
const Menu = preload("res://scripts/explore_menu.gd")
const Hud = preload("res://scripts/explore_hud.gd")
const Settings = preload("res://scripts/settings.gd")
const World = preload("res://scripts/explore_world.gd")
const Worlds = preload("res://scripts/worlds.gd")
const PLACE := "user://performance/world" # A world of its own, so that saving is part of the work.
const MIB := 1048576.0
const SAMPLE_TICKS := 6
# Limits from PERFORMANCE.md. Each heading is one direction of travel, in turn.
const PHASES: Array[Dictionary] = [
	{"id": "warm_up", "name": "Warm-up", "seconds": 10, "speed": 3.0, "headings": [PI]},
	{"id": "normal", "name": "Normal play", "seconds": 60, "speed": 4.5, "headings": [PI, 3.4, 2.9], "edit_ticks": 20,
		"fps": 60, "private_mib": 1536, "working_mib": 1280, "graphics_mib": 384, "draws": 450, "triangles": 350000},
	{"id": "fast", "name": "Fast travel", "seconds": 60, "speed": 6.5, "glide": true, "headings": [2.36, 2.36, PI / 2, PI, -PI / 2, PI / 2], "edit_ticks": 15,
		"fps": 30, "private_mib": 2048, "working_mib": 1536, "graphics_mib": 384, "draws": 650, "triangles": 550000},
]
const SETTLE_SECONDS := 5.0

var quick := "--quick" in OS.get_cmdline_user_args()
var automatic := "--performance-check" in OS.get_cmdline_user_args()
var game: Explore
var results: Array[Dictionary] = []
var index := -1
var ticks := 0
var frames := PackedInt32Array()
var slowest: Array[Dictionary] = []
var last_frame := 0
var tally: Dictionary
var previous := Vector3.ZERO
var checkpoint := Vector3.ZERO
var detour := 0.0
var borrowed := Vector3i.ZERO
var borrowed_block := 0
var settle_started := 0
var settle_seconds := -1.0
var load_seconds := 0.0
var interrupted := false
var save: CairnSave
var trouble := "" # What kept the world from being saved.
var folder := ""
var lines: Array[String] = []
var title := ""

func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
	game = Explore.new()
	game.scripted = true
	Worlds.erase(PLACE)
	var why: Array[String] = []
	save = Worlds.make(PLACE, "Performance check", World.SEED, why)
	if save == null: trouble = why[0]
	game.save = save
	add_child(game)
	load_seconds = -Time.get_ticks_usec() / 1e6

func _exit_tree() -> void:
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED)
	if save == null: return
	save.give_up()
	while not save.is_finished(): OS.delay_msec(1)
	Worlds.erase(PLACE)

func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and index >= 0 and is_instance_valid(game): interrupted = true

func _input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and event.keycode == KEY_ESCAPE and not automatic:
		get_viewport().set_input_as_handled()
		leave.emit()

func _process(_delta: float) -> void:
	var now := Time.get_ticks_usec()
	if index >= 0 and settle_started == 0 and is_instance_valid(game):
		var usec := now - last_frame
		frames.append(usec)
		# The route never changes, so a slow frame that comes back at the same
		# second in another run belongs to the game, not to the computer.
		if slowest.size() < 8 or usec > slowest[-1].ms * 1000:
			slowest.append({"second": snappedf(float(ticks) / Engine.physics_ticks_per_second, 0.1), "ms": usec / 1000.0})
			slowest.sort_custom(func(a: Dictionary, b: Dictionary) -> bool: return a.ms > b.ms)
			slowest.resize(mini(slowest.size(), 8))
	last_frame = now

func _physics_process(_delta: float) -> void:
	if not is_instance_valid(game) or game.hud.loading: return
	if index < 0:
		if game.catching_up: return
		load_seconds += Time.get_ticks_usec() / 1e6
		_next_phase()
	elif settle_started > 0:
		_settle()
	else:
		_steer()
		_edit()
		if ticks % SAMPLE_TICKS == 0: _sample()
		ticks += 1
		if ticks >= _length(): _finish_phase()

func _length() -> int:
	return (4 if quick else int(PHASES[index].seconds)) * Engine.physics_ticks_per_second

func _next_phase() -> void:
	index += 1
	ticks = 0
	tally = {"samples": 0, "missing_samples": 0, "nearest_missing_m": null, "draws": 0, "triangles": 0, "creatures": 0, "private_mib": -1.0,
		"working_mib": -1.0, "graphics_mib": 0.0, "edits": 0, "refused_edits": 0, "detours": 0, "travelled_m": 0.0, "waits": game.blocked_moves}
	game.speed = PHASES[index].speed
	game.wish = Vector2.ZERO if PHASES[index].has("glide") else Vector2(0, -1)
	previous = game.player
	checkpoint = game.player
	game.probe.reset_terrain_work()
	game.probe.start_edit_trace()
	frames.clear()
	slowest = []
	last_frame = Time.get_ticks_usec()

func _steer() -> void:
	var headings: Array = PHASES[index].headings
	game.camera.rotation = Vector3(-0.22, float(headings[ticks * headings.size() / _length()]) + detour, 0)
	var moved := Vector2(game.player.x - previous.x, game.player.z - previous.z).length()
	tally.travelled_m += moved
	previous = game.player
	if PHASES[index].has("glide"):
		# Keep the full speed over any ground, which walking cannot do uphill.
		var step := Vector3.FORWARD.rotated(Vector3.UP, game.camera.rotation.y) * game.speed / Engine.physics_ticks_per_second
		var ground := game.world.tool.raycast(game.player + step + Vector3.UP * 24, Vector3.DOWN, 48, CairnMesher.TOUCH_WALK)
		game.player += step
		if ground != null: game.player.y = move_toward(game.player.y, ground.position.y + 1.05, 0.2)
		game.vertical = 0
	else:
		# Walk forward, hop up steps, and go round whatever is in front.
		game.jumping = game.in_water or moved < game.speed / Engine.physics_ticks_per_second * 0.5
		detour = move_toward(detour, 0, 0.3 / Engine.physics_ticks_per_second)
		if ticks % 60 == 59:
			if checkpoint.distance_to(game.player) < 1:
				detour += 1.3
				tally.detours += 1
			checkpoint = game.player

# Take one block from the ground beside the path, then put it back. What it leaves stays
# lying there, and pieces fly, as in play.
func _edit() -> void:
	var every: int = PHASES[index].get("edit_ticks", 0)
	if every == 0 or ticks % every != 0: return
	game.probe.tick_edit_trace()
	game.probe.take_edit_events()
	var result := CairnWorld.EDIT_NOT_LOADED
	if borrowed_block != 0:
		result = game.world.blocks.try_edit(game.world.terrain, borrowed, game.world.block_at(borrowed), borrowed_block) as CairnWorld.EditResult
		borrowed_block = 0
	else:
		var side := (game.camera.basis.x * 1.6 + Vector3.DOWN).normalized()
		var hit := game.world.tool.raycast(game.camera.position, side, 8.0, CairnMesher.TOUCH_WALK)
		if hit == null: return
		var block: int = game.world.tool.get_voxel(hit.position)
		result = game.world.mine(hit.position, block)
		if result == CairnWorld.EDIT_DONE:
			borrowed = hit.position
			borrowed_block = block
	tally["edits" if result == CairnWorld.EDIT_DONE else "refused_edits"] += 1

func _sample() -> void:
	var view: Dictionary = game.probe.missing_terrain(game.world.terrain, game.camera)
	tally.samples += 1
	if int(view.missing) > 0:
		tally.missing_samples += 1
		tally.nearest_missing_m = float(view.nearest) if tally.nearest_missing_m == null else minf(tally.nearest_missing_m, view.nearest)
	tally.creatures = maxi(tally.creatures, game.world.blocks.count_creatures())
	tally.draws = maxi(tally.draws, int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)))
	tally.triangles = maxi(tally.triangles, int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME)))
	tally.graphics_mib = maxf(tally.graphics_mib, Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED) / MIB)
	var memory: Dictionary = game.probe.memory()
	tally.private_mib = maxf(tally.private_mib, float(memory.get("private_bytes", -MIB)) / MIB)
	tally.working_mib = maxf(tally.working_mib, float(memory.get("working_set", -MIB)) / MIB)
	if trouble.is_empty(): trouble = save.get_error()
	var left := (_length() - ticks) / Engine.physics_ticks_per_second
	game.hud.banner = "Performance check: %s, %d seconds left. Esc stops it." % [str(PHASES[index].name).to_lower(), left]

func _finish_phase() -> void:
	game.probe.finish_edit_trace()
	tally.waits = game.blocked_moves - int(tally.waits)
	tally.seconds = _length() / Engine.physics_ticks_per_second
	tally.id = PHASES[index].id
	tally.work = game.probe.terrain_work()
	tally.edit_time = game.probe.edit_trace()
	frames.sort()
	var total := 0
	for usec: int in frames: total += usec
	var count := maxi(frames.size(), 1)
	tally.frames = frames.size()
	tally.fps = count * 1e6 / maxf(total, 1)
	for part: Array in [["p50_ms", 0.5], ["p99_ms", 0.99], ["slowest_ms", 1.0]]:
		tally[part[0]] = frames[clampi(ceili(count * part[1]) - 1, 0, count - 1)] / 1000.0 if not frames.is_empty() else 0.0
	if PHASES[index].has("fps"):
		var limit := 1e6 / float(PHASES[index].fps)
		tally.limit_ms = limit / 1000.0
		tally.late_frames = frames.size() - frames.bsearch(ceili(limit), true)
		tally.slowest_frames = slowest
	results.append(tally)
	if index + 1 < PHASES.size():
		_next_phase()
		return
	game.wish = Vector2.ZERO
	game.jumping = false
	settle_started = Time.get_ticks_usec()

func _settle() -> void:
	var waited := (Time.get_ticks_usec() - settle_started) / 1e6
	if game.world.is_settled(game.probe) and (save == null or not save.is_busy()): settle_seconds = waited
	elif waited < SETTLE_SECONDS: return
	_report()

func _report() -> void:
	var real_screen := DisplayServer.get_name() != "headless"
	var reasons: Array[String] = []
	var notes: Array[String] = []
	var isolated := 0
	var too_slow := false
	var spare := INF # The least room any phase had, as a multiple of what it needs.
	var window := get_window().size
	lines = ["Render distance: %d chunks. Window: %d × %d." % [Settings.render_distance, window.x, window.y]]
	var zoom := minf(window.x / 1280.0, window.y / 720.0) # The picture keeps its shape.
	if zoom > 1.01: lines.append("The limits are meant for a window of 1280 × 720. In this one there was %.1f times as much to draw. Do not maximise it if you want to compare." % (zoom * zoom))
	for r: Dictionary in results:
		var phase: Dictionary = PHASES[results.find(r)]
		if not phase.has("fps"): continue
		var label: String = phase.name
		lines.append("%s: %d frames per second on average. The slowest frame took %.1f ms (limit %.1f ms)." % [label, roundi(r.fps), r.slowest_ms, r.limit_ms])
		if real_screen:
			var slow := reasons.size()
			if r.fps < phase.fps: reasons.append("%s averaged %d frames per second and needs %d." % [label, roundi(r.fps), phase.fps])
			elif r.p99_ms > r.limit_ms: reasons.append("More than 1 in 100 frames was late in %s." % label.to_lower())
			else: isolated += int(r.late_frames)
			too_slow = too_slow or reasons.size() > slow
			spare = minf(spare, r.fps / phase.fps)
		if r.edits == 0 or r.travelled_m < r.seconds * phase.speed * 0.5: reasons.append("The route got stuck in %s." % label.to_lower())
		if r.missing_samples > 0: reasons.append("Terrain was missing in view during %s, as close as %d m." % [label.to_lower(), roundi(r.nearest_missing_m)])
		if r.waits > 0: reasons.append("Movement had to wait for terrain %d times in %s." % [r.waits, label.to_lower()])
		for part: Array in [["private_mib", "memory"], ["working_mib", "working memory"], ["graphics_mib", "graphics memory"]]:
			if r[part[0]] > phase[part[0]]: reasons.append("%s used %d MB of %s; the limit is %d MB." % [label, roundi(r[part[0]]), part[1], phase[part[0]]])
		_note(notes, label, phase, r)
	var peak := -1.0
	var crowd := 0
	for r: Dictionary in results:
		peak = maxf(peak, r.private_mib)
		crowd = maxi(crowd, r.creatures)
	if peak > 0: lines.append("Memory: %d MB at most." % roundi(peak))
	lines.append("Creatures: %d around at most." % crowd)
	if settle_seconds < 0: reasons.append("Terrain or saving was still waiting %d seconds after stopping." % int(SETTLE_SECONDS))
	if not trouble.is_empty(): reasons.append("The world could not be saved. " + trouble)
	if int(results[-1].work.faults) > 0: reasons.append("The terrain engine reported %d faults." % results[-1].work.faults)
	var outcome := "passed"
	if not reasons.is_empty(): outcome = "failed"
	elif interrupted: outcome = "repeat"; reasons.append("The window lost focus during the check.")
	elif isolated > 0: outcome = "repeat"; reasons.append("%d isolated late frames. Another program may have caused them." % isolated)
	title = {"passed": "Passed", "failed": "Did not pass", "repeat": "Please run it once more"}[outcome]
	if not real_screen: title += " (no screen, so frame times do not count)"
	if reasons.is_empty(): lines.append("No terrain was missing.")
	else: lines.append_array(reasons)
	if too_slow and Settings.render_distance > Settings.NEAREST: lines.append("A shorter render distance will run faster.")
	elif reasons.is_empty() and real_screen and spare >= 2 and Settings.render_distance < Settings.FARTHEST:
		lines.append("There is room to see farther. Raise the render distance and run this again.")
	_save({"outcome": outcome, "render_distance_chunks": Settings.render_distance, "judged_frame_times": real_screen, "reasons": reasons, "worth_a_look": notes, "loading_seconds": load_seconds,
		"settle_seconds": settle_seconds, "phases": results, "quick": quick, "computer": _computer(),
		"build": get_parent().get("build_info") if get_parent().get("build_info") is Dictionary else {}})
	game.queue_free()
	if automatic:
		get_tree().quit(0)
		return
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	var open := Menu.button(self, "Open report folder", Vector2(92, 560), true)
	open.pressed.connect(func() -> void: OS.shell_open(ProjectSettings.globalize_path(folder)))
	Menu.button(self, "Back to menu", Vector2(402, 560)).pressed.connect(func() -> void: leave.emit())
	open.grab_focus()
	queue_redraw()

# Engine targets that pace the work. Going over one is worth knowing, not a failure.
func _note(notes: Array[String], label: String, phase: Dictionary, r: Dictionary) -> void:
	for kind: String in ["upload", "release", "apply"]:
		var work: Dictionary = r.work[kind]
		if int(work.over_target) > 0: notes.append("%s: %d of %d terrain %s operations passed 0.75 ms; the longest took %.2f ms." % [label, work.over_target, work.count, kind, work.max_usec / 1000.0])
	if int(r.work.frames_over_time) > 0: notes.append("%s: %d of %d busy frames went over the terrain time target; the most was %.2f ms." % [label, r.work.frames_over_time, r.work.busy_frames, r.work.max_frame_usec / 1000.0])
	if int(r.edit_time.p95_usec) > 100000 or int(r.edit_time.max_usec) > 200000 or int(r.edit_time.timed_out) > 0:
		notes.append("%s: changed blocks took up to %d ms to show; 95%% showed within %d ms." % [label, r.edit_time.max_usec / 1000, r.edit_time.p95_usec / 1000])
	if Settings.render_distance > Settings.USUAL: return # The targets below belong to the usual distance.
	if r.draws > phase.draws: notes.append("%s: %d draw calls; the target is %d." % [label, r.draws, phase.draws])
	if r.triangles > phase.triangles: notes.append("%s: %d triangles; the target is %d." % [label, r.triangles, phase.triangles])

func _computer() -> Dictionary:
	var hz := DisplayServer.screen_get_refresh_rate()
	return {"processor": OS.get_processor_name(), "threads": OS.get_processor_count(), "graphics": RenderingServer.get_video_adapter_name(),
		"driver": RenderingServer.get_video_adapter_api_version(), "system": OS.get_name() + " " + OS.get_version(),
		"memory_mib": roundi(float(game.probe.memory().get("machine_bytes", -MIB)) / MIB), "screen_hz": hz if is_finite(hz) else -1.0,
		"window": [get_window().size.x, get_window().size.y]}

func _save(report: Dictionary) -> void:
	folder = "user://performance/" + Time.get_datetime_string_from_system().replace(":", "-")
	for option: String in OS.get_cmdline_user_args():
		if option.begins_with("--report="): folder = option.trim_prefix("--report=")
	DirAccess.make_dir_recursive_absolute(folder)
	var notes: Array[String] = report.worth_a_look
	var text := "Cairn performance check\n\n%s\n\n%s\n" % [title, "\n".join(lines)]
	if not notes.is_empty(): text += "\nWorth a look (these do not affect the result):\n" + "\n".join(notes) + "\n"
	for item: Array in [["report.json", JSON.stringify(report, "  ")], ["report.txt", text]]:
		var file := FileAccess.open(folder.path_join(item[0]), FileAccess.WRITE)
		if file == null: push_error("Could not save " + item[0])
		else: file.store_string(item[1])
	print("CAIRN_PERFORMANCE=" + JSON.stringify(report))

func _draw() -> void:
	if title.is_empty(): return
	draw_rect(Rect2(0, 0, 1280, 720), Menu.INK)
	var font := ThemeDB.fallback_font
	draw_string(font, Vector2(92, 110), "PERFORMANCE CHECK", HORIZONTAL_ALIGNMENT_LEFT, -1, 16, Hud.GOLD)
	draw_string(font, Vector2(92, 170), title, HORIZONTAL_ALIGNMENT_LEFT, 1100, 44, Menu.SNOW)
	draw_multiline_string(font, Vector2(92, 232), ("\n\n" if lines.size() < 7 else "\n").join(lines), HORIZONTAL_ALIGNMENT_LEFT, 1096, 19, -1, Hud.LIGHT)
	draw_string(font, Vector2(92, 660), "The report folder holds the full numbers. Send it to whoever is working on the game.", HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color("b3ccd0"))
