extends RefCounted

# What the player can change. Kept in the game's data folder between sessions.
const PATH := "user://settings.cfg"
const CHUNK_M := 16
const NEAREST := 4
const FARTHEST := 24
const STEP := 2
const USUAL := 6 # The distance the HD 620 laptop is held to. See PERFORMANCE.md.
const VOLUMES: Array[String] = ["Overall", "Blocks", "Monsters", "Animals", "You", "Surroundings"] # As the groups in sounds.gd.

static var render_distance := USUAL # In chunks of 16 blocks, as in Java Edition.
static var brightness := 50 # Of dark places, from 0 to 100, as in Java Edition.
static var volumes: Array[int] = [100, 100, 100, 100, 100, 100] # In percent.
static var captions := false # What can be heard is written on the screen as well.
static var remember := true # Automated checks leave the player's file alone.

static func view_m() -> float:
	return render_distance * float(CHUNK_M)

static func set_render_distance(chunks: float) -> void:
	render_distance = clampi(roundi(chunks / STEP) * STEP, NEAREST, FARTHEST)

static func set_brightness(percent: float) -> void:
	brightness = clampi(roundi(percent), 0, 100)

static func set_volume(percent: float, which: int) -> void:
	volumes[which] = clampi(roundi(percent), 0, 100)

static func restore(path: String = PATH) -> void:
	var file := ConfigFile.new()
	if not FileAccess.file_exists(path) or file.load(path) != OK: return
	var number := func(section: String, key: String, usual: int, write: Callable) -> void:
		var value: Variant = file.get_value(section, key, usual)
		if value is int or value is float: write.call(value)
	number.call("video", "render_distance", USUAL, set_render_distance)
	number.call("video", "brightness", brightness, set_brightness)
	for n: int in range(VOLUMES.size()): number.call("sound", VOLUMES[n].to_lower(), volumes[n], set_volume.bind(n))
	captions = file.get_value("sound", "captions", captions) == true

static func keep(path: String = PATH) -> void:
	if not remember and path == PATH: return
	var file := ConfigFile.new()
	file.set_value("video", "render_distance", render_distance)
	file.set_value("video", "brightness", brightness)
	for n: int in range(VOLUMES.size()): file.set_value("sound", VOLUMES[n].to_lower(), volumes[n])
	file.set_value("sound", "captions", captions)
	if file.save(path) != OK: push_warning("The settings could not be saved")
