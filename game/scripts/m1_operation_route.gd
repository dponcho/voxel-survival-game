extends "res://scripts/m1_full_height_runtime.gd"

# The candidate is launchable only under a future, separately reviewed exact
# declaration. No workflow supplies one. Controls never invoke this entry.
const Capture = preload("res://scripts/m1_operation_capture.gd")
var capture := Capture.new()
var output_directory: String = ""
var declaration_sha256: String = ""
var proxy_start: Dictionary = {}
var proxy_writer: Dictionary = {}
var edits: Array = []
var checkpoints: Array = []
var work_started_usec: int = 0
var last_command_usec: int = 0
var position_error_m: float = 0.0
var preparation_age: int = 0
var command_checks: int = 0
var peak_interval: int = 0

func _configure_experiment() -> void:
	super._configure_experiment()
	mode = "operation-route"
	workers = 1
	preparation_enabled = true
	scenarios[0]["id"] = "AB-H2-operation-witness"

func _full_height_observer_enabled() -> bool:
	return false

func _authorized(d: Dictionary, info: Dictionary, executable: String) -> bool:
	if OS.has_feature("editor") or OS.is_debug_build() or not OS.has_feature("windows"): return false
	if d.get("schema") != "cairn-operation-declaration-1" or d.get("authorized") != true: return false
	if d.get("processes") != 1 or d.get("automatic_retry") != false or d.get("stop_on_first_failure") != true: return false
	var pack: String = executable.get_base_dir().path_join("Cairn.pck")
	return d.get("game_commit") == info.game_commit and d.get("native_source_key") == info.native_source_key and \
		d.get("exe_sha256") == info.engine_binaries["template_release.exe"] and d.get("exe_sha256") == FileAccess.get_sha256(executable) and \
		d.get("pck_sha256") == FileAccess.get_sha256(pack) and str(d.get("pck_sha256", "")).length() == 64 and \
		d.get("workload_sha256") == FileAccess.get_sha256(Capture.INVENTORY)

func _ready() -> void:
	var declaration: String = ""
	var valid: bool = true
	for arg: String in OS.get_cmdline_user_args():
		if arg.begins_with("--operation-declaration=") and declaration.is_empty(): declaration = arg.trim_prefix("--operation-declaration=")
		elif arg.begins_with("--operation-output=") and output_directory.is_empty(): output_directory = arg.trim_prefix("--operation-output=")
		elif arg != "--operation-route": valid = false
	var info: Dictionary = JSON.parse_string(FileAccess.get_file_as_string("res://build_info.json"))
	var d: Variant = JSON.parse_string(FileAccess.get_file_as_string(declaration)) if not declaration.is_empty() and FileAccess.file_exists(declaration) else null
	if not valid or not d is Dictionary or not _authorized(d, info, OS.get_executable_path()) or not output_directory.is_absolute_path() or DirAccess.dir_exists_absolute(output_directory) or DirAccess.make_dir_absolute(output_directory) != OK:
		set_process(false)
		set_physics_process(false)
		print("CAIRN_OPERATION_DECLARATION_REQUIRED")
		get_tree().quit(2)
		return
	declaration_sha256 = FileAccess.get_sha256(declaration)
	super._ready()

func _start_scenario() -> void:
	if not capture.initialize(probe, output_directory):
		state = "finished"
		get_tree().quit(1)
		return
	probe.configure(1, true)
	super._start_scenario()
	actor_ticks = 0
	RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), false)

func _open_reports(_suffix: String = "") -> void:
	# No inherited CSV, edit, observation or finalization streams. Only the
	# original proxy workload uses the sink, overwriting one bounded file.
	pass

func _begin_phase(label: String, _trace: bool = true) -> void:
	if not capture.begin(): return
	phase_name = label
	phase_id = capture.phase_number

func _handover() -> bool:
	if not capture.close_phase(): return false
	return capture.begin()

