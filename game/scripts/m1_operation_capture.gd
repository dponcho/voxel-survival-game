extends RefCounted

# One instance, one native arm. The route and finite controls share this
# state machine, native joins, first-error latch and write/close path.
const INVENTORY: String = "res://diagnostics/operation_route.json"
const LIMIT: int = 262144
const PREFIX_LIMIT: int = 65536
const WORK_LIMIT: int = 33000
const RECEIPT_LIMIT: int = 8192
const LABELS: Array[String] = ["preparation", "work", "retirement"]
var probe: CairnProbe
var folder: String
var control: String = ""
var contract: Dictionary
var identity: Dictionary
var started: bool = false
var active: bool = false
var sealed: bool = false
var failure: String = ""
var phase_number: int = 0
var phase_start: int = 0
var phase_limit: int = 0
var status: Dictionary = {}
var cursor: int = 0
var completed: int = 0
var phase_frames: int = 0
var joins: Array = []
var selected_frames: Dictionary = {}
var frames: Array = []
var initial: Dictionary = {}
var prefixes: Array = []
var prefix_bytes: int = 0
var failed_prefix: Dictionary = {}
var trace_path: String

func stop(reason: String) -> void:
	if failure.is_empty() and not sealed: failure = reason

func initialize(owner: CairnProbe, directory: String, fixture: String = "") -> bool:
	if started or sealed or directory.is_empty(): return false
	started = true
	probe = owner
	folder = directory
	control = fixture
	contract = JSON.parse_string(FileAccess.get_file_as_string(INVENTORY))
	var exe: String = OS.get_executable_path()
	var pack: String = exe.get_base_dir().path_join("Cairn.pck")
	identity = {"build": JSON.parse_string(FileAccess.get_file_as_string("res://build_info.json")),
		"inventory_sha256": FileAccess.get_sha256(INVENTORY), "exe_sha256": FileAccess.get_sha256(exe),
		"pck_sha256": FileAccess.get_sha256(pack) if FileAccess.file_exists(pack) else null}
	trace_path = folder.path_join("events.bin")
	if FileAccess.file_exists(trace_path) or FileAccess.file_exists(folder.path_join("result.json")): return false
	if control.is_empty(): return probe.operation_witness_start(trace_path)
	# The negative writer case really opens a path beneath a missing directory.
	if control == "writer": trace_path = folder.path_join("missing/events.bin")
	return probe.operation_route_control_start(trace_path, control)

func begin() -> bool:
	if not started or active or sealed or not failure.is_empty() or phase_number >= 3: return false
	active = true
	phase_number += 1
	phase_frames = 0
	joins = []
	frames = []
	selected_frames = {}
	phase_start = Time.get_ticks_usec()
	phase_limit = int(contract.phase_limits_usec[phase_number - 1]) if control.is_empty() else 5000000
	if control == "timeout": phase_limit = 0
	initial = probe.snapshot()
	probe.begin_phase(phase_number, true)
	return true

func _totals(t: Dictionary) -> Array:
	return [t.count, t.bytes, t.usec, t.max_usec, t.max_bytes, t.max_start_usec, t.max_kind]

func _drain() -> void:
	for f: Dictionary in probe.take_operation_frames():
		phase_frames += 1
		if f.phase != phase_number: stop("frame-owner")
		# Include both edges for budget carry, plus every selected event's
		# segment. Unselected frames still contribute to native phase totals.
		if phase_frames == 1 or f.phase_boundary or selected_frames.has(f.native_frame):
			if frames.size() >= 130:
				stop("frame-cap")
			else:
				frames.append([f.native_frame, f.phase, f.start_usec, f.end_usec, f.phase_boundary,
					f.frame_terrain_usec, f.frame_upload_bytes_total, f.frame_single_upload_bytes,
					f.frame_time_limit_usec, f.frame_upload_limit_bytes, f.data_apply_nested_usec,
					_totals(f.upload), _totals(f.deletion), _totals(f.data_apply), completed])
		completed += int(f.upload.count) + int(f.deletion.count) + int(f.data_apply.count)

func poll() -> bool:
	if not active or sealed: return false
	status = probe.operation_witness_status(cursor)
	if status.is_empty():
		stop("recorder")
		return false
	for item: Array in status.joins:
		if item[2] != phase_number or cursor >= 128: stop("join")
		joins.append(item)
		selected_frames[item[3]] = true
		cursor += 1
	status.erase("joins")
	if status.first_failure != 0: stop("operation")
	if status.counter_errors != 0: stop("counter")
	if status.overflow != 0: stop("overflow")
	if status.context_errors != 0 or status.depth != 0: stop("context")
	if Time.get_ticks_usec() - phase_start >= phase_limit: stop("timeout")
	_drain()
	return failure.is_empty()

