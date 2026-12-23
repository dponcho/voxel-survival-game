extends RefCounted

# What the player can change. Kept in the game's data folder between sessions.
const PATH := "user://settings.cfg"
const CHUNK_M := 16
const NEAREST := 4
const FARTHEST := 24
const STEP := 2
const USUAL := 6 # The distance the HD 620 laptop is held to. See PERFORMANCE.md.

static var render_distance := USUAL # In chunks of 16 blocks, as in Java Edition.
static var brightness := 50 # Of dark places, from 0 to 100, as in Java Edition.
static var remember := true # Automated checks leave the player's file alone.

static func view_m() -> float:
	return render_distance * float(CHUNK_M)

static func set_render_distance(chunks: float) -> void:
	render_distance = clampi(roundi(chunks / STEP) * STEP, NEAREST, FARTHEST)

static func set_brightness(percent: float) -> void:
	brightness = clampi(roundi(percent), 0, 100)

static func restore(path: String = PATH) -> void:
	var file := ConfigFile.new()
	if not FileAccess.file_exists(path) or file.load(path) != OK: return
	var chunks: Variant = file.get_value("video", "render_distance", USUAL)
	if chunks is int or chunks is float: set_render_distance(chunks)
	var percent: Variant = file.get_value("video", "brightness", brightness)
	if percent is int or percent is float: set_brightness(percent)

static func keep(path: String = PATH) -> void:
	if not remember and path == PATH: return
	var file := ConfigFile.new()
	file.set_value("video", "render_distance", render_distance)
	file.set_value("video", "brightness", brightness)
	if file.save(path) != OK: push_warning("The settings could not be saved")
