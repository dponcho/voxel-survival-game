extends Control

const REQUIRED_CLASSES: Array[StringName] = [
	&"VoxelTerrain", &"VoxelMesherBlocky", &"VoxelBoxMover", &"SandboxWorld"
]
var build_info: Dictionary = {}
var profile: OptionButton
const ExploreMenu = preload("res://scripts/explore_menu.gd")
var home: ExploreMenu
var session: Node3D


func _ready() -> void:
	if "--operation-route-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_operation_route_tests.gd").new())
		return
	if "--operation-route" in OS.get_cmdline_user_args():
		$Margin.hide()
		add_child(load("res://scripts/m1_operation_route.gd").new())
		return
	if "--operation-witness-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_operation_witness_tests.gd").new())
		return
	if "--mesh-retirement-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_mesh_retirement_tests.gd").new())
		return
	if "--preparation-prefix-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_preparation_prefix_tests.gd").new())
		return
	if "--preparation-demand-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_preparation_demand_tests.gd").new())
		return
	if "--preparation-demand-pilot" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_preparation_demand_runtime.gd").new())
		return
	if "--observer-disposal-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_observer_disposal_tests.gd").new())
		return
	if "--shipping-observer-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_shipping_observer_tests.gd").new())
		return
	if "--shipping-observer-pilot" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_shipping_observer_runtime.gd").new())
		return
	if "--shipping-cycles-check" in OS.get_cmdline_user_args():
		$Margin.hide()
		add_child(load("res://scripts/m1_shipping_cycles_tests.gd").new())
		return
	if "--shipping-cycles-pilot" in OS.get_cmdline_user_args():
		$Margin.hide()
		add_child(load("res://scripts/m1_shipping_cycles_runtime.gd").new())
		return
	if "--cpu-cycle-capability" in OS.get_cmdline_user_args():
		$Margin.hide()
		add_child(load("res://scripts/m1_cpu_cycle_capability.gd").new())
		return
	if "--shipping-pilot" in OS.get_cmdline_user_args() or "--shipping-pilot-check" in OS.get_cmdline_user_args():
		$Margin.hide()
		add_child(load("res://scripts/m1_shipping_runtime.gd").new())
		return
	if "--full-height-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_full_height_runtime.gd").new())
		return
	if "--ordinary-admission-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_ordinary_admission_runtime.gd").new())
		return
	if "--frontier-reversal-replay" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_frontier_reversal_runtime.gd").new())
		return
	if "--frontier-admission-replay" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_frontier_admission_runtime.gd").new())
		return
	if "--frontier-travel-replay" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_frontier_travel_runtime.gd").new())
		return
	if "--frontier-edit-replay" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_frontier_edit_runtime.gd").new())
		return
	if "--frontier-boundary-replay" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/m1_frontier_boundary_runtime.gd").new())
		return
	if "--frame-slack-probe" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/benchmark_frame_slack_runtime.gd").new())
		return
	if "--cpu-dose-probe" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/benchmark_cpu_dose_runtime.gd").new())
		return
	if "--benchmark" in OS.get_cmdline_user_args() or "--m1-smoke" in OS.get_cmdline_user_args():
		get_tree().call_deferred("change_scene_to_file", "res://scenes/benchmark.tscn")
		return
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://build_info.json"))
	if parsed is Dictionary:
		build_info = parsed
	$Margin/Content/Build.text = "Build %s\nGodot %s • Renderer: %s (%s)" % [
		str(build_info.get("game_commit", "unavailable")).left(12),
		Engine.get_version_info().get("string", "unavailable"),
		RenderingServer.get_current_rendering_method(), DisplayServer.get_name()
	]
	$Margin/Content/Check.pressed.connect(_interactive_check)
	$Margin/Content/Quit.pressed.connect(func() -> void: get_tree().quit())
	$Margin/Content/Check.grab_focus()
	$Margin/Content/Description.text = "Milestone 1 • Terrain and engine performance experiment"
	$Margin/Content.add_theme_constant_override("separation", 8)
	profile = OptionButton.new()
	for label: String in ["32³ render blocks • 1 worker (baseline)", "16³ render blocks • 1 worker", "32³ render blocks • 2 workers", "16³ render blocks • 2 workers"]:
		profile.add_item(label)
	$Margin/Content.add_child(profile)
	$Margin/Content.move_child(profile, 5)
	var pilot := Button.new()
	pilot.text = "Run focused shipping diagnostic pilot (~12–18 min)"
	pilot.pressed.connect(_launch_shipping_pilot)
	$Margin/Content.add_child(pilot)
	$Margin/Content.move_child(pilot, 6)
	for entry: Array in [["Calibrate heavy-route measurements (~7 min + loading)", "calibration"], ["Compare heavy-route probe cost (~7 min + loading)", "heavy-ab"], ["Run startup timing check (~20 s + loading)", "startup"], ["Run performance check (~24 min)", "full"], ["Compare all four settings (~96 min)", "matrix"], ["View the M1 test route", "explore"]]:
		var button := Button.new()
		button.text = entry[0]
		button.pressed.connect(_launch_benchmark.bind(entry[1]))
		$Margin/Content.add_child(button)
		$Margin/Content.move_child(button, $Margin/Content.get_child_count() - 2)
	if "--self-test" in OS.get_cmdline_user_args():
		var report: Dictionary = await _self_test()
		print("CAIRN_SELF_TEST=" + JSON.stringify(report))
		get_tree().quit(0 if report["passed"] else 1)
		return
	$Margin.hide()
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	home = ExploreMenu.new()
	add_child(home)
	home.play.connect(_play)
	var back := Button.new()
	back.text = "Back to menu"
	back.position = Vector2(1010, 34)
	back.size = Vector2(188, 42)
	add_child(back)
	back.hide()
	back.pressed.connect(func() -> void:
		$Margin.hide()
		back.hide()
		_show_home())
	home.diagnostics.connect(func() -> void:
		home.hide()
		$Margin.show()
		back.show()
		$Margin/Content/Check.grab_focus())
	if "--prototype-check" in OS.get_cmdline_user_args():
		add_child(load("res://scripts/explore_tests.gd").new())

