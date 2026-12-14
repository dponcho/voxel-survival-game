extends "res://scripts/m1_operation_route.gd"

# No call to the terrain scene's _ready, setup or observation. Each control
# owns a distinct process and a fresh directory allocated by the CI launcher.
func _ready() -> void:
	set_process(false)
	set_physics_process(false)
	var fixture: String = ""
	var directory: String = ""
	for argument: String in OS.get_cmdline_user_args():
		if argument.begins_with("--operation-case="): fixture = argument.trim_prefix("--operation-case=")
		if argument.begins_with("--operation-output="): directory = argument.trim_prefix("--operation-output=")
	_configure_experiment()
	var dispatch: bool = scenarios.size() == 1 and scenarios[0].id == "AB-H2-operation-witness" and \
		HeavyAB.active(scenarios[0]) and _workload_id() == "H2" and _duration() == 72.0 and workers == 1 and \
		render_size == 32 and preparation_enabled and not _full_height_observer_enabled() and \
		_terrain_bounds().position.y == -64 and _terrain_bounds().end.y == 192 and not _authorized({}, {}, "")
	probe.configure(1, false)
	var ok: bool = dispatch and not fixture.is_empty() and capture.initialize(probe, directory, fixture) and capture.begin()
	if not ok:
		get_tree().quit(1)
		return
	var steps: int = 0
	while capture.active and capture.poll():
		steps += 1
		if not probe.operation_route_control_step():
			capture.stop("fixture")
			ok = false
			break
		if not capture.poll() or capture.phase_number == 3: break
		# A phase change must never reset the existing native frame budget.
		probe.configure(1, true)
		if not _handover(): break
	var receipt: Dictionary = capture.finish({"dispatch": dispatch, "steps": steps})
	var count: int = capture.phase_number
	var blocked: bool = not _handover() and not capture.begin() and not capture.poll() and capture.finish().is_empty() and \
		not capture.initialize(probe, directory, fixture) and capture.phase_number == count and probe.operation_witness_status(0).is_empty()
	ok = ok and blocked and not receipt.is_empty() and terrain == null
	print("CAIRN_OPERATION_CONTROL=" + JSON.stringify({"case": fixture, "passed": ok, "blocked": blocked,
		"steps": steps, "phases": count, "failure": capture.failure, "route_executed": false}))
	get_tree().quit(0 if ok else 1)
