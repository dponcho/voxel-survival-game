extends RefCounted

# Proves that this build carries the right native code and can run on this computer.
static func run(parent: Node, build_info: Dictionary) -> Dictionary:
	var errors: Array[String] = []
	var identity: Dictionary = SandboxWorld.new().get_build_identity()
	for key: String in ["engine_inputs", "godot_commit", "voxel_commit"]:
		if identity.get(key, "") != build_info.get(key, "missing"): errors.append("Build identity mismatch: " + key)
	if not CairnWorld.matches_reference(): errors.append("This computer builds a different world from the same seed")
	var terrain := VoxelTerrain.new()
	parent.add_child(terrain)
	await parent.get_tree().process_frame
	if VoxelEngine.get_thread_count() != 1: errors.append("Expected exactly one terrain worker")
	terrain.queue_free()
	await parent.get_tree().process_frame
	if ProjectSettings.get_setting("rendering/renderer/rendering_method") != "gl_compatibility":
		errors.append("The Compatibility renderer is not selected")
	var sounds: Variant = JSON.parse_string(FileAccess.get_file_as_string("res://sound/sounds.json"))
	if not sounds is Dictionary or not sounds.keys().all(func(sound: String) -> bool: return FileAccess.file_exists("res://sound/%s_%d.qoa" % [sound, sounds[sound].count])): errors.append("Sounds are missing")
	var path := "user://startup-probe.tmp"
	var file := FileAccess.open(path, FileAccess.WRITE)
	if file == null: errors.append("The data folder is not writable")
	else:
		file.store_string("Cairn")
		file.close()
		if FileAccess.get_file_as_string(path) != "Cairn": errors.append("The data folder does not keep what is written")
		DirAccess.remove_absolute(path)
	return {"passed": errors.is_empty(), "errors": errors, "identity": identity,
		"game_commit": build_info.get("game_commit", "unavailable"), "display": DisplayServer.get_name(),
		"renderer": RenderingServer.get_current_rendering_method()}