func _play() -> void:
	if is_instance_valid(session): return
	home.hide()
	session = load("res://scripts/explore.gd").new()
	session.connect("leave", _end_session, CONNECT_ONE_SHOT)
	add_child(session)

func _end_session() -> void:
	session.queue_free()
	await session.tree_exited
	session = null
	_show_home()

func _show_home() -> void:
	home.show()
	home.start.grab_focus()

func _launch_shipping_pilot() -> void:
	# The pilot is fixed at 32-cube / one worker, never the profile dropdown.
	if OS.create_process(OS.get_executable_path(), PackedStringArray(["--", "--shipping-pilot"])) > 0: get_tree().quit()
	else: $Margin/Content/Result.text = "Could not start the focused diagnostic pilot."

func _launch_benchmark(mode: String) -> void:
	var sizes: Array[int] = [32, 16, 32, 16]
	var counts: Array[int] = [1, 1, 2, 2]
	var arguments := PackedStringArray(["--", "--benchmark", "--render-size=%d" % sizes[profile.selected], "--workers=%d" % counts[profile.selected], "--benchmark-mode=" + mode])
	if OS.create_process(OS.get_executable_path(), arguments) > 0: get_tree().quit()
	else: $Margin/Content/Result.text = "Could not start the engine check."


func _interactive_check() -> void:
	$Margin/Content/Check.disabled = true
	var report: Dictionary = await _self_test()
	$Margin/Content/Result.text = (
		"Startup check passed. Native modules are ready. Performance remains unverified."
		if report["passed"] else "Startup check failed: " + str(report["errors"])
	)
	$Margin/Content/Check.disabled = false


func _self_test() -> Dictionary:
	var errors: Array[String] = []
	for class_name_value: StringName in REQUIRED_CLASSES:
		if not ClassDB.can_instantiate(class_name_value):
			errors.append("Missing native class: " + str(class_name_value))
	if not errors.is_empty():
		return {"passed": false, "errors": errors}
	var entry: RefCounted = ClassDB.instantiate(&"SandboxWorld")
	var identity: Dictionary = entry.call("get_build_identity")
	for key: String in ["engine_inputs", "godot_commit", "voxel_commit"]:
		if identity.get(key, "") != build_info.get(key, "missing"):
			errors.append("Build identity mismatch: " + key)
	var terrain: Node3D = ClassDB.instantiate(&"VoxelTerrain")
	terrain.set("generate_collisions", false)
	var mesher: Resource = ClassDB.instantiate(&"VoxelMesherBlocky")
	terrain.set("mesher", mesher)
	var mover: RefCounted = ClassDB.instantiate(&"VoxelBoxMover")
	if mover == null or terrain.get("generate_collisions") != false:
		errors.append("Voxel collision configuration failed")
	add_child(terrain)
	await get_tree().process_frame
	if not terrain.is_inside_tree():
		errors.append("Native terrain did not enter the scene tree")
	terrain.queue_free()
	await get_tree().process_frame
	if VoxelEngine.get_thread_count() != 1:
		errors.append("Expected exactly one terrain worker")
	if ProjectSettings.get_setting("rendering/renderer/rendering_method") != "gl_compatibility":
		errors.append("Compatibility renderer is not configured")
	var probe_path: String = "user://m0-startup-probe.tmp"
	var probe: FileAccess = FileAccess.open(probe_path, FileAccess.WRITE)
	if probe == null:
		errors.append("Default data directory is not writable")
	else:
		probe.store_string("Cairn M0")
		probe.close()
		if FileAccess.get_file_as_string(probe_path) != "Cairn M0":
			errors.append("Data directory readback failed")
		DirAccess.remove_absolute(probe_path)
	return {
		"passed": errors.is_empty(), "errors": errors, "identity": identity,
		"game_commit": build_info.get("game_commit", "unavailable"),
		"display": DisplayServer.get_name(), "terrain_workers": VoxelEngine.get_thread_count(),
		"renderer": RenderingServer.get_current_rendering_method(),
		"target_performance": "not_run"
	}