func _begin_measurement() -> void:
	if not _handover():
		_finalize_route()
		return
	phase_id = capture.phase_number
	phase_name = "work"
	frontier.configure_renderer_model({"godot_commit": build_info.godot_commit,
		"rendering_method": initial_machine.renderer, "rendering_driver": initial_machine.rendering_driver,
		"platform": initial_machine.platform, "display": initial_machine.display})
	probe.start_edit_trace(true)
	edit_trace_active = true
	_policy(true)
	workload_contract = _capture_workload_contract()
	workload_contract.merge({"version": "cairn-operation-route-1", "full_height_observation": false,
		"render_queries": false, "sparse_operation_witnesses": true}, true)
	if policy_failed:
		capture.stop("policy")
		_finalize_route()
		return
	proxy_start = probe.cpu_cycle_observation()
	sink.start(output_directory.path_join("work"))
	work_started_usec = Time.get_ticks_usec()
	last_frame_usec = work_started_usec
	state = "running"

func _physics_step(delta: float) -> void:
	if state != "running" or capture.sealed or not capture.poll(): return
	var before: int = simulation_ticks
	super._physics_step(delta)
	if simulation_ticks == before: return
	last_command_usec = Time.get_ticks_usec()
	var target: Vector3 = _route_target()
	position_error_m = maxf(position_error_m, maxf(absf(target.x - player.x), absf(target.z - player.z)))
	preparation_age = maxi(preparation_age, simulation_ticks - source_tick)
	var desired: Vector3 = source_pose + _direction(preparation_direction) * 32.0
	if position_error_m >= 0.01 or preparation_age > 8 or source_tick > preparation_decision_tick or \
		preparation_decision_tick >= simulation_ticks or preparation_direction != _leg(preparation_decision_tick + 1) or \
		preparation.position != desired or (simulation_ticks >= 120 and (player.y < 64.0 or player.y > 64.01)) or \
		actor_ticks != simulation_ticks * 24 or accepted_edits != simulation_ticks / 15 or proxy_saves != simulation_ticks / 60:
		capture.stop("work")
	else:
		command_checks += 1
	if simulation_ticks % 1440 == 0:
		checkpoints.append([simulation_ticks, full_command_hash, player.x, player.y, player.z, actor_ticks, accepted_edits, proxy_saves, last_command_usec])
	if report_io_failed or sink.has_failed(): capture.stop("proxy")
	if readiness_stops or rejected_edits or policy_failed or not integration_failures.is_empty(): capture.stop("work")

func _sample_resources(n: Dictionary) -> void:
	for key: String in ["generation_jobs", "mesh_jobs", "result_jobs", "main_jobs", "private_bytes", "working_set", "retired_high_water"]:
		peaks[key] = maxi(int(peaks.get(key, 0)), int(n.get(key, 0)))
	if is_instance_valid(terrain):
		var stats: Dictionary = terrain.get_statistics()
		for key: String in ["resident_mesh", "resident_data"]:
			peaks[key] = maxi(int(peaks.get(key, 0)), int(stats.get(key, 0)))
	peaks["pool_voxel_total"] = maxi(int(peaks.get("pool_voxel_total", 0)), int(VoxelEngine.get_stats().memory_pools.voxel_total))
	if n.overloads or peaks.generation_jobs + peaks.mesh_jobs > 64 or peaks.result_jobs > 16 or peaks.retired_high_water > 768 or \
		peaks.private_bytes > 2147483648 or peaks.working_set > 1610612736 or peaks.pool_voxel_total > 201326592 or \
		peaks.get("resident_mesh", 0) > 512 or peaks.get("resident_data", 0) > 8192: capture.stop("resources")

func _drained(n: Dictionary) -> bool:
	return n.generation_jobs + n.mesh_jobs + n.result_jobs + n.main_jobs + n.retired_meshes == 0

func _process(_delta: float) -> void:
	if state == "finished" or capture.sealed: return
	if not capture.poll():
		_finalize_route()
		return
	var n: Dictionary = probe.snapshot()
	_sample_resources(n)
	if not capture.failure.is_empty():
		_finalize_route()
		return
	if state == "loading":
		var s: Dictionary = terrain.get_statistics()
		if _drained(n) and int(s.get("resident_data", 0)) > 0 and int(s.get("pending_data", 1)) + int(s.get("pending_mesh", 1)) + int(s.get("loading_data", 1)) == 0:
			_begin_measurement()
		return
	if state == "draining":
		if _drained(n): _finalize_route()
		return
	var now: int = Time.get_ticks_usec()
	peak_interval = maxi(peak_interval, now - last_frame_usec)
	if now - last_frame_usec > 33333: misses += 1
	last_frame_usec = now
	sample_count += 1
	_advance_preparation()
	probe.tick_edit_trace()
	_collect_edits()
	if not capture.failure.is_empty():
		_finalize_route()
		return
	if _frontier_sample().get("evaluation") != "passed": capture.stop("coverage")
	if policy_failed or sample_count > 500000 or sink.has_failed(): capture.stop("work")
	if not capture.failure.is_empty():
		_finalize_route()
		return
	if simulation_ticks == TICKS: _complete_scenario_if_ready(now)