# Measure serialization, open, write, flush, close and release. The receipt
# is serialized by the next enclosing writer, never by its own measured call.
func _write(path: String, value: Dictionary, allowance: int) -> Dictionary:
	var start: Dictionary = probe.cpu_cycle_observation()
	var begin_usec: int = Time.get_ticks_usec()
	var text: String = JSON.stringify(value)
	var length: int = text.to_utf8_buffer().size()
	var ok: bool = length <= allowance
	var file: FileAccess = FileAccess.open(path, FileAccess.WRITE) if ok else null
	var error: int = FileAccess.get_open_error() if ok else ERR_OUT_OF_MEMORY
	var closed: bool = false
	if file != null:
		ok = file.store_string(text)
		file.flush()
		error = file.get_error()
		file.close()
		file = null
		closed = true
	var end_usec: int = Time.get_ticks_usec()
	var finish: Dictionary = probe.cpu_cycle_observation()
	var saved: bool = ok and closed and error == OK
	var digest: String = FileAccess.get_sha256(path) if saved else ""
	return {"file": path.get_file(), "start": start, "end": finish, "begin_usec": str(begin_usec),
		"end_usec": str(end_usec), "bytes": length, "sha256": digest, "error": error, "closed": closed,
		"passed": saved and digest == text.sha256_text() and start.status == "measured" and finish.status == "measured"}

func close_phase() -> bool:
	if not active or sealed: return false
	poll()
	var phase: Dictionary = probe.end_phase()
	_drain()
	active = false
	if phase.dropped_frames != 0 or phase.frames != phase_frames or completed != status.get("completed", -1):
		stop("frames")
	if not preload("res://scripts/benchmark_evaluation.gd").operation_failures(phase).is_empty(): stop("operation")
	var end_usec: int = Time.get_ticks_usec()
	if end_usec - phase_start >= phase_limit: stop("timeout")
	var packet: Dictionary = {"label": LABELS[phase_number - 1], "begin_usec": phase_start, "end_usec": end_usec,
		"limit_usec": phase_limit, "status": status, "joins": joins, "frames": frames, "phase": phase,
		"native_start": initial, "native_end": probe.snapshot(), "failure": failure}
	var name: String = "phase-%d.json" % phase_number
	if (control == "prefix" and phase_number == 2) or control == "failed-prefix": name = "missing/" + name
	var receipt: Dictionary = _write(folder.path_join(name), packet, PREFIX_LIMIT - prefix_bytes)
	prefixes.append(receipt)
	if receipt.closed: prefix_bytes += int(receipt.bytes)
	if not receipt.passed:
		failed_prefix = packet
		stop("prefix")
	return failure.is_empty()

func finish(work: Dictionary = {}, work_bytes: int = 0) -> Dictionary:
	if sealed or not started: return {}
	if active: close_phase()
	if phase_number != 3 and failure.is_empty(): stop("incomplete")
	if work_bytes < 0 or work_bytes > WORK_LIMIT: stop("work-size")
	var witness: Dictionary = probe.operation_witness_finish()
	if not witness.passed: stop("writer")
	if not witness.integrity_passed: stop("integrity")
	if witness.emit_start.status != "measured" or witness.emit_end.status != "measured": stop("writer-counter")
	sealed = true
	if witness.has("failed_bytes"):
		witness["failed_base64"] = Marshalls.raw_to_base64(witness.failed_bytes)
		witness.erase("failed_bytes")
	var trace_bytes: int = int(witness.bytes) if witness.closed else 0
	var result: Dictionary = {"schema": "cairn-operation-result-1", "identity": identity, "control": control,
		"route_executed": control.is_empty(), "qualified": false, "automatic_retry": false,
		"failure": failure, "phase_count": phase_number, "prefixes": prefixes, "failed_prefix": failed_prefix,
		"witness": witness, "trace_sha256": FileAccess.get_sha256(trace_path) if witness.passed else null,
		"work": work, "work_bytes": work_bytes, "final_native": probe.snapshot()}
	var prior: int = prefix_bytes + trace_bytes + work_bytes
	var writer: Dictionary = _write(folder.path_join("result.json"), result, LIMIT - prior - RECEIPT_LIMIT)
	var terminal: Dictionary = {"schema": "cairn-operation-receipt-1", "result": writer,
		"prior_bytes": prior, "terminal_write_included": false, "failure": failure if writer.passed or not failure.is_empty() else "proof"}
	var text: String = JSON.stringify(terminal)
	if text.to_utf8_buffer().size() > RECEIPT_LIMIT: return {}
	var file := FileAccess.open(folder.path_join("receipt.json"), FileAccess.WRITE)
	if file == null: return {}
	var ok: bool = file.store_string(text)
	file.flush()
	ok = ok and file.get_error() == OK
	file.close()
	file = null
	if not ok or not writer.passed: return {}
	return terminal