func _collect_edits() -> void:
	for e: Dictionary in probe.take_edit_events():
		if edits.size() >= 288 or e.outcome != "submitted" or e.latency_usec > 200000: capture.stop("edits")
		var targets: Array = []
		for t: Dictionary in e.targets:
			targets.append([t.block, t.revision, t.submitted])
		if edits.size() < 288: edits.append([e.id, e.accepted_usec, e.end_usec, e.outcome, e.voxel, targets])
	var s: Dictionary = probe.edit_trace_snapshot()
	if s.overflow or s.superseded or s.cancelled or s.timeout or s.unavailable: capture.stop("edits")

func _close_proxy() -> void:
	if proxy_start.is_empty() or not proxy_writer.is_empty(): return
	sink.finish()
	var worker: Dictionary = sink.observer_worker_snapshot()
	proxy_writer = {"start": proxy_start, "end": probe.cpu_cycle_observation(), "worker": worker}
	if not worker.joined or worker.failed or worker.completed != proxy_saves: capture.stop("proxy")
	var path: String = output_directory.path_join("work.proxy.tmp")
	if FileAccess.file_exists(path):
		var f := FileAccess.open(path, FileAccess.READ)
		if f == null:
			capture.stop("proxy")
			return
		proxy_writer["bytes"] = f.get_length()
		f.close()
		proxy_writer["sha256"] = FileAccess.get_sha256(path)
	elif proxy_saves: capture.stop("proxy")

func _end_scenario() -> void:
	probe.finish_edit_trace()
	_collect_edits()
	edit_trace_active = false
	_close_proxy()
	var s: Dictionary = probe.edit_trace_snapshot()
	if simulation_ticks != TICKS or actor_ticks != 103680 or accepted_edits != 288 or proxy_saves != 72 or \
		s.submitted != 288 or s.pending or s.queued or s.p95_upper_usec > 100000 or edits.size() != 288 or \
		travelled_distance < 467.0 or readiness_stops or rejected_edits: capture.stop("work")
	_policy(false)
	if policy_failed: capture.stop("policy")
	if not _handover():
		_finalize_route()
		return
	phase_id = capture.phase_number
	phase_name = "retirement"
	state = "draining"
	preparation.queue_free()
	terrain.queue_free()
	viewer.queue_free()
	data_viewer.queue_free()

func _finish(_outcome: String, _message: String) -> void:
	capture.stop("cancelled" if cancelled else "acknowledgement")
	_finalize_route()

func _finalize_route() -> void:
	if capture.sealed: return
	state = "finished"
	if edit_trace_active:
		probe.finish_edit_trace()
		_collect_edits()
		edit_trace_active = false
	_close_proxy()
	var work: Dictionary = {"declaration_sha256": declaration_sha256, "ticks": simulation_ticks, "actors": actor_ticks,
		"configuration": workload_contract, "command_checks": command_checks, "position_error_m": position_error_m,
		"preparation_age": preparation_age, "last_command_usec": last_command_usec, "peak_interval_usec": peak_interval,
		"accepted": accepted_edits, "rejected": rejected_edits, "saves": proxy_saves, "readiness": readiness_stops,
		"distance": travelled_distance, "checkpoints": checkpoints, "command_hash": full_command_hash,
		"coverage": frontier.snapshot(true), "peaks": peaks, "edit_trace": probe.edit_trace_snapshot(), "edits": edits,
		"proxy": proxy_writer, "samples": sample_count, "deadline_misses": misses, "policy_failed": policy_failed,
		"work_start_usec": work_started_usec, "last_frame_usec": last_frame_usec, "integration_failures": integration_failures}
	var receipt: Dictionary = capture.finish(work, int(proxy_writer.get("bytes", 0)))
	get_tree().quit(0 if not receipt.is_empty() and capture.failure.is_empty() else 1)
